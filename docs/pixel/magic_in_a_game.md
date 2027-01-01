# Magic in a game

The magic in [`examples/art`](https://github.com/dstroy0/reddo/tree/main/examples/art) has a stick figure, who shows what it does to a person.
This page shows how to put your own person in his place, and how your person moves when the magic hits.

![A duelist in the place of the stick figure, in a curse and in a lotus that heals](../images/magic_in_a_game.png)

## The sheets

Each effect has its parts in sheets of their own. The frames are at the same places in all of them, and `<name>_sheet.json` has those
places and the time of each frame. This page counts the frames from 0.

### A person in the magic

These are the sheets in `magic_states`, `magic_auras`, `magic_travel`, `magic_zones` and `magic_explosions`, and those of each curse,
lotus and blink in `magic` and `magic_elements`. Draw them in this order:

| Sheet | What it has |
|---|---|
| `<name>_behind.png` | what is behind the person |
| `<name>_player.png` | the stick figure in white, who shows the pose. Draw your own person here |
| `<name>_color.png` | the color of the body, for the effects that have one |
| `<name>_front.png` | what is in front of the person |

### A fighter and the person whom he hits

These are the sheets in `magic_casts`. Draw them in this order:

| Sheet | What it has |
|---|---|
| `<name>_fighter.png` | the wizard or the warrior. You can draw your own fighter here |
| `<name>_target.png` | the stick figure in white, with his shadow. Draw your own person here |
| `<name>_color.png` | the color of the body of the target |
| `<name>_magic.png` | the missile, the slash, the blow and the stars |

### Places and sizes

A place is from the left and from the top of a frame, in pixels.

| Picture | Size of a frame | Feet of the figure | Height of the figure |
|---|---|---|---|
| `magic_states`, `magic_auras` | 128 by 176 | 64, 160 | 114 |
| a rift of `magic_travel` | 400 by 200 | 44, 178 and then 356, 178 | 133 |
| a dash of `magic_travel` | 400 by 180 | 58, 158 and then 340, 158 | 126 |
| `magic_zones` | 224 by 188 | 112, 156 | 114 |
| `magic_explosions` | 372 by 240 | 134, 208 | 133 |
| a curse | 240 by 240 | 120, 202 | 119 |
| a lotus | 240 by 240 | 120, 198 | 132 |
| a blink | 240 by 240 | 50, 200 and then 190, 200 | 132 |
| a wizard of `magic_casts` | 620 by 304 | 112, 292 | 193 |
| a warrior of `magic_casts` | his own width and 430 more, by his own height | 194, and 16 above the end of the frame | 193 |
| `void_knight` of `magic_casts` | 1720 by 704 | 330, 658 | 306 |

Make your person as high as the figure, or make the sheets larger or smaller by the same number.

## The color of the body

The color fills the frame, and it has no shape of a person. Draw it only where your person has pixels:

1. Draw your person into an empty picture.
2. Draw the color over it, and keep only the pixels that are on your person. A game engine has a clip mask or a stencil for that, and a
   canvas has `source-atop`.
3. Draw that picture into the game.

The sheet has the strength of the color in its alpha, and thus the clothes of your person show through it. Where your person is wider than
the frame, use the color at the edge of the frame.

## Your person moves when the magic hits

The sheets of `magic_casts` have no movement for your person. Start the movement of your person at the frame of the hit:

| Fighter | Frame of the hit | Time of the hit | What the figure does |
|---|---|---|---|
| each wizard | 35 | 1985 ms | it pushes him back |
| `duelist` | 16 | 780 ms | it pushes him back |
| `longbowman` | 25 | 1627 ms | it pushes him back |
| `crossbowman` | 22 | 1249 ms | it pushes him back |
| `shortbowman` | 21 | 1030 ms | it pushes him back |
| `bolaman` | 35 | 1745 ms | it pushes him back, and it ties his arms |
| `legionary` | 21 | 1004 ms | it throws him |
| `viking` | 23 | 1114 ms | it throws him |
| `paladin` | 22 | 1166 ms | it throws him |
| `jaguar` | 27 | 1431 ms | it throws him |
| `void_knight` | 19 | 1254 ms | it throws him |

Your person can have a movement of its own. To do what the figure does, move your person as below. Each time is from the hit.

The same movements are also [motions of a skeleton](../skeleton/motions.md): `pushed` with `stagger`, and `thrown` with `tumble`, then `sit`
and `get_up`. A character with a skeleton or one picture can take them from there.

### It pushes him back

| Time | Movement |
|---|---|
| 0 to 260 ms | he goes back 46 pixels, with a jump of 22 pixels at its middle |
| 260 to 1000 ms | he stands there with bent knees, and he sways |
| 1000 to 1600 ms | he walks to his place again |

### It throws him

| Time | Movement |
|---|---|
| 0 to 560 ms | he goes back 98 pixels, and 66 pixels up at the middle. He turns over backward one time |
| 560 to 1180 ms | he sits on the ground |
| 1180 to 1400 ms | he gets up |
| 1400 to 2150 ms | he walks to his place again |

With `void_knight`, he goes back 215 pixels, and 105 pixels up.

A person with no frames for this can still do it. Move and turn the one picture of your person for the first 560 ms, and then lay it down.

## Parts of the magic that go with the figure

Some parts of `<name>_magic.png` follow the stick figure as he moves. They are in the wrong place if your person moves in another way.

| Part | Fighters | Time from the hit |
|---|---|---|
| three stars over his head | `legionary`, `viking`, `paladin`, `jaguar`, `void_knight` | 560 to 1180 ms |
| the cord and its balls round his arms | `bolaman` | 0 to 1750 ms |
| sparks on his body | `crossbowman` | 0 to 700 ms |

There are three ways to do this:

- **Move your person as the figure moves.** Use the times and the pixels above, and each part is in its place.
- **Stop the sheet of the magic 500 ms after the hit.** The blow is at its end then, and the stars did not start. This is the easy way for
  the five fighters with stars.
- **Take the part out.** This is the way for the cord and for the sparks. Each part is a layer of the macro. Copy the macro, and put two
  lines at its end:

    ```text
    select-layer "cord round the target"
    delete-layer
    ```

    The layers are `stars`, `cord round the target` and `sparks on the target`. Then write the sheets again. This needs `rpx`, which
    `ui/reddo_pixel/build.sh` builds. The `9` is the number of frames in a row:

    ```sh
    python utils/maint/repotools/art/art_files.py parts my_bolaman.macro my_bolaman 9
    ```

To have the cord on your own person, draw it as a part of your own movement. On the figure, it is between 99 and 126 pixels above the feet.

## A person who goes away

In a blink and in a curse, the light and the dust have the shape of the stick figure. Your game hides your person at the right time.

| Effect | Frames | What to do |
|---|---|---|
| a blink | 0 to 5 | show your person at the first place |
| | 6 to 17 | take your person away from the feet up |
| | 18 | show no person |
| | 19 to 30 | bring your person back at the second place, from the feet up |
| | 31 to 49 | show all of your person |
| a curse | 0 to 38 | show your person |
| | 39 to 49 | show no person. The dust is in the sheet |

`<name>_player.png` shows how much of him is there in each frame. A fade in the same frames is the easy way.

## A person who goes from place to place

In a rift and in a dash, your game moves your person. The place is that of the middle of the feet, from the left of the frame.

| Effect | Frames | What to do |
|---|---|---|
| a rift | 0 to 18 | your person stands at 44 |
| | 19 to 34 | your person walks from 44 to 155. Draw only the part to the left of 128 |
| | 35 to 38 | show no person |
| | 39 to 50 | your person walks out of the second rift. Draw only the part to the right of 282 |
| | 51 to 56 | your person walks to 356 |
| | 57 to 71 | your person stands at 356 |
| a dash | 0 to 4 | your person stands at 58 |
| | 5 to 13 | your person bends down |
| | 14 to 24 | your person goes from 58 to 326 at high speed |
| | 25 to 32 | your person slides to 340, and leans back to stop |
| | 33 to 55 | your person stands at 340 |

The copies of the figure in a dash are only in the whole sheet, as in `hasted`. Draw your own person again at the places of the last
frames, weaker each time.

## An explosion

The explosion is at 238, 208. It throws the figure to the left, as in "It throws him" above: 88 pixels back and 46 pixels up. Start the
movement of your person at this time:

| Effect | Frame | Time |
|---|---|---|
| `void_explosion` | 16 | 680 ms. From frame 10, it pulls him 26 pixels to the right first |
| the other explosions | 10 | 420 ms |

The stars come 560 ms after that time. Stop the sheet in front of your person before then to leave them out.

## Ground that does something

The zones are loops, and your person can stand at each place in them. In three of them your person is under the surface in part:

| Zone | How much lower your person stands |
|---|---|
| `swamp_zone` | 17 pixels |
| `void_zone` | 10 to 16 pixels |
| `sand_zone` | 40 to 49 pixels |

Draw only the part of your person that is above 161, from the top of the frame.

## The mark of a blow

The pictures of `magic_hits` have no person, and thus each has one sheet, `<name>_sheet.png`. A frame is 160 by 160. Put its middle, which
is 80, 80, at the place of the hit.

## Effects that go with a pose

Some effects of `magic_states` are at the hands or at the head of the figure. `<name>_player.png` shows his pose.

- `burning` has flames on his hands, which are up, and on his elbows, a knee and a foot.
- `asleep` has the moon and the letters lower, because he sits on the ground.
- `charmed` has hearts on his eyes.
- `holy_aura` has its wings at his shoulders, and its halo is over his head. He is 9 pixels above the ground there, and 6 in `void_aura`.
- `hasted` has copies of the figure behind him. They are only in `hasted_sheet.png`. Draw your own person three more times, more to the
  left and weaker each time.

A person in a pose like his looks best.
