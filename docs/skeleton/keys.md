# Keys

![The key buttons: orange for a rotation that no key holds, and green for values with no key](../images/key_buttons.png)

## The key buttons and Auto Key

In animate mode a key button follows each tool of the main toolbar, and Auto Key follows the axes. A key button is
green where the lit bone has no key of its tool at the frame on show. It shows red where the bone has a key there,
and yellow where the bone has a change of the tool that no key holds.

A drag of a bone in animate mode poses the frame on show, and moves the bone by the tool. No key holds the move: the
bone and its art move, and the text stays. The first move reads the text and the art once, and each move then draws
the frame with the changes. A change of the frame on show loses it, and so does a change of the
mode.

A press on a key button keys its tool on the lit bone, with its values at the frame on show. K keys each change. The row
of a bone in the tree has an orange key button while a change of its transform waits. A press on it keys that bone alone.
With Auto Key on, each move of a drag keys its change, and one undo takes back the whole drag.

## Key Shown

Key shown, in the bar of the Graph, or Ctrl+Shift+L, keys what the Graph or the Dopesheet shows. Each bone with a key
on show takes a key of the tool of that key, with its values at the frame on show. Thus the keys hold the pose of that
frame. A key of a slot or of a constraint keys nothing. One undo takes back all of the keys.

Key Shown Hold of the menu Skeleton does the same. Where a new key has the values of the key before it, the curve from
that key to the new one is then linear. Thus the value holds between the two. The command has no hotkey at the start.

## Where a key goes

A key goes into the body of the active animation at the time of the frame on show. A turn, a place and
a shear key their difference from the setup pose, and a scale keys its share of the setup scale. Translate, scale and
shear key x and y together. A key of the same timeline of the bone at that frame gives its place, its time and its
curve to the new key. Else the new key joins the keys of its time, or comes under a new `time`.

## The keys of animate mode

These are the keys of animate mode at the start, as in Spine. In setup mode `F` frames the selection, and the others do
nothing:

| Keys | What they do |
|---|---|
| `D`, `A` | play forward or backward, and stop |
| `Q`, `E` | go to the first frame, or to the last key |
| `W`, `S` | go to the next key, or to the key before |
| `R`, `F` | go to the next frame, or to the frame before |
| `Shift+R`, `Shift+F` | go ten frames forward or backward |
| `Ctrl+R` | turn the loop on or off |
| `L`, `Ctrl+L` | key the picked tool, or each transform, of the selected bones |

`H` shows or hides each bone and `slot` of the selection in the viewport, in both modes.
