# The Preview

![The Preview with the wind on track 0, beside the pose of the viewport](../images/skeleton_preview.png)

Preview in the strip of reddo opens and closes the floating Preview. It plays the text on the tracks of the animation
state, while the viewport stays the view of the edits. The list of animations is at the bottom left of the pane, and
the track controls at its bottom right.

A press on a track button makes it the active track. Where the last track on show
has an animation, another row of tracks shows, up to 15 tracks. A press on an animation sets it on the active track,
as setAnimation does. A second press empties the track over its Mix, as setEmptyAnimation does.

A middle press on a track button puts the active animation of the editor on that track, as in Spine.

A right press on a track button empties that track, and a right press on an animation puts the cursor on its
statement. Speed and Alpha change the track at once. Mix, Repeat, Hold Previous and Additive apply to the next
animation set on the track. Track 0 shows no Alpha, Hold Previous or Additive. Show bones
draws the bones of the pose over the images, for all the tracks. An edit of the text plays at once, and
each track keeps its animations by their names.

![The Preview with Show bones on, over the fighter in its walk](../images/preview_bones.png)
