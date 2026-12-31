# The camera

![The same room in a view of 320 by 180 pixels, and in one of 160 by 90](../images/game_views.png)

`view` is the size of the picture in pixels. `view 320 180` fills a full HD screen at 6 times its size.

## Follow the player

```text
create view.follow(player)
```

The view keeps the instance in its middle, and it stops at the edges of the room. `view.set(px 0 0)` puts the view at a
place.

## Zoom

```text
key.Z.pressed view.size.set(px 160 90)
key.Z.released view.size.set(px 320 180)
```

A smaller view shows larger pixels. The texts of `draw_gui` keep their size.

## The window and the pixels

| You want | Write |
|---|---|
| more of the room in a wide window | `crop_frame none` |
| the picture as large as it can be | `crop_frame stretch_fill` |
| each sprite at a whole pixel | `grid_snapping pixel_snapping` |
| the look of an old console | `grid_snapping upscale_render_texture` |
| hard pixels in a zoom | `filter_mode point` |

With nothing selected, the Inspector shows these statements. Current Pixel Ratio at its end is how many pixels of the window
one pixel of the game takes at the moment.

These are the settings of the Pixel Perfect Camera of Unity. [The game
format](../reference/game_format.md#the-camera) gives each word.
