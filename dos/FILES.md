# Source files

One entry per file, in the order the files are linked (the order of the code segments in
ELWIC.DLL). The text is the description from each file's box comment.

## INF.C

iNfInItY CoMpLeX 6.04, the main file of the module: the start-up routine, which opens the message file and the player, room and library files and registers the module, the module's input routine (the state machine that runs while a user is in the game), the routines for status input, hang-up, midnight clean-up, account deletion and shut-down, the reading of the module's options, the hook table for add-on modules, and the registration and demo-period code.

## INFTIME.C

The clock of the game.  A routine started every 10 seconds (and one started every 2 seconds) looks after the characters the game plays itself, wounded and dead characters, the chatter of the game's robots, and the timed items: sparks, jetpacks that run out of fuel and smoke bombs that explode.  The object keeps the table of timed events and the table of timer slots that these use. The two markers startinftime and endinftime open and close the code of this object and do nothing.

## INFINQ.C

iNfInItY CoMpLeX 6.04: the characters the game plays itself.  The file keeps the lists of first names and nicknames from which such a character is named, a table of item numbers it chooses from, the counters of the routine that moves it from room to room, and the log file "elwic.log".

## INFRCO.C

iNfInItY CoMpLeX 6.04: the room cache.  The module keeps the rooms it has read from the room file in memory, up to a fixed number at a time, and throws out the room that has not been used for the longest time when a new one has to be read.  The file also holds the checksum of a room record and a table of 30 area effects (smoke, dark).

## INFITEM.C

The items of the game: the item table (40-byte records, the first 25 are the fixed ones, the rest are copies made while the game runs), the places where items are carried (the six slots of a player's list) and lie (the six places of a room), and the commands that move them: ready a carried item, get (take, grab) an item from the room and drop one or all.

## INFUTL.C

Utility routines of the game: the commands that show what a player carries (inv, inventory), open a door (open) and close a door (close), the routine that turns a typed word into a direction number, and small tests of a room and of the exits of a room. The object has no variables of its own. The two markers startinfutl and endinfutl open and close the code of this object and do nothing.

## INFCMDS.C

iNfInItY CoMpLeX 6.04: the command dispatcher.  The word the player types is looked up in a sorted table of commands (a binary search), the player's state decides whether the command may run now, and the command's routine is called.  The file also holds the "help" and "restart" commands, and two small routines that put "a" or "an" in front of a name and that capitalise a name.

## INFATTR.C

Chance tests on a player's abilities.  The object holds two small routines that each roll a random number against a chance worked out from ability bytes, plus the two markers that open and close its code.  Nothing in the module calls the first test; the second is called by the combat routines (INFCOMB).

## INFOUT.C

Output to groups of players.  The game builds a message in the kernel's output buffer with prf() and then calls one of the routines here, which queues that buffer on the channel of every player who should see it (players standing in one room, players within a range of distance, players who are close to a room, or players of one team) and finally throws the buffer away.  Only players whose "in the game" status flag is set take part.  Another status flag is a "has already been told" mark that two of the routines set and one clears, so that a player who qualifies several times in a pass is told only once. The two markers startinfout and endinfout open and close the code of this object and do nothing.

## INFPLACE.C

Two routines that pick a room of the game at random and mark it or put something in it.  The first picks a random room that qualifies (it has no room kind set and the first field of its sixth exit word is not zero; room number 1 is never taken), notes it in the list of fixed things of the room and flags the rooms that lie in its column from its z level to level 0 with bit 0x1000 of the flag word.  The second reads a random record from the room file, with the same tests, and puts item number 21 into the first empty place among the six item places of the room; it hands back the room, or the current player's room when it found no place.  The first is called once, by the game's start-up; the second by the robot routines (INFINQ).

## INFCOMP.C

iNfInItY CoMpLeX 6.04: the library.  Everything the game keeps in its own Btrieve file ELWICLIB.DAT is read and written here: the signs and the descriptions of items, the teams and the lists of areas.  The file holds one record layout for all of them, kept in one buffer; a record is found by its key text (" SIGNn", " NAMEn", " TEAMn", " AREAn").  The file also builds the lists of scores.

## INFCOMB.C

iNfInItY CoMpLeX 6.04: combat.  The routines here hurt a player and work out what a kill is worth, fire a weapon (the aim, shoot and zap commands), set off and defuse bombs, watch, kick and punch, attack, and blow up rooms and exits.  The object keeps one 30-byte buffer in which a kill remembers the name of the player who made it. The two markers startinfcomb and endinfcomb open and close the code of this object and do nothing.

## INFROUS.C

iNfInItY CoMpLeX 6.04: the command routines.  This object holds the routines the command table (INFCMDS) calls for the commands that look at the surroundings and talk: examine and look (describe the room, a sign or a player, or look through an exit), say, shout and yell, and whisper; and the commands for the team, the radio, the rocket, paint and the rest.  The object keeps one text buffer in which a command line is put together. The two markers startinfrous and endinfrous open and close the code of this object and do nothing.

## INFDATA.C

iNfInItY CoMpLeX 6.04: the variables the other objects share.  The file holds the direction names, the pronouns, the formats of a list of names, the rank names and a few other texts, followed by the counters and record buffers the game keeps for the players and the room being worked on.  There is no code in this file.

## INFUT2.C

Movement.  This object holds the commands that move a player from room to room and the falling that follows when there is no floor. The command routine for "go", "move" and the direction words picks the exit, tells the two rooms, and the exit test decides whether the way is open.  A player who steps onto a place with an opening below falls, room after room, to the first room that has a floor; the players in the rooms passed hear it, and a player at the bottom may be landed on.  An item that is dropped into such a room falls the same way and may break.  Two small routines give the distance between two rooms and the words that describe the direction from one room to another. The two markers startinfut2 and endinfut2 open and close the code of this object and do nothing.

## INF.H

iNfInItY CoMpLeX 6.04, a game module for The Major BBS 6.x.  The module is built from fifteen source objects, named after the start and end markers they export: INF (the start-up, the module block, the input routine, the options, the registration and demo code), INFTIME, INFINQ, INFRCO, INFITEM, INFUTL, INFCMDS (the command table), INFATTR, INFOUT, INFPLACE, INFCOMP, INFCOMB, INFROUS, INFDATA (the shared variables, data only) and INFUT2.  This header holds what they share: the record layouts, the variables that more than one object uses and the prototypes of every function that is called from another object. The names say what each thing is or does, from what the code does. The prototypes take their argument counts from the code (the callers' clean-up and the callee's use of its arguments).  The few record fields that still carry an unk_ name (their offset) are ones that no function reads, or that are only written; their comments say what is known. The 24 exported functions are declared EXPORT, in the order the compiler must see them: register_inf before init__inf, and in each object the start marker before the end marker. Include order for the C files: "gcomm.h", "majorbbs.h", "inf.h", "elwic.h".  The object that owns a group of variables defines INF_OWNER, INFTIME_OWNER, INFRCO_OWNER ... before this include and defines those variables itself.

## ELWIC.H

Message and option numbers for ELWIC.MSG, written by the Worldgroup 2 SDK's message compiler (WGSMSX) from the module's message file. The module's own distribution does not include this header. Regenerate it only when the layout of ELWIC.MSG changes (README.md).

## ELWIC.DEF

Module definition: the DLL name (`ELWIC`), `PROTMODE` and the description (the DLL's file name). The file lists no exports: the module's 24 exports come from the objects themselves, whose functions carry the SDK's `EXPORT` keyword (the start-up routine `init__inf`, the add-on interface `register_inf` and the start and end marker of each of 11 objects). Keep the file as it is.

## MAKDLL.CFG

The compiler options the module was built with (Borland C++ 3.0): `-2 -P-c -d -mh! -h -Tt -K -c`, the defines `-DTSC_C -DPHARLAP`, the optimiser switches `-O -Ob -Oe -Os -Ol -Op` (`-O` is given twice), `-k-`, the warning switches (`-w...`) and `-g255`. `BUILD.BAT` passes it to `BCC` as a response file. Do not change the optimiser or code-generation switches if you want to keep the original's code.

## MAJORBBS.DEF, GALMSG.DEF, GALGSBL.DEF

The functions the module may call in the BBS kernel (`MAJORBBS`, 994 exports) and its two companion libraries (`GALMSG`, 64 exports, and `GALGSBL`, 100 exports), each with its ordinal. `BUILD.BAT` turns each file into an import library (`GALIMP.LIB`, `MSGIMP.LIB`, `GSBLIMP.LIB`) with Borland's `IMPLIB`; the linker takes the module's import table from them. They are not part of the finished DLL, and the BBS itself is not needed to build.

## BUILD.BAT, BUILD.LNK

The build: `BUILD.BAT` compiles the 15 C files with `MAKDLL.CFG`, makes the three import libraries and links; `BUILD.LNK` lists the start-up object `C0PHDLL`, the 15 objects in the order of the original's code segments, the map file, and the libraries `PHAPI`, `GALIMP`, `MSGIMP` and `GSBLIMP`. The SDK's `XLTENV` expands the `%PHARLAP%` in it. See README.md.
