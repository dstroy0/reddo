# The tree

![The tree with a search for `art`, and the properties of the selected bone](../images/skeleton_tree.png)

## The rows

The tree is the Hierarchy at the left of the window. The Inspector at the right has the properties of its selection. Each root bone comes first, in the order of the file.
Under a bone come its slots, then its child bones. The groups Skins, Constraints, Draw Order, Events and Animations
follow, each with its records under it.

The row whose statement holds the cursor is lit. A press on a row puts the cursor on its statement, and thus a press on a bone's row selects the bone in
the viewport. The wheel scrolls the rows.

A row with rows under it has an arrow, and a line goes down from the arrow through those rows. A press on the arrow
closes or opens the row. A right press anywhere on the row closes or opens it with each row under
it, as in Spine. The buttons Expand and Collapse at the top of the tree take the selected rows and each row under them.
With no selection, and at a double press, they take the whole tree, and Expand then leaves the skins as they are.

While Auto scroll is on, a selection in the viewport opens and scrolls the tree to its row. A right press on that button
scrolls to the selection at once. A right press on an annotation selects its node with no scroll. Alt with Left
collapses, and Alt with Right expands. Alt with Up and with Down select the row before and the row after
(`skeletonview_tree_bar.c`).

A press on the arrow with Alt gives each row under it the same state, as in the
Hierarchy of Unity. A press on a bone in the viewport opens the rows over it, and the tree scrolls to its row. A row
stays closed over an edit of the text while its name and the rows over it stay.

The tree reads the text again at each new bake. A text that does not read keeps the tree of the last text that did.

## The buttons of a node

A selected node of the tree has three buttons at its name in the Inspector: Duplicate, Rename and Delete, as in Spine.
`Ctrl+D`, `F2` and `Delete` do the same, and a double press on a row of the tree opens Rename. Each works on every
selected node, of any type. OK or Enter makes the change as one step of undo. Cancel or Escape closes
the pane.

The select buttons stand at the left of the three, one for each type of node that the selection belongs to or uses. A
press selects those nodes:

- the `slot` of an attachment, and the bone of a `slot`
- the constraints of a bone or a `slot`, with a button for each kind, and the skins that name a bone or a constraint
- the bones and the target of a constraint
- the slider constraints of an animation
- the source of a linked mesh, and the linked meshes of a mesh.

## Duplicate, Rename and Delete

- **Duplicate**: a copy takes the name of its source and the first number from 2 that no other
  thing has. A bone takes what is under it with it, and the keys of it. The copies become the selection. A node with no
  option takes its copy at once, with no pane. A root bone takes no Duplicate.
- **Rename**: each statement and each key that names the node takes the new name. The pane asks
  for each selected node in turn. It stays open where another thing of its kind has the name. Things of different kinds
  can have one name, and a name can have blanks, as in Spine.
- **Delete**: what names the node goes too. The pane shows the count of the constraints, the
  linked meshes and the attachment keys that go. The weights of a bone go to the other bones of each vertex. The first
  root bone and the skin `default` take no Delete. A selected key of the Dopesheet takes the key `Delete` first. With
  Keep current attachment, the attachment of the active skin goes to the `slot` of a deleted skin placeholder, and
  the others go.

The pane shows only the options that the nodes have a use for. An option that is on stays on for
the next pane.

| Option | Shows for | What it does |
|---|---|---|
| Delete placeholders | Delete of a skin that alone fills a skin placeholder | the placeholder goes too. Else it stays as a statement `placeholder` |
| Rename slot | Rename of a bone with a `slot` of the same name | the `slot` takes the new name too |
| Rename attachment | Rename of a `slot` with an attachment of the same name | the attachment takes the new name too |
| Keep image path | Rename of an image of the skin `default` | the `path` keeps the image. Else the new name gives the image |
| Duplicate keys | Duplicate of a constraint or an attachment with keys | the copy takes copies of the keys |
| Duplicate constraints | Duplicate of all the bones of a constraint | the constraint takes a copy that uses the new bones |
| Duplicate bones and targets | Duplicate of a constraint | the bones and the target take copies too |

The end `.png`, `.jpg` or `.jpeg` goes from the new name of an attachment, as in Spine 4.3.

## Folders

The slots, the skins, the constraints, the events and the animations can stand in folders, as in Spine. A folder is a part of the
name before a slash: the event `attacks/reload` is `reload` in the folder `attacks`. A folder can stand in a folder. No
statement makes a folder, and thus a folder with no record in it does not stay.

New Folder of the Inspector puts the selected records into a new folder beside them, and asks for its name. A name with
a slash makes a folder in a folder. The other edits of a folder work on each record in it:

| Edit | What it does |
|---|---|
| Rename | gives the folder a new path, and each key that names one of its records follows |
| Duplicate | copies the records into a new folder, where they keep their names |
| Delete | deletes the records |
| New Skin, New Event, New Animation | puts the new record into the folder |
| Reset | puts the constraints of the folder in the order that fits them, in setup mode |

A press of the middle button on a folder selects the records in it. A double press selects those of its folders too. A
double press of the middle button on a bone selects each bone under it.

A drag puts a skin, an event, an animation or a folder onto a folder, or onto a record in it. A drop on the group takes
it out of its folders. A constraint goes into the gap that shows a line. At the end of a folder the gap is in the folder,
and with the pointer further left it is outside.

A bone, a constraint or a folder of constraints drops on a skin, and a skin drops on each of them. The skin then takes
the record, as Add to Skin does. The skin `default` takes none.

The constraints keep the order in which they apply. A constraint between two others of a folder parts the folder, which
then shows twice. A drag of a folder of constraints takes each of them to the gap, in their order.

The Animations view and the Skins view show the folders as the tree does. A right press expands or collapses a folder in
both places. The pin of a folder pins each skin in it, and takes the pins off where each one has a pin.

A drag can begin on a name of the Skins view, and it can end there. Thus a skin goes from the view into a folder of the
tree, or onto a bone. A bone or a constraint of the tree drops on a skin of the view, and one skin drops on another.

## Names

A name of the tree can start with the name of the skeleton and a slash. With Hide skeleton names on, an ellipsis shows
in their place. With Delete confirmation off, Delete asks nothing, and Shift with Delete still asks. With Double click
shortcuts off, a double press is two presses in the whole editor.

With the view setting Hide skin names on, a name of the tree can start with the name of the active skin and a slash. An
ellipsis then stands in their place, as in Spine: `girl/head` shows as `...head` while the skin `girl` is active. The
setting starts off.

### Color tags

![A tree with color tags in the names of two bones and an animation](../images/color_tags.png)

A name can hold color tags, as in Spine. The view draws the text after a tag in its color, and leaves the tag out. The
tree, the Dopesheet, the Graph, the Animations view and the name tags of the viewport show the colors.

| Tag | Color |
|---|---|
| `[RED]` | a color by its name |
| `[#RRGGBB]`, `[#RRGGBBAA]` | a color by its hex digits, with its alpha as the last two |
| `[]` | the color before the last tag |
| `[[` | no tag, but one bracket |

The names of the colors stand in large letters: `BLACK`, `BLUE`, `BROWN`, `CHARTREUSE`, `CLEAR`, `CORAL`, `CYAN`,
`DARK_GRAY`, `FIREBRICK`, `FOREST`, `GOLD`, `GOLDENROD`, `GRAY`, `GREEN`, `LIGHT_GRAY`, `LIME`, `MAGENTA`, `MAROON`,
`NAVY`, `OLIVE`, `ORANGE`, `PINK`, `PURPLE`, `RED`, `ROYAL`, `SALMON`, `SCARLET`, `SKY`, `SLATE`, `TAN`, `TEAL`,
`VIOLET`, `WHITE` and `YELLOW`. Text in brackets that names no color shows as it is.

A tag is a part of the name. The file, an export and a game have the name with its tags, and Rename shows them.

## Filters

The button of the filters at the top of the tree opens a menu with the types of nodes. A press on a type shows that type
alone, and with Ctrl or Shift it shows or hides the type. Reset shows each type. The button has a red ground while a filter takes
a type out, and a right press on it turns the filters on or off. The buttons Bones, Slots and Attachments show or hide
those nodes.

A node that the filters take out leaves its rows in the tree. With the bones out, Draw Order goes, and the slots stand in
the draw order, where a drag moves them. With an attachment out, a press on it in the viewport selects its `slot`
(`skeletonview_tree_filter.c`).

## Search

The search box over the tree finds nodes by their names, without case. Enter or a press on the box opens it. `*` in the
text is any characters, `?` is any one character, and `\` before one of them takes the character itself. A text with
`/` at both ends is a regular expression.

The tree dims each node that does not match the text. Enter, F3 or the next button selects the next match, and Shift with
the key or the previous button selects the one before. Escape clears the search. With Text search filters on in the menu
of the filters, the tree shows the matches alone.

## Find and replace

The button at the right of the search box opens the pane of Find and replace. It looks at the names of the nodes, or at
the paths of the images. Its options are Match case, First occurence, Regular expression, Unused and `Missing images`. Its
scopes are Entire project, Tree selection and Current skin. A press on a type takes that type alone, and with Ctrl or
Shift it turns the type.

A find looks at the name of a record after its folders. With `Show folders` on it looks at the folders too, and a
replace can change them.

The matches stand at the right of the pane, each with its new name. A press on a match turns its check. A green arrow
says that the new name can go, and a red one says that it cannot. Select or Mod and Enter selects the matches in the
tree. Replace or Enter puts the new names as one step of undo, and Escape closes the pane. With Regular expression, `$1`
in the new text is the first group of the match.

## The image of a row

A rest of the pointer on a `slot`, a region or a mesh shows its image beside the tree, and the viewport shows its
attachment. While the image shows, each other row shows its image at once. F1 shows the image with no rest. With the
setting Tooltips off, F1 alone shows it.

## Drags

A drag of a row begins a quarter of a second after its press. While the pointer is over or under the tree, the tree
scrolls that way. The wheel scrolls the tree in a drag too, and a right press closes or opens a row
(`skeletonview_tree_drag.c`).
