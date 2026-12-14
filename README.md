# Terminal-Based Text Editor

**CSE 232 — Systems Programming | Yeditepe University | Team project**

A command-driven text editor written in C with an `ncurses` terminal interface. The course project uses a fixed-size array of nodes linked by indices to represent the active lines of a text file.

This standalone version retains the original garbage collector and adapts the command loop. The file, interface, insertion/deletion and replacement/display modules were reconstructed for this public repository from the header and test plan. They are separate from the submitted team implementation.

## Technologies and concepts

- C and `ncurses`
- GNU Make / GCC
- Array-backed doubly linked lists
- Buffer compaction and memory reuse
- Command dispatch and module integration
- Unit, edge-case, and integration test planning

## Design

The editor represents lines using a fixed-capacity array (`MAX_LINES = 100`). Each node stores up to 39 bytes of text and two indices, `next` and `prev`. The `head` and `tail` indices identify the active list. Deleting a line unlinks its node, but does not immediately reclaim the array slot.

### Garbage collection

The `garbageCollection()` function in `gc_main.c`:

1. Traverses the active list from `head`.
2. Copies reachable nodes to a temporary buffer.
3. Compacts those nodes at the beginning of the main array.
4. Rebuilds `next` / `prev` links and updates `head`, `tail`, and `freeIdx`.
5. Resets the operation counter.

Garbage collection can be requested explicitly with `G`, and the command loop triggers it when the operation threshold or buffer capacity is reached.

### Command interface

| Command | Action |
| --- | --- |
| `E` | Open a text file |
| `I` | Insert a line |
| `D` | Delete a line |
| `R` | Replace a character |
| `P` | Print / refresh text |
| `S` | Save |
| `G` | Compact active nodes |
| `Q` | Quit (with confirmation) |

## Repository contents

```text
.
├── gc_main.c       # Garbage collection, command loop, and entry point
├── editor_core.c, ui_ncurses.c, insert_delete.c, replace_print.c
├── editor.h        # Shared data types and function declarations
├── Makefile        # Build configuration for the team modules
├── TEST_PLANI.md   # Test scenarios (in Turkish)
└── mytext.txt      # Sample text
```

## Building

The Linux build uses GCC and the `ncurses` development headers:

```bash
make
./texteditor
```

Run `./texteditor mytext.txt` to open the sample. Type each command and press Enter. Use `E path` to open an existing file or start empty and save with `S`. Confirm prompts with E (yes) or H (no).

Lines and byte columns start at 1. Insert after the indicated line or enter 0 to prepend. In an empty document I asks directly for text. R replaces a single ASCII character. Use space for the next page or q to stop paging. Use a standard terminal (80×24 or larger). Input files must have at most 100 lines and 39 bytes per line, with consistent LF or CRLF endings. Use ASCII for editing.

## Testing

Run `python3 test_editor.py` after building on Linux with util-linux `script`. The test uses temporary files for editing, compaction, capacity and failed opens. [TEST_PLANI.md](TEST_PLANI.md) preserves the original team test plan in Turkish.

## My contribution

**Serra Pehlivanküçük — garbage collection and integration**

- Implemented the array-compaction garbage collector and updated links and buffer indices.
- Wrote the main command-dispatch loop connecting the editor's functionality.
- Prepared test cases and integration considerations for the team project.

The text editor was developed collaboratively; other modules were assigned to other team members.
