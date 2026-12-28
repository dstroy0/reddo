# maint

**Purpose:** Find the tool that maintains one part of this repository, and know where a new script goes.
**Scope:** `utils/maint/`

| directory    | what goes in it                                                              |
| ------------ | ---------------------------------------------------------------------------- |
| `source/`    | tools that read source text as text, and do not run it                       |
| `engine/`    | the compile database that clangd and the scanner read                        |
| `prose/`     | the checks of the documents and of the comments                              |
| `repotools/` | the tool that writes a source file as pictures of its pages                  |
| `signing/`   | the digests of the tree, their signature and the check of both               |
| `who/`       | the table of the sources, and the scripts that add its rows                  |

## What each holds

**`source/`.** `codemask.py` says which bytes of a C file are code. `strip_comments.py` and `readclean.py` remove comments. `dedup.py` finds the same code under two names, and `same_code.py` compares the code of two versions of a file. `src2png.py` writes a source as pictures of its pages.

`bounds_check.py` reads each C file of `ui` and `includes` through the library of clang. It finds each copy whose bytes are the length of the text it copies. A copy that its types show to fit passes. Every other copy needs a row of `bounds_read.tsv`. A row says why a person found the copy sound, or marks a copy that no one read yet, under a ceiling. A row stops matching once the code before its copy changes, and the `bounds` workflow runs the check on each change to that C.

**`engine/`.** `clangd_database.py` writes the words that each source compiles with into `build/compile_commands.json`.

**`prose/`.** `docs_check` reads the documents and the comments, and the hook of a commit runs it. `ste_check.py` checks a document against ASD-STE100.

**Author:** dstroy0 (Douglas Quigg) <dquigg123@gmail.com>
