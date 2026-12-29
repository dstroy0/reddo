# Preferences

![The Settings of Preferences](../images/preferences.png)

## The window

The gear at the foot of the strip of reddo opens and closes Preferences, and the gear is lit while the window is open. The
window is that of the toolkit. Settings holds the view settings of the Dopesheet, and then those of the tree. A press on a view
setting turns it on or off, and reddo's folder keeps it for the next start of reddo.

## Sizes and the viewport

Eight settings are numbers, each on a slider. Row height is the height of a row of the Dopesheet and the Graph, 16 to 32
pixels. Tree indentation is the way that a depth of the tree steps in, 4 to 24 pixels. Bone scale is the size of the
bones in the viewport, 25 to 400 percent. The zooms of the wheel and the slider go down as it goes up, and thus a large
skeleton fits. Background: Size is the size of the checkers of the viewport, 10 to 120.

Smoothing goes from 0 to 11, and it is the Smoothing of an export. At 0, a larger image shows its nearest pixels. With
Anisotropic filtering, a smaller image takes the mean of the pixels that each pixel covers. With Keep edges, a pixel
that is not whole has no smoothing. Color bleed of Spine has no setting here. Each color takes its alpha before the
smoothing, and thus a clear pixel gives no color to the pixels beside it.

With Pan momentum, a fast pan of the viewport or of the Outline goes on for a moment after its release.

With Smooth scrolling, the rows of the tree, of the Dopesheet and of the Graph slide to their places after a turn of
the wheel. With it off, they stand there at once.

With Highlight attachments, the edge of each selected image and of the image under the pointer shows over the frame.
With Highlight smoothing off, that edge shows its pixels where the viewport is larger than the frame.

Three settings are the colors of the viewport, each as six or eight hex digits: Background, Background: Checkers and
Background: Gradient. The last two digits of eight are the alpha, and an alpha of 0 hides that part. The gradient is
clear at the top of the viewport and has its whole alpha at the foot. A setting with no color takes one from the theme.
Two lines show the origin of the world.

## The toolbar, the breadcrumbs and the ruler

Editor frame rate is the frames a second that reddo draws at most, 0 to 240. At 0, reddo draws at each refresh of the
display. With Show FPS on, the title bar shows the frames a second in a play. It is off at the start.

Toolbar position puts the main toolbar at the left, in the center or at the right of its row. Toolbar position in
animate mode gives animate mode a position of its own, and with `same` both modes have one. Toolbar text labels shows
the names of its tools beside their icons, or hides them. Automatic hides them where the toolbar does not fit.

Breadcrumbs is the most parents, 0 to 32, that the viewport shows for the selected item, as in Spine 4.3. They stand
under the mode switch, from the parent that is the furthest up to the item. A press on one selects it. At 0, the
viewport shows no breadcrumbs, and 10 is the start.

The Dopesheet, the Graph and the Timeline pane have a ruler with numbers. Their step divides the frames of a second, as
in Spine: 5, 10 or 15 frames at 30 frames a second. Longer steps are whole seconds. With Fewer ticks on, the steps are 1, 2
and 5 times a power of 10 frames. It is off at the start.

With Interface animations off, the buttons, the panes and the ground of the window do not move. It is on at the start.

## Keyboard Shortcuts

Keyboard Shortcuts in Preferences lists the hotkeys of the skeleton view with the other commands, and a person gives each
its own keys there. Simulate, Deterministic, Select Previous Keys and each filter of the Dopesheet
and the Graph have a command with no keys at the start. That of a filter turns it in the view on show. Cut, Copy,
Paste, Select All, Rename, Duplicate and Delete in the menu Edit act on a skeleton too. An open window
takes each of them from another program too, through its door.

## Automatic backup

Automatic backup is the minutes, 0 to 30, after which a text with changes goes into the folder of the backups. At 0, no
such copy goes there. A copy of the file also goes there just before each save. The name of a copy ends with its date and
its time. `Backups` in the menu File opens that folder, `backups` in reddo's folder.
