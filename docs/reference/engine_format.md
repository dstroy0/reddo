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
| a tile between two places of the grid | an object with a `gid` |
| an entity | an object with its name as its type |
| a field of an entity | a property |
| the color of a level | the background color |

Tiled has one size of tile for a map. The size that most layers have is that of the map, and a layer with another size
stays out. The values of an IntGrid layer have no picture and stay out too.

### A room of GameMaker

| GameMaker | Tiled |
|---|---|
| a tile layer | a layer, with the turns and the flips of its tiles |
| its tileset | a tileset with the image of its sprite |
| an instance | an object with the name of its object as its type |
| the rotation of an instance | the rotation, with the clock |
| its scale and its color | the properties `scalex`, `scaley` and `colour` |
| a background with a sprite | an image layer, with its repeats |
| a background with only a color | the background color |

The room stays in its project, as the export reads the files of its tilesets and its sprites. An asset layer and a path
layer stay out, and so does the creation order. A map in Tiled has whole tiles, and thus a room can grow to the next one.

### From Tiled to GameMaker

```text
reddo import level.tmx
reddo export level.map out gamemaker
```

The second line writes `out/level.yy`, a room of GameMaker 2024. Put it into the folder `rooms/level` of a project, and
add the room to the project. The project must have the things that the room names:

| Name in the room | Name in Tiled |
|---|---|
| a tileset | the name of the tileset |
| an object | the type of the object |
| the sprite of a background | the folder in `sprites` of the image, or else the name of its file |

A room of a public project goes to Tiled and back with the same instances, tiles and backgrounds. A map that begins in
Tiled can have things that a room does not:

- A layer of a room has one tileset. A layer with the tiles of two goes out as two layers.
- The first tile of a tileset is always empty in GameMaker. The export gives a note for a layer that has it.
- An object with no type stays out, and so does the size of an object.
- A map with other cells than squares and an infinite map do not export.

### Images and notes

The paths of the images go from the folder of the project. Thus write the maps into that folder, or move the images with
them. The export gives a note for each thing that stays out, except for the creation order.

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

The import makes the file again from its text and compares the two. A file that a person wrote with other blanks or line
ends does not come back the same, and the import gives a note.
