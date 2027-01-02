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
| A mix is one sprite for a game | **built** | `reddo bake` of a game with two mixes gives their frames. No run played them in the window |
| One motion of a character gives way to another in a game while the others go on | **theory** | the engine has the tracks, and a game has no word for them. The build plan has it as A1 |

## Motions that go to another character

| Claim | Status | What stands behind it |
|---|---|---|
| A merge gives another character each motion as it is | **proved** | 50 of 50 motions have the same numbers on the person with clothes |
| One picture takes each way through the room | **built** | 10 motions on the picture of the duelist |
| A character with longer arms or legs keeps its own lengths | **theory** | the keys go from the setup pose. No character of other lengths took them |
| An effect of the magic goes on the bones | **built** | the aura of fire, 1 of 66 effects with a layer behind and a layer before |

## Motions that look right

| Claim | Status | What stands behind it |
|---|---|---|
| A foot that stands does not slide, where the way has the speed of the motion | **measured** | 0.43 pixels in `walk`, 0.21 in `run` and 0.39 in `sneak` at most |
| A motion that repeats has no jump | **measured** | the gap is 0.00 pixels in each of them, and in each mix that repeats |
| The speed has no jump where a motion repeats | **theory** | no measure of it. The build plan has it as A4 |
| The legs keep their length | **refuted** | they go from 0.61 to 1.32 of it in `sit` and `get_up`. The build plan has it as A3 |
