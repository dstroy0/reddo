# The workbook of reddo

**Purpose:** One place for each claim that reddo makes, with what stands behind it. A run over real files proves
a claim, a measurement gives it a number, or it is code with no number yet.

**Scope:** The 2D engine, its editors, its player, and the formats of other programs. The [manual](../../../docs/index.md)
tells how to use them. This workbook tells how far each claim holds. The
[workbook of animation](../animation/README.md) has the motions.

## How an entry stays

Each claim has one status:

| Status | What it means |
|---|---|
| **proved** | an exact check ran over the whole set and found no exception. The entry gives the count |
| **measured** | a run gave a number on named samples. The entry gives the number |
| **built** | the code is there and runs. No measurement tells yet how well it does |
| **theory** | stated, and not built |
| **refuted** | measured, and the number went against the claim. The entry stays, with the number |

A claim changes its status only when a run changes it, and the ledger names that run. No entry goes from the ledger. An
idea that failed stays there, with the number that failed it.

## Entries

| File | What it holds |
|---|---|
| [formats_table.md](formats_table.md) | each format of another program: its source, its ruleset, how far the trip there and back holds, and what a game takes from it |
| [frame_rate.md](frame_rate.md) | the time of each part of a frame, and each experiment on it with its numbers before and after |
| [ledger.md](ledger.md) | each measurement in the order of the runs, with its samples and its result |
| [rpgmaker_events.md](rpgmaker_events.md) | each command, trigger and setting of an event of RPG Maker, how often public games use it, and what a `.game` has for it |
| [build_plan.md](build_plan.md) | what is open, in the order of the work |
