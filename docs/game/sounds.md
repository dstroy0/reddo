# Sounds and music

```text
sound take sounds/take.wav
sound song sounds/song.ogg
sound wind sounds/wind.ogg
sound victory sounds/victory.ogg

collision.player.gold audio_play_sound(take)
create music.play(song)
create ambience.play(wind 0.4)
destroy.boss jingle.play(victory)
```

A sound is a WAV, an MP3 or an OGG file.

| What | How it plays |
|---|---|
| a sound | once from its start. The same sound can play more than once at a time |
| the music | round and round, until another music comes or a `music.stop`. One music plays at a time |
| the ambience | round and round too, beside the music: wind, rain or a crowd |
| a jingle | once. The music waits and then goes on from its place |

- 32 sounds play together. One more takes the place of the sound that is the furthest on. The music keeps its place.
- One step starts 16 sounds at most.

## Louder, faster, to one side

The values after the sound are its volume, its pitch and its balance:

```text
collision.player.gold audio_play_sound(take 0.5)
collision.player.gem audio_play_sound(take 1 1.5)
collision.player.bell audio_play_sound(take 1 1 -0.7)
```

A volume goes from 0 to 1. A pitch of 2 is two times as fast and higher, and 0.5 is half as fast. A balance of -1 is the
left side alone, and 1 is the right one.

Many loud sounds at once go past the loudest level, and they crackle there. Give a sound that comes often a volume in its
own line, and each play of it goes by that:

```text
sound hit sounds/hit.wav volume 0.33
```

## Change the music

```text
cutscene enter_cave
  music.stop(s 2)
  wait(s 2)
  room.goto(cave)
  music.play(s dark_song 0.8 1 0 3)
end
```

The music goes silent in two seconds, and the new one comes in three. A room that starts the music that plays already does
not begin it again. Thus two rooms can have the same line.

`music.keep` notes the place of the music, and `music.resume` goes on from there. Use them round a fight:

```text
cutscene fight
  music.keep
  music.play(battle_song)
  while enemy.number.above(0)
    wait(1)
  end
  music.resume(s 1)
end
```

## A music with a start

Many songs have a start that plays once and a part that goes round. reddo reads that loop from the file. A WAV file has it
as the loop that an audio editor sets. An OGG file has the comments `LOOPSTART` and `LOOPLENGTH`, as RPG Maker takes them.
A file with no loop goes round as a whole.

[The game format](../reference/game_format.md#sounds) has each action with its bounds.

A game that plays in the editor has Mute Audio in the bar of the Game. The events of a skeleton have sounds too. They play
in the editor and in an export, and [Events and sounds](../skeleton/events.md) gives them.
