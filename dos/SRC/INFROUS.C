/***************************************************************************
 *                                                                         *
 *   INFROUS.C                                                             *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the command routines.  This object holds the   *
 *   routines the command table (INFCMDS) calls for the commands that      *
 *   look at the surroundings and talk: examine and look (describe the     *
 *   room, a sign or a player, or look through an exit), say, shout and    *
 *   yell, and whisper; and the commands for the team, the radio, the      *
 *   rocket, paint and the rest.  The object keeps one text buffer in      *
 *   which a command line is put together.                                 *
 *                                                                         *
 *   The two markers startinfrous and endinfrous open and close the code   *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/* routines of this file that are called before they are written */
STATIC char* split_name_from_text(int first);
STATIC int tell_request_usage(void);
STATIC int can_afford_ability(int cost);

/*
0000  The first uninitialised variable of this object, a text buffer of
291 bytes (the data from 0x3C up to the first literal at 0x15F is zero).
The commands build a message here with sprintf (say, shout, yell) or put
the words of the command line together with strcpy and strcat (whisper).
Nothing else reads it, so its real size is unknown: it is taken to be
the whole zero area.
*/
/* declared first: its address is a segment fixup */
extern char noise_text[291];
char noise_text[291];

/*
Marker that opens the code of this object; it does nothing.
Original address: 11:0000.
*/
void EXPORT startinfrous(void) /* marker: start of this object         */
{}

/*
Describes a room to the current player.  First the room must be seen
at all: a room that is too dark or too smoky (room_view_blocker) is
described by one line and the routine returns 0.  Then the six exits are
sorted into lists, one for each thing the description says: the exits
one can pass (a2), the ones that are open space (a3), the open doors
(a4), the walls that bar the way (a5) and the shut doors (a1).  The
player is told whether he is in the room or looking into it, the room's
kind and number, a paragraph about the room, and the lists of exits,
doors and walls.  The player's brief flag (+0x2C bit 2, set by the short
command) leaves out the lists after the exits.  Then come
the damaged or special exits (a damaged wall, a skylight, a window, a
hole), the things lying on the floor, the fixed things of the room (a
sign shows its text) and the people in sight.
  The exit words are those of the room (+0x2A, six of two bytes): the
first field is 0 for open space and 7 for a wall; the 2-bit field at
bit 5 is 1 for a door, 2 for a window or skylight and 3 for a hole;
bit 3 marks a damaged exit.
Returns 1 when the room was described, 0 when it was too dark or too
smoky to see anything.
Original address: 11:0008.
*/
int describe_room_to_player(/* describe a room                      */
                            struct room* rm) /*   the room to describe */
{
  int item, blk;
  int n2 = 0, n1 = 0, n3 = 0, n5 = 0, n4 = 0;
  int v;
  struct exitbits ex;
  int i;
  int a1[6] = {0};
  int a2[6] = {0};
  int a3[6] = {0};
  int a4[6] = {0};
  int a5[6] = {0};

  /* too dark or too smoky to see anything: one line and no more */
  if ((blk = room_view_blocker(rm)) != 0) {
    switch (blk) {
      case 1:
        prf("\rIt's too dark to see anything.\r");
        break;
      case 2:
        prf("\rIt's too smoky to see anything.\r");
        break;
    }
    return (0);
  }
  /* sort the six exits: v is the first field of the exit word, 0 */
  /* open space and 7 a wall (+0x2A, two bytes each)               */
  for (i = 0; i < 6; i++) {
    v = rm->exits[i].strength;
    if (exit_is_passable(rm, i)) {
      a2[n2++] = i;
      if (v == 0) {
        a3[n3++] = i;
      } else if (rm->exits[i].opening == 1) {
        if (door_is_open(rm, i)) {
          a4[n4++] = i;
        }
      }
    } else {
      if (v == 7) {
        a5[n5++] = i;
      }
      if (door_is_shut(rm, i)) {
        a1[n1++] = i;
      }
    }
  }
  /* "You're in" his own room, "You're looking into" another */
  if (cur_player->room == rm) {
    prf("\rYou're in");
  } else {
    prf("\rYou're looking into");
  }
  /* the room's kind (+0x13) indexes a table of 25-byte names behind */
  /* room_type_names; the room number is +0x00                         */
  prf(" %s %d", room_type_names + rm->kind * 25, rm->number);
  /* the paragraph about the room is the message PARAROOM plus its */
  /* kind (+0x13), or a random one of ten when the kind is 0       */
  if (!cur_player->status.brief) {
    prfmsg(PARAROOM + (rm->kind ? rm->kind : -rand() % 10));
  }
  /* the exits that can be passed, as a list of up to six names */
  prf(".\rExits: ");
  prf(list_formats[n2], capitalise_name(dir_short[a2[0]]), dir_short[a2[1]],
      dir_short[a2[2]], dir_short[a2[3]], dir_short[a2[4]], dir_short[a2[5]]);
  if (!cur_player->status.brief) {
    /* the long form: open space, doors and walls, each if any */
    if (n3 != 0) {
      prf("\rThe area continues ");
      prf(list_formats[n3], dir_short[a3[0]], dir_short[a3[1]],
          dir_short[a3[2]], dir_short[a3[3]], dir_short[a3[4]],
          dir_short[a3[5]]);
    }
    if (n4 != 0) {
      prf("\rOpen Doors: ");
      prf(list_formats[n4], capitalise_name(dir_names[a4[0]]), dir_names[a4[1]],
          dir_names[a4[2]], dir_names[a4[3]], dir_names[a4[4]],
          dir_names[a4[5]]);
    }
    if (n1 != 0) {
      prf("\rClosed Doors: ");
      prf(list_formats[n1], capitalise_name(dir_names[a1[0]]), dir_names[a1[1]],
          dir_names[a1[2]], dir_names[a1[3]], dir_names[a1[4]],
          dir_names[a1[5]]);
    }
    if (n5 != 0) {
      prf("\r%s: ", wall_names[rm->wall_style]);
      prf(list_formats[n5], capitalise_name(dir_names[a5[0]]), dir_names[a5[1]],
          dir_names[a5[2]], dir_names[a5[3]], dir_names[a5[4]],
          dir_names[a5[5]]);
    }
  }
  /* the flag bits 12 and 13 of the room's flag word (+0x18) are a ladder */
  prf("\r");
  if (rm->flag_bits & 0x3000) {
    prf("A ladder joins the ceiling and floor.\r");
  }
  /* damaged exits, windows, skylights and holes, one line each */
  for (i = 0; i < 6; i++) {
    ex = rm->exits[i];
    if (ex.damaged || ex.opening > 1) {
      prf("%s : ", capitalise_name(dir_names[i]));
      if (ex.damaged) {
        prf("Damaged ");
        if (i < 4) {
          prf("wall.  ");
        } else if (i == 4) {
          prf("ceiling.  ");
        } else {
          prf("floor.  ");
        }
      }
      if (ex.opening == 2) {
        if (i == 4) {
          prf("Skylight.");
        } else {
          prf("Window.");
        }
      }
      if (ex.opening == 3) {
        prf("Hole.");
      }
      prf("\r");
    }
  }
  /* +0x0C is 0 or 1 and selects the wording of the walls (in */
  /* wall_names) and of the floor text (in floor_texts)  */
  if (*floor_texts[rm->wall_style] != 'N' && rm->exits[5].strength != 0) {
    prf(floor_texts[rm->wall_style]);
    for (i = 0; i < 6; i++) {
      item = rm->items[i];
      prf("%d: %s  ", i, item_record(item)->label);
      if (i == 2) {
        prf("\r");
      }
    }
  }
  for (i = 0; i < 6; i++) {
    /* the six bytes at +0x0D are the fixed things of the room, 0   */
    /* for none, 10 for a sign (fixture_names holds their names)    */
    if (rm->fixtures[i] != 0) {
      prf("\r%s", fixture_names[rm->fixtures[i]]);
      if (rm->fixtures[i] == 10 && !cur_player->status.brief) {
        prf(": \"%s\"", get_sign_text(rm->number));
      }
    }
  }
  prf("\r");
  /* last, who is in the room and next to it */
  show_people_in_sight(rm);
  return (1);
}

/*
The examine and look commands.  Alone, they describe the room the
player is in.  "sign" reads the sign on the wall of the room (there is
one when a place in the room's list of fixed things holds the sign
number 10).  A direction word looks through the exit that way: when the
exit can be seen through, the player sees the room beyond and the people
in it are told who is looking in.  Anything else is the name of a
player in sight: the player is described, his team is named and the
things he carries are listed, or, when he is not in the same room, he
is placed by the direction and the distance to his room.
  The flag bit 2 of the player's flag word (+0x2C) is cleared while the
command works, so that the long description is always shown, and it is
put back at the end.
Original address: 11:0824.
*/
void look_command(void) /* the examine and look commands        */
{
  register int dir, saved;

  /* show the long description whatever the brief flag says */
  saved = cur_player->status.brief; /* the brief flag, +0x2C bit 2 */
  cur_player->status.brief = 0;
  if (margc != 1) {
    restore_word_breaks(1);
  }
  if (margc == 1) {
    describe_room_to_player(cur_player->room);
  }
  /* "look sign": find the sign among the room's fixed things */
  else if (sameas(margv[1], "sign")) {
    for (dir = 0; dir < 6 && cur_player->room->fixtures[dir] != 10; dir++) {
    }
    if (dir == 6) {
      prfmsg(NOSIGN);
    } else {
      prfmsg(SIGNSAYS, get_sign_text(cur_player->room->number));
    }
  }
  /* a direction word: look through the exit that way */
  else if ((dir = direction_from_word(1)) >= 0) {
    /* describe the room beyond, then tell the people there */
    if (exit_passable_or_drop(cur_player->room, dir)) {
      describe_room_to_player(
          get_room_by_number(39, cur_player->room->link[dir]));
      send_or_discard_output(cur_player->chan);
      prf("%s is looking in from the %s!\r", cur_player->char_name,
          dir_names[opposite_dir[dir]]);
      send_to_room(get_room_by_number(40, cur_player->room->link[dir]));
      goto restore;
    }
    prf("You can't see that way.\r");
  } else {
    /* anything else is the name of a player in sight */
    rstrin();
    if ((other_player = find_visible_player(cur_player, margv[1])) != NULL) {
      /* same room: his team, his description and his things */
      if (player_in_my_room(other_player)) {
        prf("Team: %s\r", get_team_name(other_player->team));
        prfmsg(other_player->desc_msg, other_player);
        list_player_items(other_player);
      } else {
        prf("%s is%sto the %s (%d).\r", other_player->char_name,
            (room_distance(other_player->room, cur_player->room) < 2) ? " "
                                                                      : " far ",
            describe_room_direction(cur_player->room, other_player->room),
            other_player->room->number);
      }
    }
  }
  /* send what was written to the player's channel */
  send_or_discard_output(cur_player->chan);
  /* every way out puts the brief flag back as it was */
restore:
  cur_player->status.brief = saved;
}

/*
The say, shout and yell commands.  The word typed (margv[0]) is the verb;
cmd_access bit 0x20 decides whether the words are carried to the
players in the next rooms.
  Typed alone, the command only teases: with the bit clear the player
is told "Ain't silence golden?" (SILENCE); with it set he is told
"Loud enough for you?" (LOUDENUF), the room is told that he is saying,
shouting or yelling it, and the players in range hear someone doing it
from a direction.
  Typed with a text, the line is put back together (rstrin) and cut
after the verb, the speaker is told "Well said.", the room is shown
the speaker's name, the verb and the text, and the players in range hear
voices from a direction or, with the bit set, the words themselves.
Original address: 11:0B74.
*/
void say_command(void) /* the say, shout and yell commands     */
{
  /* typed alone, the verb is only the start of a text */
  if (margc == 1) {
    if (!(cmd_access & 0x20)) {
      prfmsg(SILENCE);
      send_or_discard_output(cur_player->chan);
    }
    /* the same test is made again (sic) */
    else if (cmd_access & 0x20) {
      prfmsg(LOUDENUF);
      send_or_discard_output(cur_player->chan);
      prepare_word_for_ing(0);
      prf("%s is %sing!\r", cur_player->char_name, margv[0]);
      send_to_room_except(cur_player);
      sprintf(noise_text, "You hear someone %sing from", margv[0]);
      announce_in_range(1, 2, noise_text);
    }
  } else {
    /* with a text: cut the line after the verb */
    rstrin();
    *margn[0] = 0;
    prf("Well said.\r");
    send_or_discard_output(cur_player->chan);
    prf("%s %ss: \"%s\"\r", cur_player->char_name, margv[0], margv[1]);
    /* the room sees it; the rooms in range only hear it */
    send_to_room_except(cur_player);
    if (!(cmd_access & 0x20)) {
      announce_in_range(1, 1, "You hear voices from");
    } else if (cmd_access & 0x20) {
      sprintf(noise_text, "You hear someone %sing \"%s\" from", margv[0],
              margv[1]);
      announce_in_range(1, 1, noise_text);
      sprintf(noise_text, "You hear %sing from", margv[0]);
      announce_in_range(2, 2, noise_text);
    }
  }
}

/*
The whisper command: "whisper to <player> <text>".  The words after
"to" are cut into the player's name and the text (split_name_from_text).  When
the name is no player who is nearby, the speaker is told so (NEARBY, with
the name).  Otherwise the player named is told that the speaker listens
(LISTENS), the speaker is shown that the whisper was sent (WHISPERS),
the one whispered to is shown what it was (WHISPERG) and the other
people in the room, apart from the two, are told that a whisper went
on.  A command line that is not of that form is answered with the format
of the command (WHSFMT).
Original address: 11:0D7F.
*/
void whisper_command(void) /* the whisper command                  */
{
  char* msg;

  if (margc > 3 && sameto(margv[1], "to")) {
    if ((msg = split_name_from_text(2)) == NULL) {
      prfmsg(NEARBY, noise_text);
    } else {
      prfmsg(LISTENS, other_player);
      send_or_discard_output(cur_player->chan);
      rstrin();
      prfmsg(WHISPERS, cur_player, msg);
      send_or_discard_output(other_player->chan);
      prfmsg(WHISPERG, cur_player, other_player);
      send_to_room_except_two(other_player);
      return;
    }
  } else {
    prfmsg(WHSFMT);
  }
  send_or_discard_output(cur_player->chan);
}

/*
Tells whether a player has nothing to hold him up: he holds no pack of
glue (player_holds_glue), the floor of his room is open space (the first
field of the exit word down, +0x2A of the room, is 0) and the room does
not have the ladder flag (+0x18 of the room, bits 12 and 13).  Returns 1
when so, which makes him fall (the callers are in other
objects).
Original address: 11:0EAD.
*/
int player_would_fall(/* can the player be reached?           */
                      struct player* plr) /*   the player */
{
  if (player_holds_glue(plr) != 1 && plr->room->exits[5].strength == 0 &&
      !(plr->room->flag_bits & 0x3000)) {
    return (1);
  }
  return (0);
}

/*
Tells whether a player holds an item of the kind -5 (+0x18 of the item
record), the kind of the pack of glue (the glue command, 11:0F36,
looks for the item of that name).  His six items are the item
numbers from +0x43 of the player.  Returns 1 when he holds one.
Original address: 11:0EF4.
*/
int player_holds_glue(/* does the player hold glue?           */
                      struct player* plr) /*   the player */
{
  int i;

  for (i = 0; i < 6 && item_record(plr->items[i])->kind != -5; i++) {
  }
  if (i == 6) {
    return (0);
  }
  return (1);
}

/*
The glue command.  The player glues a door shut: he must hold a pack of
glue (the item named "pack of glue" in his six places), name a direction
and have a door in that exit (the 2-bit field at bit 5 of the exit word,
+0x2A of the room, is 1).  The exit gets bit 4 on both sides, the room's
and the one beyond (the opposite direction, opposite_dir), which marks
the door stuck (INFUTL's door commands refuse a
door with bit 4 set).  The player and the room are told, the door
shown as open or shut (bit 9 of the exit word), and the pack of glue is
used up.
Original address: 11:0F36.
*/
void glue_command(void) /* the glue command                     */
{
  int place;
  register int dir;
  struct room* rm;

  /* the pack of glue must be in one of his six places */
  if ((place = place_of_named_item(cur_player->items, "pack of glue")) < 0) {
    prfmsg(NOGLUE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if ((dir = direction_from_word(1)) < 0) {
    prfmsg(GLUWHERE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->room->exits[dir].opening != 1) {
    prfmsg(NODOOR);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* the door sticks on his side and on the far side */
  cur_player->room->exits[dir].stuck = 1;
  rm = get_room_by_number(41, cur_player->room->link[dir]);
  rm->exits[opposite_dir[dir]].stuck = 1;
  /* tell him, and the others in the room, how the door stands now */
  prfmsg(ITSGLUED, cur_player->room->exits[dir].is_open ? "open" : "shut");
  send_or_discard_output(cur_player->chan);
  prfmsg(THEYGLUE, cur_player, dir_names[dir],
         cur_player->room->exits[dir].is_open ? "open" : "shut");
  send_to_room_except(cur_player);
  /* the pack of glue is used up */
  clear_item_slot(cur_player, place);
}

/*
The stat command.  Without a word it shows the player's own state: the
brief flag (+0x2C bit 2, ON or OFF), the player he is watching (+0x65,
"Nobody" for none), the item in his hand, the stun time (+0x36), the
score (+0x61), the points (+0x5C), the rank (+0x5B), the three
abilities (+0x22, +0x20, +0x21) and the health (+0x24, +0x26).  A team
number at +0x5F of 0 or more is a team the player belongs to (score and
name, "(Captain)" when flag bit 9 of +0x2C is set); below 0 it is the
team he is asking to join (its number negated).  A player with the
2-bit field at bit 13 of +0x2C set is told where his private room
(+0x7B) lies from here, the three differences of the stored position
(+0x6F, +0x71, +0x73) from the room's.  Then his items, and a message of
the rights words (+0x69, +0x6A, +0x6B) as YES and NO.
  With a number from 0 to 5 it shows an item place: what the item in it
shows about its charge (+0x4F of the player, a word for each place) by
the item's kind (+0x18): kind 1 the charge divided by +0x21 of the item,
kind 5 the charge times 10, kind -5 (glue) the fuel of the timed action
with that number times 10, kind 10 a weapon with the shots (low 4 bits),
the range (bits 4-6, 7 means 999) and the fire mode (bit 7, burst or
single shot).  Any other word is "Huh?".
Original address: 11:10FC.
*/
void stat_command(void) /* the stat command                     */
{
  register int i;
  int kind;

  /* no word: his own state */
  if (margc == 1) {
    prfmsg(
        STATSTRN, cur_player->hits, cur_player->max_hits,
        cur_player->constitution, cur_player->strength, cur_player->dexterity,
        cur_player->sec_level, cur_player->request_points, cur_player->score,
        cur_player->stun, item_record(cur_player->items[0]),
        cur_player->watching == NULL ? "Nobody" : (char*)cur_player->watching,
        cur_player->status.brief ? "ON" : "OFF");
    /* his team (or the team he asks to join) */
    if (cur_player->team >= 0) {
      prfmsg(TEAMSTRN, get_team_name(cur_player->team),
             cur_player->status.captain ? "(Captain)" : "",
             l2as(get_team_score(cur_player->team)));
    } else {
      prfmsg(RECRSTRN, get_team_name(-cur_player->team));
    }
    /* where his private room lies, as a distance on each axis */
    if (cur_player->status.claim != 0) {
      prf("Your private room %d is N: %d E: %d U: %d from here.\r",
          cur_player->priv_room, cur_player->priv_x - cur_player->room->x,
          cur_player->priv_y - cur_player->room->y,
          cur_player->priv_z - cur_player->room->z);
    }
    /* his items, then the rights words */
    list_player_items(cur_player);
    prfmsg(ABSTRING, cur_player->ability_count, cur_player->abilities.shield,
           cur_player->abilities.telerupt ? "YES" : "NO",
           cur_player->abilities.telerupt_on ? "ON" : "OFF",
           cur_player->abilities.paint ? "YES" : "NO",
           cur_player->abilities.warn ? "YES" : "NO",
           cur_player->abilities.integ_ammo ? "YES" : "NO",
           cur_player->abilities.integ_bomb ? "YES" : "NO",
           cur_player->abilities.integ_rocket ? "YES" : "NO",
           cur_player->abilities.locate ? "YES" : "NO",
           cur_player->abilities.direct ? "YES" : "NO",
           cur_player->abilities.announce ? "YES" : "NO",
           cur_player->abilities.radar ? "YES" : "NO");
  }
  /* a place number: what the item in it shows */
  else if (margc == 2 && isdigit(*margv[1])) {
    /* the place number, 0 when out of range */
    i = (int)atol(margv[1]);
    if (i < 0 || i > 5) {
      i = 0;
    }
    /* nothing in that place */
    if (cur_player->items[i] == 0) {
      prf(problems_text);
    } else {
      kind = item_record(cur_player->items[i])->kind;
      switch (kind) {
        /* a gun: the shots left, the charge by the cost of one */
        case 1:
          prfmsg(SHOTLEFT, cur_player->charges[i] /
                               item_record(cur_player->items[i])->charge_step);
          break;
        /* kind 5: the charge times 10 */
        case 5:
          prfmsg(FUELLEFT, cur_player->charges[i] * 10);
          break;
        /* the glue: the timed action's counter times 10 */
        case -5:
          prfmsg(FUELLEFT, delayed_actions[cur_player->charges[i]].param * 10);
          break;
        /* a rocket weapon: shots, range and fire mode */
        case 10:
          prfmsg(ROCKSTAT, cur_player->charges[i] & 0xF,
                 (cur_player->charges[i] & 0x70) == 0x70
                     ? 999
                     : (cur_player->charges[i] & 0x70) >> 4,
                 (cur_player->charges[i] & 0x80) ? "Burst" : "Single shot");
          break;
        /* any other kind shows nothing */
        default:
          prfmsg(NOSTAT);
          break;
      }
    }
  } else {
    prf("Huh?\r");
  }
  send_or_discard_output(cur_player->chan);
}

/*
The commands long and short.  The word the player typed decides: short
sets the brief flag (+0x2C bit 2), anything else (long) clears it.  He is
told the new state, ON or OFF.
Original address: 11:1757.
*/
void long_short_command(void) /* the long and short commands          */
{
  if (sameas(margv[0], "short")) {
    cur_player->status.brief = 1;
  } else {
    cur_player->status.brief = 0;
  }
  prfmsg(LENGDESC, cur_player->status.brief ? "ON" : "OFF");
  send_or_discard_output(cur_player->chan);
}

/*
The help command (the word "?" and help).  Without a word it shows the
general help; with one, the help text of the first topic whose name the
word starts (background, general, hints, talk, move, quit, combat,
requests, teams, summary, scoring, abilities, rocket, shield, warn,
announce, paint, locate, radar, integrate, direct, telerupt, basics,
items).  A word that fits no topic shows the general help.
Original address: 11:17E4.
*/
void help_topic_command(void) /* the help command                     */
{
  /* no topic, or one that fits none: the general help */
  if (margc == 1) {
    prfmsg(HELP);
  } else if (sameto(margv[1], "background")) {
    prfmsg(HELPB);
  }
  /* the topics, in the order the original tests them */
  else if (sameto(margv[1], "general")) {
    prfmsg(HELPG);
  }
  /* the game topics */
  else if (sameto(margv[1], "hints")) {
    prfmsg(HELPH);
  }
  /* moving, quitting and talking */
  else if (sameto(margv[1], "talk")) {
    prfmsg(HELPT);
  } else if (sameto(margv[1], "move")) {
    prfmsg(HELPM);
  } else if (sameto(margv[1], "quit")) {
    prfmsg(HELPQ);
  }
  /* combat and the team topics */
  else if (sameto(margv[1], "combat")) {
    prfmsg(HELPC);
  } else if (sameto(margv[1], "requests")) {
    prfmsg(HELPREQ);
  } else if (sameto(margv[1], "teams")) {
    prfmsg(HELPTEAM);
  }
  /* the summaries */
  else if (sameto(margv[1], "summary")) {
    prfmsg(HELPSUM);
  } else if (sameto(margv[1], "scoring")) {
    prfmsg(HELPREPO);
  }
  /* abilities and the special commands */
  else if (sameto(margv[1], "abilities")) {
    prfmsg(HELPABLE);
  } else if (sameto(margv[1], "rocket")) {
    prfmsg(HELPROCK);
  } else if (sameto(margv[1], "shield")) {
    prfmsg(HELPSHIE);
  }
  /* the ability commands: warn, announce, paint ... */
  else if (sameto(margv[1], "warn")) {
    prfmsg(ABWARN);
  } else if (sameto(margv[1], "announce")) {
    prfmsg(ABANNO);
  } else if (sameto(margv[1], "paint")) {
    prfmsg(ABPAIN);
  } else if (sameto(margv[1], "locate")) {
    prfmsg(ABLOCA);
  } else if (sameto(margv[1], "radar")) {
    prfmsg(ABRADA);
  } else if (sameto(margv[1], "integrate")) {
    prfmsg(HELPINTE);
  } else if (sameto(margv[1], "direct")) {
    prfmsg(ABDIRE);
  } else if (sameto(margv[1], "telerupt")) {
    prfmsg(ABTELE);
  }
  /* the last topics */
  else if (sameto(margv[1], "basics")) {
    prfmsg(HELPBAS);
  } else if (sameto(margv[1], "items")) {
    prfmsg(HELPITEM);
  } else {
    prfmsg(HELP);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The who command.  Lists the people in sight in the player's room, or
tells him he cannot see when the room is not visible (CANTSEE).
Original address: 11:1B7E.
*/
void who_command(void) /* the who command                      */
{
  if (room_is_visible(cur_player->room)) {
    show_people_in_sight(cur_player->room);
  } else {
    prfmsg(CANTSEE);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The items command.  Lists the six places of the floor of the room, each
as "number: item name", three to a line (a line break after the places 2
and 5), under the heading the room's byte at +0x0C (0 or 1) picks from
floor_texts ("On the floor are: \r" or "N").  When that text starts
with "N", or the exit down has no floor (its first field is 0), there is
nothing to list and he is told NOTHERE.  He is told CANTSEE when the
room is not visible.
Original address: 11:1BDE.
*/
void items_command(void) /* the items command                    */
{
  register int i;
  int num;

  if (room_is_visible(cur_player->room)) {
    if (*floor_texts[cur_player->room->wall_style] != 'N' &&
        cur_player->room->exits[5].strength != 0) {
      prf(floor_texts[cur_player->room->wall_style]);
      for (i = 0; i < 6; i++) {
        num = cur_player->room->items[i];
        prf("%d: %s  ", i, item_record(num));
        if (i == 2 || i == 5) {
          prf("\r");
        }
      }
    } else {
      prfmsg(NOTHERE);
    }
  } else {
    prfmsg(CANTSEE);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The throw command.  The player throws the item in his hand (the first of
his six places, +0x43, and its word at +0x4F) through an exit: he must
name a direction (the second word of the command line), have a way
through the exit (exit_is_passable) and hold something; otherwise he is
shown the problem message.  The item leaves his hand, he is told
THROW, and the others in the room are told THREW when the room can be
seen.  The room beyond (the link at +0x1E of the room) is told THROWN
when it can be seen.
  A room whose exit down has no floor (the first field of the sixth exit
word is 0) lets the item fall through (item_falls) into its first
place.  Otherwise the item goes into the first free place of the room;
when all six are full a place is picked at random (rand()%7; the value
6 gives up) that holds something that can be taken, the thrown item
takes its place and the player is handed the item that was there; when
no place was picked his own item bounces back into his hand (BOUNCE,
BOUNCED).  An item of a negative kind other than -11 owns a
timer, which is handed over with set_timer_slot_place and
set_delayed_action_owner (if no timed action can be had the place holds
the number 10 instead).  A smoke bomb that lands in a room starts the
room's smoke (add_smoke_time, 30) and its place is cleared.  At the end
a player who would fall (player_would_fall) does fall.
Original address: 11:1CFC.
*/
void throw_command(void) /* the throw command                    */
{
  int word;
  int vis;
  int vis2;
  int kind;
  struct room* rm;
  struct item* it;
  register int n;
  register int itemno;

  /* the thrower's number (+0x1E) is kept in culprit_id */
  culprit_id = cur_player->char_id;
  n = direction_from_word(1);
  /* no direction, blocked exit or empty hand: problem message */
  if (margc < 2 || n < 0 || !exit_is_passable(cur_player->room, n) ||
      cur_player->items[0] == 0) {
    tell_problems_message(cur_player->chan);
  } else {
    /* the item in his hand: its record, number and word (+0x4F);
       then his hand is empty */
    it = item_record(cur_player->items[0]);
    itemno = cur_player->items[0];
    word = cur_player->charges[0];
    cur_player->items[0] = 0;
    vis = room_is_visible(cur_player->room);
    prfmsg(THROW, it, dir_short[n]);
    send_or_discard_output(cur_player->chan);
    if (vis) {
      prfmsg(THREW, cur_player, add_article_to_name(it->label), dir_names[n]);
      send_to_room_except(cur_player);
    }
    /* the room beyond, and the exit it is seen coming in through */
    rm = get_room_by_number(42, cur_player->room->link[n]);
    vis2 = room_is_visible(rm);
    if (vis2) {
      prfmsg(THROWN, capitalise_name(add_article_to_name(it->label)),
             dir_names[opposite_dir[n]]);
      send_to_room(rm);
    }
    /* where the item lands in the room beyond */
    if (rm->exits[5].strength == 0) {
      /* no floor under the exit down: the item falls */
      rm->items[0] = itemno;
      rm->charges[0] = word;
      /* an item with a timer goes on the timer list */
      if (it->kind < 0 && it->kind != -11) {
        set_timer_slot_place(it->number, rm->number);
        if (!set_delayed_action_owner(word, 0, rm->number)) {
          rm->items[0] = 10;
        }
      }
      item_falls(rm, 0);
    } else if ((n = first_free_room_place(rm)) >= 0) {
      /* the item goes into the first free place */
      rm->items[n] = itemno;
      rm->charges[n] = word;
      if (it->kind < 0 && it->kind != -11) {
        set_timer_slot_place(it->number, rm->number);
        if (!set_delayed_action_owner(word, 0, rm->number)) {
          rm->items[n] = 10;
        }
      }
      /* a smoke bomb goes off at once */
      if (sameas(item_table[rm->items[n]].label, "smoke bomb")) {
        add_smoke_time(rm->number, 30);
        clear_room_place(rm, n);
      }
    } else {
      /* the room is full: pick a place at random that holds
         something that can be taken, and swap with it */
      do {
        n = rand() % 7;
        if (n == 6) {
          break;
        }
      } while (item_cannot_be_taken(rm->items[n]));
      /* the swapped-out item goes into the thrower's hand */
      if (n < 6) {
        cur_player->items[0] = rm->items[n];
        cur_player->charges[0] = rm->charges[n];
        if ((kind = item_record(cur_player->items[0])->kind) < 0 &&
            kind != -11) {
          set_timer_slot_place(cur_player->items[0], -usrnum);
          if (!set_delayed_action_owner(cur_player->charges[0], usrnum, 0)) {
            cur_player->items[0] = 10;
          }
        }
        rm->items[n] = itemno;
        rm->charges[n] = word;
        if (sameas(item_table[rm->items[n]].label, "smoke bomb")) {
          add_smoke_time(rm->number, 30);
          clear_room_place(rm, n);
        }
        if (item_record(itemno)->kind < 0 && item_record(itemno)->kind != -11) {
          set_timer_slot_place(itemno, rm->number);
          if (!set_delayed_action_owner(word, 0, rm->number)) {
            rm->items[n] = 10;
          }
        }
        itemno = cur_player->items[0];
      } else {
        cur_player->items[0] = itemno;
      }
      /* the item bounces: tell the thrower and the room beyond */
      prfmsg(BOUNCE, vis ? capitalise_name(
                               add_article_to_name(item_record(itemno)->label))
                         : "Something");
      send_or_discard_output(cur_player->chan);
      if (vis2) {
        prfmsg(BOUNCED, capitalise_name(
                            add_article_to_name(item_record(itemno)->label)));
        send_to_room(rm);
      }
    }
    /* a thrower left without footing falls */
    if (player_would_fall(cur_player)) {
      player_falls(cur_player);
    }
  }
}

/*
The repair command.  The player mends a wall: he names a direction and
must hold a repair kit (place_of_named_item).  The exit's wall counts as
damaged when the first field of its exit word (+0x2A of the room) is 1
to 6 and either bit 3 is set (a damaged wall) or the 2-bit field at bit
5 is 3 (an open exit).  Bit 3 set is mended by adding 1 to the first
field and clearing bit 3; an open exit is made a plain wall (the
2-bit field at bit 5 becomes 1 or 0 by chance, and bits 4, 10 and 9
are cleared).  The new word is stored in the room and, when a room
lies beyond, in the opposite exit of that room, whose occupants are
told BEENFIXD when it can be seen.  The player is told WALLFIX, earns one
point (add_player_experience), the kit is used up and the others in
the room are told HASFIXD.  Any other exit is NOPROB.
Original address: 11:22E9.
*/
void repair_command(void) /* the repair command                   */
{
  int place;
  struct exitbits e;
  struct room* rm;
  register int dir;

  /* the direction and the repair kit in the hand or pack */
  dir = direction_from_word(1);
  if (margc < 2 || dir < 0 ||
      (place = place_of_named_item(cur_player->items, "repair kit")) < 0) {
    tell_problems_message(cur_player->chan);
  } else if (cur_player->room->exits[dir].strength != 0 &&
             cur_player->room->exits[dir].strength < 7 &&
             (cur_player->room->exits[dir].damaged ||
              cur_player->room->exits[dir].opening == 3)) {
    /* work on a copy of the exit word */
    e = cur_player->room->exits[dir];
    /* a damaged wall is mended one step */
    if (e.damaged) {
      e.strength++;
      e.damaged = 0;
    }
    /* an open exit is walled up; whether a door remains is by chance */
    if (e.opening == 3) {
      if (rand() % 2) {
        e.opening = 1;
      } else {
        e.opening = 0;
      }
      e.stuck = 0;
      e.locked = 0;
      e.is_open = 0;
    }
    /* store the new exit word in this room */
    cur_player->room->exits[dir] = e;
    /* the same wall seen from the room beyond */
    if (cur_player->room->link[dir] != 0 &&
        (rm = get_room_by_number(43, cur_player->room->link[dir])) != NULL) {
      rm->exits[opposite_dir[dir]] = e;
      if (room_is_visible(rm)) {
        prfmsg(BEENFIXD, dir_names[opposite_dir[dir]],
               dir > 3 ? " " : " wall ");
        send_to_room(rm);
      }
    }
    /* tell the player, score a point and use up the kit */
    prfmsg(WALLFIX);
    send_or_discard_output(cur_player->chan);
    add_player_experience(cur_player, 1);
    cur_player->items[place] = 0;
    if (room_is_visible(cur_player->room)) {
      prfmsg(HASFIXD, cur_player, dir_names[dir], dir > 3 ? "." : " wall.");
      send_to_room_except(cur_player);
    }
  } else {
    /* any other exit needs no repair */
    prfmsg(NOPROB);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The request command (words req and request): the player asks the master
control of a room for a service and pays for it with his points (+0x5C).
The second word says which service; a request that fails for any reason
is answered with the usage message (tell_request_usage).
  heal       in a room whose first kind byte (+0x0D) is 3 the health
             (+0x26) goes up by 5, to at most its maximum (+0x24), for 1
             point.
  recharge   the item in his hand (+0x43), when its kind (+0x18) is 1, has
             its charge (the word +0x4F) raised: by the number named in
             the third word times the item's step (+0x21), by a whole
             fill when that word starts with f, or by one step without a
             third word.  A fifth of the charge is paid in points, and the
             charge must stay below 127.
  reinforce  four words (a room number and a direction), a room of kind 1
             and 30 points: the strength of the exit (the 3-bit field at
             bit 0 of the exit word, +0x2A, from 1 to 5) goes up by one,
             on both sides of the exit.
  unlock, unclaim   in a room of kind 0x1A or 0x1B, for 10 points, a
             player who holds a claim (the 2-bit field at bit 5 of +0x2D)
             frees the room (kind 0) and loses the claim.
  claim, lock   for 50 points a player with no claim yet takes a room that
             has no kind, is not the room goal_room and has strong
             exits up and down (the fifth and sixth exit words) and no
             words at +0x08: lock needs nothing more, claim needs a team
             (+0x5F above 0).  The room's kind becomes 0x1A for lock and
             0x1B for claim, its owner (+0x4E) the player or his team, and
             the player's saved place (+0x7B and +0x6F to +0x73) the room.
  h, s, d, c   (any word starting so) in a room of kind 3, for 15 points,
             the health maximum (+0x24, up to 125) or the strength,
             dexterity or constitution (+0x20, +0x21, +0x22, up to 25)
             goes up by one.
Original address: 11:2610.
*/
void request_command(void) /* command: req, request                */
{
  int* hp = NULL;
  struct room* rm;
  struct item* it;
  int need = 3;
  int cost = 0;
  int limit = 25;
  char* label;
  char* ab = NULL;
  int kind;
  int i;

  /* no service named: tell him how to ask */
  if (margc < 2) {
    prfmsg(TYPEHELP);
    send_or_discard_output(cur_player->chan);
  } else if (sameas(margv[1], "heal")) {
    /* health: a room of kind 3, a point to pay, and room to grow */
    if (cur_player->room->fixtures[0] == 3 && cur_player->request_points >= 1 &&
        cur_player->hits < cur_player->max_hits) {
      /* five health points (+0x26) for one point (+0x5C), but
         never above the limit (+0x24) */
      cur_player->hits += 5;
      if (cur_player->hits > cur_player->max_hits) {
        cur_player->hits = cur_player->max_hits;
      }
      cur_player->request_points--;
      prfmsg(HEALED);
      send_or_discard_output(cur_player->chan);
      return;
    }
    tell_request_usage();
  } else if (sameas(margv[1], "recharge")) {
    /* the item in his hand must be a kind 1 item (a charge) */
    if (cur_player->items[0] != 0 &&
        (it = item_record(cur_player->items[0]))->kind == 1) {
      /* the charge to add: with a third word, a number of steps
         of the item (+0x21) or, for f, a whole fill; else one
         step */
      if (margc == 3) {
        if (*margv[2] == 'f' || *margv[2] == 'F') {
          i = (127 - 127 % it->charge_step) - cur_player->charges[0];
        } else {
          i = (int)atol(margv[2]) * it->charge_step;
        }
      } else {
        i = it->charge_step;
      }
      /* a fifth of the charge is paid in points; the charge in the
         hand word (+0x4F) must stay below 127 */
      if (i > 0 && (cost = i / 5) <= cur_player->request_points &&
          cur_player->charges[0] + i < 127) {
        cur_player->charges[0] += i;
        cur_player->request_points -= cost;
        prfmsg(RECHCOMP);
        send_or_discard_output(cur_player->chan);
        return;
      }
    }
    tell_request_usage();
  } else if (sameas(margv[1], "reinforce")) {
    /* four words: a room number up to the highest room
       (high_room) and a direction; the room is a kind 1 room
       and the exit has a strength of 1 to 5 (3-bit field) */
    if (margc == 4 && cur_player->room->fixtures[0] == 1 &&
        cur_player->request_points >= 30 && (i = (int)atol(margv[2])) != 0 &&
        high_room >= i && (rm = get_room_by_number(44, i)) != NULL &&
        (cost = direction_from_word(3)) >= 0 && rm->exits[cost].strength > 0 &&
        rm->exits[cost].strength < 6) {
      /* the exit grows stronger on this side ... */
      i = rm->exits[cost].strength = rm->exits[cost].strength + 1;
      /* ... and on the other side of it */
      rm = get_room_by_number(45, rm->link[cost]);
      rm->exits[opposite_dir[cost]].strength = i;
      cur_player->request_points -= 30;
      prfmsg(REINFORC);
      send_or_discard_output(cur_player->chan);
      return;
    }
    tell_request_usage();
  } else if (sameas(margv[1], "unlock") || sameas(margv[1], "unclaim")) {
    /* a claimed room (kind 0x1A or 0x1B, see claim below) is freed
       by a player who holds a claim (+0x2D bits 5-6) and has 10
       points */
    if ((cur_player->room->kind == 0x1A || cur_player->room->kind == 0x1B) &&
        cur_player->request_points >= 10 && cur_player->status.claim != 0) {
      cur_player->room->kind = 0;
      cur_player->request_points -= 10;
      cur_player->status.claim = 0;
      prfmsg(UNLOCK);
      send_or_discard_output(cur_player->chan);
      return;
    }
    tell_request_usage();
  } else if (sameas(margv[1], "claim") || sameas(margv[1], "lock")) {
    /* the loop stops at the first non-zero word of the room's two
       words at +0x08; i is 2 when both are zero */
    for (i = 0; i < 2 && cur_player->room->area[i] == 0; i++) {
    }
    /* the exits up and down (the fifth and sixth exit words,
       +0x32 and +0x34) must have a strength; the player holds no
       claim yet, the room has no kind and is not the start room
       (goal_room); 50 points; a team is needed unless the
       word starts with l */
    if (cur_player->room->exits[4].strength != 0 &&
        cur_player->room->exits[5].strength != 0 && i == 2 &&
        cur_player->status.claim == 0 && cur_player->room->kind == 0 &&
        cur_player->request_points >= 50 &&
        cur_player->room->number != goal_room &&
        (*margv[1] == 'l' || *margv[1] == 'L' || cur_player->team > 0)) {
      /* the room's owner (+0x4E) is the player (kind 0x1A for
         lock) or his team (kind 0x1B for claim) */
      if (*margv[1] == 'l' || *margv[1] == 'L') {
        cur_player->room->owner = cur_player->char_id;
        cur_player->room->kind = 0x1A;
      } else {
        cur_player->room->owner = cur_player->team;
        cur_player->room->kind = 0x1B;
      }
      /* the claimer's number (+0x50) and his saved place: the
         room number (+0x7B) and its x, y, z (+0x6F to +0x73) */
      cur_player->room->claimer_id = cur_player->char_id;
      cur_player->priv_room = cur_player->room->number;
      cur_player->priv_x = cur_player->room->x;
      cur_player->priv_y = cur_player->room->y;
      cur_player->priv_z = cur_player->room->z;
      cur_player->request_points -= 50;
      cur_player->status.claim = 1;
      prfmsg(CLAIMED);
      send_or_discard_output(cur_player->chan);
      return;
    }
    tell_request_usage();
  } else {
    /* h, s, d or c: raise the health, strength, dexterity or
       constitution */
    kind = tolower(*margv[1]);
    switch (kind) {
      case 'h':
        /* health: up to 125, the maximum at +0x24 is the number
           raised */
        limit = 125;
        cost = 15;
        label = "Health";
        i = cur_player->max_hits;
        hp = &cur_player->max_hits;
        break;
      case 's':
        /* strength (+0x20) */
        cost = 15;
        i = cur_player->strength;
        ab = &cur_player->strength;
        label = "Strength";
        break;
      case 'd':
        /* dexterity (+0x21) */
        cost = 15;
        i = cur_player->dexterity;
        ab = &cur_player->dexterity;
        label = "Dexterity";
        break;
      case 'c':
        /* constitution (+0x22) */
        cost = 15;
        i = cur_player->constitution;
        ab = &cur_player->constitution;
        label = "Constitution";
        break;
    }
    /* a known word, the ability below its ceiling, 15 points and a
       room of kind 3 */
    if (cost != 0 && i < limit && cur_player->request_points >= cost &&
        cur_player->room->fixtures[0] == need) {
      /* raise the health word or the ability byte by one */
      if (hp != NULL) {
        (*hp)++;
      } else if (ab != NULL) {
        (*ab)++;
      }
      cur_player->request_points -= cost;
      prfmsg(UPGRADE, label);
      send_or_discard_output(cur_player->chan);
      return;
    }
    tell_request_usage();
  }
}

/*
The usage answer of the request command: the player is told to type
"help request".  Returns 1 (nothing uses it).
Original address: 11:2ECA.
*/
STATIC int tell_request_usage(void) /* tell the player how to request       */
{
  prfmsg(TYPEHELP);
  send_or_discard_output(cur_player->chan);
  return (1);
}

/*
The form command: the player founds a team named by the second word, with
himself as captain.  He must give a name and not belong to a team already
(+0x5F is 0).  The team is made (create_team); its number is his own
number (+0x1E), put in +0x5F, and he becomes the captain (flag bit 9 at
+0x2C).  When the name is taken the player is told so; whenever no team is
formed he is also pointed to "help team".
Original address: 11:2EF3.
*/
void form_team_command(void) /* command: form                        */
{
  if (margc > 1 && cur_player->team == 0) {
    restore_word_breaks(1);
    if (create_team(cur_player->char_id, margv[1])) {
      cur_player->team = cur_player->char_id;
      cur_player->status.captain = 1;
      prfmsg(TEAMFORM, margv[1]);
      send_or_discard_output(cur_player->chan);
      return;
    }
    prfmsg(TEAMNAME);
    send_or_discard_output(cur_player->chan);
  }
  prfmsg(TEAMHELP);
  send_or_discard_output(cur_player->chan);
}

/*
The recruit command: a team captain (flag bit 9 at +0x2C) offers the
player named in the command line a place on his team.  The other player
must be playing, belong to no team (+0x5F is 0) and be willing (flag
bit 1 at +0x2C clear); his +0x5F is then set to the captain's team
number negated, which is an offer waiting for accept or reject, and both
are told.  Anyone else is told that the player cannot be recruited, and
a player who is not a captain that only captains recruit.
Original address: 11:2FD3.
*/
void recruit_command(void) /* command: recruit                     */
{
  struct player* target;

  if (cur_player->status.captain) {
    rstrin();
    if ((target = find_player_by_name(margv[1])) != NULL && target->team == 0 &&
        !target->status.robot) {
      target->team = -cur_player->team;
      prfmsg(NOTIFY, target);
      send_or_discard_output(cur_player->chan);
      prfmsg(RECRUIT, cur_player, get_team_name(cur_player->team),
             pronoun_words[cur_player->status.sex]);
      send_or_discard_output(target->chan);
    } else {
      prfmsg(CANTRECR, margv[1]);
      send_or_discard_output(cur_player->chan);
    }
  } else {
    prfmsg(ONLYCAPT);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The accept and reject commands: answers an offer to join a team.  An
offer is a negative +0x5F (the team number negated); with a number of 0
or more the player is told he has none.  Accept adds him to the team
(add_team_member): the team and the player are told and he becomes a
member (+0x5F positive).  Reject, or an accept that finds the team full,
tells the player and the team the offer is declined (or that the team has
no room) and clears +0x5F.
Original address: 11:3115.
*/
void accept_reject_command(void) /* command: accept, reject              */
{
  register int ok = 1;

  if (cur_player->team >= 0) {
    prfmsg(NOOFFER);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (sameas(margv[0], "accept")) {
    if ((ok = add_team_member(-cur_player->team, cur_player->char_id)) != 0) {
      prfmsg(ACCEPT, get_team_name(-cur_player->team));
      send_or_discard_output(cur_player->chan);
      prfmsg(RECRUITD, cur_player);
      send_to_team(-cur_player->team);
      cur_player->team = -cur_player->team;
      return;
    }
  }
  if (ok) {
    prfmsg(REJECT, get_team_name(-cur_player->team));
    send_or_discard_output(cur_player->chan);
    prfmsg(REJECTD, cur_player);
    send_to_team(-cur_player->team);
  } else {
    prfmsg(NOROOM);
    send_or_discard_output(cur_player->chan);
  }
  cur_player->team = 0;
}

/*
The roster command: lists the members of the player's team
(list_team_members); a player in no team (+0x5F not above 0) is told he
must be a member.
Original address: 11:32CE.
*/
void roster_command(void) /* command: roster                      */
{
  if (cur_player->team > 0) {
    list_team_members(cur_player->team);
  } else {
    prfmsg(BEMEMBER);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The eject command: the captain of a team (+0x5F above 0, flag bit 9 at
+0x2C) throws a member out.  The member is named in the command line; he
may be playing (find_player_by_name) or only on file (looked up by name
in elwicply.dat, and the record then changed in the file).  He must be
in the captain's team.  The captain cannot eject himself (he must
disband).  The member loses his team and captaincy, is told EJECT when he
is playing, the team is told, and a room he had claimed (his +0x7B, kind
0x1B, a claim for a team) is made his own again (kind 0x1A).  Anything
else gives the message that only a captain can eject a member.
Original address: 11:331A.
*/
void eject_command(void) /* command: eject                       */
{
  struct player* target = NULL;
  struct room* rm;

  /* only a captain (a team number above 0 and flag bit 9 of +0x2C) */
  if (cur_player->team > 0 && cur_player->status.captain) {
    setbtv(player_file);
    restore_word_breaks(1);
    if (sameto(margv[1], cur_player->char_name)) {
      prfmsg(ONLYDISB);
      send_or_discard_output(cur_player->chan);
      return;
    }
    /* a player who is playing: if he is in the team he is told */
    if ((target = find_player_by_name(margv[1])) != NULL &&
        target->team == cur_player->team) {
      prfmsg(EJECT, get_team_name(cur_player->team));
      send_or_discard_output(target->chan);
    } else {
      /* not playing: his record from elwicply.dat, by name, if
         he is in the team */
      if (obtbtv(&plr_buf, capitalise_name(margv[1]), 0, 5) &&
          cur_player->team == plr_buf.team) {
        target = &plr_buf;
      } else {
        target = NULL;
      }
    }
    /* he leaves the team and loses captaincy; the team is told */
    if (target != NULL) {
      target->team = 0;
      target->status.captain = 0;
      prfmsg(EJECTD, target);
      send_to_team(cur_player->team);
      /* a room he claimed for the team (kind 0x1B) becomes his
         own claim again (kind 0x1A, owner his number) */
      if (target->status.claim != 0 && target->priv_room != 0) {
        if ((rm = get_room_by_number(0, target->priv_room)) != NULL &&
            rm->kind == 0x1B) {
          rm->kind = 0x1A;
          rm->owner = target->char_id;
        }
      }
      /* a record read from the file is written back */
      setbtv(player_file);
      if (target == &plr_buf) {
        updbtv(&plr_buf);
      }
      remove_team_member(cur_player->team, target->char_id);
      return;
    }
  }
  prfmsg(CANTEJEC);
  send_or_discard_output(cur_player->chan);
}

/*
The resign command: a member of a team who is not its captain (a team
number above 0 in +0x5F, flag bit 9 of +0x2C clear) leaves the team.  He
is taken out of the team's list (remove_team_member), his team number
becomes 0, and a room he had claimed for the team (his +0x7B, kind 0x1B)
is made his own claim again (kind 0x1A, owner his number).  He and then
the former team are told.  Anyone else is told he has no team to resign
from.
Original address: 11:357D.
*/
void resign_command(void) /* command: resign                      */
{
  struct room* rm;
  register int team;

  if (cur_player->team > 0 && !cur_player->status.captain) {
    remove_team_member(cur_player->team, cur_player->char_id);
    team = cur_player->team;
    cur_player->team = 0;
    /* a room he claimed for the team becomes his own claim again */
    if (cur_player->status.claim != 0 && cur_player->priv_room != 0) {
      if ((rm = get_room_by_number(0, cur_player->priv_room)) != NULL &&
          rm->kind == 0x1B) {
        rm->kind = 0x1A;
        rm->owner = cur_player->char_id;
      }
    }
    prfmsg(RESIGND, cur_player);
    send_to_team(team);
    prfmsg(RESIGN, get_team_name(team));
  } else {
    prfmsg(NORESIGN);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The disband command: the captain (a team number above 0 in +0x5F and flag
bit 9 of +0x2C) breaks up the team, but only when he is the last member
(team_member_count above 1 gives DISCOUNT).  Every player who is playing
(flag bit 0 of +0x2C) and carries the team's number loses the number and
the captaincy bit and is told (a loop over the player array); the team is
deleted; and a room the captain had claimed
for the team (kind 0x1B) is made his own claim again (kind 0x1A).
Anyone who is not a captain is told he cannot disband.
Original address: 11:36C3.
*/
void disband_command(void) /* command: disband                     */
{
  struct room* rm;
  int i;
  int team;

  /* only a captain (+0x5F above 0 and flag bit 9 of +0x2C) may disband */
  if (cur_player->team > 0 && cur_player->status.captain) {
    /* a team of more than one member cannot be disbanded */
    if (team_member_count(cur_player->team) > 1) {
      prfmsg(DISCOUNT);
      send_or_discard_output(cur_player->chan);
    } else {
      /* remember the number, then tell the captain */
      team = cur_player->team;
      prfmsg(DISBAND);
      /* everyone of the team who is playing leaves it */
      for (i = 0; i < slot_count; i++) {
        if (player_array[i].status.in_game && player_array[i].team == team) {
          player_array[i].team = 0;
          player_array[i].status.captain = 0;
          send_or_discard_output(player_array[i].chan);
        }
      }
      /* the team itself goes from the team file */
      delete_team(team);
      /* a room he claimed for the team becomes his own again */
      if (cur_player->status.claim != 0 && cur_player->priv_room != 0) {
        if ((rm = get_room_by_number(0, cur_player->priv_room)) != NULL &&
            rm->kind == 0x1B) {
          rm->kind = 0x1A;
          rm->owner = cur_player->char_id;
        }
      }
    }
  } else {
    prfmsg(NODISB);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The radio command: a member of a team (a team number above 0 in +0x5F)
sends the first word of the command line to the whole team.  The team
number is made negative while the text is sent (send_to_team of the
negated number) and restored afterwards, so that the text reaches the
members but not the sender, who gets the "Message sent." line.  A player
without a team is told he has no transmitter (NOXMIT).
Original address: 11:384D.
*/
void radio_command(void) /* command: radio                       */
{
  restore_word_breaks(1);
  if (cur_player->team > 0) {
    prf("RADIO FROM %s: %s\r", cur_player->char_name, margv[1]);
    cur_player->team = -cur_player->team;
    send_to_team(-cur_player->team);
    cur_player->team = -cur_player->team;
    prf("Message sent.\r");
  } else {
    prfmsg(NOXMIT);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The report command: the player hands in the item number 0x15 (a part the
game collects) which he must carry in one of his six places (+0x43).  The
place is emptied (clear_item_slot), he gets 10 experience points
(add_player_experience) and is told SERVICE.  Without the item he is told
he has no parts (NOPARTS).
Original address: 11:391A.
*/
void report_command(void) /* command: report                      */
{
  register int i;

  for (i = 0; i < 6 && cur_player->items[i] != 0x15; i++) {
  }
  if (i == 6) {
    prfmsg(NOPARTS);
  } else {
    clear_item_slot(cur_player, i);
    add_player_experience(cur_player, 10);
    prfmsg(SERVICE);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The paint command: a player with paint (flag bit 13 of the rights word
+0x69, the one at +0x6A bit 5) writes the rest of the command line on a
sign in the room.  The room has six bytes (+0x0D) listing its signs ended
by a 0; the first free one, or the first sign of kind 10, is found (i
below 6), and the text may take at most as many lines as the player's
+0x5B allows (sign_line_count of the room is below it).  The byte is
set to 10 (a sign), the text goes to set_sign_text with the player's
+0x5B, and he is told SIGNDONE.  Any other case gives the problems
message.
Original address: 11:399C.
*/
void paint_command(void) /* command: paint                       */
{
  register int i;

  for (i = 0; i < 6 && cur_player->room->fixtures[i] != 0 &&
              cur_player->room->fixtures[i] != 10;
       i++) {
  }
  if (margc > 1 && i < 6 && cur_player->abilities.paint &&
      sign_line_count(cur_player->room->number) < cur_player->sec_level) {
    restore_word_breaks(1);
    cur_player->room->fixtures[i] = 10;
    set_sign_text(cur_player->room->number, cur_player->sec_level, margv[1]);
    prfmsg(SIGNDONE);
    send_or_discard_output(cur_player->chan);
  } else {
    tell_problems_message(cur_player->chan);
  }
}

/*
The rocket command: the player must hold the rocket launcher (item 0x16)
in his first place (+0x43).  Its word at +0x4F (the first of the item
words) says: bits 0-3 the rockets left (0 to 15), bits 4-6 the range (0 to
6, or 7 for the whole way, tried as 999), bit 7 burst mode (all rockets
left at once; otherwise one).  With a direction word (direction_from_word)
and rockets left he fires: each rocket follows the exits that many rooms
(follow_exits) and explodes in the last room (rocket_explodes_in_room),
using one rocket.  Otherwise the second word may be "reload" (an item
called "rocket ammo" in a place is used up for 5 rockets, to at most 15),
"mode" (toggle burst mode) or "range" (a number 0 to 6, or f for full).
Everything else gets TYPEROCK.  The field culprit_id is set to the
player's number first (+0x1E).
Original address: 11:3ABD.
*/
void rocket_command(void) /* command: rocket                      */
{
  int where;
  int volley = 1;
  int ammo;
  int i;
  int dir;

  /* the shared field culprit_id takes the player's number (+0x1E) */
  culprit_id = cur_player->char_id;
  /* the launcher (item 0x16) must be in his first place (+0x43) */
  if (margc > 1 && cur_player->items[0] == 0x16) {
    /* the rockets left are the low four bits of the word +0x4F */
    ammo = cur_player->charges[0] & 0xF;
    if ((dir = direction_from_word(1)) >= 0 && ammo != 0) {
      /* fire: burst mode sends all the rockets left */
      if (cur_player->charges[0] & 0x80) {
        volley = ammo;
      }
      /* each rocket flies along the exits of the room he is in */
      prf("Rockets away!\r");
      send_or_discard_output(cur_player->chan);
      for (i = 0; i < volley; i++) {
        where = follow_exits(cur_player->room->number, dir,
                             (cur_player->charges[0] & 0x70) == 0x70
                                 ? 999
                                 : (cur_player->charges[0] & 0x70) >> 4);
        rocket_explodes_in_room(get_room_by_number(0x2E, where), dir);
        ammo--;
      }
      /* the rockets left are stored back in the low bits */
      cur_player->charges[0] =
          (cur_player->charges[0] & 0xF0) | (unsigned char)ammo;
      return;
    }
    /* reload: an item "rocket ammo" in a place adds 5 rockets */
    if (sameas(margv[1], "reload") && ammo < 15 &&
        (i = place_of_named_item(cur_player->items, "rocket ammo")) >= 0) {
      ammo += 5;
      if (ammo > 15) {
        ammo = 15;
      }
      cur_player->items[i] = 0;
      cur_player->charges[0] =
          (cur_player->charges[0] & 0xF0) | (unsigned char)ammo;
      prfmsg(RELOADD);
    }
    /* mode: bit 7 of +0x4F switches between single and burst */
    else if (sameas(margv[1], "mode")) {
      cur_player->charges[0] ^= 0x80;
      if (cur_player->charges[0] & 0x80) {
        prfmsg(MODEBURS);
      } else {
        prfmsg(MODESING);
      }
    }
    /* range: bits 4-6 of +0x4F, "f" for the whole way, else 0 to 6 */
    else if (sameas(margv[1], "range") && margc == 3) {
      if (*margv[2] == 'f') {
        cur_player->charges[0] |= 0x70;
        prfmsg(RANGEMAX);
      } else if ((volley = (int)atol(margv[2])) < 7 && volley >= 0) {
        cur_player->charges[0] =
            (cur_player->charges[0] & 0x8F) | (unsigned char)(volley << 4);
        prfmsg(RANGESET, (cur_player->charges[0] & 0x70) >> 4);
      } else {
        goto bad;
      }
    } else {
      goto bad;
    }
  } else {
  bad:
    prfmsg(TYPEROCK);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The announce command: a player with the right to announce (flag bit 0 of
the rights word +0x69) who has not yet used it (bit 4 clear) sends the
first word of the command line to every player as a "MASTER CONTROL"
line, and bit 4 is set so that he can do it once.  Anyone else gets the
problems message.
Original address: 11:3DE1.
*/
void announce_command(void) /* command: announce                    */
{
  if (margc > 1 && cur_player->abilities.announce &&
      !cur_player->abilities.announced) {
    restore_word_breaks(1);
    prf("***\rMASTER CONTROL: %s\r", margv[1]);
    send_to_all_players();
    cur_player->abilities.announced = 1;
  } else {
    tell_problems_message(cur_player->chan);
  }
}

/*
The ability and disable commands (one routine; the first word of the
command line tells them apart).  A player may hold as many abilities as
his security level (+0x5B) allows; +0x6B counts the abilities he holds
and +0x5C is his pool of request points, which pays for them.  Every
ability is a flag in the rights word (+0x69/+0x6A), see the cases below.
  "ability" alone shows the list of abilities (ABILITY).  "ability <letter>"
buys the ability, which needs its flag clear, enough points and a
security level of at least cost/100-1 (can_afford_ability), and sets the flag.
"disable <letter>" gives it back (it needs the flag set and a player
who holds at least one ability) and clears the flag; the price is
multiplied by enable (1 when buying, 0 when giving back), so giving back
costs nothing and the points are not refunded.  The letters are a
announce, d direct, l locate, p paint, r radar, s shield (a 4-bit level
that goes up or down one step, price (level+1)*(level+1)*100), t telerupt
(a "has it" flag and an ON/OFF flag set together) and w warn (also clears
the warned player in +0x6C).
  "ability integrate <r, a, b or p>" buys the integrate ability for a
rocket, ammunition, a bomb or plastic explosive for 600 points (a
security level of integrate_level is needed); giving one back refunds
nothing and also clears the output buffer (prfptr=prfbuf) before telling
ABCLEAR.  A player who holds as many abilities as his level allows is
told COUNTABL and then, as the original goes on, TYPEAB.  A refused
ability is told NOABLE and then TYPEAB; a letter that is no ability is
told only TYPEAB.
Original address: 11:3E70.
*/
void ability_command(void) /* command: ability, disable            */
{
  int cost;    /* points the ability costs             */
  int disable; /* 1 for "disable", 0 for "ability"     */
  int kind;    /* the letter after "integrate"         */
  int enable;  /* 1 when buying, 0 when giving back    */
  int result;  /* 1 done, -1 refused, 0 limit reached  */

  cost = 0;
  result = 0;
  disable = 0;
  enable = 1;
  if (sameas(margv[0], "disable")) {
    /* the number of abilities held, +0x6B, must not be 0 */
    if (cur_player->ability_count) {
      disable = 1;
      enable = 0;
    } else {
      prfmsg(NODISAB);
      send_or_discard_output(cur_player->chan);
      return;
    }
  }
  if (margc == 1) {
    prfmsg(ABILITY, integrate_level);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* abilities held (+0x6B) against the security level (+0x5B) */
  if (cur_player->ability_count < cur_player->sec_level || disable) {
    /* "ability integrate <letter>": 600 request points (+0x5C) and a
       security level of integrate_level */
    if (margc == 3 && sameto(margv[1], "integrate") &&
        (disable || cur_player->request_points >= 600) &&
        cur_player->sec_level >= integrate_level) {
      switch (kind = tolower(*margv[2])) {
        case 'r': /* rocket: flag +0x6A bit 3           */
          if (cur_player->abilities.integ_rocket == disable) {
            cur_player->abilities.integ_rocket = enable;
            prfmsg(INTEGR);
            result = 1;
          }
          break;
        case 'a': /* ammunition: flag +0x6A bit 4       */
          if (cur_player->abilities.integ_ammo == disable) {
            cur_player->abilities.integ_ammo = enable;
            prfmsg(INTEGA);
            result = 1;
          }
          break;
        case 'b': /* bomb: flag +0x6A bit 2             */
          if (cur_player->abilities.integ_bomb == disable) {
            cur_player->abilities.integ_bomb = enable;
            prfmsg(INTEGB);
            result = 1;
          }
          break;
        case 'p': /* plastic explosive: flag +0x2C bit 6 */
          if (cur_player->status.integ_plastic == disable) {
            cur_player->status.integ_plastic = enable;
            prfmsg(INTEGP);
            result = 1;
          }
          break;
        default:
          prfmsg(NOINTEG);
          send_or_discard_output(cur_player->chan);
          return;
      }
      if (result) {
        /* pay (nothing when giving back) and count the ability */
        cur_player->request_points -= (enable ? 600 : 0);
        cur_player->ability_count += (enable ? 1 : -1);
        if (disable) {
          prfptr = prfbuf;
          prfmsg(ABCLEAR);
        }
      } else {
        prfmsg(NOTABLE);
      }
      send_or_discard_output(cur_player->chan);
      return;
    }
    switch (tolower(*margv[1])) {
      case 'a': /* announce: flag +0x69 bit 0, 100    */
        cost = enable * 100;
        if (cur_player->abilities.announce == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.announce = enable;
          prfmsg(ABANNO);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 'd': /* direct: flag +0x69 bit 2, 300      */
        cost = enable * 300;
        if (cur_player->abilities.direct == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.direct = enable;
          prfmsg(ABDIRE);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 'l': /* locate: flag +0x69 bit 5, 600      */
        cost = enable * 600;
        if (cur_player->abilities.locate == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.locate = enable;
          prfmsg(ABLOCA);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 'p': /* paint: flag +0x6A bit 5, 100       */
        cost = enable * 100;
        if (cur_player->abilities.paint == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.paint = enable;
          prfmsg(ABPAIN);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 'r': /* radar: flag +0x69 bit 3, 300       */
        cost = enable * 300;
        if (cur_player->abilities.radar == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.radar = enable;
          prfmsg(ABRADA);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 's': /* shield: 4-bit level, +0x69 bit 6   */
        cost = (cur_player->abilities.shield + 1) *
               (cur_player->abilities.shield + 1) * enable * 100;
        if (disable + 15 > cur_player->abilities.shield &&
            cur_player->request_points >= cost &&
            ((disable && cur_player->abilities.shield != 0) ||
             (enable &&
              cur_player->sec_level > cur_player->abilities.shield))) {
          cur_player->abilities.shield =
              cur_player->abilities.shield + (enable ? 1 : -1);
          prfmsg(ABSHIE, cur_player->abilities.shield);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 't': /* telerupt: +0x6A bits 6, 7, 200     */
        cost = enable * 200;
        if (cur_player->abilities.telerupt == disable &&
            can_afford_ability(cost)) {
          cur_player->abilities.telerupt = enable;
          cur_player->abilities.telerupt_on = enable;
          prfmsg(ABTELE);
          result = 1;
        } else {
          result = -1;
        }
        break;
      case 'w': /* warn: flag +0x69 bit 1, 300        */
        cost = enable * 300;
        if (cur_player->abilities.warn == disable && can_afford_ability(cost)) {
          cur_player->abilities.warn = enable;
          cur_player->warn_id = 0;
          prfmsg(ABWARN);
          result = 1;
        } else {
          result = -1;
        }
        break;
      default: /* not an ability letter              */
        prfmsg(TYPEAB);
        send_or_discard_output(cur_player->chan);
        return;
    }
  } else {
    prfmsg(COUNTABL);
    send_or_discard_output(cur_player->chan);
    result = 0;
  }
  if (result == 1) {
    /* the ability was bought or given back: pay and count it */
    cur_player->request_points -= cost;
    cur_player->ability_count += (enable ? 1 : -1);
    if (disable) {
      prfptr = prfbuf;
      prfmsg(ABCLEAR);
    }
    send_or_discard_output(cur_player->chan);
  } else {
    if (result == -1) {
      prfmsg(NOABLE);
      send_or_discard_output(cur_player->chan);
    }
    prfmsg(TYPEAB);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The price test of an ability, called by the ability command.  The
player's request points (+0x5C) must cover the price, and his security
level (+0x5B) must be at least price/100-1 (so a 600 point ability needs
level 5).  Returns 1 when both hold, else 0.
Original address: 11:45F8.
*/
STATIC int can_afford_ability(/* can the player pay for an ability    */
                              int cost) /* the price in request points */
{
  if (cur_player->request_points >= cost &&
      cur_player->sec_level >= cost / 100 - 1) {
    return (1);
  }
  return (0);
}

/*
The integrate command: the player who holds the matching integrate
ability turns the six components lying in his room into one new item.
All six places of the room (+0x36, six item numbers) must hold item 0x15
(the component) and the command line must be two words.  The letter of
the second word picks the thing built: a rocket ammo (needs +0x6A
bit 4), b a bomb (+0x6A bit 2), r a rocket rifle (+0x6A bit 3) and p
plastic explosive (+0x2C bit 6).  The six places are emptied, the first
gets the new item (item_number_of_name) and the first of the room's
four words at +0x42 is cleared.  The player is told INTGDONE.  In any
other case he is told INTGHOW, which explains the command.
Original address: 11:463D.
*/
void integrate_command(void) /* command: integrate                   */
{
  int i;           /* place of the room                    */
  unsigned char c; /* the letter, as lower case            */

  /* count the places from the first that hold item 0x15 */
  for (i = 0; i < 6 && cur_player->room->items[i] == 0x15; i++) {
  }
  /* all six there, two words, and the right ability for the letter */
  if (i == 6 && margc == 2 &&
      ((c = tolower(*margv[1])) == 'a' && cur_player->abilities.integ_ammo ||
       c == 'b' && cur_player->abilities.integ_bomb ||
       c == 'r' && cur_player->abilities.integ_rocket ||
       c == 'p' && cur_player->status.integ_plastic)) {
    /* the components are used up: empty all six places */
    i = 0;
    do {
      cur_player->room->items[i] = 0;
      i++;
    } while (i < 6);
    /* the new item goes into the first place of the room */
    switch (c) {
      case 'a':
        cur_player->room->items[0] = item_number_of_name("rocket ammo");
        break;
      case 'b':
        cur_player->room->items[0] = item_number_of_name("bomb");
        break;
      case 'r':
        cur_player->room->items[0] = item_number_of_name("rocket rifle");
        break;
      case 'p':
        cur_player->room->items[0] = item_number_of_name("plastic explosive");
        break;
    }
    /* the word that goes with that place (+0x42) is cleared */
    cur_player->room->charges[0] = 0;
    prfmsg(INTGDONE);
  } else {
    prfmsg(INTGHOW);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The telerupt command.  A player who holds the telerupt ability
(+0x6A bit 6, bought with the ability command) switches the telerupt
flag (+0x6A bit 7) over and is told "Telerupt ON" or "Telerupt OFF".
While it is ON he is not teleported by the Team, Player and Commie rooms
(message ABTELE).  Anyone else is told NOTABLE.
Original address: 11:47D1.
*/
void telerupt_command(void) /* command: telerupt                    */
{
  if (cur_player->abilities.telerupt) {
    cur_player->abilities.telerupt_on = !cur_player->abilities.telerupt_on;
    prf("Telerupt %s\r", cur_player->abilities.telerupt_on ? "ON" : "OFF");
  } else {
    prfmsg(NOTABLE);
  }
  send_or_discard_output(cur_player->chan);
}

/*
The locate command.  A player who holds the locate ability (+0x69
bit 5) names another player and is told the number of the room he is in
(+0x00 of the room, reached through the player's room pointer at +0x32)
and how far it lies from his own room: the differences of the room's
three coordinates +0x02, +0x04 and +0x06, printed as N, E and U.  A
missing or unknown name gives the problem message; a player without the
ability is told NOTABLE.
Original address: 11:4875.
*/
void locate_command(void) /* command: locate                      */
{
  struct player* other; /* the player asked for                 */

  if (cur_player->abilities.locate) {
    if (margc > 1) {
      restore_word_breaks(1);
      if ((other = find_player_by_name(margv[1])) != NULL) {
        prf("%s is in Room %d at a distance of "
            "N: %d E: %d U: %d\r",
            other, other->room->number, other->room->x - cur_player->room->x,
            other->room->y - cur_player->room->y,
            other->room->z - cur_player->room->z);
        send_or_discard_output(cur_player->chan);
        return;
      }
    }
    tell_problems_message(cur_player->chan);
    return;
  }
  prfmsg(NOTABLE);
  send_or_discard_output(cur_player->chan);
}

/*
The direct command.  A player who holds the direct ability (+0x69
bit 2) and has an armed bomb in his hand (the item in the first place,
+0x43, is named "armed bomb"; the number in +0x4F is its delayed
action) sets the way the bomb will "go off", so that a room is made in
that direction.  "direct" alone shows the direction now set (the word
at +0x0A of the delayed action, an index 0 to 5 into the direction
names, or "Not Set"); "direct <direction>" stores the direction and
confirms it.  A word that is no direction, or no bomb in the hand,
gives the problem message; a player without the ability is told
NOTABLE.
Original address: 11:4981.
*/
void direct_command(void) /* command: direct                      */
{
  struct tact* act; /* the bomb's delayed action            */
  int dir;          /* the direction asked for              */

  if (cur_player->abilities.direct) {
    if (cur_player->items[0] != 0 &&
        sameas(item_record(cur_player->items[0])->label, "armed bomb") &&
        (act = get_delayed_action(cur_player->charges[0])) != NULL) {
      if (margc == 1) {
        prf("DIRECTION: %s\r", act->param >= 0 && act->param < 6
                                   ? dir_short[act->param]
                                   : "Not Set");
        send_or_discard_output(cur_player->chan);
        return;
      } else if ((dir = direction_from_word(1)) >= 0) {
        act->param = dir;
        prf("DIRECTION: Now set to %s\r", dir_short[dir]);
        send_or_discard_output(cur_player->chan);
        return;
      }
    }
    tell_problems_message(cur_player->chan);
    return;
  }
  prfmsg(NOTABLE);
  send_or_discard_output(cur_player->chan);
}

/*
The warn command.  A player who holds the warn ability (+0x69 bit 1)
picks one player to be warned about: the game tells him whenever that
player comes within a number of rooms of him.  The player's number
(his +0x1E) is kept in +0x6C and the distance in rooms in +0x6E (the
third word of "warn <player> <rooms>", 0 to 255, else 5).
  "warn" alone reads the chosen player back from the player file by his
number (key 1 of the record, WARNPLYR; NOWARND when none is chosen),
"warn off" clears the choice, and "warn <player>" sets it.  The name is
looked up among the players in the game, and if there is none, in the
player file (capitalise_name); a player who does not exist or whose
number is 0 (a commie) gives CANTWARN.  Without the ability, and for
a failed read, the player is told NOTABLE.
Original address: 11:4ABA.
*/
void warn_command(void) /* command: warn                        */
{
  int level;                    /* the distance in rooms                */
  struct player* target = NULL; /* the player to be warned about        */
  int found;                    /* result of the player file read       */

  setbtv(player_file);
  if (cur_player->abilities.warn) {
    if (margc == 1) {
      if (cur_player->warn_id == 0) {
        prfmsg(NOWARND);
        send_or_discard_output(cur_player->chan);
        return;
      }
      /* the record whose key 1 is the number kept in +0x6C */
      found = obtbtv(&plr_buf, &cur_player->warn_id, 1, 5);
      if (found != 0) {
        prfmsg(WARNPLYR, &plr_buf, cur_player->warn_range);
        send_or_discard_output(cur_player->chan);
        return;
      }
    } else if (margc == 2 && sameto(margv[1], "off")) {
      cur_player->warn_id = 0;
      prfmsg(WARNOFF);
      send_or_discard_output(cur_player->chan);
      return;
    } else {
      if ((target = find_player_by_name(margv[1])) == NULL) {
        /* not in the game: look the name up in the file */
        found = obtbtv(&plr_buf, capitalise_name(margv[1]), 0, 5);
        if (found != 0) {
          target = &plr_buf;
        }
      }
      if (target == NULL || target->char_id == 0) {
        prfmsg(CANTWARN);
        send_or_discard_output(cur_player->chan);
        return;
      }
      if (margc == 3) {
        level = atol(margv[2]);
      }
      if (margc == 2 || level > 255 || level < 0) {
        level = 5;
      }
      cur_player->warn_range = level;
      cur_player->warn_id = target->char_id;
      prfmsg(OKWARN, target, cur_player->warn_range);
      send_or_discard_output(cur_player->chan);
      return;
    }
  }
  prfmsg(NOTABLE);
  send_or_discard_output(cur_player->chan);
}

/*
The recharge command: the player recharges the gun in his hand.  The
item in the first place (+0x43) must be of kind 1 (+0x18 of the item
record); its record holds the charge one shot uses (+0x21), and the
player's word at +0x4F is the charge left.  "recharge" adds one shot's
worth, "recharge <n>" adds n shots' worth and "recharge f" (or any word
that starts with F) adds enough to reach the largest whole number of
shots that fits in 127.  Every 5 units of charge cost 1 request point
(+0x5C).  When the amount is not positive, the points do not suffice,
the charge would reach 127 or more, or the item is no gun, the player
gets the usage text of the request command.  Otherwise he is told
RECHCOMP.
Original address: 11:4CD5.
*/
void recharge_command(void) /* command: recharge                    */
{
  struct item* it; /* the item in his hand                 */
  int cost;        /* request points to pay                */
  int amount;      /* charge to add                        */

  if (cur_player->items[0] != 0 &&
      (it = item_record(cur_player->items[0]))->kind == 1) {
    if (margc == 2) {
      if (toupper(*margv[1]) == 'F') {
        amount = 127 - 127 % it->charge_step - cur_player->charges[0];
      } else {
        amount = (int)atol(margv[1]) * it->charge_step;
      }
    } else {
      amount = it->charge_step;
    }
    if (amount > 0 && (cost = amount / 5) <= cur_player->request_points &&
        cur_player->charges[0] + amount < 127) {
      cur_player->charges[0] += amount;
      cur_player->request_points -= cost;
      prfmsg(RECHCOMP);
      send_or_discard_output(cur_player->chan);
    } else {
      tell_request_usage();
    }
  } else {
    tell_request_usage();
  }
}

/*
Splits a command line into the name of a player in the room and the
text that follows it ("tell <name> <text>"; the name may be several
words, the text is at least the last word).  The words from word FIRST
up to the last but one are put together in noise_text with a space
after each; then the last word is cut off the end one at a time until
what is left names a player here (find_player_here).  That player is
left in other_player.  Returns the word where the text begins, or
NULL when no name was found.
Original address: 11:4E13.
*/
STATIC char*
split_name_from_text(           /* find the player and the text         */
                     int first) /* the word where the name begins       */
{
  int j;      /* words cut off the end                */
  char* last; /* the last space of the buffer         */

  strcpy(noise_text, margv[first]);
  for (j = first + 1; j < margc - 1; j++) {
    strcat(noise_text, " ");
    strcat(noise_text, margv[j]);
  }
  strcat(noise_text, " ");
  for (j = first; j < margc - 1; j++) {
    last = find_last_char(noise_text, ' ');
    *last = 0;
    if (find_player_here(noise_text) != NULL) {
      break;
    }
  }
  if (j >= margc - 1) {
    return (NULL);
  }
  other_player = find_player_here(noise_text);
  return (margv[margc - 1 - j + first]);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 11:4F36.
*/
void EXPORT endinfrous(void) /* marker: end of this object           */
{}
