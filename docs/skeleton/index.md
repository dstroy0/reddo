# The skeleton editor

reddo opens a `.skeleton` in its skeleton editor, reddo2d. The editor is a view of the text of the file, and each edit
writes that text.

## Setup mode and animate mode

The mode switch of Spine stands at the top left of the viewport: Setup and Animate. Animate mode shows the active
animation at the frame on show, from the frames of the bake. A press on the row of an animation in the tree makes it
the active animation, and goes to animate mode. Animate with no active animation makes the first animation active.
Setup goes back to the setup pose.

## The selection

A press on a bone outside the selection selects that bone alone, and a press on a selected bone keeps the selection.
A Ctrl press puts the bone into the selection or out of it, and moves no bone. Each selected bone is lit. A move of
the cursor to another statement ends the selection.

As in Spine 4.3, the viewport takes one kind of thing at a time. With bones as the selection, a press and a hover pass
over the attachments. With an attachment as the selection, they pass over the bones. Space, Escape or a double press
ends the selection, and the next press then takes either kind. A press with Ctrl still adds each kind to the selection.

Attachment Hover is a hotkey that a person holds. While it is down, the pointer takes attachments with bones as the
selection too. It has no keys at the start, and Preferences gives it some.

With no selection, a drag in empty space draws a box. It selects each bone whose origin is in the box, and each
attachment whose outline meets it. A drag with Ctrl draws a box from each place, a bone or an attachment too, and what
it takes joins the selection.

The middle button draws a box over a selection too. With the setting Middle mouse pans on, it pans the viewport, the
Dopesheet or the Graph instead. With a bone or an attachment selected, a drag from empty
space works on it. Page Up and Page Down go back and forward through the last selections. Ctrl and a digit keep the
selection as a group, and the digit alone selects the group again.

Ctrl with a press on a row of the tree puts it into the selection or out of it, for a row of each kind. Shift with a press
selects each row from the first selected one to it. Delete, Rename and Duplicate take the whole selection. Clean Up and
`Layered` of an animation take each selected animation, and each is one step of undo. `Export` takes each selected skin,
attachment and animation.

The tree lights each selected bone and attachment. A press with Ctrl on its row or on its image puts it into the
selection or out of it. So does a press on a vertex of its outline. Setup mode alone changes the attachments, and Shear
changes none.

After a press in the tree or in the viewport, Ctrl+A selects each sibling of the selection with its type. The next
Ctrl+A selects each node of that type. With vertices in the selection, Ctrl+A selects each vertex of the attachment.
After a press in the Dopesheet or in the Graph, it selects keys.

## Toasts and tips

An action that shows nothing by itself gives a toast, as in Spine. A toast stands at the foot of the viewport for two
seconds, with the action and the count of the things that it took. Copy and Paste give one, and so does Weld. Delete
gives one where attachment keys go with an attachment, and where an edge of Edit Mesh cannot go.

A rest of the pointer on a button of the view shows the name of its command, and its keys. A command with no keys shows
its name alone, and Keyboard Shortcuts lists it under that name. With Tooltips off, only F1 shows it.

## Floating panes

A press on a floating pane puts it over the other panes, and a drag of its title moves it.

A slider of a floating pane has its number in a box. A press on the number opens it with the number selected. Enter or
Tab puts the typed number into the slider, and Escape closes the box. `+`, `*` or `/` before a number changes the number
that the slider has. Up and Down step it by 1, and by a tenth with Shift.

### The keys of a dialog

![The checks of the Export dialog, with a line under the letter of each](../images/dialog_letters.png)

Alt with a letter turns a check of the dialog in front, as in Spine. A line under a letter in the name of the check
shows which one. A check takes the first letter of its name that no check before it has. A check has no key where
all its letters belong to others. Tab opens the first text box
where no box is open.

Export, Pack Settings, Texture Unpacker, Import PSD, Split and Find and replace have these keys. They go before a hotkey
with the same keys while the dialog is in front.
