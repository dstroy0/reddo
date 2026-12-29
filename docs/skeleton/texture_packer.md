# The texture packer

![The Pack Settings pane with the defaults](../images/pack_settings.png)

A texture atlas has many images on a few pages. A game then draws a whole skeleton from one texture, and that is faster
than one texture for each image. The packer writes the pages and a `.atlas` file, which says where each image is.

An [export](export.md) with Pack does the same for the images of the skeleton. The texture packer takes any folder.

## Pack a folder

1. Open Texture Packer in the menu File.
2. Give the Input folder with the images. The packer takes the PNG files and the JPEG files of the folder and of the
   folders in it.
3. Give the Output folder and the Atlas name.
4. Press Settings to change how the images go onto the pages.
5. Press Pack. A refusal shows under the button.

The command line does it too: `reddo pack <images> <folder> <name>` ([the command line](../reference/command_line.md)).

The name of an image in the atlas is its path in the folder with no end: `legs/left.png` becomes `legs/left`. Each folder
has pages of its own.

```
plain.png
size:39,36
filter:Linear,Linear
pma:true
head
bounds:2,2,32,32
offsets:16,16,64,64
```

Here `head` is at 2, 2 of the page `plain.png` and takes 32 by 32 pixels. The image was 64 by 64 with whitespace round
it, and `offsets` gives the place of the kept part in it.

## The settings

A press on a check turns it, and a press on a choice goes to its next word. Defaults puts back the values of this table.
Save writes the settings as a JSON file with the members of Spine, and Load reads such a file.

### Which pixels go in

| Setting | Default | What it does |
|---|---|---|
| Strip whitespace X, Strip whitespace Y | on | takes the clear pixels off the sides of an image, or off its top and its foot. The image still shows at its place |
| Alpha threshold | 3 | a pixel with a lower alpha counts as clear |
| Alias | on | two images with the same pixels have one place |
| Ignore blank images | off | leaves out an image with no pixel at the threshold or over it |
| Scale | 1 | the size of the images. Two scales write two atlases |
| Suffix | none | goes after the name of the atlas, one for each scale. With no suffix, each of several scales has a folder |
| Resample | Auto | how an image takes another size. Auto takes the mean for a smaller image, and Bicubic for a larger one |

### The place of the images

| Setting | Default | What it does |
|---|---|---|
| Packing | Rectangles | packs the images by their boxes. Polygons packs an image that only meshes show by its triangles, and other images can lie in the rest of its box. Grid gives each image a cell of one size |
| Rotation | on | an image can stand turned by 90 degrees, where that saves room. Grid turns none |
| Padding X, Padding Y | 2 | the pixels between two images |
| Edge padding | on | the same pixels at the edges of the page |
| Duplicate padding | off | the edge pixels of an image go on into its padding, and thus a filter takes no color from the next image |
| Fast | off | tries fewer orders. The pack ends sooner, and a page can be larger |

### The pages

| Setting | Default | What it does |
|---|---|---|
| Min width, Min height | 16 | the least size of a page |
| Max width, Max height | 2048 | the most size of a page. Images that do not fit go onto the next page |
| Power of two | off | each side is 16, 32, 64 and so on, as some old graphics chips need |
| Divisible by 4 | off | each side is a multiple of 4, as many compressed textures need |
| Square | off | the two sides are equal |
| Auto scale | off | makes the images smaller until all of them fit on one page |
| Output format | PNG | the files of the pages: PNG, JPG or WEBP |
| JPG quality | 0.9 | shows with JPG. More gives nearer colors and a larger file. A JPG has no alpha |
| WEBP quality | 1 | shows with WEBP. At 1 each pixel stays as it is, and the file is smaller than the PNG. Below 1 the colors have a loss, and the alpha stays exact |
| Premultiply alpha | on | the colors of a page carry their alpha. The atlas says so with `pma:true`, for the program that draws the page |
| Bleed | off | with Premultiply alpha off, gives the clear pixels the colors beside them. A filter then makes no dark edge |

### The atlas file

| Setting | Default | What it does |
|---|---|---|
| Atlas extension | `.atlas` | the end of the name of the atlas file |
| Filter min, Filter mag | Linear | the filters that the atlas names for the program that draws it |
| Wrap X, Wrap Y | ClampToEdge | the wrap that the atlas names |
| Format | RGBA8888 | the format of the texture that the atlas names. The file of a page stays as Output format gives it |
| Combine subdirectories | off | the images of the folders go onto the pages of the folder over them |
| Flatten paths | off | leaves the folders out of the names |
| Indexes | off | the number after the last `_` of a name is the index of the image: `walk_3` is the image 3 of `walk` |
| Legacy output | off | writes the form of the atlas for the runtimes before Spine 4 |
| Pretty print | off | puts blanks into the atlas file, for a person who reads it |
| Debug | off | draws a line round each image on the page |
| Current project | on | an image that a mesh of the open skeleton shows keeps the pixels under the mesh, also the clear ones |

## A folder with settings of its own

A file `pack.json` in a folder of images changes the settings for that folder and for the folders in it. It has only the
members that differ:

```json
{ "filterMin": "Nearest", "filterMag": "Nearest", "stripWhitespaceX": false }
```

The names are those of a file that Save writes. With `"ignore": true`, the images of the folder stay out.

## Ninepatches

An image whose name ends in `.9.png` is a ninepatch, an image with parts that stretch. The lines at its left and at its
top give those parts. The lines at its right and at its foot give the room for the content. The atlas has them as `split`
and `pad`. A ninepatch keeps its whitespace and does not turn.

## Unpack an atlas

Texture Unpacker in the menu File writes each image of an atlas into a folder, with its whitespace again.

1. Give the Atlas file. Its pages are beside it.
2. Give the Output folder.
3. Turn Unpremultiply alpha on where the colors of the pages carry their alpha.
4. Press Unpack.

An atlas from Polygons can have other images inside the box of an image. On the command line, `--project <skeleton>` clears
those pixels: `reddo unpack <atlas> <folder> --project <skeleton>`.
