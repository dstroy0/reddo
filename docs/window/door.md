# Commands from another program

An open window of reddo takes each command from another program, such as a script or tabvla. The words are those of
[the catalog](../reference/hotkeys.md), with their arguments.

## Send a command

`examples/door/reddo_door.py` needs only Python. With no words, it lists the open windows, each with its number and its
folder. With a number and a command, it does the command in that window.

```sh
python examples/door/reddo_door.py
python examples/door/reddo_door.py 35372 save
python examples/door/reddo_door.py 35372 reddo-animations
```

A command that ran gives the exit 0. A command that did not run gives the exit 1 and its reason, such as
`no-such-command is not a command of the window's`.

The windows of tabvla are in the same list, as the two programs share the folder of the list.

## The two inputs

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

## The door, for a program of your own

Each open window has a file `<number>.window`, where the number is that of its process. The files are in the folder
`windows` of this folder:

| System | Folder |
|---|---|
| Windows | `%APPDATA%\tabvla_shared` |
| Linux and macOS | `$XDG_CONFIG_HOME/tabvla_shared`, or `~/.config/tabvla_shared` |

The variable `TABVLA_HOME` takes the place of that folder. Only the user of the window can read the file. It has four
texts, each with a 0 byte at its end: the number, the folder that the window has open, the address and the key. The address is
a named pipe on Windows, and a Unix socket elsewhere.

Each message has its length before it, in 4 bytes with the least byte first. A 0 byte ends each text of a message. The
talk goes in these steps:

1. Send `J` and the key. The window answers `A`, or `R` and a reason.
2. Send `L` and `answer/<name>`. The name is one that you choose, and no other program can use it at the same time.
3. Send `S`, the text `command`, then `B`, then the texts of the command: your name, the menu, the command and its words. An
   empty menu is each menu of the window.
4. Read a message `M`. It has the channel `answer/<name>`, the name of its sender, the byte `B`, then the result.

The result is one byte, and then a text:

| Byte | Meaning |
|---|---|
| `1` | the command ran |
| `0` | the window did not run it, and the text is the reason |
| `2` | a person must answer in the window first. The true result comes after it |
| `3` | the window has no such command |

The message of a command can come before the `A` of its step. The script puts such a message aside until it needs it.
