# The frame rate

This page has the experiments on the time of a frame. The game must show 60 frames in a second at least.

## The instrument

`reddo_player --profile <file>` writes the time of each part of each frame. `harness.py reddo2d pace` plays the intro of the
demo in its window and adds the times up, and `--fight` plays the fight. `--sample <seconds>` stops the busiest thread many
times in a second and names the function and the line where it is.

Each measure here is on Windows with 16 threads, in a window of 1920 by 1080 pixels on a display of 144 Hz. The view of the demo
is 320 by 180, and its scale is 6. The intro has 1800 steps in 30 seconds. A time is the middle one, and the time in brackets is
at 99 percent of the frames.

## The start

| Part | Time in ms | Function, share of the samples |
|---|---|---|
| steps of the world | 2.73 (44.35) | `tiles_lines_solid` 3.8 %, the lanes of the ragdoll 8 %, `limit_angle` 3.2 % |
| tiles | 11.31 (69.80) | `compositor_capsule_draw` 25.8 %, `compositor_part_draw` 13.8 %, `blend_deep_plain` 12.4 %, `compositor_worker_run` 9.9 % |
| copy into the window | 1.13 (3.30) | `raster_scaled` 5.6 % |
| present | 0.66 (1.80) | |
| whole frame | 17.97 (99.62) | |

The intro has 42.7 frames in a second, and 9 in its slowest second.

## The experiments

| Experiment | Before | After | State |
|---|---|---|---|
| The tiles of a view with no lamp go over the workers of the job ring, and a tile reads the commands that reach it alone. A word for each command has its tiles, and one subtraction tests the four sides | 42.7 frames in a second. The tiles take 11.31 (69.80) | 131.5 frames. The tiles take 1.72 (4.51) | kept. The pixels are the same for 1, 2, 3 and 16 workers |
| The range of each joint comes out of the frames once for a skeleton, at the load of the game. Each skin of the same skeleton shares it | the step that makes a fighter takes 36 to 45 | the longest step takes 7.59 | kept. The digests of the plays stay |
| The ragdolls of a step go over the workers of the job ring. A ragdoll reads and writes its own row, and the words with a bit for each ragdoll change after the last one | the steps take 0.00 (5.19). The slowest second has 80 frames | the steps take 0.00 (2.14). The slowest second has 104 frames | kept. The digests of the plays stay |
| The dirty tiles draw straight into the frame of the window, and the texts draw over the tiles that changed. Nothing copies the view into the frame | the copy takes 1.25 (3.02). The intro has 139.0 frames in a second | the copy takes 0.00 (0.00). The intro has 143.4 frames in a second and 134 in its slowest second | kept. Each of 420 frames has the same pixels |
| The graphics device reads the frame in its pages and shows it, in place of the processor | the processor gives 143.4 frames in a second and 134 in the slowest second. The present takes 0.81 (2.11) | 140.5 frames and 48. The present takes 3.14 (5.74), and the first one takes 674 | slower here. It is the option `--gpu`, and the processor shows the frames without it |
| The whole pixels of a row of a capsule lie side by side, as a capsule is convex. The row makes its shares from both ends, and each pixel between them takes no root. An opaque color takes no product there | the tiles take 1.91 (5.42) | the tiles take 1.66 (4.47). The capsules take 42 % of the samples of all threads before and after | kept. The pixels are those of the scalar row and the scalar blend |
| The columns of a row of a capsule come from one slope of the capsule, in place of two divisions of 64 bits for each row | `capsule_span` takes 7.3 % of the samples of all threads | 3.5 %. The intro has 143.8 frames in a second and 140 in its slowest second | kept. The suite of the capsule passes |
| The present shows a box for each row of dirty tiles, in place of one box round all of them | the present takes 0.80 (2.03) | 0.89 (2.17) | refuted. Each call to the system costs more than the pixels that it leaves out |

The display shows 144 frames in a second, and the intro cannot show more.

## The cycles of all threads

The display holds the frames at 144 in a second, and thus the frame rate no longer shows a gain. The check counts the
cycles of all threads of the player in place of it, over 900 steps of the intro. The seconds of the processors change
with their clock from run to run, by 20 % and more. The cycles change less, and yet the runs of one program lie up to
12 % apart.

Thus the count shows a large gain alone. The part of the samples that a function takes shows a small one. The numbers
are in thousand million cycles.

| Experiment | Before | After | Answer |
|---|---|---|---|
| Four pixels of a capsule take their shares at once. The sum of the four shares says whether they are whole | 122 to 131 seconds in 30 seconds of play | 122 to 123 seconds | kept, as no share takes a branch. The gain lies near the spread of the seconds |
| The blend of two deep pixels takes a sum that holds at its most, in place of a sum, a compare and an or | | | refuted. The compiler makes one `paddusw` from each of the two forms |
| Each row of a capsule goes straight into the deep tile, four pixels at a time from a column that is a multiple of four. No row has a core, a copy or a rest | 200 to 201 | 180 to 193 | kept. The pixels are those of the scalar row and the scalar blend |
| A pool tile of a kept layer says whether its pixels are all clear or all opaque. A clear one takes no blend, and an opaque one at the bottom takes no clear tile and no blend | 184 to 192 | 178 to 182 | kept. The pixels are those of the commands of the layer |
| The margin that sends a pixel of a capsule to the exact check comes from the length of its row, in place of 64 pixels. Each row of bytes is one part again, with no core | 170 to 191 | 179 to 191 | kept. The game shows no gain. The draw of 24 capsules alone takes 1 to 3 % fewer cycles, and the file has 66 fewer lines |
| The cut of a line to the window tests the four ends at once. A line inside takes no division | the cut takes 3.0 % of the samples of all threads | 0.6 %. The count is 188 to 192, and shows no gain | kept. The parts of the lines are the same |
| The numbers of a capsule come once, and a row of it takes three products in place of a new run | 172 to 180. The capsules take 39 % of the samples | 172 to 176, and 37 % | kept. The pixels are those of the scalar row |

A count of 12.9 million rows of capsules in the demo gives the reason. Of them, 85 % are 4 to 12 pixels wide. Of their
parts of four pixels, 17 % are whole and 13 % are clear. Thus a short way for the whole part of a row gains nothing.

## An image of a live skeleton as a mesh

An image of a live skeleton is a capsule for each run of pixels of one color. The heads, the hair and the hands of the
fighters are such images. The other way to draw one is two textured triangles. The demo draws the same steps in each
way, and the count is that of the section before this one.

| The draw of an image | The count | The look |
|---|---|---|
| A capsule for each run of pixels | 177 to 178 | each line of ink is whole, as a capsule goes past the half of a pixel |
| Triangles with the nearest texel | 165 to 174 | the sides are jagged |
| Triangles with the mix of four texels | 181 to 182 | the pixels blur |
| Triangles with whole texels and smooth sides | 181 to 183 | a line of ink that goes from corner to corner breaks into dots |

The capsules stay. With each image drawn as triangles, the capsules still take 39 % of the samples. Thus the strokes of
the limbs are the cost, and the images are not.

A mesh can move the capsules in place of triangles (`bake_live_warp.c`). Each end of a run takes the weights of its place
on the mesh. The image then bends and keeps its look.

## A large image on a mesh

A mesh with an image past 64 pixels a side goes to the compositor as triangles in each frame. The
[guide of the runtimes of Spine](https://en.esotericsoftware.com/spine-runtime-skeletons) gives a mesh to a renderer in the
same way. A pixel on an edge that two triangles share is in one of them alone. The
[rules of Direct3D](https://learn.microsoft.com/en-us/windows/win32/direct3d9/rasterization-rules) have this as the
top-left rule. Thus no seam shows.

The check `live_picture_test.c` draws one image of 160 pixels a side on a bent mesh of nine vertices, live and from baked
frames.

| The scale | The pixels of the image | The pixels more than 3 of 255 apart | The largest step |
|---|---|---|---|
| 1 | 15086 | 0 | 2 |
| 3 | 135732 | 0 | 2 |

The fighters have no such image. The intro stays at 144.0 frames in a second.

## A skeleton of images alone

Such a skeleton plays live too, with each image as a picture. The void knight of `examples/art/warriors/rigged` has 267
regions and 108 animations. Its baked frames do not fit the pool of 770 MB, and the play refuses them. Its live limbs
play.

The check `live_picture_test.c` also draws two regions on a bone with a shear, live and from baked frames.

| The pair | The scale | The pixels of the image | The pixels more than 3 of 255 apart |
|---|---|---|---|
| The mesh alone | 1 | 15086 | 0 |
| The mesh alone | 3 | 135732 | 0 |
| The regions | 1 | 13297 | 74 |
| The regions | 3 | 119553 | 228 |

The pixels apart are the rim of an image with no clear border. The bake gives the rim a share of a pixel, and a triangle
takes a pixel whole, as a renderer of Spine does.

The mask of a sprite is the box of the pixels of its first frame. The bake paints that one frame of each animation for
it, and it keeps no pixel.

## Blends and clips

Each [runtime of Spine](https://github.com/EsotericSoftware/spine-runtimes) blends an image with all that is behind it. It
cuts the triangles of an image by the convex pieces of a clip. The live pictures do the same.

One check has a large image with a dark color under three small images with the other blends. None of its 19133 pixels is
apart from the baked frame.

A clip of five vertices on two bones cuts the large image. Its edge goes by whole pixels, and the bake gives the edge a
share of a pixel. Thus about 450 pixels are apart, all of them on the edge. The count is near the same for the polygon,
for its hull and for the outside of its hull.

## The public skeletons of Spine

`harness.py reddo2d looks <folder>` draws each skeleton of Spine under a folder live and from its baked frames. Each one
of the examples of 4.2 that has its images plays live. The live picture of the alien has 1251 of 88807 pixels more than 24
of 255 apart. Most of them are edges, as the live draw puts an image at a part of a pixel. The others lie past the box of
the skeleton, where a baked frame ends.

| The skeleton | The frames at 30 in a second | The box | The frames with no trim |
|---|---|---|---|
| hero-pro | 323 | 321 x 330 | 137 MB |
| spineboy-pro | 456 | 418 x 686 | 524 MB |
| raptor-pro | 191 | 1287 x 1039 | 1023 MB |
| owl-pro | 362 | 1350 x 909 | 1779 MB |

The bake refuses the last three in the pool of 770 MB. Live, they play.

## Hair on a chain

| The chain of the hair | In a calm move | In a kick and a lunge |
|---|---|---|
| The springs and the gravity of the scarf | the hair hangs off its drawing | the hair goes over the face and tears |
| Stiffer springs, no gravity, and a longer bend | right | the hair goes over the face and tears |
| A range of 0.6 radians at the first joint too | right | the same |
| The first point rides on the head, in place of a drive of its own | right | right, but the strands become two times as long and show gaps |
| The bones of the hair turn and keep their length | right | right |

The six fighters have 18 images of hair, each on four chains. The intro takes 164 to 166 with them, at 143.5 frames in a
second. The tables of the hair take 6.7 million bytes for the six fighters, and their ragdolls 2.5 million.

The pages of the atlases took 16.7 million bytes more. A live frame painted its meshes, and the pack kept them on pages
that no draw reads. A live frame now paints no region and no mesh. Each page of a fighter has one pixel again.

## The room of the ragdolls

The tables of a ragdoll lie in one cell at the count of the points of its skeleton. A game with a ragdoll has room for one
on each of its 4096 instances, and the runner takes that cell once at its start. Thus a skeleton can have a point at each
end of each of its 256 bones, and a reach for each of its constraints.

| The room | The places in the demo, the intro and the lights | The physics, 95 % of the steps | The intro |
|---|---|---|---|
| 32 points, 8 reaches and 16 ragdolls in fixed tables | | 2.14 | 143.5 frames in a second |
| At the count of the skeleton | the same to the bit | 1.90 and 2.02 | 143.9 frames in a second, and 143 and 138 in the slowest second |

The peak of the memory in the check of the digests is 166.7 million bytes before and after. The frames of a fighter hold
31 places in place of 32.

## The start of a game

The time is from the start of the player to the end of a play of two steps, in seconds.

| Experiment | One skin of the fighter | Six skins | The demo |
|---|---|---|---|
| the start | 0.31 | 0.91 | 2.00 |
| The lanes of the bake of a live skeleton take whole animations. The physics starts again with each animation, and thus no lane needs the frames of another | 0.24 | 0.54 | 1.67 |
| Each lane clears its own cell on its own thread, in place of the thread of the call for all of them | 0.23 | 0.49 | 1.46 |

A bake on one lane and a bake on all of them have the same bytes, and the suite of the companions checks that.

A creation of a fighter read each frame of each animation for the limits of its joints. Each angle of them had 60 divisions of 64
bits by a power of 2. A shift with an add gives the same numbers.
