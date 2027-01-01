# reddo sonus

reddo sonus is the music studio, and its program is `rson`. It plays a MIDI file into a WAV file. Its sound module takes the messages of a Roland SC-55: 16 parts, 24 partials,
two drum maps, a reverb and a chorus. The sounds come from recordings that you give it.

```sh
ui/reddo_music/build.sh
rson --run render song.mid sounds.txt song.wav
```

`rson --run mix` renders a project, which has more than one track, and `rson --run play` plays it on your speakers. See
[A project](#a-project). `rson --run live` plays the sounds from a keyboard. See [MIDI ports](#midi-ports).

The module takes the controller 84 too, which gives the next note the key that it glides from. Where that key sounds, its
voice goes on and moves to the new key.

The WAV file has 24 bits at 48000 Hz in stereo. The same song and the same sounds give the same bytes on each system. A
song that is too loud for 24 bits comes down as a whole. After the last note, the file goes on until the sound is over.

## The window

`rson --window project.rson` opens a project in a window, and `rson --window` opens a window with no project.

![The music studio with its tracks, its mixer and the keyboard in front](../images/music_studio.png)

| Part | What it does |
|---|---|
| The menus | each command with its keys |
| The strip at the left | the layouts at the top. At the bottom, the mixer, the step sequencer, the keyboard and the transport, which each show and hide |
| The tracks | a click selects a track. M mutes it, and S plays it alone |
| The events | the notes of each instrument and the loudness of each recording. A click on the ruler goes there |
| The mixer | a fader and a pan for each channel, and the master at the right |
| The step sequencer | the notes of the selected track as a grid of keys and steps. It has the place of the mixer |
| The transport | the start, the stop and the play, with the place in bars and in seconds |

The first three buttons of the strip are the layouts of Cubase, Nuendo and REAPER. A layout has the menus, the keys and
the tools of that program in their own places. You can go to another layout while the song plays, and the next window
opens with the last one. The layouts of Cubase and Nuendo are the same for now.

| Command | Cubase and Nuendo | REAPER |
|---|---|---|
| Open | Ctrl+O | Ctrl+O |
| Play and stop | Space | Space |
| Play from the place | Enter | |
| Play and pause | | Enter |
| Stop | 0 on the number pad | |
| Record | * on the number pad | Ctrl+R |
| Metronome | C | |
| Go to the start | . on the number pad | W |
| Back and forward | - and + | Ctrl+Left, Ctrl+Right |
| Mute, solo | M, S | |
| The track before and after | Up, Down | Ctrl+Alt+Up, Ctrl+Alt+Down |
| Zoom in and out | H, G | =, - |
| Zoom to the whole song | Shift+F | Ctrl+PageDown |
| The height of the tracks | Ctrl+Down, Ctrl+Up | PageUp, PageDown |
| The mixer | F3 | Ctrl+M |
| Save | Ctrl+S | Ctrl+S |
| Undo and redo | Ctrl+Z, Ctrl+Shift+Z | Ctrl+Z, Ctrl+Shift+Z |
| The keyboard | Alt+K | Alt+B |

The keyboard is a small window in front of the studio. Drag its head to move it, off the studio too. It plays the
instrument of the selected track, while the song plays or stands still. Press its keys with the mouse, or use the keys
of the computer that it shows. The two arrows in its head go to another octave. A MIDI keyboard plays the same
instrument while this window is open, on each MIDI channel.

## Record a keyboard

1. Select an instrument track.
2. Press the button with the round mark on the transport. The song starts at its place.
3. Play. The notes come from a MIDI keyboard or from the small one.
4. Press the button again, and the song goes on. Or press Stop.

The notes join those of the track, and Undo takes all of them back at once. They play back at the times that you heard.
Another place in the song and another track end the record too. Save writes the notes into the MIDI file.

The record takes the keys, the pedals, the pitch wheel and the other controllers. It also takes the pressure and a
change of the program. A pedal that is down at the end goes up there, and the pitch wheel goes to its middle.

### Record a part of the song

Two locators mark a part of the song, which the ruler shows. Click in the ruler with Ctrl for the left one and with Alt
for the right one. With the layouts of Cubase and Nuendo, Ctrl and the key 1 or 2 of the number pad put a locator at
the cursor. The keys 1 and 2 alone go to them.

Press I for Punch In and O for Punch Out, then put the cursor a little before the part. The song plays as you record,
and the keys between the locators alone go into the track. In REAPER, Record mode: time selection auto punch in the
Options menu does both.

### Go around a part of the song

Press the divide key of the number pad for Cycle, or R with the layout of REAPER. The song then goes around between the
two locators with no gap. A record goes on over the passes, and the keys of each pass join those of the one before it.
One Undo takes all of them back.

A song that starts after the right locator plays on to its end. A cycle has 100 ms at the least.

### Keys without a record

You played something good, and no record went on. Choose MIDI Retrospective Recording in the Transport menu, or press
Shift and the multiply key of the number pad. With the layout of REAPER, the Actions menu has the command. The keys go
into the selected track, and Undo takes them back.

The program writes each key of the session to a file, and the file goes away at the end. The command takes the keys
since the song last started, stopped or moved. While the song stands still, a pause of 30 seconds begins anew. The
keys then start at the place of the song.

### The metronome

The metronome clicks on each beat of the time signature, and the first one of a bar is higher and louder. Its button is on
the transport, or on the toolbar with the layout of REAPER. It clicks while the song plays and while it records.

The button next to it counts two bars before a record. The song waits at its place while the metronome counts, and then it
starts. A song that goes on already starts the record at once.

Your keys sound in the count too. A key that is still down when the song starts becomes a note at that place. An earlier
one is no note of the record.

The click comes out of the speakers alone, and a WAV file of the song never has it. The window keeps both buttons for the
next time.

## The step sequencer

![The step sequencer with the notes of a drum track](../images/music_steps.png)

Select an instrument track and press the button with the grid on the strip. Each row is a key, and each column is a
step. The height of a note shows its velocity. A track on the MIDI channel 10 has the names of the drums in General
MIDI.

| To do this | Do this |
|---|---|
| Put a note | press an empty step. Drag along the row to put more |
| Take a note out | press it |
| Change its velocity | press it and drag up or down |
| Hear a key | press its name at the left |
| See other keys | turn the wheel |
| See other bars | turn the wheel with Shift, or use the arrows of Bar |

The arrows at the top set the size of a step, the length of a new note and the swing. The swing makes each second step
later. At 100 percent, that is a third of a step. A note from a keyboard can be between two steps, and it shows at its
own place.

The notes are those of the MIDI file of the track. Save writes them into that file, and each other byte of it stays. Two
tracks can play one file, and both get the change. The song goes on while you change it, and you hear a change after
0.2 s at most. Undo takes back up to 256 changes. Close, Open and Quit stop once where a change has no file, and the
second time they go on.

A MIDI file of format 2 and a file that counts in frames of a film have no grid. The window does not save the project,
and it records no sound from a microphone. The turns of the mixer last until you open another project.

## Play a session again

The program writes down what you do in a project: the commands, the keys and the moves of the faders, each with its time.
They go into a file on the disk, and thus a long session takes no memory. The session starts where you opened the project
or saved it last.

| To do this | Do this |
|---|---|
| Play the session again | **Edit > Replay Session**. It opens the project again first |
| Stop the play | **Edit > Stop Macro** |
| Keep the session | **Edit > Save Session as Macro**. The file goes beside the project, with `.macro` after its name |

A replay stops once where a change has no file, as Open does. The second time it goes on.

A macro is a text with one command in each line. `macro-play <file>` plays one at the [door](../window/door.md), and you can
write one by hand:

```text
; a record of two notes at the bar 3
locate-beat 3
record
at 500
midi 144 60 100
at 900
midi 128 60 0
at 1500
stop
```

| Line | What it does |
|---|---|
| `<command> [word]...` | runs a command of the door |
| `at <milliseconds>` | lets the next lines wait for that time from the start |
| `midi <status> <first> [second]` | gives the instrument a message of a MIDI keyboard |
| `; <text>` | nothing. It is a note for a person |

`rson --help` lists the commands. A switch such as `mute 2 1` takes `1` or `0`, or the words for on and off in the
language of the program. A saved session has the numbers, and thus it plays in each language.

A recorded note can come some milliseconds away from its first place, as the output has blocks of 10 ms. The scrolls of
the view are not in a session. A refusal of a command ends the macro.

## Time a scene to the music

An open window takes its commands from another program too, through the same [door](../window/door.md) as reddo. A
script can thus put a hit of a fight on a beat:

```sh
python examples/door/reddo_door.py 35372 beats 5 4 30
python examples/door/reddo_door.py 35372 locate-beat 5
```

| Command | What it does |
|---|---|
| `beats <bar> <count> [rate]` | gives the frame of the scene for each beat from a bar on, 16 beats at most |
| `time [rate]` | gives the time of the song now, as six numbers |
| `locate-beat <bar> [beat]` | puts the song at a beat |
| `time-signature [bar]` | gives the beats of a bar and the note of a beat, as `6 8` |
| `set-tempo <bar> <tempo>` | sets the quarter notes of a minute from a bar on, 4 to 1000 |
| `set-time-signature <bar> <beats> <note>` | sets the time signature from a bar on, as `5 6 8` |

`scene_to_music.py` plays an animation of reddo and the song together, from a bar on. Its words are the numbers of the two
windows, the bar and the rate. The skeleton must be in animate mode, and its first frame is the start of the song:

```sh
python examples/door/scene_to_music.py 35360 35372 5 30
```

The rate is the count of the frames in a second of the scene. It is 30 where you name none, as on the timeline of a
skeleton. A game goes by 60 steps in a second at the start.

The numbers of `time` are 1 while the song plays, the bar, the beat and its parts. A quarter note has 960 parts. The last
two are the microseconds of a beat and the frame of the scene.

A change of the tempo or of the time signature in the song counts in each of them. They come from the first MIDI file of
the project. A song with no time signature is in 4/4.

`set-tempo` and `set-time-signature` change each MIDI file of the project, and one Undo takes the change back. Save
writes the files. A later tempo or time signature stays at its note. The locators and the recordings keep their time.

## A project

A project is a `.rson` file, a text with the channels of a mixer. A channel plays a MIDI file, a recording or an effect, or it is a group
for other channels.

```sh
rson --run play project.rson
rson --run mix project.rson song.wav
```

`play` uses the default output of the system. On Linux it has the same samples as the file of `mix`, in 24 bits. Windows,
macOS and an output of 16 bits get them in 16 bits with dither. The silence at the end of the file can be up to a
quarter of a second longer.

A file that is too loud comes down as a whole, but a play can not know its loudest sample. Such samples stay at the top,
and `rson` prints their count. Pull the master down then, as in `level 0 -3`.

A project that is too much work for the processors makes gaps. `rson` prints the count of the late frames, and the time
that the sound took in percent of its length. A song at 20 percent leaves room for four more like it. The percent of the
slowest part can be far above that, as the frames ahead of it cover a short delay.

On Linux the sound goes to the sound server of the desktop, which is PipeWire or PulseAudio. With no server it goes to
the first device of ALSA that takes 32 or 16 bits at 48000 Hz.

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
| `live CHANNEL SOUNDS [MIDI-CHANNEL]` | a sound module that a MIDI keyboard plays, for one MIDI channel or for all |
| `audio CHANNEL FILE [SECONDS]` | a FLAC file or a WAV file of 48000 Hz, and where it starts |
| `group CHANNEL` | a channel that plays what comes in |
| `reverb CHANNEL TYPE` | `room1`, `room2`, `room3`, `hall1`, `hall2`, `plate`, `delay` or `panning-delay` |
| `chorus CHANNEL TYPE` | `chorus1` to `chorus4`, `feedback-chorus`, `flanger`, `short-delay` or `short-delay-feedback` |
| `compressor CHANNEL dB RATIO ATTACK RELEASE` | a channel that takes a loud sound down, from a level on. The times are in milliseconds |
| `out CHANNEL CHANNEL` | where a channel goes. Without this line, it goes to the master |
| `send CHANNEL CHANNEL dB [pre]` | a send after the fader, or before it with `pre` |
| `key CHANNEL CHANNEL dB [pre]` | a send into the key of a compressor, which then listens to it and not to its own sound |
| `level CHANNEL dB` | the fader, from -144 to 12 |
| `pan CHANNEL PAN` | from -100, the left side, to 100 |
| `mute CHANNEL`, `solo CHANNEL`, `phase CHANNEL` | the channel off, alone, or with its sign turned |

The channels have the numbers 1 to 255, and the channel 0 is the master. A line that sets a channel can come before the
line that makes it. A `sounds` line comes before its instruments. The channels can not go round in a circle.

A compressor can make one sound give way to another one. Here the bass goes down at each beat of the drums, and it comes
back in a quarter of a second:

```
compressor 30 -40 5 2 250
out 1 30
key 2 30 0
```

The ratio 5 leaves a fifth of what is above -40 dB. With no `key` line, the compressor listens to its own sound. In the
time of the attack, the gain goes 63 percent of its way down. In the time of the release, it goes 63 percent of its way
up.

The mixer works in whole numbers, and the channels of a project share the processors. The same project gives the same
bytes on each system, for each count of processors.

## MIDI ports

```sh
rson --run ports
rson --run live sounds.txt
rson --run live sounds.txt "My Keyboard"
rson --run send song.mid "My Sound Module"
```

`ports` lists the MIDI ports of the system, each with its number and its name. A command takes the one or the other.

`live` is the sound module under your hands. It listens to each keyboard, or to the port that you name. A key sounds
after about 10 milliseconds. The module takes 16 parts, a program change, the controllers and the exclusive messages.
Ctrl-C ends it.

A keyboard that you plug in later joins by itself. One that you pull out leaves no key down. A bad cable can not cut the
notes of another keyboard, as each one lifts its own keys alone.

At a program change, `rson` loads each recording of the new program, up to 768 MB in all. In a larger set, the other ones
load at their first note, and that note can come late.

`play` takes a port too, for a project with `live` lines. The songs of the project and your keys then sound together, up
to Ctrl-C. A file of `mix` has no sound of a `live` line.

`send` gives a MIDI file to a sound module at a port, at the times of the song. At the end and at Ctrl-C, each channel
gets its pedal and its keys up.

On Linux another program can join the port of `rson` too, such as `aconnect` and `aplaymidi`. On macOS `rson` has a source
and a destination for other programs. A program of Windows has no port of its own. On these two systems, a keyboard with
both ways has one line for each way in the list.

## Sound priority

Another program can take the processors while `rson` plays, and the sound then has holes. At the end, a play says how
many times the output ran out of sound. A setting puts `rson` ahead of the other programs:

```text
rson --run sound-priority on
rson --run sound-priority off
rson --run sound-priority
```

The last line shows the setting. It is off at first. `rson` keeps it in `state.json`, in the folder of the settings of
`reddo`.

**Know what it costs.** While `rson` plays, the other programs wait for it. A program that records, streams or shows a
video has a buffer of its own, and that buffer can run empty. The recording then misses a part. `rson` says so when you
turn the setting on, and at the start of each play. Leave the setting off while you record your screen.

The setting is for `play`, `live` and `send`. A `render` or a `mix` takes each processor that it gets, and it always
stays at the normal level. A line with one of these and a play stays there too.

On Linux, the system has to let your user do this. Many systems have the group `pipewire` for it, and a user of that
group can raise a program. This line adds you, and it counts from your next login:

```text
sudo usermod -aG pipewire "$USER"
```

Where the system refuses, `rson` says so and plays at the normal level. On macOS it always plays at the normal level.
There, the system itself puts the thread of the output ahead.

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
above it. `rson` prints the number of each such program.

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
