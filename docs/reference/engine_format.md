# GameMaker and LDtk files

reddo takes the rooms, the tilesets and the sprites of [GameMaker](https://gamemaker.io), and the projects and the levels
of [LDtk](https://ldtk.io). Each file becomes a text, and that text becomes the same file again, bit for bit.

```text
reddo import rooms/start/start.yy
reddo export rooms/start/start.map out gamemaker
```

| File | Text | Word of the export |
|---|---|---|
| a room of GameMaker, `.yy` | `.map` | `gamemaker` |
| a tileset of GameMaker, `.yy` | `.tileset` | `gamemaker` |
| a sprite of GameMaker, `.yy` | `.sprite` | `gamemaker` |
| another resource of GameMaker, `.yy` | `.asset` | `gamemaker` |
| a project of LDtk, `.ldtk` | `.map` | `ldtk` |
| a level of LDtk in its own file, `.ldtkl` | `.level` | `ldtk` |

## A room

```text
format gamemaker2024
map name start parent folders/Rooms.yy height 720 width 1280 :
  order name inst_1
  objectgroup name Instances :
    object name inst_1 object obj_hero x 320.0 y 416.0
    object name inst_2 object obj_door scalex 2.0 x 960.0 y 416.0
  end
  imagelayer depth 100 name Background image spr_sky
end
```

`format` is the first statement. It names the version of the program, as each version writes its files in its own way:

| Format | Files |
|---|---|
| `gamemaker2024` | GameMaker from 2024 on |
| `gamemaker2023_11` | GameMaker 2023.11 |
| `gamemaker2023` | GameMaker 2023 |
| `gamemaker2022` | GameMaker 2022 |
| `gamemaker2_3` | GameMaker 2.3 |
| `gamemaker2` | GameMaker Studio 2.0 to 2.2 |
| `ldtk` | LDtk 1.5 |
| `ldtk_early` | LDtk before 1.5 |

The import finds the format by itself. The statement can have more keys, for the lines of the file:

| Key | Meaning |
|---|---|
| `variant` | the layout of the lines, where a version has more than one |
| `lead`, `tail` | the empty lines before the file and after it |
| `mark 1` | the file begins with the mark of UTF-8 |
| `crlf 1` | the lines end as those of Windows |

Thus the export writes the same bytes again. The templates, extensions and samples that GameMaker publishes
have 2390 different rooms, sprites and tilesets, and each one comes back with each of its bytes.

## Statements

The lines have the form of [the map format](map_format.md): a word, its keys with their values, and a body from `:` to
`end`. A room uses the words of Tiled for the things that both have.

| Statement | Thing of GameMaker | Thing of LDtk |
|---|---|---|
| `map` | room | project |
| `level` | | level |
| `objectgroup` | instance layer | |
| `object` | instance | entity |
| `layer` | tile layer | layer |
| `imagelayer` | background layer | |
| `assetlayer` | asset layer | |
| `pathlayer` | path layer | |
| `effectlayer` | effect layer | |
| `layerfolder` | folder of layers | |
| `graphic`, `sequencegraphic`, `particlesystem`, `textitem` | sprite, sequence, particle system and text of an asset layer | |
| `property` | changed variable of an instance | |
| `effectproperty` | value of an effect | |
| `view` | camera view | |
| `order` | an instance in the creation order | |
| `tile`, `autotile` | | tile |
| `field` | | value of a field |

A key that has its usual value stays out of the text. Thus an instance shows its name, its object and its place, and its
color only where it is not white. The export puts the others back.

The name of an object, a sprite or a tileset stands for its reference: `object obj_hero` is the name `obj_hero` and the
path `objects/obj_hero/obj_hero.yy`.

## In Tiled and in a game

```text
reddo export world.map maps tiled
reddo export rooms/start/start.map maps tiled
```

The first line writes a TMX file into `maps` for each level of a project of LDtk, with the name of the level. The second
one writes the room `start` of GameMaker. A game reads both texts too. A project of LDtk is then the map of its first
level.

### A project of LDtk

| LDtk | Tiled |
|---|---|
| a tileset | a tileset with its image |
| a layer of tiles | a layer. A tile on another one goes into a second layer above it |
| the values of an IntGrid layer | a layer of the class `values`, with a tile of the color of each value |
| a tile between two places of the grid | an object with a `gid`, in an object layer of the class `tiles` |
| a layer with another size of tile | an object layer of the class `tiles` or `values` |
| an entity | an object with its name as its type |
| a field of an entity or of a level | a property |
| the color and the image of a level | the background color and an image layer |
| the parallax of a layer | `parallaxx` and `parallaxy`, which are 1 less the factor of LDtk |

Tiled has one size of tile for a map. The size that most layers have is that of the map. The export writes the colors of
the values as an image beside the maps, `<project>.<layer>.png`. Where a layer has tiles too, they lie on its values, and
the values do not show. A game does not draw the values.

A project can keep each level in a file of its own, `.ldtkl`. The export reads these files from the place that the
project has for them.

### From Tiled to LDtk

```text
reddo import world.ldtk
reddo export world.map maps tiled
reddo export world.map out ldtk maps
```

Change the maps in Tiled after the second line. The third line writes `out/world.ldtk`, with the changes of the maps in
the folder `maps`. A level with a file of its own goes into `out` too, at its place in the project. A level with no map
in the folder stays as it is. The project in the first folder does not change.

Only what changed in Tiled goes into the project. The rest keeps each byte: the rules, the definitions, the world, and
each level with no change.

| Change in Tiled | Project of LDtk |
|---|---|
| a tile on a layer | the tile, its flips and its cell |
| a tile on a layer of values | the value |
| an object with a tile, new, moved or deleted | the tile |
| an object, moved, with another size, or deleted | the entity |
| a new object, or a copy of one | an entity with the fields of the first one, and an `iid` of its own |
| a property | the field of the entity or of the level |
| the eye of a layer | `visible` of the layer |
| the background color | the color of the level |

The export says each change that a project does not take, and that part of the project stays:

- the size of a level, and an infinite map. Change the size in LDtk
- a new or deleted layer, and the place, the opacity and the parallax of one. They are in the definitions of the project
- a tile of another tileset than that of its layer
- the rotation of an object, and a quarter turn of a tile. The tile goes in with its flips alone
- a new tile on a layer that LDtk draws by rules, if the layer has no other tile
- an object whose type is no entity of the project, and a property that is no field

LDtk draws the tiles of its rules again when it needs to. A change of such a tile in Tiled then goes. Change the values
of the layer for a change that stays.

### A map of Tiled as a new project of LDtk

```text
reddo import level.tmx
reddo export level.map out ldtk
```

The second line writes `out/level.ldtk`, a project of LDtk 1.5.3 with the map as its one level. The paths of the images go
from the folder of the map. Thus put the project beside the map, or the images beside the project.

| Tiled | LDtk |
|---|---|
| a tileset, also one in a file of its own | a tileset |
| an image of its own in a tileset | a tileset with that image |
| a layer of tiles | a layer of the type `Tiles`, one for each of its tilesets |
| an object layer | a layer of the type `Entities` |
| the type of an object | an entity. An object with no type has its name, or `Object` |
| a property of an object | a field. A property with an object becomes a reference to its entity |
| a property of a class | a field for each member, such as `place_depth` |
| a property of the map or of a layer | a field of the level. That of a layer has the name of the layer first |
| an image layer | a layer with one entity, `Image`, whose tile is the image |
| a group | its layers, with its opacity, its place and its parallax |
| the properties, the shapes and the animation of a tile | the custom data of the tile, as the statement of the map text |

A name in LDtk has letters, digits and `_`. Another name goes in with `_` for its other bytes, and the text of its
definition keeps the name of Tiled.

An entity has no place for some things of an object. They are fields with the prefix `tiled_`:

- `tiled_name`, where the object has a name and a type
- `tiled_rotation`, and `tiled_visible` for an object that does not show
- `tiled_x`, `tiled_y`, `tiled_width` and `tiled_height`, where the number is not a whole pixel
- `tiled_tile`, `tiled_flip_across`, `tiled_flip_down` and `tiled_flip_diagonal`
- `tiled_polygon`, `tiled_polyline`, `tiled_ellipse`, `tiled_capsule`, `tiled_point` and `tiled_text`
- `tiled_template`, for an object of a template. Its values are in the fields too

LDtk has no map with hexagons or in an isometric view, no infinite map, and no tiles that are no squares. Such a map is a
refusal. A quarter turn of a tile stays out, and so does a tile whose tileset or image does not read. The export tells
the count of them for each layer.

### A room of GameMaker

| GameMaker | Tiled |
|---|---|
| a tile layer | a layer, with the turns and the flips of its tiles |
| its tileset | a tileset with the image of its sprite |
| an instance | an object with the name of its object as its type |
| the rotation of an instance | the rotation, with the clock |
| its scale and its color | the properties `scalex`, `scaley` and `colour` |
| an asset layer | an object layer |
| a sprite on an asset layer | an object with the picture of the sprite, with its scale and its flips |
| a sequence, a particle system or a text | an object at its place |
| a folder of layers | a group |
| a background with a sprite | an image layer, with its repeats |
| a background with only a color | an image layer with no image. The lowest one gives the background color |
| an effect layer or a path layer | an object layer with no object |

The room stays in its project, as the export reads the files of its tilesets and its sprites. A map in Tiled has whole
tiles, and thus a room can grow to the next one.

Nothing of the room gets lost. What Tiled has no word for goes along as a property with the prefix `gamemaker.`. These
are the depths, the views, the creation order, the settings of the room, and each other member. Leave these properties as they
are, and the room comes back with each byte that it had.

### From Tiled to GameMaker

```text
reddo import level.tmx
reddo export level.map out gamemaker
```

The second line writes `out/level.yy`. Put it into the folder `rooms/level` of a project, and add the room to the
project. A room that came from GameMaker goes back in the version of GameMaker that it had. A map that begins in Tiled
becomes a room of GameMaker 2024, in the asset browser beside the folders. The project must have the things that the room
names:

| Name in the room | Name in Tiled |
|---|---|
| a tileset | the name of the tileset |
| an object | the type of the object |
| the sprite of an asset or of a background | the folder in `sprites` of the image, or else the name of its file |

In Tiled you can move, turn, scale, copy, add and delete. Each change goes into the room, and each other member stays as
it was:

- An object with a type becomes an instance.
- An object with a tile that has its own image, and with no type, becomes a sprite on an asset layer.
- A group becomes a folder of layers.
- A copy of an instance gets a name of its own.

A map that begins in Tiled can have things that a room does not:

- A layer of a room has one tileset. A layer with the tiles of two goes out as two layers.
- The first tile of a tileset is always empty in GameMaker. The export gives a note for a layer that has it.
- An object with no type and no picture stays out, and so does the size of an object with a type.
- A map with other cells than squares and an infinite map do not export.

The checks of reddo send the 387 rooms of 131 public projects of GameMaker there and back, from 2.0 to 2026. Each room
comes back with each byte that it had. The ResourceTool of GameMaker loads the rooms that changed in Tiled.

### Images and notes

The paths of the images go from the folder of the project. Thus write the maps into that folder, or move the images with
them. The export gives a note for each thing that stays out.

## Values

- A number, `true`, `false` and `null` are as in JSON.
- A list of a few numbers is one word: `[16,32]`.
- Another word is a text. A text that looks like a number goes in double quotes: `"1.0"`.
- In quotes, `&quot;` is a quote and `&amp;` is `&`. Each other escape is that of JSON, as `\n`.

## Tiles

The tiles of a layer are rows of numbers:

```text
layer depth 100 name Tiles height 2 width 4 tileset walls :
  data.packed :
    5 5 5 5
    1 2 2 0
  end
end
```

`data.packed` is for a layer that GameMaker 2024 keeps as runs. Change the numbers, and the export makes the runs again.
In the other formats the key is `data`.

## Other members

A member that the ruleset of the program does not have stays in its place. Then the statement has the word `object` or
`list`:

```text
extra object x 1 y [2,3] :
  names list :
    item first
    item second
  end
  set z 4
end
```

`item` is one item of a list, and `set` gives the members after a body.

The keys of a statement can have any order, and so can the statements of a body. The file has the order of its program.
The items of one list stay one after the other.

An object of a list whose members are not those of its kind has the word `object` after its name:

```text
object object name inst_1 x 8.0 y 16.0
```

The import makes the file again from its text and compares the two. A file that a person changed by hand can have other
blanks than those of its program. Then the text has a line for each such place, before the first statement:

```text
format gamemaker2024
blank 1448 "\n\t\t"
```

The number counts the words of the file before the blanks. `\t` is a tab, `\n` a line end and `\r` a return. You can
delete these lines, and the file then has the blanks of its program.
