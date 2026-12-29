# Animations and playback

![The Playback pane over the viewport, and the Dopesheet at the foot](../images/playback_pane.png)

## New animations

New Animation in the Inspector puts an animation at the end of the text while Animations is the selection. The new
animation becomes the selection and the active animation. A double press on Animations, Events or Skins makes a new one
too, as in Spine.

## The active animation

Each animation in the tree has a visibility dot at the right of its row, as in Spine. A press on the dot makes the
animation the active one, and the selection stays. A press on the dot of the active animation leaves none active. The
viewport then shows the setup pose.

## The controls

In animate mode the Dopesheet stands in the tab Animation of the foot, under the main toolbar. Its controls of the playback are those of
Spine. They go to the first frame and to the frame before. They play backward and forward, and go to the next frame
and to the last frame. The loop comes last. Then come the frame on show, from 0, and the name of the animation.

A play shows each frame for the time of its region (`duration`). At an end it goes round where the loop is on. Where
the loop is off, it goes on past the end of the animation, and a play backward stops at the first frame. A press on a
control that plays ends the play. A new bake finds the active animation again by
its name.

## The frame field and the loop range

The frame field in the bar of the Dopesheet shows the frame on show. A press opens it with its number selected. A
digit goes over the selection, or after the digits, and Backspace erases. In each text field, Ctrl with Backspace
erases the last word. Enter or Tab shows the typed frame, and
Escape closes the field. A number with a fraction, such as 15.01, shows the place between two frames.

Loop Start and End in the bar set the ends of the loop range to the frame on show. Each is lit while it holds its end,
and a second press clears it. The box after each shows its end, and takes a typed end as the frame field does. An
empty box clears its end. While the range has both ends and Repeat is on, a playback goes round inside the range. The range
is not part of the text, and a change of the active animation clears it.

## The ruler

The Dopesheet, the Graph and the Timeline pane each have a ruler. A press on it puts the frame on show there, and a drag
scrubs. With Repeat on, a scrub past the last frame goes on from the first one. With Repeat off, or where the scrub
begins past the last frame, it goes past the end of the animation. A key put there makes the animation longer. While
Shift is down, the place on show can stand between two frames, and a key goes there too.

An orange diamond on a ruler marks a
frame with a key, and an orange line marks the last key. While a play shows a pose between two frames, the line of the
frame on show stands between them.

## The Playback pane

Playback in the menu Window opens and closes the floating Playback pane.

- Timeline FPS is the `fps` of the text. Each key stays on its frame, and so each time in the text changes with it.
  A slider stays on its frame too, with its range and its scale.
- Speed is the speed of the play in percent, from 1 to 200. The text does not have it.
- With Stepped on, each key holds up to the next one.
- With Interpolated on, a play shows the poses between the frames. With it off, a play shows the frames alone.

## The Timeline pane

Timeline in the menu Window opens and closes the floating Timeline pane. It has the controls of the playback, and the
ruler of the Dopesheet. The wheel over the ruler zooms, and so does the slider. A drag with the right button pans. The
button beside the slider shows every key.

## Clean Up

Clean Up of the Inspector deletes each key of the selected animations that changes no pose. The events, the sequences and
the resets of physics stay, and the animation keeps its length.

An animation with `Layered` on is for a track over other animations. Clean Up then keeps the first key of each timeline, as that
key holds the pose over the animation under it.

With `Export` off, an animation does not go into an export.
