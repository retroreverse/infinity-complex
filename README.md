<pre>
                         _ _   __________      ________  __
                        (_) | / / __/  _/___  /  _/ /\ \/ /
                       / /  |/ / /_ / // __ \ / // __/\  /
                      / / /|  / __// // / / // // /_  / /
                     /_/_/ |_/_/ /___/_/ /_/___/\__/ /_/
                           ____            ____  ________
                     _____/ __ \____ ___  / __ \/ / ____/  __
                    / ___/ / / / __ `__ \/ /_/ / / __/ | |/_/
                   / /__/ /_/ / / / / / / ____/ / /____>  <
                   \___/\____/_/ /_/ /_/_/   /_/_____/_/|_|

                                 Version 6.1.0
                   By: Steve Neal, Parallax Development Corp.
                    Copyright (C) 2026 Elwynor Technologies
</pre>

## WHAT IS INFINITY COMPLEX?

 A multi-player role playing and text adventure game, set in a futuristic
 complex run by a computer called MASTER CONTROL. MASTER CONTROL is a little
 in need of some routine maintenance. There is no fixed ending: the game keeps
 evolving until the SysOp resets it. The object is to survive and prosper.

## FEATURES

 - A map of 684 rooms, which players can change as they play
 - Weapons, grenades, jetpacks and other items
 - Commies to fight and helpful characters to meet
 - Teams, high scores and player owned rooms
 - A player's manual and in-game help

## COMMANDS

 Type "?" in the game for help. The player's manual, PLXIHLP.DOC, describes
 all of the commands.

## CONFIGURATION

 Infinity Complex has one MSG file, PLXINF.MSG. Level 3 sets the keys needed
 to play, to talk and to use more than the basic commands. Level 4 has options
 such as team size, whether guests are allowed, the highest room number used
 for teleports, and the names and descriptions of the commies. Level 6 has the
 bulk of the game text.

## INSTALLATION

 Unzip the archive for your platform into your BBS server directory, add
 Infinity Complex to your menu, configure PLXINF.MSG to your liking, and start
 the BBS.

 The game is kept in PLXIRMS.DAT (the rooms), PLXILIB.DAT (signs, help topics
 and game state) and PLXIPLY.DAT (the players, empty in the archive). If you
 already run the game, do not overwrite your own data files.

## GAME HISTORY

 Infinity Complex is one of the classic games for The Major BBS, first sold
 for version 5.x (and possibly even 4.x). It was written by Steve Neal and
 sold under the Parallax TPD. It was expensive for the day - a license cost
 a whopping $400, unheard of in 1988! But it was worth it as players would
 spend hours of paid online time in the game. For whatever version, despite
 the continued popularity, the last version of the game was compiled and
 distributed for Major BBS 6.25.

 Elwynor Technologies purchased this module in 2005. It was ported to
 Worldgroup 3.2 in 2021 and to The Major BBS 10 in 2023. Version 6.1.0 (2026)
 fixes a number of long-standing bugs and adds a Worldgroup 2 release.

## LICENSE

 This project is licensed under the AGPL v3. Please see the LICENSE file for
 more details.

## CONTRIBUTING

 We welcome contributions from the community. By contributing, you agree to the
 terms outlined in the CONTRIBUTING file.

## COMPILATION

 For Worldgroup 3.2, compile with Borland C/C++ 5.0 and the Worldgroup 3.2
 development kit: "make -f PLXINF.MAK". For Major BBS v10, import this project
 folder in the isv/ subtree of Visual Studio 2026 and build for release. For
 Worldgroup 2 (DOS), compile with Borland C/C++ 4.52: "mkv2p PLXINF".

## PACKING UP

 The Dist folder holds the items packaged in PLXINF-V10.ZIP, PLXINF-WG32.ZIP
 and PLXINF-WG2.ZIP. The WG2 archive takes its data files from DOSDAT and also
 includes GALV3.DLL.

---

## RetroReverse Fork Notes & Changes

# iNfInItY CoMpLeX (`ELWIC.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | iNfInItY CoMpLeX |
| **DLL / Binary ID(s)** | `ELWIC.DLL` |
| **Version(s)** | 6.04 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | No |
| **DOS Byte-Exact** | Whole-DLL Exact |
| **NT Byte-Exact** | N/A |
| **Humanization** | Full |
| **Source Unification** | `main` based directly on official [`elwynor/plxinf`](https://github.com/elwynor/plxinf) (`src/`); byte-exact reconstruction preserved on branch `byte-exact` (tag `byte-exact-6.04`) |
| **Support Utilities** | None |

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Historical Bugs & DOS/NT Notes

> Original quirks are preserved on the `byte-exact` tag; all applied fixes are listed under **Release Notes** below.

- **DOS vs. NT Audit Notes:**
  - **Elwynor v6.1.0 (`elwynor/plxinf`) fixes saved in `patches/`:** Renamed tag `ELWIC`→`PLXINF`; V10 read-only string literal fixes for `btuxmt()`/`btuxmn()` & DFA keys; null guard in `plxitim.c:303`; signed cast in `plxiinq.c:1117`.
  - **Still-present original Steve Neal bugs:** `plxicmp.c:630` (`if (entry.seclevel < 60) /* BUG SJN BAD */`), `plxitim.c:43` (`SHORT singing=0 /* BUG SJN */`), and `plxitim.c:303` `break` caveat.
- **Upstream GitHub Release:** `main` is based directly on [`elwynor/plxinf`](https://github.com/elwynor/plxinf) with its official license preserved; byte-exact baseline is on branch `byte-exact` (tag `byte-exact-6.04`), and the diff is saved in `patches/elwynor-plxinf.diff`.
- **Preserved original bugs / `(sic)` quirks:**
  - `INFATTR.C`: /* Rolls the dice against a chance made of the player's dexterity and a bonus. Returns 1 when the roll is below the chance. Nothing calls th
  - `INFCMDS.C`: /* Turns the word the player typed (word number i) into the stem that the text "%s is %sing" needs: a final "e" is dropped ("dance" becomes 
  - `INFCMDS.C`: /* Nothing calls this routine (sic). It is the common test of an attack against another player, from a command routine whose typed word numb
  - `INFCOMP.C`: /* Reads a library record through the cache of the ten most recently used records (library_cache, oldest first). keynum 0 looks for the key 
  - `INFDATA.C`: /* The rank names. The last literal runs on into the next one, a comma missing in the original; the text is kept as it was. (sic) */
  - `INFINQ.C`: /* the person is here: whisper where the room goal_room is (x, y and z of the rooms, room +0x02, +0x04, +0x06); the "s" argument of the line
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Result:*
    - Program text.** The module's strings are kept byte for byte, among them the developer's
    - Other build.** This package covers the DOS build for Major BBS 6.x only.
    - Run-time testing.** The built DLL was compared with the original byte by byte; it has not been

## Upstream Fork & Byte-Exact Derivation Notes

- **GitHub Fork Base:** `master` descends directly from `upstream/master` (`elwynor/plxinf` v6.1.0, AGPL-3.0).
- **Upstream Correspondence:** `elwynor/plxinf` is Steve Neal's original 15-unit Parallax source (`PLXINF.MAK` matches the exact 15-unit link order of `ELWIC.DLL` 6.04), updated by Rick Hadsall (2021–2026) for WG3.2/V10 and renamed `ELWIC` -> `PLXINF` (v6.1.0).
- **Byte-Exact Branch (`byte-exact` / tag `byte-exact-6.04`):** Branched directly from `upstream/master` for clean GitHub fork compatibility; holds the verified byte-exact `ELWIC.DLL` 6.04 (BC++ 3.0/3.1) build.

## Release Notes (Patched / Dual-Platform)

See [`RELEASE_NOTES.md`](./RELEASE_NOTES.md) for the full sysop changelog, bug fixes, and DOS/NT design choices.
- **New Worldgroup 3.x NT Port:** Added Worldgroup 3.x NT build (`PLXINF.DLL`, 98,304 B) from official `elwynor/plxinf` v6.1.0 (AGPL-3.0); original 6.04 DOS byte-exact preserved on `byte-exact` branch.
