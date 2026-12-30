/***************************************************************************
 *                                                                         *
 *   INF.H                                                                 *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04, a game module for The Major BBS 6.x.  The      *
 *   module is built from fifteen source objects, named after the start    *
 *   and end markers they export: INF (the start-up, the module block,     *
 *   the input routine, the options, the registration and demo code),      *
 *   INFTIME, INFINQ, INFRCO, INFITEM, INFUTL, INFCMDS (the command        *
 *   table), INFATTR, INFOUT, INFPLACE, INFCOMP, INFCOMB, INFROUS,         *
 *   INFDATA (the shared variables, data only) and INFUT2.  This header    *
 *   holds what they share: the record layouts, the variables that more    *
 *   than one object uses and the prototypes of every function that is     *
 *   called from another object.                                           *
 *                                                                         *
 *   The names say what each thing is or does, from what the code does.    *
 *   The prototypes take their argument counts from the code (the callers' *
 *   clean-up and the callee's use of its arguments).  The few record      *
 *   fields that still carry an unk_ name (their offset) are ones that no  *
 *   function reads, or that are only written; their comments say what is  *
 *   known.                                                                *
 *                                                                         *
 *   The 24 exported functions are declared EXPORT, in the order the       *
 *   compiler must see them: register_inf before init__inf, and in each    *
 *   object the start marker before the end marker.                        *
 *                                                                         *
 *   Include order for the C files: "gcomm.h", "majorbbs.h", "inf.h",      *
 *   "elwic.h".  The object that owns a group of variables defines         *
 *   INF_OWNER, INFTIME_OWNER, INFRCO_OWNER ... before this include and    *
 *   defines those variables itself.                                       *
 *                                                                         *
 ***************************************************************************/

#ifndef INF_H
#define INF_H

/*--- records --------------------------------------------------------------*/

/*
One exit word of a room, 16 bits from bit 0: fields of 3, 1, 1, 2, 2, 1, 1
and 5 bits, all unsigned (9:13AB-13C8). The first field is the strength of
the wall or door: 0 for open space, 1 to 6 for a wall or door, 7 for "no
exit" (exit_is_passable, 12:0210; exit_takes_blast, 10:226C). The 2-bit
field at bit 5 is the kind of opening: 0 none, 1 a door, 2 a window or
skylight, 3 a hole (read with "shr 5; and 3" at 11:23C9). An exit opened
by a blast or by open_room_exit (10:2540-2696) has strength 3, kind 3 and
bit 9 set. Bits 7-8 and 11-15 are never set by any code, and are 0 in all
4104 exit words (six exits in each of the 684 room records of the release).
*/
struct exitbits {        /* exit word, 2                      */
  unsigned strength : 3; /* bits 0-2: strength of the wall or */
                         /*   door, 0 open space, 7 no exit;  */
                         /*   a blast takes 1 off and sets    */
                         /*   damaged, a repair puts it back  */
  unsigned damaged : 1;  /* bit 3: a damaged wall (look)      */
  unsigned stuck : 1;    /* bit 4: a stuck door (ITSTUCK)     */
  unsigned opening : 2;  /* bits 5-6: 0 none, 1 door, 2       */
                         /*   window or skylight, 3 hole      */
  unsigned b7_8 : 2;     /* bits 7-8: never used, see above   */
  unsigned is_open : 1;  /* bit 9: the door is open; set also */
                         /*   for an exit opened by a blast   */
  unsigned locked : 1;   /* bit 10: a locked door (DOORLOCK)  */
  unsigned b11_15 : 5;   /* bits 11-15: never used, see above */
};

struct player; /* defined below: a room points at players */

/*
The room record: 0x65 bytes, opnbtv(.., 0x65) at 2:0257 (elwicrms.dat); key
0 is the number (+0), key 1 the position x, y, z (+2, +4, +6, 6 bytes). The
rooms live in a cache (INFRCO 16:060E, count 16:060C) and a player points at
the room it stands in (struct player, +0x32). One buffer is room_buf.
Every file record ends in the byte 0x99 (+0x64, all 684 records of the
release).
*/
struct room {                  /* room record, 101 */
  int number;                  /* +0x00  the room number, key 0 */
                               /*   (elwicrms.dat) */
  int x;                       /* +0x02  x, the first of the three */
                               /*   key-1 words */
  int y;                       /* +0x04  y */
  int z;                       /* +0x06  z */
  int area[2];                 /* +0x08  two area numbers the room */
                               /*   belongs to, 0 for none; the second */
                               /*   is zero in 668 of the 684 file */
                               /*   records; area_effects and the smoke */
                               /*   code compare both (INFOUT 8:04D5, */
                               /*   INFTIME) */
  char wall_style;             /* +0x0C  0 or 1: picks the wording of */
                               /*   the walls (wall_names: Eternalloy */
                               /*   walls, Force fields) and of the */
                               /*   floor text (floor_texts), */
                               /*   describe_room_to_player */
                               /*   INFROUS.C:162, 207 */
  char fixtures[6];            /* +0x0D  up to six fixed things in the */
                               /*   room, each an index into */
                               /*   fixture_names, a list ended by a 0 */
                               /*   byte; 8:0716 searches it for the */
                               /*   first 0 or 10 and stores 10 there */
  char kind;                   /* +0x13  the room kind, an index into */
                               /*   room_type_names (25 bytes each); */
                               /*   0x1A is a private room and 0x1B a */
                               /*   team room (set by request lock and */
                               /*   claim, 2:1971-19A0); the usual file */
                               /*   value is 0x0D */
  struct player* first_player; /* +0x14  far pointer, never saved: the */
                               /*   first player standing here, the */
                               /*   list is linked through the */
                               /*   players' +0x28 (4:2258-22D0, */
                               /*   8:061D); NULL ends it */
  int flag_bits;               /* +0x18  flag bits: 1 and 0x1000, */
                               /*   0x4000 (described this round), */
                               /*   0x8000 (smoke told); set by */
                               /*   refresh_area_flags, */
                               /*   show_people_in_sight */
  int unk_0x1A;                /* +0x1A  a word that create_room_at */
                               /*   clears and no code reads; 0 in 683 */
                               /*   of the 684 file records */
  char unk_0x1C[2];            /* +0x1C  two bytes that no code reads; */
                               /*   the word is 4 in 410 file records */
                               /*   and 0 in 273 */
  int link[6];                 /* +0x1E  the six links: the number of */
                               /*   the room reached by each exit, 0 */
                               /*   for none (10:2540) */
  struct exitbits exits[6];    /* +0x2A  the six exit words, one per */
                               /*   link */
  int items[6];                /* +0x36  six item numbers lying in the */
                               /*   room, 0 for an empty place (the */
                               /*   first free one, 6:001D; 10:2B8F */
                               /*   goes through them) */
  int charges[6];              /* +0x42  six words, one for each item */
                               /*   place, as the player's charges: */
                               /*   the smoke count of a smoke bomb */
                               /*   (ten_second_game_tick counts it */
                               /*   down), the action number of a */
                               /*   timed item, the charge of a thrown */
                               /*   item; the file holds other bytes */
                               /*   there, which the game overwrites */
                               /*   when an item is put down */
  int owner;                   /* +0x4E  the owner of a claimed room: */
                               /*   the char_id of the player (kind */
                               /*   0x1A) or the team number (kind */
                               /*   0x1B), set by request lock and */
                               /*   claim; never stored in the file */
  int claimer_id;              /* +0x50  the char_id of the character */
                               /*   who claimed the room (request claim */
                               /*   and lock, INFROUS.C:1237); never */
                               /*   stored in the file */
  char unk_0x52[18];           /* +0x52  18 bytes that no code reads; */
                               /*   all 0 in 683 of the 684 file */
                               /*   records */
  char unk_0x64;               /* +0x64  always 0x99 in the file (no */
                               /*   code writes it: the record is made */
                               /*   by the editor or the file load) */
};

/*
The player record: 0x83 bytes, opnbtv("elwicply.dat",0x83) at 2:0228; key 0
is the name (30 bytes at +0), key 1 a word at +30. One lives in the array
behind player_array (nterms + 21 of them), the current one behind
cur_player, a second behind other_player, and a file buffer is
plr_buf. The layout is from the 1,117 sites of cur_player and the
other player pointers, the creation routine 2:13F2-1747 and the sysop
routine 2:175E-19F0.
Plain char is unsigned (-K): the bytes below are read with "mov ah,0".
*/
struct player {                 /* player record, 131 */
  char char_name[30];           /* +0x00  the name, key 0 (strcpy at */
                                /*   2:14D1, pushed as a string) */
  int char_id;                  /* +0x1E  key 1: the character number */
                                /*   taken from the counter 13:0002 when */
                                /*   the record is made (2:153B); a team */
                                /*   is named by the number of its */
                                /*   captain; compared between records */
  char strength;                /* +0x20  Str, strength: the sum of */
                                /*   three d6, at least 7 (2:1567); the */
                                /*   damage of a kick, stun_player */
                                /*   (STATSTRN) */
  char dexterity;               /* +0x21  Dex, dexterity: three d6, at */
                                /*   least 7 (2:158C); the chance to hit */
                                /*   and to be hit */
                                /*   (contest_roll_outcome) */
  char constitution;            /* +0x22  Con, constitution: three d6, */
                                /*   at least 7 (2:15D6); a hit stuns */
                                /*   only above it, and a stun wears off */
                                /*   by it each tick */
  char unk_0x23;                /* +0x23  a fourth ability, three d6 */
                                /*   (2:15B1); only set at creation, no */
                                /*   code reads it, so it keeps its */
                                /*   name */
  int max_hits;                 /* +0x24  Max Hits: 65 less the sum of */
                                /*   strength, dexterity and */
                                /*   constitution, at least 25 */
                                /*   (2:1611); copied to hits at */
                                /*   creation */
  int hits;                     /* +0x26  Hits, the health: a copy of */
                                /*   max_hits made at creation (2:16C9); */
                                /*   the command dispatcher refuses to */
                                /*   run a command at 0 or less and */
                                /*   prints DEADFOLK (7:1170) */
  struct player* next_in_room;  /* +0x28  far pointer to the next */
                                /*   player standing in the room, NULL */
                                /*   at the end; the list begins at the */
                                /*   room's +0x14 */
  struct {                      /* +0x2C  the status flags, two bytes */
                                /*   (+0x2C and +0x2D) the code reaches */
                                /*   as bytes; bit 7 is never used */
    unsigned in_game : 1;       /* bit 0: in the game; the output */
                                /*   broadcasts of INFOUT go only to */
                                /*   such players */
    unsigned robot : 1;         /* bit 1: a robot (the character plays */
                                /*   itself); the dispatcher then skips */
                                /*   the HASMKEY tests of access bits */
                                /*   0x22 and 8 (7:1233-12F7) */
    unsigned brief : 1;         /* bit 2: short descriptions on */
                                /*   (STATSTRN, LENGDESC) */
    unsigned sex : 2;           /* bits 3-4: the pronoun, an index into */
                                /*   pronoun_words: 0 his (an M */
                                /*   account), 1 her, 2 its (the odd */
                                /*   character) */
    unsigned told : 1;          /* bit 5: told in this round (INFOUT) */
    unsigned integ_plastic : 1; /* bit 6: holds the integrate plastic */
                                /*   explosive ability (INTEGP); the */
                                /*   sysop routine 2:175E sets it with */
                                /*   the abilities */
    unsigned b7 : 1;            /* bit 7: no code reads or writes it */
    unsigned criminal : 1;      /* bit 8: criminal, killed a member of */
                                /*   the own team (TRAITOR, CRIMINAL) */
    unsigned captain : 1;       /* bit 9: captain of the team */
    unsigned loiter : 2;        /* bits 10-11: loiter count, 0 to 3 */
                                /*   (NOLOITER) */
    unsigned gang : 1;          /* bit 12: a robot of the gang */
    unsigned claim : 2;         /* bits 13-14: 1 when the character has */
                                /*   claimed a private room, else 0 */
    unsigned new_char : 1;      /* bit 15: new character under */
                                /*   protection, set at creation */
  } status;
  int desc_msg;                /* +0x2E  the number of the message that */
                               /*   describes the character to someone */
                               /*   who looks at it: 107 (MDES00) or */
                               /*   108 (FDES00) for a person, 34 and */
                               /*   up, 109 or 110 for a robot */
                               /*   (INF.C:734, INFINQ.C:1038) */
  signed char goal_distance;   /* +0x30  robot: the distance in rooms */
                               /*   from the goal room to the room it */
                               /*   is sent to (set_robot_goal_room); a */
                               /*   signed byte, 0 for a person */
  char unk_0x31;               /* +0x31  a byte that no code reads or */
                               /*   writes */
  struct room* room;           /* +0x32  the room the character stands */
                               /*   in (175 sites do les bx,[+0x32] and */
                               /*   read the room); set at creation */
                               /*   from the room routine 5:008E */
  int stun;                    /* +0x36  Stun: while it is not 0 a */
                               /*   command with access bit 4 is */
                               /*   refused with STUNNED */
                               /*   (7:11ED); raised by stun_player and */
                               /*   hurt_player, lowered by */
                               /*   constitution each tick */
  char protect_ticks;          /* +0x38  ticks of protection left for a */
                               /*   new character (status.new_char): */
                               /*   6 at creation (2:16F4), counted */
                               /*   down by ten_second_game_tick */
  int ready_item;              /* +0x39  the item number the ready */
                               /*   command swaps into the hand (slot */
                               /*   0); get_command sets it when it is */
                               /*   0 */
  int chan;                    /* +0x3B  the channel (usrnum), stored */
                               /*   at creation (2:16BB); negative */
                               /*   for a robot, -(slot+1); 132 callers */
                               /*   pass its low byte to the output */
                               /*   routine 4:162C, which takes a char */
  int robot_state;             /* +0x3D  robot: the state of its state */
                               /*   machine (robot_turn, */
                               /*   INFINQ.C:190-235), -1 idle, 0 */
                               /*   wandering, 1 after a target ... 15; */
                               /*   unused for people */
  int robot_next;              /* +0x3F  robot: what to do next, or the */
                               /*   state to go to after a walk (state */
                               /*   6) and the way to act on a target */
                               /*   (state 1) */
  char unk_0x41[2];            /* +0x41  two bytes that no code reads */
                               /*   or writes */
  int items[6];                /* +0x43  the six item numbers carried, */
                               /*   slot 0 is the hand; 6:0000 turns */
                               /*   one into its item record; cleared */
                               /*   with setmem(.., 12, 0) at creation; */
                               /*   moved with the record */
  int charges[6];              /* +0x4F  six words, one per item slot, */
                               /*   the same index as items: a gun's */
                               /*   charge, a jetpack's or glue's */
                               /*   action number, a bomb's timer; */
                               /*   tested greater than 0 (4:12B6); */
                               /*   passed on with the record */
  char sec_level;              /* +0x5B  Security Level (the rank): 0 */
                               /*   at creation (2:16AC), an index into */
                               /*   rank_names below 5; raised when the */
                               /*   score passes 10000 */
                               /*   (add_player_experience) */
  unsigned request_points;     /* +0x5C  Request Points, an unsigned */
                               /*   word: earned from the score (a */
                               /*   fifth of it), spent by the request */
                               /*   command; at most 64000 */
  char attacks;                /* +0x5E  attacks made since the last */
                               /*   tick, counted up by */
                               /*   check_attack_target; above 11 the */
                               /*   ten-second tick costs an item slot */
                               /*   (item_explodes); reset each tick */
  int team;                    /* +0x5F  the team: the char_id of the */
                               /*   captain, or 0 for none */
                               /*   (get_team_name names it, " None" */
                               /*   for none); a negative number is an */
                               /*   offer to join that team (RECRSTRN); */
                               /*   send_to_team (8:0688) sends to */
                               /*   everyone with the same value */
  int score;                   /* +0x61  Score (STATSTRN): points since */
                               /*   the last security level; a robot */
                               /*   uses it as its turn counter */
  int repeat_deaths;           /* +0x63  how often the character was */
                               /*   killed again by an attacker already */
                               /*   remembered in last_killers */
                               /*   (hurt_player), 0 at 2:1772, at most */
                               /*   100; above 100 the death sends */
                               /*   robots after the character */
                               /*   (ten_second_game_tick) */
  struct player* watching;     /* +0x65  the character being watched */
                               /*   (the watch command, STATSTRN */
                               /*   "Watching"); the shoot command and */
                               /*   the robots use it as their target; */
                               /*   NULL for nobody; re-pointed when a */
                               /*   record moves */
  struct {                     /* +0x69  the abilities held, as flags */
                               /*   (ABSTRING): ability, shield (4-bit */
                               /*   field at bit 6), telerupt and its */
                               /*   on/off, paint, warn, integrate */
                               /*   ammo, bomb and rocket, locate, */
                               /*   direct, announce, radar; the sysop */
                               /*   routine 2:175E sets them all */
                               /*   (2:179F-1868) */
    unsigned announce : 1;     /* bit 0: may use the announce command */
    unsigned warn : 1;         /* bit 1: may use the warn command */
    unsigned direct : 1;       /* bit 2: may use the direct command */
    unsigned radar : 1;        /* bit 3: may use the radar command */
    unsigned announced : 1;    /* bit 4: has announced; cleared on */
                               /*   every seventh tick, so once in */
                               /*   seven ticks */
    unsigned locate : 1;       /* bit 5: may use the locate command */
    unsigned shield : 4;       /* bits 6-9: the shield level, 0 to 15; */
                               /*   the armour taken off every damage */
    unsigned integ_bomb : 1;   /* bit 10: may integrate a bomb */
    unsigned integ_rocket : 1; /* bit 11: may integrate a rocket rifle */
    unsigned integ_ammo : 1;   /* bit 12: may integrate rocket ammo */
    unsigned paint : 1;        /* bit 13: may use the paint command */
    unsigned telerupt : 1;     /* bit 14: has telerupt (the */
                               /*   telerupt command) */
    unsigned telerupt_on : 1;  /* bit 15: telerupt is switched on; */
                               /*   both let teleport_player_out */
                               /*   choose the exit */
  } abilities;
  char ability_count;           /* +0x6B  ABILITY # of the stat screen: */
                                /*   how many abilities are switched on; */
                                /*   below sec_level it may be raised */
                                /*   (ability_command) */
  int warn_id;                  /* +0x6C  the char_id of the character */
                                /*   to be warned about (the warn */
                                /*   command, ten_second_game_tick); a */
                                /*   robot keeps its goal room number */
                                /*   here */
  char warn_range;              /* +0x6E  the number of rooms within */
                                /*   which the warned-about character */
                                /*   triggers a warning (WARNPLYR, */
                                /*   OKWARN) */
  int priv_x;                   /* +0x6F  x of the private room (request */
                                /*   claim and lock), shown as a */
                                /*   distance by stat; a robot keeps its */
                                /*   goal position here */
  int priv_y;                   /* +0x71  y of the private room, from */
                                /*   room +0x04 */
  int priv_z;                   /* +0x73  z of the private room, from */
                                /*   room +0x06 */
  int last_killers[2];          /* +0x75  the char_ids of the last two */
                                /*   attackers; a kill by a remembered */
                                /*   one is cut (hurt_player); an entry */
                                /*   made negative has been counted once */
                                /*   (10:0362-0432) */
  struct {                      /* +0x79  robot flags, set in the */
                                /*   robot code of INFINQ, INFCOMB and */
                                /*   INFTIME */
    unsigned hostile : 1;       /* bit 0: a gang robot that shoots at */
                                /*   a player in sight (robots_tick); */
                                /*   the gang call sets it, the */
                                /*   call-off clears it; kill scale */
                                /*   8000 instead of 4000 (hurt_player) */
    unsigned boss : 1;          /* bit 1: the first robot of the game */
                                /*   (NAME0); kill scale 15000, and */
                                /*   the killer's name is kept in */
                                /*   evil_name (hurt_player) */
    unsigned native : 1;        /* bit 2: made by setup_robot_slot, not */
                                /*   a person turned into a robot; it */
                                /*   needs two arrival marks */
    unsigned arrived : 1;       /* bit 3: first arrival mark (the */
                                /*   walker has reached its room) */
    unsigned arrived_twice : 1; /* bit 4: second arrival mark, set when */
                                /*   bit 3 was already set */
    unsigned retaliate : 1;     /* bit 5: hurt, with a target found */
                                /*   (robot_go_after_attacker); shoots */
                                /*   once at the next player in sight */
                                /*   (robots_tick) and is cleared */
    unsigned heading : 3;       /* bits 6-8: the heading, an exit 0-5 */
    unsigned b9_15 : 7;         /* bits 9-15: no code reads or writes */
                                /*   them */
  } robot_flags;
  int priv_room;    /* +0x7B  the number of the private */
                    /*   room; the room routine 5:008E turns */
                    /*   it into the room pointer (2:1945); */
                    /*   shown by stat */
  char unk_0x7D[6]; /* +0x7D  the last six bytes of the */
                    /*   record; no code reads or writes */
                    /*   them */
};

/*
The record of elwiclib.dat: 0x15A bytes, opnbtv at 2:0280; key 0 is 25 bytes
at +0, key 1 four bytes at +1, key 2 fifty bytes at +30. The buffer is in
INFCOMP (22:0E9E). There are two kinds of record under one layout: the area
records " AREAn" hold a count at +0x19 and a list of up to 60 area numbers
from +0x1A, the text records (" SIGNn", the item
descriptions) hold a line count at +0x19 and text from +0x1A to the end
(9:00ED loads the address 0xEB8, which is the buffer + 0x1A, as a char
pointer).
*/
struct librec {        /* library record, 346 */
  char key[25];        /* +0x00  key 0: " AREAn", " SIGNn", an */
                       /*   item name ... */
  unsigned char count; /* +0x19  the number of list entries or */
                       /*   text lines */
  union {              /* +0x1A  the body, two views of the */
                       /*   same 320 bytes: list is the area */
                       /*   record (up to 60 area numbers, */
                       /*   count of them in +0x19), */
                       /*   text is the text record (9:00ED) */
    int list[60];
    char text[320];
  } body; /* +0x1A  the body */
};

/*
The item record, 40 bytes (stride 0x28 at 6:0F98), the table behind
item_table (count item_count); 6:0000 turns an item number (a player's
+0x43 word) into the record. The name is compared with sameas at +0
(6:0F9B).
*/
struct item {         /* item record, 40 */
  char label[22];     /* +0x00  the name, found with sameas */
                      /*   (6:0F9B) */
  int number;         /* +0x16  the item's own number in the */
                      /*   table, 0 for a free slot (6:0D09), */
                      /*   set to a number (6:0D69) and */
                      /*   cleared (6:0D9D) */
  int kind;           /* +0x18  the kind (option ITEMMODE): 1 */
                      /*   a gun, with shots in the charge */
                      /*   word; 3 a hand weapon; 4 an */
                      /*   explosive; 10 a rocket weapon */
                      /*   (ROCKSTAT); a negative kind is a */
                      /*   timed item (6:0F51, 3:17C0) */
  int maker_id;       /* +0x1A  the char_id of the character */
                      /*   who made this timed copy */
                      /*   (copy_item_with_timer); culprit_id */
                      /*   gets it when a spark item is used */
                      /*   up (3:0BD8) */
  struct {            /* +0x1C  flag byte; bit 5 and bit 2 are */
                      /*   read as signed 1-bit fields ("shl */
                      /*   0xA; sar 0xF", 6:0786), so int */
                      /*   fields */
    int b0 : 1;       /* bit 0: no code reads or writes it */
    int b1 : 1;       /* bit 1: no code reads or writes it */
    int sets_off : 1; /* bit 2: sets off in a blast (the */
                      /*   plastic explosive, 10 power) */
    int b3 : 1;       /* bit 3: no code reads or writes it */
    int b4 : 1;       /* bit 4: no code reads or writes it */
    int no_drop : 1;  /* bit 5: "drop all" leaves the item */
                      /*   (NODROP when none can go); the */
                      /*   item build never sets it */
    int b6 : 1;       /* bit 6: no code reads or writes it */
    int b7 : 1;       /* bit 7: no code reads or writes it */
  } props;
  char unk_0x1D;            /* +0x1D  a byte that the item build */
                            /*   (INF.C:251-259) does not set and no */
                            /*   code reads */
  signed char break_chance; /* +0x1E  a signed byte (option */
                            /*   ITEMSUSC): the chance in 100 that */
                            /*   the item breaks, becoming the next */
                            /*   item number (item_number_by_chance, */
                            /*   6:00B9) */
  char unk_0x1F[2];         /* +0x1F  two bytes that the item build */
                            /*   does not set and no code reads */
  signed char charge_step;  /* +0x21  a signed byte (option ITEMFPU, */
                            /*   cwde at 10:0C87): taken off the */
                            /*   player's charge word each time a */
                            /*   gun is fired, and the step of a */
                            /*   recharge */
  signed char power;        /* +0x22  a signed byte (option */
                            /*   ITEMPARA, cbw at 10:2BE3): the */
                            /*   power of the item: the blast of a */
                            /*   bomb, the strength of a club, the */
                            /*   argument of a weapon routine */
  char unk_0x23[5];         /* +0x23  five bytes, the first from */
                            /*   option ITEMFMOD at the build */
                            /*   (INF.C:259); no code reads them */
};

/*
The entry of the command table in INFCMDS (19:0000-02D8), 9 bytes, 81 of
them sorted by word: the command word, the routine (called without
arguments, 7:1347) and a byte (0 to 20) that the dispatcher copies to
cmd_access (7:11C6) and tests against the player's rights.
*/
struct command {         /* command table entry, 9 */
  char* verb;            /* +0x00  far pointer to the command */
                         /*   word */
  void (*routine)(void); /* +0x04  the routine */
  char access_bits;      /* +0x08  the access bits */
};

/*
An entry of the timed-event table of INFTIME, 100 of them behind
timed_events (alcmem(0x258) at 2:030C, 6 bytes each: imul 6 at 3:123E),
counted by event_count. 3:1236-12BF searches the table for an entry of the
same id, kind and argument, adds to its count, and appends a new entry when
none matches.
*/
struct tevent { /* timed event, 6 */
  int room;     /* +0x00  the number of the room the */
                /*   blast comes from (3:1249) */
  char dir;     /* +0x02  the exit the blast takes, 0 to */
                /*   5, compared with the caller's */
                /*   (3:1252) */
  char power;   /* +0x03  the power of the blast, */
                /*   increased when the same event is */
                /*   added */
  int cause_id; /* +0x04  the char_id of the character */
                /*   who caused it, compared with the */
                /*   caller's (3:1261); culprit_id gets */
                /*   it when the event runs */
};

/*
An entry of the second INFTIME table, 50 of them behind timer_slots
(alcmem(0xC8) at 2:0323, 4 bytes each: shl 2 at 3:1042); the first word is 0
for a free slot (3:104B), the caller's word is stored there (3:1068).
*/
struct tslot { /* timer slot, 4 */
  int item;    /* +0x00  the item number (the key), 0 */
               /*   for a free slot */
  int place;   /* +0x02  where the item is: minus the */
               /*   player slot when it is carried, the */
               /*   room number when it lies in a room */
};

/*
An entry of the third INFTIME table, the delayed actions: 14 bytes each
(imul 14 at 3:136D), action_capacity of them in use, the table grows by 10 at a
time (3:13E3-14B7).  A record is free while its kind (+0x02) is 0.  Every 2
seconds 3:15EE takes 2 off the time left (+0x0C); at 0 it copies the record
out, clears it and runs it: through the add-on hook when +0x00 is not 0,
else through 3:1718.
*/
struct tact {       /* delayed action, 14 */
  int addon;        /* +0x00  the add-on module number, 0 */
                    /*   for the game's own actions (3:1674) */
  int kind;         /* +0x02  the kind: 0 free, 2 and 3 the */
                    /*   two stages of a spark, 4 a */
                    /*   smoke-bomb timer of a room, 5 a */
                    /*   jetpack's fuel (3:175B switch) */
  int owner;        /* +0x04  the number of the player slot */
                    /*   it belongs to, or the area number */
                    /*   of a kind 4 record (3:1D6D) */
  int room;         /* +0x06  the room number, 0 if the item */
                    /*   is carried (3:1763) */
  int cause_id;     /* +0x08  the char_id of the character */
                    /*   who started it; stored in */
                    /*   culprit_id before a kind 3 record */
                    /*   runs (3:1980) */
  int param;        /* +0x0A  a parameter of the kind: the */
                    /*   fuel or turns left, counted down by */
                    /*   kind 5 (3:1BCB); the direction set */
                    /*   on an armed bomb by the direct */
                    /*   command */
  int seconds_left; /* +0x0C  the seconds left, 2 off per */
                    /*   round of 3:15EE */
};

/*--- variables the objects share ---------------------------------------*/

/* data segment 13: INF defines INF_OWNER before this include */
#ifndef INF_OWNER

/*
+0x0081: the message file ELWIC.MCV: the result of opnmsg at 2:000F, the
argument of setmbk, 2 uses in INFTIME
*/
extern FILE* msg_block;

/*
+0x0085: the Btrieve file pointer of ELWICPLY.DAT (the players), the
result of opnbtv at 2:022F, 6 uses in INFCOMP,INFINQ,INFROUS
*/
extern BTVFILE* player_file;

#endif

/* data segment 14: INFTIME defines INFTIME_OWNER before this include */
#ifndef INFTIME_OWNER

/*
+0x0002: a far pointer to an array of 14-byte records (index times 14 at
11:166E), set in INFTIME, 1 uses in INFROUS
*/
extern struct tact* delayed_actions;

/*
+0x000C: the number of timed events waiting in timed_events (at most
100); the status routine (2:0EFD) tests it before it sends a notice, 1
uses in INF
*/
extern int event_count;

/*
+0x0012: 1 while a timed event is being run (run_first_timed_event);
INFCOMB (10:0630) skips an action while it is set, 5 uses in INFCOMB
*/
extern int event_running;

/*
+0x0016: a far pointer to 600 bytes, alcmem(0x258) at 2:030C, 1 uses in
INF
*/
extern struct tevent* timed_events;

/*
+0x001C: a far pointer to 200 bytes, alcmem(0xC8) at 2:0323, 1 uses in
INF
*/
extern struct tslot* timer_slots;

#endif

/* data segment 16: INFRCO defines INFRCO_OWNER before this include */
#ifndef INFRCO_OWNER

/*
+0x0612: the Btrieve file pointer of the room file ELWICRMS.DAT (name
from ROOMPATH), the result of opnbtv at 2:026F, 6 uses in
INF,INFCOMP,INFPLACE
*/
extern BTVFILE* room_file;

#endif

/* data segment 17: INFITEM defines INFITEM_OWNER before this include */
#ifndef INFITEM_OWNER

/*
+0x0000: the item table, a far pointer to the 40-byte item records
(stride 0x28 at 6:0F98), 10 uses in
INFCOMB,INFCOMP,INFRCO,INFROUS,INFTIME
*/
extern struct item* item_table;

/*
+0x001A: an int, the limit that an item number from the player record
list (+0x43) is compared with: the number of items, 5 uses in
INF,INFCOMP,INFRCO
*/
extern int item_count;

/*
+0x001C: the size of the item table in items; the table grows by 20
(INFITEM.C:511), compared once in INFCOMP (9:1952), 1 uses in INFCOMP
*/
extern int item_capacity;

#endif

/* data segment 20: INFATTR defines INFATTR_OWNER before this include */
#ifndef INFATTR_OWNER

/*
+0x0000: the margin left by the last contest roll (contest_roll_outcome),
read as the roll in INFCOMB (10:1A49, 10:1F46), 2 uses in INFCOMB
*/
extern int roll_margin;

#endif

/* data segment 22: INFCOMP defines INFCOMP_OWNER before this include */
#ifndef INFCOMP_OWNER

/*
+0x0000: the Btrieve file pointer of ELWICLIB.DAT (the library), the
result of opnbtv at 2:028F, 3 uses in INF
*/
extern BTVFILE* library_file;

#endif

/* data segment 23: INFCOMB defines INFCOMB_OWNER before this include */
#ifndef INFCOMB_OWNER

/*
+0x0000: a 30-byte name copied by hurt_player (INFCOMB.C:159); a robot
made later is called "The Evil" and this name (INFINQ.C:1093), 3 uses
in INFINQ
*/
extern char evil_name[30];

#endif

/* data segment 25: INFDATA defines INFDATA_OWNER before this include */
#ifndef INFDATA_OWNER

/*
+0x0000: the direction names, 6 far text pointers ("north" ...
"ceiling", "floor"), 48 uses in
INFCOMB,INFINQ,INFOUT,INFRCO,INFROUS,INFUT2,INFUTL
*/
extern char* dir_names[6];

/*
+0x0018: the short direction names, 6 far text pointers ("north" ...
"up", "down"), 16 uses in INFINQ,INFROUS
*/
extern char* dir_short[6];

/*
+0x0030: one byte per direction, the opposite direction {1, 0, 3, 2, 5,
4}, 27 uses in
INFCOMB,INFCOMP,INFINQ,INFOUT,INFRCO,INFROUS,INFUT2,INFUTL
*/
extern char opposite_dir[6];

/*
+0x0036: two far text pointers ("On the floor are: \r", "N"), 5 uses in
INFROUS,INFTIME
*/
extern char* floor_texts[2];

/*
+0x003E: two far text pointers ("Eternalloy walls", "Force fields"), 1
uses in INFROUS
*/
extern char* wall_names[2];

/*
+0x0046: the pronouns, 3 far text pointers ("his", "her", "its"), 8 uses
in INF,INFCOMB,INFCOMP,INFITEM,INFROUS
*/
extern char* pronoun_words[3];

/*
+0x0052: the list formats, 7 far text pointers ("None", "%s", "%s and
%s" ... "%s, %s, %s, %s, %s, and %s"), 5 uses in INFROUS
*/
extern char* list_formats[7];

/*
+0x006E: the names of the fixed things in rooms, 11 far text pointers
("Nothing", "Computer terminal" ... "Large sign"), 1 uses in INFROUS
*/
extern char* fixture_names[11];

/*
+0x009A: the rank names, 6 far text pointers ("Citizen" ... "General"),
the last literal runs on into "Philosopher-King" in the pool, 5 uses in
INFCOMB,INFCOMP
*/
extern char* rank_names[6];

/*
+0x00B2: a far text pointer ("There are problems with doing that.\r"), 2
uses in INFROUS,INFUTL
*/
extern char* problems_text;

/*
+0x00B6: the number of the room where the last parts shipment was made,
5 uses in INFRCO,INFUTL
*/
extern int shipment_room;

/*
+0x00B8: x, y and z of the shipment room, passed by address as a room
position, 16 uses in INFRCO,INFUTL
*/
extern int shipment_pos[3];

/*
+0x00BE: a far pointer to an allocated table with a stride of 25 bytes
(imul 0x19 at 2:0468, strcpy destination), 3 uses in INF,INFROUS
*/
extern char* room_type_names;

/*
+0x00C2: the number of the room that was the newest one before
newest_room, 4 uses in INFINQ,INFRCO
*/
extern int previous_room;

/*
+0x00C4: the number of the newest room with a free exit
(last_room_with_free_exit), 9 uses in INFINQ,INFRCO
*/
extern int newest_room;

/*
+0x00C6: the room record buffer, 101 bytes (a room read from
ELWICRMS.DAT), 46 uses in INFCOMP,INFRCO
*/
extern struct room room_buf;

/*
+0x012B: the char_id of the character who caused the harm being settled:
set before a hurt, credited with a kill by hurt_player, 33 uses in
INFCOMB,INFINQ,INFITEM,INFRCO,INFROUS,INFTIME,INFUT2,INFUTL
*/
extern int culprit_id;

/*
+0x012D: the second area number of room 51, which marks the no-loiter
areas (INF.C:296, INFTIME), 3 uses in INF,INFTIME
*/
extern int noloiter_area_b;

/*
+0x012F: the first area number of room 51, which marks the no-loiter
areas (INF.C:295, INFTIME), 3 uses in INF,INFTIME
*/
extern int noloiter_area_a;

/*
+0x0131: the minimum security level to integrate (option INTEGLEV),
3 uses in INF,INFROUS
*/
extern int integrate_level;

/*
+0x0133: the most members a team may have (option TEAMSIZE), 2 uses in
INF,INFCOMP
*/
extern int team_size;

/*
+0x0135: the number of the room that the robots take the parts to, chosen
at random (INFPLACE.C:45), 20 uses in
INFCOMP,INFINQ,INFPLACE,INFROUS,INFTIME
*/
extern int goal_room;

/*
+0x0137: the highest room number (option HIGHROOM), the divisor of the
random room picks, 5 uses in INF,INFPLACE,INFROUS,INFUTL
*/
extern int high_room;

/*
+0x0139: the access bits of the command that runs (the command table's
third field, -1 when refused), 15 uses in INFCMDS,INFROUS
*/
extern int cmd_access;

/*
+0x013B: the number of player slots, nterms + 20 (2:02AE), the count of
the player array alcmem((n+1)*0x83), 61 uses in
INF,INFCMDS,INFCOMB,INFCOMP,INFINQ,INFOUT,INFRCO,INFROUS,INFTIME,INFUTL
*/
extern int slot_count;

/*
+0x013D: 1 while a blast adds its timed events; the room cache then
drops an unchanged room first, 11 uses in INFCOMB,INFRCO
*/
extern char drop_clean_rooms;

/*
+0x013E: the phase, 0 to 3, that the midnight clean-up (2:119B) steps
(2:11BB), 3 uses in INF
*/
extern char midnight_phase;

/*
+0x013F: a player record buffer, 131 bytes (the record of ELWICPLY.DAT:
name[30] at +0), 31 uses in INF,INFCOMB,INFCOMP,INFROUS,INFUT2
*/
extern struct player plr_buf;

/*
+0x01C2: a second player pointer (the other player, printed as a name at
7:17AE), 58 uses in INFCMDS,INFCOMB,INFROUS
*/
extern struct player* other_player;

/*
+0x01C6: the current player, a far pointer into the player array, read
with les at 854 sites, 1117 uses in INF,INFCMDS,INFCOMB,INFCOMP,INFINQ,I
NFITEM,INFOUT,INFPLACE,INFRCO,INFROUS,INFTIME,INFUT2,INFUTL
*/
extern struct player* cur_player;

/*
+0x01CA: the player array, a far pointer to one 131-byte record per slot
(alcmem at 2:02CB), 211 uses in
INF,INFCMDS,INFCOMB,INFCOMP,INFINQ,INFOUT,INFRCO,INFROUS,INFTIME,INFUTL
*/
extern struct player* player_array;

#endif

/*--- INF (code segment 2, 5 public functions) -----------------------------*/

int EXPORT register_inf(char* addon);                        /* 2:1C98 */
void EXPORT init__inf(void);                                 /* 2:0000 */
int create_player_record(int usr);                           /* 2:13F2 */
int room_pointer_to_number(void);                            /* 2:19F1 */
void call_addon_hook(int number, struct tact* act, int arg); /* 2:1D8A */

/*--- INFTIME (code segment 3, 16 public functions) ------------------------*/

void EXPORT startinftime(void);                      /* 3:0000 */
void EXPORT endinftime(void);                        /* 3:1EDC */
int start_game_clocks(void);                         /* 3:0008 */
int add_timer_slot(int item_no, int place_no);       /* 3:102C */
int set_timer_slot_place(int item_no, int place_no); /* 3:108D */
int get_timer_slot_place(int item_no);               /* 3:111D */
int release_timed_item(int item);                    /* 3:1161 */
int clear_timed_room_items(void);                    /* 3:1182 */
int add_timed_event(int room_no, int blast_power, int exit_dir,
                    int cause);  /* 3:1223 */
int run_first_timed_event(void); /* 3:12CB */
int store_delayed_action(int addon_no, int act_kind, int owner_no, int room_no,
                         int cause, int act_param, int seconds); /* 3:1351 */
int set_delayed_action_owner(int action_no, int owner_no,
                             int room_no);      /* 3:1552 */
int cancel_delayed_action(int action_no);       /* 3:15A5 */
void add_smoke_time(int room_no, int seconds);  /* 3:1CCA */
int room_has_smoke_timer(struct room* rm);      /* 3:1E2C */
struct tact* get_delayed_action(int action_no); /* 3:1EA0 */

/*--- INFINQ (code segment 4, 15 public functions) -------------------------*/

void EXPORT startinfinq(void);                                   /* 4:0000 */
void EXPORT endinfinq(void);                                     /* 4:313B */
void create_robots(void);                                        /* 4:0008 */
void robot_turn(void);                                           /* 4:00BC */
void run_input_command(void);                                    /* 4:161A */
void send_or_discard_output(signed char channel);                /* 4:162C */
void robot_go_after_attacker(unsigned char slot);                /* 4:1667 */
int turn_player_into_robot(void);                                /* 4:17F0 */
void robot_to_real_player(struct player* plr);                   /* 4:1933 */
void setup_robot_slot(struct player* plr);                       /* 4:1959 */
void save_and_clear_player(struct player* plr);                  /* 4:1F51 */
void move_player_record(struct player* from, struct player* to); /* 4:2194 */
void robots_tick(void);                                          /* 4:27F2 */
void send_robot_after_player(struct player* plr);                /* 4:2BDB */
void choose_wanted_item(void);                                   /* 4:2E03 */

/*--- INFRCO (code segment 5, 24 public functions) -------------------------*/

void EXPORT startinfrco(void);                                    /* 5:0000 */
void EXPORT endinfrco(void);                                      /* 5:1B80 */
struct room* get_room_by_number(int kind, int number);            /* 5:008E */
struct room* get_room_by_place(int x, int y, int z);              /* 5:017E */
struct room* find_cached_room_by_number(int number);              /* 5:0704 */
void make_room_cache(void);                                       /* 5:0795 */
void save_room_cache(void);                                       /* 5:0811 */
struct room* find_cached_room_by_place(int x, int y, int z);      /* 5:0930 */
int room_in_sight_of_player(struct player* plr, struct room* rm); /* 5:09E3 */
int count_players_in_room(struct room* rm);                       /* 5:0A49 */
void show_people_in_sight(struct room* rm);                       /* 5:0B86 */
int add_area_effect(int num, char kind);                          /* 5:0E65 */
int remove_area_effect(int num, char kind);                       /* 5:0EB5 */
int area_has_effect(int num, char kind);                          /* 5:0EFF */
void refresh_area_flags(int num);                                 /* 5:0F3C */
int create_room_at(int x, int y, int z);                          /* 5:10D1 */
int follow_exits(int num, int dir, int count);                    /* 5:1417 */
struct room* last_room_with_free_exit(void);                      /* 5:14DC */
int count_missing_exits(struct room* rm);                         /* 5:154F */
void radar_command(void);                                         /* 5:157D */
void make_shipment_room(void);                                    /* 5:16C7 */
struct room* get_room_cache(void);                                /* 5:1892 */
void start_area_smoke(struct room* rm);                           /* 5:190D */
void thin_out_smoke(void);                                        /* 5:1A73 */

/*--- INFITEM (code segment 6, 20 public functions) ------------------------*/

struct item* item_record(int n);                        /* 6:0000 */
int first_free_room_place(struct room* rm);             /* 6:001D */
int put_item_in_room(int n, unsigned char charge_word); /* 6:004F */
int item_number_by_chance(int n);                       /* 6:00B9 */
void item_explodes(struct player* pl, int slot);        /* 6:00F1 */
void clear_item_slot(struct player* pl, int slot);      /* 6:01DD */
void ready_command(void);                               /* 6:01F9 */
void get_command(void);                                 /* 6:0418 */
void drop_command(void);                                /* 6:06EE */
int place_of_named_item(int* list, char* name);         /* 6:0C26 */
int place_of_item_in_list(int* list, int item);         /* 6:0C5E */
void clear_room_place(struct room* rm, int place);      /* 6:0C91 */
int place_from_command_line(int arg);                   /* 6:0CAD */
struct item* copy_item_to_free_slot(int n);             /* 6:0CE7 */
void free_item_slot(int n);                             /* 6:0D91 */
void create_item_table(void);                           /* 6:0DAF */
void grow_item_table(void);                             /* 6:0E0A */
int find_or_add_item(struct item* rec);                 /* 6:0E87 */
int item_cannot_be_taken(int n);                        /* 6:0F2A */
int item_number_of_name(char* name);                    /* 6:0F7E */

/*--- INFUTL (code segment 7, 24 public functions) -------------------------*/

void EXPORT startinfutl(void);                              /* 7:0000 */
void EXPORT endinfutl(void);                                /* 7:1062 */
int room_view_blocker(struct room* rm);                     /* 7:0008 */
int door_is_open(struct room* rm, int dir);                 /* 7:0033 */
int door_is_shut(struct room* rm, int dir);                 /* 7:005E */
int direction_from_word(int i);                             /* 7:00A2 */
void inventory_command(void);                               /* 7:0312 */
void list_player_items(struct player* p);                   /* 7:037A */
void open_command(void);                                    /* 7:059F */
void close_command(void);                                   /* 7:0611 */
void restore_word_breaks(int first);                        /* 7:0852 */
int player_in_my_room(struct player* p);                    /* 7:0885 */
struct player* find_player_by_name(char* name);             /* 7:08B9 */
int rooms_share_number(struct room* a, struct room* b);     /* 7:0973 */
int room_is_visible(struct room* rm);                       /* 7:09D4 */
void remove_player_from_room(struct player* p, char* what); /* 7:09F2 */
void put_player_in_room(struct player* p, struct room* rm,
                        char* what);         /* 7:0B01 */
struct player* find_player_here(char* name); /* 7:0CC0 */
void drop_filler_words(void);                /* 7:0D22 */
void teleport_player_out(struct player* p);  /* 7:0DEB */
void parts_shipment_made(void);              /* 7:0EE6 */
void announce_shipment(void);                /* 7:0EF8 */
void tell_problems_message(int chan);        /* 7:0FE8 */
char* find_last_char(char* s, int c);        /* 7:1015 */

/*--- INFCMDS (code segment 7, 7 public functions) -------------------------*/

void EXPORT startinfcmds(void);                                     /* 7:106A */
void EXPORT endinfcmds(void);                                       /* 7:1A85 */
void command_dispatcher(void);                                      /* 7:1143 */
void prepare_word_for_ing(int i);                                   /* 7:1452 */
struct player* find_visible_player(struct player* who, char* name); /* 7:17C8 */
char* add_article_to_name(char* name);                              /* 7:19D0 */
char* capitalise_name(char* name);                                  /* 7:1A1B */

/*--- INFATTR (code segment 7, 3 public functions) -------------------------*/

void EXPORT startinfattr(void); /* 7:1A8D */
void EXPORT endinfattr(void);   /* 7:1B18 */
int contest_roll_outcome(unsigned char first, unsigned char second,
                         unsigned char third); /* 7:1AC0 */

/*--- INFOUT (code segment 8, 12 public functions) -------------------------*/

void EXPORT startinfout(void);                                   /* 8:0000 */
void EXPORT endinfout(void);                                     /* 8:070E */
void hear_noises_next_door(int dir);                             /* 8:0008 */
void send_to_room_except(struct player* who);                    /* 8:00CB */
void send_to_room_except_two(struct player* who);                /* 8:0140 */
void announce_in_range(unsigned lo, unsigned hi, char* name);    /* 8:0247 */
void clear_told_marks(void);                                     /* 8:035A */
void tell_near_room_except(struct room* rm, struct player* who); /* 8:0414 */
void tell_players_by_room_tag(int num);                          /* 8:04D5 */
void send_to_all_players(void);                                  /* 8:05A9 */
void send_to_room(struct room* rm);                              /* 8:061D */
void send_to_team(int team);                                     /* 8:0688 */

/*--- INFPLACE (code segment 8, 2 public functions) ------------------------*/

void flag_random_room_column(void);           /* 8:0716 */
struct room* place_item_in_random_room(void); /* 8:0825 */

/*--- INFCOMP (code segment 9, 28 public functions) ------------------------*/

void EXPORT startinfcomp(void);                           /* 9:0000 */
void EXPORT endinfcomp(void);                             /* 9:1D09 */
void alloc_slot_table(void);                              /* 9:0008 */
void add_team_slot_entry(void);                           /* 9:002A */
void free_team_slot_entry(struct player* p);              /* 9:00DF */
int sign_line_count(int number);                          /* 9:0311 */
char* get_sign_text(int number);                          /* 9:035E */
void set_sign_text(int number, char lines, char* text);   /* 9:03B1 */
int create_team(int number, char* name);                  /* 9:0435 */
int add_team_member(int team, int number);                /* 9:0578 */
char* get_team_name(int number);                          /* 9:05FF */
int team_member_count(int team);                          /* 9:064E */
void list_team_members(int team);                         /* 9:069A */
void remove_team_member(int team, int number);            /* 9:078B */
void delete_team(int team);                               /* 9:0839 */
void add_team_score(int team, int points);                /* 9:095B */
long get_team_score(int team);                            /* 9:0AF8 */
void load_high_scores(void);                              /* 9:0B8E */
void save_high_scores(void);                              /* 9:0C60 */
void high_command(void);                                  /* 9:0D3C */
void clear_all_teams(void);                               /* 9:0F4E */
void add_player_experience(struct player* p, int amount); /* 9:0FC2 */
int find_area_in_library(int number);                     /* 9:12C0 */
void try_start_random_area(void);                         /* 9:167B */
void make_first_area_record(void);                        /* 9:1773 */
int find_or_add_module(char* name);                       /* 9:17ED */
int load_item_records(void);                              /* 9:18E8 */
int insert_item_record(int n, struct item* it);           /* 9:1A46 */

/*--- INFCOMB (code segment 10, 16 public functions) -----------------------*/

void EXPORT startinfcomb(void);                                  /* 10:0000 */
void EXPORT endinfcomb(void);                                    /* 10:2C21 */
void hurt_player(struct player* plr, int dmg);                   /* 10:003B */
void shoot_command(void);                                        /* 10:06D7 */
int bomb_explodes_in_hand(struct player* plr, int item);         /* 10:0CC5 */
void bomb_explodes_in_room(struct room* rm, int item);           /* 10:0FAF */
void activate_command(void);                                     /* 10:1105 */
void deactivate_command(void);                                   /* 10:1373 */
void watch_command(void);                                        /* 10:15FF */
void kick_command(void);                                         /* 10:17AC */
void attack_command(void);                                       /* 10:1C0D */
void blast_through_exit(struct room* rm, int power, int dir);    /* 10:2144 */
void rocket_explodes_in_room(struct room* rm, int dir);          /* 10:2696 */
void mine_explodes_in_room(struct room* rm);                     /* 10:2818 */
void item_blows_up_in_room(struct room* rm, int place, int dir); /* 10:290F */
void item_blows_up_in_hand(struct player* plr, int place,
                           int dir); /* 10:2A3A */

/*--- INFROUS (code segment 11, 36 public functions) -----------------------*/

void EXPORT startinfrous(void);               /* 11:0000 */
void EXPORT endinfrous(void);                 /* 11:4F36 */
int describe_room_to_player(struct room* rm); /* 11:0008 */
void look_command(void);                      /* 11:0824 */
void say_command(void);                       /* 11:0B74 */
void whisper_command(void);                   /* 11:0D7F */
int player_would_fall(struct player* plr);    /* 11:0EAD */
int player_holds_glue(struct player* plr);    /* 11:0EF4 */
void glue_command(void);                      /* 11:0F36 */
void stat_command(void);                      /* 11:10FC */
void long_short_command(void);                /* 11:1757 */
void help_topic_command(void);                /* 11:17E4 */
void who_command(void);                       /* 11:1B7E */
void items_command(void);                     /* 11:1BDE */
void throw_command(void);                     /* 11:1CFC */
void repair_command(void);                    /* 11:22E9 */
void request_command(void);                   /* 11:2610 */
void form_team_command(void);                 /* 11:2EF3 */
void recruit_command(void);                   /* 11:2FD3 */
void accept_reject_command(void);             /* 11:3115 */
void roster_command(void);                    /* 11:32CE */
void eject_command(void);                     /* 11:331A */
void resign_command(void);                    /* 11:357D */
void disband_command(void);                   /* 11:36C3 */
void radio_command(void);                     /* 11:384D */
void report_command(void);                    /* 11:391A */
void paint_command(void);                     /* 11:399C */
void rocket_command(void);                    /* 11:3ABD */
void announce_command(void);                  /* 11:3DE1 */
void ability_command(void);                   /* 11:3E70 */
void integrate_command(void);                 /* 11:463D */
void telerupt_command(void);                  /* 11:47D1 */
void locate_command(void);                    /* 11:4875 */
void direct_command(void);                    /* 11:4981 */
void warn_command(void);                      /* 11:4ABA */
void recharge_command(void);                  /* 11:4CD5 */

/*--- INFUT2 (code segment 12, 10 public functions) ------------------------*/

void EXPORT startinfut2(void);                                 /* 12:0000 */
void EXPORT endinfut2(void);                                   /* 12:0B78 */
void move_command(void);                                       /* 12:0008 */
void walk_through_exit(int dir);                               /* 12:0093 */
int exit_is_passable(struct room* rm, int dir);                /* 12:0210 */
int exit_passable_or_drop(struct room* rm, int dir);           /* 12:025D */
void player_falls(struct player* p);                           /* 12:029F */
void item_falls(struct room* rm, int n);                       /* 12:05A7 */
unsigned int room_distance(struct room* a, struct room* b);    /* 12:096C */
char* describe_room_direction(struct room* a, struct room* b); /* 12:0A72 */

#endif
