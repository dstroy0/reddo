# Problems

![The Problems pane with four problems, and the warnings of the tree](../images/problems_pane.png)

## Warnings in the tree

A warning stands beside the icon of an attachment or a constraint whose pose can be wrong:

| Row | Warning |
|---|---|
| an attachment of a skin | it has weights for a skin bone that its skin does not have |
| an attachment in no skin | it has weights for a skin bone |
| a constraint | a skin has its target bone, and does not have the constraint |
| a constraint | skins have each of its bones, and none of them has the constraint |
| an IK constraint of two bones | one of the bones does not inherit normally |
| a path constraint with Chain Scale | its bones have different parents, the first is not the parent of the others, and one has a scale other than 1 |
| a physics constraint | each of X, Y, Rotation, Scale X and Shear X is 0 |
| a physics constraint | Rotation, Scale X or Shear X is over 0, and the bone has no length |
| a physics constraint | a spring left the range of its numbers in the viewport, up to the next Reset |

## The Problems pane

The Problems pane lists each of these with a sentence. Alt+B opens it, and so does the warning at the top right of the
viewport, which shows while there is a problem. The list also has these problems:

- A vertex has more bones than Influence limit of the Weights pane.
- The image of an attachment is not in the folder of Images.
- The sound of an event is not in the folder of Audio.
- Limit scanning leaves files of one of these folders out.
- The PSD file is not at its path. The node Images has a warning icon too.

With nothing wrong the pane says `No problems found.`

A press on a problem selects its record, and makes the skin of an attachment active where the tree does not show it. In
animate mode a press on a problem of a folder does nothing.

## Fix

The hammer at the right of a problem is its Fix button, and the hammer in the title fixes each problem that has one. Each
press is one step of undo:

| Problem | Fix |
|---|---|
| a constraint that is absent from a skin | the constraint goes into the skin, where one skin alone can take it |
| an attachment of a skin with weights for a bone of other skins | the bone goes into the skin of the attachment |
| an IK bone that does not inherit normally | the bones of the constraint inherit normally |
| Chain Scale on bones with different parents | Rotate mode becomes Chain |
| a vertex with too many bones | Prune takes the smallest weights out, down to Influence limit |
