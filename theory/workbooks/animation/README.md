# The workbook of animation

**Purpose:** One place for each claim on the motions of reddo, with what stands behind it. A run proves a claim, a
measurement gives it a number, or it is there with no number yet.

**Scope:** The library of motions, the mixes, and the motions that a game plays. The
[manual](../../../docs/skeleton/motions.md) tells how to use them. This workbook tells how far each claim holds. The
[workbook of reddo](../reddo/README.md) has the engine and the formats.

## How an entry stays

Each claim has one status, as in the workbook of reddo:

| Status | What it means |
|---|---|
| **proved** | an exact check ran over the whole set and found no exception. The entry gives the count |
| **measured** | a run gave a number on named samples. The entry gives the number |
| **built** | it is there and runs. No measurement tells yet how well it does |
| **theory** | stated, and not built |
| **refuted** | measured, and the number went against the claim. The entry stays, with the number |

A claim changes its status only when a run changes it, and the ledger names that run. No entry goes from the ledger.

## The instruments

| Instrument | What it gives |
|---|---|
| `reddo measure <skeleton>` | the seconds, the keys and the gap of each animation. With the feet and the way, how far a foot slides |
| `harness.py reddo2d check merge_mix` | the pose of a mix against the tracks of the engine, frame by frame |
| `harness.py reddo2d check measure` | the measure itself, on a foot whose slide is known |

## Entries

| File | What it holds |
|---|---|
| [claims.md](claims.md) | each claim on the motions, with its status and its number |
| [motions.md](motions.md) | each motion of the library and each mix, with its numbers |
| [ledger.md](ledger.md) | each measurement in the order of the runs, with its samples and its result |
| [build_plan.md](build_plan.md) | what is open, in the order of the work |
