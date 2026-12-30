/***************************************************************************
 *                                                                         *
 *   INFCMDS.C                                                             *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the command dispatcher.  The word the player   *
 *   types is looked up in a sorted table of commands (a binary search),   *
 *   the player's state decides whether the command may run now, and the   *
 *   command's routine is called.  The file also holds the "help" and      *
 *   "restart" commands, and two small routines that put "a" or "an" in    *
 *   front of a name and that capitalise a name.                           *
 *                                                                         *
 **************************************************************************/

#define INFCMDS_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
The file's own function that the command table names but that no other
file calls.
*/
STATIC void restart_command(void);

/*
0000  The command table: 81 entries of 9 bytes, in the alphabetical order
the binary search needs.  Each entry is the command word (a far pointer
to its text), the routine that runs the command (called without
arguments) and a byte that the dispatcher copies to cmd_access and
tests against the player's state before it runs the routine (+0x08, the
access bits: 0 for a command that is always allowed; the values in use
are 1, 2, 8, 10, 16, 20, 34 and 66).  Several words share one routine
("n" and "north", "get" and "take").  The words are the first literals
of the file.
*/
struct command infcmds_table[81] = {{"?", help_topic_command, 0},
                                    {"ability", ability_command, 8},
                                    {"accept", accept_reject_command, 8},
                                    {"act", activate_command, 16},
                                    {"activate", activate_command, 16},
                                    {"aim", shoot_command, 20},
                                    {"announce", announce_command, 10},
                                    {"arm", activate_command, 16},
                                    {"attack", attack_command, 20},
                                    {"clear", clear_all_teams, 1},
                                    {"close", close_command, 0},
                                    {"d", move_command, 0},
                                    {"deact", deactivate_command, 16},
                                    {"deactivate", deactivate_command, 16},
                                    {"direct", direct_command, 8},
                                    {"disable", ability_command, 8},
                                    {"disarm", deactivate_command, 16},
                                    {"disband", disband_command, 0},
                                    {"down", move_command, 0},
                                    {"drop", drop_command, 8},
                                    {"e", move_command, 0},
                                    {"east", move_command, 0},
                                    {"eject", eject_command, 0},
                                    {"examine", look_command, 0},
                                    {"form", form_team_command, 8},
                                    {"get", get_command, 8},
                                    {"glue", glue_command, 8},
                                    {"go", move_command, 0},
                                    {"grab", get_command, 8},
                                    {"help", help_topic_command, 0},
                                    {"high", high_command, 0},
                                    {"hit", attack_command, 20},
                                    {"integrate", integrate_command, 8},
                                    {"inv", inventory_command, 0},
                                    {"inventory", inventory_command, 0},
                                    {"items", items_command, 0},
                                    {"kick", kick_command, 20},
                                    {"locate", locate_command, 8},
                                    {"long", long_short_command, 0},
                                    {"look", look_command, 0},
                                    {"move", move_command, 0},
                                    {"n", move_command, 0},
                                    {"north", move_command, 0},
                                    {"open", open_command, 0},
                                    {"paint", paint_command, 10},
                                    {"punch", kick_command, 20},
                                    {"radar", radar_command, 8},
                                    {"radio", radio_command, 2},
                                    {"ready", ready_command, 0},
                                    {"recharge", recharge_command, 8},
                                    {"recruit", recruit_command, 8},
                                    {"reject", accept_reject_command, 8},
                                    {"repair", repair_command, 8},
                                    {"report", report_command, 8},
                                    {"req", request_command, 8},
                                    {"request", request_command, 8},
                                    {"resign", resign_command, 0},
                                    {"restart", restart_command, 0},
                                    {"rocket", rocket_command, 20},
                                    {"roster", roster_command, 0},
                                    {"s", move_command, 0},
                                    {"say", say_command, 2},
                                    {"shoot", shoot_command, 20},
                                    {"short", long_short_command, 0},
                                    {"shout", say_command, 34},
                                    {"south", move_command, 0},
                                    {"stat", stat_command, 0},
                                    {"suicide", restart_command, 0},
                                    {"take", get_command, 8},
                                    {"telerupt", telerupt_command, 8},
                                    {"throw", throw_command, 8},
                                    {"u", move_command, 0},
                                    {"up", move_command, 0},
                                    {"w", move_command, 0},
                                    {"warn", warn_command, 8},
                                    {"watch", watch_command, 8},
                                    {"west", move_command, 0},
                                    {"whisper", whisper_command, 66},
                                    {"who", who_command, 0},
                                    {"yell", say_command, 34},
                                    {"zap", shoot_command, 20}};

/*
The uninitialised variables, highest address first (the compiler lays
them out in the reverse order of declaration).
*/
STATIC char name_capitalised[40];  /* 0301 the name with a capital (7:1A1B) */
STATIC char name_with_article[40]; /* 02D9 "a "/"an " + name (7:19D0) */

/*
Marker that opens the code of this object; it does nothing.
Original address: 7:106A.
*/
void EXPORT startinfcmds(void) /* marker: start of this object         */
{}

/*
Looks a typed word up in the command table.  The table is sorted, so this
is a binary search: the word is compared with the middle entry, and the
search goes on in the lower or the upper half until the word is found or
the range is empty.  Returns the entry, or NULL when the word is no command.
Original address: 7:1072.
*/
STATIC struct command*
find_command(                       /* binary search of the command table   */
             char* name,            /*   the (lower case) word typed        */
             struct command* table, /*   the first entry                    */
             int n)                 /*   how many entries there are         */
{
  int cmp;
  struct command *lo, *mid, *hi;

  lo = table;
  hi = table + (n - 1);
  while (lo <= hi) {
    mid = lo + (hi - lo) / 2;
    if ((cmp = strcmp(name, mid->verb)) < 0) {
      if (mid == table) {
        return (NULL);
      }
      hi = mid - 1;
    } else if (cmp > 0) {
      lo = mid + 1;
    } else {
      return (mid);
    }
  }
  return (NULL);
}

/*
The command dispatcher.  The input routine calls it for every line the
player types in the game, and the robots' command runner calls it for the
commands the game types for them.  It answers a blank line with the help
hint and a dead player with a refusal, then looks the first word up in
the command table.  The table entry's
access byte (+0x08) is copied to cmd_access and checked against the
player: the mask 4 refuses the command while the player is stunned (+0x36
not zero), the masks 0x22 and 8 need the keys 5 and 6 (tested with
hasmkey; the refusal text asks for credits) unless the player has the flag
+0x2C bit 1, and the mask 1 is for the sysop key only.  A command that
fails a check has its access value set to -1 and is not run; otherwise its
routine is called.  A word that is no command is taken for an action word
("dance" becomes "X is dancing", from the texts MUCKER and MUCKING): when
it is the only word typed, the player and the room are told, otherwise the
player is asked what was meant.  Every path ends by prompting the player
again with send_or_discard_output.
Original address: 7:1143.
*/
void command_dispatcher(void) /* command dispatcher                   */
{
  struct command* cmd;

  /* a blank line gets the hint, a dead player a refusal */
  if (margc == 0) {
    prfmsg(HELPTYPE);
  } else if (cur_player->hits <= 0) {
    /* a player with no hit points left is dead */
    prfmsg(DEADFOLK);
  } else {
    /* look the word up, then check the command's access value */
    strlwr(margv[0]);
    if ((cmd = find_command(margv[0], infcmds_table, 81)) != NULL) {
      cmd_access = cmd->access_bits;
      if ((cmd_access & 4) && cur_player->stun != 0) {
        prfmsg(STUNNED);
        send_or_discard_output(cur_player->chan);
        cmd_access = -1;
      }
      if (!cur_player->status.robot && (cmd_access & 0x22) && !hasmkey(5)) {
        prfmsg(CHEAPSKT);
        send_or_discard_output(cur_player->chan);
        cmd_access = -1;
      }
      if (!cur_player->status.robot && (cmd_access & 8) && !hasmkey(6)) {
        prfmsg(CHEAPSKT);
        send_or_discard_output(cur_player->chan);
        cmd_access = -1;
      }
      if ((cmd_access & 1) && (cur_player->status.robot || !haskey(syskey))) {
        cmd_access = -1;
        tell_problems_message(cur_player->chan);
      }
      if (cmd_access == -1) {
        return;
      }
      /* all checks passed: run the command */
      (*cmd->routine)();
      return;
    }
    if (margc == 1) {
      /* one unknown word: an action word ("dance") */
      prepare_word_for_ing(0);
      if (!cur_player->status.robot && !hasmkey(5)) {
        margv[0] = "freeload";
      }
      prfmsg(MUCKER, cur_player, margv[0]);
      send_to_room_except(cur_player);
      prfmsg(MUCKING, margv[0]);
    } else {
      restore_word_breaks(0);
      prfmsg(HUH, margv[0]);
    }
  }
  send_or_discard_output(cur_player->chan);
}

/*
Tells whether a letter is a vowel (a, e, i, o or u).  Returns 1 or 0.
Original address: 7:1428.
*/
STATIC int is_vowel(        /* is this letter a vowel?              */
                    char c) /*   the letter, lower case             */
{
  if (c == 'e' || c == 'a' || c == 'o' || c == 'i' || c == 'u') {
    return (1);
  }
  return (0);
}

/*
Turns the word the player typed (word number i) into the stem that the
text "%s is %sing" needs: a final "e" is dropped ("dance" becomes "danc")
unless the word ends in "ee", and a final consonant after a single vowel
is doubled ("run" becomes "runn"), except for "er", "y" and "w".  The word
is changed in place, using the end pointers margn[] of the typed words.
(sic) The doubling writes two bytes after the end of the word and does not
check that the buffer has room.
Original address: 7:1452.
*/
void prepare_word_for_ing(       /* make an action word ready for "ing"  */
                          int i) /*   number of the typed word           */
{
  char *p3, *p2, *p1;

  p3 = margn[i] - 3; /* third letter from the end            */
  p2 = margn[i] - 2; /* second letter from the end           */
  p1 = margn[i] - 1; /* last letter                          */
  if (*p1 == 'e' && *p2 != 'e') {
    *p1 = 0;
  } else if (*p2 != 'e' || *p1 != 'r') {
    if (is_vowel(*p2) && !is_vowel(*p3) && !is_vowel(*p1) && *p1 != 'y' &&
        *p1 != 'w') {
      p1[1] = *p1;
      p1[2] = 0;
    }
  }
}

/*
Nothing calls this routine (sic).  It is the common test of an attack
against another player, from a command routine whose typed word number is
i: it counts the action (+0x5E of the player), finds the target and checks
that the attack is allowed.  The target is the player this one is already
dealing with (+0x65) when only one word was typed, otherwise the player
named by word i.  It is refused, with a message, when the attacker is newly
reborn (flag +0x2C bit 15), when no such player is around, when the target
is newly reborn, when a rank-less (+0x5B zero) player and a ranked one
would fight in either direction, when player_in_my_room finds the target not
nearby while the access value cmd_access is 7 (no command of the table
has that value, so this test cannot fire), and when the target's room
cannot be seen from the attacker's room.  The target is left in
other_player.  Returns 1 when the attack may go ahead; otherwise the
player has been told why and the prompt shown, and 0 is returned.
Original address: 7:153F.
*/
STATIC int check_attack_target(       /* check the target of an attack        */
                               int i) /*   number of the word naming it       */
{
  /* count this action for the player */
  cur_player->attacks++;
  drop_filler_words();
  /* a newly reborn player may not attack */
  if (cur_player->status.new_char) {
    prfmsg(NOFAIR);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  /* find the target: the player already dealt with, or the one named */
  if (margc == 1) {
    other_player = cur_player->watching;
  } else {
    restore_word_breaks(i);
    other_player = find_player_by_name(margv[i]);
  }
  if (other_player == NULL) {
    if (margc == 1) {
      prfmsg(NOWATCH);
    } else {
      prfmsg(NOTAROUN, capitalise_name(margv[i]));
    }
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  /* nor may a newly reborn player be attacked */
  if (other_player->status.new_char) {
    prfmsg(NOTNICE);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  /* a ranked player may not pick on a rank-less one, nor the reverse */
  if (cur_player->char_id != 0 && !other_player->status.robot &&
      other_player->sec_level == 0 && cur_player->sec_level != 0) {
    prfmsg(PICKONBG);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  if (cur_player->char_id != 0 && !other_player->status.robot &&
      cur_player->sec_level == 0 && other_player->sec_level != 0) {
    prfmsg(PICKONLT);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  /* the target must be nearby (cannot fire, see above) */
  if (!player_in_my_room(other_player) && cmd_access == 7) {
    prfmsg(NEARBY, other_player);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  /* both rooms must be in view of each other */
  if (!room_in_sight_of_player(cur_player, other_player->room) ||
      !room_is_visible(cur_player->room) ||
      !room_is_visible(other_player->room)) {
    prfmsg(NOSEEHIM, other_player);
    send_or_discard_output(cur_player->chan);
    return (0);
  }
  return (1);
}

/*
Finds the player a typed name stands for, among the players who are in the
game and whose room the given player can see (room_in_sight_of_player and
room_is_visible decide that).  A name that is the whole of one player's
name is taken at once.  Otherwise the first pass counts the players whose
name starts with the typed text: none gives NULL, one gives that player, and
with several the second pass takes the first one that is not the asking
player.
Returns the player, or NULL.
Original address: 7:17C8.
*/
struct player*
find_visible_player(/* find a visible player by name        */
                    struct player* who, /*   the player who is asking */
                    char* name) /*   the name, or its start             */
{
  int i, found;
  struct player* first;

  found = 0;
  /* the asking player's own room must be in view */
  if (!room_is_visible(who->room)) {
    return (NULL);
  }
  /* first pass: players in the game whose name starts with the text */
  for (i = 0; slot_count > i; i++) {
    if (player_array[i].status.in_game &&
        room_in_sight_of_player(who, player_array[i].room) &&
        sameto(name, player_array[i].char_name) &&
        room_is_visible(player_array[i].room)) {
      first = &player_array[i];
      found++;
      if (sameas(name, player_array[i].char_name)) {
        return (&player_array[i]);
      }
    }
  }
  if (found == 0) {
    return (NULL);
  }
  if (found == 1) {
    return (first);
  }
  /* several players match: take the first one other than the asker */
  for (i = 0; slot_count > i; i++) {
    if (sameto(name, player_array[i].char_name) &&
        room_in_sight_of_player(who, player_array[i].room) &&
        &player_array[i] != who && room_is_visible(player_array[i].room)) {
      return (&player_array[i]);
    }
  }
  return (NULL);
}

/*
Puts "a " or "an " in front of a name (at most 36 characters of it) and
returns the result, which is kept in a buffer of this file that the next
call overwrites.  "an" is used when the name starts with a vowel.
Original address: 7:19D0.
*/
char* add_article_to_name(            /* give a name its article              */
                          char* name) /*   the name                           */
{
  if (is_vowel(*name)) {
    strcpy(name_with_article, "an ");
  } else {
    strcpy(name_with_article, "a ");
  }
  strncat(name_with_article, name, 36);
  return (name_with_article);
}

/*
Returns a copy of a name (at most 39 characters) whose first letter is a
capital.  The copy is kept in a buffer of this file that the next call
overwrites.
Original address: 7:1A1B.
*/
char* capitalise_name(            /* capitalise the first letter          */
                      char* name) /*   the name                           */
{
  strncpy(name_capitalised, name, 39);
  name_capitalised[0] = toupper(name_capitalised[0]);
  return (name_capitalised);
}

/*
The command routine for the words "restart" and "suicide".  The player's
hit points are set to zero, which kills the player, the farewell message
is shown and the prompt is sent again.
Original address: 7:1A4F.
*/
STATIC void restart_command(void) /* command: restart, suicide            */
{
  cur_player->hits = 0;
  prfmsg(CRULWRLD);
  send_or_discard_output(cur_player->chan);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 7:1A85.
*/
void EXPORT endinfcmds(void) /* marker: end of this object           */
{}
