# Deform keys

![A vertex of the flag pulled in animate mode, and the orange key button of its row](../images/deform_vertices.png)

## Deform a mesh, step by step

1. Make a [mesh](meshes.md) in setup mode, with a vertex at each place that must bend.
2. Go to animate mode, and put the timeline at the frame of the first shape.
3. Select the mesh, and drag its vertices. The key button of its row is orange, as no key holds the change.
4. Press `K`. The button turns red, and the Dopesheet has a key.
5. Put the timeline at another frame, and drag the vertices to the next shape. Press `K` again.

The playback now takes each vertex in a straight line from the first shape to the second.

## A drag of vertices

In animate mode, a drag of the vertices of the selected mesh, path, `boundingbox` or clip deforms it, as in Spine. The
tools work on it as in setup mode. The viewport shows its new vertices, and no key holds them yet. K keys the deform at
the frame on show, with the changes of the bones.

With Auto Key, each move of the drag keys it, and one undo takes back the drag. A change of the frame on show or of the
mode loses a deform that no key holds. A key of `deform` gives the offsets from the setup pose, from the first offset
that is not 0 to the last.

## Reset

A path, a `boundingbox` and a clip have Reset in the Inspector in animate mode, as in Spine 4.3. It puts each vertex back
to its setup pose at the frame on show. No key holds that change yet: K keys it, and so does Auto Key. The vertices, the
curves and the handles stay as setup mode made them. The other keys stay too.

## Deformed vertices

A vertex off its setup pose at the frame on show is pink, and a selected vertex is green. Ctrl and a double press on
one of them select each deformed vertex. On another vertex they select each vertex at its setup pose. A key keeps no
rotation and no scale of a tool, and the vertices go from key to key in a straight line.

## The key button

In animate mode, the row of each such attachment in the tree has a key button at its right, as Spine keys a deform. The
button is green where the attachment has no deform key at the frame on show, and red where it has one. It is orange
where a change has no key. A press on the button keys the change, or else the vertices as the frame shows them. The
`slot` must show the attachment at that frame. A linked mesh with Inherit timelines keys its parent.
