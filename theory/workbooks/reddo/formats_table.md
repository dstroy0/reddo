# The formats of other programs

**Purpose:** Each format that reddo reads and writes, with the source of its rules, and how far the trip there and back
holds. The [ledger](ledger.md) has the runs. The statuses are those of the [README](README.md).

**The bar:** A file goes into a text of reddo, and an export gives the file again. Each byte must be the same. No
difference passes, whatever its size. A part that reddo does not know stays in the text with its bytes.

## The method

- The rules of a format are in a ruleset, a `.rrs` file, and not in the C code. A version of a format that writes its
  lines in another way has a ruleset of its own.
- The writer makes the file by those rules. What the file has in another way goes into the text as a statement of its own.
- An import makes the file again from its own text before it ends. Where a byte differs, it gives a note.
- The rules come from the document of the format or from the code of its writer. Where neither tells a thing, the public
  files give it.

## The table

| Format | Source of the rules | Trip there and back | What a game takes |
|---|---|---|---|
| Spine 3.5 to 5.0, JSON and binary | the runtimes and the documents of Spine | proved on the public skeletons that the [ledger](ledger.md) counts | the skeleton with its animations |
| Tiled, `.tmx`, `.tsx`, `.tx` | the TMX reference | proved, 93 of 93 | the map |
| Tiled, `.tmj`, `.tsj`, `.tj` | the JSON reference | proved, 79 of 79 | the map |
| LDtk, `.ldtk`, `.ldtkl` | the JSON format of LDtk, and the lines of its writer | proved, 66 of 66 | the levels as maps |
| DragonBones | the format document of DragonBones 5.5 and its converter | proved, 136 of 136 | the skeleton with its animations |
| Aseprite | its document of the file format | proved, 20 of 20 | its frames and its tags |
| TexturePacker, Aseprite and Animate, JSON atlases | the files of the packers | proved, 112 of 112 | the atlas, with the tags as animations |
| Starling and Sparrow, XML atlases | the class `TextureAtlas` of Starling | proved, 65 of 65 | the atlas |
| Cocos2d, `.plist` atlases | the class `SpriteFrameCache` of Cocos2d-x | proved, 116 of 116 | the atlas |
| Phaser 4, `.pct` atlases | its reader `PCTDecode.js` | proved, 4 of 4. That is each public file that a search found | the atlas |
| BMFont, text, XML and binary | the document of AngelCode | 490 of 494. The four refusals are damaged files | the font of its texts |
| Godot 2 to 4, `.tscn` and `.tres` | the code of its writer and its document | proved, 1555 of 1555 | the animations of its sprites, and the tile maps of Godot 3 and 4 |
| Defold, 22 ends | the specification of the protobuf text format, and the `.proto` files and the build code of Defold | proved, 1809 of 1809 | its atlases and tile sources, with their animations, and its tile maps |
| RPG Maker MV and MZ, `.json` | the public files of its editor | proved, 203 of 203 | its maps, with their tiles, their water and their passages. [Its events](rpgmaker_events.md) are open |
| RPG Maker XP, VX and VX Ace, in the Marshal format of Ruby | the document of the format and `marshal.c` of Ruby | proved, 248 of 248 | its maps, as those of MV |
| RPG Maker 2000 and 2003, `.lmu`, `.ldb` and `.lmt` | the tables and the code of liblcf | proved, 169 of 169 | its maps, with their water, their passages and their terrains |
| Ren'Py, `.rpy` and `.rpym` | `lexer.py` and `atl.py` of Ren'Py | proved, 916 of 916 | the images of a script, and its animations of files and pauses |
| GIF | the GIF89a specification | only in. 72 of 75 files of a public test suite have each pixel | its frames |
| Animated PNG | the PNG standard, third edition | only in. 35 of 35 files of the web platform tests have each pixel | its frames |
| GameMaker, `.yy` | the public files of GameMaker, checked with its ResourceTool | proved on the three sets that the [ledger](ledger.md) counts | the rooms as maps |

## What does not go through

| Format | What | What reddo does |
|---|---|---|
| BMFont | a file with quotes that do not close, or with blocks that are not whole | a refusal with its line |
| Godot | the binary files `.scn` and `.res`, `project.godot`, and a comment inside a value | a refusal |
| Defold | the flip of an animation, in the atlas of a game | a note. The text keeps it |
| Defold | a collection as a room that a game plays | the text alone |
| RPG Maker 2000 and 2003 | the encoding of the texts, which a file does not tell | each byte past the plain letters stays as its hex |
| RPG Maker 2000 and 2003 | the saved games, `.lsd` | a refusal |
| Phaser 4 | an image on no page, in the atlas of a game | a refusal with its line |
