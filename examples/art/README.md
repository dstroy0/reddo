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

## The game

```sh
reddo_player examples/art/wizard_duel/duel.game
```

A and D walk, and Space throws a bolt. The number keys call the familiars. Enter starts again, and Escape ends the game.
