# iNfInItY CoMpLeX 6.04 (ELWIC.DLL): recovery report

## Result

| | |
|---|---|
| Original | `ELWIC.DLL`, iNfInItY CoMpLeX 6.04 for The Major BBS 6.x (6.04 is the version in the DLL's own notices and in the module's documentation): 156,821 bytes, 28 segments (12 code segments, 14 data segments of the module's objects, the DGROUP and the stack), 24 exports, 98 imported functions from four modules, 5,152 relocations |
| Recovered source | 15 C files (one for each object of the original), 1 shared header, 1 message header, a definition file for the DLL, three for the kernel imports, and the compiler options file |
| Functions | 293 in 14 files (the fifteenth holds data only), 91,179 bytes of code. **All 293 compile to exactly the original's code.** |
| Data | **Identical**: every variable, initial value, table and string literal, in the original's order, in all 14 data segments of the objects (13,224 bytes) |
| Linked DLL | **Byte-identical.** 156,821 bytes, SHA-256 `feaee6545416c902c3dbdc6d6f6ad8b95107c915d9c05328f53a8af421767267`, built with Borland C++ 3.0 |

This is therefore an exact recovery: the source in this package builds the original file. The
compiler release matters, and the original's own code shows which one it was (see "Which compiler
built it"). Everything not known about the original source is listed under "Limits and open
questions".

## How the source was recovered and checked

1. **Compiler.** The original was built with Borland C++ 3.0 (BCC 3.00) and the options file of
   the 6.x SDK for module DLLs (`MAKDLL.CFG`: the Worldgroup 2 SDK's switches plus the
   global optimiser switches `-O -Ob -Oe -Os -Ol -Op`, with `-k-` and `-K`). This was shown by
   compiling 7 functions of the DLL, taken from three of its objects (five routines on the area
   records of the library, one routine that opens an exit of a room, and one that reads a table
   of directions), with the candidate compilers and comparing them with the original. Borland C++
   3.0 reproduced all 7. Borland C++ 3.1 reproduced 4; Borland C++ 4.0, 4.5 and 4.52 reproduced
   none. See "Which compiler built it".
2. **Object boundaries and link order.** The DLL's segments and their relocation records show
   how it was put together. Code segment 1 (424 bytes) holds only the Phar Lap start-up object
   (`C0PHDLL`); the module's code is in code segments 2 to 12 (91,179 bytes). Every function loads
   its data segment within a few bytes of its start, so the load identifies the object: a data
   segment is one object's, and the code ranges that load it are that object's functions. Eleven of
   the objects start and end with an exported empty function (`startinfutl`, `endinfutl` and so
   on, 8 bytes each), which gave their boundaries and their names at once. Five objects
   share two code segments (segment 7 holds three objects, segment 8 two), one object (`INFPLACE`)
   has code and no data of its own, and one (`INFDATA`) has data and no code.
   This gave 15 objects, which are in `BUILD.LNK` in the original's order.
3. **Data layout.** Borland C++ 3.0 lays the data out as follows: initialised file-scope
   variables and function statics (and the hidden copies from which an automatic array or
   structure is initialised) first, in source order; then the variables without initialiser in
   *reverse* order of their first appearance (an `extern` counts as an appearance); then the
   string literals in order of first use, with duplicates and tails merged by `-d`. Nothing is
   aligned. Four details of this module are worth knowing. The command table (81 entries, sorted
   by the command word) sits in front of the literals of its object, so it is written ahead of
   the code, with the routines it names declared before it. `INFCOMP` starts with three 25-byte
   key texts and a count that have values, then two copies (a 25-byte key text and a list of
   26 numbers) from which two of its functions initialise automatic arrays: the compiler keeps
   such a copy in the data segment at the place of its function, in source order. `INFDATA` holds the shared variables and the tables of text pointers: each pointer array is
   written out with its strings, and a string that runs into the next (a comma missing in the
   original's rank names) is kept as one literal. The tables of the room cache and the
   checksum tables sit in `INFRCO` ahead of its other variables.
4. **Call forms.** Borland C++ compiles a call to a function defined earlier in the same file as
   `push cs; call near`, and a call to a function defined later as a far call that the linker
   turns into `nop; push cs; call near` when the callee ends up in the same segment. The
   functions are in the order of the original's addresses and later ones have prototypes.
5. **Per-function comparison.** Each function was written as C, compiled with that toolchain and
   compared with the corresponding part of the original DLL, together with every relocation
   target, the data image and the order of the string literals. The shared header and the data
   came first, then the code in pieces of one to a few dozen functions, then the pieces were
   assembled into the 15 files and each whole object was checked again.
6. **Exports.** The DLL exports 24 names, all of them functions of the module: `_INIT__INF` (the
   start-up routine, `init__inf` in the source), `_REGISTER_INF` (the add-on interface,
   `register_inf`) and the start and end marker of 11 objects. Each carries the SDK's `EXPORT`
   keyword in the source; the compiler writes it as an export record of its object, and the order of
   the ordinals follows from the order of declaration (an object's end marker has a lower ordinal
   than its start marker). The other 269 functions are not exported.
7. **Imports from the BBS.** The DLL imports four modules (`DOSCALLS` and `PHAPI`, one function each
   and only from the start-up object, and `MAJORBBS` and `GALGSBL` for the BBS kernel), 98
   functions in all (89 from `MAJORBBS`, seven from `GALGSBL`), and calls them by ordinal. The
   linker copies an import library's module name as it finds it, so the three libraries are made at
   build time by Borland C++ 3.0's own `IMPLIB`, from DEF files that list the kernel's exports
   with their ordinals, as the Developer's Guide has the programmer make `GALIMP.LIB`. (The module
   links `MSGIMP.LIB` as the guide does, but imports nothing from it.)
8. **Linking.** The start-up object and the 15 objects are linked with TLINK 5.0 (`/Twd /s /n`)
   and the libraries `PHAPI`, `GALIMP`, `MSGIMP` and `GSBLIMP`; `ELWIC.DEF` gives the description
   (the DLL's file name). The module does no floating-point arithmetic, so no floating-point stub
   or math library is linked. One detail of the link matters: an object with data and no code still
   has a code segment for the compiler, an empty one, which the linker places in front of the next
   object. `INFDATA` is that object. It comes before `INFUT2` in `BUILD.LNK`, and because of it
   four calls inside `INFUT2` to functions further on in the same file stay far calls with
   relocations, where every other forward call within an object becomes `nop; push cs; call near`.
   The same link of the original's own object code, cut into the records TLINK gets from Borland
   C++ 3.x, gave a DLL identical to the original before any of the source was written.
9. **Whole-DLL comparison.** The DLL built from the source was compared with the original:
   header, all tables, every segment, the relocation sets and their order, and finally the whole
   file (equal, hash above). The same comparison was run on a DLL built from the package's own
   `BUILD.BAT` by the build kit, in an empty folder.
10. **Names.** See "Names and meanings" below.

No earlier source of this module was available; the source was written from the DLL alone.

## Results per file

All 15 files were compared whole, code and data, with the original. "Code" is the range of the
original's code segment that the file's functions occupy.

| File | Code (segment:offsets) | Code bytes | Functions | Data segment | Result |
|---|---|---|---|---|---|
| INF.C | 2:0000-20B4 | 8,372 | 18 | 13 (943 bytes) | code and data identical |
| INFTIME.C | 3:0000-1EE4 | 7,908 | 21 | 14 (73 bytes) | code and data identical |
| INFINQ.C | 4:0000-3143 | 12,611 | 27 | 15 (871 bytes) | code and data identical |
| INFRCO.C | 5:0000-1B88 | 7,048 | 32 | 16 (1,851 bytes) | code and data identical |
| INFITEM.C | 6:0000-0FC3 | 4,035 | 21 | 17 (99 bytes) | code and data identical |
| INFUTL.C | 7:0000-106A | 4,202 | 26 | 18 (402 bytes) | code and data identical |
| INFCMDS.C | 7:106A-1A8D | 2,595 | 11 | 19 (1,285 bytes) | code and data identical |
| INFATTR.C | 7:1A8D-1B20 | 147 | 4 | 20 (3 bytes) | code and data identical |
| INFOUT.C | 8:0000-0716 | 1,814 | 15 | 21 (55 bytes) | code and data identical |
| INFPLACE.C | 8:0716-08ED | 471 | 2 | none | code identical |
| INFCOMP.C | 9:0000-1D11 | 7,441 | 39 | 22 (4,312 bytes) | code and data identical |
| INFCOMB.C | 10:0000-2C29 | 11,305 | 27 | 23 (543 bytes) | code and data identical |
| INFROUS.C | 11:0000-4F3E | 20,286 | 39 | 24 (1,608 bytes) | code and data identical |
| INFDATA.C | none | 0 | 0 | 25 (1,000 bytes) | data identical |
| INFUT2.C | 12:0000-0B80 | 2,944 | 11 | 26 (179 bytes) | code and data identical |
| **Total** | | **91,179** | **293** | **13,224 bytes** | |

The rest of the DLL is not the module's: code segment 1 (0000-01A8) holds the start-up object
(`C0PHDLL`), and the DGROUP (segment 27) the start-up object's data; segment 28 is the stack. Both
are linked from the SDK and not recreated, and are equal to the original's too, as the whole-file
comparison shows.

Source size: the 15 C files have 13,598 lines (the largest, `INFROUS.C`, 2,442), the shared header
1,159 lines and the message header 629.

## What the module does

The module is a multi-player action and battle game in the manner of a MUD, set in a futuristic
complex ruled by a computer. The players move through the rooms of the complex (the room file of
the release holds 684 rooms; the module keeps the ones in use in a cache and throws out the one
unused for the longest time), pick up, carry, use and drop items (25 fixed kinds, and copies made
while the game runs), fight with guns, bombs, mines and rockets, form teams, talk, whisper, shout
and use a radio, and keep a table of high scores. Characters that the game plays itself (robots)
wander, fight, open doors and carry items. Smoke and darkness spread through the rooms as
"areas". The module has a table of 81 command words (one of them the help word), a clock that runs a
routine every 10 seconds and one every 2 seconds, a midnight clean-up, and an interface for add-on
modules (`register_inf`). Characters are kept in the Btrieve file `ELWICPLY.DAT` (131 bytes for each
character, found by name), the rooms in `ELWICRMS.DAT` (101 bytes each, found by number or by
position) and the library of signs, item descriptions, teams, areas and high scores in
`ELWICLIB.DAT` (346 bytes each, found by a key text). All the module's texts are in the message
file `ELWIC.MSG`.

## Registration, activation and demonstration code

The registration, activation and demonstration code is part of the source and is recreated as the
original has it: no check is bypassed or altered. It is described here by purpose, inputs, location
and effect; the steps themselves are in the readable C. The checks are proved by the byte-identical
rebuild: every function of this code compiles to the original's bytes. The package's activation
page, `iNfInItY-CoMpLeX-Activation-Codes.html`, makes the code with the same steps (README.md,
"Activation codes"). The codes it makes were accepted, and other codes (among them the same codes
with one letter changed) refused, by `init__inf` and the input routine's lines that use its result,
compiled from this source with Borland C++ 3.0 into a small test program: 150 codes accepted, 1,632
refused. No code was entered on a BBS; the module was not run.

| Check | Purpose | Inputs | Where | Effect |
|---|---|---|---|---|
| Activation-code check | Tells a registered copy from a demonstration copy | The sysop's activation code (the `ACTCOD` text option of `ELWIC.MSG`); the BBS's registration number (`bturno`) | `INF.C`: `init__inf` (2:0000, the start-up routine) compares the option with the code that `build_activation_code` (2:1DE7) works out for the system; it is done once, when the module starts | A code that belongs to this system sets the module's registered flag (`registered`) and shows the registered notice to the sysop; no code, or one that does not belong to the system, leaves the module in demonstration mode. The flag is set at start-up and read by the input routine only |
| Demonstration period | Limits how long a demonstration copy can be played | The registered flag; today's date; a record of the BBS's generic database that holds the day the demonstration ends | `INF.C`: `init__inf` (the record is made on the first start of a demonstration copy, with the end of a fixed period counted from that day; it keeps the days left, shown to the sysop at start-up) and `inf_input` (2:059F, the input routine) | Until the period is over, the demonstration plays as a registered copy does and shows a notice with the days left to each user who enters and leaves. When the period is over the sysop is told that the demonstration has expired, and every user who enters is told that the game has been disabled and is not let in |
| Add-on interface | (not registration) Lets another module record itself with this one | The name and number of the add-on module | `INF.C`: `register_inf` (2:1C98, exported) | Adds the add-on to the module's library file and to a table of hooks that the module calls; it takes no part in the registration check |

No other part of the game tests the registered flag: a demonstration copy has no limit on what its
users can do, only on the period. The command dispatcher tests the security keys of the BBS
(`hasmkey`, `haskey`) for some commands; that is access control and is described in the comments
of `command_dispatcher` (`INFCMDS.C`).

The module's notices contain the developer's name and contact lines. They are program data, kept
byte for byte in the C.

## Which compiler built it

Three things in the code show the release.

**Tests of functions.** Seven functions were compiled with each candidate compiler and compared
with the original.

| Compiler | Result for the 7 test functions |
|---|---|
| Borland C++ 3.0 | 7 of 7 identical |
| Borland C++ 3.1 | 4 of 7: two functions copy an initialiser into an automatic array with the destination address pushed in a different order, and one divides by 2 differently |
| Borland C++ 4.0, 4.5, 4.52 | none identical |
| Borland C++ 3.0 without `-O` | the area-record routines differ |
| Borland C++ 3.0 without `-Ob -Oe -Os -Ol -Op` | the area-record routines and the exit routine differ |
| Borland C++ 3.0 without `-K` | the direction-table routine differs (a plain `char` read must be unsigned) |
| Turbo C++ 3.0 without the global optimiser | 1 of 7 (only the direction-table routine) |
| Borland C++ 2.0, Turbo C++ 3.0 with the module's options, Turbo C++ 1.01 | not usable: the compiler refuses an option of `MAKDLL.CFG` (`-Ob` for the first two, `-h` for Turbo C++ 1.01) |

**The whole module.** The original has 10 automatic initialisers copied through the compiler's
`F_SCOPY@` helper, all with the segment of the destination pushed first, as Borland C++ 3.0 does
(3.1 pushes the address first); 20 signed divisions by 2, all in the form Borland C++ 3.0 compiles
(`mov reg,2; cwd; idiv`; 10 of them use the quotient, 10 the remainder), and none in the shift
form that Borland C++ 3.1 writes for a quotient (`cwd; sub ax,dx; sar ax,1`); and 15 accesses
through far pointers indexed by a register, in the form Borland C++ 3.0 uses. A build of the whole source with Borland
C++ 3.1 gives a different DLL of 157,333 bytes; 9 of the 14 objects that have code differ and the
other 5 (`INFUTL`, `INFCMDS`, `INFATTR`, `INFOUT`, `INFUT2`) are identical.

**The linker.** The executable header's linker version bytes are `05 0A`: TLINK 5.0 or 5.1, the
linkers of Borland C++ 3.0 and 3.1 (so the header does not tell the two apart); the link with
TLINK 5.0 and IMPLIB 1.0 reproduces the original's header and tables.

Nothing in the DLL was made by an assembler: every function is C (no mangled name, no start-up or
exit record, no assembler call form). The module does no floating-point arithmetic, so the
test that the math library gives for other 3.0 modules (the size of its conversion module) is not
available here.

## Compiler options and versions

* **Options.** All files are compiled with `MAKDLL.CFG` as it is, and there is no
  `#pragma option` in the source.
* **Compiler versions.** Only Borland C++ 3.0 reproduced every function tried and the whole DLL.
* **Linker.** TLINK 5.0 (Borland C++ 3.0) with `/Twd /s /n`.
* **Plain `char` is unsigned** (`-K`): every read of a command word's first character widens it
  with `mov ah,0`. The `cbw` sites of the code are `signed char` members and variables.
* **Source forms that the bytes require.** A few shapes are written as they are only because the
  original's code needs them. A search loop whose exit test sits at the bottom is written
  `for (i=0 ; i < 10 && tab[i].number != team ; i++) { }` (a `break` in the body gives a different
  layout); a run of refusals repeats its closing calls in every arm, which the compiler merges;
  a local that repeats a subexpression is kept in a register by the compiler only when the
  subexpression is stored in a variable first (`axis=i/2`), and a few results are tested in the
  same expression that stores them (`if ((cmd=f(..)) != NULL)`), which keeps the result in its
  register; some unreferenced routines are `STATIC` and have a prototype where an earlier function
  calls them.

## Names and meanings

* **Functions.** The DLL carries the names of 24 functions, its exports: `_INIT__INF` (the
  start-up routine; `init__inf` in the source), `_REGISTER_INF` (`register_inf`) and the 22 marker
  functions. The other 269 functions are named for what they do, from the messages they print, the
  command words that the command table matches, the item options and the texts of `ELWIC.MSG`,
  and what the code does. The routines the BBS calls through the module block keep the BBS's own
  vocabulary. Every function's description is plain English and ends with its address in the
  original ('Original address: 4:1454.'): the number before the colon is the original's code
  segment (2 to 12) and the number after it the offset in that segment. All 293 addresses are
  the entries of the functions of the original's code (each begins with a frame set-up or with
  the save and load of the data segment).
* **Record fields, variables and parameters.** They are named from what the code does with them:
  the texts that print a field with a label (the statistics screen's hits, maximum hits,
  constitution, strength, dexterity, security level, request points and score), the messages that
  name a state (the warning and the watch commands, the private room), and the item options of
  `ELWIC.MSG` (an item's kind, charge step, break chance and power). Some names correct earlier
  readings: the player field that holds the character being watched is the default target of the
  watch command, not the one being fought. The player record's fields carry their offset in the
  declaration comment; the record is 131 bytes, all of it stored in the player file.
* **What keeps a name for its offset, and why.** 12 record fields (of 118 declared members of the
  15 record layouts declared at file level, counting each group of flag bits in an anonymous structure as one) and 1
  variable. The code shows no meaning for them, and each says so in its declaration comment:
  * nine fields that no instruction touches: the player's `unk_0x31`, `unk_0x41` (two bytes) and
    `unk_0x7D` (six bytes), the room's `unk_0x1C` (two bytes), `unk_0x52` (18 bytes) and `unk_0x64`
    (always the same byte in the room file), the item's `unk_0x1D` and `unk_0x1F` (two bytes), and
    the first 83 bytes of an add-on module's block (`unk_0x00`);
  * three fields that are only written: the player's `unk_0x23` (a fourth ability rolled when a
    character is created and never read), the room's `unk_0x1A` (cleared when a room is made;
    0 in 683 of the 684 records of the room file) and the item's `unk_0x23` (five bytes, the first
    set from an item option when the item is built);
  * the variable `unused_0606` (`INFRCO.C`): a word that no code uses; it is named for that and for
    its address in the data segment.
  The 58 flag bits and bit groups (50 in the records, 8 in the flag byte `inq_flags` of
  `INFINQ.C`) are named for what the code does with them: in the game, a robot, short
  descriptions, criminal, team captain, has a private room, the shield's strength, a wall's
  strength and so on. 16 keep a name for their bit position, and each declaration comment says
  why: the exit word's bits 7-8 and 11-15 (only ever cleared, and 0 in all 4,104 exit words of the
  room file), bit 7 of the player's status flags and bits 9-15 of a robot's flags (no code reads
  or writes them), six bits of the item flags (no option or code sets them) and six bits of
  `inq_flags` (no code reads or writes them). The player's status bit 6, read earlier as the
  sysop's flag, is the ability to integrate plastic explosive (the command that tests it and its
  message say so). All parameters have a name.

## Original program defects and oddities kept as they are

The source reproduces the original's behaviour, including mistakes. The comments mark 8 places
with `(sic)`; the kinds are:

* **Dead code.** Twelve static routines that no function of the module calls (the compiler
  warns of each): a rewrite of a delayed action, a log-file writer, a printer of the room cache
  and a timing loop for the room checksum, a common test of an attack target, an ability roll
  with a bonus, two output routines (to all the rooms next door, and to the players near a room),
  a writer of item records, a terminal-information command, a copy of an item with a timer and a
  routine that hurts every player in a room except one. The 22 marker functions are exported and
  no code refers to them. A second table of checksum values in `INFRCO.C` is read by no code.
* **Unbounded copies.** The word-ending routine for action words (`prepare_word_for_ing`) writes
  two bytes past the end of the typed word and checks no buffer size. Across the module the source
  calls `strcpy` (60 times), `strcat` (16), `sprintf` (17) and the kernel's `spr` (11), as the
  original does, with no length checks of its own; the bounded `stzcpy`, `strncpy` and `strncat`
  are used once each. Everything the players type reaches these routines through the BBS's input
  buffer, so a defect here would be a risk to the BBS; none is exercised by this package.
* **Wrong values and tests kept.** A comma is missing in the table of rank names, so the last
  two names run together as one text; the library cache compares the second and third key with the
  record in the buffer instead of the cached one; the locate command for a player in another room
  leaves the "s" argument of the south, west and down lines over from the north, east and up
  lines; the search for a room in the room file has no end test of its own; a test in the
  say-and-yell command is made twice; a variable of the ability command is assigned and never read.

## Limits and open questions

* **File names.** The module's own file names are not in the DLL. Eleven names come from the
  exported marker functions (`INFTIME`, `INFINQ` and so on); `INF` follows the two other exports,
  and `INFITEM`, `INFPLACE`, `INFDATA` and the header `INF.H` are our names. The markers' own
  purpose is not known: nothing in the DLL refers to them.
* **Where variables were declared.** Where in the original source the variables of a file were
  declared (inside the functions or at file level) the bytes cannot tell, except where a function
  static or a hidden initialiser copy fixes the layout; the source puts them where the layout
  requires.
* **Version.** The label 6.04 is the version in the DLL's notices and in the module's
  documentation.
* **Meanings.** The 12 fields and the one variable above keep their offset names. The function
  names, and the field and variable names, are our reading of the code. The types in `INF.H` are
  what the code shows (sizes, signs, pointers) and may differ from the author's where the code
  does not tell.
* **Source shapes.** Where several source forms give the same bytes, one was chosen. The author's
  own form is not known.
* **Headers.** The 6.x kit's own headers were not available. The Worldgroup 2 SDK headers
  reproduce every function, so any difference between the two sets does not touch this module's
  code.
* **Message header.** `ELWIC.H` comes from the Worldgroup 2 SDK's message compiler, not from the
  original distribution (which has none); the numbers it gives are the ones the code uses.
* **Program text.** The module's strings are kept byte for byte, among them the developer's
  notices and contact lines and the texts of the help and the game.
* **Other build.** This package covers the DOS build for Major BBS 6.x only.
* **Run-time testing.** The built DLL was compared with the original byte by byte; it has not been
  run on a live Major BBS, and no activation code was entered on one; the codes of the activation
  page were tried only in the test program described under "Registration, activation and
  demonstration code".
