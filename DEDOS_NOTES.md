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

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

- **Obsidian DOS vs. NT Audit Findings (P0/P1/P2):**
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
