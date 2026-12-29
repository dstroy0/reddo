# Commands from another program

An open window of reddo takes each command from another program, such as a script or tabvla. The words are those of
[the catalog](../reference/hotkeys.md), with their arguments.

Two of the commands are inputs, for a script that must work as a person does:

| Command | What it does |
|---|---|
| `reddo-pointer x y` | puts the pointer of the window at a place |
| `reddo-pointer to tool <command>` | puts it on the button of a command |
| `reddo-pointer press`, `release`, `click [left, middle or right]` | the buttons |
| `reddo-pointer drag x y [x y ...]` | a drag through the places |
| `reddo-pointer wheel up` or `down`, with a count | the wheel |
| `reddo-pointer off` | takes the pointer away |
| `reddo-input <line>...` | keys and texts: each line is `key <name>` or `text <bytes>` |

This pointer is that of the window alone. The pointer of the system stays where it is.

The commands for a file, such as `new-project`, `save-as` and `import-psd`, take the path as a word. They open no picker.
