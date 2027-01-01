# The music studio

`rpro` plays a MIDI file into a WAV file. Its sound module takes the messages of a Roland SC-55: 16 parts, 24 partials,
two drum maps, a reverb and a chorus. The sounds come from recordings that you give it.

```sh
ui/reddo_music/build.sh
rpro --run render song.mid sounds.txt song.wav
```

The module takes the controller 84 too, which gives the next note the key that it glides from. Where that key sounds, its
voice goes on and moves to the new key.

The WAV file has 24 bits at 48000 Hz in stereo. The same song and the same sounds give the same bytes on each system. A
song that is too loud for 24 bits comes down as a whole. After the last note, the file goes on until the sound is over.

## The sounds

A sound set is a text. It names an SFZ file for each program and for each drum set.

```
sounds 1
# program, variation, file and dB
tone 1 0 piano.sfz
tone 34 0 "basses/finger bass.sfz" -3
drums 1 kit.sfz
```

| Line | What it does |
|---|---|
| `sounds 1` | the first line, with the version of the text |
| `tone PROGRAM VARIATION FILE [dB]` | the sound of a program, from 1 to 128, and of a variation, from 0 to 127 |
| `drums PROGRAM FILE [dB]` | a drum set, from 1 to 128 |
| `# ...` | a note |

A path starts at the folder of the set. A name with a blank has double quotes.

A song can need a program that the set does not have. The nearest program below it then plays, or else the first one
above it. `rpro` prints the number of each such program.

## The SFZ files

An SFZ file has zones, and each zone plays one recording for a range of keys and velocities. The recordings are FLAC
files of up to 24 bits or WAV files of up to 32 bits, floats too, with one or two channels.

| Words | What they give |
|---|---|
| `sample`, `default_path`, `offset` | the recording, its folder, and its first frame |
| `key`, `lokey`, `hikey`, `pitch_keycenter` | the keys, as numbers |
| `lovel`, `hivel` | the velocities |
| `seq_length`, `seq_position` | zones that play one after the other |
| `tune`, `transpose`, `volume`, `pan` | cents, semitones, dB, and -100 to 100 |
| `loop_mode`, `loop_start`, `loop_end` | `no_loop`, `one_shot`, `loop_continuous` or `loop_sustain`, and the frames |
| `loop_crossfade` | the seconds at the end of a loop that go over into its start |
| `ampeg_attack`, `ampeg_hold`, `ampeg_decay`, `ampeg_sustain`, `ampeg_release` | the envelope, in seconds and percent |
| `cutoff` | a low-pass filter, in Hz |

The heads are `<control>`, `<global>`, `<master>`, `<group>` and `<region>`. Another word has no effect. Names of keys
and `#include` do not read. One note plays one zone, or two that
have its key and its velocity. Each of them takes one of the 24 partials.

A WAV file can have a loop in its `smpl` chunk. A zone with no `loop_mode` plays the first loop of its file for the whole
note, and a file with no loop plays to its end. `loop_start` and `loop_end` go ahead of the places in the file.
A chunk after the samples that runs past the end of the file has no effect, and the recording plays.
