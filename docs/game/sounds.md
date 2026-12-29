# Sounds

```text
sound take sounds/take.wav
sound song sounds/song.ogg
collision.player.gold audio_play_sound(take)
```

A sound is a WAV, an MP3 or an OGG file. `audio_play_sound` plays it once from its start. The same sound can play more
than once at a time.

- 32 sounds play together. One more takes the place of the sound that is the furthest on.
- One step starts 16 sounds at most.
- A sound that plays again from its end needs an alarm at its length:

```text
create.player audio_play_sound(song)
create.player self.alarm.7.set(s 42)
alarm.7.player audio_play_sound(song)
alarm.7.player self.alarm.7.set(s 42)
```

A game that plays in the editor has Mute Audio in the bar of the Game. The events of a skeleton have sounds too. They play
in the editor and in an export, and [Events and sounds](../skeleton/events.md) gives them.
