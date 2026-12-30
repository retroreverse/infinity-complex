/***************************************************************************
 *                                                                         *
 *   INFCOMP.C                                                             *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the library.  Everything the game keeps in     *
 *   its own Btrieve file ELWICLIB.DAT is read and written here: the       *
 *   signs and the descriptions of items, the teams and the lists of       *
 *   areas.  The file holds one record layout for all of them, kept in     *
 *   one buffer; a record is found by its key text (" SIGNn", " NAMEn",    *
 *   " TEAMn", " AREAn").  The file also builds the lists of scores.       *
 *                                                                         *
 **************************************************************************/

#define INFCOMP_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/* a later routine that earlier ones call (near) */
STATIC void add_area_to_library(int number);

/*
0000  The Btrieve file ELWICLIB.DAT, opened once by the start-up code in
INF (opnbtv at 2:028F).  Shared: the header declares it for the other
files.  It has a value (NULL), so it sits ahead of the other data.
*/
BTVFILE* library_file = NULL;

/*
The key texts of the three kinds of record that the routines at 9:0008-095B
look up, each padded with blanks and then zeros to 25 bytes: 0004 " SIGN"
(the item descriptions), 001D " NAME" (the team names) and 0036 " TEAM"
(the member lists).  The routines write the number after the five letters
(itoa at key+5) and pass the whole text as the key.  They are file-scope
variables with a value (the code addresses them directly, never through
SCOPY@), in this order.
*/
static char sign_key[25] = " SIGN     ";
static char name_key[25] = " NAME     ";
static char team_key[25] = " TEAM     ";

/*
004F  The highest area number in use.  It starts at 30 and is raised by
the routine at 9:1354 when a new area is added to the library.
*/
int highest_area = 30;

/*
A 6-byte entry of the slot table and of the team table.
*/
struct slot_entry {
  int number; /* +0, 0 means the entry is free        */
  long value; /* +2                                   */
};

/*
The variables without a value, declared from the highest address down
(the compiler lays them out in reverse, so that they end up in the
order of their addresses).
*/

/*
0E9E  The record of ELWICLIB.DAT (346 bytes), the one buffer all the
routines of the file read into and write from.
*/
struct librec librec;

/*
011A-0E9D  3460 bytes: ten library records of 346 bytes, the cache of
the lookup routine at 9:1AAE (it compares the key at each 0x15A from
0x11A and copies the record).
*/
struct librec library_cache[10];

/*
00DE  Ten entries of 6 bytes (a team number, then a long), used by the
routines at 9:0839 (deletes the entry of a team and closes the gap) and
at 9:095B (add_team_score: the ten best teams, highest long first; the table is
read and written as the record SCORE, 9:0B8E and 9:0C60).
*/
struct slot_entry team_table[10];

/*
00A2  Ten entries of 6 bytes (the player's key at +0x1E of the player record,
then the score as a long), the ten best players, highest first (9:0FC2
keeps it sorted).  It is read and written as the record ISCORE (9:0B8E,
9:0C60) and shown by the high command.
*/
struct slot_entry player_table[10];

/*
009E  The table of the player slots' entries: alcmem(slots * 6) at 9:0008,
one 6-byte entry per slot.  The routine at 9:002A looks for the entry of
the current player's number (+0x5F of the player record), and when there
is none takes the first free entry (word 0) and fills it in: the word at
+0 is the player number, the long at +2 the result of the routine at
9:0AF8 for that number.
*/
struct slot_entry* slot_table;

STATIC int get_library_record(struct librec* rec, char* key, int keynum);
STATIC void forget_cached_record(void);
STATIC void update_library_record(struct librec* rec);

/*
Marker that opens the code of this object; it does nothing.
Original address: 9:0000.
*/
void EXPORT startinfcomp(void) /* marker: start of this object         */
{}

/*
Makes the table of the slots: one 6-byte entry for every player slot
(slot_count of them).  The entries start out zero (the kernel's
allocation is cleared).
Original address: 9:0008.
*/
void alloc_slot_table(void) /* make the slot table                  */
{
  slot_table = (struct slot_entry*)alcmem(slot_count * 6);
}

/*
Gives the current player an entry in the slot table.  The player's word
at +0x5F (a team number, or 0 for none) is looked for among the entries
first and nothing is done when it is there already, or when it is 0.
Otherwise the first free entry (number 0) takes the team number and, in
its long, the result of the routine at 9:0AF8 for that number.
Original address: 9:002A.
*/
void add_team_slot_entry(void) /* give the player a slot entry         */
{
  int i;

  if (cur_player->team != 0) {
    for (i = 0; i < slot_count; i++) {
      if (slot_table[i].number == cur_player->team) {
        return;
      }
    }
    for (i = 0; i < slot_count; i++) {
      if (slot_table[i].number == 0) {
        break;
      }
    }
    if (i < slot_count) {
      slot_table[i].value = get_team_score(cur_player->team);
      slot_table[i].number = cur_player->team;
    }
  }
}

/*
Takes a player away from the slot table when that player is the last one
of a team to leave.  Nothing happens for a player with a team number of 0,
nor while another player record has the same team number (the loop over
all the player records returns at the first one that is not this player).
Otherwise the slot entry of the team is found; the record " NAMEn" of the
team is read, the long of the slot entry is written into the first four
bytes of its text and the record is written back (9:1C92); and the slot
entry is cleared.
Original address: 9:00DF.
*/
void free_team_slot_entry(/* player leaves: free the entry        */
                          struct player* p) /* the player who leaves */
{
  long* stamp = (long*)librec.body.text;
  int i;

  if (p->team != 0) {
    for (i = 0; i < slot_count; i++) {
      if (p->team == player_array[i].team && &player_array[i] != p) {
        return;
      }
    }
    for (i = 0; i < slot_count; i++) {
      if (slot_table[i].number == p->team) {
        break;
      }
    }
    if (i < slot_count) {
      itoa(p->team, name_key + 5, 10);
      setbtv(library_file);
      if (get_library_record(&librec, name_key, 0)) {
        *stamp = slot_table[i].value;
        update_library_record(&librec);
      }
      slot_table[i].number = 0;
      slot_table[i].value = 0L;
      rstbtv();
    }
  }
}

/*
Prints the text of the library record named by the first word of the
command, for the current player.  The command line is made one string
again and put in lower case.  The record is looked for by its key (key 0).
A record whose count (+0x19) is above the player's byte at +0x5B is shown
as "name: text"; one that is not found, or is out of the player's reach,
gets a message instead (NOINFO when it is not found, UNAVAIL when the
player's rank is below the count).  Afterwards the player gets the prompt.
Original address: 9:0210.
*/
STATIC void show_library_entry(void) /* print a library record               */
{
  setbtv(library_file);
  restore_word_breaks(1);
  strlwr(margv[1]);
  if (get_library_record(&librec, margv[1], 0)) {
    if (cur_player->sec_level < librec.count) {
      prfmsg(UNAVAIL);
    } else {
      prf("\r%s: %s\r", capitalise_name(librec.key), librec.body.text);
    }
  } else {
    prfmsg(NOINFO);
  }
  send_or_discard_output(cur_player->chan);
}

/*
Reached by nothing in the module.  Looks along the six bytes at +0x0D of
the room the current player stands in for a byte equal to 1.  When there
is none it tells the player NOTERM and gives the prompt; otherwise it
runs the routine above.
Original address: 9:02BF.
*/
STATIC void terminal_info_command(void) /* info command at a terminal */
{
  int i;

  for (i = 0; i < 6 && cur_player->room->fixtures[i] != 1; i++) {
  }
  if (i == 6) {
    prfmsg(NOTERM);
    send_or_discard_output(cur_player->chan);
  } else {
    show_library_entry();
  }
}

/*
Looks up the record " SIGNn" and returns its count (+0x19), or -1 when
there is no such record.
Original address: 9:0311.
*/
int sign_line_count(            /* line count of a sign                 */
                    int number) /* the number after " SIGN"             */
{
  setbtv(library_file);
  itoa(number, sign_key + 5, 10);
  if (get_library_record(&librec, sign_key, 0)) {
    return (librec.count);
  }
  return (-1);
}

/*
Looks up the record " SIGNn" and returns its text (+0x1A, in the record
buffer), or the message BLANK when there is no such record.
Original address: 9:035E.
*/
char* get_sign_text(            /* text of a sign                       */
                    int number) /* the number after " SIGN"             */
{
  setbtv(library_file);
  itoa(number, sign_key + 5, 10);
  if (get_library_record(&librec, sign_key, 0)) {
    return (librec.body.text);
  }
  return (getmsg(BLANK));
}

/*
Writes the record " SIGNn": a count (+0x19) and a text.  A record that
is there is changed (9:1C92), otherwise a new one is inserted.
Original address: 9:03B1.
*/
void set_sign_text(            /* write a sign                         */
                   int number, /* the number after " SIGN"             */
                   char lines, /* the count to store                   */
                   char* text) /* the text to store                    */
{
  setbtv(library_file);
  itoa(number, sign_key + 5, 10);
  librec.count = lines;
  strcpy(librec.key, sign_key);
  strcpy(librec.body.text, text);
  if (obtbtv(NULL, sign_key, 0, 5)) {
    update_library_record(&librec);
  } else {
    insbtv(&librec);
  }
}

/*
Makes a team.  The team name must not be used already (qrybtv on key 2 of
the player file, which is the 0x37 bytes of the name).  The first free
slot-table entry takes the team number and a long of 0.  The record
" NAMEn" is inserted with a long of 0 in the first four bytes of the text,
the team name from +4 and the name of the current player behind it.  The
record " TEAMn" is inserted with a count of 1 and the team number as its
only member.  Returns 1, or 0 when the team name is used.
Original address: 9:0435.
*/
int create_team(            /* make a team                          */
                int number, /* the team number (the founder's)      */
                char* name) /* the name of the team                 */
{
  long* stamp = (long*)librec.body.text;
  int* members = (int*)librec.body.text;
  int i;

  setbtv(library_file);
  if (qrybtv(name, 2, 0x37)) {
    return (0);
  }
  for (i = 0; i < slot_count; i++) {
    if (slot_table[i].number == 0) {
      slot_table[i].number = number;
      slot_table[i].value = 0L;
      break;
    }
  }
  itoa(number, name_key + 5, 10);
  *stamp = 0L;
  strcpy(librec.key, name_key);
  librec.count = 1;
  strcpy(librec.body.text + 4, name);
  strcpy(librec.body.text + (strlen(name) + 5), cur_player->char_name);
  insbtv(&librec);
  itoa(number, team_key + 5, 10);
  strcpy(librec.key, team_key);
  members[0] = number;
  insbtv(&librec);
  return (1);
}

/*
Adds a member to a team: the player number goes to the end of the list of
the record " TEAMn" while the list has room (team_size members at most)
and the record is written back.  Returns 1, or 0 when the team does not
exist or is full.
Original address: 9:0578.
*/
int add_team_member(            /* add a member                         */
                    int team,   /* the team number                      */
                    int number) /* the player number to add             */
{
  int* members = (int*)librec.body.list;
  int n;

  setbtv(library_file);
  itoa(team, team_key + 5, 10);
  if (get_library_record(&librec, team_key, 0) &&
      (n = librec.count) < team_size) {
    members[n] = number;
    librec.count++;
    update_library_record(&librec);
    return (1);
  }
  return (0);
}

/*
Returns the name of a team: the text of the record " NAMEn" from +4, or
" None" when there is no such record.
Original address: 9:05FF.
*/
char* get_team_name(            /* name of a team                       */
                    int number) /* the team number                      */
{
  setbtv(library_file);
  itoa(number, name_key + 5, 10);
  if (get_library_record(&librec, name_key, 0)) {
    return (librec.body.text + 4);
  }
  return (" None");
}

/*
Returns the number of members of a team (the count of the record
" TEAMn"), or 0 when there is no such team.
Original address: 9:064E.
*/
int team_member_count(          /* number of members                    */
                      int team) /* the team number                      */
{
  setbtv(library_file);
  itoa(team, team_key + 5, 10);
  if (get_library_record(&librec, team_key, 0)) {
    return (librec.count);
  }
  return (0);
}

/*
Lists the members of a team to the current player.  The record
" TEAMn" holds the player numbers; each is read from the player file by
its number (key 1) into the shared player buffer and printed as
"Citizen name", with " (Captain)" after the one whose number is the
team's.  Afterwards the player gets the prompt.
Original address: 9:069A.
*/
void list_team_members(          /* list the members                     */
                       int team) /* the team number                      */
{
  int* members = (int*)librec.body.list;
  int i;

  setbtv(library_file);
  itoa(team, team_key + 5, 10);
  if (get_library_record(&librec, team_key, 0)) {
    setbtv(player_file);
    for (i = 0; i < librec.count; i++) {
      if (obtbtv(&plr_buf, &members[i], 1, 5)) {
        prf("Citizen %s", plr_buf.char_name);
        if (plr_buf.char_id == team) {
          prf(" (Captain)");
        }
        prf("\r");
      }
    }
    send_or_discard_output(cur_player->chan);
    rstbtv();
  }
  rstbtv();
}

/*
Takes a member out of a team: every place in the list of the record
" TEAMn" that holds the player number is closed up by moving the rest of
the list down, the count is lowered and the record is written back.
Original address: 9:078B.
*/
void remove_team_member(            /* take a member out                    */
                        int team,   /* the team number                      */
                        int number) /* the player number to take out        */
{
  int* members = (int*)librec.body.list;
  int i;

  setbtv(library_file);
  itoa(team, team_key + 5, 10);
  if (get_library_record(&librec, team_key, 0)) {
    for (i = 0; i < librec.count; i++) {
      if (members[i] == number) {
        movmem(&members[i] + 1, &members[i], (librec.count - i - 1) * 2);
        librec.count--;
        update_library_record(&librec);
      }
    }
  }
}

/*
Removes a team altogether: its entry in the slot table, its records
" TEAMn" and " NAMEn" from the library file, and its entry in the team
table, whose later entries move up one place (the last one is cleared).
Original address: 9:0839.
*/
void delete_team(          /* remove a team                        */
                 int team) /* the team number                      */
{
  int i;

  setbtv(library_file);
  for (i = 0; i < slot_count; i++) {
    if (slot_table[i].number == team) {
      slot_table[i].number = 0;
      slot_table[i].value = 0L;
    }
  }
  itoa(team, team_key + 5, 10);
  itoa(team, name_key + 5, 10);
  if (obtbtv(NULL, team_key, 0, 5)) {
    forget_cached_record();
    delbtv();
  }
  if (obtbtv(NULL, name_key, 0, 5)) {
    forget_cached_record();
    delbtv();
  }
  for (i = 0; i < 10; i++) {
    if (team_table[i].number == team) {
      if (i == 9) {
        setmem(&team_table[i], 6, 0);
      } else {
        movmem(&team_table[i + 1], &team_table[i], (10 - i - 1) * 6);
        setmem(&team_table[9], 6, 0);
      }
      i--;
    }
  }
}

STATIC int get_library_record(struct librec* rec, char* key, int keynum);
STATIC void update_library_record(struct librec* rec);

/*
Adds points to a team's score.  The team's long is in its entry of the
slot table when the team has a player on line; otherwise it is in the
text of the record " NAMEn" of the library (the first four bytes of the
text), which is read and written back (9:1C92).  The new total is left
in the first four bytes of the text of the record in the buffer.  A
team whose total is above the lowest of the ten best (the team table)
is then put in the table at its place, sorted from the highest total
down: an entry the team had already is taken out first and the entries
after it move up one place, the last entry is cleared.
Original address: 9:095B.
*/
void add_team_score(            /* add team score                       */
                    int team,   /* the team number                      */
                    int points) /* the points to add (may be negative)  */
{
  long* stamp = (long*)librec.body.text;
  int i;

  /* A team with a player on line keeps its total in the slot table.  */
  for (i = 0; i < slot_count; i++) {
    if (slot_table[i].number == team) {
      slot_table[i].value += points;
      *stamp = slot_table[i].value;
      break;
    }
  }
  /* No slot entry: the total is in the record " NAMEn" of the file.  */
  if (i == slot_count) {
    itoa(team, name_key + 5, 10);
    setbtv(library_file);
    if (get_library_record(&librec, name_key, 0)) {
      *stamp += points;
      update_library_record(&librec);
    }
  }
  /* Better than the tenth: take the team's old entry out (the entries
     after it move up), then open a gap at the new place and fill it. */
  if (*stamp > team_table[9].value) {
    for (i = 0; i < 10 && team_table[i].number != team; i++) {
    }
    if (i < 10) {
      if (i < 9) {
        movmem(&team_table[i + 1], &team_table[i], (9 - i) * 6);
      }
      setmem(&team_table[9], 6, 0);
    }
    for (i = 0; team_table[i].value > *stamp; i++) {
    }
    movmem(&team_table[i], &team_table[i + 1], (9 - i) * 6);
    team_table[i].number = team;
    team_table[i].value = *stamp;
  }
}

/*
Gives the score of a team: the long in its slot table entry when the team
has a player on line, otherwise the long in the first four bytes of the
text of its record " NAMEn".  A team number of 0, or a team without a
record, has the score 0.
Original address: 9:0AF8.
*/
long get_team_score(          /* get team score                       */
                    int team) /* the team number                      */
{
  long* stamp = (long*)librec.body.text;
  int i;

  if (team != 0) {
    for (i = 0; i < slot_count; i++) {
      if (slot_table[i].number == team) {
        return (slot_table[i].value);
      }
    }
    itoa(team, name_key + 5, 10);
    setbtv(library_file);
    if (get_library_record(&librec, name_key, 0)) {
      return (*stamp);
    }
  }
  return (0L);
}

/*
Reads the two tables of the best scores from the library file: the ten
best teams from the record " SCORE" and the ten best players from the
record " ISCORE", 60 bytes each from the start of the text.  A table
whose record is not there is cleared.
Original address: 9:0B8E.
*/
void load_high_scores(void) /* load high scores                     */
{
  setbtv(library_file);
  setmem(&librec, 346, 0);
  strcpy(librec.key, " SCORE");
  if (obtbtv(&librec, librec.key, 0, 5)) {
    movmem(librec.body.text, team_table, 60);
  } else {
    setmem(team_table, 60, 0);
  }
  setmem(&librec, 346, 0);
  strcpy(librec.key, " ISCORE");
  if (obtbtv(&librec, librec.key, 0, 5)) {
    movmem(librec.body.text, player_table, 60);
  } else {
    setmem(player_table, 60, 0);
  }
}

/*
Writes the two tables of the best scores to the library file, as records
" SCORE" (teams) and " ISCORE" (players): the 60 bytes of the table go to
the start of the text.  A record that is in the file is updated (9:1C92),
otherwise it is inserted.
Original address: 9:0C60.
*/
void save_high_scores(void) /* save high scores                     */
{
  setbtv(library_file);
  setmem(&librec, 346, 0);
  strcpy(librec.key, " SCORE");
  movmem(team_table, librec.body.text, 60);
  if (obtbtv(NULL, librec.key, 0, 5)) {
    update_library_record(&librec);
  } else {
    insbtv(&librec);
  }
  setmem(&librec, 346, 0);
  strcpy(librec.key, " ISCORE");
  movmem(player_table, librec.body.text, 60);
  if (obtbtv(NULL, librec.key, 0, 5)) {
    update_library_record(&librec);
  } else {
    insbtv(&librec);
  }
}

/*
Shows the lists of the best scores to the current player: the teams
("Team/Score"), then the players ("Player/Score"), best first.  A team
table entry whose team has no name any more (get_team_name gives
" None") is taken out of the table first and the entries after it move
up.  A player is found on line by the number in key 1 of the player
record (9:0E4F); one that is not on line is read from the player file
into the buffer.  Each line is the title of the player's rank, the name
and the score; a rank of 5 or more is "Philosopher-King".  The best
player gets a note after the line.
Original address: 9:0D3C.
*/
void high_command(void) /* high scores command                  */
{
  struct player* q;
  int i;
  int j;

  /* The teams first.  A team that has no name any more drops out.    */
  prf("\rTeam/Score\r");
  for (i = 0; i < 10; i++) {
    if (sameas(get_team_name(team_table[i].number), " None")) {
      if (i == 9) {
        setmem(&team_table[i], 6, 0);
      } else {
        movmem(&team_table[i + 1], &team_table[i], (10 - i - 1) * 6);
        setmem(&team_table[9], 6, 0);
      }
    }
    /* Only the teams that have a score are shown.                 */
    if (team_table[i].value != 0) {
      prf("%s %s\r", get_team_name(team_table[i].number),
          l2as(team_table[i].value));
    }
  }
  /* Then the players.  Look for the player on line by the +0x1E key  */
  /* and read the record from the player file when nobody is.         */
  prf("\rPlayer/Score\r");
  setbtv(player_file);
  for (i = 0; i < 10; i++) {
    if (player_table[i].value != 0) {
      q = &plr_buf;
      for (j = 0; j < slot_count; j++) {
        if (player_array[j].char_id == player_table[i].number) {
          q = &player_array[j];
          break;
        }
      }
      /* Not on line: read the record into the file buffer.     */
      if (q == &plr_buf) {
        obtbtv(&plr_buf, (char*)&player_table[i].number, 1, 5);
      }
      /* Rank title, name and score.                         */
      prf("%s %s %s",
          (q->sec_level < 5) ? rank_names[q->sec_level] : "Philosopher-King", q,
          l2as(player_table[i].value));
      /* The best player gets a note after the line.            */
      if (i == 0) {
        prf(" --- The Big Enchilada");
      }
      prf("\r");
    }
  }
  outprf(usrnum);
}

/*
Wipes the teams out of the library file: every record whose key 1 is
"TEAM" (the member lists) and then every one whose key 1 is "NAME" (the
team names) is deleted.  The current player is told (TEAMGONE) and the
message is sent on (send_or_discard_output, to the player's channel).
Original address: 9:0F4E.
*/
void clear_all_teams(void) /* clear all teams                      */
{
  setbtv(library_file);
  while (obtbtv(NULL, "TEAM", 1, 5)) {
    delbtv();
  }
  while (obtbtv(NULL, "NAME", 1, 5)) {
    delbtv();
  }
  prfmsg(TEAMGONE);
  send_or_discard_output(cur_player->chan);
}

/*
Gives a player experience.  The amount is added to the word at +0x61, the
player's score (experience).  A fifth of the amount and 1 are added to the
unsigned word at +0x5C, which stops at 64000.  When the score is over
10000 the player goes up a rank (the byte at +0x5B; ranks 0-4 have a title
in rank_names, higher ones are "Philosopher-King"): 10000 is taken off
the score, the player is told (CONGRATS), a second message is made for the
others (CONGRATD, with the word for the two bits at +0x2C, bits 3-4) and
sent to everybody on line (send_to_all_players).  The score is stored
back.  With 10000 for every rank gained added on, the total decides the
place in the table of the ten best players (player_table, by the player's
key at +0x1E): an entry the player had already is taken out and the
entries after it move up one place, then a gap is opened at the place of
the total and filled.
Original address: 9:0FC2.
*/
void add_player_experience(/* add player experience                */
                           struct player*
                               p, /* the player who gains experience      */
                           int amount) /* the experience gained */
{
  int i = 0;
  long total = p->score + amount;

  /* The points at +0x5C grow by a fifth and 1, up to 64000.           */
  if ((long)p->request_points + (long)amount / 5 + 1 < 64000L) {
    p->request_points += amount / 5 + 1;
  } else {
    p->request_points = 64000U;
  }
  /* Over 10000: the player goes up a rank and everybody is told.     */
  if (total > 10000L) {
    p->sec_level++;
    prfmsg(CONGRATS,
           (p->sec_level < 5) ? rank_names[p->sec_level] : "Philosopher-King");
    total -= 10000L;
    send_or_discard_output(p->chan);
    prfmsg(CONGRATD,
           (p->sec_level < 5) ? rank_names[p->sec_level] : "Philosopher-King",
           p, pronoun_words[p->status.sex]);
    send_to_all_players();
  }
  /* The score is stored; the ranks gained count 10000 each in the table. */
  p->score = (int)total;
  total += (long)(int)p->sec_level * 10000L;
  /* Better than the tenth: move the player's old entry out, put the new
     one in at its place, as the team table is kept above.            */
  if (total > player_table[9].value) {
    for (; i < 10 && player_table[i].number != p->char_id; i++) {
    }
    if (i < 10) {
      movmem(&player_table[i + 1], &player_table[i], (9 - i) * 6);
    }
    for (i = 0; player_table[i].value > total; i++) {
    }
    movmem(&player_table[i], &player_table[i + 1], (9 - i) * 6);
    player_table[i].number = p->char_id;
    player_table[i].value = total;
  }
}

STATIC void raise_highest_area(void);
STATIC void update_library_record(struct librec* rec);

/*
Looks for an area number in the list of the area record that is in the
buffer.  The list (+0x1A) holds librec.count numbers (+0x19).  Returns 1
when the number is in the list, 0 when it is not.
Original address: 9:11ED.
*/
STATIC int area_list_has_number(int number) /* area list has number */
{
  int* list = librec.body.list;
  int i;

  for (i = 0; i < librec.count; i++) {
    if (list[i] == number) {
      return (1);
    }
  }
  return (0);
}

/*
Adds an area number to the library.  The number goes to the end of the
list of the record in the buffer and the record is written back (9:1C92)
while the list has room (60 numbers); when the list is full the record
is not changed, a new record is made instead: the number in its key
(the text after " AREA") is raised by one, the list starts again with
only this number and the record is inserted.  The file is first set up
for the call with setbtv.
Original address: 9:1228.
*/
STATIC void add_area_to_library(int number) /* add area to library */
{
  int* list = librec.body.list;
  int k;

  setbtv(library_file);
  if (librec.count < 60) {
    list[librec.count] = number;
    librec.count++;
    obtbtv(NULL, &librec, 0, 5);
    update_library_record(&librec);
  } else {
    k = (int)atol(librec.key + 5);
    k++;
    itoa(k, librec.key + 5, 10);
    librec.count = 1;
    *list = number;
    insbtv(&librec);
  }
}

/*
Walks the area records of the library from " AREA0" up, as long as the
file has one.  With an area number it returns 1 as soon as a record
lists that number.  With 0 it raises the highest area number in use from
every record (9:1354) and in the end returns 0, like for a number that is
in no record.  The loop counter is the number of the key, written back
over the end of the key text (+5).
Original address: 9:12C0.
*/
int find_area_in_library(int number) /* find area in library                 */
{
  int i = 0;
  char key[25] = " AREA0    ";

  setbtv(library_file);
  while (obtbtv(&librec, key, 0, 5)) {
    if (number == 0) {
      raise_highest_area();
    } else if (area_list_has_number(number)) {
      return (1);
    }
    itoa(++i, key + 5, 10);
  }
  itoa(--i, key + 5, 10);
  return (0);
}

/*
Raises the highest area number in use (highest_area, 004F) above every
number in the list of the record in the buffer.
Original address: 9:1354.
*/
STATIC void raise_highest_area(void) /* raise highest area                   */
{
  int* list = librec.body.list;
  int i;

  for (i = 0; i < librec.count; i++) {
    if (list[i] > highest_area) {
      highest_area = list[i] + 1;
    }
  }
}

STATIC void add_area_to_library(int number);
STATIC void spread_area_through_exit(int number, int dir, int area);
STATIC int start_new_area(int number, int dir);

/*
Walks from a room along one exit and writes the area number into the
rooms it reaches.  A room can have two area words (+0x08, +0x0A); the
first free one gets the number.  The room has to be under the kind limit
(+0x13 of 3 or less), numbered 524 or more, open in that direction and
not the room kept in goal_room.  Its exit in the direction the walk
came from is closed (an exit word with every field cleared), the room
kind is set to 14 when it already had one and to the direction's pair
number plus one otherwise, and the room beyond is treated the same way:
its exit back is closed and the walk goes on through that room, calling
this routine again for its exit in the same direction.
Original address: 9:1399.
*/
STATIC void spread_area_through_exit(/* spread area through exit             */
                                     int number, /* the room to start from */
                                     int dir,    /* the exit (0-5) followed    */
                                     int area)   /* the area number written   */
{
  struct room* r;     /* the room being worked on             */
  struct exitbits ex; /* an exit word with every field zero   */

  /* an exit word with every field cleared: no exit */
  ex.strength = 0;
  ex.opening = 0;
  ex.is_open = 0;
  ex.damaged = 0;
  ex.stuck = 0;
  ex.locked = 0;
  ex.b7_8 = 0;
  ex.b11_15 = 0;
  /* the room must be free for the area: a free area word (+0x08 or
     +0x0A), room kind +0x13 of 3 or less.  The first argument of the
     room lookup is a different number (50 to 55) at each call */
  r = get_room_by_number(50, number);
  if ((r->area[0] == 0 || r->area[1] == 0) && r->kind <= 3 &&
      r->number >= 524 && r->exits[dir].strength != 0 &&
      r->number != goal_room) {
    if (r->area[0] != 0) {
      r->area[1] = area;
    } else {
      r->area[0] = area;
    }
    /* close the exit back and set the kind of the room */
    r->exits[opposite_dir[dir]] = ex;
    r->kind = (r->kind != 0) ? 14 : dir / 2 + 1;
    /* the room beyond: its exit leading back is closed, then the
       walk goes on from the room after it */
    r = get_room_by_number(51, r->link[opposite_dir[dir]]);
    r->exits[dir] = ex;
    r = get_room_by_number(52, r->link[dir]);
    if (r->link[dir] != 0) {
      spread_area_through_exit(r->link[dir], dir, area);
    }
  }
}

/*
Starts a new area at a room: gives the area a number and writes it into
the rooms around.  The room must have an exit in the given direction and
a free area word, a kind byte of 0, and not be the room kept in
goal_room.  The area number is the room's own number made negative
for direction 4 (the room above), otherwise the next free number
(highest_area, 22:004F); it must not be in the library yet
(find_area_in_library).  The room beyond the exit has to be free for an
area as well (a free area word, kind under 4, number over 523, open in the
direction, not goal_room).  When all that holds the number goes into
the first free area word of the starting room, is added to the library
(the area records of 9:1228), the room kind becomes the direction's pair
number plus one and the walk goes on through the room beyond (9:1399).
Returns 1 when an area was started, 0 when not.
Original address: 9:150E.
*/
STATIC int start_new_area(            /* start new area                       */
                          int number, /* the room to start from               */
                          int dir)    /* the exit (0-5) to start through      */
{
  struct room* r; /* the room being worked on             */
  int n;          /* the number of the starting room      */
  int area;       /* the number of the new area           */

  r = get_room_by_number(53, number);
  if (r->link[dir] != 0 && (r->area[0] == 0 || r->area[1] == 0) &&
      r->kind == 0 && (n = r->number) != goal_room) {
    if (dir == 4) {
      area = -n;
    } else {
      area = highest_area++;
    }
    if (find_area_in_library(area) == 0 &&
        ((r = get_room_by_number(55, r->link[dir]))->area[0] == 0 ||
         r->area[1] == 0) &&
        r->kind < 4 && r->number > 523 && r->exits[dir].strength != 0 &&
        r->number != goal_room) {
      r = get_room_by_number(54, number);
      if (r->area[0] != 0) {
        r->area[1] = area;
      } else {
        r->area[0] = area;
      }
      add_area_to_library(area);
      r->kind = dir / 2 + 1;
      spread_area_through_exit(r->link[dir], dir, area);
      return (1);
    }
  }
  return (0);
}

/*
Makes up to 50 tries to start a new area at a room picked at random.
The last room of the file gives the highest room number; a room number
from 524 up to it is drawn, the room is read and the rooms of the same
place on the even coordinates (each of x, y and z rounded down to an
even number) are looked up.  When there is a room there a direction is
drawn (0-4) and the area is started through it (9:150E); the loop ends
when one try succeeds.
Original address: 9:167B.
*/
void try_start_random_area(void) /* try start random area                */
{
  int n;          /* the room number drawn                */
  int x;          /* the room's x rounded down to even    */
  int y;          /* y, the same                          */
  int z;          /* z, the same                          */
  int last;       /* the highest room number              */
  struct room* r; /* the room at x, y, z                  */
  int i = 0;      /* the number of tries                  */

  setbtv(room_file);
  getbtv(&room_buf, NULL, 0, 13);
  last = room_buf.number;
  do {
    n = rand() % (last - 523) + 524;
    obtbtv(&room_buf, &n, 0, 5);
    i++;
    x = room_buf.x - room_buf.x % 2;
    y = room_buf.y - room_buf.y % 2;
    z = room_buf.z;
  } while (((r = get_room_by_place(x, y, z)) == NULL ||
            start_new_area(r->number, rand() % 5) == 0) &&
           i < 50);
}

/*
Makes the first area record of the library file when it is missing.  The
record " AREA0" holds the numbers of the first 26 areas.  The list is an
automatic array with a value, which the compiler copies from the data
(the hidden copy at 22:006A, in the data above), and it is copied into the
record at +0x1A.
The key text is written out to the full 25 bytes of the key field, as the
original has it (the pool holds the 10 letters and 15 zero bytes at 22:108A).
Original address: 9:1773.
*/
void make_first_area_record(void) /* make first area record               */
{
  int list[26] = {1,   2,  3,    -31,  5,  6,  7,  8,  -4, 10,   11, 12, 13,
                  -98, 15, -124, -174, 18, 19, 20, 21, 22, -512, 24, 25, 26};

  setbtv(library_file);
  if (obtbtv(NULL, " AREA0    \0\0\0\0\0\0\0\0\0\0\0\0\0\0", 0, 5) == 0) {
    strcpy(librec.key, " AREA0    \0\0\0\0\0\0\0\0\0\0\0\0\0\0");
    librec.count = 26; /* the number of areas in the list     */
    movmem(list, librec.body.list, 52);
    insbtv(&librec);
  }
}

/*
Records the name of an add-on module in the library and returns its
number.  The records " MODULEnn" of ELWICLIB.DAT hold the module number in
the key (the text after " MODULE") and the module's name in the body
(+0x1A).  The file is read from " MODULE00" on, record after record, while
the key still starts with " MODULE".  When a record carries the name
(sameas ignores case) its number is returned.  Otherwise the number of the
last record seen, plus one, is the new module's number: a record " MODULEn"
with the name is inserted and the number returned.
Original address: 9:17ED.
*/
int find_or_add_module(            /* find or add an add-on module         */
                       char* name) /*   the add-on module's name           */
{
  int n = 0;   /* number of the last record seen       */
  int off = 7; /* where the number starts in the key   */

  setbtv(library_file);
  setmem(&librec, 346, 0);
  strcpy(librec.key, " MODULE00");
  while (obtbtv(&librec, &librec, 0, 8)) {
    if (sameto(" MODULE", librec.key) == 0) {
      break;
    }
    if (sameas(librec.body.text, name)) {
      rstbtv();
      return ((int)atol(&librec.key[off]));
    }
    n = (int)atol(&librec.key[off]);
  }
  setmem(&librec, 346, 0);
  sprintf(librec.key, " MODULE%d", ++n);
  strcpy(librec.body.text, name);
  insbtv(&librec);
  rstbtv();
  return (n);
}

/*
Reads the descriptions of the items from the library into the item table.
The records " ITEMnn" (the key text after " ITEM" is the item number) hold
a 40-byte item record in the body (+0x1A); each is copied into its slot of
the table (the table is grown first when the number is past its end) and
the table's count is raised to cover it.  Always returns 1.
Original address: 9:18E8.
*/
int load_item_records(void) /* load item records                    */
{
  int n;
  int off = 5; /* where the number starts in the key   */

  setbtv(library_file);
  setmem(&librec, 346, 0);
  strcpy(librec.key, " ITEM00");
  while (obtbtv(&librec, &librec, 0, 8)) {
    if (sameto(" ITEM", librec.key) == 0) {
      break;
    }
    if ((n = (int)atol(&librec.key[off])) >= item_capacity) {
      grow_item_table();
    }
    movmem(librec.body.text, &item_table[n], 40);
    if (item_count <= n) {
      item_count = n + 1;
    }
  }
  rstbtv();
  return (1);
}

/*
Writes an item record back to its library record " ITEMnnn" (unreferenced:
nothing in the module calls it).  The record is built in the buffer, read
with the file's own key, and rewritten when it exists.  Always returns 1.
Original address: 9:19C6.
*/
STATIC int update_item_record(       /* update item record                   */
                              int n, /*   the item number                    */
                              struct item* it) /*   the 40-byte item record */
{
  setmem(&librec, 346, 0);
  sprintf(librec.key, " ITEM%3.3d", n);
  movmem(it, librec.body.text, 40);
  setbtv(library_file);
  if (obtbtv(NULL, librec.key, 0, 5)) {
    updbtv(&librec);
  }
  rstbtv();
  return (1);
}

/*
Inserts a new item record " ITEMnnn" into the library.  Always returns 1.
Original address: 9:1A46.
*/
int insert_item_record(       /* insert item record                   */
                       int n, /*   the item number                    */
                       struct item* it) /*   the 40-byte item record */
{
  setmem(&librec, 346, 0);
  sprintf(librec.key, " ITEM%3.3d", n);
  movmem(it, librec.body.text, 40);
  setbtv(library_file);
  insbtv(&librec);
  rstbtv();
  return (1);
}

/*
Reads a library record through the cache of the ten most recently used
records (library_cache, oldest first).  keynum 0 looks for the key text,
1 for the 4 bytes at +1 and 2 for the 50 bytes at +0x1E.  A cached record
is copied to the caller's buffer and moved to the end of the cache.  When
it is not cached the record is read from the file; the cache is shifted
down by one and the record put at the end.  Returns 1 when found, 0 when
the file has no such record.
(sic) keynums 1 and 2 compare the key with the record that is in the
buffer librec, not with the cache entries, so a hit there depends on
whatever the buffer holds and the entry taken is always the first.
Original address: 9:1AAE.
*/
STATIC int get_library_record(/* get library record                   */
                              struct librec* rec, /*   the buffer to fill */
                              char* key,          /*   the key to look for          */
                              int keynum) /*   which of the three keys */
{
  int i;
  int found = -1;
  long* k;

  /* look for the record in the cache, by the key the caller named */
  if (keynum == 0) {
    for (i = 0; i < 10; i++) {
      if (strncmp(key, library_cache[i].key, 25) == 0) {
        found = i;
        break;
      }
    }
  } else if (keynum == 1) {
    /* the 4 bytes at +1 (a long) */
    k = (long*)key;
    for (i = 0; i < 10; i++) {
      if (*k == *(long*)&librec.key[1]) {
        found = i;
        break;
      }
    }
  } else if (keynum == 2) {
    /* the 50 bytes at +0x1E */
    for (i = 0; i < 10; i++) {
      if (strncmp(key, &librec.body.text[4], 50) == 0) {
        found = i;
        break;
      }
    }
  }
  /* cached: hand it out and make it the newest entry */
  if (found != -1) {
    movmem(&library_cache[found], rec, 346);
    movmem(&library_cache[found + 1], &library_cache[found], (9 - found) * 346);
    movmem(rec, &library_cache[9], 346);
    return (1);
  }
  /* not cached: read the file, shift the cache down, add it at the end */
  setbtv(library_file);
  if (obtbtv(rec, key, keynum, 5)) {
    movmem(&library_cache[1], &library_cache[0], 3114);
    movmem(rec, &library_cache[9], 346);
    rstbtv();
    return (1);
  }
  rstbtv();
  return (0);
}

/*
Takes the record that the file is positioned on out of the cache: the
entries after it move down one place and the last entry is cleared.
Original address: 9:1C13.
*/
STATIC void forget_cached_record(void) /* forget cached record */
{
  int i;

  for (i = 0; i < 10; i++) {
    if (strncmp(library_cache[i].key, library_file->data, 25) == 0) {
      if (i < 9) {
        movmem(&library_cache[i + 1], &library_cache[i], (10 - i - 1) * 346);
      }
      setmem(&library_cache[9], 346, 0);
      break;
    }
  }
}

/*
Writes a library record back to the file: the cached copy with the same
key is refreshed first, then the file is positioned on the record (getbtv
by the key in the record) and the record is updated.
Original address: 9:1C92.
*/
STATIC void
update_library_record(/* update library record                */
                      struct librec* rec) /*   the record to write */
{
  int i;

  for (i = 0; i < 10; i++) {
    if (strncmp(library_cache[i].key, rec->key, 25) == 0) {
      movmem(rec, &library_cache[i], 346);
      break;
    }
  }
  getbtv(NULL, rec, 0, 5);
  updbtv(rec);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 9:1D09.
*/
void EXPORT endinfcomp(void) /* end marker of the library (empty)    */
{}
