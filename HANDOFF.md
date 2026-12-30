# NovaTrek 1.10 (The Major BBS 6 DOS) / novatrek-dos: HANDOFF (2026-12-23)

**Status: byte-identical.** `DPINOVA.DLL` is TLINK's own output, 102,560 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `f462c5e683b6fb9293404e9f2b28643a853185f52cd3a982c78b0598bc992b99`.

    python3 build.py        # deletes obj/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

- Archive (only read): `2 Modules/Games/NovaTrek/NovaTrek 1.10 DOS.zip`; the DLL stands in its inner `DPINOVA.ZIP`.

## Files

- `SRC/DPINOVA.C`, `SRC/NOVATREK.H`, `SRC/DPINOVA.DEF`: the game, in C, no inline assembly. One source file: the
  code segment is one module, with the routines in the order of the source.
- `SRC/LICENSE.H`: the activation check, included at the end of `DPINOVA.C`. **Do not publish or commit it.** The same
  goes for `DPINOVA.DLL`, `ref/` and `obj/` (vendor files).
- `prepare.py` (staging), `dos.py` (DOSBox runner), `ne.py` (NE reader). `obj/` holds the last build and the link map.
- The sources are CP437 (block characters in strings).

The message numbers (`DPINOVA.H`) come from the release's `DPINOVA.MSG`, through the SDK's `BBSMSX`.

## Toolchain

All vendor tools, run in DOSBox Staging from the read-only kit `research/point-patches-fromtag/work/td/build/drive`.

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Linker | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n` |
| Start-up objects | Phar Lap 286 `C0PHDLL.OBJ` (`6a22aed8ab93`) and `FPDMY.OBJ` (`a06d4598b309`) |
| Libraries | Phar Lap `PHAPI.LIB` (`9a3858381611`); Borland `MATHH.LIB` (`fae02b7eb7b9`); Major BBS 6.2 `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`) |
| SDK | The Major BBS 6.2 headers and `BBSMSX.EXE` (`dec916da1c16`) |

Flags: `-2 -P-c -d -mh! -h -Tt -O -DTSC_C -DPHARLAP -K -c -Ob -Oe -Os -k- -Ol -Op`, plus warning switches and `-g255`.
The DLL is of November 1993, before the 6.2 SDK of the kit; the match only shows that the parts used are the same.

## What is certain and what is not

The match proves code and data, not names, comments, layout or the split into files. All names of routines, variables,
fields and constants were made up from what the code does, except `_INIT__DPINOVA` (exported) and the message names
(from the `.MSG`). Fields called `spare` are never used in a way that tells their purpose.

Some spellings only follow the compiler; they look odd, but other spellings that were tried do not match:

- the six key handlers (`command_key` ... `hire_key`) have old-style parameter lists, so `game_status` passes an int;
- `show_warp()` in every branch of `warp_tick`, and `hire_key` leaving early with `return(0)`;
- `synthoid` in `combat_tick` is a variable of its own, not `target`;
- the empty `case 1: case 2:` in `grow_planet` (which of the numbers 0, 1, 2 were listed cannot be told).

## Found in the original, and kept

- `setmem(..., SHKSIZ, 0)` clears only the key of a new ship or cargo record, not the whole record.
- `manual_done` chooses between 0 and 0.
- The test in `is_docked` for the single flags is pointless: the last one covers them all.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing committed.
