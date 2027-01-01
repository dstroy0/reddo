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

A count of 12.9 million rows of capsules in the demo gives the reason. Of them, 85 % are 4 to 12 pixels wide. Of their
parts of four pixels, 17 % are whole and 13 % are clear. Thus a short way for the whole part of a row gains nothing.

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
