# Maps

A room is a map of [Tiled](https://www.mapeditor.org). Tiled makes it, and reddo reads its file as it is.

## A room in five steps

1. Make a new map in Tiled. Take a map with an end, and CSV or zlib for its layers.
2. Add a tileset from a PNG file or an SVG file.
3. Draw a tile layer.
4. Give the wall tiles the property `solid`, a bool that is true. The tile editor of Tiled has the properties.
5. Name the map in the game:

```text
map hall room.tmx
object player sprite_index robot.robot.idle solid true gravity 0.4
```

An object with `solid true` stops at each tile with the flag `solid`. `examples/tutorial/room.tmx` is such a room.
A character that [walks from cell to cell](walks.md) also stops at one closed side of a tile, with the flags `no_down`,
`no_left`, `no_right` and `no_up`.

The JSON files of Tiled work too, and so do those of its early versions, which keep the properties apart from the tiles.

A solid tile can also be slippery or springy for a [ragdoll](physics.md#ragdolls). Give the tile the number
`static_friction`, `dynamic_friction` or `restitution`, from 0 to 1. Ice has both frictions near 0, and rubber has a
restitution near 1.

![The room of the tutorial in the Game](../images/tutorial_room.png)

## A map as a text

`reddo import room.tmx` writes the map as [a text of reddo](../reference/map_format.md), and the game takes it too:

```text
map hall room.map
```

The text goes back to Tiled as the same file. The Inspector changes the file of Tiled alone.

## Instances from the map

An object layer of Tiled can put the instances. Give each object the class of a reddo object:

```xml
<object id="1" type="player" x="40" y="120"/>
```

A class that names no object stops the game at its start, and the Console names it.

These instances show in the Scene, and Tiled edits them. The Hierarchy lists the instances of the `.game` file alone.

## Tiles that do something

Each bool property of a tile is a flag, with a name that you choose:

```text
tile.player.hurt self.health.add(-1)
tile.player.water self.vspeed.above(1) self.vspeed.set(1)
```

The flag `shadow` makes a tile block the light. [Lights](lights.md) shows it.

## Backgrounds

- An image layer draws a whole picture.
- A layer before the first tile layer is far, and a layer after the first object layer is in front of the instances.
- `parallaxx 0.5` of a layer moves it at half the speed of the view.
- An action can move a layer: `create layer.clouds.hspeed.set(-0.2)`.

The Inspector shows the offset, the parallax, the opacity and the tint of each layer. A change there goes into the file of
the map.

## More rooms

```text
map hall room.tmx
map cave cave.tmx
collision.player.door room.goto(cave)
```

The first map is the room where the game starts. As the room changes, its instances end with no `destroy` event, and those
of the next room come. A value that must last goes into an instance of the next room by an event of its own.

## Isometric and hexagonal maps

reddo draws them, with their layers and their objects. The flag `solid` works in an orthogonal map alone.
[The game format](../reference/game_format.md#maps) gives the rest.
