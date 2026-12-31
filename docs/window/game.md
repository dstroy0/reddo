# The Game

![A room that plays in the Game, with the bar of its options](../images/game_play.png)

The tab Game shows the picture as the player sees it. Ctrl+2 shows it.

## Play, Pause and Step

| Command | Keys | What it does |
|---|---|---|
| Play | Ctrl+P | runs the game, and a second press ends it |
| Pause | Ctrl+Shift+P | holds the game |
| Step | Ctrl+Alt+P | goes on by one step |

Play shows the Game and gives it the keys and the pads. As the play ends, the world begins again, and the Scene is back
where you left it. A press outside the picture takes the keys back to the editor.

While the game plays, the Inspector shows the values of the selected instance as they are now. A change there goes to the
world, and the text of the game does not change.

On a skeleton, the three buttons play its animation.

## The bar

| Control | What it does |
|---|---|
| the size | the size of the view |
| Scale | the next whole scale, and with Shift the one before. The wheel does the same |
| Play Focused | the Game takes the keys as the play starts |
| Play Maximized | the Game takes the whole middle through the play, and a pause gives the panels back |
| Play Unfocused | the tab and the keys stay as they are |
| Mute Audio | the game plays with no sound |
| Unity Shortcuts | a key of the game goes to the editor too |
| Stats | the times and the counts of the frame |
| Gizmos | the gizmos over the picture |

A picture larger than the panel moves with a drag.

## The 2D profiler

2D Profiler of the menu Window shows the costs of each frame in the Inspector while the game plays. Each row gives the
last value and the greatest one. A press on a row puts it into the chart at the foot of the frame.

The scale of the chart follows a typical frame, and one slow frame does not move it. A bar past the top fills the chart,
and the row still gives its value.

| Row | What it is |
|---|---|
| Frame | the time of the whole frame |
| Physics, Gather | the time of the physics, and the time to gather the lights and the casters |
| Planes, Field, Color, Volume | the times of the parts of the light |
| Lamps, Edges, Commands | the counts of the lights, of the edges that cast shadows, and of the draws |
| Sprite Count, Sprites rendered | the sprites of the game, and those of the frame |
| SpriteAtlas Count, SpriteAtlases rendered | the same for the atlases |
| Tilemaps rendered | the layers of tiles of the frame |
| Normal Textures, Light Textures, Shadow Textures | the textures of the light |
