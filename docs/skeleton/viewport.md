# The viewport

![The viewport with its rulers, its zoom slider, its options and the name tags of bones and images](../images/viewport_rulers.png)

## Zoom and pan

The viewport stands between the Hierarchy and the Inspector, in the tab Scene. The frame of the setup pose stands in its
middle, at the largest whole zoom that fits, 8 at most. The wheel over the viewport zooms it round the pointer, and a drag
with the right button pans it. With the setting Zoom to mouse off, the wheel zooms round the middle.

The slider at the foot of the viewport, on its left, zooms round the middle. The key F puts the selection in the middle,
and with no selection it shows the whole frame.

The button above the slider shows the rulers. They count in the units of the world, and a red line with its number
shows the place of the pointer on each. The text keeps no trace of the zoom, the pan and the rulers.

Two buttons stand under the slider. One puts the zoom at 100%, and the other fits the skeleton. Their keys are `Ctrl+F` and
`Ctrl+Shift+F`.

While `J` is down, a drag with the left button pans the viewport, and while `U` is down it zooms. A drag with the right
button and `Ctrl` zooms too. Up zooms in, and down zooms out. The same drags pan and zoom the Outline pane.

`J` with a left drag also pans the tree, the Dopesheet, the Graph, and the panes Timeline and Audio, as in Spine 4.3. Pan
Move pans the one under the pointer with no button.

## What the viewport draws

The editor draws each bone over the frame, as a shape from its origin to its tip. The bake
gives the place of each bone in each frame. The bone whose statement holds the cursor is lit. A press on a
bone puts the cursor on its statement.

The editor draws each path, `boundingbox` and clip of the frame over it, in the color of the attachment, as Spine draws
them. A path draws its curves, and a `boundingbox` and a clip draw the edges of their polygon.

The viewport draws the pose on show from its images, at the pixels of the window and at each zoom. In a play or a drag
whose frames take longer than 20 ms, the frames of the bake show. The viewport is sharp again at the rest. With Pixel
grid on, the viewport shows the pixels of the skeleton as they are, as pixel art. It is off at the start.

## The viewport options

The panel at the foot of the viewport has the viewport options of Spine. Its rows are Bones, Images and Others, and its
buttons are selection, visibility and name tags. With selection off, a press or a box in the viewport passes over the
kind, and the tree still selects it.

With visibility off, the viewport shows none of the kind. A hidden bone still
takes a press, and it shows while the pointer is on it. A press on a name tag selects its item. The text keeps no
trace of the options.

## Visibility dots

Each bone and each `slot` in the tree has a visibility dot, as in Spine. A press on the dot hides the bone, or the
attachments of the `slot`, in the viewport. A press of the right button on the dot of a bone takes each bone and each
`slot` under it too. Ctrl+H shows them all again. The dots change the viewport alone: the text keeps no trace of them, and
no key holds them. The Preview and the bake show each attachment.

## The Outline pane

Outline in the menu Window opens and closes the floating Outline pane. It shows the pose of the viewport with no bones
and no selection. The wheel zooms it round the pointer, and a drag with the right button pans it. Its slider zooms it
too. One of its buttons puts the zoom at 100%, and the other fits the skeleton. With its check off, it shows no ghosts.

A click in the Outline pane puts that place at the middle of the viewport. An orange rectangle then shows for a moment
what the viewport shows.
