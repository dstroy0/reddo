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

[Cutscenes of a game](../reference/game_cutscenes.md) has each step and each rule.
