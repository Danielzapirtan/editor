# editor

A small line editor in a single C file, in the spirit of `ed`. It loads a text file into memory as an array of lines, prints it with 1-based line numbers, and edits it through single-letter commands at an `editor>` prompt. Nothing is written until you explicitly save.

## Build and run

```sh
gcc -std=c11 -Wall -Wextra -pedantic editor.c -o editor
./editor notes.txt
```

With no argument it edits `/tmp/untitled.txt`. A path that does not exist yet starts as an empty document and is created on save. The repository also contains a checked-in Linux executable named `editor`, built from `editor.c`.

## Commands

| Command | Effect |
| --- | --- |
| `p [N [M]]` | Print all lines, one line, or the inclusive range N–M |
| `a` | Append lines at the end |
| `i N` | Insert lines before line N (`N = count + 1` inserts at the end) |
| `r N` | Replace line N (further lines are inserted after it) |
| `d N [M]` | Delete line N or the inclusive range N–M |
| `w` | Save |
| `q` | Quit — refused while there are unsaved changes |
| `q!` | Quit and discard unsaved changes |
| `h` | Show help |

While appending, inserting, or replacing, enter a single `.` on its own line to finish. Line numbers in commands are always 1-based.

## Structure

Everything is in `editor.c`: a dynamically sized `Document` (array of line strings), dynamic line reading that handles arbitrarily long lines, and explicit error reporting for file, input, and allocation failures. There is no build system or automated test suite.
