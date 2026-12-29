# Weights

A weight says how much a vertex goes with a bone. A vertex with 50 on each of two bones goes half way between them. Thus an
image bends at a joint in place of a break.

![The Weights tool on the flag, with a disc at each vertex](../images/skeleton_weights.png)

Each bone has a color. The disc at a vertex has a slice for each of its bones. Here the vertices near the pole go with
`sway`, and the ends go with `end`.

## Weights in five steps

1. Select the mesh, and open the Weights pane with `G`.
2. Press Bind, then each bone, then Bind again. The first weights come from the distance to each bone.
3. Turn a bone with Rotate. The image bends, and the places with a bad fold show.
4. Press Smooth, or paint with Add and Remove, until the bend is soft.
5. Press Prune to take out the small weights. A game then has less work.

## The Weights pane

Weights in the strip of reddo opens and closes the floating Weights pane. Its list has the bones that the selected
attachment is bound to: a mesh, a path, a `boundingbox` or a clip. A linked mesh shows the weights of its parent. The
name of a bone is bright where the bone has a weight. With vertices in the selection, each bone shows its weight on
them, and `*` where they differ.

A press on a name selects the bone in the list, and Ctrl or Shift adds one. A press on the selected bone takes it out of
the selection. A press on the color of a bone locks it, and its weights then stay. The text keeps no lock. A drag of a
name moves the selected bones in the order of the list. A right press on a name selects that bone in the tree and the
viewport.

With several attachments in the selection, the list has the bones that all of them have, in the order of the last one.
The actions and the brushes work on each attachment, as one step of undo. A bone that the list does not have is gray in
the viewport.

With the Weights tool, each attachment of the selection has its own selected vertices, as in Spine 4.3. A press, a box
and Ctrl+A select vertices on all of them. A change then works on the selected vertices alone, and an attachment with
none stays as it is. Copy and Paste of the weights of vertices work on the last attachment.

## Bind

The button beside `Bones:` selects the vertices that have a weight on a selected bone. Copy takes the names of the
selected bones, or of each bone where none is in the selection. Paste binds those bones to the selected attachment. With
the Weights tool on and vertices in the selection, the two take the weights of the vertices.

Bind takes a press on each bone, in the viewport or the tree, and the bones stand lit. A second press on Bind, Space or
Escape binds them all as one step. With bones as the selection, Bind takes a press on the attachment. The first bones of
an attachment get their weights from Auto.

## The actions

- Remove takes the selected bones out. With no bone left, the attachment follows the bone of its `slot`.
- Auto gives new weights by the distance to each bone. Smooth brings the weights of close vertices nearer to each other.
  With vertices in the selection, the two change those alone.
- Prune shows the sliders Bones and Threshold, and the count of the weights that go. The list shows the weights that
  they give, and OK puts them in the text.
- Weld with All or `Overlapping` takes a press on another attachment, and that one gives its weights.
- Swap exchanges the weights of two selected bones. Update binds the bones again at their present pose.

New, Reset, Generate and Trace of Edit Mesh give a mesh other vertices. The mesh keeps its bones, and Auto gives the new
vertices their weights.

## The Weights tool

Weights in the toolbar, or G, is the Weights tool, and it opens the pane. The bones of the list have their colors in the
viewport. Pies draws a disc at each vertex with a slice for the weight of each bone, larger for a selected vertex.
Overlay fills the mesh with the colors of the bones by their weights. With Selected on, the discs are at the selected
vertices and at those with a weight on a selected bone. The overlay then shows each other bone in black.

With another tool on, a press on one of the three checks takes the Weights tool. The slider Influence limit is the most bones that a vertex can have with no problem. The disc of a vertex with more
bones has a red ring. Prune takes the smallest weights out.

A press with the tool selects a vertex or a bone of the list, and Ctrl adds it. A press on an edge with Shift selects the
edge loop. A press in empty space, Space or Escape takes the vertices out of the selection, and Ctrl+A selects each
vertex. A drag changes the weights of the selected
bones, and the writes of one drag undo as one step:

## The modes of the tool

- Direct adds to the weights of the selected vertices as the pointer goes up, and takes from them as it goes down. With
  no selected vertex, the drag draws a box. While Shift is down, the drag changes the weights more slowly. The slider
  Weight sets the weight, and while a drag changes the weights it shows the greatest one.
- Add, Remove and Replace are brushes. They work on the selected vertices, or on each vertex where none is in the
  selection. Strength is the most weight that the brush gives, and Size is its radius. Feather is the share of the size
  where the strength goes down to 0. Alt gives Remove for Add, and Add for Remove, and the pane shows that mode.

Ctrl+C copies the weights of the selected vertices, and Ctrl+V pastes them on as many selected vertices. With no
selected vertex, Ctrl+C copies the selected bones of the list, and Ctrl+V binds them to the attachment. The tool keeps
its selection while another tool is on. Where no attachment with weights is the selection, the tool selects its own again.
