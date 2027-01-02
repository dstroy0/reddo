# The claims

**Purpose:** What the motions of reddo claim, and how far each claim holds.

**Scope:** The library in `examples/art/motions`, and the words `mix` and `measure` of reddo.

## Motions that go on top of each other

| Claim | Status | What stands behind it |
|---|---|---|
| A mix has the pose of its motions on the tracks of the engine | **proved** | 8 comparisons of 61 frames each, on a skeleton of three bones. Each bone has the same matrix within 0.001 and the same place within 0.01 |
| A mix changes no other animation of its skeleton | **measured** | one pose of one animation, before the mix and after it |
| Two mixes share a slider where their order lets them | **proved** | the count of the sliders in the same check |
| A mix that takes the place of another one leaves no slider behind | **proved** | the count of the sliders in the same check |
| The way, the arms, the face and the color move no timeline in common | **proved** | 458 pairs of motions from two of these groups, and none has one |
| A body and the motion of an arm can play at one time | **built** | the arm wins where both move it, as the motion over the body |
| A step of a mix plays after the step before it, and a way goes on from its last place | **proved** | the pose at 5 times of a mix of three steps, and at 3 times of that mix played two times |
| A mix can play another mix | **proved** | 61 of 61 frames the same as the mix itself |
| A mix is one sprite for a game | **built** | `reddo bake` of a game with two mixes gives their frames. No run played them in the window |
| One motion of a character gives way to another in a game while the others go on | **theory** | the engine has the tracks, and a game has no word for them. The build plan has it as A1 |

## Motions that go to another character

| Claim | Status | What stands behind it |
|---|---|---|
| A merge gives another character each motion as it is | **proved** | 50 of 50 motions have the same numbers on the person with clothes |
| One picture takes each way through the room | **built** | 10 motions on the picture of the duelist |
| A bone has one identity from what it can do, and no name, length or angle is in it | **proved** | the same identities on three skeletons with no name in common |
| A skeleton with other names alone takes the same pose | **proved** | 49 frames, each bone within half a unit of 60 |
| A hand and a foot go to the same place by the lengths of the limbs | **proved** | 6 of 6 ends within 0.1 units at the keys, on a body of half the size that bends in its setup pose |
| The motions go to a fighter of the demo | **measured** | 34 motions on `raze`. Its feet slide 0.57 pixels in `walk`, 0.51 in `run` and 0.18 in `sneak` |
| A bar for the shoulders changes no identity | **proved** | the arm, the trunk and the head of a skeleton with a bar, and its hand at 2 keys |
| A limb on its own takes the motions of a limb of a body, and gives them to another body | **proved** | the place of the hand at 2 keys, each way |
| Two limbs of a level match by the order of their bones | **built** | the far side of `raze` is the left side of the stick figure. No rule says which side is which |
| An effect of the magic goes on the bones | **built** | the aura of fire, 1 of 66 effects with a layer behind and a layer before |

## One motion from each side

| Claim | Status | What stands behind it |
|---|---|---|
| A motion from the side that it was drawn in is the same motion | **proved** | 31 of 31 frames, each of 6 ends within 0.6 units of a body of 115 |
| From the other side it is the mirror, and between the sides each joint is between | **proved** | 31 of 31 frames at 270, at 45 and at 0 degrees |
| A view from above moves what is near down by the sine of its pitch | **proved** | two shoulders 20 units apart are 10 units apart in the view at 30 degrees |
| A motion drawn from the front goes on a motion drawn from the side, from each side | **built** | the wave on the walk from 8 sides, one look at the frames |
| One set of three drawings is enough for eight sides | **built** | the head and the coat of the person. The front stands for 45 degrees and the back for 135, and no drawing is between two others |
| A character sheet goes on the bones with one command, and its layers find their bones by their places alone | **built** | the ten warriors walk to eight sides. One look at the frames of each |
| A layer along a limb parts at the joint, and no pixel of it goes | **proved** | the check of a sheet of 8 layers |
| An image stands upright at its place on the sheet from each of the three sides | **proved** | 3 of 3 sides, within 0.02 units |
| A limb that bends on the sheet goes on its bones where the body has the pose of the sheet | **proved** | the check of a forearm that bends. Without the pose, it stays on the trunk |
| A weapon keeps its form from each side where it has one pose in the room | **built** | the sword of the void knight, from 8 sides. A pose for each view by itself gave three directions that do not agree |
| Three or four sides of a weapon are enough for its turn in an animation | **built** | the sword of the void knight goes from its face to its edge and back in 1 second, with 3 images |
| A weapon has its motions apart from a body, and the same merge puts them in a hand | **proved** | the check of a sword on an arm: its image, its skin and its animation go, and a second merge changes nothing |
| A cut is two motions that know nothing of each other | **built** | `cut` of the stick figure and `sword_slash` of the sword play as one on the void knight |
| The limbs of a body are at the ends of two bars, and its motions are still those of the stick | **proved** | the check of two arms on a bar: 20 units apart from the front, and 0 from the side. The identities do not change |
| A motion that no person can do shows by its numbers | **proved** | a cut with the arm round its shoulder on the page goes 94 degrees past the range. The cut that took its place, the walk and the run are inside it |
| A limb that holds its place does not swing | **proved** | the wrist stays in its place within 0.3 units over 31 frames, from both sides |
| The front and the side of a part give its drawing from 45 degrees, as an ellipse round its bone | **built** | 10 of 10 warriors. One look at the frames of each. A drawing by hand is the better one for a face |

## Motions that look right

| Claim | Status | What stands behind it |
|---|---|---|
| A foot that stands does not slide, where the way has the speed of the motion | **measured** | 0.43 pixels in `walk`, 0.21 in `run` and 0.39 in `sneak` at most |
| A motion that repeats has no jump | **measured** | the gap is 0.00 pixels in each of them, and in each mix that repeats |
| The speed has no jump where a motion repeats | **theory** | no measure of it. The build plan has it as A4 |
| The legs keep their length | **refuted** | they go from 0.61 to 1.00 of it. `sit` has legs of one length, and five others do not. The build plan has it as A3 |
