# The game

A game is a text file in UTF-8 with the extension `.game`. It holds the logic of one game. Its parts are its view, its atlases
and its maps, its objects and their variables, the instances at its start, and its events. The words are the words of
GameMaker, and its maps are the maps of Tiled. A dot chain names each object, as a chain names each bone of a skeleton.

The read checks each statement and refuses the whole file at the first fault. A refusal gives a reason and
the number of the line. No part of a refused file stays.

```text
game demo
view 480 270
speed 60
atlas hero hero.atlas
map level1 level1.tmx
font hud.pen 16
object actor depth 0 gravity 0.5
object hero.player sprite_index hero.idle
variable hero.player health 3
object enemy sprite_index hero.enemy
instance hero.player 40 200
create.hero.player self.alarm.0.set(s 2)
key.Left.down hero.player.x.add(px -2)
key.Left.pressed hero.player.sprite_index.set(hero.walk)
key.Left.pressed hero.player.image_xscale.set(-1)
pad.dpleft.down hero.player.x.add(px -2)
collision.hero.player.enemy self.health.add(-1)
step.hero.player self.health.below(1) self.destroy
animation_end.hero.player self.sprite_index.set(hero.idle)
create view.follow(hero.player)
draw_gui.hero.player draw_text(self.health px 8 8)
```

## Lines and words

A line splits into words as a line of a skeleton does ([the skeleton format](skeleton_format.md)). A line with no words, and a line whose
first word begins with `;`, hold no statement. A number is decimal, with `-` before it where it is below 0, and with `.`
before its fraction. A truth is `true` or `false`.

## Places, speeds and turns

A place is in pixels, with x to the right and y down. A speed is in pixels for each step. A turn is in degrees, and a
turn above 0 goes counterclockwise on the screen, as GameMaker turns: 0 is right, 90 is up and 270 is down.

The world holds each number in 16.16, the fixed point of reddo2d. Thus a number of the file is from -32768 to 32767,
and the world keeps its fraction to 1/65536.

## The bounds

| Bound | Value |
|---|---|
| bytes of a file | 64 MiB |
| bytes of a line | 65535 |
| words of a statement | 512 |
| bytes of a name or a chain | 255 |
| words in the brackets of a chain | 8 |
| objects | 4096 |
| variables of an object, with those of its parents | 8 |
| global variables | 16384 |
| cutscenes | 4096 |
| cutscenes that run at once | 64 |
| events | 32768 |
| conditions of an event | 4 |
| instances | 4096 |
| atlases and maps | 64 |
| names of flags in a map | 512 |
| sounds | 64 |
| sounds that one step plays | 16 |
| lights | 64 |
| points of a freeform light | 16 |
| keys of a light that name a variable | 4 |
| blend styles | 4 |

## The head

The first statement is `game` and a name. These statements can follow it at the top.

| Statement | Meaning | Value where it is absent |
|---|---|---|
| `view <width> <height>` | the size of the view in pixels, from 1 to 4096 | 320 180 |
| `speed <steps>` | the steps of each second, from 1 to 240 | 60 |
| `crop_frame <mode>` | how the view fills the window (The camera) | `windowbox` |
| `grid_snapping <mode>` | how the sprites align to the pixels of the view (The camera) | `none` |
| `filter_mode <mode>` | how `stretch_fill` and a zoom filter the view (The camera) | `retro_aa` |
| `atlas <name> <path>` | an atlas of reddo2d, or a skeleton that the game bakes at its start | none |
| `atlas <name> <path> skin <skin>` | the same skeleton, baked in one of its skins | none |
| `map <name> <path>` | a map of Tiled, a `.tmx` or a `.tmj` file | none |
| `font <path> <size>` | the `.pen` font or the `.font` [bitmap font](font_format.md#a-font-in-a-game) of the texts of the game, at its size in pixels, from 4 to 256 | none |
| `sound <name> <path>` | a sound, a `.wav` file of PCM, an `.mp3` file or an `.ogg` file | none |
| `tilemap <map> <layer>` | the draw of a layer of tiles of a map, and its keys (Tilemaps) | the default of each key |
| `light <name> <kind>` | a light and its keys (Lights) | none |
| `light_point <light> <x> <y>` | a point of the shape of a freeform or a mesh light (Lights) | none |
| `caster_point <object> <x> <y>` | a point of the shape of a `shape_editor` shadow caster (Lights) | none |
| `blend_style <index> <mode>` | the blend of the light of a style (Lights) | the four styles of Unity |
| `hdr_emulation_scale <n>` | the most light that a style keeps, from 1 to 32767 (Lights) | the light is not kept |
| `light_render_scale <s>` | the scale of the light textures, from 0.0625 to 1 (Lights) | 0.5 |

A path goes from the folder of the game. The first map is the room where the game starts. A game with no map has a
room the size of its view.

## The camera

Three statements of the head are properties of the Pixel Perfect Camera of Unity. The `view` of the game is its
Reference Resolution. Each statement takes one word and comes once at most.

| `crop_frame` | How the view fills a window that is wider or taller than the view |
|---|---|
| `none` | no crop: the view is open across and down |
| `pillarbox` | bars at the left and the right, and the view is open down |
| `letterbox` | bars at the top and the bottom, and the view is open across |
| `windowbox` | bars at each side |
| `stretch_fill` | the view stretches to the largest part of the window that has its shape |

| `grid_snapping` | How the sprites align |
|---|---|
| `none` | a sprite stands at its place |
| `pixel_snapping` | a sprite draws at the nearest whole pixel of the view, and its place in the world stays |
| `upscale_render_texture` | the view draws at the scale 1, and its picture then takes the scale of the window |

| `filter_mode` | How `stretch_fill` and a zoom filter the view |
|---|---|
| `retro_aa` | bilinear: the edges of the pixels are softer, and the picture shimmers less |
| `point` | the nearest pixel: the pixels stay sharp |

An open side shows more of the room, up to the edge of the window. The crop does not change the size of the view of the
world. Thus `view.follow`, `outside_view` and each step are the same with each crop. The texts keep their places in
the view, and a text past its edge shows on an open side.

The upscale puts each thing at a whole pixel of the view, and each pixel of the view is a square in the window. The texts
draw at the pixels of the window.

`stretch_fill` first draws the view at its largest whole scale, with its texts. That picture then stretches through the
filter of `filter_mode`. A window smaller than the view shows it at the scale 1, made smaller.

A zoom is a view of another size than the Reference Resolution, from `view.size.set` or `view.size.add`. The
view then fills the same part of the window. Thus a smaller view shows larger pixels, and a larger view shows more of
the room. The tiles, the instances, the lights and the shadows all follow the zoom. An open side shows the room at the
size of the zoom. The texts and the bars of `draw_gui` keep their places and their size in the window.

The view of a zoom draws at the same scale as before, or at the scale 1 with the upscale, and its picture then
stretches. The filter of `filter_mode` applies with each crop while the view has another size than the Reference
Resolution. `point` keeps the pixels of a zoom sharp, and so does the upscale with each filter. A frame between two steps shows a size between those of the two
steps. Where the memory has no room for a large view, the window shows the part of it that fits, and the game goes on.

The snap of `pixel_snapping` also moves the view and each layer of the map to a whole pixel. The lights stay at their
places in the room. The Game view of the editor has no window of its own, and it shows each crop as `windowbox`.

## Maps

A map is orthogonal, isometric, staggered or hexagonal, as the `orientation` of Tiled names it, and it is finite. Its
tiles have a width and a height, each from 1 to 4096 pixels. A staggered and a hexagonal map take `staggeraxis` and
`staggerindex`, and a hexagonal map takes `hexsidelength`.

The data of a layer is CSV, or base64 with no compression, zlib, gzip or zstd. A tileset is in the map, or in a `.tsx`
or `.tsj` file of its own. The `tileoffset` of a tileset moves each of its tiles in the draw, `x` to the right and `y`
down. A gid that no tileset takes draws nothing. A room is the size of its map, at most 32767 pixels across and down.

An animated tile of a tileset plays its frames in the draw, each for its `duration` in milliseconds. The time is that of
the steps of the game, and each such tile of the map shows the same frame at a step. The animation starts again after
its last frame, and it stays on a frame with a `duration` of 0. The flags of the tile stay those of the tile in the map.

A property of a tile that is a bool and true is a flag of the tile. The flag `solid` makes the tile solid, and a
solid instance stops at it. The flags `no_down`, `no_left`, `no_right` and `no_up` close one side of the tile for an
instance that [walks from cell to cell](game_walks.md). The event `tile.<object>.<flag>` runs for an instance over a tile with the flag. The flag
`shadow` makes the tile a shadow caster. Each side of the tile that no other tile with the flag covers blocks the
light.

A solid tile can have a surface of its own, for the ragdolls that hit it. Three properties of the tile give it, each a
number from 0 to 1 of the type `float` or `int`:

| Property | Value |
|---|---|
| `static_friction` | how firmly the tile holds a point that does not slide |
| `dynamic_friction` | how much the tile slows a point that slides |
| `restitution` | how much of its speed a point that hits the tile gets back |

A friction of the tile mixes with the friction of the object, and the result is the root of their product. Thus ice with
a friction of 0 stops no slide. The larger of the two restitutions counts. A property that the tile does not have leaves
the value of the object as it is. A map has 254 tiles with a surface at most. Of the solid tiles at one place, the last
layer with a surface gives it.

A cell of a map that is not orthogonal is a diamond or a hexagon. Its tile event and its shadow go by that shape. A tile
with the flag `solid` in a layer of such a map stops the game at its start. A tile of a hexagonal map that turns also
stops the game at its start.

Each layer of a map, and each group of layers, has these keys. Tiled gives them the same names in a `.tmx` and in a
`.tmj` file:

| Key | Value | Default |
|---|---|---|
| `offsetx`, `offsety` | the move of the layer across and down, in pixels | 0 |
| `parallaxx`, `parallaxy` | the share of the moves of the view that the layer takes, 1 for a layer of the room | 1 |
| `opacity` | the opacity of the layer, from 0 to 1 | 1 |
| `tintcolor` | a color `#rrggbb` or `#aarrggbb` that multiplies each color of the layer, with its alpha in the opacity | `#ffffff` |
| `visible` | 1 or `true`, else 0 or `false`: a layer with 0 does not draw | 1 |

A layer in a group adds the offsets of the group to its own. It multiplies its parallax, its opacity and its tint by
those of the group. It draws only where the group is visible too.

The object layers of a map put an instance of the object that the type of each object names. Tiled also calls the
type the class. An object of no type puts no instance, and a type that names no object stops the game at its start.
The instance comes at the top left of the object, and a tile object has its place at its bottom left.

An isometric map gives the place of an object along the axes of its cells. The instance comes where Tiled shows that
place. The place of a tile object is then the middle of its bottom.

### From room to room

`room.goto(<map>)` takes the game to another room at the end of the step. Each instance of the room ends with no destroy
event, as GameMaker ends the instances of a room that does not persist. Then the objects of the next room come with their
create events.

An instance of an object with `persistent true` goes along, as in GameMaker. It keeps its place, its variables and its
cutscenes, and it has no second create event. Its children go with it. A persistent child leaves a parent that stays behind.

Give the instance its place in the next room, and then change the room:

```text
object hero persistent true solid true sprite_index hero.walk.down
arrive.hero.stairs self.x.set(64)
arrive.hero.stairs self.y.set(32)
arrive.hero.stairs self.turn(down)
arrive.hero.stairs room.goto(cellar)
```

Put such an instance into the first room alone. An object of it in the map of the next room makes a second one.

### Sprites

A sprite is `<atlas>.<region>`: the regions of that name in the atlas, a frame for each, in the order of their
index. The bake of a skeleton names each region `<skeleton>.<animation>`. Thus a sprite of a skeleton is
`<atlas>.<skeleton>.<animation>`. It is the same sprite where the game takes the `.atlas` that the bake writes.

The origin of a frame is the pivot of its region. A region with no pivot has its origin at the top left of its
frame before the trim. The `duration` of the first region gives the time of each frame, and a sprite with none
moves a frame each step.

A packer can turn a region to save room on its page, with `rotate: true` or `rotate` and 90, 180 or 270 degrees. The
game draws such a region upright, and its normal map and its mask too. A turn by other degrees stops the game at its
start, and so does a turned region on a page that is an SVG.

## Tilemaps

A `tilemap` gives a layer of tiles the properties of the Tilemap and the Tilemap Renderer of Unity. It stands on one
line:

```text
tilemap level1 "back wall" sort_order bottom_left tile_anchor_y 1 material unlit
```

`<map>` is the name of a `map`. `<layer>` is the name of a layer of tiles in that map, in double quotes where it holds a
blank. Where layers of tiles share a name, the statement goes to the first of them. A layer has one `tilemap` at most. A
layer that the map does not hold, and a second `tilemap` of a layer, stop the game at the line of the statement.

| Key | Value | Default |
|---|---|---|
| `animation_frame_rate` | a multiple of the rate of the animations of the map file, 0 or more | 1 |
| `tile_anchor_x` | the place of a tile in its cell from the left, 0.5 for the middle | 0.5 |
| `tile_anchor_y` | the place of a tile in its cell from the bottom, 0.5 for the middle | 0.5 |
| `sort_order` | the corner whose tiles draw first: `bottom_left`, `bottom_right`, `top_left` or `top_right` | the `renderorder` of the map |
| `material` | the material of the tiles: `lit` takes the light of the lights, and `unlit` shows its own colors (Lights) | `lit` |
| `rendering_layers` | the rendering layers of the tiles, from 0 to 31, with a comma between two (Lights) | 0 |
| `detect_chunk_culling_bounds` | `auto` finds the bounds of the tiles, and `manual` takes them from the two next keys | `auto` |
| `chunk_culling_bounds_x` | the pixels past a cell to the left and the right that the draw still shows its tile for | 0 |
| `chunk_culling_bounds_y` | the pixels past a cell up and down that the draw still shows its tile for | 0 |
| `mode` | `chunk` draws the layer whole, and `individual` draws its rows among the instances | that of the map, else `chunk` |
| `sort_offset_y` | the pixels down that the depth of each row of an `individual` layer moves by | that of the map, else 0 |

The anchor moves each tile by its way from the middle of the cell. In an orthogonal map, an anchor of 1 moves a tile by
half a cell, to the right for `tile_anchor_x` and up for `tile_anchor_y`. The two anchors of an isometric or a staggered
map go along the two axes of the cell. More `tile_anchor_x` goes to the right and up, and more `tile_anchor_y` to the
left and up. The same move on both goes straight up. The anchors of a hexagonal map go by the step from a column to the
next and from a row to the next.

A layer with no `sort_order` draws in the `renderorder` of its map file. `right-down` is `top_left`, `right-up` is
`bottom_left`, `left-down` is `top_right`, and `left-up` is `bottom_right`. A map with no `renderorder`, and a map that
is not orthogonal, draw as `top_left`.

A tile whose cell is out of the view draws where the bounds reach the view. The `auto` bounds come from the size, the
offset and the anchor of the tiles. A tile past the `manual` bounds does not draw, though its image can reach the view.

### Tiles in front of a character and behind it

A character can walk behind the top of a tree and in front of its trunk. For this, give the layer of the tree the mode
`individual`, and give the character a depth that follows its place down:

```text
tilemap level1 trees mode individual
step hero.depth.set(self.y)
step hero.depth.multiply(-1)
```

Each row of the layer then has a depth of its own. That depth is the place of the foot of the row in the room, below 0,
and `sort_offset_y` moves it down first. An instance with a greater depth draws under the row. At the same depth the row
draws over the instance. The rows draw from the top of the map, whatever the `sort_order` is, and that order holds
inside a row.

Put the origin of the sprite at the feet of the character. The two places are then the same kind of place.

A map can carry the mode too. The layer has a property `tilemap_mode` with the value `individual`, and `sort_offset_y`
with a number. Tiled writes both as custom properties of the layer. The keys of a `tilemap` go before those of the map.

## Sounds

A sound is a WAV file of PCM in 8 or 16 bits, an MP3 file, or an OGG file of Vorbis. It has one or two channels, and
from 8000 to 192000 frames a second. The first bytes of the file say its format, whatever its name ends with. The game
reads each sound once as it starts. It takes the frames to 48000 a second in two channels, and one channel goes to
both. A sound plays for 10 minutes at most.

A file can give a loop. It is the first forward loop of the chunk `smpl` of a WAV file. In an OGG file, it is the
comments `LOOPSTART` and `LOOPLENGTH`, in frames of the file. A loop that does not fit the sound counts as none.

`sound <name> <file> volume <number>` gives the sound a volume of its own, from 0 to 1. Each volume of an action
goes by it: a sound with `volume 0.5` that plays at 0.5 is at a quarter of its strength. Thus one number makes a loud
file fit the others. A line with no `volume` has 1.

| Action | Meaning |
|---|---|
| `audio_play_sound(<sound> [<volume> [<pitch> [<balance>]]])` | the sound plays once |
| `music.play(<sound> [<volume> [<pitch> [<balance> [<time>]]]])` | the music plays round its loop, and comes in that time |
| `music.volume(<volume> [<time>])` | the music goes to the volume, with its balance in the middle |
| `music.stop([<time>])` | the music goes away |
| `music.keep`, `music.resume([<time>])` | the place of the music stays in mind, and the music goes on from there |
| `ambience.play`, `ambience.volume`, `ambience.stop` | the same as the music, beside it |
| `jingle.play`, `jingle.volume`, `jingle.stop` | a sound that plays once, while the music waits |
| `sounds.stop([<time>])` | each sound of `audio_play_sound` goes away |

A volume goes from 0 to 1, a pitch from 0.0625 to 16, and a balance from -1 to 1. A value that a line leaves out is a full
volume, the pitch 1 and the balance 0. A time is a count of steps, and `s` or `ms` before the first value makes it seconds
or milliseconds.

The music, the ambience and the jingle play one sound at a time each. A play of the music or of the ambience that plays
already goes on, and it takes the new volume, pitch and balance. After a jingle the music comes back in half a second. They
play on when the game goes to another room.

`audio_play_sound` plays the sound in a voice of its own, and 32 voices play at once. Where all of them play,
the sound takes the voice that is furthest into its sound. The sounds of a step play after the step, in their order.
A step plays 16 sounds at most, and a sound after them does not play.

The world keeps the sounds of each step, and the digest of the step holds them. The sound device does not change the
world. Thus a replay gives the same digests on a machine with no sound device.

## The draw

The draw has four layers, and the `layers` of a light and the `caster_layers` of an object name them. They draw in this
order:

| Layer | What it holds |
|---|---|
| `far` | the image layers of the map before its first tile layer |
| `near` | the other layers of the map before its first object layer |
| `instances` | the instances |
| `front` | the layers of the map after its first object layer |

Inside `far`, `near` and `front`, the layers draw in the order of the map. A map with no object layer has no layer in
`front`.

A layer of tiles draws the tiles in the view alone. Its parallax moves it by that share of the moves of the
view, and its opacity and its offset apply. A tile can flip across and down, and it can turn across its diagonal. A
tile that turns is as high as it was wide, and its bottom stays on the bottom of its cell. A tileset needs an image
of its own. The image is a PNG file or an SVG file.

The sprites and the tiles draw at the pixels of the window, or at the scale 1 with the upscale of `grid_snapping`. The
view shows at the largest whole scale that fits the window. Each skeleton bakes again at that scale, and each SVG paints at that scale. A PNG takes each pixel as a square
of that side. A PNG page with the `Linear` filter keeps its pixels, and the window blends them at that scale. The game does this work once at its start, and again where the scale changes.

The boxes of the sprites
stay in the pixels of the view. Thus a replay gives the same steps at each size of the window.

The instances draw in the order of their depth, the greatest depth first. The rows of an `individual` layer of tiles draw
among them ([Tilemaps](#tilemaps)). `image_xscale` and `image_yscale` scale the
sprite about its origin, and a negative one also mirrors it. `image_angle` then turns it about its origin. A scale of 0
draws nothing.

Live limbs take the scale and the turn at each end of each capsule. A capsule has one radius, and it takes the greater
of the two scales. Live limbs with a ragdoll take the mirror alone.

`image_alpha` is the opacity of the sprite. `image_blend` multiplies each color of the sprite, as GameMaker tints a
sprite, and white keeps the colors.

A sprite with a scale or a turn takes its pixels through the `filter` of its page in the `.atlas`. The second word of
`filter` is the filter that enlarges. `Nearest` gives each pixel one texel, and it is the default. `Linear` blends four
texels. The first word of a `MipMap` pair counts, as reddo2d has one size of each image.

In a window of a larger scale, each sprite on a `Linear` PNG page blends its texels too. An image that a map also draws
keeps its squares there.

Each frame of the window draws the instances and the view between their places before the step and after it. Thus the
motion is smooth at any speed of the monitor. A scale and a turn show as they are after the step.

## The run

The player runs a game in a window of its own:

```text
reddo_player <game> [--record <replay> | --replay <replay>] [--speed <steps>]
```

The window opens at the largest whole scale of the view that fits three quarters of the largest monitor. The game
steps `speed` times each second, and at most 8 steps come between two frames. The game ends where the window
closes, or where an action ends it.

The editor also runs a game, in its tab Game ([The Game](../window/game.md)). It plays the text in the window, and the
other files read from beside the file.

`--record` puts the inputs and the digest of each step into the replay file as the game ends. `--replay` takes the
inputs from the replay file in place of the keys and the pads. It ends after the last step of the file, or at the
first step whose digest differs, and it says which.

`--speed` gives the steps of each second, from 1 to 240, in place of the `speed` of the game. A step does the same
work at each speed, and the digests stay the same. A slow speed shows fast action one step at a time, and a replay at
a slow speed shows each step of a record.

A replay file is a text of lines. Its head names the game. Each input comes before its step, and the digest of the
world comes after the step:

```text
replay demo
0 key Left pressed
0 pad 0 axis 0 -12000
0 digest 000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
1 key Left released
```

The head of a game with numbers of chance has their start too, as in `replay dice chance 812734519`. Thus the record
throws the same dice again. Each new play has another start, and a record with none begins with that of reddo.

A key is `pressed` or `released`. A pad input is `button`, `axis`, `joined` or `left`, with its pad, its control and
its value. A `blur` is the loss of the focus of the window, and each key that is down lets go. A digest is 64 hex
digits. A step with no digest goes on with no check.

## Objects

`object <chain>` and its keys give what the instances of an object have. [Objects of a game](game_objects.md) has each key,
with the skins and the depth of the scene.

## Variables

`variable <object> <name> <value>` gives each instance of the object, and of each object that has it as a parent, the
variable `<name>` at the value. An object that names a variable of its parent gives it a new value. A variable must not
have the name of a variable that the world keeps.

### Global variables

`global <name> <value>` gives the game a variable that is of no instance, as GameMaker has them under `global`. It stays
as the game goes to another room. Use it for the gold of the player, for a door that is open, or for how far a story is:

```text
global gold 100
global door_open false
collision.hero.coin global.gold.add(5)
collision.hero.door global.door_open.equal(true) room.goto(cellar)
draw_gui draw_text(global.gold px 8 8)
```

The name has no dot. The value is a number, or a truth. `true` is 1 and `false` is 0.

The number has 64 bits. A whole number keeps each digit up to 4611686018427387903. A number with a fraction, or a
greater one, is a double of IEEE 754. The game thus sets no limit of its own, and a limit is a rule of the game:

```text
global.gold.add(50)
if global.gold.above(9999)
  global.gold.set(9999)
end
```

An action or a condition names the variable as `global.<name>`, and a value can name it in the same way. A variable of an
instance has a smaller range, from -32768 to 32767. Where it takes a global variable past that, it gets the nearest
value of its range.

### Arrays and structs

`array <name> [<number>]...` gives the game an array with numbers, as the members of a party. The first element has the
index 0:

```text
array party 1 2
cutscene recruit
  if global.party.not_contains(4)
    global.party.push(4)
  end
end
```

`array <name> struct <property>...` gives a pointer array, whose elements are structs. Use it for things that have properties, as the
actors of a game. `struct <array> <index> [<property> <number>]...` gives one of them. A property that the line leaves out
is 0. An index with no struct has no properties, as the index 0 here:

```text
array actors struct hp mhp level
struct actors 1 hp 450 mhp 450 level 1
struct actors 2 hp 320 mhp 320 level 1
global.actors[1].hp.add(-50)
```

An element is `global.<name>[<index>]`, and a property is `global.<name>[<index>].<property>`. Each takes the actions and
the conditions of a global variable. `global.<name>.length` is the count of the elements, and it is a value or a condition.
The index is a whole number, or it is another reference of `global`. Thus the line below takes 10 from the first member of
the party, and the loop heals each member:

```text
global.actors[global.party[0]].hp.add(-10)

cutscene inn
  global.at.set(0)
  while global.at.below(global.party.length)
    global.actors[global.party[global.at]].hp.set(global.actors[global.party[global.at]].mhp)
    global.at.add(1)
  end
end
```

A reference has 4 indexes inside each other at most. Where an index is past its array, the action does nothing and the
condition fails. An array has no greatest count of its own. All the arrays of a game together have up to 524288 elements
and numbers of structs, and a `push` past that does nothing. A pointer array keeps its structs, and it takes no
`push`, `remove` or `clear`.

## Instances

`instance <object> <x> <y>` and its keys put an instance of the object at the place when the game starts, in the room
where the game starts. The objects of the first room come after them. The keys are these:

| Key | Value |
|---|---|
| `depth` | the depth of the instance |
| `visible` | a truth: the instance draws |
| `image_speed` | the speed of its image |
| `image_xscale`, `image_yscale` | its scales |
| `image_angle` | its turn in degrees |
| `image_alpha` | its opacity, from 0 to 1 |
| `active_self` | a truth: the instance comes active |
| `name` | its name, as a GameObject of Unity has one, in quotes where it has a blank |
| `parent` | the name of its parent, an instance of a line before it |

Each key of a value takes the place of the value of the object for that instance alone. An instance with no key has the value of
its object. The create event of the instance runs after its values.

No two instances of the start have one name. An instance with a parent is a child, and its line gives its place, its
scales and its turn inside those of its parent. A name of no instance, or of one on the same line or a later one, stops
the game at the line of the child.

A child moves, turns and scales with its parent, as the Transform of Unity does. Its own rules and its own motion read
and write its values in the room, and it keeps its new values inside its parent. A child with a turn in a parent with
two sizes of scale has a skew, and it draws with it. The end of a parent ends each of its children, with their destroy
events. An instance that comes in the play has no parent until a rule gives it one (Actions and conditions).

The children take the change of their parents two times in a step: after the solid tiles stop the instances, and before
the view moves. Thus a rule reads the place that a child had at the last of the two. The solid tiles do not stop a child
that its parent takes along. Two instances with one parent at the top do not push each other.

An instance is active where its own `active_self` is true, and that of each instance above it, as `activeInHierarchy`
of Unity is. An instance that is not active stays in the world with its values and goes with its parent. It runs no
event, it does not move, it has no mask and it does not push. Its alarms wait, and its frame stays. It does not draw,
and it has no light and no shadow caster.

The create event of an instance that comes not active waits until the first time that it is active. An instance that
never was active ends with no destroy event. These are the rules of `Awake` and `OnDestroy` of Unity.

## Lights

A room can have lights, and an object can cast a shadow. [Lights of a game](game_lights.md) has each statement and each key.

## Events

An event has conditions and actions. [Events and actions of a game](game_events.md) has each of them.

## Cutscenes

A cutscene is a list of steps that run one after another, with waits between them. [Cutscenes of a
game](game_cutscenes.md) has each step.

## Texts

`draw_gui` takes no action but `draw_text` and `draw_healthbar`, and they draw in no other event. The draw of the GUI
reads the world and changes nothing in it. Its conditions hold or fail as the conditions of a step do. The texts and
bars of `draw_gui` draw first. Then those of each instance draw, in the order of the draw of the instances.

The value of a text is one word. A variable draws as GameMaker writes a number: a whole number has no point, and any
other number has two figures after its point. Any other word draws as it is. A text draws over the view, in the font of
the `font` line. A `.pen` font draws in white, and a bitmap font has the colors of its image.

A health bar draws as GameMaker draws one. Its amount is a number or a variable, and it is kept from 0 to 100. The back
of the bar is black, and it covers the corners and each pixel between them. The fill starts at the first corner and
goes toward the second by the amount. Its color goes from red at 0 to green at 100. The bars draw under the texts.

The size and the place of a text are in the pixels of the view. The view shows at the largest whole scale that fits
the window. A text draws at the pixels of the window, at its size times that scale. Thus a text stays sharp where
the view shows each of its pixels as a square.

Each glyph of a text bakes once into the atlas of the compositor, as the
game starts. It bakes again where the window changes its size and the scale changes with it. A text past the edge of
the picture does not draw.

## The answers

| Answer | Reason |
|---|---|
| `REDDO2D_READ` | the file reads whole |
| `REDDO2D_NO_CELL` | the pool has no cell |
| `REDDO2D_TOO_LARGE` | the file passes 64 MiB |
| `REDDO2D_NOT_TEXT` | the file holds a 0 byte |
| `REDDO2D_NO_HEAD` | a statement comes before `game` |
| `REDDO2D_UNKNOWN` | a statement, a key, an event, a verb or a word has no meaning here |
| `REDDO2D_WORD_COUNT` | a statement, a key or a chain has too many or too few words |
| `REDDO2D_NUMBER` | a word is not a number or a truth |
| `REDDO2D_RANGE` | a number is past its range |
| `REDDO2D_TEXT_LONG` | a line, a name or a chain passes its bound |
| `REDDO2D_TWICE` | a name comes twice |
| `REDDO2D_NAME_UNKNOWN` | a chain or a name names nothing, or an object comes before its parent |
| `REDDO2D_BLOCK` | a cutscene or a block of it stays open, or an `else` or a `break` has no block |
| `REDDO2D_TABLE_FULL` | the records of a table pass its bound |
| `REDDO2D_UNREAD` | a file does not read |
| `REDDO2D_SOUND_FORMAT` | a sound is not a WAV file of PCM in 8 or 16 bits, an MP3 file or an OGG file of Vorbis, in 1 or 2 channels, from 8000 to 192000 frames a second |
