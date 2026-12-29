# Bones

![A selected bone with its properties in the Inspector, and the Split pane](../images/bone_split.png)

## The properties of a bone

A bone shows its properties in the Inspector, as in Spine. A change goes to each selected bone. Inherit has the checks
Rotation, Scale and Reflection, and their words are those of `inherit`. Reflection can be off only while Rotation is on
and Scale is off. A bone of an IK constraint keeps its Inherit, and animate mode keeps Length.

Length takes a number, and a `+`, `*` or `/` before it works on the length of each bone. With Name on, the viewport
always shows the name of the bone. With Select off, a press or a box in the viewport passes over the bone, and the tree
still selects it.

## Inherit

In animate mode, a press on a check of Inherit is a change that no key holds, as a drag of a bone is. The row of Inherit
has a key button there, which writes an `inherit` key for each selected bone. `K` and Auto Key key it too
(`dopesheet_inherit.c`). The bone inherits by that key up to the next one.

## Separate

Separate stands above Inherit in animate mode, with the checks Translate, Scale and Shear. With a check on, X and Y take
keys apart, such as `translatex` and `translatey`, in the active animation. A press on the check
splits each key that the selected bones have, and each half keeps its curve.

A second press joins them: a key of both then stands at each time of a key of X or of Y. `K` and Auto Key write a key for
each axis that changed, and the key button of the tool writes one for each axis.

## The icon

Icon opens the icons of Spine. The slider under them gives the icon of each selected bone its size, from 25% to 400%. A
drag of the button Icon to the left or the right turns the icon, by a degree for each pixel, as in Spine 4.3. The
viewport draws the icon at that size and turn, and the tree keeps it upright.

The names of the icons are `circle`, `square`, `triangle`, `diamond`, `romanII`, `ik`, `gear`, `arrowLeftRight`,
`arrows`, `arrowUpDown`, `handLeft`, `handRight`, `eye`, `muzzleFlash`, `particles`, `mouth`, `warning`, `arrowsB`,
`diamondB`, `spiral`, `star` and `asterisk`. The text keeps another name, and the bone then shows the shape of a bone.

## The color

Color opens a picker with the saturation, the value, the hue and six hex digits. The tree shows the icon of each bone in
its color. The viewport draws the bone in its color, with its icon at its origin. A bone with no length and no icon
draws as a crosshair.

## New Bone

New Bone puts a bone at the tip of the bone on show, as Spine does.

## Set Parent

Set Parent of Spine puts the selected bones under another bone in setup mode. It stands in the Inspector for a bone, and
`P` turns it on too. The next press on a bone, in the tree or in the viewport, gives the new parent. A drag of a bone
onto another in the tree does the same.

Each bone keeps its place in the world, and its keys stay as they are. The chain is the hierarchy, and thus the bone
takes a new chain. Its child bones, its slots, its constraints and each statement that names one of them follow. A bone
that stands before its new parent in the text goes after it. One undo takes all of it back.

## Split

Split of Spine makes a number of shorter bones from each selected bone with a length. The bone
itself is the first of them. It keeps its name, its child bones and its slots, and the last new bone ends at the old
tip. A new bone takes the next number after the name, and the color and the icon of the bone.

| Option | Effect |
| --- | --- |
| Nested | each new bone is a child of the bone before it. With no Nested, each has the parent of the bone. The new bones of a root always nest |
| Fibonacci | the lengths follow the numbers of Fibonacci, the longest first. With no Fibonacci, they are equal |

Percentage goes from 10 to 200, and it makes each new bone that part of the length of the bone before it. With 50, each
bone is half as long as the one before it. With 100, the percentage changes no length. With Fibonacci on, it works on
the lengths that Fibonacci gives.

While the pane of Split is open, marks across each bone show where the new bones end. The pane takes a place at the
top or at the foot of the viewport that leaves those bones on show. One undo takes all of it back.

## Flip and order

Scale X Flip and Scale Y Flip of the menu Skeleton give the scale of each selected bone or attachment the other sign.
Preferences gives them keys.

Bone Order Up and Bone Order Down of the menu Skeleton change the order that the bones draw in, in setup mode. A step up
draws each selected bone over the next bone, and a step down draws it under the bone before it. A bone stays after its
parent in the text. Thus the bones under it go up with it, and it does not go down past its parent. Preferences gives
the two commands keys.
