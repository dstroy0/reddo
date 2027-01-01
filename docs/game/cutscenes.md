# Cutscenes and tutorials

A rule does one thing at one moment. A cutscene does one thing after another, and it can wait between them. Use one for
a scene of a story, for a tutorial that waits for the player, or for a door that opens slowly.

```text
cutscene intro
  view.set(px 400 0)
  wait(s 2)
  view.follow(player)
end

create cutscene.start(intro)
```

The game starts with a look at another place. Two seconds later the view goes back to the player.

## Wait for the player

A `while` with a short wait holds the cutscene until something is true. This is a tutorial:

```text
global step 0

cutscene tutorial
  global.step.set(1)
  while player.x.below(200)
    wait(1)
  end
  global.step.set(2)
  while gold.number.above(0)
    wait(1)
  end
  global.step.set(3)
end

create cutscene.start(tutorial)
draw_gui global.step.equal(1) draw_text("Walk to the right" px 8 8)
draw_gui global.step.equal(2) draw_text("Take the gold" px 8 8)
draw_gui global.step.equal(3) draw_text("Well done" px 8 8)
```

Put a `wait` into each `while`. The rest of the game then goes on between two looks.

## Talk with the player

![An innkeeper asks a question, and a menu has the answers](../images/game_dialog.png)

```text
font latin.pen 12
global gold 250

cutscene inn
  text "Good {color=#ffd040}evening{/color}." "You have [global.gold] gold." name "Innkeeper"
  menu
    choice "Stay the night"
      global.gold.add(-100)
      text "Sleep well." name "Innkeeper"
    choice "Leave"
      text "Come back soon." name "Innkeeper"
  end
end
```

`text` shows its lines and waits for a press. A `menu` right after it stays beside it, and the steps of the choice run.
`input_number(global.code 4)` asks for a number in the same way. Enter and Space go on, and so does the first button of a
pad.

The keys also reach the other rules of the game. Hold the player while the cutscene runs:

```text
key.D.down inn.number.equal(0) player.x.add(2)
```

[Texts](../reference/game_cutscenes.md#texts) has each place, each color and each mark. `face` puts a portrait beside a
text, and the line `dialog` gives the windows [frames and colors of your own](../reference/game_dialog_look.md).

## Give each instance its own

Name an object after the name of the cutscene. `self` is then the instance that starts it, and two guards can walk at two
places of the same cutscene:

```text
cutscene patrol guard
  while
    self.hspeed.set(1)
    wait(s 2)
    self.hspeed.set(-1)
    wait(s 2)
  end
end

create.guard cutscene.start(patrol)
```

The cutscene of a guard ends with the guard.

## Use one cutscene in another

`cutscene.call` runs another cutscene to its end and then goes on. Write a part that comes often once, and call it:

```text
cutscene flash player
  self.image_alpha.set(0.2)
  wait(ms 100)
  self.image_alpha.set(1)
  wait(ms 100)
end

cutscene hurt player
  cutscene.call(flash)
  cutscene.call(flash)
  cutscene.call(flash)
end

collision.player.fire cutscene.start(hurt)
```

A start does nothing where the same cutscene still runs for the same instance. Thus the fire starts `hurt` once, and not
in each step that the player stands in it.

## Fade, tint and shake the picture

```text
cutscene enter_house
  screen.fade_out(s 0.5)
  wait(s 0.5)
  room.goto(house)
  wait(1)
  screen.fade_in(s 0.5)
end
```

`screen.tint(-68 -68 0 68 60)` makes it night, `screen.flash` is a thunderbolt, and `screen.shake` is an
earthquake. `screen.weather(rain 5)` lets it rain. [The screen of a game](../reference/game_screen.md) has their values.

## Change the music

`music.stop(s 2)` lets the music go silent in two seconds, and `music.play(song)` starts another one. A `jingle.play` holds
the music while it plays: [Sounds and music](sounds.md).

## Show a picture

`picture.1.show(art.castle 0 0)` puts a sprite over the whole room, and `picture.1.erase` takes it away. It can move, turn,
fade and change its colors: [Pictures over the room](../reference/game_pictures.md).

## Move a character

`guard.move(left 3)` goes three cells of the map, and the cutscene waits for it. [Characters that walk from cell to
cell](walks.md) has routes, turns and jumps.

[Cutscenes of a game](../reference/game_cutscenes.md) has each step and each rule.
