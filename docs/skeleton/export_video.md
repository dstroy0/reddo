# Video files

This page tells which video an [export](export.md) can write, and which one to take.

## The encodings of an AVI and a MOV

Encoding says how each frame lies in the file. Each frame stands alone in all of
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

## The sound of an AVI

Include audio puts the sounds of the event keys into a video. An AVI has them as `PCM` or as
`AC3`, by Audio encoding. The settings file has it as `audioEncoding`.

| Audio encoding | Size of a second | Use |
|---|---|---|
| `PCM` | 176 KB | each sample as it is, which each player and each video editor reads |
| `AC3` | 24 KB | a small file, for players and receivers that read AC-3 |

`AC3` loses some of the sound, and it makes the sound start 6 ms late. A Windows with no decoder for AC-3 plays the file
in its own player with no sound. The other video formats have an encoding of their own for the sound.

## A WEBM on a web page

A WEBM has its frames as VP8 or as AV1, and its sound as Vorbis. A frame has only what changed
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
- The line of Audio is `Vorbis, 44.1 kHz, stereo` for a WEBM. It is `FLAC, 44.1 kHz, 16-bit, stereo` for an MP4, and
  `PCM, 44.1 kHz, 16-bit, stereo` for the others.
- The file cannot ask a player to repeat it. The page says so, with `loop`:

```html
<video src="robot.webm" autoplay loop muted playsinline></video>
```

A browser starts a video by itself only without sound, which `muted` gives. Some versions of
Safari play a WEBM and show black where it is clear. A page for them takes an animated WebP or the HTML export in its
place.

## An MP4

An MP4 has its frames as AV1 and its sound as FLAC, which loses nothing. Its Quality and its Compression do
what they do for an AV1 in a WEBM, and it has no alpha either. The head of the file comes first, thus a page can start the
video before it has the whole file. Use an MP4 where a program or a site takes no WEBM.

The player must read AV1. A program that knows only the older encodings of an MP4 shows nothing.
