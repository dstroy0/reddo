# The import from Spine

reddo imports Spine skeleton data from its JSON export (`.json`) or its binary export (`.skel`), versions
3.5 to 5.0. Run **Assets > Import Spine Skeleton** (Ctrl+Alt+I), or `reddo import` at the command line.
A file that does not import does not stop the next one. For each file, the import:

1. Converts the bones, slots, skins, constraints, attachments and animations to a `.skeleton` file
   beside the export, with the same base name.
2. Unpacks the texture atlas into one PNG per region, in the images folder that the skeleton data
   names. The atlas is the `.atlas` file with the base name of the export, else the one `.atlas` file
   in its folder. Rotated regions turn back, stripped whitespace comes back as transparent pixels,
   and pages with premultiplied alpha convert to straight alpha. A region or a page that does not
   unpack does not stop the others, and each gives its own error.

   With more `.atlas` files, each gives the regions that the skeleton uses. A page with straight
   alpha goes before one with premultiplied alpha. Where the export names no images folder, the PNGs
   go into `images/` beside it, and the skeleton names that folder. The same goes for a folder on a
   drive, such as `C:/art/`.

   Each PNG stays in the images folder. A `..` in the name of a region, a drive or a `\` becomes its
   percent escape, such as `%2e%2e`.
3. Writes a digest of each file into `<name>.import` beside the export.

Then reddo opens the first new skeleton.

A second import writes over the files of the first one. A file that you changed stays, and the new
file goes beside it, such as `hero.new.skeleton` or `arm.new.png`. A skeleton that no import wrote
stays in the same way. A PNG that no import wrote stays, with no new file beside it. An images folder
outside the folder of the export has no digests, and each PNG that is already there stays.

Spine is y-up, and a positive rotation is counterclockwise. reddo2d is y-down, and a positive
rotation is clockwise. Thus the import negates each y, each rotation and each shear, and it flips the
bend direction of each IK constraint. A value that the skeleton format cannot hold stops the import of that skeleton, with
the file and the reason. The error gives the line of a JSON export, or the byte of a binary export.
The atlas unpacks all the same.

## The trip back

A skeleton that you do not change goes back to Spine as the same file, bit for bit. This holds for the JSON of the versions
3.5 to 5.0, and for the binary of the versions 3.6 to 5.0. Use the version of the file and its settings:

```
reddo import hero.json
reddo export hero.skeleton out json --set version=4.2 --set prettyPrint=true
```

The skeleton keeps what the file has beyond its pose:

- the hash and the whole version;
- the order of the names, where it is not that of their bytes;
- the turns and the curves of a version before 4.0;
- the table of texts of a binary;
- the vertices that have no weights in a file of 5.0.

They are statements of [the skeleton format](../reference/skeleton_format.md#the-head), and the pose reads none of them. The
hash stays as it is when you change the skeleton.

Version 5.0 also has shapes, groups, scissors and constraints of the type `range`. The import does not hold them yet. It
refuses a file where a drawing needs one, and it gives a note for a member that it leaves out.

An export to another version of Spine has the names, the numbers and the lines of that version. A thing that it does not
hold gives a warning with its line.

The word `import` of [the command line](../reference/command_line.md) takes many files at once, and it can put their
animations into a skeleton that you have.
