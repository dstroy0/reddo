# Play Stick Fighter

Stick Fighter is the demo of reddo, a fight game for two players at one keyboard or with two pads. The best of three rounds
wins. All of it is text and small images in `examples/reddo2d`, and you can open and change each part.

```sh
reddo_player examples/reddo2d/demo.game
```

![Kuro's ray cut the floor, and the cut blows up under Rot](../images/fight_ray.png)

## The intro

The game opens with a chase through a house. The six fighters break the doors, the walls and the furniture, and each one
that falls comes back at once. Enter, F or start skips to the fight.

![The intro: the front door, the lounge, the kitchen, the bathroom, the bedroom and the title](../images/fight_intro.png)

## The controls

| Action | Player 1 | Player 2 | A pad |
|---|---|---|---|
| Run ahead, walk back | A and D | Left and Right | the dpad |
| Jump, crouch | W, S | Up, Down | the dpad |
| Jab | F | J | a |
| Heavy | G | K | x |
| Kick | H | L | b |
| Dash | R | I | y |
| Grab, lift and throw | T | O | the right shoulder |
| Guard | Q | U | the left shoulder |
| Dodge | E | P | the right trigger |
| Charge | V | M | the left trigger |
| Go into the scene, come out | Z, X | Page Up, Page Down | the left stick, the right stick, pressed |
| The next fighter | C | N | back |

After the last round, Enter or start plays again. Escape ends the game.

## The blows

The direction that you hold changes each blow:

| You hold | Jab | Heavy | Kick |
|---|---|---|---|
| nothing | a jab | a cross | a front kick |
| ahead | a hook | a spinning backfist | a spin kick |
| back | an elbow | an overhead with two fists | an axe kick |
| down | a low punch | an uppercut | a sweep |
| any direction, in the air | a flying punch | a flying spin kick | a dive kick |

- **A dodge** with ahead or down is a roll. A jab or a heavy in the roll gives a punch that goes up, and a kick gives
  a slide.
- **A kick in a dash** is a leap with the two feet ahead.
- **A guard** stops the blows, and a grab beats a guard.
- **A crouch** goes under a hook and a backfist.

## The six fighters

Hold the charge for 1.5 seconds, until the fighter says MAX. Then let go, and the fighter uses its power.

![The six powers: the ray, the sun, the lunch, the floor that blows up, the bolts and the blink](../images/fight_powers.png)

| Fighter | Hair | Power |
|---|---|---|
| Kuro | black spikes | a ray from the eyes cuts the floor, and then the cut blows up |
| Sol | blond spikes | a sun that Sol throws at the other fighter |
| Blu | blue spikes | a packed lunch that heals |
| Rot | ginger | the floor blows up at the two sides |
| Rai | long and black | lightning from the hands. Half a charge gives a short one |
| Vert | green spikes | a blink to the back of the other fighter, and a backfist |

A blow that lands on a fighter ends its charge.

## The yard

- **Furniture.** Blows, thrown things and thrown fighters break the crate, the table, the chair, the barrel, the vase and
  the two walls. Each round brings them back.
- **Weapons.** A grab takes the bat off the floor, or the hammer and the katana off the wall. A jab or a heavy then swings
  the weapon. A bar shows its health, and a worn weapon breaks.
- **The power glove.** It falls into the yard some seconds into a round. The fighter that touches it wears it for 15
  seconds, and each of its blows is then harder.
- **The depth.** The floor goes into the scene. A blow reaches only a thing at nearly the same depth, and thus you can step
  past a ray or walk round the table.

## How the fighters move

- **The feet stay where they stand.** Ahead is a run and back is a walk. The foot on the floor carries the body, as
  `root_motion true` of [the object](../reference/game_objects.md) does.
- **The toes bend.** The foot has a bone for its toes. The heel goes up, and the toes stay flat on the floor.
- **The run of the intro follows the speed.** A rule sets `image_speed` to the speed of the fighter divided by 3.6, the
  pixels that one step of the animation covers.

## Make it yours

| File | What is in it |
|---|---|
| `demo.game` | the rules, the keys, the blows and the powers |
| `raze.skeleton` | the body, the skins of the six fighters and each animation |
| `pixels` | the heads, the faces, the hair and the hands, as small images |
| `yard.skeleton` | the furniture and the weapons |
| `house.svg`, `house.tmx`, `house.skeleton` | the house of the intro: its rooms, its floor and the things that break |

Each blow of the intro is one line of `demo.game`: the step that it comes at, and then what occurs. Change the number, and the
blow comes sooner or later.

Save `demo.game` while the player runs, and the player reads it again. [Make a game](index.md) shows the parts of a
`.game` file, and [Physics and ragdolls](physics.md) shows how a body flies.
