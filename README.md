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
| **Source Unification** | DOS-only (byte-exact) |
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

