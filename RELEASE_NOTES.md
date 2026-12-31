# Release Notes — NovaTrek 1.10 — Worldgroup 3.x NT Port (`DPINOVA.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `DPINOVA.DLL` (98,304 bytes, exporting `_init__dpinova`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/DPINOVA.DEF`, `nt/DPINOVA.H`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalog:** Built `DPINOVA.MCV` (20,033 bytes) from the original `DPINOVA.MSG` using `WGSMSX.EXE`.
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `SRC/NOVATREK.H` and `SRC/DPINOVA.C` keep the original MajorBBS 6 DOS `DPINOVA.DLL` (102,560 bytes) 100% byte-identical (`cmp -s` exit 0).

## DOS vs NT Behavioral & Compatibility Choices

- **256-Line+ Safety:** Uses `usroff()` / `uacoff()` (and `usroff(n)->usrcls` in place of the DOS `user[n].class` field) on Worldgroup 3.x NT instead of direct `user[]` array indexing.
- **Btrieve / DFA Compatibility:** `nt/wg3_compat.c` maps legacy DOS Btrieve calls (`opnbtv`, `setbtv`, `absbtv`, `gabbtv`, `insbtv`, `updbtv`, `delbtv`, `clsbtv`, `obtbtv`, `qnpbtv`) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaAbs`, `dfaGetAbs`, `dfaInsert`, `dfaUpdate`, `dfaDelete`, `dfaClose`, `dfaAcqLock`, `dfaQueryNP`).
- **Exact On-Disk Record Layouts:** All four Btrieve record structs (`struct ship`, `struct cargo`, `struct bank`, `struct planet`) use `#pragma pack(push, 1)` with 16-bit `BTVINT` (`short`) fields on NT so the on-disk record sizes remain exactly 74, 50, 78, and 96 bytes, matching `DPINOVA1.VIR`–`DPINOVA4.VIR` without database conversion.
- **NT API & Runtime Fixes:**
  - `random_long()` uses `gettime()` from `<dos.h>` on NT instead of DOS `int86(0x21, AH=0x2C)`.
  - `audit_planet()` passes a string brief (`"NovaTrek"`) to Worldgroup 3.x `shocst()` instead of the DOS integer audit level (`1`).
  - `catalog` uses `HMCVFILE` on NT (`FILE *` on DOS).
  - `wait_ticks` is sized to `NQUEUE` (7) on NT to avoid the original DOS off-by-one write at index 6 during `init__dpinova()`.
- **Activation Check Preserved:** `valid_code()` in `SRC/LICENSE.H` is preserved verbatim from the original 1.10 release.

## Built-vs-Copied Asset Manifest (`novatrek-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `DPINOVA.DLL` | 98,304 | Freshly compiled from `SRC/DPINOVA.C` + `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) |
| `DPINOVA.MCV` | 20,033 | Freshly compiled from `DPINOVA.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original `NovaTrek 1.10 DOS.zip` (`DPINOVA.ZIP`)
| File | Size (bytes) | Purpose |
|---|---:|---|
| `DPINOVA.MDF` | 308 | Worldgroup / MajorBBS module definition file |
| `DPINOVA.MSG` | 30,780 | Message & configuration catalog source |
| `DPINOVA1.VIR` | 1,536 | Virgin Btrieve ship database template (`DPINOVA1.DAT`, 74-byte records) |
| `DPINOVA2.VIR` | 1,536 | Virgin Btrieve cargo database template (`DPINOVA2.DAT`, 50-byte records) |
| `DPINOVA3.VIR` | 2,048 | Virgin Btrieve bank/account database template (`DPINOVA3.DAT`, 78-byte records) |
| `DPINOVA4.VIR` | 4,096 | Virgin Btrieve planet/starbase database template (`DPINOVA4.DAT`, 96-byte records) |
| `DPINOVA.DOC` | 22,799 | Original online game manual (`listing("DPINOVA.DOC", ...)`) |
| `DPINOVAS.TXT` | 19,356 | Original sysop documentation |
| `DPINOVAU.DOC` | 22,799 | Original user documentation referenced by `DPINOVA.MDF` |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `DPINOVA.*` files in your Worldgroup server directory.
2. Unzip `novatrek-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (do not overwrite existing `DPINOVA1.DAT`–`DPINOVA4.DAT` files if upgrading an active installation; on a fresh install, ensure `DPINOVA1.VIR`–`DPINOVA4.VIR` are in your virgin data directory or copied to `DPINOVA1.DAT`–`DPINOVA4.DAT` as required by your setup).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options and activation code (`ACTCODE`), then add NovaTrek to your menu tree and restart the BBS.
4. To reproduce the original unmodified DOS 1.10 shipping binary, check out the frozen `byte-exact-1.10` tag in this Git repository.
