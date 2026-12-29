# The Hierarchy and the Inspector

![A selected instance in the Scene, with its row in the Hierarchy and its values in the Inspector](../images/game_inspector.png)

This page is for a `.game` file. For a skeleton, see [the tree](../skeleton/tree.md).

## The Hierarchy

The Hierarchy shows the room with its layers, its lights and its instances. A press on a row selects it. An arrow opens or
closes a row, and with Alt each row under it too.

- A drag puts an instance under another one, or between two others. The instance stays at its place in the room. A drag to
  the end takes it out of its parent.
- The eye of a row hides it in the Scene. The hand of a row keeps a press in the Scene off it. The game does not change.
- `F2` gives an instance another name, and the `parent` of each child follows.
- Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+D copy, cut, paste and duplicate an instance with each instance below it.

## The menu GameObject

| Command | Keys | What it does |
|---|---|---|
| Create Empty | Ctrl+Shift+N | an instance of a new object, at the middle of the view |
| Create Empty Child | Alt+Shift+N | the same, under the selection |
| Create Empty Parent | Ctrl+Shift+G | a new instance over the selected ones, at the mean of their places |
| Light | | a freeform, sprite, spot or global light |
| Center On Children | | the instance goes to the mean of its children, which stay |
| Make Parent, Clear Parent | | puts the selection under the active instance, or takes it out |
| Set as Default Parent | | a new instance goes under this one |
| Set as first sibling, Set as last sibling | Ctrl+= and Ctrl+- | the place among the siblings |
| Move To View | Ctrl+Alt+F | the instance goes to the middle of the Scene |
| Align With View | Ctrl+Shift+F | the same, and its turn becomes 0 |
| Align View to Selected | | the Scene goes to the instance |
| Toggle Active State | Alt+Shift+A | turns `active_self` |

The menu Component adds a Light 2D, a Shadow Caster 2D or a Composite Shadow Caster 2D to the object of the selection. One
undo takes each command back.

## The Inspector

The Inspector shows a section for each statement of the selection: the instance, its object, its light and its selected
point. With no instance selected it shows the head of the game and the layers of the map.

- A press on the head of a section closes or opens it.
- A press on a row opens its value. Enter writes the value into the text, and Escape leaves it.
- An empty value takes the key out, and the default comes back.
- With several instances selected, the rows are those of the active one, and a change goes to each of them.
- The rows of a layer change the file of the map.

[The game format](../reference/game_format.md) gives each key, its values and its default.
