# Paths, bounding boxes and clips

![A path with Edit Path on: its knots, its handles, and the bodies of six bones on it](../images/path_edit.png)

A path is a curve in a `slot`. It draws nothing, and a path constraint puts bones along it. `examples/tutorial/snake.skeleton`
has six bones on a path, and its animation `crawl` moves them along it.

## Bones on a path, step by step

1. Make a chain of bones with [Create](tools.md#create), such as the body of a snake.
2. Select the bone `root`, and press New Path in the Inspector. The bone gets a `slot` with an empty path. Edit Path is
   on, and New is its tool.
3. Press in the viewport for each knot, and drag from the press to pull its handles. The path shows from the second knot
   on.
4. Press Edit Path again, or Space, to end the edit.
5. Select the bones, the first of the chain first, and press New Path Constraint in the Inspector.
6. Press the path in the viewport or its row in the tree. The bones go onto the curve.
7. Go to animate mode, and select the constraint in the tree. Its Position moves the bones along the path, and its key
   button keys it.

[Constraints](constraints.md) has each property of the constraint.

## Vertices

A press on a vertex of a path, a `boundingbox` or a clip selects its attachment and the vertex. A press on the row of
the attachment in the tree selects the attachment too. A vertex of the selected attachment takes a press before a
bone, and a vertex of another attachment takes a press that finds no bone. The vertices of the selected attachment
show as marks, and a path shows the line from each knot to its two handles. With Ctrl, a press puts a vertex into the
selection or out of it. Space and Escape end the selection.

While a drag moves the vertices of a path, a `boundingbox` or a clip, the outline at the press shows as a shadow, as in
Spine 4.3.

In setup mode, a drag moves the selected vertices, and the block of the attachment takes its new lines of `vertices`
(`edit.h`). A drag of a knot moves its handles with it. A drag of a handle turns the handle on the other side of the
knot by the same angle. With Alt, the handle moves alone, and with Shift, it keeps its angle. A weighted vertex moves
the place of the vertex on each of its bones. The writes of one drag undo as one step.

## Edit Path

While a path is the selection, Edit Path, Closed and Constant Speed of Spine stand in the Inspector. Closed and
Constant Speed are lit while they are on, and a press turns the key in the statement of the path. A path whose speed
is not constant takes its `lengths` again, measured as Spine measures them.

Edit Path goes on in setup mode, and New, Create and Delete then float at the top of the viewport. With Create, a press on
a curve puts a new knot there, and the knot follows the pointer until the release. The curve keeps its shape. With
Delete, a press on a vertex deletes its knot and both handles, and a double press does the same with Create. A path
keeps two knots at least. A right press in the viewport changes the tool.

New deletes each vertex of the path. Each press then puts a knot after the last knot, with its handles on it. A drag
from the press pulls the handle after the knot to the pointer. The handle before the knot goes to the place across the
knot. The path stays open, and a press on its first knot closes it and picks Create again.

The deform keys of a path, a `boundingbox` or a clip follow its vertices through these edits, as in Spine. A vertex keeps
its offsets in each key where Create or Delete changes its place in the list, and a new vertex has none. New makes each
vertex new, and the deform keys of the attachment go. One undo takes back the vertices with the keys.

A path has two knots at least, and thus the first knot of New stays in the editor until the second. The knots of New have no weights, and
their places are in the axes of the bone of the `slot`.

In Edit Path, a press in empty space begins a box. At the release, the vertices of the path in the box become the
selection, and with Ctrl they join it. Edit Path again, Space or Escape turn Edit Path off and keep the selection.

## Edit Bounding Box and Edit Clipping

`Edit Bounding Box` and `Edit Clipping` of Spine edit the vertices of a `boundingbox` and of a clip with the same tools. Create
puts a new vertex on an edge, and Delete deletes one vertex. A polygon keeps three vertices at least. With New, each press
puts one vertex, and a drag moves a vertex. A double press deletes a vertex, and a press on the first of three or more ends
New. A press on New while it is on ends it too.

A clip has Inverse and Convex in the Inspector too, as Spine 4.3 has them. Inverse keeps the outside of the polygon, and
Convex cuts with the convex hull of the polygon.
