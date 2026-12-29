# The tools

![The tool Translate at a bone: its two handles, and its number fields in the toolbar](../images/tools_translate.png)

Seven tools change a skeleton in the viewport. Press the hotkey of a tool, then drag.

| Tool | Key | Use it to |
|---|---|---|
| Pose | B | pull a hand or a foot, and the bones over it follow |
| Weights | G | paint how much each vertex goes with a bone. [Weights](weights.md) |
| Rotate | C | turn a bone or an attachment |
| Translate | V | move it |
| Scale | X | make it larger or smaller |
| Shear | Z | slant a bone |
| Create | N | make a new bone |

Turn bones where you can, and move them only where a turn does not do the work. A turned bone keeps its distance from its
parent, and thus the joint stays whole.

## The main toolbar

The main toolbar of Spine stands under the viewport. It holds the Pose tool, the tools Rotate, Translate, Scale and Shear,
then the axes Local, Parent, World and Constrained. A press on a word picks it, and the word of each pick is lit. The
keys of Spine pick the tools: B Pose, C Rotate, V Translate, X Scale and Z Shear. The commands `local-axes`,
`parent-axes`, `world-axes` and `constrained-axes` pick the axes. They have no keys at the start, and Preferences gives
them some.

## The axes

Under the word of each tool stand its number fields, while a bone is the selection. They show the values of the bone in
the picked axes. Local measures the place from the parent along the axes of the bone, and Parent along those of the
parent. World measures it from the origin of the world, and there Rotate shows the angle in the world.

Constrained is Local with the values that the constraints leave the bone. The number fields and
the handles show those, and a drag or a number works on them. The statement or the key of the bone takes the value that
gives the new one through its constraints. A constraint with a mix of 50 lets a value go by a half, and thus the
statement takes twice the change. A constraint with a mix of 100 on a value holds it, and the tools leave that value as
it is. An attachment and a vertex have no constraints, and they work as in Local.

## Number fields

Scale shows the scale of the bone, and in World that scale with the scale of its parents. While a field of Scale is
open, it shows the scale of the bone alone, and a new number is that scale. Shear shows the values of the bone in each
of the axes.

A press opens a field, and Enter or Tab puts its text. `+` before a number adds it to the value, `+-` takes it away, `*`
multiplies and `/` divides. The arrow keys, the wheel over a field, and a drag up or down from it change the value by
steps. Shift makes the steps smaller.

With no field open, the arrow keys change the value of the picked tool. Left and Right take its first number, and Up and
Down its second.

In setup mode Rotate goes from 0 to 360, and in animate mode a value past 360 is a whole turn more. The axes World have
no whole turns. There a number past 360 turns the bone by the rest alone, and the toast `Rotate: World 360` says so.

## Math in a number field

A number field also takes math, as in Spine: `+`, `-`, `*`, `/` and brackets. `*` and `/` go before `+` and `-`, and
two of the same rank go from the left to the right. `value` or `v` is the number of the field. Thus `10 + v * 8` works
on the number of each selected bone and attachment.

An operator at the start goes on from the number: `*2+10` is `v*2+10`. With `=` after it, the operator takes the value of
all the rest: `*=2+1` is `v*(2+1)`. `-=5` takes 5 away, as `-5` alone is a number below 0.

The functions are `random(least, most)`, `clamp(number, least, most)`, `min`, `max`, `abs`, `round`, `floor` and `ceil`.
Each selected bone gets a `random` number of its own. For bones, `boneLength` and `boneRotation` are those of the bone.
Length takes `boneLength` alone.

A text that is not whole math changes nothing. An open bracket, a word that the field does not have and a divide by 0
are such texts. Outside of a function a comma is a point, and `1,000` does not read, as its comma could part the thousands.

## The Pose tool

The Pose tool of Spine turns and moves bones with no change of tool. A press at the origin of a bone moves that bone
alone. A press on the rest of a bone turns it to point at the pointer. With selected bones above it, the drag turns
each of them and the bone, until the tip of the bone reaches the pointer. A bone outside the selection
keeps its turn.

With the Pose tool, a press in empty space ends the selection, and a drag there draws a box. At the release, the
selection takes each bone whose origin lies in the box. The box takes each path, `boundingbox` and clip that it meets
too. With Ctrl, the box adds to the selection.

## A drag of a bone

A drag of a bone in the setup pose moves it by the tool. Rotate and Shear follow the turn of the pointer
round the origin of the bone. Translate follows the move of the pointer, and Scale follows the stretch of the pointer
along the axes of the bone. The statement of the bone takes the new values. A key that it gives keeps its place, and a key that it
leaves out goes at its end. The writes of one drag undo as one step.

With Shift, a drag of Rotate on a bone gives its rotation in steps of 15 degrees.

## The handles

Translate, Scale and Shear have a red X handle and a green Y handle at the origin of the selection. The handles of
Translate lie along the picked axes, and those of Scale and Shear along the axes of the bone or the attachment. A drag
from the end of a handle changes that axis alone. While a field of Rotate is open in World, the word World is orange.
While a field of Scale is open in World, the word Local is orange.

Rotate, Translate, Scale and Shear work on each selected bone and attachment together. In the axes Local or Parent each
one takes the same amount along its own axes. In World each goes the same way in the world. Each turns round its own
origin. In the number fields, a plain number goes onto each one, and `+`, `*` and `/` work on the number of each.

## Attachments and vertices

In the axes World, Translate leaves out each thing that a selected bone carries. A region takes the change in its
statement, and another attachment takes it in its vertices.

With Rotate, Translate or Scale, a press on the image of a region or a mesh selects it, the one in front first. A drag
from there works on it at once. A region changes its `x` and `y`, its `rotation`, or its `scaleX` and `scaleY`, and
goes round its middle. Its number fields stand in the toolbar, with none for Shear. Lines round its image show the
selection. Animate mode changes no region, as Spine keys none.

A region of shapes has no image, and a press finds it only where it gives its `width` and `height`. A press on its row
in the tree selects each region.

Rotate, Translate and Scale take the selected attachment too. A drag from empty space changes the selected vertices, or
each vertex where the selection has none. With Shift, Rotate turns by steps of 15 degrees. A press in empty space with
no drag deselects the vertices.

The number fields of the toolbar show the numbers of the selected attachment too. Translate shows the centroid of
the vertices of the hull of a mesh, or of all the vertices of another attachment. With selected vertices it shows
their centroid. A whole mesh shows its rotation and its scale. Else Rotate shows 0 and Scale shows 1, and a new number turns
or stretches the vertices by it.

Rotate and Scale go round an origin, and a crosshair shows it, as in Spine. The origin is the centroid of the vertices
that the tool takes. A circle shows round the crosshair while the pointer is on it, and a drag then moves the origin. The
drag snaps to the vertices of the selection. Another selection or a move of the vertices puts the origin back at the
centroid. A selected vertex under the crosshair takes the press, until a drag moves the origin.

## Create

Create makes bones in setup mode, with the key N. A press makes a bone under the selected bone, with its origin there,
and the drag from there points the bone and gives its `length`. The new bone becomes the selection, and with Shift the
parent stays it. With Alt, the press and its drag put the selected bone there again, and its child bones and its
attachments stay in their place. In a skeleton with no bone, the press makes the bone `root`.

The workflow of Create in Spine takes attachments to a new bone. Select the parent bone, add the attachments with Ctrl,
then press or drag with Create. The slots of the attachments go to the new bone, which takes the name of the `slot` of
the first attachment. The attachments stay in their place, and one undo takes all of it back.

## The length of a bone

With Rotate, Translate or Scale in setup mode, a mark shows on the tip of a selected bone while the pointer is on it.
A drag from there changes the `length` of each selected bone, and with Alt each child bone goes with the tip. A press
of the right button in the viewport picks the tool before.

## Compensation

Images and Bones under the axes are Compensation of Spine. With Images on, a change of a bone leaves its attachments in
their place, and with Bones on it leaves its child bones there. Each takes the opposite transform in its statement or
its block, and one undo takes back all of them. A word of the two is orange while a drag applies it.

In animate mode Bones gives each child bone a change, and Images gives each attachment with vertices a deform. A region
goes with its bone there, as Spine keys none. Between two keys the vertices can still move.

A region has no shear, and thus a scale of one axis can move the image of a turned region. Compensation does nothing
for a bone with a scale of 0.

## Pixels

Pixels after Images and Bones is Pixels of Spine, for pixel art. While it is on, each tool, number field and paste puts
a region at whole and half pixels alone. The bones and the other attachments keep each place.

## Copy and paste of transforms

Ctrl+C copies the transforms of the selected bones and attachments, or the places of the selected vertices. The copy has
the values of each one and its place in the world. Ctrl+V asks for World or Local, and Escape closes the question. Local
gives the values, and World puts each one at its copied place in the world. While the toolbar has the axes `Constrained`,
the question has that word in place of Local. It gives a bone the values that the constraints left the copied bone.

A drag of an attachment onto another one in the tree copies its transform and asks the same question for the other
one.

A bone takes the rotation, the translation, the scale and the shear, and an attachment takes no shear. Where the copy
has each selected thing by its name, each takes its own values back. Else they go by the order of the hierarchy, and a
copy of one goes onto each. Vertices go onto the same count of vertices, in the order of the two selections.

In animate mode Ctrl+C takes the transforms while the pointer is on the viewport, and else the selected keys.
