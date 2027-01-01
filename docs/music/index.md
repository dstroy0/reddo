# The music studio

`rpro` plays a MIDI file into a WAV file. Its sound module takes the messages of a Roland SC-55: 16 parts, 24 partials,
two drum maps, a reverb and a chorus. The sounds come from recordings that you give it.

```sh
ui/reddo_music/build.sh
rpro --run render song.mid sounds.txt song.wav
```

`rpro --run mix` renders a project, which has more than one track, and `rpro --run play` plays it on your speakers. See
[A project](#a-project).

The module takes the controller 84 too, which gives the next note the key that it glides from. Where that key sounds, its
voice goes on and moves to the new key.

The WAV file has 24 bits at 48000 Hz in stereo. The same song and the same sounds give the same bytes on each system. A
song that is too loud for 24 bits comes down as a whole. After the last note, the file goes on until the sound is over.

## A project

A project is a text with the channels of a mixer. A channel plays a MIDI file, a recording or an effect, or it is a group
for other channels.

```sh
rpro --run play project.txt
rpro --run mix project.txt song.wav
```

`play` uses the default output of the system. It has the same samples as the file of `mix`, in 16 bits with dither. A
file that is too loud comes down as a whole, but a play can not know its loudest sample. Such samples stay at the top,
and `rpro` prints their count. Pull the master down then, as in `level 0 -3`.

A project that is too much work for the processors makes gaps. `rpro` prints the count of the late frames.

On Linux the sound goes to the sound server of the desktop, which is PipeWire or PulseAudio. With no server it goes to
the first device of ALSA that takes 16 bits at 48000 Hz.

```
project 1
sounds 1 sounds.txt
# the channel 1 plays the MIDI channel 1 of a song, and the channel 2 its drums
instrument 1 song.mid 1 1
instrument 2 song.mid 1 10
audio 3 voice.wav 12.5
group 10
reverb 20 hall2
out 1 10
out 2 10
level 10 -3
pan 1 -20
send 3 20 -9
```

| Line | What it does |
|---|---|
| `project 1` | the first line, with the version of the text |
| `sounds NUMBER FILE` | a sound set, from 1 to 16. Instruments share it by its number |
| `instrument CHANNEL SONG SOUNDS [MIDI-CHANNEL]` | a MIDI file with a sound module of its own, for one MIDI channel or for all |
| `audio CHANNEL FILE [SECONDS]` | a FLAC file or a WAV file of 48000 Hz, and where it starts |
| `group CHANNEL` | a channel that plays what comes in |
| `reverb CHANNEL TYPE` | `room1`, `room2`, `room3`, `hall1`, `hall2`, `plate`, `delay` or `panning-delay` |
| `chorus CHANNEL TYPE` | `chorus1` to `chorus4`, `feedback-chorus`, `flanger`, `short-delay` or `short-delay-feedback` |
| `out CHANNEL CHANNEL` | where a channel goes. Without this line, it goes to the master |
| `send CHANNEL CHANNEL dB [pre]` | a send after the fader, or before it with `pre` |
| `level CHANNEL dB` | the fader, from -144 to 12 |
| `pan CHANNEL PAN` | from -100, the left side, to 100 |
| `mute CHANNEL`, `solo CHANNEL`, `phase CHANNEL` | the channel off, alone, or with its sign turned |

The channels have the numbers 1 to 255, and the channel 0 is the master. A line that sets a channel can come before the
line that makes it. A `sounds` line comes before its instruments. The channels can not go round in a circle.

The mixer works in whole numbers, and the channels of a project share the processors. The same project gives the same
bytes on each system, for each count of processors.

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
