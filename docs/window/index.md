# The window

reddo opens one file in one window: a `.skeleton` or a `.game`. Each window has its own undo, and it reads and saves its
file itself.

![A game in the window, with the Hierarchy, the Scene, the Inspector and the Console](../images/game_fighters.png)

| Part | Where | What it does |
|---|---|---|
| The menus | at the top | each command, with its hotkey |
| The toolbar | under the menus | Play, Pause and Step |
| The strip | down the left | Setup, Animate, Dopesheet, Graph, Play, Preview and Weights, and the gear of Preferences |
| The Hierarchy | at the left | what the file holds, as a tree |
| The middle | | [the Scene](scene.md) and [the Game](game.md), or [the viewport](../skeleton/viewport.md) of a skeleton |
| The Inspector | at the right | [the values of the selection](inspector.md) |
| The foot | | [the Project and the Console](project_console.md), and Animation for a skeleton in animate mode |
| The status bar | at the foot | the state of the editor |

## Commands

Each command is in the menus, and it runs from its hotkey too. [Hotkeys and commands](../reference/hotkeys.md) lists all
of them. Keyboard Shortcuts of the menu Help shows them in the window, and [Preferences](preferences.md) gives a command
other keys.

An open window also takes each command from another program, through its door. [Commands from another
program](door.md) gives the steps.

## The menus of a game and of a skeleton

The menus GameObject and Component work on a game. The menu Skeleton works on a skeleton. A command with no use for the
open file is gray.

## Undo

Ctrl+Z takes back one step, and Ctrl+Y does it again. A whole drag is one step. The undo of a window ends as the window
closes.
