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

`reddo rig` over the character sheets of the ten warriors, each with its pose and with the things that it holds.

| Sheet | What is not right |
|---|---|
| duelist, viking, paladin, crossbowman | nothing that one look shows |
| legionary, at a scale of 0.965 | the shield is flat at 45 degrees |
| jaguar, at a scale of 0.895 | the shield is flat at 45 degrees, and the feathers of the head curl there |
| longbowman | the neck of the helmet lies on the cheek at 45 degrees |
| shortbowman, bolaman | the face at 45 degrees has a part of the side and a part of the front |
| void knight, with seven views on the sheet | the handle goes over the hand from the front right |

| State of the cut | What came | Settles |
|---|---|---|
| the body has straight arms for each sheet | hands and weapons stay in the air beside a swinging arm | refuted |
| the body has the pose of the sheet | each hand stays on its arm | built |
| the front shows at 45 degrees | the knees go out to the sides, as the drawing faces the viewer and the walk does not | refuted |
| each bone has a drawing for 45 degrees from the front and the side | the knees and the shoes go the way of the walk | built |
| a far arm goes behind each other thing | the cape hides the upper arm, and the elbow looks torn | refuted |
| a far arm goes behind the trunk and over the cape | the arm is whole | built |
| the cape is under the legs from the side, as on the sheet | a leg that goes back shows through the cape | refuted |
| each view finds the bones by itself | the coat of the duelist goes on the arm from the side, as the arm lies over it | refuted |
| the side and the back follow the front by the names of the layers | the coat goes on the trunk | built |
| a small rest goes to the largest part of the limb | specks beside the wrists and the ankles | refuted |
| a small rest goes to the part beside it | no speck | built |

### The cut

| State of the cut | What came | Settles |
|---|---|---|
| the arm turns all the way round its shoulder on the page, over the head | no shoulder does that | refuted |
| the elbow goes out and the hand goes to the ear, and then the hand goes down before the chest to the other hip | an arm can do it, and the sword goes round on the page beside him | refuted |
| the sword goes round a place in the body, in a plane that comes to the viewer, with both hands on the handle | the sword gets short, its point shows, and it ends low across the body | built |
| the sword has three turns in the room, and the turn to a side gives its length and its drawing | the cut goes ahead of him from each of the eight sides | built |
| the hips go by their way down in each view | a step from the side goes over a cut from the front, and the body stands | built |
| each bone of an arm has a turn out of the plane, and the draw order goes by its depth | the back hides the arms of a cut, and the side shows them ahead | built |
| an arm goes to another body by the ways of its two bones | the hands of the knight are apart, as his shoulders are wider | refuted |
| an arm goes to another body by the place of its hand before the chest | both hands are on the handle | built |
| a knee that goes out to the side in a motion from the side is a knee that bends back | `crouch`, `get_up` and `stagger` go past the range of a person | proved |
| the feet of a motion have a place on the ground, and the legs keep their length | each motion of the stick is in the range of a person | built |
| the shoulder goes back with its arm, and the hip goes ahead with its leg | the walk of a person | built |
| the foot of a run and of a sneak goes back with the ground while it is down | the slide of a foot is 0.6 pixels in place of 25 and 40 | built |
| the head has a view of its own, by the yaw of the view less the turn of the neck | a head that looks to a side shows its drawing of that side | built |
| an arm holds the pose of the nearest drawing in each view | the hand goes to another place from each side, as the dummy shows | refuted |
| an arm holds the one pose in the room that fits each drawing | the drawings of seven warriors are one pose inside 12 degrees. One bone of the legionary, of the jaguar and of the void knight is 18 to 22 degrees off | built |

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
