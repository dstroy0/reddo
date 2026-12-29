# Skins

![The Skins view with the skin blue on, beside the flag that wears it](../images/skins_pane.png)

A skin is a set of attachments under one name. The same bones and the same animations then serve many characters or many
clothes. The skin `default` is always on, under the active skin.

The example `examples/tutorial/flag.skeleton` has the skins `blue` and `red`. The `slot` of the cloth has one skin placeholder,
and each skin fills it. `red` uses a linked mesh, and thus both have the same vertices and the same weights.

## Skins in five steps

1. Select the group Skins, and press New Skin in the Inspector. Give it a name with `F2`.
2. Press the visibility dot of the skin. It is now the active skin.
3. Select an attachment, and press New Skin Placeholder. It goes into the active skin.
4. Make the next skin, and make it active. A drag of an image onto the placeholder fills it for that skin.
5. Press the dots of the two skins in turn. The bones and the keys stay, and the images change.

Give each skin the same names of placeholders. An attachment key names the placeholder, and it then works in each skin.

## The active skin

Each skin in the tree has a visibility dot at the right of its row, as in Spine, and the skin `default` has none. A
press on the dot makes the skin the active skin. A press on the dot of the active skin leaves no skin active. The
viewport shows the frame on show in the active skin, with its skin bones and its skin constraints.

The bones and the constraints that the active skin names stand under its row, in the order of its keys. Each opened
skin shows them too. A skin that is not active and not open shows no rows under it, as a closed node of Spine.

## New Skin

A press on the group Skins picks it, and New Skin of Spine stands in the Inspector. New Skin puts the
block of a new skin into the text as one step of undo, and the cursor goes to its statement. The new skin takes the
name `skin`, or `skin` and the first number from 2 that no other thing has. Its block goes after the last skin. A
skeleton with no skin takes it before its first constraint, event or animation, else at the end.

## Skin placeholders

Under a slot come its attachments in the skin `default`, then its skin placeholders, as Spine shows them. The
placeholders of the `placeholder` statements come first. Then comes each other name that another skin gives an
attachment of the slot, once for all the skins. The attachment of the active skin stands under its placeholder. A
placeholder shows the skin icon before its name. A region or a mesh under a placeholder shows its `path`, the name of
the attachment in Spine.

With the view setting Show all skin attachments on, the attachment of each skin stands under the placeholder. Its row
shows the name of its skin first, then a slash. The active skin has a row there with no attachment too, and Set Parent
takes a press on it. The setting starts off. While it is off, the Dopesheet and the Graph
show no `deform` key of an attachment that only other skins have. With Only pinned skins of Preferences on, the setting
shows the attachments of the pinned skins and of the active skin alone.

A press on a `slot` picks it, and New Skin Placeholder of Spine stands in the Inspector. It puts a `placeholder`
statement after the statement of the `slot`, and the cursor goes to it. The new placeholder takes the name
`placeholder`, or `placeholder` and the first number from 2 that no attachment of the `slot` has.

## Skin bones and skin constraints

With a skin active, a press on a bone or a constraint in the tree picks it. A press on a bone in the viewport picks it
too. Add to Skin of Spine then stands in the Inspector. Add to Skin puts the chain at the end of a list of the active
skin: `bones`, or `ik`, `transform`, `path`, `physics` or `slider` for a constraint. The bone or the constraint takes `skin true`.
Both writes undo as one step.

Add to Skin then stays lit. Each press on a bone or a constraint in the tree, and on a bone in the viewport, adds it too.
A second press of Add to Skin, Space or Escape ends it.

A press on a bone or a constraint under the active skin lights its row, and Remove stands in the Inspector. Remove takes
its chain out of the list of the skin, and a list with no other chain goes with it. Where no other skin names the bone
or the constraint, its key `skin` goes too.

A bone or a constraint with `skin true` shows the skin icon of Spine at the right of its row. A press on the icon opens
each skin that names the record, and picks the record under each of them, as Spine does. The cursor goes to the
statement of the record. The skins stay open until the next press on a skin icon. Where no skin names the record, the
press does nothing.

Remove takes a bone or a constraint out of the skin of its row. After a press on a skin icon, Remove takes it out of
each opened skin. Remove shows with no active skin too.

A skin bone or a skin constraint is active only where the active skin names it, as in Spine. The view settings of the
tree for them in the Preferences are Hide skin bones and constraints and Show inactive skin bones. Both start off, as
in Spine. With Hide skin bones and constraints on, the tree shows no row for a bone or a
constraint that is not active. The bones under such a bone show no rows too. The rows under a skin stay.

With Show inactive skin bones off, the viewport, the Dopesheet and the Graph show no bone that is not active. A press or
a box in the viewport does not pick such a bone. The tree shows its name dim, with the setting on too. With it on, each bone is active, and its attachments show. The skin
still chooses the skin constraints.

## Merge of two skins

A skin that you drop on another skin gives it a copy of each attachment, and its bones and constraints. A skin
placeholder gives the attachment of the active skin alone. The pane Merge asks for the options first, which are those of
Duplicate. A copy replaces the attachment that the skin has for the placeholder, with its keys. A mesh that a linked
mesh has as its parent stays. The whole drop is one step of undo.

## Duplicate of a skin

A skin has its own pane of Duplicate, with the options that the skin has a use for. OK or Enter makes the new skin as one step of undo, and Cancel or Escape closes the pane
(`edit_duplicate.c`). The new skin has the attachments, the bones and the constraints of the source, and its block goes
where New Skin puts one. It takes the name of the source and the first number from 2 that no other thing has. A number at
the end of the name of the source gives way to the new one.

| Option | Shows for | What it does |
|---|---|---|
| Linked meshes | a skin with a mesh | the new skin has a `linkedmesh` of each mesh in place of a copy |
| Inherit deform | a skin with a mesh, while Linked meshes is on | the linked meshes move with the `deform` keys of their parents, and take no copies of the keys |
| Duplicate keys | a skin with `deform` keys | each `deform` key of the skin has a copy for the new skin in each animation |
| Rename attachments | a skin with an image | the `path` of each image has the name of the new skin and a slash before it, for art in a folder of the skin |

## The Animations pane and the Skins pane

Animations and Skins in the menu Window open and close two floating panes with the names of the skeleton. The buttons
of the title are New, Duplicate and Delete. A press on a name makes that animation or that skin the active one, and a
double press opens Rename. A right press selects the name in the tree, and the active one stays.

The pin beside a skin keeps the skin on show with the active skin. The pinned skins stand in a list at the foot of the
Skins pane. Where two of them have an attachment for the same `slot` and name, the active skin wins, and then the top
one of the list. A drag of a name changes the order.
