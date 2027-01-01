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

A creation of a fighter read each frame of each animation for the limits of its joints. Each angle of them had 60 divisions of 64
bits by a power of 2. A shift with an add gives the same numbers.
