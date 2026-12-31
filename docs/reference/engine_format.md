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

A level of LDtk and a room of GameMaker go out as maps of Tiled, and a game reads those maps. The page
[Rooms and levels in Tiled and in a game](engine_tiled.md) tells how. It also tells how a map comes back.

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
