# Art of the pixel studio

[`rpx`](../../docs/pixel/index.md) drew each picture here, one command after the other. The `.macro` file beside a picture
has those commands.

![Wizard's Watch: a wizard holds a graveyard with bolts and familiars](wizard_duel/wizards_watch.gif)

| Folder | What it has |
|---|---|
| [`wizards`](wizards) | ten wizards of 1024 by 1024 pixels |
| [`staffs`](staffs) | ten staffs that move, with eyes, claws and tentacles |
| [`wizards_with_staffs`](wizards_with_staffs) | the wizards with their staffs, as animations |
| [`character_sheets`](character_sheets) | the wizards from each side, with their parts |
| [`wizard_animations`](wizard_animations) | the idle, the walk and the cast of each wizard, with a sheet and its data |
| [`magic`](magic) | fire, ice, lightning and eleven more effects of magic, fourteen novas, each a ball that bursts, and a meteor, spikes of stone, blades of light, a wave, a wall of ice, a ward, hands of bone, chains, a storm, a stop of time, a tornado, a curse, a demon, a lotus that heals, the breath of a dragon, a trap and a jump |
| [`magic_elements`](magic_elements) | the same kinds of magic in other elements: fire, ice, poison, holy light, the void, blood, nature and more, 76 in all |
| [`magic_states`](magic_states) | what magic does to a person, as loops: fire, ice, poison, sleep, stone, a shield and thirteen more |
| [`magic_blows`](magic_blows) | fourteen blows of a blade and fourteen missiles, in steel, fire, ice, blood, light and more |
| [`warriors/void_sword.skeleton`](warriors/void_sword.skeleton) | the same sword as a skeleton with one bone, and its roll, its slash and its spin as turns in the room |
| [`dummy/crash_dummy.skeleton`](dummy/crash_dummy.skeleton) | the crash test dummy on the bones. Its limbs show their front, their back and their side, and a motion on it shows which way each part looks |
| [`warriors/void_sword.atlas`](warriors/void_sword.atlas) | the sword of the void knight from five sides, with the place of the hand on each |
| [`warriors/rigged`](warriors/rigged) | the duelist, the paladin and the void knight on bones, with a walk, a run and a wave to eight sides, and the ten warriors as they walk |
| [`motions`](motions) | 50 motions as skeletons, which play on top of each other and on each character with the same bones ([how](../../docs/skeleton/motions.md)) |
| [`magic_auras`](magic_auras) | eight auras that stand round a person, as loops: fire, ice, storm, light with wings, the void, vines, blood and water |
| [`magic_travel`](magic_travel) | six pairs of rifts that a person walks through, and five dashes |
| [`magic_hits`](magic_hits) | the marks of fourteen kinds of blows: a cut, a stab, a hammer, fire, ice, blood and more |
| [`magic_explosions`](magic_explosions) | six explosions that throw a stick figure: fire, ice, a storm, light, the void and poison |
| [`magic_zones`](magic_zones) | eight kinds of ground, as loops: lava, ice, a swamp, light, a storm, thorns, quicksand and the void |
| [`magic_casts`](magic_casts) | the ten wizards and the ten warriors use magic on a stick figure: missiles, arrows of fire and ice, a bolt of a storm, a beam of light, a bola, a jaguar and a blade of the void |
| [`beams`](beams) | eighteen beams |
| [`familiars`](familiars) | the familiar of each wizard, and its shot |
| [`animals`](animals) | dogs, frogs, snakes, a fox and an owl |
| [`plants`](plants) | twelve plants |
| [`warriors`](warriors) | a duelist of Portugal, a legionary of Rome, a Dane with an axe, a paladin with a hammer, a knight of the void, a longbowman of England, a crossbowman, a shortbowman, a bolaman, and a jaguar warrior with an atlatl: their moves, and a character sheet of each |
| [`wizard_duel`](wizard_duel) | Wizard's Watch, a game with this art |

## The files to draw on

The repository does not keep the `.rpx` files, which are large. A macro makes its file again, with its layers and its
frames:

```sh
rpx --macro examples/art/animals/fox.macro --run save-as fox
rpx --macro examples/art/beams/fireball_helix.macro --window
```

## Put your own person in the magic

Each effect has sheets with no stick figure, and the color of his body is in a sheet of its own.
[Magic in a game](../../docs/pixel/magic_in_a_game.md) shows how to use them, and how your person moves when the magic hits.

In a macro, the stick figure is the layer `player` or `target`. The layer with `in color` after that name is the same figure with the color
on him. Delete the two layers, and the effect is there without him. The layer `body color` has the color alone, and the macro hides it.

## The game

```sh
reddo_player examples/art/wizard_duel/duel.game
```

A and D walk, and Space throws a bolt. The number keys call the familiars. Enter starts again, and Escape ends the game.
