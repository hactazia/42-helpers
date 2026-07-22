# Brun - Build & Run for 42

A C build system with `.42conf` configuration, comment stripping, and test runner.

## Quick Start

```bash
source env.sh           # add to PATH
maker                   # copy/strip sources -> dist/
maker build             # copy + compile -> ecc
brun                    # build & run with tests
acom                    # comment /* */ blocks (--uncomment to reverse)
```

## Commands

| Command | Description |
|---|---|
| `maker` | Copy sources to `dist/`, strip `////` lines, uncomment `//-- ` |
| `maker build` | maker + compile with `cc` |
| `brun` | Build & run `.c` files in PWD with test framework |
| `acom` | Convert `/* */` blocks to `//-- /*` / `//-- */` |
| `acom -u` | Remove all `//-- ` and `////` markers |

## Configuration

Hierarchical config system:
- `~/.42config` — global defaults
- `.42conf` — per-directory overrides (searched up to `/`)

### Keys

| Key | Default | Description |
|---|---|---|
| `ext=c` | (all) | Allowed file extensions |
| `ignore=dir` | — | Directories to skip |
| `exclude=file` | — | Files to exclude from build |
| `dist=dir` | `dist` | Output directory for `maker` |
| `cc=gcc` | `cc` | Compiler |
| `cflags=-Wall...` | `-Wall -Werror -Wextra` | Compiler flags |
| `bin=name` | `.out/bin` | Output binary name |
| `brunout=dir` | `.out` | Build output directory |
| `attend=file` | `.attended` | Expected output file for test |
| `run=cmd` | — | Run command (stop on fail) |
| `run_ok=cmd` | — | Run only if previous passed |
| `run_any=cmd` | — | Run always, ignore errors |

### Removal

Prefix with `!` to remove a setting:
```
!ext=c
!run=norminette
```

### Strip Markers

- `////` — line is deleted from output
- `//-- ` — prefix removed, code becomes active

## Example

See `example/` directory.

## Build

```bash
make
```
