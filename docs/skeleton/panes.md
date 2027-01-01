# Color and Metrics

## The Color pane

![The Color pane with the wheel for the hue and the saturation](../images/color_pane.png)

Color in the menu Window opens and closes the floating Color pane, as in Spine 4.3. With nothing that has a color it says
Nothing selected. In setup mode it has the color of
the selected slots. With no `slot` in the selection it has that of the attachments, and else that of the bones. In animate
mode it has the color of the slots, and a selected attachment stands for its `slot`.

A change of the color leaves the alpha of each `slot` as it is, and a change
of the alpha leaves its color. A radio button puts its number on the bar at the right. The area then shows the two other
numbers, and for the brightness it is a wheel.

## The Metrics pane

![The Metrics pane for the flag, with the counts of its bones and its attachments](../images/metrics_pane.png)

Metrics in the menu Window opens and closes the floating Metrics pane. Its numbers tell how the skeleton can perform in a
game. With an attachment as the selection, the first of two numbers is for the selected attachments.

- Bone transforms counts the matrices of the bones that one pose works out. A bone that a constraint moves counts again.
- Total counts the attachments of each skin, and Visible those on show.
- Vertex transforms counts a vertex once for each of its bones.
- Area (sq px) is the sum of the triangles on show, in square pixels.
- `Clipping polygons` counts the convex polygons of the clips on show, and Clipped triangles the triangles that they cut.
- Animations applied counts the active animation, and that of each slider with a mix. Timelines, Keys, Bezier curves and
  Deform vertices are the sums of those animations. In setup mode they show while a slider applies one.
