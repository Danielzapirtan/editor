# Copilot instructions

## Repository overview

This is a small, single-file C line editor. `editor.c` is the source of truth; `editor` is a checked-in Linux ELF executable built from it. There is no build system, dependency manifest, or automated test suite.

## Build and run

Compile directly:

```sh
gcc -std=c11 -Wall -Wextra -pedantic editor.c -o editor
```

Run with a file path, or omit it to use `/tmp/untitled.txt`:

```sh
./editor notes.txt
```

There is no test runner. For a safe manual check, use a temporary file path, then exercise the commands and inspect the saved file:

```sh
printf 'a\nfirst line\nsecond line\n.\np\nr 1\nupdated first line\n.\nd 2\nw\nq\n' |
  ./editor /tmp/editor-check.txt
cat /tmp/editor-check.txt
```

## Architecture and behavior

`editor.c` owns the whole application. It loads a file into a dynamically sized `Document` (an array of line strings), edits that in-memory list, and writes the document on explicit `w`. Displayed line numbers are 1-based. The default file path is `/tmp/untitled.txt`; a supplied path can be used to edit another file.

Commands are handled in `main()`:

- `p [N [M]]` prints all lines, one numbered line, or an inclusive range.
- `a` appends lines; `i N` inserts before line N; `r N` replaces line N; `d N [M]` deletes a line or inclusive range.
- A single `.` ends text input for append, insert, or replace.
- `w` saves. `q` refuses to discard unsaved edits; `q!` exits without saving.

`read_line()` handles dynamically sized input and file lines. `load_document()` and `save_document()` own file I/O, while `insert_line()` maintains the dynamic line array. Keep line-number validation 1-based at the command boundary and convert to zero-based indexes only for array operations.

## Conventions

- Keep the implementation in C with `2`-space indentation and small `static` helpers.
- Report file, input, and allocation failures explicitly; do not silently treat errors as empty content or successful saves.
- The executable is tracked alongside source; rebuild `editor` when source behavior changes and include any intentional binary update in the diff.
