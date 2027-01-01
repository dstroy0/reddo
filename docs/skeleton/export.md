# Export

![The Export dialog with the settings of a GIF](../images/skeleton_export.png)

`Export` in the menu File, or Ctrl+E, opens the Export dialog of a skeleton. Ctrl+Shift+E runs the last export again.
Each format has a command of its own in the menu Skeleton, which opens the dialog with that format. Some of them are
Export GIF, Export Animated PNG, Export Animated WebP and Export QuickTime MOV.
The formats stand at the left under Data, Image and Video. The settings of the format stand at the right, and each
format keeps its own.

| Format | Output |
|---|---|
| `JSON`, `Binary` | the data of Spine, in the output folder |
| `GIF`, `APNG`, `AWEBP` | an animated image |
| `PNG`, `WEBP`, `JPEG` | an image for each frame |
| `PSD` | one file with a layer for each frame, or a file for each frame |
| `AVI`, `MOV` | a video, with the sounds of its event keys |
| `WEBM` | a small video for a web page, as VP8 with an alpha or as AV1, with the sounds of its event keys |
| `MP4` | a small video as AV1, with the sounds of its event keys as FLAC |
| `HTML` | one page that plays the skeleton in a browser |

A press on a check turns it, and a press on a choice takes its next word. A number has a field, which also takes `+`,
`-`, `*` or `/` before a number. The slider beside the field goes over the usual range, and the field takes a number
past its end. Defaults puts the settings of the format back and keeps the output.

Save writes the settings as a file `<name>.export.json` with the members of Spine, and Load reads such a file.
[The settings of an export](../reference/export_settings.md) has each member. A file of
Spine loads here, and a file from here loads in Spine.

The output is a path from the folder of the skeleton, and thus the settings work in another folder and on another
computer. A path on another drive stays whole.

## Data

The output folder starts as the folder `export` beside the skeleton. The file has the name of the skeleton
and the extension. These are the settings:

- Format is the JSON itself, JavaScript, or Minimal with no quotes where none are necessary.
- Version is the version of Spine that reads the file. A JSON goes from 5.0 down to 3.5, and a binary down to 3.6.
  The first choice is 4.3, as 5.0 is not a release yet.
  A skeleton from Spine goes [back bit for bit](spine_import.md#the-trip-back) in its own version. Warnings shows each thing of
  the skeleton that this version does not hold, with its line.

  A binary of 4.2 and later has no count of the triangles of a mesh, and its reader works the count out from the hull.
  Each triangle goes out, and a mesh with more of them than its hull gives gets a smaller hull there. A warning says so.
- Nonessential data has the values that only the editor of Spine reads. Animation clean up takes out the keys that
  change nothing, and the text of the skeleton stays as it is.
- Export all also takes the animations, the skins and the attachments with `export false`.
- Pack makes a texture atlas beside the data. Pack source is the images that the attachments show, or each image of the
  folder of `images`. Pack target is one atlas with the name of the file, or an atlas for each skeleton.
- With Atlas per skin, a program can load the images of a skin apart. The atlas of a skin has the name of the skeleton,
  a dash and the name of the skin. An image of the skin `default` is in the atlas of the skeleton alone.

Spine has no inline shapes. With Pack, a region of inline shapes goes out as an image with one pixel for each unit.
With no Pack, such a region is a refusal.

## Images and video

Export type is the frames of animations, or the current pose. Animations and Skins are the current
one, all of them, or a single one from the list under its field. With all skins, None adds the skeleton with no skin.

An export with no skin warns where the skeleton has skin bones, as they do not show in it.

Output type makes one file, a file for each animation
or a file for each frame. An output of more files is the start of each path, and the names of the skin, the animation
and the frame follow it.

- Animation repeat plays each animation more than one time. Pause after holds its last frame for some seconds.
- Render draws the bones, the images and the other attachments. Others are the attachments `path`, `clipping`,
  `boundingbox` and `point`.
- Title text draws the name of the animation at the top of each frame, on a dark ground. The current pose has the name
  of the skeleton. An export of more than one skin has the name of the skin before it.

  The text uses the sans font of the system, and a system with no such font refuses the export. A character that the
  font does not have shows as `?`.
  In a PSD of the current pose, the title is the layer over all the others. The settings file has it as `renderTitle`.
- Smoothing takes the images from the nearest pixel at 0 to bicubic at 11. Multisample AA smooths the edges.
- Crop exports a box of the world. Maximum bounds gives each file the box of all of them.
- Size is a scale in percent, or a box that the image fits. Enlarge lets a small image grow to the box, and Pad fills
  the image to the whole box.
- Range takes the frames from its start to its end, and -1 is no end. Warm Up plays the animation some times before the
  first frame, and thus the physics comes to its motion.
- Background is transparent or a color. A GIF has a pixel that is clear or full, and Matte is the color under its
  translucent pixels.
- Compression of a PNG goes from 0 to 9, and that of a WebP, a WEBM or an MP4 from 0 to 6. A greater number takes more
  time and gives a smaller file. The compression alone changes no pixel.
- A line under some settings says what the number means. Compression has `Fast, small (default)`, `Medium (default)` and
  `Maximum (slowest)`, and Quality has `Medium` and `High (default)`.
- Lossless keeps each pixel of a WebP. With Lossless off, Quality goes from 0 to 100, and the colors come near those of
  the skeleton. The alpha stays exact. Painted images get much smaller that way. Flat shapes often take fewer bytes with
  Lossless on.
- FPS is the frames of a second. Include last frame adds the frame at the end of the animation. Forever repeats the
  animated image with no end.
- Pack puts the frames of a PNG export into a texture atlas.

## Video files

An AVI, a MOV, a WEBM and an MP4 each have encodings of their own. [Video files](export_video.md) tells
which one to take.

## The preview

Preview opens a panel with a frame of the export, its size, and about the bytes of all the files. The frame has the
loss that the file has. That is so for a JPEG, a GIF, a WEBM, an MP4, a PRORES, and a WebP with Lossless off. The slider and the arrows
pick the frame. With Crop, the box has orange corners, and a drag moves the box or its corner.
