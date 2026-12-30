# iNfInItY CoMpLeX 6.04 (DOS) / build/whole-dll — HANDOFF (2026-12-22)

**Status: COMPLETE. `ELWIC.DLL` is byte-identical to the original.**

## Build

    cd reconstructions/forgejo-byte-exact/Infinity_Complex/build/whole-dll
    python3 build.py        # prepare.py -> RUN.BAT under headless dosbox-staging -> ELWIC.DLL (about 25 s)
    python3 compare.py      # NE segment diff; exit 0 only if identical

Reference: `research/nextgen-bbs/linux-live/byo-all/infinity/ELWIC.DLL`, the DLL of the game's own
distribution. `prepare.py` stops if its hash, or that of BCC, TLINK or IMPLIB, changes.
`BUILT/ELWIC.DLL` in this repository is an earlier rebuild with the same hash; it is not an input.

## Result

| | bytes | SHA-256 |
|---|---|---|
| Reference | 156,821 | `feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267` |
| Built | 156,821 | same; `cmp -s` exit 0 |

Built twice from clean, same result. Header and NE tables: 0 of 1,024 bytes differ. Names, entries and
modules are equal.

| Seg | Contents | Bytes | Differing | Relocations (equal) |
|---|---|---|---|---|
| 1 | Phar Lap start-up code | 424 | 0 | 12 |
| 2 | INF code | 8,372 | 0 | 618 |
| 3 | INFTIME code | 7,908 | 0 | 322 |
| 4 | INFINQ code | 12,611 | 0 | 649 |
| 5 | INFRCO code | 7,048 | 0 | 261 |
| 6 | INFITEM code | 4,035 | 0 | 195 |
| 7 | INFUTL, INFCMDS, INFATTR code | 6,944 | 0 | 402 |
| 8 | INFOUT, INFPLACE code | 2,285 | 0 | 138 |
| 9 | INFCOMP code | 7,441 | 0 | 303 |
| 10 | INFCOMB code | 11,305 | 0 | 570 |
| 11 | INFROUS code | 20,286 | 0 | 1,293 |
| 12 | INFUT2 code | 2,944 | 0 | 143 |
| 13 | INF data | 943 | 0 | 6 |
| 14 | INFTIME data | 73 | 0 | 0 |
| 15 | INFINQ data | 871 | 0 | 34 |
| 16 | INFRCO data | 1,851 | 0 | 0 |
| 17 | INFITEM data | 99 | 0 | 0 |
| 18 | INFUTL data | 402 | 0 | 0 |
| 19 | INFCMDS data | 1,285 | 0 | 162 |
| 20 | INFATTR data | 3 | 0 | 0 |
| 21 | INFOUT data | 55 | 0 | 0 |
| 22 | INFCOMP data | 4,312 | 0 | 0 |
| 23 | INFCOMB data | 543 | 0 | 0 |
| 24 | INFROUS data | 1,608 | 0 | 0 |
| 25 | INFDATA data | 1,000 | 0 | 44 |
| 26 | INFUT2 data | 179 | 0 | 0 |
| 27 | data group (`_DATA`) | 149 | 0 | 0 |
| 28 | stack | 0 in file | 0 | 0 |

5,152 stored relocation records in all. 15 objects, 0 compiler errors, 21 warnings (the number `README.md`
expects); TLINK reports none.

## Toolchain: Borland C++ 3.0, not 3.1

Unlike the Excalibur and Mutants builds, this module needs BC 3.0. According to `README.md`, 3.1 makes a
157,333-byte DLL (not re-tested here).

- `toolchains/bc30/BIN`: BCC 3.00 (`e56c6d22...`), TLINK 5.0 (`ac0ac8b0...`), IMPLIB (`b7ce6c59...`).
- `research/mbbs-62-td/toolchain/RUN286/BC3/LIB`: `C0PHDLL.OBJ`, `PHAPI.LIB`. No `FPDMY` or `MATHH`.
- SDK headers: `research/wg200-patches/work/base200/src`.
- Compiler options are `SRC/MAKDLL.CFG`, unchanged. The link line is `SRC/BUILD.LNK` with this pipeline's
  drive paths. The data-only `INFDATA` must stay before `INFUT2`.

## Source and data

`RUN.BAT` compiles the 15 `.C` files straight from `SRC/`. Nothing is copied, generated or edited, and no
code reads the reference DLL except the hash check and `compare.py`.

No separate data files were made: `SRC/` already holds all 13,224 bytes of segments 13-26 as typed C, and
each object's strings must be compiled with its code to keep the original layout.

- Shared variables are in `INFDATA.C` (string tables, `struct player`, `struct room`); the others are at the
  top of the file that owns them, such as the 81-entry `struct command` table in `INFCMDS.C`.
- There are no byte-dump arrays. The only long hex tables, `crc16_table` and `crc32_table` in `INFRCO.C`,
  are the standard CRC tables (polynomials 0x1021 and 0xEDB88320; all 512 values checked).
- The zero-filled variables are plain definitions, not `= {0}`. Their layout (reverse order of declaration,
  after the initialised data) depends on being uninitialised.

The module's source has no `asm`, `__emit__`, register pseudo-variables or `#pragma`, and nothing edits the
DLL after TLINK. Segments 1, 27 and 28 do not come from `SRC/` but from the vendors' object files and link.

## Files

- `prepare.py` writes `BUILD.LNK`, `INC.CFG`, `RUN.BAT`; `dos.py` runs DOSBox; `build.py` drives both.
- `compare.py`, `ne.py`: segment and relocation comparison.

## Open points

- `SHA256.TXT` does not match 17 `.C` and `.H` files in `SRC`. They were like this before this work (git
  shows no change to them); the commit is titled "Add .clang-format and reformat C sources". The current
  files are the ones that build the exact DLL. `SHA256.TXT` was not changed.
- 12 record members still have offset names (`unk_0x31` and so on), by `README.md`'s count; most are touched
  by no code.
- The built DLL was not run in a BBS.

Not committed (by instruction). `SRC/`, the reference DLL and the toolchain were only read.
