# The settings of an export

This page has each member of a settings file, for [an export](../skeleton/export.md) and for
[the texture packer](../skeleton/texture_packer.md). Those two pages tell what each setting does to the picture.

Save in the Export dialog writes such a file, and so does Save in the settings of the packer. The names are those of Spine, and
Spine reads the files too:

```json
{
  "class": "export-gif",
  "fps": 25,
  "scale": 50,
  "background": { "r": 1, "g": 1, "b": 1, "a": 1 }
}
```

The command line takes the file after the folder of the output. `--set <name>=<value>` changes one member after that:

```sh
reddo export robot.skeleton out robot.export.json --set fps=12
```

- A member that the file leaves out has its default. A member that the format does not have is an error for `--set`.
- `class` names the format: `export-json`, `export-binary`, `export-gif`, `export-png`, `export-apng`, `export-webp`,
  `export-awebp`, `export-psd`, `export-jpeg`, `export-avi`, `export-mov`, `export-webm`, `export-mp4` or `export-html`.
- A truth is `true` or `false`. A word can have capitals or not.
- A list has brackets, also on the command line: `--set "packAtlas.scale=[1,0.5]"`.

## Each format

| Member | Default | Value |
|---|---|---|
| `input` | none | the skeleton, or a folder of skeletons |
| `output` | none | the file or the folder that the export writes |
| `open` | `false` | opens the output after the export |

## Data

These are the members of a JSON and of a binary. The JSON alone has `format`, `prettyPrint` and `all`.

| Member | Default | Value |
|---|---|---|
| `extension` | `.json`, `.skel` | the end of the name of the file |
| `version` | `4.3` | the version of Spine that reads the file, from `3.5` to `5.0` |
| `format` | `JSON` | `JSON`, `JavaScript` or `Minimal` |
| `prettyPrint` | `false` | puts line ends and blanks into the file |
| `nonessential` | `true`, for a binary `false` | also writes what only the editor of Spine reads |
| `cleanUp` | `false` | leaves out the keys that change nothing |
| `all` | `false` | also takes what has `export false` |
| `warnings` | `true` | says what the version does not hold |
| `packAtlas` | none | the settings of [the packer](#the-packer), which turn the atlas on |
| `packSource` | `attachments` | `attachments` for the images that show, or `imagefolders` for each image of the folder |
| `packTarget` | `single` | `single`, `perskeleton` or `perskin` |

## Images and video

The formats that draw have these members. `packAtlas` is a member of a PNG export too.

| Member | Default | Value |
|---|---|---|
| `exportType` | `animation` | `animation`, or `pose` for the current pose |
| `skeletonType` | `single` | `all`, `separate`, `single` or `current` |
| `skeleton` | none | the name of a single skeleton |
| `animationType` | `current` | the same words for the animations |
| `animation` | none | the name of a single animation |
| `skinType` | `current` | the same words for the skins |
| `skin` | none | the name of a single skin |
| `skinNone` | `false` | with all skins, also the skeleton with no skin |
| `outputType` | `singleFile` | `singleFile`, `filePerAnimation` or `filePerFrame`. A PSD also has `frame` and `layers` |
| `renderImages` | `true` | draws the images |
| `renderBones` | `false` | draws the bones |
| `renderOthers` | `false` | draws the paths, the clips, the boxes and the points |
| `renderTitle` | `false` | draws the name of the animation |
| `scale` | 100 | the size in percent |
| `fitWidth`, `fitHeight` | 0 | the box that the image fits, 0 for none |
| `enlarge` | `false` | a small image grows to the box |
| `pad` | `false` | fills the image to the whole box |
| `maxBounds` | `false` | gives each file the box of all of them |
| `cropX`, `cropY` | 0 | the corner of a box of the world |
| `cropWidth`, `cropHeight` | 0 | the size of that box, 0 for no crop |
| `background` | none | a color, as `r`, `g`, `b` and `a` from 0 to 1, or as the text `"ffffffff"` with red first. With none, the image is transparent |
| `fps` | 30, for a GIF 50 | the frames of a second |
| `lastFrame` | `false` | adds the frame at the end of the animation |
| `rangeStart`, `rangeEnd` | -1 | the first and the last frame, -1 for none |
| `warmUp` | 1 | how many times the animation plays before the first frame |
| `smoothing` | 8 | from 0, the nearest pixel, to 11, bicubic |
| `msaa` | 0 | the samples that smooth the edges: 0, 2, 4, 8 or 16 |

## The members of some formats

| Member | Formats | Default | Value |
|---|---|---|---|
| `animationRepeat` | GIF, APNG, AWEBP and video | 1 | how many times each animation plays |
| `animationPause` | the same | 0 | the seconds that its last frame stays |
| `repeat` | GIF, APNG, AWEBP, AVI, MOV | `true` | the file plays with no end |
| `compression` | PNG, APNG, PSD, WebP and video | 6. For a WebP, a WEBM and an MP4 4 | from 0 to 9 for a PNG, and to 6 for those three |
| `quality` | JPEG, GIF, WebP and video | 90. For a GIF 8 | from 0 to 100. For a GIF from 1 to 10 |
| `lossless` | WebP, AWEBP | `true` | keeps each pixel |
| `encoding` | PSD, AVI, MOV, WEBM, MP4 | RLE for a PSD, PNG for an AVI and a MOV, VP8 for a WEBM, AV1 for an MP4 | `RAW`, `PNG`, `JPEG`, `RLE`, `ZLIB`, `PRORES`, `VP8`, `AV1` or `MPEG4`, as [the format](../skeleton/export_video.md) takes them |
| `audio` | video | `true` | the sounds of the event keys |
| `audioEncoding` | AVI | `PCM` | `PCM` or `AC3` |
| `colors` | GIF | 256 | the most colors of a frame |
| `colorDither` | GIF | 0.5 | from 0 to 1, how far the colors mix by dots |
| `transparency` | GIF | `true` | keeps the clear pixels |
| `alphaThreshold` | GIF | 8 | a pixel with a lower alpha is clear |
| `alphaDither` | GIF | 0.4 | from 0 to 1, how far translucent edges mix by dots |
| `alphaDitherType` | GIF | `pattern` | `diffusion`, `pattern` or `noise` |
| `alphaDitherOption` | GIF | `normal` | `normal`, `compress` or `expand`: how much of the alpha takes the dots |

## The names in the dialog

Most members have the name of their row in [the Export dialog](../skeleton/export.md). These rows have other words:

| Row | Member |
|---|---|
| Output folder, Output file, Output prefix | `output`. The dialog takes the word that fits the format and the output type |
| Open after export | `open` |
| Single file, File per animation, File per frame | the words of `outputType` |
| Fit width, Fit height | `fitWidth`, `fitHeight` |
| Range start, Range end | `rangeStart`, `rangeEnd` |
| Crop X, Crop Y, Crop width, Crop height | `cropX`, `cropY`, `cropWidth`, `cropHeight` |
| Color dither | `colorDither` |
| Alpha dither, Alpha dither type, Alpha dither option | `alphaDither`, `alphaDitherType`, `alphaDitherOption` |
| Image folders | `imagefolders`, a word of `packSource` |
| Single atlas, Atlas per skeleton, Atlas per skin | `single`, `perskeleton` and `perskin`, the words of `packTarget` |

A word beside a number says what the number gives, such as Medium for a quality from 65 to 70.

## The packer

These are the members of `packAtlas` in the file of an export, and those of a `pack.json`. On the command line of an export,
a member has `packAtlas.` before its name, as in `--set packAtlas.maxWidth=512`. `reddo pack` takes the names alone.

| Member | Default | Value |
|---|---|---|
| `stripWhitespaceX`, `stripWhitespaceY` | `true` | cuts the clear edges off |
| `alphaThreshold` | 3 | a pixel with a lower alpha is clear |
| `rotation` | `true` | an image can stand turned |
| `alias` | `true` | equal images have one place |
| `ignoreBlankImages` | `false` | leaves out an image with no pixel |
| `packing` | `rectangles` | `rectangles`, `polygons` or `grid` |
| `fast` | `false` | tries fewer orders |
| `minWidth`, `minHeight` | 16 | the least size of a page |
| `maxWidth`, `maxHeight` | 2048 | the most size of a page |
| `pot` | `false` | each side is a power of two |
| `multipleOfFour` | `false` | each side is a multiple of 4 |
| `square` | `false` | the two sides are equal |
| `autoScale` | `false` | makes the images smaller until they fit on one page |
| `paddingX`, `paddingY` | 2 | the pixels between two images |
| `edgePadding` | `true` | the same pixels at the edges of a page |
| `duplicatePadding` | `false` | the edge of an image goes on into its padding |
| `scale` | `[1]` | a list of the scales, one atlas for each |
| `scaleSuffix` | `[""]` | a list of the ends of the names of those atlases |
| `scaleResampling` | `["auto"]` | a list of `auto`, `nearest`, `bilinear` or `bicubic` |
| `outputFormat` | `png` | `png`, `jpg` or `webp` |
| `jpegQuality` | 0.9 | from 0 to 1 |
| `webpQuality` | 1 | from 0 to 1. At 1 each pixel stays |
| `premultiplyAlpha` | `true` | the colors of a page carry their alpha |
| `bleed` | `false` | gives the clear pixels the colors beside them |
| `bleedIterations` | 2 | how many pixels far those colors go |
| `filterMin`, `filterMag` | `Linear` | `Nearest`, `Linear`, `MipMap`, `MipMapNearestNearest`, `MipMapLinearNearest`, `MipMapNearestLinear` or `MipMapLinearLinear` |
| `wrapX`, `wrapY` | `ClampToEdge` | `ClampToEdge`, `Repeat` or `MirroredRepeat` |
| `format` | `RGBA8888` | `RGBA8888`, `RGBA4444`, `RGB888`, `RGB565`, `Alpha`, `LuminanceAlpha` or `Intensity` |
| `atlasExtension` | `.atlas` | the end of the name of the atlas |
| `combineSubdirectories` | `false` | the folders below share the pages of the folder |
| `flattenPaths` | `false` | leaves the folders out of the names |
| `useIndexes` | `false` | the number after the last `_` of a name is an index |
| `legacyOutput` | `false` | writes the atlas of the runtimes before Spine 4 |
| `prettyPrint` | `false` | puts blanks into the atlas |
| `debug` | `false` | draws a line round each image |
| `currentProject` | `true` | an image keeps the pixels under the meshes of the open skeleton |
| `limitMemory` | `true` | stays in the file for Spine. reddo holds one page at a time in each case |

A `pack.json` in a folder of images has two more. `ignore` leaves the folder out. `separator`, `_` by default, stands between
a name that ends in a digit and the number of its page.
