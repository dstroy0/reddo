# The Dopesheet

![The Dopesheet with the keys of a bone, and its open row with the keys of the rotation](../images/dopesheet_rows.png)

## The rows

Under the controls, the ruler of the frames stands over the keys of the animation. The first row is
the overview, with each key. Each key stands at its frame: its time at the `fps`, rounded.

A row follows for each bone with keys, as in Spine. The keys of a `slot` and of its attachments go under the bone of the
`slot`. The keys of a constraint go under its first bone. The rows of the events come after the bones, and Draw Order
comes last.

The mark at the left of a bone expands it, and a row of each of its timelines follows it. The words of a row are those
of Spine, as in `Rotate` and `Attach: mouth`, with the item after the colon. A deform row and a sequence row have the
`slot` and the attachment there. A collapsed bone shows each key under it. An expanded bone shows only the keys that
several of its rows have at one frame.

The icon of the bone stands before the name of a bone. The icon of the type of the keys stands before each other row, in
the color of the keys. The rows of the Graph have the same icons.

Each type of key has a color of its own, as in Spine. Rotate is green, Translate blue, Scale red and Shear yellow. Keys
of several types at one frame of the overview or of a bone are white. A selected key has a ring round it, and the line
to its next key takes the color of the ring. A curve of the Graph has the color of its keys. The curves of a color key
take the red, the green and the blue that they key.

A line joins two keys of a timeline whose values change. The line is straight for linear, dotted for stepped, and bent
for bezier. Two keys with one value have no line, and neither do keys with no transition, such as Attach. An expanded
row stays expanded at each new bake.

## The bar

The bar of the Dopesheet holds the same lock, Refresh, Select, Key shown and filter button, and each acts on the
Dopesheet. The rows follow the selection as those of the Graph do, and a selected event shows its own row. Draw Order
shows with a selected `slot` or attachment, with Draw Order as the selection, and with no selection.

The cursor on the statement of a bone, a `slot` or a constraint selects it, as a press on a bone selects it in Spine.
The cursor on the statement of an animation selects none. A cursor on a key or another line keeps the rows. The filters
of the Dopesheet stay apart from those of the Graph. The Dopesheet shows the keys of a timeline where its mask holds a
filter of one of its curves. The overview shows the keys of the rows on show.

## Selection

A press on the ruler shows its frame. A press on a key selects it, shows its frame, and puts the cursor on its statement.
A press on a key of the overview or of a record selects each key under it, as in Spine.
The wheel scrolls the rows.

A press on the name of a row selects its item in the tree, as in Spine. The name of the animation selects the animation.
The name of a bone selects the bone, and the name of a timeline selects its item. With Ctrl, the press puts the item
into the selection or out of it. The name of a bone transform picks its tool too. A right press on the name of a bone
expands or collapses it.

With the lock on, a press on a key selects its item, and the rows stay.

A press with Ctrl adds a key to the selection, or takes it out of the selection. Ctrl+A selects each key of the row of
the last press on a key. Where the selection holds each of them, Ctrl+A selects each key on show. A drag in empty room
draws a box, and the box selects each key whose frame and row it holds. With Ctrl the box adds its keys to the
selection. With Ctrl down before the press, a drag that starts on a key draws a box too.

Select Previous Keys selects the key before each selected key on its timeline, in place of the selected keys. A selected
key with no key before it leaves the selection. Where no selected key has one, the selection stays.

A click in empty room of the Dopesheet shows its frame, and so does a press on a key. The settings Jump to frame and Jump
to key turn each of them off.

A quick release leaves no box. A pause before the release keeps the box round the keys that it holds. With the setting
Box select pause off, a quick release keeps the box too.

Ctrl keeps the
boxes before it, and a box without Ctrl takes their place. A drag of an edge of a kept box scales the selected keys in
time from its other edge. The keys move by whole frames, or with the pointer with Shift. With
Ctrl the keys keep their distances, and a drag past the other edge reverses them, as in Spine.

A press on a key outside the selection, Ctrl+A, a delete and a move of the keys end the kept boxes.

Space, Escape and a double press in the viewport end the selection of a bone, and the Dopesheet then shows each row.

## Moves, copies and deletes

A drag of a selected key moves each selected key by whole frames, no earlier than 0. With Shift the keys move with the
pointer, and their times take four places after the point. Ctrl and Shift at the start of the drag copy the keys, and
the copies move. A double press on a key deletes it, and Delete deletes the selected keys.

The draw order has one row, Draw Order, after the records. It shows with no selection, with a `slot` as the selection
or with Draw Order as the selection. A key of it moves, copies and leaves as one, with each of its statements.
Each event with a key has one row there too. It shows with no selection, or with that event as the selection.

Each edit of the keys writes the body of the animation again. The keys go in the order of their times,
and a `time` leads each time with keys. Two keys at the same time share one `time`, with the curve of the first of
them in the file. A `time` with no key after it goes. The lines under a key move with it. One undo takes back a whole
drag.

## Shift, Offset and Adjust

Alt in a drag of keys is Shift of Spine: the keys after the moved keys move with them. Only a timeline with a
moved key changes, and its keys after its first moved key move. They keep their values and stay out of the
selection. Alt let go in the drag puts them back. In the Graph, Alt with Shift or Ctrl does not carry them.

Ctrl and Alt in a drag of keys are Offset of Spine. The loop is the loop range where it has both ends. Else it goes
from 0 to the last key of the animation. A timeline loops where it has a key at each end of the loop, with the same
values. Its selected keys inside the loop move inside it, and a key that passes an end comes back in at the other
end. Its key at the end stays, and its keys outside the loop stay.

Where its key at the start moves away, a new key goes at the start. The new key and the key at the end take the value
of the loop at its end, and thus the loop stays whole. A selected key of another timeline moves as in a drag. Offset in a
second drag starts from the keys as they are, and a key at the start that it made stays.

Shift, Offset and Adjust stand in the strip at the foot of the Dopesheet. A press turns each on or off, and each is
lit while it is on. While Shift is on, each drag of keys in the Dopesheet carries the keys after them, as Alt does. While Offset is
on, each drag moves the keys inside the loop, as Ctrl and Alt do. Offset goes before Shift.

Adjust turns Auto Key off as it comes on, as in Spine 4.3.

While Adjust is on, a drag of a bone in animate mode with Rotate, Translate or Scale changes keys. It changes the
selected keys of the timeline of its tool on that bone. Each of those keys takes the change of the drag, as a key button gives the values
of a key. Keys of 0, 50 and 85 with a turn of 15 become 15, 65 and 100. One undo takes back the drag. Where no
selected key is on that timeline, the drag is a change that no key holds, as with Adjust off.

## Copy and paste of keys

Ctrl+C copies the selected keys, each with its statement and its curve. Ctrl+X copies them, then deletes them.
Ctrl+V pastes the keys at the frame on show, and each keeps its time from the first of them. A key of the same
timeline at that time goes, and the pasted keys become the selection. A pasted key keeps its curve. Where the first
key at its time has another curve, the pasted key takes a curve of its own.

Paste Keys Hold of the menu Skeleton pastes the same keys. Where a pasted key has the values of the key before it, the
curve between the two is then linear. The command has no hotkey at the start.

Copy, Cut, Delete and Paste in the strip at the foot of the Dopesheet do as Ctrl+C, Ctrl+X, Delete and Ctrl+V do. A paste puts a
key of the transform of a bone onto the bone of the selection, as Spine does. It puts a key of the attachment or the
color of a `slot` onto the `slot` of the selection. A deform key goes onto the attachment of the selection, and so does
a sequence key. Each other key stays on its own record, and so does a key where the selection is of another kind.

Keys of one bone go onto each selected bone. Keys of several bones go onto the selected bones in the order of the
selection. Those of the first bone of the copy go onto the first one. Where each selected bone gave keys itself, each key
goes back onto its own bone. The keys of slots and of attachments go the same way, in the order of the skeleton.

A key that its new place cannot take stays out, and the toast counts the keys that went in. An attachment takes a deform
key where it has a vertex for each offset, and a sequence key where it has a `sequence`. A bone with X and Y of a
transform apart takes no key that has them as one, and the other way round.

An edit of the text from outside the editor, such as an undo, keeps the selection on its keys. A key keeps its
selection where its record, its timeline and its frame stay. Where the edit keeps the count of keys, a selected key
that moved keeps the line of its statement.

## Zoom and pan

With no zoom, the ruler shows the whole animation, and 30 frames at least. Thus a short animation keeps room for its next
key.

The wheel over the ruler of the Dopesheet zooms its frames round the pointer. The view shows 2 frames at least. At most
it shows 100 frames, or two times each frame of a longer animation. The wheel over the rows scrolls them.

A right drag pans the frames left and right, or the rows up and down, as Spine pans them. The first pixels of the drag
choose one of the two. Alt with a right drag to the right zooms in, and to the left it zooms out.

Current in the bar is lit while it is on. While it is on, the frames
follow the frame on show in a playback. Where that frame leaves the view, it goes to its left edge.

## The view settings

The view settings of the Dopesheet are Toolbar, Rows and Sync. Toolbar and Rows start on, and Sync starts off. With
Toolbar off, the Dopesheet shows no bar and no strip at its foot, and its rows take that room. With Rows off, it shows
no names, and its keys take the whole width.

With Sync on, the foot shows the Graph in its top half and the Dopesheet in the half under it. The Dopesheet shows the
rows of the curves on show in the Graph alone, and it shows no lock and no filter button. A zoom or a pan of either
view moves the frames of each, and thus a frame stands at one place across the two. Rows then hides the names of each
half. A press or a turn of the wheel in a half puts its view on show for the keys. Sync off gives back the tabs.

The setting Sync mode says which view the other one follows, as in Spine 4.3. With `graph`, the Dopesheet follows the
curves of the Graph. With `dopesheet`, the Dopesheet keeps its rows, its lock and its filters. A key that it selects
shows the curves of its timeline alone in the Graph.
