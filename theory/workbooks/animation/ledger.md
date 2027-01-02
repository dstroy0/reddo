# Ledger

**Purpose:** Each measurement in the order of the runs, with the samples, the number, and what it settles.

**Scope:** Runs over the library of motions and over the skeletons of the examples.

## 2027-01-01

### The feet

`reddo measure stick.skeleton <motion> --way <way>` with the two shins as its feet. A slide is how far a foot goes over the
ground in one stand at most.

| State of the motions | `walk` | `run` | `sneak` |
|---|---|---|---|
| a foot goes back as a cosine. `walk` has its way, and the two others have none | 5.91 | 43.67 | 30.00 |
| a foot that stands goes back at one speed, and each of the three has a way at that speed | 0.43 | 0.21 | 0.39 |

The rest comes from the keys. A key goes out where a straight line gives its turn within 0.35 degrees. A foot is in the air in
28 % of the time of `run`, and in no part of the two others.

### The gaps

`reddo measure` over each animation. The gap is how far the end of a bone is at most from its place at the start.

| What | Result | Settles |
|---|---|---|
| the motions of the library that repeat | 0.00 in each | measured |
| `run_and_wave` at 2.24 s | 0.86 | refuted. The wave does not close there |
| `run_from_ghosts` at 2.80 s | 2.23 | refuted. The nod does not close there |
| `jump_for_joy` at 0.90 s | 11.66 | refuted. The clap does not close there |
| `walk_in_fire` at 12.60 s, with `flex` | 1.61 | refuted. The arms do not close there |
| the four at 14, 8.40, 3.60 and 25.20 s, the last one with `hold_chest` | 0.00 in each | measured. Each part goes round a whole number of times |

The same run over the fighter `raze` gives a gap of 0.00 for `stride`, `idle`, `run`, `advance` and `walk`, which repeat.

### The mixes

`harness.py reddo2d check merge_mix` makes a mix and reads it again. It compares each frame with a state of the engine, which has
each part on a track of its own. The two come from different code.

| What | Result | Settles |
|---|---|---|
| the frames of 8 comparisons, with one to three parts, an additive part, another order and a length of its own | 488 of 488 | proved |
| the sliders of a second mix with the same parts | no new one | proved |
| the sliders of a mix that goes | each one that no other mix has goes out | proved |

### The steps

The same check plays a mix of three steps and compares it with the motions themselves. Each motion is at its own time, moved by the ways before it.

| What | Result | Settles |
|---|---|---|
| the run at 15 and 45 units, the pose at 60, the run at 90 and 120 | 5 of 5 | proved |
| the same mix two times, up to 240 units | 3 of 3 | proved |
| a blend of 0.2 s from 30 to 70 degrees | 30, 50, 70 and 70 at 0.9, 1.1, 1.2 and 1.9 s | proved |
| `knocked_down` on the person and on `raze`, from the same words | both play it | built, one look at the frames |

### The sides

`harness.py reddo2d check turn` turns a walk from the side. It compares the end of each limb with its place in the room.

| What | Result | Settles |
|---|---|---|
| the frames at 90, 270 and 45 degrees, within 0.6 units | 31 of 31 each | proved |
| the frames at 0 degrees, within 1.1 units | 31 of 31 | proved. A limb that points at the viewer keeps a twentieth of its length, which is one unit here |
| a way of 50 units with one turn round, at 45 degrees | 35.36 units and one turn | proved |
| the time of `reddo turn` for 7 motions from 8 sides | 0.25 s | measured |

### The sheets

`reddo rig` over the character sheets of the ten warriors, each with the same body and no word about a layer.

| Sheet | Slots | What is not right |
|---|---|---|
| duelist | 110 | nothing that one look shows |
| viking | 91 | the axe goes with the trunk, and not with the hand |
| legionary, at a scale of 0.965 | 130 | the arm with the spear stays on the trunk |
| paladin | 141 | the hammer goes with the trunk |
| bolaman | 116 | the bolas go with the trunk |
| crossbowman | 135 | the hand with the crossbow is apart from its arm |
| jaguar, at a scale of 0.895 | 174 | a feather of the shield is apart from it, from the side |
| longbowman | 116 | the arm with the bow stays on the trunk |
| shortbowman | 119 | the arm with the bow stays on the trunk |
| void knight | 166 | the sword goes with the trunk |

| State of the cut | What came | Settles |
|---|---|---|
| each view finds the bones by itself | the coat of the duelist goes on the arm from the side, as the arm lies over it | refuted |
| the side and the back follow the front by the names of the layers | the coat goes on the trunk | built |
| a small rest goes to the largest part of the limb | specks beside the wrists and the ankles | refuted |
| a small rest goes to the part beside it | no speck | built |

### The timelines

| What | Result | Settles |
|---|---|---|
| pairs of motions from two of the groups way, arms, face and color, with a timeline in common | 0 of 458 | proved |

### The merge

| What | Result | Settles |
|---|---|---|
| the numbers of each motion on the stick figure and on the person with clothes, feet included | 50 of 50 the same | proved |

### The motions on other bones

`reddo import stick.skeleton --merge raze.skeleton` on a copy of the fighter of the demo. The two have no name of a bone in common. The legs of
the fighter are 23 units long, and those of the stick figure 51.4. Its bones go along their y, and its limbs bend in its setup pose.

| What | Result | Settles |
|---|---|---|
| the motions that go | 34 of 50 | measured. The 16 others are faces and colors, which are keys of slots |
| the slide of a foot in `walk`, `run` and `sneak`, where each move goes by the length of the arms | 1.68, 2.38, 1.83 | refuted |
| the same, where each move goes by the length of the legs | 0.57, 0.51, 0.18 | measured |
| `sit`, with a shin of 1.32 times its length | the knees go under the ground | refuted. A limb with no honest length gives no honest place |
| `sit`, with legs of one length | he sits on the ground | built, one look at its frames |

`harness.py reddo2d check carry` has the exact part, on three skeletons of its own.

### The legs

The scale of the legs along their length, over each frame.

| Motion | Least | Most |
|---|---|---|
| `walk`, `run`, `sneak` | 1.000 | 1.000 |
| `tuck` | 0.992 | 0.992 |
| `stand` | 0.979 | 0.997 |
| `tumble` | 0.911 | 0.951 |
| `stagger` | 0.901 | 0.997 |
| `crouch` | 0.835 | 0.858 |
| `jump` | 0.760 | 0.997 |
| `get_up` | 0.613 | 0.992 |
| `sit`, before its legs had one length | 0.976 | 1.317 |

Thus the legs change their length where the knees go out to the sides. A leg that gets longer, as in `sit`, has no reason in the
view.
