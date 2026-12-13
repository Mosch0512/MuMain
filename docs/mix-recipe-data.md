# Chaos-mix recipe data

The recipes the mix windows (Chaos Goblin, Castle Senior, Trainer, Osbourne, Jerridon, Elpis, the chaos card,
cherry blossom and socket mixes) check the items against are data in `Data/Mix/MixRecipes.json`, loaded at start;
a problem in the file stops the game with a message that names the recipe and the field. The file replaces
`Data/Local/mix.bmd`, which `tools/convert_mix_recipes.py` converted 1:1.

The client only shows what a mix needs and costs, and its chance; the server decides the result.

The editor's Data Checks show the file's problems (area **Mix recipes**); no tool edits the file yet.

## The file

```json
{
  "formatVersion": 1,
  "recipes": [
    {
      "mixType": "goblinNormal",
      "id": 3,
      "name": [604],
      "description": [606, 607, 608],
      "width": 5,
      "height": 4,
      "requiredLevel": 10,
      "zenType": "A",
      "zen": 2000000,
      "successRate": [50, "+", "luck"],
      "maxSuccessRate": 75,
      "mixOption": "E",
      "charmOption": "A",
      "chaosCharmOption": "A",
      "sources": [
        {"itemMax": 7167, "levelMin": 9, "levelMax": 9, "optionMax": 255, "durabilityMax": 255, "countMin": 1, "countMax": 1, "special": ["excellent"]},
        {"itemMin": 6159, "itemMax": 6159, "levelMax": 255, "optionMax": 255, "durabilityMax": 255, "countMin": 1, "countMax": 1}
      ]
    }
  ]
}
```

The window of a mix type checks its recipes in the order of the file; a recipe's place in the list of its mix type
(counting from 0) is its position in its window, which the window's texts and its closest recipe go by. A field
whose value is 0 is left out.

| Field | Meaning |
|---|---|
| `mixType` | The window: `goblinNormal`, `goblinChaosItem`, `goblinAdd380`, `castleSenior`, `trainer`, `osbourne`, `jerridon`, `elpis`, `chaosCard`, `cherryBlossom`, `extractSeed`, `seedSphere`, `attachSocket` or `detachSocket`. |
| `id` | The mix the client asks the server for, 0 to 255: the request carries it in one byte. |
| `name`, `description`, `advice` | Up to 3 game text numbers each: the recipe's name, the lines describing it and the lines shown for the recipe the items come closest to. 0 is no text; a number the mix window has no text for is a warning. |
| `width`, `height` | The inventory space the result needs; -1 for no check. |
| `requiredLevel` | The hero level the mix needs. |
| `zenType`, `zen` (0 to 2147483647, the largest price the mix window works with) | What the mix costs: `A` and `C` the zen (`C` shown as a potion's price), `B` the zen times the success rate, `D` the harmony option's refining price of the first item. A price that goes past 2147483647, with or without the chaos tax, is asked as 2147483647. |
| `successRate` | The chance, as a formula, checked at load (a formula the window can't work out, like a trailing operator or a bracket without its partner, stops the game, as does a number too large for a float): numbers, `+ - * / ( )`, `int` followed by a bracket, and the values `maxRate` (`maxSuccessRate`), `item`, `wing`, `excellent`, `equipment`, `set`, `nonJewelItem` (the mix value of those items), `firstItemLevel` and `luck` (25 with a luck option). A division by zero or a result too large for a float makes the chance 0; a result beyond the int range is capped there. |
| `maxSuccessRate` | The highest chance before Talismans of Luck, 0 to 100. |
| `mixOption` | An extra rule on the items: `B` no chaos weapon, `C` no item with the 380 option, `D` no Horn of Fenrir with an option, `E` only items that can be upgraded, `G` only items a refining stone is made of, `H` and `I` seed spheres for armor and for weapons. Other letters add no rule. |
| `charmOption` | `A`: Talismans of Luck raise the chance and a Talisman of Chaos Assembly may be added. |
| `chaosCharmOption` | Kept as mix.bmd had it; the client does not use it. |
| `sources` | Up to 8 items the mix takes: the item numbers (group × 512 + index), level, option, durability and count from min to max (a count of 0 makes the item optional), and `special`: `excellent`, `add380`, `set`, `harmony` and `socket` items. A min above its max for the item, level or count is a warning. |
