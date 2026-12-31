# The Scene

The Scene shows the room of a `.game` file as the game draws it, with handles over it. Its tab is at the top of the
middle, and Ctrl+1 shows it. An outline shows the room, and another one shows the view of the game.

![The Scene of a room with lights and shadows](../images/game_lights.png)

## Move the camera

| Input | What it does |
|---|---|
| the wheel | zooms at the pointer |
| a drag of the right or the middle button | moves the room |
| Ctrl+Alt with a left drag | moves the room |
| Alt with a right drag | zooms |
| the arrow keys | move the camera, and Shift makes it faster |
| `F` | frames the selection |
| Shift+F | follows the selection |

A press of the right button with no drag opens the menu of the Scene.

## Select

A press on the image of an instance selects it at the release. Where two images are over each other, the one in front
gets the press. The small square at the place of an instance is its handle, and a press there selects the instance at
once. A drag of the handle moves the instance.

A press on a light selects it too. A drag from another place makes a rectangle, and it selects each instance that it
touches. A selected instance has an outline, and each instance below it has one in another color.

| Command | Keys |
|---|---|
| Select All | Ctrl+A |
| Deselect All | Shift+D |
| Select Children | Shift+C |
| Invert Selection | Ctrl+I |
| Isolate Selected GameObjects | Shift+H |

Isolate shows the selection alone. The button Exit Isolation View at the top of the Scene ends it.

## The tools

The column at the top left has the tools. Each one draws its gizmo at the selection, and a drag of a part of the gizmo
writes the line of the `instance`.

| Tool | Key | What it changes |
|---|---|---|
| View | Q | moves the camera with the left button |
| Move | W | the place |
| Rotate | E | the turn |
| Scale | R | the two scales |
| Rect | T | the place and the scales, from the corners and the sides of the box |
| Transform | Y | the place, the turn and the scales together |

Beside the column stand two buttons. Pivot puts the gizmo at the place of the instance, and Center puts it at the middle.
Local takes the axes of the instance, and Global takes those of the room.

The gizmos have the colors of Unity: red goes across, green goes up, and the part under a press is yellow.

## Grid and Snap

The overlay beside the tools has the switch and the size of the grid, the snap to the grid, and the increments. Its button
opens the panel with each setting:

| Row | What it sets |
|---|---|
| Display Grid, Opacity | whether the grid shows, and how strong its lines are |
| Grid Size | the width and the height of a cell |
| Increment Snap | the steps of a move across and down. A move takes them while the switch of the increments is on |
| Position, Rotation | the place and the turn of the grid |
| Copy from Active Object | gives the grid the place and the turn of the selected instance |
| Reset to World | puts the grid back to the corner of the room, with no turn |
| Apply Last Custom | gives the grid the last place and turn that it had apart from the world |
| Align Selected | puts the selection on the grid: X, Y or All Axes |

| Command | Keys |
|---|---|
| Toggle snapping | `\` |
| Push To Grid | Ctrl+`\` |
| Align to Grid | Ctrl+Shift+`\` |
| Increase or decrease the size of the grid | Ctrl+`]` and Ctrl+`[` |
| Move the grid to the handle, or to the selected instance | Ctrl+`;` and Ctrl+`'` |
| Turn the grid to the handle, or to the selected instance | Ctrl+Shift+`;` and Ctrl+Shift+`'` |
| Put the grid back to the world | Ctrl+`/` |

## View Options

The overlay at the top right turns the light of the Scene on and off. The next switch shows the rows that the eyes of the
Hierarchy hide, with their count. The last button opens a row for each kind of gizmo:

- Instances, Lights, Shapes and Camera
- Colliders, Bones and Joint Limits, which show the masks and the ragdolls
- Selection Outline.

## Shapes

An object can have a freeform or a mesh light, or a shadow caster of the source `shape_editor`. The Scene then shows the points
of the shape. A drag moves a point, a press on an edge adds one, and Delete takes the selected point out.

## Light batches

`Light Batching` of the menu Window shows the light batches of the frame in the Inspector. A batch is a run of layers with
the same lamps and the same casters. A press on a lamp shows its tiles and its edges over the frame.
