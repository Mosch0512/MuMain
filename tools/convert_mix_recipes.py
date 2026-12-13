#!/usr/bin/env python3
"""Convert the chaos-mix recipes of a mix.bmd to Data/Mix/MixRecipes.json.

A mix.bmd (the last one the client shipped is tests/data/legacy/mix.bmd) starts with the number of recipes of each of the 14 mix types, followed by the recipes, one 656-byte record
each, type after type; all of it XOR-encrypted with the bmd key. The JSON has every field the client reads, 1:1:

- a recipe's index in its window is its place in the list of its mix type, so the JSON leaves it out (the
  converter checks that the bmd agrees);
- the entries of the rate formula and of the source items past their counts are left out; the client never reads
  them, and in mix.bmd they hold leftovers of the tool that wrote it;
- fields with the value 0 are left out, and so are text lists without a text.

Usage: python tools/convert_mix_recipes.py --bmd tests/data/legacy/mix.bmd --out src/bin/Data/Mix/MixRecipes.json
"""

import argparse
import json
import struct
import sys
from pathlib import Path

XOR_KEY = bytes([0xFC, 0xCF, 0xAB])
FORMAT_VERSION = 1

MIX_TYPES = [
    "goblinNormal",
    "goblinChaosItem",
    "goblinAdd380",
    "castleSenior",
    "trainer",
    "osbourne",
    "jerridon",
    "elpis",
    "chaosCard",
    "cherryBlossom",
    "extractSeed",
    "seedSphere",
    "attachSocket",
    "detachSocket",
]

# The rate formula's operators and values, by their number in the record. A number is written as itself.
RATE_TOKENS = {
    1: "+",
    2: "-",
    3: "*",
    4: "/",
    5: "(",
    6: ")",
    7: "int",
    32: "maxRate",
    33: "item",
    34: "wing",
    35: "excellent",
    36: "equipment",
    37: "set",
    38: "firstItemLevel",
    39: "nonJewelItem",
    64: "luck",
}
RATE_NUMBER = 0

# The special kinds a source item may be, by their bit.
SPECIAL_BITS = [(1, "excellent"), (2, "add380"), (4, "set"), (8, "harmony"), (16, "socket")]

HEADER_FORMAT = "<14i"
RECORD_SIZE = 656
# Index, id, 3 names, 3 descriptions, 3 advices, width, height, required level, zen type (3 bytes padding), zen,
# number of rate entries.
RECORD_HEAD_FORMAT = "<14iB3xIi"
TOKEN_FORMAT = "<if"
TOKEN_OFFSET = 68
MAX_TOKENS = 32
RECORD_TAIL_FORMAT = "<iBBBx"
RECORD_TAIL_OFFSET = 324
SOURCE_FORMAT = "<hh8iI"
SOURCE_OFFSET = 332
SOURCE_SIZE = 40
MAX_SOURCES = 8
SOURCE_COUNT_OFFSET = 652
SOURCE_KEYS = ["itemMin", "itemMax", "levelMin", "levelMax", "optionMin", "optionMax", "durabilityMin",
               "durabilityMax", "countMin", "countMax"]


def decrypt(data):
    return bytes(value ^ XOR_KEY[i % len(XOR_KEY)] for i, value in enumerate(data))


def letter(value, field):
    if value == 0:
        return None
    if not ord("A") <= value <= ord("Z"):
        sys.exit(f"{field}: {value} is no letter")
    return chr(value)


def texts(values):
    values = list(values)
    while values and values[-1] == 0:
        values.pop()
    return values


def number(value):
    return int(value) if float(value).is_integer() else value


def read_token(record, at):
    op, value = struct.unpack_from(TOKEN_FORMAT, record, TOKEN_OFFSET + at * struct.calcsize(TOKEN_FORMAT))
    if op == RATE_NUMBER:
        return number(value)
    if op not in RATE_TOKENS or value != 0:
        sys.exit(f"rate entry {at}: unknown operator {op} or a value with it")
    return RATE_TOKENS[op]


def read_source(record, at):
    values = struct.unpack_from(SOURCE_FORMAT, record, SOURCE_OFFSET + at * SOURCE_SIZE)
    source = {key: value for key, value in zip(SOURCE_KEYS, values) if value != 0}
    special = values[-1]
    names = [name for bit, name in SPECIAL_BITS if special & bit]
    if sum(bit for bit, _ in SPECIAL_BITS if special & bit) != special:
        sys.exit(f"source {at}: unknown special bits in {special}")
    if names:
        source["special"] = names
    return source


def read_recipe(mix_type, position, record):
    head = struct.unpack_from(RECORD_HEAD_FORMAT, record, 0)
    index, mix_id = head[0], head[1]
    names, descriptions, advices = head[2:5], head[5:8], head[8:11]
    width, height, required_level, zen_type, zen, token_count = head[11:17]
    max_rate, mix_option, charm_option, chaos_charm_option = struct.unpack_from(RECORD_TAIL_FORMAT, record,
                                                                                RECORD_TAIL_OFFSET)
    (source_count,) = struct.unpack_from("<i", record, SOURCE_COUNT_OFFSET)
    if not 0 <= token_count <= MAX_TOKENS or not 0 <= source_count <= MAX_SOURCES:
        sys.exit(f"{mix_type} {index}: {token_count} rate entries, {source_count} sources")

    if index != position:
        sys.exit(f"{mix_type} recipe {position} has the index {index}")
    recipe = {"mixType": mix_type, "id": mix_id}
    optional = [
        ("name", texts(names)),
        ("description", texts(descriptions)),
        ("advice", texts(advices)),
        ("width", width),
        ("height", height),
        ("requiredLevel", required_level),
        ("zenType", letter(zen_type, "zenType")),
        ("zen", zen),
        ("successRate", [read_token(record, at) for at in range(token_count)]),
        ("maxSuccessRate", max_rate),
        ("mixOption", letter(mix_option, "mixOption")),
        ("charmOption", letter(charm_option, "charmOption")),
        ("chaosCharmOption", letter(chaos_charm_option, "chaosCharmOption")),
        ("sources", [read_source(record, at) for at in range(source_count)]),
    ]
    recipe.update((key, value) for key, value in optional if value not in (None, 0, []))
    return recipe


def read_recipes(data):
    header_size = struct.calcsize(HEADER_FORMAT)
    counts = struct.unpack(HEADER_FORMAT, decrypt(data[:header_size]))
    if header_size + sum(counts) * RECORD_SIZE != len(data):
        sys.exit(f"mix.bmd has {len(data)} bytes, not the {sum(counts)} recipes its header counts")
    recipes = []
    at = header_size
    for mix_type, count in zip(MIX_TYPES, counts):
        for position in range(count):
            recipes.append(read_recipe(mix_type, position, decrypt(data[at:at + RECORD_SIZE])))
            at += RECORD_SIZE
    return recipes


def compact(value):
    return json.dumps(value, ensure_ascii=False, separators=(", ", ": "))


# One recipe a block, its lists and each source on one line.
def write_json(recipes):
    lines = ["{", f'  "formatVersion": {FORMAT_VERSION},', '  "recipes": [']
    for r, recipe in enumerate(recipes):
        lines.append("    {")
        fields = list(recipe.items())
        for f, (key, value) in enumerate(fields):
            comma = "," if f + 1 < len(fields) else ""
            if key == "sources":
                lines.append(f'      "sources": [')
                for s, source in enumerate(value):
                    lines.append(f"        {compact(source)}{',' if s + 1 < len(value) else ''}")
                lines.append(f"      ]{comma}")
            else:
                lines.append(f'      "{key}": {compact(value)}{comma}')
        lines.append("    }" + ("," if r + 1 < len(recipes) else ""))
    lines += ["  ]", "}"]
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--bmd", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    recipes = read_recipes(args.bmd.read_bytes())
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(write_json(recipes), encoding="utf-8", newline="\n")
    print(f"{len(recipes)} recipes written to {args.out}")


if __name__ == "__main__":
    main()
