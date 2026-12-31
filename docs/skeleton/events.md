# Events and sounds

![The name of the event at the top of the viewport, as the playback meets its key](../images/event_playback.png)

## Events

New Event in the Inspector puts an event after the last one while Events is the selection, and the new event becomes the
selection. An event shows Integer, Float, String and Audio Path in the Inspector. An event with an audio path shows
Volume and Balance too. In setup mode a field writes the statement of the event, and a value at its default has no key
there.

In animate mode the fields show the values of the key at the frame on show, or else those of the statement. A new value
is a change that no key holds, and Audio Path takes none. The key button of the event, `K` and Auto Key key each value of
the event.

## Events in a playback

A playback shows the name of each event that it meets for 0.6 seconds, at the top of the viewport. The visibility dot
of the event hides the name. The name hides too where the filters of the Dopesheet and of the Graph both leave out the
events.

## The Audio pane

The Audio pane keeps its volume, its mute and its output for the next start of reddo. Where the system has the output no
more, the default one plays.

The pane has the controls of the playback, the zoom and the ruler of the Timeline pane. A list shows each audio key of the
active animation in a color of its own. The plot shows the wave of each sound from its key on.

- A press on a key of the list shows its frame and dims the other waves. A second press lights them again.
- The slider sets the volume, and the button beside it mutes the sounds.
- A press on the plot scrubs, as on the ruler.
- The box under the slider has the output, and a press shows each output of the system. With Default audio
  device, the system chooses it.

## The node Audio

The node Audio of the tree lists the sounds of a folder. Browse takes another folder, and Refresh reads the folder again. The
icon of a file is green where an event uses it, and red where none does.

With more than one file selected, the Inspector says Audio Files. New Event there makes an event from a selected file. A drag of a file onto an event gives the event that sound.
