/***************************************************************************
 *                                                                         *
 *   INF.C                                                                 *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04, the main file of the module: the start-up      *
 *   routine, which opens the message file and the player, room and        *
 *   library files and registers the module, the module's input routine    *
 *   (the state machine that runs while a user is in the game), the        *
 *   routines for status input, hang-up, midnight clean-up, account        *
 *   deletion and shut-down, the reading of the module's options, the      *
 *   hook table for add-on modules, and the registration and demo-period   *
 *   code.                                                                 *
 *                                                                         *
 **************************************************************************/

#define INF_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

STATIC int inf_input(void);
STATIC void inf_status_input(void);
STATIC void inf_hangup(void);
STATIC void inf_midnight_cleanup(void);
STATIC void inf_delete_account(char* userid);
STATIC void inf_shutdown(void);
STATIC void setup_game_once(void);
STATIC void build_activation_code(void);
STATIC int init_entering_player(void);
STATIC int restore_loaded_player(void);
STATIC int roll_d6(void);
STATIC int add_addon_entry(char* addon, int number);
STATIC int reduce_abilities(struct player* p);

/*
The file's variables, in data-layout order (data segment 13; the
literals of the code start at 0089, behind the variables without a
value).
*/

/*
0000  Set to 1 by the first call of the start-up routine, so that the
setup runs only once (it can be reached from the start-up routine and
from the add-on interface).
*/
int started = 0;

/*
0002  The number given to the next player slot: starts at 1 and is
stored in the player record at +0x1E, one more for each slot.
*/
int next_slot = 1;

/*
0004  The add-on hook table: how many add-on modules have been entered,
how many entries the table has room for, and the table itself
(6-byte entries: a far pointer to the add-on's block and its module
number).
*/
int addon_count = 0;
int addon_room = 0;
struct addon_block { /* an add-on module's block: only its */
                     /*   hook routine is used here          */
  char unk_0x00[83]; /* +0x00  not used here                 */
  void (*hook)(struct tact* act, int arg); /* +0x53  hook routine, or NULL */
};
struct addon_entry {         /* 6 bytes                              */
  struct addon_block* block; /* +0  the add-on module's block        */
  int number;                /* +4  its module number                */
};
struct addon_entry* addon_table = NULL;

struct module inf_module = {
    /* 000C  module interface block         */
    "",                   /*   description, from ELWIC.MDF at     */
                          /*   start-up                           */
    NULL,                 /*   user logon supplemental routine    */
    inf_input,            /*   input routine                      */
    inf_status_input,     /*   status-input routine               */
    NULL,                 /*   "injoth" routine                   */
    NULL,                 /*   user logoff supplemental routine   */
    inf_hangup,           /*   hangup (lost carrier) routine      */
    inf_midnight_cleanup, /*   midnight cleanup routine           */
    inf_delete_account,   /*   delete-account routine             */
    inf_shutdown          /*   finish-up (sys shutdown) routine   */
};

/*
0049  The registration table: 35 bytes read only by the routine that
builds the activation code expected for this system.  Registration data
(kept exactly as the original has it).
*/
unsigned char regtable[35] = {7, 1, 1, 3, 2, 0, 0, 2, 1, 2, 3, 4,
                              5, 6, 4, 2, 0, 3, 6, 3, 1, 7, 1, 3,
                              3, 3, 2, 6, 6, 5, 4, 2, 0, 0, 2};

/*
The variables without a value, declared from the highest address down
(the compiler lays them out in reverse, so that they end up in the
order of their addresses).
*/

/* 0085  the Btrieve file of the players, ELWICPLY.DAT */
BTVFILE* player_file;

/* 0081  the message file ELWIC.MCV, opened at start-up */
FILE* msg_block;

/*
007D  the volatile-area pointer saved while a user reads the help file
(the user's file pointer is kept there)
*/
FILE** help_file_slot;

/* 007B  the yes/no option read from ELWIC.MDF at start-up */
int yesno_option;

/* 0079  the module number returned by register_module */
int module_number;

/* 0070  the activation code this system expects (9 characters) */
char expected_code[9];

/* 006E  the registered flag: 1 once the activation code matched, else 0 */
int registered;

/*
006C  the demo days left: the number of days of the demo period still
to run, set at start-up and shown in the demo notice
*/
int days_left;

/*
The module's start-up routine (the first export).  The kernel calls it
once when the system comes up.  It opens the message file, decides
whether this system is registered or still in its demo period, reads the
module's description from ELWIC.MDF into the module block, registers the
module with the kernel and runs the one-time game setup.

Registration part (kept exactly as the original has it): the activation
code the system should have is built by build_activation_code and
compared with the option ACTCOD.  A match sets the registered flag and
the days left; no match puts the system in demo mode, where the day the
demo ends is kept in a record of the kernel's generic database and
created on the first start.  The notices shown to the sysop tell which
case applies.
Original address: 2:0000.
*/
void EXPORT init__inf(void) /* module start-up (init)               */
{
  char far* entered;  /* the code entered in option ACTCOD    */
  struct {            /* record of the generic database       */
    char user[30];    /*   +0x00 key part 1                   */
    char product[25]; /*   +0x1E key part 2                   */
    int enddate;      /*   +0x37 the day the demo ends        */
  } rec;
  int enddate; /* the day the demo ends                */

  msg_block = opnmsg("elwic.mcv");
  setmbk(msg_block);
  entered = stgopt(ACTCOD);
  build_activation_code();
  if (sameas(entered, expected_code)) {
    shocst(spr("ELW iNfInItY CoMpLeX v%s Registered", "6.04"),
           "(C) Copyright 2004 Elwynor Technologies - "
           "www.elwynor.com/elwynor");
    registered = 1;
    days_left = -1;
  } else {
    registered = 0;
    strcpy(rec.user, "Sysop");
    strcpy(rec.product, "ELWIC");
    setbtv(genbb);
    if (obtbtv(&rec, &rec, 0, 5)) {
      enddate = rec.enddate;
    } else {
      strcpy(rec.user, "Sysop");
      strcpy(rec.product, "ELWIC");
      rec.enddate = today() + 14;
      enddate = rec.enddate;
      setbtv(genbb);
      invbtv(&rec, sizeof(rec));
    }
    if (today() >= enddate) {
      shocst(spr("ELW iNfInItY CoMpLeX v%s Demo", "6.04"),
             "(C) Copyright 2004 Elwynor Technologies - "
             "www.elwynor.com/elwynor");
      shocst("ELW iNfInItY CoMpLeX Demo EXPIRED!!!",
             "Contact www.elwynor.com/elwynor for a code!");
      days_left = 0;
    } else {
      days_left = enddate - today();
      shocst(spr("ELW iNfInItY CoMpLeX v%s Demo", "6.04"),
             "(C) Copyright 2004 Elwynor Technologies - "
             "www.elwynor.com/elwynor");
      shocst(spr("ELW iNfInItY CoMpLeX %d Demo Days Left", days_left),
             "Contact www.elwynor.com/elwynor for a code!");
    }
  }
  stzcpy(inf_module.descrp, gmdnam("ELWIC.MDF"), 25);
  module_number = register_module(&inf_module);
  dclvda(256);
  setup_game_once();
}

/*
The one-time game setup, run by the start-up routine (and, through the
add-on interface, by register_inf) the first time it is called.  It
opens the player, room and library files, reads the module's numeric
options, builds the table of items from the message file (25 items
whose name and values come from the messages ITEMNAME to ITEMFMOD, then
one more item built in code), allocates the player array and the timer
tables, and prepares the room, area and library data.
Original address: 2:01FD.
*/
STATIC void setup_game_once(void) /* one-time game set-up                 */
{
  struct item it; /* the item record being built          */
  char path[40];  /* the room file's path                 */
  int i;

  if (started == 0) {
    started = 1;
    /* open the player file (131-byte records) and, from the path in
       option ROOMPATH, the room file (101-byte records) */
    setmbk(msg_block);
    player_file = opnbtv("elwicply.dat", 131);
    strcpy(path, stgopt(ROOMPATH));
    room_file = opnbtv(strcat(path, "elwicrms.dat"), 101);
    library_file = opnbtv("elwiclib.dat", 346);
    /* the library file (346-byte records) */
    slot_count = nterms + 20;
    create_item_table();
    alloc_slot_table();
    /* the player array: one slot more than the number of players */
    player_array = (struct player*)alcmem((slot_count + 1) * 131);
    setmem(player_array, (slot_count + 1) * 131, 0);
    make_room_cache();
    /* the timed-event table (100 x 6 bytes) and the timer-slot table
       (50 x 4 bytes) of the clock routines */
    timed_events = (struct tevent*)alcmem(600);
    timer_slots = (struct tslot*)alcmem(200);
    /* 25 items from the messages: name, kind (+0x18), then four
       bytes at +0x21, +0x1E, +0x22 and +0x23 */
    for (i = 0; i < 25; i++) {
      setmem(&it, 40, 0);
      strcpy(it.label, getmsg(ITEMNAME + i * 6));
      it.kind = numopt(ITEMMODE + i * 6, -32000, 32000);
      it.charge_step = numopt(ITEMFPU + i * 6, -32000, 32000);
      it.break_chance = numopt(ITEMSUSC + i * 6, -32000, 32000);
      it.power = numopt(ITEMPARA + i * 6, -32000, 32000);
      it.unk_0x23[0] = numopt(ITEMFMOD + i * 6, -32000, 32000);
      find_or_add_item(&it);
    }
    /* one more item built in code: kind 4, value 10 at +0x22, flag */
    /* bit 2 of the flag byte at +0x1C */
    setmem(&it, 40, 0);
    it.kind = 4;
    strcpy(it.label, "plastic explosive");
    it.power = 10;
    it.props.sets_off = 1;
    find_or_add_item(&it);
    /* the 29 room-type names of 25 bytes each */
    room_type_names = alcmem(725);
    for (i = 0; i < 29; i++) {
      strcpy(room_type_names + i * 25, getmsg(RMTYPE0 + i));
    }
    /* the room options, then the one-time set-ups of the other files */
    setbtv(room_file);
    high_room = numopt(HIGHROOM, 0, 32000);
    integrate_level = numopt(INTEGLEV, 0, 32000);
    flag_random_room_column();
    create_robots();
    start_game_clocks();
    /* the next player number: one more than the last player on the
       file (+0x1E of the last record) */
    setbtv(player_file);
    if (qrybtv(NULL, 1, 63)) {
      getbtv(&plr_buf, NULL, 1, 13);
      next_slot = plr_buf.char_id + 1;
    }
    /* the team size and the guests option */
    team_size = numopt(TEAMSIZE, 0, 100);
    yesno_option = ynopt(GUESTS);
    load_high_scores();
    /* two words of the room found by (1,51): the first at +0x08, */
    /* the second at +0x0A                                         */
    noloiter_area_a = get_room_by_number(1, 51)->area[0];
    noloiter_area_b = get_room_by_number(1, 51)->area[1];
    parts_shipment_made();
    make_first_area_record();
    find_area_in_library(0);
  }
}

/*
The module's input routine (the state machine behind the module block's
input entry).  The kernel calls it every time a user who is in the game
sends a line.  It selects the player's record, handles the words "exit"
and "x" (leave the game), and otherwise acts on the user's substate:
0 enters the game (or says the demo is over), 1 is the main menu (rules,
play, high score), 2 and 4 show the menu, 3 ends the rules text, 6 is the
game proper (a typed line is parsed and handed to the command routines).

Registration part (kept exactly as the original has it): the demo notice
is shown to an unregistered system when a user leaves and when a user
enters; when the demo has run out, entering only shows that the game has
been disabled.
Original address: 2:059F.
*/
STATIC int inf_input(void) /* input routine of the game            */
{
  struct player* other; /* the player already in the game       */
                        /*   under this user's name, or NULL    */
  int i;                /* index into the players               */

  /* use the module's message file and the player file */
  setmbk(msg_block);
  setbtv(player_file);
  /* this user's player record */
  cur_player = &player_array[usrnum];
  /* "exit" or "x": leave the game */
  if (sameas(margv[0], "exit") || sameas(margv[0], "x")) {
    /* flag bit 0 (+0x2C) is set while the player is in the game */
    if (cur_player->status.in_game && !cur_player->status.robot) {
      /* a player in the game: take the character out */
      if (!turn_player_into_robot()) {
        /* normal leave: put the player to sleep and save */
        remove_player_from_room(cur_player, getmsg(SLEEPCAP));
        btupmt(usrnum, 0);
        save_and_clear_player(cur_player);
        setup_robot_slot(cur_player);
        prfmsg(AWAYWIYE);
      } else {
        /* the other kind of leave: tell the room */
        prfmsg(ODDLOOK, cur_player, pronoun_words[cur_player->status.sex]);
        send_to_room_except(cur_player);
        prfmsg(NOPLEASE);
        btupmt(usrnum, 0);
      }
    } else {
      prfmsg(AWAYWIYE);
      btupmt(usrnum, 0);
    }
    /* unregistered system: show the demo notice on the way out */
    if (!registered) {
      prf("\niNfInItY CoMpLeX - Copyright 2004 "
          "Elwynor Technologies\n");
      prf("UNREGISTERED DEMO - %d days left!\n", days_left);
      prf("Please encourage your SysOp to register this game!\n");
      prf("http://www.elwynor.com/elwynor\n\n\n");
      outprf(usrnum);
    }
    return (0);
  }
  /* any other word: act on the user's substate */
  switch (usrptr->substt) {
    case 0:
      /* the demo is over: say so and refuse to let the user in */
      if (days_left == 0) {
        prf("\niNfInItY CoMpLeX - Copyright 2004 "
            "Elwynor Technologies\r\n");
        prf("The demo has expired, and the game has been disabled!\n");
        prf("Please encourage your SysOp to register this game!\n");
        prf("http://www.elwynor.com/elwynor\n\n\n");
        outprf(usrnum);
        return (0);
      }
      /* still in the demo: show the notice, then the credits */
      if (!registered) {
        prf("\niNfInItY CoMpLeX - Copyright 2004 "
            "Elwynor Technologies\n");
        prf("UNREGISTERED DEMO - %d days left!\n", days_left);
        prf("Please encourage your SysOp to register this game!\n");
        prf("http://www.elwynor.com/elwynor\n\n\n");
        outprf(usrnum);
      }
      btupmt(usrnum, 45);
      setbtv(player_file);
      prfmsg(CREDITS);
      prfmsg(PLYRULZ);
      outprf(usrnum);
      usrptr->substt = 1;
      break;
    case 1:
      /* main menu: "rules" shows the help text a page at a time */
      if (margc != 0 && sameto(margv[0], "rules")) {
        help_file_slot = (FILE**)vdaptr;
        if ((*help_file_slot = fopen("elwichlp.txt", "rt")) == NULL) {
          btuxmt(usrnum,
                 "Can't open the help file for reading.  "
                 "Please try again.\r");
          prfmsg(PLYRULZ);
          break;
        }
        /* read the first page of the help file into the output */
        setmem(prfbuf, outbsz - 1, 0);
        fread(prfbuf, outbsz - 2, 1, *help_file_slot);
        outprf(usrnum);
        btuoes(usrnum, 1);
        usrptr->substt = 3;
      } else if (margc != 0 && sameto(margv[0], "play") && hasmkey(4)) {
        /* "play": announce the user, then find the character */
        prf("***\r%s has entered the Complex.\r", usaptr->userid);
        send_to_all_players();
        setbtv(player_file);
        for (i = 0; slot_count > i &&
                    strcmp(player_array[i].char_name, usaptr->userid);
             i++) {
        }
        /* look for a record of this name among the players; one */
        /* with flag bit 12 (+0x2C) set gets +0x26 (the health) */
        /* cleared and is not taken over                         */
        if (slot_count == i) {
          other = NULL;
        } else {
          other = &player_array[i];
          if (other->status.gang) {
            other->hits = 0;
            other = NULL;
          }
        }
        /* this user was in the game as someone else: remove it */
        if (cur_player->status.in_game && cur_player != other) {
          save_and_clear_player(cur_player);
        }
        setbtv(player_file);
        /* take over the character already in the game, or load */
        /* it from the player file, or create a new one         */
        if (other != NULL) {
          if (cur_player != other) {
            move_player_record(other, cur_player);
            setup_robot_slot(other);
          }
          robot_to_real_player(cur_player);
          init_entering_player();
          cur_player->status.in_game = 1;
          cur_player->chan = usrnum; /* channel, +0x3B     */
          prfmsg(SENSES);
          inventory_command();
        } else if (obtbtv(cur_player, usaptr, 0, 5)) {
          restore_loaded_player();
          cur_player->chan = usrnum;
          cur_player->desc_msg = (cur_player->status.sex ? 108 : 107);
          inventory_command();
          cur_player->status.in_game = 1;
          cur_player->status.loiter = 0;
          cur_player->status.robot = 0;
          init_entering_player();
          put_player_in_room(cur_player, cur_player->room, getmsg(OUTTACAP));
        } else {
          if (cur_player->status.in_game) {
            save_and_clear_player(cur_player);
          }
          create_player_record(usrnum);
          room_pointer_to_number();
          setbtv(player_file);
          insbtv(cur_player);
          restore_loaded_player();
          cur_player->status.in_game = 1;
          init_entering_player();
          put_player_in_room(cur_player, get_room_by_number(3, rand() % 20 + 1),
                             getmsg(APPEAR));
        }
        /* the game proper starts */
        usrptr->substt = 6;
        cur_player->warn_id = 0;
      } else {
        /* "high score" shows the table, anything else the menu */
        if (margc != 0 && sameto(margv[0], "high score")) {
          high_command();
          break;
        }
        if (!hasmkey(4)) {
          prfmsg(ONLYPAY);
        }
        prfmsg(PLYRULZ);
        outprf(usrnum);
      }
      break;
    case 2:
      /* first page of the introduction */
      prfmsg(INTROA);
      outprf(usrnum);
      usrptr->substt = 3;
      break;
    case 3:
      /* end of the rules text: close the help file */
      help_file_slot = (FILE**)vdaptr;
      fclose(*help_file_slot);
      usrptr->substt = 1;
      btuoes(usrnum, 0);
      btuclo(usrnum);
      btuxmt(usrnum, "\rHit RETURN to continue...");
      break;
    case 4:
      /* back to the menu after the last introduction page */
      prfmsg(INTROC);
      prfmsg(PLYRULZ);
      outprf(usrnum);
      usrptr->substt = 1;
      break;
    case 6:
      /* in the game: keep the line for "." and run the command */
      if (margc != 0) {
        if (margc == 1 && margv[0][0] == '.') {
          movmem(vdaptr, input, 256);
        } else {
          rstrin();
          movmem(input, vdaptr, 256);
        }
        parsin();
      }
      command_dispatcher();
      robots_tick();
      break;
  }
  return (1);
}

/*
The module's status-input routine (the module block's stsrou entry).
The kernel calls it with a status code.  The two codes handled here are:
245, the clock tick for the timed events (the first timed event is run,
and if the timer table is not empty the user is nudged so that the next
tick comes); and 5, "output buffer empty", which sends the next page of
the help text while a user is reading it (substate 3).  When the last
page has been read the file is closed and the user is asked to hit
RETURN.  Any other status goes to the kernel's default handler.
Original address: 2:0ECF.
*/
STATIC void inf_status_input(void) /* status input of the game             */
{
  if (status == 245) {
    setmbk(msg_block);
    run_first_timed_event();
    if (event_count != 0) {
      btuinj(usrnum, 245);
    }
    rstmbk();
  } else if (status == 5) {
    if (usrptr->substt == 3) {
      /* the next page of the help file goes out */
      help_file_slot = (FILE**)vdaptr;
      setmem(prfbuf, outbsz - 1, 0);
      fread(prfbuf, outbsz - 2, 1, *help_file_slot);
      outprf(usrnum);
      if (feof(*help_file_slot)) {
        /* end of the help text: close the file, back to the */
        /* menu                                              */
        fclose(*help_file_slot);
        usrptr->substt = 1;
        btuoes(usrnum, 0);
        btuxmt(usrnum, "\rHit RETURN to continue...");
      }
    }
  } else {
    dfsthn();
  }
}

/*
The module's hang-up routine (the huprou entry): a user lost the line.
A user who was reading the help text has the help file closed.  A
character that is in play under the user's name is taken out of its room
and saved (or, for the other kind of leave, the room is told what
happened to it).
Original address: 2:1025.
*/
STATIC void inf_hangup(void) /* a user hangs up                      */
{
  setmbk(msg_block);
  if (usrptr->state == module_number && usrptr->substt == 3) {
    help_file_slot = (FILE**)vdaptr;
    fclose(*help_file_slot);
  }
  cur_player = &player_array[usrnum];
  if (strcmp(cur_player->char_name, usaptr->userid) == 0) {
    if (!turn_player_into_robot()) {
      remove_player_from_room(cur_player, getmsg(SLEEPCAP));
      save_and_clear_player(cur_player);
      setup_robot_slot(cur_player);
    } else {
      prfmsg(ODDLOOK, cur_player, pronoun_words[cur_player->status.sex]);
      send_to_room(cur_player->room);
    }
  }
  rstmbk();
}

/*
The module's midnight clean-up routine (the mcurou entry): steps the
counter that cycles through 0 to 3 and has the library routine at 9:167B
run three times.
Original address: 2:119B.
*/
STATIC void inf_midnight_cleanup(void) /* midnight clean-up */
{
  midnight_phase = (midnight_phase == 3) ? 0 : midnight_phase + 1;
  try_start_random_area();
  try_start_random_area();
  try_start_random_area();
}

/*
The module's delete-account routine (the dlarou entry), called with the
user-id of an account that is being deleted.  A character of that name
that is in play is taken out of the game.  The character's record is
deleted from the player file, and the group number it held (+0x5F) is
dealt with: if the character was the group's own founder (+0x5F equal
to its own number, +0x1E) every member of the group is cleared and the
group is dissolved; otherwise the character just leaves the group.
Original address: 2:11D7.
*/
STATIC void inf_delete_account(char* userid) /* a user account is deleted */
{
  struct player* p; /* the character in play, or NULL       */
  register int i;   /* index into the players               */

  setmbk(msg_block);
  if ((p = find_player_by_name(userid)) != NULL) {
    p->status.robot = 0;
    save_and_clear_player(p);
  }
  setbtv(player_file);
  if (obtbtv(&plr_buf, userid, 0, 5)) {
    delbtv();
    if (plr_buf.team > 0) {
      if (plr_buf.team == plr_buf.char_id) {
        /* the founder: clear the group number of every */
        /* member in play                               */
        for (i = 0; i < slot_count; i++) {
          if (player_array[i].status.in_game &&
              player_array[i].team == plr_buf.team) {
            player_array[i].team = 0;
          }
        }
        delete_team(plr_buf.team);
      } else {
        remove_team_member(plr_buf.team, plr_buf.char_id);
      }
    }
  }
  rstmbk();
}

/*
The module's shut-down routine (the finrou entry): every character in
play is taken out of the game, the player, library and room files are
closed and the room cache and the timed room items are saved.
Original address: 2:130A.
*/
STATIC void inf_shutdown(void) /* module shut-down                     */
{
  register int i; /* index into the players               */

  setbtv(player_file);
  setmbk(msg_block);
  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game) {
      player_array[i].status.robot = 0;
      save_and_clear_player(&player_array[i]);
    }
  }
  clsbtv(player_file);
  save_high_scores();
  setbtv(library_file);
  clsbtv(library_file);
  clear_timed_room_items();
  save_room_cache();
  clsbtv(room_file);
}

/*
Makes the in-memory player record of a user who has just logged in; the
argument is the channel (a negative one, as for the sysop's local
console, counts from the end of the array).  A record that already holds
a character only has its item slots cleared and the character put
through 2:1B6B.  A new one is zeroed, takes the account's user-id and
sex, the next record number, rolls its abilities with three d6 each and
is placed in a random start room (kind 4).
Original address: 2:13F2.
*/
int create_player_record(int usr) /* create player record                 */
{
  struct usracc* uap; /* the account of the user              */

  cur_player = &player_array[(usr >= 0) ? usr : -(usr + 1)];
  if (usr >= 0 && player_array[usr].char_id != 0) {
    /* the record is already in use: only the item slots are cleared */
    reduce_abilities(&player_array[usr]);
    setmem(&cur_player->items, 12, 0);
  } else {
    setmem(cur_player, sizeof(struct player), 0);
    if (usr >= 0) {
      uap = uacoff(usr);
      strcpy(cur_player->char_name, uap->userid);
      if (uap->sex == 'M') {
        cur_player->desc_msg = 107; /* 107: an M account    */
      } else {
        cur_player->desc_msg = 108; /* 108: the others      */
      }
      cur_player->status.sex = (uap->sex == 'M') ? 0 : 1;
      cur_player->char_id = next_slot; /* the number, key 1 */
      next_slot++;
    }
    /* the four abilities, 3d6 each */
    cur_player->strength = roll_d6() + roll_d6() + roll_d6();
    cur_player->dexterity = roll_d6() + roll_d6() + roll_d6();
    cur_player->unk_0x23 = roll_d6() + roll_d6() + roll_d6();
    cur_player->constitution = roll_d6() + roll_d6() + roll_d6();
    /* the points to spend: 65 less the first three abilities */
    cur_player->max_hits = 65 - (cur_player->strength + cur_player->dexterity +
                                 cur_player->constitution);
    if (cur_player->max_hits < 25) {
      cur_player->max_hits = 25; /* at least 25 points       */
    }
    if (cur_player->strength < 7) {
      cur_player->strength = 7; /* each ability is at       */
                                /* least 7            */
    }
    if (cur_player->dexterity < 7) {
      cur_player->dexterity = 7;
    }
    if (cur_player->constitution < 7) {
      cur_player->constitution = 7;
    }
    cur_player->sec_level = 0;
    cur_player->chan = usr; /* the channel, +0x3B       */
  }
  /* +0x26 keeps a copy of the points to spend */
  cur_player->hits = cur_player->max_hits;
  cur_player->status.new_char = 1;
  cur_player->protect_ticks = 6;
  cur_player->status.criminal = 0;
  cur_player->stun = 0;
  cur_player->room = get_room_by_number(4, rand() % 20 + 1);
  return (1);
}

/*
Rolls one six-sided die: 1 to 6.
Original address: 2:1748.
*/
STATIC int roll_d6(void) /* roll one six-sided die               */
{
  return (rand() % 6 + 1);
}

/*
Sets up the character that has just entered the game.  The sysop gets
every right bit (the 16-bit rights word at +0x69 is set bit by bit, and
the 4-bit field at bit 6 with a word AND and OR).  A group number that
names no group is cleared, and a group of the character's own number
that exists, while the character belongs to another group (or none), is
dissolved.  A character with the +0x2D bits 5-6 set (a saved position)
has the room it was in (+0x7B) looked up: a room of kind 0x1A or 0x1B
keeps its x, y, z in +0x6F, +0x71, +0x73, anything else clears the bits.
Original address: 2:175E.
*/
STATIC int init_entering_player(void) /* init entering player                 */
{
  struct room* rm; /* the room the character was in        */

  cur_player->repeat_deaths = 0;
  /* the sysop gets every right */
  if (sameas(usaptr->userid, "Sysop")) {
    cur_player->abilities.announce = 1;
    cur_player->abilities.warn = 1;
    cur_player->abilities.direct = 1;
    cur_player->abilities.radar = 1;
    cur_player->abilities.announced = 1;
    cur_player->abilities.locate = 1;
    cur_player->abilities.shield = 1;
    cur_player->abilities.integ_bomb = 1;
    cur_player->abilities.integ_rocket = 1;
    cur_player->abilities.integ_ammo = 1;
    cur_player->abilities.paint = 1;
    cur_player->abilities.telerupt = 1;
    cur_player->abilities.telerupt_on = 1;
    cur_player->status.integ_plastic = 1;
  }
  /* a group number that names no group is cleared */
  if (sameas(get_team_name(cur_player->team), " None")) {
    cur_player->team = 0;
    cur_player->status.captain = 0;
  }
  /* a group of the character's own number is dissolved */
  if (cur_player->team != cur_player->char_id &&
      strcmp(get_team_name(cur_player->char_id), " None") != 0) {
    delete_team(cur_player->char_id);
  }
  /* the saved position: look up the room the character was in */
  if (cur_player->status.claim != 0) {
    if (cur_player->priv_room == 0 ||
        (rm = get_room_by_number(0, cur_player->priv_room)) == NULL) {
      cur_player->status.claim = 0;
    } else if (rm->kind != 0x1B && rm->kind != 0x1A) {
      cur_player->status.claim = 0;
    } else if (rm->kind == 0x1B && cur_player->team == 0) {
      rm->kind = 0x1A;
    } else {
      cur_player->priv_x = rm->x;
      cur_player->priv_y = rm->y;
      cur_player->priv_z = rm->z;
    }
  }
  /* the library routine at 9:002A finishes the set-up */
  add_team_slot_entry();
  return (1);
}

/*
Turns the current character's room pointer into the room number before
the record is saved: the library routine 9:00DF is run first, then the
number stored in the room's first word replaces the pointer in the
record (+0x32).
Original address: 2:19F1.
*/
int room_pointer_to_number(void) /* room pointer to number               */
{
  int number; /* the room's number                    */

  free_team_slot_entry(cur_player);
  number = cur_player->room->number;
  cur_player->room = (struct room*)(long)number;
  return (1);
}

/*
Brings a character loaded from the player file back to life: the room
number saved in +0x32 is checked against the highest room number in the
room file (read with a get-last, option 13) and taken as 1 when it is
out of range, and the room is looked up (kind 5).  No opponent (+0x65).
Each of the six item slots is cleared unless it holds a valid item
number whose item has a kind that is not negative (a negative kind other
than -11 is a corrupt item).
Original address: 2:1A42.
*/
STATIC int restore_loaded_player(void) /* restore loaded player */
{
  int kind;        /* the kind of an item                  */
  struct room rec; /* the last record of the room file     */
  register int i;  /* the room number, then the item slot  */

  setbtv(room_file);
  getbtv(&rec, NULL, 0, 13);
  i = (int)cur_player->room;
  if (i > rec.number || i <= 0) {
    i = 1;
  }
  cur_player->room = get_room_cache();
  cur_player->room = get_room_by_number(5, i);
  cur_player->watching = NULL;
  for (i = 0; i < 6; i++) {
    if (cur_player->items[i] < 0 || cur_player->items[i] >= item_count ||
        ((kind = item_record(cur_player->items[i])->kind) < 0 && kind != -11)) {
      cur_player->items[i] = 0;
    }
  }
  return (1);
}

/*
Wears a character's ability scores down to a limit, as the original
does when a record is brought back: a score is worked out from the
abilities (+0x20, +0x21, +0x22), the points (+0x24) and the unsigned
word at +0x5C; if it is 15 or more (at most 75) abilities are lowered
one at a time at random until it has dropped to 15 or less, or none is
left to lower.
Original address: 2:1B6B.
*/
STATIC int reduce_abilities(struct player* p) /* reduce abilities */
{
  int score; /* the score worked out                 */

  score = (p->constitution + p->strength + p->dexterity + p->max_hits +
           p->request_points / 15 - 46) *
          15 / 10;
  if (score >= 15) {
    /* the score is held to 75 */
    if (score > 75) {
      score = 75;
    }
    do {
      /* an ability above its floor can still be lowered */
      if (p->constitution > 7 || p->dexterity > 7 || p->strength > 7 ||
          p->request_points > 14 || p->max_hits > 25) {
        /* one of the five at random; the points (+0x24) */
        /* cost 1, the others (+0x20..+0x22, +0x5C) 15   */
        switch (rand() % 5) {
          case 0:
            if (p->max_hits > 25) {
              p->max_hits--;
              score--;
            }
            break;
          case 1:
            if (p->dexterity > 7) {
              p->dexterity--;
              score -= 15;
            }
            break;
          case 2:
            if (p->strength > 7) {
              p->strength--;
              score -= 15;
            }
            break;
          case 3:
            if (p->constitution > 7) {
              p->constitution--;
              score -= 15;
            }
            break;
          case 4:
            if (p->request_points >= 15) {
              p->request_points -= 15;
              score -= 15;
            }
            break;
        }
      } else {
        /* nothing left to lower */
        score = 0;
      }
    } while (score > 15);
  }
  return (1);
}

/*
The add-on interface: another module calls this to make itself known to
this one.  It gives the one-time setup a chance to run, looks up the
module number of the add-on whose block it was given and enters the
block in the hook table.  It returns the add-on's module number.
Original address: 2:1C98.
*/
int EXPORT register_inf(char* addon) /* module registration block            */
{
  int number; /* the add-on's module number           */

  setup_game_once();
  number = find_or_add_module(addon);
  add_addon_entry(addon, number);
  return (number);
}

/*
Appends an add-on's block and its module number to the hook table.  The
table starts with room for 10 entries (60 bytes).  When it is full the
capacity is raised by 10, a new table with room for 10 entries more is
allocated, the entries are copied over, the old table is freed and the
capacity is raised by 10 again, so each step adds 20 entries (sic: the
copy length is taken after the first rise, so it reads 10 entries past
the end of the old table).  Returns 1.
Original address: 2:1CCB.
*/
STATIC int add_addon_entry(/* add addon entry                      */
                           char* addon, /* the add-on module's block */
                           int number)  /* the add-on's module number  */
{
  struct addon_entry* old; /* the old table while it is replaced   */

  addon_count++;
  if (addon_table == NULL) {
    addon_table = (struct addon_entry*)alcmem(60);
    addon_room = 10;
  }
  if (addon_count > addon_room) {
    /* grow the table (sic: see above) */
    old = addon_table;
    addon_room += 10;
    addon_table = (struct addon_entry*)alcmem((addon_room + 10) * 6);
    movmem(old, addon_table, addon_room * 6);
    galfree(old);
    addon_room += 10;
  }
  addon_table[addon_count - 1].block = (struct addon_block*)addon;
  addon_table[addon_count - 1].number = number;
  return (1);
}

/*
Runs the hook routine of the add-on module that has the given module
number, if it has one, passing the two arguments on.
Original address: 2:1D8A.
*/
void call_addon_hook(            /* call addon hook                      */
                     int number, /* the module number of the add-on        */
                     struct tact* act, /* passed on to the hook routine */
                     int arg) /* passed on to the hook routine          */
{
  int i; /* index into the hook table            */

  for (i = 0; i < addon_count; i++) {
    if (addon_table[i].number == number) {
      if (addon_table[i].block->hook == NULL) {
        return;
      }
      (*addon_table[i].block->hook)(act, arg);
      return;
    }
  }
}

/*
Builds the activation code this system should have and leaves it in
expected_code, for init__inf to compare with the option ACTCOD.  The code
is worked out from the system's registration number (bturno) and the
registration table.
Registration part (kept exactly as the original has it).
Original address: 2:1DE7.
*/
STATIC void build_activation_code(void) /* work out the activation code */
{
  char code[10]; /* the code letters, then the end mark   */

  code[0] = (bturno[regtable[0]] * bturno[regtable[1]] * regtable[2] +
             bturno[regtable[3]]) %
                26 +
            'A';
  code[1] =
      (bturno[regtable[4]] * regtable[5] + bturno[regtable[6]] * regtable[7] +
       bturno[regtable[8]] * regtable[9]) %
          26 +
      'A';
  code[2] = (bturno[regtable[10]] * regtable[11] +
             bturno[regtable[12]] * bturno[regtable[13]] + regtable[14]) %
                26 +
            'A';
  code[3] = (bturno[regtable[15]] + bturno[regtable[16]] +
             bturno[regtable[17]] + bturno[regtable[18]] * regtable[19]) %
                26 +
            'A';
  code[4] = (bturno[regtable[20]] + bturno[regtable[21]] * regtable[22] +
             bturno[regtable[23]]) %
                26 +
            'A';
  code[5] = (bturno[regtable[24]] * regtable[25] + bturno[regtable[26]] +
             regtable[27]) %
                26 +
            'A';
  code[6] = (bturno[regtable[28]] * bturno[regtable[29]]) % 26 + 'A';
  code[7] =
      (bturno[regtable[30]] + bturno[regtable[31]] * bturno[regtable[32]]) %
          26 +
      'A';
  code[8] = 0;
  strcpy(expected_code, code);
}
