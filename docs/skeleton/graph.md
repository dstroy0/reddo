# The Graph

![The Graph with the curve of a rotation, and the buttons of the curves under it](../images/graph_curves.png)

## The rows

The tab Graph stands beside the tab Dopesheet, and one of them is on show. The Graph shows a curve for each value of
each timeline under the selected bones. With no selected bone, it shows the curves of each bone. The plot puts the
frame across and the value up.

The name of each row stands at the left after its dot. A property has one row for its curves, and a property with no
curve, such as Attach, has a row too. The events and the draw order with keys come last.

A press on a dot shows the curves of its row alone, and a second press hides them. With Ctrl, or with the right button,
the press turns the dot of its row, and each other dot stays. With Shift, each dot from the last press to this one goes
on. A press on a name selects its item, and a right press on a
key of the plot selects the item of the key.

The Graph shows the rows of each selected bone, or of each bone with no selection. A selected `slot`, attachment or
constraint shows its bone. The rows go in the order of the selection, and a drag of the name of a bone moves its rows up
or down. The Dopesheet has the same order and the same drag. The dots of selected bones come on by themselves.
With no selection the dots of a few bones come on, and with many bones only those of the first one.

Lock keeps the bones on show while the selection changes. Refresh shows those of the selection again, and the lock
stays. Select selects each bone on show, and the cursor goes to the statement of the first one.

## The filters

The filter button of the Graph opens a menu of the filters of Spine. The first four are Rotate, Translate, Scale and
Shear, each with its X and its Y. The others are Current tool, RGBA, RGB, Alpha, Attach, Deform, Event, Draw order, IK,
Transform, Path, Physics and Slider.

A press on a filter shows its curves alone, and Ctrl or Shift adds the filter or takes it away. Current tool shows the
bone transform of the tool of the main toolbar. Reset puts back each filter. Filter in the menu, or a right press on
the button, turns the filters on or off. The button shows red while a filter leaves curves out.

## The plot

Frame fits the plot to the selected keys, and Auto fits it to each curve on show at each read. The wheel zooms the plot
round the pointer. A right drag pans it, and Alt with a right drag zooms each axis apart. A right drag of
the names pans the rows up and down.

A press on a key of the plot selects it and shows its frame. With Ctrl the press adds the key to the selection, or
takes it out. A double press deletes the key. The Graph and the Dopesheet share one selection. A drag in empty room of the plot draws a box, and the box
selects each key of a curve on show that it holds. With Ctrl the box adds its keys to the selection.

The setting Drag to edit starts on. A drag in empty room then moves the selected keys on show, and a click ends their
selection. With the setting Jump to frame on, a click shows its frame too, and it starts off. With Jump to key
off, a press on a key leaves the frame on show as it is.

Ctrl+A selects each key of the curve of the last press on a key or a handle. A second Ctrl+A selects each key on show.

A drag of a selected key in the plot moves each selected key by whole frames, and with Shift by the move of the pointer.
Each curve on show of a selected key adds the rise of the pointer to its value. The value of a color or
of an alpha stays from 0 to 1. One undo takes back a whole drag. With Ctrl and Shift down at the press, the drag copies the
selected keys.

## Handles

A key on a bezier shows its two handles: the handle out of the key and the handle into the next key. A press on a
handle selects its key, and a drag moves the handle with the pointer, inside the step. The key takes a bezier of its
own, and its other curves keep the shape that their `time` gave them. The `time` keeps its curve.

The two handles of a key stay in one line, as Spine links them. A drag of one handle turns the other handle of the same
key with it, and the other handle keeps its place in its step. A key that is `separate` leaves its other handle where
it is. Alt at the press on a handle makes its key `separate` first, and Alt down again in the drag turns that.
Shift holds the handle on its line through its key, and changes its length alone. Ctrl with Shift changes the
length of the other handle of the same key by the same share.

The name of the curve under the pointer shows beside it, and the curve becomes the context curve, as in Spine 4.3. The
plot draws the context curve darker. Select All takes the keys of that curve first, and then those of each curve on show.
While a drag moves keys, a ring stands where the pressed key was.

## Scale and snap

A box stands round the selected keys of the curves on show where they stand at more than one frame. A drag of its left
or right edge scales the selected keys in time from the other edge, as one step of undo. The edge moves by whole
frames, and Shift frees it. An edge past the other edge puts the keys in the other order.

The axes buttons Left/right and Up/down of the Graph restrict a drag of keys to time or to value. One of them stays
on. With Snapping on, a drag that rises less than a press reaches keeps the values of its keys. The key of the press
takes the value of a key near it that the drag does not move. A key of its own curve comes first.

Shift and Alt together turn that key snapping off for the drag. A line across the plot stands at the value of a snap.

A move or a scale of keys can change the step of a key. The handle modes Value and Shape of the Graph then keep the
handles of its bezier. Value is the mode at the open. With Value, each handle keeps its part of the step, and thus it scales
across with the step. With Shape, each handle keeps its seconds from its key, inside the new step, and the key takes a
bezier of its own.

A new value of a key keeps the shape of the curves beside it, as in Spine 4.3. The handles of each step scale with its
rise, and the two handles of the key stay in one line. Where the key goes past the value of a key beside it, its two
handles go level.

## New keys

A new key between two keys with a bezier splits that curve, and the curve does not change. Between two keys with a
stepped curve it takes a stepped curve. Each other new key takes the curve of the setting Default curve: linear, stepped, bezier or
last chosen. The last one is the curve that a curve button or a preset gave last.

## Curves

The curve buttons Linear, Stepped and Bezier stand in a strip at the foot of the Graph. A press on one gives each
selected key that curve of its own, as one step of undo. Bezier gives the handles of a line, a third and two thirds
into the step, and Bezier on a bezier resets them so. A key with no curve of its own takes none for the curve of its
`time`. The button of the curve that each selected key has stands lit.

The last key of a timeline has no curve after it. Where the selection holds that key alone, the curve buttons change
the curve of the key before it, as in Spine 4.3. The lit button is then that of the same curve.

## Presets

The preset buttons of Spine follow the curve buttons. Each gives each selected key a bezier of its own, as one step of
undo. The handle into a key is in the curve of the key before it, and a preset moves it where that curve is a bezier.

| Preset | What it does |
|---|---|
| Automatic | The key takes the state `automatic`, or each selected key loses it where each has it. Each write points the two handles along the slope from the key before to the key after. A key at an end takes the slope to its one neighbor. |
| Separate | The key takes the state `separate`, or each selected key loses it where each has it. |
| Flat | The two handles of the key go level with the key. |
| Bounce | The handle out points at the next key, and the handle into the key points at the key before it. The key takes `separate`. |
| Ease out | The handle out of the key goes level with the key. |
| Ease in | The handle into the next key goes level with that key. |

Each preset but Separate, and each drag of a handle, ends `automatic`. Automatic and Separate stand lit where each
selected key has the state.

## Favor

The Favor slider of the Graph moves the selected keys, and each drag is one step of undo. Its middle keeps the values
of the keys, and a place past an end goes further. With no keys selected, a drag first keys each curve on show at the
frame on show, as Key shown does. Then it moves those keys. Its modes are those of Spine:

| Mode | The left end | The right end |
|---|---|---|
| Favor | Toward the key before the keys of a curve. A key further from that key moves more slowly. | Toward the key after them, in the same way. |
| Blend | The key before them. | The key after them. |
| Shift | Each key moves by the same amount, and the first key goes to the key before them. | The same, and the last key goes to the key after them. |
| Linear | Away from the line between the keys around them. | Onto that line. |
| Average (curve) | Away from the average of the keys around them. | Onto that average. |
| Average (frame) | Away from the average of the selected keys of its frame. | Onto that average. |
| Average (all) | Away from the average of the keys around the keys of each curve. | Onto that average. |
| Default | Away from the default of Spine, 0 and 1 for a scale. | Onto the default. |
| Setup | Away from the setup pose. | Onto the setup pose. |
| Store | Away from the curve in the store. | Onto the curve in the store. |

In Favor, Blend and Shift, a key with no key before it stays at the left end. A key with no key after it stays at the
right end. A press over other keys, or over keys that an edit moved, puts the slider at its middle. The heart does
the same.

## Store and Swap

Store of the Graph keeps the body of the active animation and each of its curves. The Graph draws each kept curve
dim behind the same curve on show, and a second Store lets the store go. Swap puts the kept body in place of the body
in the text, as one step of undo. The store then keeps the body that Swap replaced.

## Repeat

Repeat of Spine is the loop of the playback. With the loop off, the Graph shows the setup pose at the left of the first
key. The value of the last key stands at the right of the last key. With the loop on, the animation starts again after its
last frame, and its curves stand dim before and after it. Where the first and the last keys have one value and are
bezier keys, each shows the handle of the other. The arrow under frame 0 adds room before frame 0, and Auto goes off.
