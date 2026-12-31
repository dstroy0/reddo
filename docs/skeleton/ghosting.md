# Ghosting

![Ghosts of the flag: the frames before in red, and the frames after in blue](../images/skeleton_ghosting.png)

`Ghosting` in the menu Window opens and closes the floating `Ghosting` pane. A ghost is the pose of the active animation at
another frame. Ghosts show in animate mode, and the text does not have them. A change that no key holds has no ghost.

- Frames shows a ghost at each Frame step, up to Before frames before the frame on show and After frames after it.
  Current shows the ghost of the frame on show, in the color of Before.
- Keys shows a ghost at each frame that has a key in the Dopesheet. With a Key frame step of 2 it takes each second one.
- Motion Vectors draws a line from each vertex of an image to its place at another frame. A line shorter than Threshold
  does not show.
- The left color is for the frames before, and the right color is for the frames after.
- Images shows a ghost in the tint of its color, and Solid in the color alone.
- Silhouette draws the edge of the whole ghost, and Xray draws the edge of each image.
- With Anchor on, the steps of Frames count from the frame 0.
- With On top on, the ghosts draw over the skeleton.
- With Loop on, and Repeat on, the ghosts go past the ends of the animation.
- With Bones on, each ghost shows its bones too, in its color. A bone with no length has a mark. The two selects can then
  be None.
- X offset and Y offset move a ghost by that many pixels for each frame of its distance.
- The number of each slider can have a fraction. A smaller Frame step draws more ghosts, and takes more time.
- The button with a bone shows the ghosts of the slots of the selected bones alone. Lock keeps those bones, and Refresh
  takes the bones that are the selection now.
- The button with an eye hides all ghosts and shows them again. Each setting stays as it is.
