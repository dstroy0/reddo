# Attachments

![A mesh of the skin blue as the selection, with its vertices in the viewport](../images/attachment_mesh.png)

## New attachments

While a bone or a `slot` is the pick of the tree in setup mode, `New Bounding Box`, `New Clipping`, `New Path` and
`New Point` of Spine stand in the Inspector. The `slot` shows the new attachment, and a bone takes a new `slot` for it.
The change is one step of undo. New is then the tool for each of them but a point.

## Set Parent

A press on an attachment picks it. Set Parent of Spine then stands in the Inspector, and `P` turns it on too
(`edit_parent.c`). It takes the next press on a `slot` or on a bone, and a drag of the attachment onto one does the
same. The attachment goes to the `slot`, and a bone gets a new `slot` for it. It keeps its place in the world, and a
`slot` that shows nothing shows it.

With a skin active, a press on a skin placeholder moves the attachment into the active skin for that placeholder. A
press on the attachment under the placeholder does the same, and the attachment that the skin had there goes with its
`deform` keys. A region pressed onto the old region takes its `x`, `y`, `rotation`, `scaleX` and `scaleY`, as in Spine.

The moved attachment takes the name of the placeholder, and an image keeps its own name in `path`. Its `deform` keys, its
linked meshes and the `attachment` of its `slot` follow it, and one undo takes all of it back. A mesh with linked meshes
does not go for another. Space or Escape ends Set Parent.

A mesh and its linked meshes can stand in different slots, as in Spine 4.3. A move of one of them to another `slot` moves
it alone, with its `deform` keys. The key `slot` of a linked mesh then names the `slot` of its mesh.

## Into a skin placeholder

New Skin Placeholder stands beside Set Parent. It moves the attachment into the active skin for a new placeholder of its
`slot`, as one step of undo.

## The kinds

| Kind | What it is |
|---|---|
| region | an image, or shapes that the text draws |
| mesh | an image on triangles, which can bend. [Meshes](meshes.md) |
| linked mesh | the triangles of another mesh with an image of its own |
| path | a curve for a path constraint. [Paths](paths.md) |
| `boundingbox` | a polygon for the collisions of a game |
| clip | a polygon that cuts the slots after its own |
| point | a place with a turn |

## Path

A region and a mesh have Path in the Inspector, the name of the image in the folder of Images. The pencil button beside it
opens the file dialog. With no Path, the name of the attachment is the name of the image.

## Sequence

A region or a mesh can show a run of images, such as `walk_1` to `walk_8`. In setup mode, a press on Sequence finds
the images beside the image of the attachment. The box beside it has the range, as `1-8` or `01-08`. Frame is the image that
the setup pose shows.

In animate mode the Inspector has the modes, FPS and Frame. The key button keys them.

| Mode | The images |
|---|---|
| Hold | one image stays |
| Once | to the last image, which stays |
| Loop | round and round |
| Pingpong | to the last image and back |
| Once reverse, Loop reverse, Pingpong reverse | the same, from the last image |

With several attachments selected, a change goes to each of them.
