# Export

![The Export dialog with the settings of a GIF](../images/skeleton_export.png)

`Export` in the menu File, or Ctrl+E, opens the Export dialog of a skeleton. Ctrl+Shift+E runs the last export again.
Each format has a command of its own in the menu Skeleton, such as Export GIF, which opens the dialog with that format.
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

Save writes the settings as a file `<name>.export.json` with the members of Spine, and Load reads such a file. A file of
Spine loads here, and a file from here loads in Spine.

The output is a path from the folder of the skeleton, and thus the settings work in another folder and on another
computer. A path on another drive stays whole.

**Data.** The output folder starts as the folder `export` beside the skeleton. The file has the name of the skeleton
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

**Images and video.** Export type is the frames of animations, or the current pose. Animations and Skins are the current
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
- Lossless keeps each pixel of a WebP. With Lossless off, Quality goes from 0 to 100, and the colors come near those of
  the skeleton. The alpha stays exact. Painted images get much smaller that way. Flat shapes often take fewer bytes with
  Lossless on.
- FPS is the frames of a second. Include last frame adds the frame at the end of the animation. Forever repeats the
  animated image with no end.
- Pack puts the frames of a PNG export into a texture atlas.

**The encodings of an AVI and a MOV.** Encoding says how each frame lies in the file. Each frame stands alone in all of
them but `MPEG4`, and thus a video editor can cut between any two.

| Encoding | Alpha | Loss | Use |
|---|---|---|---|
| `RAW` | yes | none | the largest files, for a program that reads nothing else |
| `PNG` | yes | none | smaller files with each pixel as it is |
| `JPEG` | no | by Quality | small files over a Background |
| `PRORES` | yes | by Quality | ProRes 4444, for video editors. Only a MOV has it |
| `MPEG4` | no | by Quality | small files over a Background, for players of each age |

With `PRORES`, the colors have no half size, and the alpha has no loss at any Quality. At 90 a person sees no difference.
An editor asks at times how to read the alpha. The answer is straight, or unmatted.

With `MPEG4`, a frame has only what changed since the one before it, with a key frame each five seconds. It is MPEG-4
Visual in its Simple profile, which Windows plays with no more programs. A file is larger than one with AV1 at the same
Quality. Its frames have even sides. An export with an odd side has its last row or its last column twice.

**The sound of an AVI.** Include audio puts the sounds of the event keys into a video. An AVI has them as `PCM` or as
`AC3`, by Audio encoding. The settings file has it as `audioEncoding`.

| Audio encoding | Size of a second | Use |
|---|---|---|
| `PCM` | 176 KB | each sample as it is, which each player and each video editor reads |
| `AC3` | 24 KB | a small file, for players and receivers that read AC-3 |

`AC3` loses some of the sound, and it makes the sound start 6 ms late. A Windows with no decoder for AC-3 plays the file
in its own player with no sound. The other video formats have an encoding of their own for the sound.

**A WEBM on a web page.** A WEBM has its frames as VP8 or as AV1, and its sound as Vorbis. A frame has only what changed
since the one before it. Thus a file is much smaller than an AVI, a MOV or an animated PNG. There is a key frame each five
seconds, from which a player can start.

| Encoding | Alpha | Use |
|---|---|---|
| `VP8` | yes | a skeleton over a page, and players of each age |
| `AV1` | no | the smallest files, over a Background |

As an example, 7 seconds of a stick figure at 400 by 325 pixels and Quality 75 took 178 KB as AV1 and 529 KB as VP8 with its
alpha. An AV1 export with no Background color has white there. It takes more time than VP8, and it uses each core of the
processor.

- With VP8 and no background, the video has an alpha, and the page shows round the skeleton.
- Quality goes from 1 to 100 and rules the colors. The alpha takes a better quality than the colors.
- The file cannot ask a player to repeat it. The page says so, with `loop`:

```html
<video src="robot.webm" autoplay loop muted playsinline></video>
```

A browser starts a video by itself only without sound, which `muted` gives. Some versions of
Safari play a WEBM and show black where it is clear. A page for them takes an animated WebP or the HTML export in its
place.

**An MP4.** An MP4 has its frames as AV1 and its sound as FLAC, which loses nothing. Its Quality and its Compression do
what they do for an AV1 in a WEBM, and it has no alpha either. The head of the file comes first, thus a page can start the
video before it has the whole file. Use an MP4 where a program or a site takes no WEBM.

The player must read AV1. A program that knows only the older encodings of an MP4 shows nothing.

Preview opens a panel with a frame of the export, its size, and about the bytes of all the files. The frame has the
loss that the file has. That is so for a JPEG, a GIF, a WEBM, an MP4, a PRORES, and a WebP with Lossless off. The slider and the arrows
pick the frame. With Crop, the box has orange corners, and a drag moves the box or its corner.
