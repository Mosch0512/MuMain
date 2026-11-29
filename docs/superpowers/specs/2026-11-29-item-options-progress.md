# Item options (phase 9): where the work stands

A working note, written 2026-11-29 so the work can be picked up on any PC.
The plan itself is [2026-11-04-item-options-design.md](2026-11-04-item-options-design.md)
(section 16 and "Pull requests"); this note only says how far it has got.
Delete this note when 9b2 is merged upstream, and move anything lasting into
the design or `docs/item-data.md`.

## Where things are

| What | Where |
|---|---|
| 9b2 code | branch `feat/item-options-9b2` on Mosch0512/MuMain, head `d4dc54b28`, 20 commits on upstream main `001ed8fa1` |
| 9b2 review PR | fork PR [Mosch0512/MuMain#184](https://github.com/Mosch0512/MuMain/pull/184), open, mergeable |
| Open review findings | [#184 comment 7249144613](https://github.com/Mosch0512/MuMain/pull/184#issuecomment-7249144613) and below |
| This note | branch `docs/item-options-9b2-progress` = `feat/item-options-9b2` plus this file |
| Upstream PR for 9b2 | not opened yet |

To continue on a new PC:

```
git clone https://github.com/Mosch0512/MuMain.git
cd MuMain
git remote add upstream https://github.com/sven-n/MuMain.git
git fetch origin feat/item-options-9b2
git switch feat/item-options-9b2
```

Only on the old PC (`D:\GameDev\Mu`), not on GitHub:

- the 3 screenshots for #184 (`pr-9b2-shots`: German tooltip before/after, Item Options harmony definition, Item Options first level);
- the PR text file `pr-item-options-9b2.md` (the live #184 description is the same text);
- backup branches `backup/item-options-9b2-before-review1` (`d49192449`) and `backup/item-options-9b2-before-rebase` (`bd8ec3919`, also still reachable on GitHub through the PR's history).

## The roadmap so far

From the design's "Pull requests" table:

| PR | State |
|---|---|
| 0, 0b (design, design after review) | merged: sven-n/MuMain#986, #999 |
| fix: guardian flag from the server | merged: sven-n/MuMain#966 |
| fix: room for all option slots (O23) | merged: sven-n/MuMain#1007 |
| 9a1 file format and loader, luck | merged: sven-n/MuMain#1013 |
| feature: critical damage rate in the character window | merged: sven-n/MuMain#1023 |
| 9a2 additional options | merged: sven-n/MuMain#1051 |
| 9a3 excellent options | merged: sven-n/MuMain#1098 |
| fix: excellent level / 20 counts the master level (O26, P16) | no pull request found under that name; check before 9b5 |
| fix: no stale bold rows (O31) | merged: sven-n/MuMain#1016 |
| 9a4 ancient bonus | merged: sven-n/MuMain#1136 |
| 9a5 Item Options editor | merged: sven-n/MuMain#1155 |
| 9b1 wings | merged: sven-n/MuMain#1180 |
| **9b2 Jewel of Harmony** | **in review on fork #184** (below) |
| 9b3 Guardian (380) | next |
| 9b4 sockets, 9b5 pets and specials, Wizard's Ring fix, 9b6 tooltip layout lines | to do |
| 10 item sets, 9a6 option exchange, C (OpenMU), 9b7 wrap-up | to do, in that order |

## 9b2: what was done

`JewelOfHarmonyOption_<lang>.bmd` became `Data/Items/Options/Harmony.json`
(`harmonyPhysicalAttack` 10 options, `harmonyWizardryAttack` 8,
`harmonyDefense` 8), with the new value field `firstLevel`, the rule
`requiresItemLevel`, a `zen` list per option and OpenMU's weights. The names
are in `OptionTexts.json` in 11 languages. Arrows and bolts take no Jewel of
Harmony. Item Options edits the new fields. The tooltip snapshot is unchanged
apart from arrows 4/7 and 4/15.

- Built and tested: Release x64 editor build, full `ctest` 4542 of 4542 on main `001ed8fa1`, no new warnings.
- Review rounds 1 to 3 (9, 3 and 3 findings from the review session) are fixed, one commit each, and pushed.
- Rebased on main `001ed8fa1` and force-pushed 2026-11-28; the #184 description says 4542 tests on `001ed8fa1`.

## 9b2: where it was left

Review rounds 4 and 5 found 3 nits on `d4dc54b28`. None is fixed yet. Each
fix goes in its own commit, then a Release build and the full `ctest`.

1. **The first-level warning text: decided, fix the text.** `ItemOptionsReader::ReadOption`
   (`ItemOptionsJson.cpp`) drops a `firstLevel` on luck, excellent, wing and
   ancient set lists by the option level and warns that it "does nothing".
   These types read their list at level 1, so dropping it changes which entry
   counts: `{"firstLevel": 0, "values": [4, 8]}` gave 8 before, 4 now. Keep
   dropping it; the warning says the list's first value counts now. Update the
   warning list in `docs/item-data.md`. The game's own files never do this.
2. **Harmony levels 14 and 15 change inside the move commit `b1469eb32`: not decided.**
   On main, a harmony level of 14 or 15 (no Season 6 server sends it) reads
   past the 14-value table into the Zen prices (Min attack +100000); the
   critical damage bonus gives 0. 9b2 gives the level 13 value (+20, as
   MuDream lists +14/+15). `docs/CODING_RULES.md` wants behaviour changes in
   commits of their own. Choices: (a) leave it and say so in the PR
   description (recommended: the upstream PR is squashed anyway); (b) split it
   out: the move commit gives 0 at 14/15, a new commit switches to the last
   value (history rewrite, force-push); (c) give 0 at 14/15 for good.
3. **A Zen list on non-harmony options: not decided, not asked yet.**
   `ReadZen` takes no type, so a `zen` list on a luck, excellent, wing or
   additional option loads with no warning, is written back and is shown in
   Item Options, though only the harmony removal mix reads Zen
   (`CMixRecipes::CalcMixReqZen`). Suggested fix: pass the type, warn and
   leave it out on non-harmony options (like `ReadRequiresItemLevel`), add it
   to the warning list in `docs/item-data.md`, add a test.

Then, before 9b2 is done:

- attach the 3 screenshots where the #184 description says "TODO: attach";
- squash the branch onto the newest upstream main, open the upstream pull request with the #184 description, and close fork #184 once it is merged;
- delete this note.

## Working rules carried over

- Release x64 editor builds; `-j 4` for the build, `ctest -j 3`.
- On the user's own PRs, each review finding is fixed directly on the branch, one commit each.
- Ask before a push, a force-push, a new branch, or a PR text edit; check the PR is still open before pushing.
- No AI attribution lines in commits or pull requests.
- Design questions one at a time, with every option shown, real data and a mockup of what the player sees.
