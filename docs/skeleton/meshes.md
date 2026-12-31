# Meshes

A mesh is an image on triangles. Each vertex can move, and the image bends with them. Use one for cloth, hair, a face or a
body that must not break at its joints.

![The mesh of the flag, with its hull, its inner vertices and its triangles](../images/skeleton_mesh.png)

The hull is cyan, and the inner vertices are orange. The triangles between them come by themselves. This is
`examples/tutorial/flag.skeleton`.

## Make a mesh in six steps

1. Select the region in setup mode, and press Mesh in the Inspector. It becomes a mesh with four vertices.
2. Press Edit Mesh. Trace makes a hull round the pixels, and Generate puts vertices inside.
3. With Create, add vertices where the image must bend: some at each joint, and few at the other places.
4. Press Edit Mesh again to end it.
5. Bind the mesh to its bones in [the Weights pane](weights.md), or move its vertices with [deform keys](deform.md).
6. Turn the bones, and look for places where the image folds. More vertices or softer weights help there.

A mesh with few vertices costs less in a game. [Metrics](panes.md) counts them.

## From a region to a mesh

While a region of an image or a mesh is the pick of the tree in setup mode, Mesh of Spine stands in the Inspector. It is
lit for a mesh. A press turns the region into a mesh with a vertex in each corner, or the mesh back into its region. A
region with no `width` and no `height` takes the size of its image from the last bake. The change is one step of undo.

A region of shapes has no image, and thus no Mesh. A mesh that a linked mesh uses stays a mesh.

The `width` and the `height` of a mesh are the size of its image. Mesh and each edit of Edit Mesh write them. Where the
last bake finds an image larger than that, the viewport asks the question of Spine, in setup mode.

Yes scales the texture coordinates from the middle of the image, and the image contents keep their size. No leaves the
mesh as it is, and the image contents grow with the image. Each answer writes the new size, as one step of undo. Enter
is Yes, and Escape is No.

A mesh has Wireframe, Edit Mesh, Freeze and Reset after Mesh. Wireframe draws the edges and the vertices of the mesh also
while it is not the selection. Freeze sets the rotation to 0 and the scale to 1, and the vertices stay. Reset puts each
vertex where its UVs lie on the image. The weights and the deform keys of the mesh go.

## The selected mesh

A picked mesh is the selection of the viewport, with its edges and its vertices over the frame. In setup mode, Rotate,
Translate and Scale work on the whole mesh from a press in empty space. Rotate and Scale also change the rotation and
the scale of its statement. A drag of a vertex moves the selected vertices with each tool.

Ctrl and a press on a vertex put it into the selection or out of it. Ctrl and a drag in empty space select the vertices
in a box. The tools then work on the selected vertices alone, and the rotation and the scale of the mesh stay. Space,
Escape or a press in empty space deselect the vertices.

## Linked meshes

New Linked Mesh stands after Reset. The linked mesh goes after the mesh, in the skin of the mesh, and has its image. The
`slot` then shows the linked mesh. A linked mesh has New Linked Mesh and Inherit timelines, which turns `timelines`. The
vertices of a mesh with a linked mesh, and those of a linked mesh, have a ring. A change of one vertex changes the parent
and each linked mesh of it.

## Edit Mesh

Edit Mesh turns the edit mode of Spine on, and Edit Mesh again, Space or Escape turn it off. Modify, Create, Delete, New,
Reset, Generate and Trace then float at the top of the viewport. The options Triangles, Dim, Isolate and Deformed stand
under them. The hull is cyan, and the manual edges are orange. With Triangles on, the automatic edges are gray and dashed.

Modify moves the selected vertices, and they stay inside the image. Create puts a new vertex at a press. A drag from a
vertex makes a manual edge to the vertex at the release, or to a new vertex there. Shift takes no vertex, and keeps the
edge level or upright. Delete deletes a vertex or a manual edge. An inner vertex that the smaller hull leaves outside
goes into the hull.

A double press on a vertex deletes it, and Ctrl puts a vertex into the selection or out of it. A press in empty space
begins a box, and the Delete key deletes the selected vertices. A right press in the viewport changes the tool.

New makes a new hull from the vertices that the user presses. A press on the first of three or more closes the hull, and
so does New again. The mesh of the file stays until then. Reset leaves a vertex in each corner, and Generate adds
vertices. New, Reset, Generate and Trace take away the weights and the deform keys.

With Modify, a press on an edge of the hull or on a manual edge selects its two vertices. Shift also selects each next
edge in a line with it, as the edge loop selection of Spine does. Ctrl adds them to the selection.

With Deformed off, the viewport shows the whole image, and a move of a vertex changes its UVs alone. With Deformed on, it
shows the mesh as it looks outside of the edit mode, and a move changes the place of the vertex too. A side of the image
near the vertex of a drag is then a gray line. Dim makes the image faint, and Isolate hides each other attachment.

## Trace

Trace makes a hull around the pixels of the image, and it cuts off no pixel. Its settings float under the options. Detail
gives the count of the vertices, and Concavity gives the priority of a concave area. Refinement gives the count of the
tries for the least area.

A pixel with an alpha under Alpha threshold does not count. Padding adds space around the image
in pixels. Each change of a setting makes the hull again, and Refresh makes another hull with the same settings.

With several attachments in the selection, Mesh, Wireframe, Freeze and Reset work on each of them as one step of undo, as
in Spine 4.3. Trace then stands in the place of Edit Mesh. It makes the hull of each mesh from its own image, and its
settings float at the top of the viewport.

## Soft selection

Mesh Tools in the menu Window opens and closes the floating Mesh Tools pane. With Soft selection on, a change of the
selected vertices takes the vertices near them along. It works for a mesh, a path, a `boundingbox` and a clip, with
Rotate, Translate and Scale, and with each mode of the Weights tool. A near vertex stands between cyan and dark blue by
its share of the change.

- Size is the radius round each selected vertex. A drag of the slider shows it as a ring in the viewport.
- Feather is the part of the size, from the edge in, where the share goes down to 0. At 0 each vertex inside the size
  takes the whole change.
- With Hull vertices off, the vertices of the hull of a mesh stay. The inner vertices then move and the shape does not.

Ctrl and Alt with a press take a vertex out of the soft selection, and the next such press gives it back. A box with
Ctrl and Alt takes each vertex in it out. The next selection starts with none of them out.

## An image that grew

An image editor can make the image of a mesh larger, to draw more at its sides. The pane Image resize then asks whether to
scale the texture coordinates. With Yes the picture keeps its size on the mesh, and the new sides lie outside it. With No
the mesh shows the whole new image in the old shape. The vertices, the weights and the deform keys stay in each case.
