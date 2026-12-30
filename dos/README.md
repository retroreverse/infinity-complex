# iNfInItY CoMpLeX 6.04 (ELWIC.DLL): recovered source code

This package holds the C source code of ELWIC.DLL, "iNfInItY CoMpLeX" 6.04, a multi-player
action and battle game for The Major BBS 6.x, recovered from the released DLL. It builds with the
period toolchain into an ELWIC.DLL that is **byte-for-byte identical to the original**:

* **The built DLL equals the original.** Both are 156,821 bytes with SHA-256
  `feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267`.
* **All 293 functions compile to exactly the original's code.**
* **All of the module's data compiles to the original's bytes**: variables, their initial
  values, tables and the string literals in their original order, in all 14 data segments of the
  module's objects (13,224 bytes).
* **The linking is exact.** The executable header, every table, all 12 code segments and their
  relocations match.

The compiler matters: the original was built with Borland C++ 3.0, and this package needs that
release (see "What you need"). Borland C++ 3.1 compiles the same source to a different DLL (157,333
bytes); `RECOVERY.md` shows how the original's code identifies the compiler.

`RECOVERY.md` explains how the source was recovered and checked, with the results per file;
`FILES.md` describes every file.

## Activation codes

`iNfInItY-CoMpLeX-Activation-Codes.html` makes the activation code of iNfInItY CoMpLeX. Open it in
any web browser (double-click it); nothing has to be installed, and it works without an internet
connection. For a BBS registration number (8 digits, from the registration form) it shows the code
that belongs to that system: eight letters. The sysop types the code into the `ACTCOD` option of
`ELWIC.MSG` ("Activation Code for iNfInItY CoMpLeX") and restarts the BBS; the module checks the
code once, when it starts, and then runs as the registered game: it shows no demonstration notice
and is never disabled. Without that code the game runs as a demonstration for a limited period and
is then disabled.

The page works the code out with the same steps as `build_activation_code` in `SRC/INF.C`. Each
time it opens it checks itself against sample codes made by that code and says so at the bottom of
the page. Codes given out earlier stay valid: for a registration number the module accepts only
this code (in capitals or small letters), and the page shows exactly that code.

## Contents

| Path | What it is |
|---|---|
| `iNfInItY-CoMpLeX-Activation-Codes.html` | Makes the activation code for a BBS registration number (open it in a web browser) |
| `SRC/INF.C` | The main file: the start-up routine, the module block, the input routine of the game, the status-input, hang-up, midnight clean-up, account-deletion and shut-down routines, the reading of the options, the hook table for add-on modules, and the registration and demonstration code |
| `SRC/INFTIME.C`, `SRC/INFINQ.C`, `SRC/INFRCO.C` | The clock of the game (the timers and the timed items), the characters the game plays itself (the robots), and the cache of rooms |
| `SRC/INFITEM.C`, `SRC/INFUTL.C`, `SRC/INFCMDS.C`, `SRC/INFATTR.C` | The items and where they lie, utility routines and the door commands, the command table and its dispatcher, and two chance tests |
| `SRC/INFOUT.C`, `SRC/INFPLACE.C` | Output to groups of players, and the routines that pick a room at random |
| `SRC/INFCOMP.C`, `SRC/INFCOMB.C`, `SRC/INFROUS.C` | The module's own library file (signs, item descriptions, teams, areas, high scores), combat, and the command routines |
| `SRC/INFDATA.C`, `SRC/INFUT2.C` | The variables the other files share (data only), and movement |
| `SRC/INF.H` | The shared header: the record layouts, the variables that more than one file uses and the prototypes of every function called from another file |
| `SRC/ELWIC.H` | Message and option numbers for `ELWIC.MSG` |
| `SRC/ELWIC.DEF` | Module definition: the DLL name and its description |
| `SRC/MAKDLL.CFG` | The compiler options the module was built with |
| `SRC/MAJORBBS.DEF`, `SRC/GALMSG.DEF`, `SRC/GALGSBL.DEF` | The functions the module imports from the BBS kernel (`MAJORBBS`, `GALGSBL`); the build turns each into an import library |
| `SRC/BUILD.BAT`, `SRC/BUILD.LNK` | The build: compile, make the import libraries, link in the original's order |
| `FILES.md` | What each file does |
| `RECOVERY.md` | How the source was recovered and checked, with the results |
| `BUILT/ELWIC.DLL`, `BUILT/ELWIC.MAP` | The DLL that `BUILD.BAT` produced from this source, and its link map, for reference |
| `SHA256.TXT` | SHA-256 hashes of every file in the package and of the original DLL |

The source files use DOS line ends (CR LF), as the SDK's own files do. The module's own texts
(messages, notices, the developer's contact lines) are program data: they are kept byte for byte
in the C and are not discussed in these documents.

## What you need

The module was built with Borland C++ 3.0 and the options of the Major BBS 6.x Developer's C
Source Kit (its `MAKDLL.CFG`, as a 6.x module carried it), linked with the Phar Lap 286|DOS-Extender
SDK. You need:

* **Borland C++ 3.0**: the compiler `BCC` 3.00, the linker `TLINK` 5.0 and the import library
  maker `IMPLIB` 1.0, installed as `N:\BORLANDC` (the build files name that directory; its
  `TURBOC.CFG` names the include and library directories). Use this version. Borland C++ 3.1 does
  not reproduce the original's code (9 of the 14 objects with code differ); Borland C++ 4.0, 4.5 and
  4.52 give different code in every function tried.
* **Phar Lap 286|DOS-Extender SDK** (the `RUN286` directory). The build uses
  `BC3\LIB\C0PHDLL.OBJ`, `BC3\LIB\PHAPI.LIB` and `INC\PHAPI.H`. The module does no
  floating-point arithmetic, so the floating-point stub and Borland's math library are not linked.
* **SDK headers and `XLTENV.EXE`** (the `WGSERV` directory): `GCOMM.H`, `MAJORBBS.H` and the
  headers they include, and `SRC\XLTENV.EXE`.

You also need a DOS environment: MS-DOS, a Windows 9x DOS window, or DOSBox-X.

### What the original 6.x kit supplied, and how this package replaces it

The original build used files from the Major BBS 6.x Developer's C Source Kit. We did not have
that kit, so the package and the build kit make up for four things. If you have the 6.x kit, you
may use its own files instead; nothing here depends on the replacements except where noted.

| The 6.x kit's file | What this package uses instead | Why it is equivalent |
|---|---|---|
| `GCOMM.H`, `MAJORBBS.H` and the headers they include | The same headers of the Worldgroup 2 SDK (`WGSERV\SRC`) | All 293 functions compiled with them to the original's code exactly. The record layouts the module touches (the user and module structures, the BBS serial number `bturno`) and the function prototypes it calls are the same |
| `GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`, the import libraries of the BBS kernel | Made during the build by `IMPLIB` from `MAJORBBS.DEF`, `GALMSG.DEF` and `GALGSBL.DEF` | The Developer's Guide has the programmer make `GALIMP.LIB` the same way. The DEF files list the exports of the 6.x kernel with their ordinals; every function the module imports has the same ordinal as in the original DLL's import table |
| `BBSMSX`, the message compiler, and the message header it writes | `ELWIC.H`, written by the Worldgroup 2 SDK's message compiler from `ELWIC.MSG` | The module's own distribution has no header. The numbers in `ELWIC.H` are the ones the code uses; you need a message compiler only if you change the layout of `ELWIC.MSG` (see "Working on the code") |
| `MAKDLL.CFG`, the compiler options file | `SRC\MAKDLL.CFG`, the options this module was built with | The same options the kit's file holds |

**The Major BBS itself is not needed to build.** To *run* the module you need a Major BBS 6.x
system with the module's files from the 6.04 distribution installed.

The build was tested in DOSBox-X. A ready-made build kit is also available,
`ELWIC-6.04-buildkit.zip`. It holds exactly the files the build reads (41 files), as a DOS drive
`C:` (Phar Lap and the SDK headers) and a drive `N:` (Borland C++ 3.0), with a DOSBox-X
configuration. Its `BUILDKIT.md` explains its use.

## Building

1. Copy the `SRC` directory to the DOS machine, to any directory.
2. If the SDKs are not in `C:\WGSERV` and `C:\RUN286`, set `MBBS` and `PHARLAP` to where they
   are, and make sure `BCC`, `TLINK` and `IMPLIB` are on the `PATH`.
3. In that directory, run `BUILD.BAT`.

`BUILD.BAT` compiles the 15 C files with `MAKDLL.CFG`; the objects go to `OBJ\`. It makes the three
import libraries (`GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`, also in `OBJ\`) from the three DEF
files, then links with TLINK in the original's order (`BUILD.LNK`, whose `%PHARLAP%` the SDK's
`XLTENV` expands), using `ELWIC.DEF`. The result is `ELWIC.DLL` and its map file `ELWIC.MAP`, next
to the source. The build stops at the first error and prints `BUILD FAILED`.

The compiler prints 21 warnings; the linker prints none. They come from constructs of the original
code that the source reproduces as they are, and do not stop the build:

* 12 times "declared but never used": 12 routines that nothing in the module calls (the
  ones the comments mark as unreferenced; `RECOVERY.md`, "Original program defects");
* 6 times "Conversion may lose significant digits" (in `run_delayed_action` twice,
  `stamp_cache_entry`, `get_free_cache_room`, `find_command` and `warn_command`);
* twice "Suspicious pointer conversion" (in `store_delayed_action` and `print_room_cache`);
* once "'kind' is assigned a value that is never used" (in `ability_command`).

## Checking the build

With this package and the toolchain above, the built DLL and the original compare as follows:

| | Original ELWIC.DLL | Built from this source |
|---|---|---|
| Size | 156,821 bytes | 156,821 bytes |
| SHA-256 | `feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267` | `feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267` |
| Bytes that differ | | 0 |

`BUILT/ELWIC.DLL` in this package is that build, so it can be compared without installing the
toolchain: `FC /B ELWIC.DLL <original>` reports no differences. If your build gives a *different*
hash, check the compiler version first: Borland C++ 3.1 gives a 157,333-byte DLL (`RECOVERY.md`,
"Which compiler built it"). Then check that `ELWIC.DEF` and the three other DEF files are
unchanged.

## Installing

The built DLL is the original: copy `ELWIC.DLL` into the BBS directory together with the
module's other files from the 6.04 distribution (`ELWIC.MSG`, `ELWIC.MDF`, the help text, the
three data files and the rest). The sysop's activation code is the `ACTCOD` option in
`ELWIC.MSG` (the code comes from `iNfInItY-CoMpLeX-Activation-Codes.html`, see "Activation
codes"); without a code that belongs to the system, the game runs as a demonstration for a
limited period and is then disabled (`RECOVERY.md`, "Registration, activation and demonstration
code"). We have compared the built file with the original byte by byte; we have not run it on a
live Major BBS.

## Working on the code

* **Style.** The source follows the SDK's own coding format. Every function has a plain-English
  description, and every logical step has a comment. Where a meaning is not established, the
  comment says so. Addresses in comments (`13:0070`, `2:0000`) are those of the original DLL: the
  number before the colon is its segment (2 to 12 are the code segments, 13 to 26 the data
  segments of the objects).
* **How the code is split.** The original was built from 15 objects. 11 of them are
  bracketed by two exported marker functions (`startinfutl` and `endinfutl`, for instance), and the
  file names come from those marker names; `INF` takes its name from the two exports
  `init__inf` and `register_inf`, and `INFITEM`, `INFPLACE` and `INFDATA` carry no markers, so
  their names, and the name of the shared header `INF.H`, are ours. `INFDATA.C` holds only data
  (the variables that the other files share); `INFPLACE.C` has code and no data of its own.
* **Names of functions.** The 24 exported functions carry the original's names, from the DLL's
  export table: the start-up routine `init__inf`, the add-on interface `register_inf`, and the 22
  marker functions (`startinftime` ... `endinfut2`). The DLL carries no other function names. The
  other 269 functions are named for what they do (`hurt_player`, `shoot_command`,
  `find_cached_room_by_number`, `build_activation_code`): from the messages they print, the command
  words that the command table matches, the texts of `ELWIC.MSG` and what the code does. The
  routines the BBS calls through the module block keep the BBS's own vocabulary (`inf_input` for
  the input routine, `inf_status_input` for the status-input routine). Each function's description
  is plain English and ends with its address in the original's code (`Original address: 2:01FD.`),
  so that it can be found in the original DLL: the number before the colon is the DLL's code
  segment (2 to 12) and the number after it the offset in that segment. All 293 addresses are the
  entries of the functions of the original's code (each begins with a frame set-up or with the
  save and load of the data segment).
* **Names of fields, variables and parameters.** They are named from what the code does with them,
  not from the original (the DLL carries none of them): what a message prints about a field (the
  statistics screen's hits, constitution, strength and dexterity), what a test compares, how a
  value is counted or reset, and what the item options of `ELWIC.MSG` set. The 15 record layouts
  declared at file level (nine in `INF.H`, six inside `.C` files) have 118 declared members, counting each group of flag
  bits in an anonymous structure as one; **12 of them keep a name for their offset** (`unk_0x31`),
  because the code shows nothing about them: nine are touched by no code at all (the player's
  `+0x31`, `+0x41` and `+0x7D`, the room's `+0x1C`, `+0x52` and `+0x64` -- always the same byte
  in the room file --, the item's `+0x1D` and `+0x1F`, and the first 83 bytes of an add-on
  module's block), and three are only written and never read (the player's `+0x23`, the room's
  `+0x1A` and the item's `+0x23`). Each says so in its declaration comment, which gives its
  offset. The flag bits and bit groups are named for what they mean (`in_game`, `robot`,
  `captain`, `shield`, `strength`); 16 of the 58 keep a name for their bit position (`b7`,
  `b11_15`), because no code gives them a meaning: the exit word's bits 7-8 and 11-15 (only ever
  cleared, and 0 in every exit of the room file), bit 7 of the player's status flags, bits 9-15 of
  a robot's flags, six bits of the item flags and six of the flag byte `inq_flags` in `INFINQ.C`.
  Each says so in its declaration comment. Every variable and every
  parameter has a name; one variable, `unused_0606` in `INFRCO.C`, is named for its address
  because no code uses it.
* **Data layout.** Borland C++ 3.0 puts initialised variables first (in source order), then the
  uninitialised ones in *reverse* source order, then the string literals in order of first use.
  The variables at the top of each file are written in that order. Do not reorder them if you
  want to keep the original's data layout.
* **Exports.** The 24 exported functions carry the SDK's `EXPORT` keyword, which puts them in the
  DLL's export table in the order the compiler sees them: `register_inf` is declared before
  `init__inf`, and in each object the start marker is defined before the end marker.
  `ELWIC.DEF` lists no exports. `EXPORT` on any other function adds an export.
* **Imports.** The order of the names in the three DEF files fixes the module's import table.
  Keep them, and keep the library order in `BUILD.LNK`: the data-only object `INFDATA` sits
  before `INFUT2` there, and that order is needed for the original's bytes (`RECOVERY.md`,
  "Linking").
* **Compiler options.** The source has no `#pragma option` lines: `MAKDLL.CFG` applies to every
  function.
* **After a change** the DLL no longer matches the original. That is expected, and any version
  of the module built this way is a valid DLL. Keep the compiler release: a different one changes
  the code even for the unchanged source.
* **Message files.** If you change the layout of `ELWIC.MSG` (add, remove or reorder options
  or messages), regenerate `ELWIC.H` with a message compiler (the Worldgroup 2 SDK's or the 6.x
  kit's) and copy the new header into `SRC`. The package and kit do not include a message
  compiler.
* **Adding a source file.** Add a compile line to `BUILD.BAT` and the object's name to
  `BUILD.LNK`.

## Where to read next

* `FILES.md`: what each file does, in link order.
* `RECOVERY.md`: the method, the results for every file, the registration check, which compiler
  built the original and how the code shows it, and the original program defects that the source
  keeps as they are.
