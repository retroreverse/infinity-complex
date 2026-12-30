/***************************************************************************
 *                                                                         *
 *   INFINQ.C                                                              *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the characters the game plays itself.  The     *
 *   file keeps the lists of first names and nicknames from which such a   *
 *   character is named, a table of item numbers it chooses from, the      *
 *   counters of the routine that moves it from room to room, and the      *
 *   log file "elwic.log".                                                 *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/* routines of this file that are called before they are written */
STATIC void robot_handle_item(void);
STATIC void robot_toggle_door(struct player* plr);
STATIC void robot_walk_towards(struct player* plr, struct room* rm);
STATIC void robot_shoot_at(struct player* plr, char* name);
STATIC void robot_drop_armed_item(void);
STATIC void mark_robot_arrived(struct player* plr);
STATIC int robot_arrival_marked(struct player* plr);
STATIC void clear_arrival_marks(struct player* plr);
STATIC void set_robot_goal_room(struct player* plr, struct room* rm);
STATIC void count_robot_slots(void);
STATIC void robot_picks_fight(void);

/*
0000  The player slot at which the search for the next slot to move
resumes (4:0FC1 loads it as the first slot to look at; it is set to the
slot found, the slot after it, or 0 when the search has run through all
slots).
*/
int search_slot = 0;

/*
0002  A tick counter: counted up to 60 (4:109F) and then cleared; cleared
again whenever a slot has been taken for moving (4:1092).
*/
int tick_count = 0;

/*
0004  The first names (19) of the characters; one is chosen with
rand() % 19 (4:1E61).  These and the nicknames below are two arrays of
far pointers into the literals that follow the variables.
*/
char* first_names[19] = {"Bill", "Ted",  "Bob",   "Ray",    "Sam",
                         "Mike", "Joe",  "Tim",   "George", "Fred",
                         "Nick", "Tony", "Chuck", "Rocco",  "Al",
                         "Tip",  "Ivan", "Stan",  "Dick"};

/*
0050  The nicknames (15), each with a trailing blank, put in front of a
first name; one is chosen with rand() % 15 (4:1E7A).
*/
char* nicknames[15] = {"Little ", "Big ",         "Mean ",   "Stinky ",
                       "Billy ",  "Old ",         "Uncle ",  "Tiny ",
                       "Mister ", "The Dreaded ", "Judge ",  "Damnable ",
                       "Cowboy ", "Officer ",     "Deadeye "};

/*
The variables without a value, declared from the highest address down
(the compiler lays them out in reverse, so that they end up in the
order of their addresses).
*/

/*
00AF  The exit the character is heading for (0-5, an index into the room's
exits).  Read from the 3-bit field at +0x79 bit 6 of the character's record
at the start of its turn (4:00EC) and written back there (4:0235).  Passed to
exit_is_passable and walk_through_exit.
*/
int heading;

/*
00AD  The state (the word at +0x3D) of the character at the start of its
turn (4:0115).  At the end of the turn (4:1408) a character that was in
state 4 and has gone to state 3 takes its turn again.
*/
int saved_state;

/*
00AC  A flag byte.  Bit 0, foreign_item, is set (4:0833) when the waiting
character finds in the room an item that is not the wanted one, and
cleared (4:083A, 4:09B2) when the room holds no item or only the wanted
one.  Bit 3, yelled, is cleared by robots_tick (4:27F2) and set by
robot_shoot_at (4:2AB1) when a robot has yelled its warning (HOLDIT,
HOLDITB), so that only one robot yells in each tick.  The other bits
(1, 2 and 4 to 7) are read and written by no code.
*/
struct {
  unsigned foreign_item : 1;
  unsigned b1 : 1;
  unsigned b2 : 1;
  unsigned yelled : 1;
  unsigned b4 : 1;
  unsigned b5 : 1;
  unsigned b6 : 1;
  unsigned b7 : 1;
} inq_flags;

/*
00AA  The number of the item the characters are after at the moment: the
rocket rifle, the rocket ammo or a bomb (set by the routine at 4:2E03 from
item_number_of_name).  4:00BC compares the items of a room with it, puts it
in a room's first item place and looks for it in a character's item list.
*/
int wanted_item;

/* 00A6  the module option 13 (stgopt), a text pointer */
char* option_text;

/*
00A4  Counted by the routine at 4:2F56 over the player slots in use
(+0x2C bit 0): the slots with +0x2C bit 1 set and +0x2D bit 4 set.
Cleared first; also written at 4:1D10 and 4:1D56 (0, 1); read at 4:1BC5
(compared with 20) and 4:1D5C.
*/
int slot_count_b;

/*
00A2  Counted by the same routine: the slots in use with +0x2C bit 1
clear.  4:0146 and 4:0844 read it.
*/
int slot_count_a;

/*
00A0  Counted by the same routine: of the slots counted in 00A4, those
whose word at +0x3D is above 4.
*/
int slot_count_c;

/* 009C  the log file elwic.log, opened for appending (4:2EFD) */
FILE* log_file;

/*
Marker that opens the code of this object; it does nothing.
Original address: 4:0000.
*/
void EXPORT startinfinq(void) /* marker: start of this object         */
{}

/*
Starts the characters the game plays itself (the robots).  The room in
which the next one is put is the last room with a free exit
(last_room_with_free_exit); its number is kept twice (newest_room and
previous_room).  The module option 13 is read (option_text keeps the
text).  The player record just below the end of the table (slot count
minus one) and each of the first 20 slots that is not in the game (flag
bit 0 of the word at +0x2C clear) are set up with setup_robot_slot.  Then
choose_wanted_item chooses the item the robots are after.
Original address: 4:0008.
*/
void create_robots(void) /* start the game-played characters     */
{
  int i;

  newest_room = last_room_with_free_exit()->number;
  previous_room = newest_room;
  option_text = stgopt(13);
  setup_robot_slot(&player_array[slot_count - 1]);
  for (i = 0; i < 20; i++) {
    if (player_array[i].status.in_game == 0) {
      setup_robot_slot(&player_array[i]);
    }
  }
  choose_wanted_item();
}

/*
One turn of a robot, a character the game plays itself (cur_player is
the character; the tick routine calls this for each such character).
Whatever the robot does, it does by putting the text of a command into
`input` and running it with run_input_command (which parses the text and calls
the command dispatcher), as if the robot had typed it.  Nothing happens
while no person is in the game (slot_count_a is the number of people, set
by count_robot_slots).

The word at +0x3D is the robot's state and the switch below is a state
machine on it.  Other fields of the robot: +0x3F the state or kind of
action it goes on to when it has got where it is walking to, +0x61 a
counter the states count up or clear, +0x65 the player it is after, +0x6C
the number of the room it walks to, +0x4F the charge of its first item
place (refilled to 120 now and then), bit 12 of the flag word at +0x2C
(byte +0x2D bit 4) marks a robot of the gang that plays the bomb game
(a likely reading; the code does not say).

   -1  idle: with other players in the room it now and then (one turn in
       ten) does something (robot_picks_fight)
    0  wandering: keeps its heading (the exit it takes) or, one turn in
       four or when that exit cannot be passed, picks a new one at random
       among the exits that can; then one chance in five each: walks
       through the exit, yells one of the ZOMBCRY lines, alone in the room
       puts an item down or picks one up or throws one away, types "get"
       and a number, or calls robot_toggle_door
    1  after a player (+0x65): comes to its room, and when the player is
       in sight acts by +0x3F: 0 threatens it (a ZOMBTHR line, only when
       the player's output buffer has room), 1 shoots (with a gun that
       has a charge) or attacks it, 2 does nothing
    2  starts an attack: state 1 with +0x3F = 1
    3  gathers the gang: for the first 270 turns of +0x61 it empties the
       room's item places, puts the wanted item in the first place and
       sets every robot of the gang on itself (their target, state 1,
       +0x3F = 2); then until 275 it counts and recharges; then state 10
    4  waits, counting +0x61 up (state 10 after 270), until the room holds
       only item 21 (then state 3); remembers in inq_flags.foreign_item
       whether the first other item is a foreign one; when fewer gang
       robots are busy than there are people it sets an idle one going
       (state 7)
    5  clears a room: while a hand is free and the room holds an item
       that is not the wanted item, an armed bomb or a component it picks
       that up; when the hands are full or the room is clean it walks to
       a random room (state 6, +0x3F = 7)
    6  walks to room +0x6C, then goes on to the state in +0x3F; on the
       way, in kind 7, it may drop its things (robot_drop_armed_item); kind 8
       turns into state 8 after 320 turns
    7  takes a component from the room (drops what its last hand holds
       first), readies it and walks to the room goal_room
    8  arms and drops the wanted item, calls the gang off (state 0, no
       target) and walks to a room (state 6, +0x3F = 4)
    9  drops a component and walks to a random room (state 6, +0x3F = 7)
   10  looks at a random room: if it is not goal_room and holds the
       wanted item the robot takes and readies it and walks to the
       room newest_room, else it walks to that room (state 6, +0x3F = 4)
   13  looks for a person to talk to (search_slot is where the search
       resumes, tick_count counts the turns without one)
   14  talks to that person: says in which direction and how many rooms
       the room goal_room is, then state 15 if the person carries a
       loaded gun, else back to 13
   15  gives that person an item (number 3, charge 120) and goes to 13
At the end, a robot that began the turn in state 4 and is now in state 3
takes its turn again.  What the quest is, is read only from the
messages (ZOMBCRY0.., ZOMBTHR0..) and the item names.
Original address: 4:00BC.
*/
void robot_turn(void) /* one turn of a game-played character  */
{
  int i, n, m;
  struct player* target;
  struct room* rm;
  unsigned char item_choice[16] = {
      /* item numbers it may put down */
      1, 18, 3, 3, 3, 3, 5, 7, 7, 7, 10, 7, 12, 15, 16, 16};
  int dirs[6]; /* exits that can be passed     */

  /* the heading (+0x79 bits 6-8), the player it is after (+0x65) and
     its state (+0x3D) are kept for the turn */
  heading = cur_player->robot_flags.heading;
  target = cur_player->watching;
  saved_state = cur_player->robot_state;
  if (target == NULL && cur_player->robot_state == 1) {
    cur_player->robot_state = 0;
  }
  /* count the people and the gang; with no person in the game the
     robots do nothing */
  count_robot_slots();
  if (slot_count_a == 0) {
    return;
  }
  switch (cur_player->robot_state) {
    case -1:
      /* idle: with company in the room, act now and then */
      if (count_players_in_room(cur_player->room) > 1) {
        if (rand() % 10 == 0) {
          robot_picks_fight();
        }
      }
      break;
    case 0:
      /* wandering: choose the heading again when the exit is shut or
         one turn in four */
      if (exit_is_passable(cur_player->room, heading) == 0 ||
          rand() % 100 < 25) {
        i = 0;
        for (n = 0; n < 6; n++) {
          /* list the exits that can be passed */
          if (exit_is_passable(cur_player->room, n)) {
            dirs[i] = n;
            i++;
          }
        }
        if (i != 0) {
          heading = dirs[rand() % i];
        }
        cur_player->robot_flags.heading = heading;
      }
      /* then do one of five things by chance */
      switch (rand() % 5) {
        case 0:
          /* walk through the exit it is heading for */
          walk_through_exit(heading);
          break;
        case 1:
          /* yell one of the twenty ZOMBCRY lines (they use the name) */
          sprintf(input, getmsg(ZOMBCRY0 + rand() % 20), cur_player);
          run_input_command();
          break;
        case 2:
          /* alone in the room: deal with the items lying there (the
             six item places of the room are at +0x36) */
          if (count_players_in_room(cur_player->room) == 1) {
            for (i = 0; i < 6 && cur_player->room->items[i] == 0; i++) {
            }
            /* an empty room with the sixth exit (+0x2A + 10, the
               exit word at +0x34) in use: put a chosen item
               down, 6 of the jetpack or 30 of any other */
            if (i == 6 && cur_player->room->exits[5].strength != 0) {
              i = item_choice[rand() % 16];
              put_item_in_room(i,
                               (item_number_of_name("jetpack") == i) ? 6 : 30);
            }
            /* the first place holds an item: take it when a hand
               (item place at +0x43) is free, else get rid of
               the first item of kind 0 or more it carries */
            else if (i == 0) {
              for (i = 0; i < 6 && cur_player->items[i] != 0; i++) {
              }
              if (i < 6) {
                sprintf(input, "get");
                run_input_command();
              } else {
                for (i = 0;
                     i < 6 && item_record(cur_player->items[i])->kind < 0;
                     i++) {
                }
                if (i < 6) {
                  cur_player->items[i] = 0;
                }
              }
            } else {
              /* items in some other place: now and then act */
              if (rand() % 10 == 0) {
                robot_picks_fight();
              }
            }
          }
          break;
        case 3:
          /* take the item in a hand place chosen by chance */
          strcpy(input, spr("get %d", rand() % 6));
          run_input_command();
          break;
        case 4:
          robot_toggle_door(cur_player);
          break;
      }
      break;
    case 1:
      /* after a player: get to its room and keep it in sight */
      if (robot_arrival_marked(cur_player) == 0) {
        robot_walk_towards(cur_player, target->room);
      }
      clear_arrival_marks(cur_player);
      if (room_in_sight_of_player(cur_player, target->room) != 0) {
        /* +0x3F 0: threaten a person whose output buffer (channel
           +0x3B) has room for the line */
        if (cur_player->robot_next == 0) {
          if (target->status.robot == 0 && btuoba(target->chan) > outbsz - 10) {
            sprintf(input, getmsg(ZOMBTHR0 + rand() % 10), target);
            run_input_command();
          }
        }
        /* +0x3F 1: shoot with a gun (item kind 1) that has a
           charge in its place (+0x4F), else attack */
        else if (cur_player->robot_next == 1) {
          if (item_record(cur_player->items[0])->kind == 1 &&
              cur_player->charges[0] > 0) {
            strcpy(input, spr("shoot %s", target));
          } else {
            strcpy(input, spr("attack %s", target));
          }
          run_input_command();
          /* the target is dead (health at +0x26): back to
             wandering */
          if (target->hits <= 0) {
            cur_player->robot_state = 0;
          }
          robot_handle_item();
        } else if (cur_player->robot_next == 2) {
          /* +0x3F 2: nothing to do */
        }
      }
      break;
    case 2:
      /* start of an attack: shoot or attack in state 1 */
      robot_handle_item();
      cur_player->robot_state = 1;
      cur_player->robot_next = 1;
      break;
    case 3:
      /* gather the gang: the first 270 turns of the counter (+0x61)
         clear the room's item places, put the wanted item in the
         first and call the gang */
      if (cur_player->score < 270) {
        for (i = 0; i < 6; i++) {
          cur_player->room->items[i] = 0;
        }
        cur_player->room->items[0] = wanted_item;
        cur_player->status.gang = 0;
        /* every other robot of the gang in the game: target this
           one, attack (state 1, +0x3F = 2) and set flag bit 0
           of +0x79 (probably: called to a fight) */
        for (i = 0; i < slot_count; i++) {
          if (player_array[i].status.in_game && player_array[i].status.gang) {
            player_array[i].watching = cur_player;
            player_array[i].robot_state = 1;
            player_array[i].robot_next = 2;
            player_array[i].robot_flags.hostile = 1;
          }
        }
        cur_player->status.gang = 1;
        cur_player->robot_state = 10;
        cur_player->score = 270;
      } else if (cur_player->score < 275) {
        /* a few more turns to recharge, then go on */
        cur_player->score++;
        cur_player->charges[0] = 120;
      } else {
        cur_player->robot_state = 10;
      }
      break;
    case 4:
      /* wait: after 270 turns of the counter go on to state 10 */
      if (cur_player->score++ > 270) {
        cur_player->robot_state = 10;
      }
      cur_player->charges[0] = 120;
      for (i = 0; i < 6 && cur_player->room->items[i] == 21; i++) {
      }
      /* the room holds nothing but item 21 in its first places: state 3;
         else note in inq_flags.foreign_item whether the first other
         item is one that is not the wanted item */
      if (i == 6) {
        cur_player->robot_state = 3;
      } else {
        if ((m = cur_player->room->items[i]) != 0 && m != wanted_item) {
          inq_flags.foreign_item = 1;
        } else {
          inq_flags.foreign_item = 0;
        }
      }
      /* recount; when fewer gang robots are busy than there are
         people, send the first idle one (state below 1) to work */
      count_robot_slots();
      if (slot_count_c < slot_count_a) {
        for (n = 0; n < slot_count; n++) {
          if (player_array[n].status.in_game && player_array[n].status.gang &&
              player_array[n].robot_state < 1) {
            player_array[n].robot_state = 7;
            break;
          }
        }
      }
      break;
    case 5:
      /* clear a room: i is the first free hand place of the robot,
         n the first place of the room that holds something other
         than nothing, the wanted item, an armed bomb or a component */
      for (i = 0; i < 6 && cur_player->items[i] != 0; i++) {
      }
      for (n = 0; n < 6 &&
                  ((m = cur_player->room->items[n]) == 0 || m == wanted_item ||
                   item_number_of_name("armed bomb") == m ||
                   item_number_of_name("component") == m);
           n++) {
      }
      /* hands full or nothing foreign left: walk to a random room
         (state 6, then state 7 on arrival) */
      if (i == 6 || n == 6) {
        cur_player->robot_state = 6;
        cur_player->robot_next = 7;
        rm = place_item_in_random_room();
        set_robot_goal_room(cur_player, rm);
        cur_player->score = 0;
      }
      /* the room is clean, else pick the foreign item up */
      if (n == 6) {
        inq_flags.foreign_item = 0;
      } else if (i != 6) {
        strcpy(input, "get  ");
        input[4] = n + '0';
        run_input_command();
      }
      break;
    case 6:
      /* walking to room +0x6C: on arrival go on to the state in
         +0x3F, else keep walking */
      if (cur_player->room->number == cur_player->warn_id) {
        cur_player->robot_state = cur_player->robot_next;
      } else {
        clear_arrival_marks(cur_player);
        /* +0x3F 7: the longer it has walked (counter less the
           signed byte at +0x30) the more likely
           robot_drop_armed_item */
        if (cur_player->robot_next == 7) {
          if (cur_player->score - cur_player->goal_distance > rand() % 40) {
            robot_drop_armed_item();
            cur_player->score = 0;
            break;
          }
        }
        /* +0x3F 8: after 320 turns go to state 8; +0x3F 8 and 4
           keep the charge of the first place full */
        if (cur_player->robot_next == 8) {
          if (cur_player->score > 320) {
            cur_player->robot_state = 8;
          } else {
            cur_player->charges[0] = 120;
          }
        } else if (cur_player->robot_next == 4) {
          cur_player->charges[0] = 120;
        }
      }
      break;
    case 7:
      /* a component lies in the room: make a hand free ("drop 5"),
         take it, ready it and walk to the room goal_room */
      if ((m = place_of_named_item(cur_player->room->items, "component")) >=
          0) {
        strcpy(input, "drop 5");
        run_input_command();
        strcpy(input, "get  ");
        input[4] = m + '0';
        run_input_command();
        strcpy(input, "ready");
        run_input_command();
        cur_player->robot_state = 6;
        cur_player->robot_next = 9;
        set_robot_goal_room(cur_player, get_room_by_number(20, goal_room));
        cur_player->score = 0;
        /* turn round: the opposite of the exit it was heading for
           (opposite_dir holds the opposite of each exit) */
        cur_player->robot_flags.heading =
            opposite_dir[cur_player->robot_flags.heading];
      } else {
        /* none here: walk to a random room */
        rm = place_item_in_random_room();
        set_robot_goal_room(cur_player, rm);
        cur_player->score = 0;
      }
      break;
    case 8:
      /* arm the wanted item it carries and drop it */
      if ((m = place_of_item_in_list(cur_player->items, wanted_item)) >= 0) {
        strcpy(input, "arm  ");
        input[4] = m + '0';
        run_input_command();
        strcpy(input, "drop  ");
        input[5] = m + '0';
        run_input_command();
      }
      /* call the gang off: state 0, flag bit 0 of +0x79 cleared, no
         target */
      for (i = 0; i < slot_count; i++) {
        if (player_array[i].status.in_game && player_array[i].status.gang) {
          player_array[i].robot_state = 0;
          player_array[i].robot_flags.hostile = 0;
          player_array[i].watching = NULL;
        }
      }
      /* and walk away to the room goal_room */
      set_robot_goal_room(cur_player, get_room_by_number(58, goal_room));
      cur_player->robot_state = 6;
      cur_player->robot_next = 4;
      cur_player->robot_flags.hostile = 1;
      cur_player->score = 0;
      break;
    case 9:
      /* drop the component it carries and walk to a random room */
      if ((m = place_of_named_item(cur_player->items, "component")) >= 0) {
        strcpy(input, "drop  ");
        input[5] = m + '0';
        run_input_command();
      }
      rm = place_item_in_random_room();
      set_robot_goal_room(cur_player, rm);
      cur_player->score = 0;
      cur_player->robot_state = 6;
      cur_player->robot_next = 7;
      /* turn round, as in state 7 */
      cur_player->robot_flags.heading =
          opposite_dir[cur_player->robot_flags.heading];
      break;
    case 10:
      /* a random room that is not the one in goal_room: take the
         wanted item lying there and walk to the room newest_room,
         or walk to that random room */
      cur_player->charges[0] = 120;
      if ((rm = place_item_in_random_room())->number != goal_room) {
        if ((m = place_of_item_in_list(cur_player->room->items, wanted_item)) >=
            0) {
          strcpy(input, "get  ");
          input[4] = m + '0';
          run_input_command();
          strcpy(input, "ready");
          run_input_command();
          cur_player->robot_state = 6;
          cur_player->robot_next = 8;
          i = rm->number;
          set_robot_goal_room(cur_player, get_room_by_number(18, newest_room));
          goal_room = i;
        } else {
          goal_room = rm->number;
          set_robot_goal_room(cur_player, get_room_by_number(70, goal_room));
          cur_player->score = 0;
          cur_player->robot_state = 6;
          cur_player->robot_next = 4;
        }
      }
      break;
    case 13:
      /* look through the player slots, from where the last search
         ended, for a person in the game (bit 0 set, bit 1 clear,
         byte +0x5B 0) (probably: a newcomer) */
      for (n = search_slot; n < slot_count; n++) {
        if (player_array[n].status.in_game &&
            player_array[n].status.robot == 0 &&
            player_array[n].sec_level < 1) {
          search_slot = n;
          break;
        }
      }
      /* found: go and speak to it (state 14) and resume after it
         next time; else count the turn, and after 60 begin again */
      if (n < slot_count) {
        search_slot = n + 1;
        if (slot_count == search_slot) {
          search_slot = 0;
        }
        cur_player->robot_state = 14;
        cur_player->watching = &player_array[n];
        tick_count = 0;
      } else {
        tick_count++;
        if (tick_count >= 60) {
          tick_count = 0;
          search_slot = 0;
        }
      }
      break;
    case 14:
      /* the person is gone: look again; in another room: go there */
      if (target == NULL) {
        cur_player->robot_state = 13;
        break;
      }
      if (cur_player->room != target->room) {
        robot_walk_towards(cur_player, target->room);
        break;
      }
      /* the person is here: whisper where the room goal_room is
         (x, y and z of the rooms, room +0x02, +0x04, +0x06); the "s"
         argument of the lines for south, west and down is left over
         from the lines for north, east and up (sic) */
      prf("whisper to %s Hey, I know what you're looking for. "
          "It's ",
          target);
      rm = get_room_by_number(21, goal_room);
      if ((n = rm->x - target->room->x) > 0) {
        prf("%d room%s north ", n, (n > 1) ? "s" : "");
      } else if (n < 0) {
        prf("%d rooms south ", -n, (-n > 1) ? "s" : "");
      }
      if ((n = rm->y - target->room->y) > 0) {
        prf("%d rooms east ", n, (n > 1) ? "s" : "");
      } else if (n < 0) {
        prf("%d rooms west ", -n, (-n > 1) ? "s" : "");
      }
      if ((n = rm->z - target->room->z) > 0) {
        prf("%d rooms up ", n, (n > 1) ? "s" : "");
      } else if (n < 0) {
        prf("%d rooms down ", -n, (-n > 1) ? "s" : "");
      }
      prf("from here.  But be careful.");
      strcpy(input, prfbuf);
      clrprf();
      run_input_command();
      /* the first item the person carries that is a gun (kind 1)
         with a charge: none means it is unarmed and gets an item
         (state 15) */
      for (n = 0; n < 6; n++) {
        if (item_record(cur_player->watching->items[n])->kind == 1 &&
            cur_player->watching->charges[n] > 0) {
          break;
        }
      }
      if (n == 6) {
        cur_player->robot_state = 15;
        break;
      }
      /* armed: let it go and look for the next one */
      cur_player->watching = NULL;
      cur_player->robot_state = 13;
      break;
    case 15:
      /* the person is gone: look again; in another room: go there */
      if (target == NULL) {
        cur_player->robot_state = 13;
        break;
      }
      if (cur_player->room != target->room) {
        robot_walk_towards(cur_player, target->room);
      } else {
        /* in the same room: put item 3 with a charge of 120 in the
           first free hand place and drop it for the person */
        for (n = 0; n < 6; n++) {
          if (cur_player->items[n] == 0) {
            cur_player->items[n] = 3;
            cur_player->charges[n] = 120;
            sprintf(input, "say Take this, you'll need it.");
            run_input_command();
            sprintf(input, "drop %d", n);
            run_input_command();
            break;
          }
        }
        cur_player->robot_state = 13;
        cur_player->watching = NULL;
      }
      break;
  }
  /* a robot that was waiting (state 4) and is now to gather the gang
     (state 3) takes its turn again at once */
  if (saved_state == 4 && cur_player->robot_state == 3) {
    robot_turn();
  }
}

/*
Called by robot_turn.  It looks after the item in the first item place
(+0x43) of the current character, a robot.  A gun (item kind 1) with a
charge left (the word at +0x4F) is left alone.  A robot with nothing in
its first place is given an item number from 3 to 5 (it is also the
readied item, +0x39) and a charge of 30 to 120.  A robot that carries
something drops it ("drop 0"); then, if it still holds something, it
whines or throws the item in a random direction.  A robot of the gang
(bit 12 of the flag word at +0x2C) that is still holding something goes
to state 6 with nobody to follow and walks to room 65.
Original address: 4:1454.
*/
STATIC void robot_handle_item(void) /* robot handle item                    */
{
  /* a gun with a charge left stays as it is */
  if (item_record(cur_player->items[0])->kind != 1 ||
      cur_player->charges[0] <= 0) {
    if (cur_player->items[0] == 0) {
      /* empty-handed: an item from 3 to 5, readied, and a charge */
      cur_player->items[0] = rand() % 3 + 3;
      cur_player->ready_item = cur_player->items[0];
      cur_player->charges[0] = (rand() % 4 + 1) * 30;
    } else {
      /* holding something: put it down first */
      strcpy(input, "drop 0");
      run_input_command();
      if (cur_player->items[0] != 0) {
        /* still holding something: whine or throw it */
        switch (rand() % 2) {
          case 0:
            strcpy(input, "whine Damn.");
            break;
          case 1:
            strcpy(input, "throw ");
            strcat(input, dir_short[rand() % 6]);
            break;
        }
        run_input_command();
        /* a gang robot with its hands full walks to room 65 */
        if (cur_player->items[0] != 0 && cur_player->status.gang) {
          cur_player->robot_state = 6;
          cur_player->watching = NULL;
          set_robot_goal_room(cur_player, get_room_by_number(65, goal_room));
          cur_player->robot_next = -1;
        }
      }
    }
  }
}

/*
Parses the text in `input` and runs it as a command, as if the player
had typed it.
Original address: 4:161A.
*/
void run_input_command(void) /* run one typed command                */
{
  parsin();
  command_dispatcher();
}

/*
Sends the output text that has been built for a character: for a real
channel (0 or more) it is output to that user; for a negative channel (a
game-played character has none) the text is thrown away by setting the
output pointer back to the start of the buffer.
Original address: 4:162C.
*/
void send_or_discard_output(/* send or discard output               */
                            signed char channel) /*   the user's channel */
{
  if (channel >= 0) {
    outprf(channel);
  } else {
    prfptr = prfbuf;
  }
}

/*
Chooses the player a robot (slot) is after: the player whose key
(+0x1E) is culprit_id, the attacker's number.  A robot above state 2
that has a target goes after it with send_robot_after_player and gets bit 5
of the flag word at +0x79.  A robot in a lower state goes to state 2 when it is
already after that player, else to state 1 (kind 0) if the target is
somebody else; the target is then remembered at +0x65.
Original address: 4:1667.
*/
void robot_go_after_attacker(/* robot go after attacker              */
                             unsigned char slot) /*   the robot slot */
{
  struct player* target = NULL;
  int n;
  int i;

  /* find the player whose number is culprit_id */
  for (i = 0; (n = slot_count) > i && player_array[i].char_id != culprit_id;
       i++) {
  }
  if (n > i && culprit_id != 0) {
    target = &player_array[i];
  }
  /* a robot in a high state goes after the target at once */
  if (player_array[slot].robot_state > 2) {
    if (target != NULL) {
      send_robot_after_player(target);
      player_array[slot].robot_flags.retaliate = 1;
    }
  } else {
    /* a low state: already after the target, or start after it */
    if (target != NULL && player_array[slot].watching == target) {
      player_array[slot].robot_state = 2;
    } else if (&player_array[slot] != target && target != NULL) {
      player_array[slot].robot_state = 1;
      player_array[slot].robot_next = 0;
    }
    if (&player_array[slot] != target && target != NULL) {
      player_array[slot].watching = target;
    }
  }
}

/*
Makes the current player (cur_player) a game-played character, a
robot.  Returns 0 when it must not be done: a player who is not yet a
robot, standing in a room of kind 0x1A, 0x1B or 0x18, with nothing
cursed (no item of a negative kind) in the six item places.  Otherwise
the robot is set up: a random heading (an exit, 0-5, in the 3-bit field
at +0x79 bit 6), state 0, bits 3 and 4 of the flag word at +0x79 cleared,
bits 2 and 1 of the flag word at +0x2C set (it is a character the game
plays itself), and as its channel the number before the first user
(-(usrnum+1), a negative number).  Returns 1.
Original address: 4:17F0.
*/
int turn_player_into_robot(void) /* turn player into robot               */
{
  int i;

  /* look for a cursed item (a negative kind) among the six places */
  for (i = 0; i < 6 && (cur_player->items[i] == 0 ||
                        item_record(cur_player->items[i])->kind >= 0);
       i++) {
  }
  if (!cur_player->status.robot) {
    /* not yet a robot: refuse in these rooms when nothing is cursed */
    if ((cur_player->room->kind == 0x1A || cur_player->room->kind == 0x1B ||
         cur_player->room->kind == 0x18) &&
        i == 6) {
      return (0);
    }
    /* set it up: heading, state 0, the game-played marks, channel */
    cur_player->robot_flags.heading = rand() % 6;
    cur_player->robot_state = 0;
    cur_player->robot_flags.arrived = 0;
    cur_player->robot_flags.arrived_twice = 0;
    cur_player->status.brief = 1;
    cur_player->status.robot = 1;
    cur_player->chan = -(usrnum + 1);
  }
  return (1);
}

/*
Takes the game-played mark (bit 1 of the flag word at +0x2C) off a
character and gives it the current user's channel number.
Original address: 4:1933.
*/
void robot_to_real_player(/* robot to real player                 */
                          struct player* plr) /*   the player */
{
  plr->status.robot = 0;
  plr->chan = usrnum;
}

/*
Sets up one player record (plr, a slot of the player array) as a
character the game plays itself, a robot, and gives it a name and a
place.  The record is cleared and made a new character with
create_player_record; the current player and the user number are
borrowed for the time of the work and put back at the end (the work
needs `cur_player` and `usrnum` to be this slot).  Common to all
robots: a random heading (3-bit field at +0x79 bit 6), state 0, bits 0-2
of the flag word at +0x2C set, the channel -(slot + 1), nobody to follow
(+0x65).  Then one of three kinds is made:
  - when no player has the name of message 14 yet: the first robot,
    named by message 14 and put in the room given by message 161 and
    number 21, with item 4 (charge 120) in the first place and item 7 in
    the second, state 4, rights field 10 at +0x69 bit 6, 100 health
    points, the gang mark (bit 12 of +0x2C) and record kind 34 or 110;
    when the item chosen by choose_wanted_item is the rocket rifle or the
    component, choose_wanted_item runs again;
  - when 20 or more robots are in the game (counted by count_robot_slots), the
    record is cleared again and nothing is made;
  - when no player has the name of message 162 yet: a robot with that
    name, kind 109, account kind 2, state 13, put in a random room of
    1-19 given by number 22;
  - otherwise an ordinary robot: item 3 (charge 120) and item 7, state 5
    when a foreign item lies in the room (inq_flags.foreign_item), -1 when
    there are more robots in play than people (slot_count_c over
    slot_count_a), else 7; 100 health points, the gang mark, kind 110.
    Its name is the message 14+i text and the option text (i = 1 to 19,
    the first name nobody has; the sex is read from message 34+i: "she"
    or "She" in it makes the account kind 1), or, when the message is
    empty, a nickname, a first name and the option text chosen at random
    (30 characters at most, not taken); with an "Evil" robot waiting
    (evil_name) its name is "The Evil" and that name.  The robot is
    put in the room of number 23 and sent on its way with
    set_robot_goal_room to a room chosen by place_item_in_random_room.
Original address: 4:1959.
*/
void setup_robot_slot(/* setup robot slot                     */
                      struct player* plr) /*   the player */
{
  struct player* saved = cur_player;
  char* text;
  char buf[60];
  int old_usrnum = usrnum;
  int i;

  /* a clean record, made a robot with a random heading and state 0 */
  setmem(plr, 131, 0);
  create_player_record(-((int)(plr - player_array) + 1));
  plr->robot_flags.heading = rand() % 6;
  plr->robot_state = 0;
  plr->robot_flags.arrived = 0;
  plr->robot_flags.arrived_twice = 0;
  plr->robot_flags.native = 1;
  plr->robot_flags.retaliate = 0;
  plr->robot_flags.boss = 0;
  /* the game-played marks, in the game, and the channel */
  plr->status.robot = 1;
  plr->status.brief = 1;
  plr->status.in_game = 1;
  plr->chan = -((int)(plr - player_array) + 1);
  plr->watching = NULL;
  /* the work below needs this slot to be the current player and user */
  cur_player = plr;
  usrnum = (int)(plr - player_array);
  if (find_player_by_name(getmsg(14)) == NULL) {
    /* the first robot: its name and place are fixed */
    plr->items[0] = 4;
    plr->charges[0] = 120;
    plr->items[1] = 7;
    plr->robot_state = 4;
    plr->score = 0;
    plr->robot_flags.hostile = 1;
    plr->robot_flags.boss = 1;
    plr->abilities.shield = 10;
    plr->hits = 100;
    plr->max_hits = 100;
    plr->ready_item = 4;
    plr->status.gang = 1;
    if (strlen(getmsg(34)) != 0) {
      plr->desc_msg = 34;
    } else {
      plr->desc_msg = 110;
    }
    strcpy(plr->char_name, getmsg(14));
    put_player_in_room(plr, get_room_by_number(21, goal_room), getmsg(161));
    /* choose the wanted item again when it is one of these */
    if (item_number_of_name("rocket rifle") == wanted_item ||
        item_number_of_name("component") == wanted_item) {
      choose_wanted_item();
    }
  } else {
    /* count the robots in play; 20 is the most */
    count_robot_slots();
    if (slot_count_b >= 20) {
      usrnum = old_usrnum;
      cur_player = saved;
      setmem(plr, 131, 0);
      return;
    }
    /* the second named robot, when nobody has its name */
    if (find_player_by_name(getmsg(162)) == NULL) {
      strcpy(cur_player->char_name, getmsg(162));
      plr->desc_msg = 109;
      plr->status.sex = 2;
      plr->robot_state = 13;
      put_player_in_room(plr, get_room_by_number(22, rand() % 19 + 1),
                         getmsg(161));
    } else {
      /* an ordinary robot: items 3 and 7, a state by the situation */
      plr->items[0] = 3;
      plr->charges[0] = 120;
      plr->items[1] = 7;
      plr->ready_item = 3;
      if (inq_flags.foreign_item) {
        plr->robot_state = 5;
      } else if (slot_count_c > slot_count_a) {
        plr->robot_state = -1;
      } else {
        plr->robot_state = 7;
        plr->score = 0;
      }
      plr->hits = 100;
      plr->max_hits = 100;
      plr->status.gang = 1;
      plr->desc_msg = 110;
      /* an Evil robot is wanted: name it "The Evil" and that name */
      slot_count_b = 0;
      if (evil_name[0] != 0) {
        sprintf(buf, "The Evil %s", evil_name);
        if (find_player_by_name(buf) == NULL) {
          evil_name[0] = 0;
          slot_count_b = 1;
        }
      }
      /* otherwise take the first free name of messages 15-33 */
      if (slot_count_b == 0) {
        /* the first of 19 names that nobody has */
        for (i = 1; i < 20; i++) {
          if (strlen(getmsg(i + 14)) != 0) {
            sprintf(buf, "%s%s", getmsg(i + 14), option_text);
            if (strlen(buf) >= 30) {
              continue;
            }
            if (find_player_by_name(buf) == NULL) {
              if (strlen(text = getmsg(i + 34)) == 0) {
                break;
              }
              /* the sex: "she" or "She" makes it 1 */
              cur_player->desc_msg = i + 34;
              if (strstr(text, "she") == NULL && strstr(text, "She") == NULL) {
                break;
              }
              cur_player->status.sex = 1;
              break;
            }
          } else {
            /* no message: a name from the word lists */
            do {
              do {
                sprintf(buf, "%s%s%s", nicknames[(unsigned)rand() % 15],
                        first_names[(unsigned)rand() % 19], option_text);
              } while (strlen(buf) > 29);
            } while (find_player_by_name(buf) != NULL);
            break;
          }
        }
      }
      /* give it the name, put it in room 23 and send it off */
      strcpy(cur_player->char_name, buf);
      put_player_in_room(plr, get_room_by_number(23, goal_room), getmsg(161));
      set_robot_goal_room(plr, place_item_in_random_room());
    }
  }
  /* put the borrowed current player and user number back */
  cur_player = saved;
  usrnum = old_usrnum;
}

/*
Takes a character out of the game (plr, a slot of the player array).
When there is a free slot (a player slot that is not in the game, flag
bit 0 of +0x2C) and the character is one the game plays itself (bit 1),
it is not saved but handed on to move_player_record with that free slot.
Otherwise everybody who was after this character is let go (+0x65 set to
nobody), the cursed items it carries (item kind below 0) lose their timer
and are put away, and a real player is taken out of the room (message
163) and written back to ELWICPLY.DAT (the record found by its key is
read again by position and updated).  The user number and current player
are borrowed for the work and put back.  Last the record is cleared.
Original address: 4:1F51.
*/
void save_and_clear_player(/* save and clear player                */
                           struct player* plr) /*   the player */
{
  struct player* saved;
  int rc;
  int old_usrnum;
  int n;
  int i;

  /* look for a free slot (one not in the game) */
  for (i = 0; (n = slot_count) > i && player_array[i].status.in_game; i++) {
  }
  if (n == i || !plr->status.robot) {
    /* nobody goes on following this character */
    for (i = 0; slot_count > i; i++) {
      if (player_array[i].watching == plr) {
        player_array[i].watching = NULL;
      }
    }
    /* cursed items (negative kind): stop their timers, put away */
    for (i = 0; i < 6; i++) {
      if (plr->items[i] != 0 && item_record(plr->items[i])->kind < 0) {
        cancel_delayed_action(plr->charges[i]);
        plr->items[i] = 0;
      }
    }
    /* borrow the current player and user number for the save */
    old_usrnum = usrnum;
    saved = cur_player;
    cur_player = plr;
    usrnum = (int)(plr - player_array);
    if (plr->status.robot) {
      remove_player_from_room(plr, getmsg(163));
    }
    room_pointer_to_number();
    setbtv(player_file);
    /* find the stored record by its key and write the character back */
    rc = qrybtv(plr, 0, 55);
    if (rc != 0) {
      gabbtv(NULL, absbtv(), 0);
      updbtv(plr);
    }
    rstbtv();
    cur_player = saved;
    usrnum = old_usrnum;
  } else {
    /* a free slot exists for a robot: hand over to move_player_record */
    move_player_record(plr, &player_array[i]);
  }
  setmem(plr, 131, 0);
}

/*
Called by no routine in the module by name (found as a far pointer).
Moves a character's record (131 bytes) from `from` to `to` and puts
every pointer and number that referred to the old record on the new
one: the owner of each item carried (timer slot place and delayed
action owner, which are given as minus the slot of the new record), the
link in the list of characters standing in the room, the "after whom"
pointer (+0x65) of every slot, and the channel number (+0x3B), which
becomes minus the new slot number less one.
Original address: 4:2194.
*/
void move_player_record(/* move player record                   */
                        struct player*
                            from, /*   the record to move (131 bytes) */
                        struct player* to) /*   the free slot it moves to */
{
  struct player* p;
  int i;

  movmem(from, to, 131);
  for (i = 0; i < 6; i++) {
    if (from->items[i] != 0 && get_timer_slot_place(from->items[i]) != -999) {
      set_timer_slot_place(from->items[i], -(int)(to - player_array));
      set_delayed_action_owner(from->charges[i], (int)(to - player_array), 0);
    }
  }
  /* put the new record in the room's list in place of the old one */
  if (from->room->first_player == from) {
    from->room->first_player = to;
  } else {
    for (p = from->room->first_player; p->next_in_room != from;
         p = p->next_in_room) {
    }
    p->next_in_room = to;
  }
  for (i = 0; i < slot_count; i++) {
    if (player_array[i].watching == from) {
      player_array[i].watching = to;
    }
  }
  to->chan = -((int)(to - player_array) + 1);
}

/*
Picks one of the six exits of the room at random and, if that exit
holds a door (bits 5-6 of the exit word equal to 1), makes the
character open it, or close it when it is open (bit 9): the command
text "open " or "close " plus the direction word is run as a command.
Original address: 4:234F.
*/
STATIC void robot_toggle_door(/* robot toggle door                    */
                              struct player* plr) /*   the player */
{
  int dir;

  if (plr->room->exits[dir = rand() % 6].opening == 1) {
    if (plr->room->exits[dir].is_open == 0) {
      strcpy(input, "open ");
    } else {
      strcpy(input, "close ");
    }
    strcat(input, dir_names[dir]);
    run_input_command();
  }
}

/*
One move of a robot (`plr`) towards the room `rm` (or, when `rm` is
NULL, towards the position stored in its record: +0x6F, +0x71, +0x73,
the x, y and z of the place it is walking to).  The current player and
the user number are borrowed for the robot and put back at the end.

One time in ten the robot just opens or closes a door of the room
(robot_toggle_door).  Otherwise: nothing is done when it already stands in
`rm`, or when `rm` is in sight and the robot holds a gun with a charge
left.  If `rm` is in sight the old heading is dropped (-1); else the
robot keeps the heading kept in the 3-bit field at +0x79 bit 6.  The
differences of the target and the robot's room in x, y and z are worked
out, and every exit except the heading that can be passed (or holds a
closed door) is put in a list: list A when it leads towards the target
on its axis, list B when it does not.  A direction is picked at random
from list A, else from list B, else a random one when there is no
heading.  A passable exit is taken with "move <direction>", a closed
door is opened with "open <direction>" (its stuck bit, bit 4, is
cleared for the command and put back).  The heading field then gets
the opposite direction (opposite_dir), and mark_robot_arrived is called.
Original address: 4:23DE.
*/
STATIC void
robot_walk_towards(/* robot walk towards                   */
                   struct player* plr, /*   the robot */
                   struct room* rm)    /*   the room to go to, or NULL */
{
  struct player* saved;
  int old_usrnum;
  int list_a[3];
  int count_a;
  int count_b;
  int delta[3];
  int stuck;
  int list_b[6];
  int dir;
  int axis; /* 0 x, 1 y, 2 z: the axis of exit i      */
  int i;

  /* borrow the current player and user number for the robot */
  saved = cur_player;
  old_usrnum = usrnum;
  count_a = 0;
  count_b = 0;
  if (rand() % 10 == 0) {
    cur_player = plr;
    usrnum = (int)(plr - player_array);
    robot_toggle_door(plr);
  } else {
    cur_player = plr;
    usrnum = (int)(plr - player_array);
    /* where to: the room asked for, or the stored position */
    if (rm != NULL) {
      if (plr->room == rm) {
        goto done; /* already there                     */
      }
      /* in sight of the room with a charged gun: stay */
      if (room_in_sight_of_player(plr, rm) &&
          item_record(cur_player->items[0])->kind == 1 &&
          cur_player->charges[0] > 0) {
        goto done;
      }
      dir = room_in_sight_of_player(plr, rm) ? -1 : plr->robot_flags.heading;
      delta[0] = rm->x - plr->room->x;
      delta[1] = rm->y - plr->room->y;
      delta[2] = rm->z - plr->room->z;
    } else {
      dir = plr->robot_flags.heading;
      delta[0] = plr->priv_x - plr->room->x;
      delta[1] = plr->priv_y - plr->room->y;
      delta[2] = plr->priv_z - plr->room->z;
    }
    /* sort the usable exits into those towards the goal and the rest */
    for (i = 0; i < 6; i++) {
      if (i == dir) {
        continue;
      }
      if (exit_is_passable(plr->room, i) ||
          (plr->room->exits[i].opening == 1 &&
           plr->room->exits[i].is_open == 0)) {
        /* the odd directions run against their axis */
        axis = i / 2;
        if (i % 2 == 1) {
          delta[axis] = -delta[axis];
        }
        if (delta[axis] <= 0) {
          list_b[count_b++] = i;
        } else {
          list_a[count_a++] = i;
        }
      }
    }
    /* choose the direction */
    if (count_a != 0) {
      dir = list_a[rand() % count_a];
    } else if (count_b != 0) {
      dir = list_b[rand() % count_b];
    } else if (dir == -1) {
      dir = rand() % 6;
    }
    /* go, or open the door that is in the way */
    if (exit_is_passable(plr->room, dir)) {
      strcpy(input, "move ");
      strcat(input, dir_names[dir]);
      run_input_command();
    } else {
      /* a stuck door: clear the stuck bit just for the command */
      stuck = plr->room->exits[dir].stuck;
      plr->room->exits[dir].stuck = 0;
      strcpy(input, "open ");
      strcat(input, dir_names[dir]);
      run_input_command();
      plr->room->exits[dir].stuck = stuck;
    }
    /* the heading becomes the opposite of the exit taken */
    plr->robot_flags.heading = opposite_dir[dir];
    mark_robot_arrived(plr);
  }
done:
  cur_player = saved;
  usrnum = old_usrnum;
}

/*
Called from the game's main tick (INF 2:059F).  Goes through every
player slot of a robot (+0x2C bit 1) after clearing inq_flags.yelled
(the "has yelled" mark of robot_shoot_at).  For each:
  - a robot that follows the current player (+0x65) takes a step towards
    the room the current player is in (robot_walk_towards);
  - a robot with bit 0 of +0x79 and bit 4 of +0x2D (bit 12 of the flag
    word, the gang) that has the current player's room in sight shoots
    at the current player (robot_shoot_at) and the current player goes
    after it (send_robot_after_player); otherwise a robot in a state above
    2 with bit 5 of +0x79 set shoots too and the bit is cleared;
  - one robot in state 6 or 7 (the walkers) is moved on by one step
    towards its goal (robot_walk_towards with no room, the counter +0x61 goes
    up) once per call (`done`) and, when it has reached the room it
    walks to (+0x6C), mark_robot_arrived is called for it.
Original address: 4:27F2.
*/
void robots_tick(void) /* one tick of all the robots           */
{
  int i;
  int done;

  done = 0;
  inq_flags.yelled = 0;
  /* every robot slot */
  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.robot == 0) {
      continue;
    }
    /* a robot after the current player walks to its room */
    if (player_array[i].watching == cur_player) {
      robot_walk_towards(&player_array[i], cur_player->room);
    }
    /* a gang robot in sight of the current player shoots at it */
    if (player_array[i].robot_flags.hostile && player_array[i].status.gang &&
        room_in_sight_of_player(&player_array[i], cur_player->room)) {
      robot_shoot_at(&player_array[i], cur_player->char_name);
      send_robot_after_player(cur_player);
    } else if (player_array[i].robot_state > 2 &&
               player_array[i].robot_flags.retaliate) {
      robot_shoot_at(&player_array[i], cur_player->char_name);
      player_array[i].robot_flags.retaliate = 0;
    }
    /* one walker is moved on in each call */
    if ((player_array[i].robot_state == 6 ||
         player_array[i].robot_state == 7) &&
        done == 0 && robot_arrival_marked(&player_array[i]) == 0) {
      done = 1;
      if (player_array[i].robot_state == 6 ||
          player_array[i].robot_state == 7) {
        robot_walk_towards(&player_array[i], NULL);
        player_array[i].score++;
      }
      if (player_array[i].room->number == player_array[i].warn_id) {
        mark_robot_arrived(&player_array[i]);
      }
    }
  }
}

/*
The robot `plr` shoots at the character called `name`.  The current
player and the user number are borrowed for the robot and put back at
the end.  A robot that cannot see its room (room_is_visible) or whose
first item has no charge (+0x4F) puts its gun away (robot_drop_armed_item).
Otherwise, the first time in a call of robots_tick (inq_flags.yelled
not yet set), it says message 473 (or 474 when it is in state 4) as a
command, then "shoot <name>" is run and the command counter (+0x5E)
is cleared.
Original address: 4:2AB1.
*/
STATIC void robot_shoot_at(/* robot shoot at                       */
                           struct player* plr, /*   the robot */
                           char* name)         /*   the name of the target */
{
  struct player* saved;
  int old_usrnum;

  saved = cur_player;
  old_usrnum = usrnum;
  cur_player = plr;
  usrnum = (int)(plr - player_array);
  if (!room_is_visible(plr->room) || plr->charges[0] <= 0) {
    robot_drop_armed_item();
  } else {
    if (inq_flags.yelled == 0) {
      if (plr->robot_state == 4) {
        strcpy(input, getmsg(HOLDIT));
      } else {
        strcpy(input, getmsg(HOLDITB));
      }
      inq_flags.yelled = 1;
      run_input_command();
    }
    strcpy(input, "shoot ");
    strcat(input, name);
    run_input_command();
    cur_player->attacks = 0;
  }
  cur_player = saved;
  usrnum = old_usrnum;
}

/*
Makes the first robot that is free (in the game, flag bit 1 set, state
below 1, and not an account kind of 2 in bits 3-4 of +0x2C) go after the
character `plr`: it is told who to follow (+0x65) and robot_go_after_
attacker puts it on the way.  The attacker's number (culprit_id) is
set to the character's number for the call and put back.
Original address: 4:2BDB.
*/
void send_robot_after_player(/* send robot after player              */
                             struct player* plr) /*   the player */
{
  int saved_attacker;
  int i;

  saved_attacker = culprit_id;
  culprit_id = plr->char_id;
  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game && player_array[i].status.robot &&
        player_array[i].robot_state < 1 && player_array[i].status.sex != 2) {
      player_array[i].watching = plr;
      robot_go_after_attacker(i);
      break;
    }
  }
  culprit_id = saved_attacker;
}

/*
The current character arms its first item and drops its second one
("arm 1", "drop 1"); if the second place is then empty it is given
item number 7.
Original address: 4:2CA8.
*/
STATIC void robot_drop_armed_item(void) /* robot drop armed item */
{
  strcpy(input, "arm 1");
  run_input_command();
  strcpy(input, "drop 1");
  run_input_command();
  if (cur_player->items[1] == 0) {
    cur_player->items[1] = 7;
  }
}

/*
Returns 1 for a character whose bit 3 of +0x79 is set together with
bit 2 clear, or with bit 4 set; else 0.  (The bit 3 test is written
out in both halves, as the original has it.)
Original address: 4:2CFD.
*/
STATIC int robot_arrival_marked(/* robot arrival marked                 */
                                struct player* plr) /*   the player */
{
  if ((plr->robot_flags.arrived && !plr->robot_flags.native) ||
      (plr->robot_flags.arrived && plr->robot_flags.arrived_twice)) {
    return (1);
  }
  return (0);
}

/*
Sets bit 4 of +0x79 when bit 3 is already set, else sets bit 3.
Original address: 4:2D45.
*/
STATIC void mark_robot_arrived(/* mark robot arrived                   */
                               struct player* plr) /*   the player */
{
  if (plr->robot_flags.arrived) {
    plr->robot_flags.arrived_twice = 1;
  } else {
    plr->robot_flags.arrived = 1;
  }
}

/*
Clears bits 3 and 4 of +0x79.
Original address: 4:2D74.
*/
STATIC void clear_arrival_marks(/* clear arrival marks                  */
                                struct player* plr) /*   the player */
{
  plr->robot_flags.arrived = 0;
  plr->robot_flags.arrived_twice = 0;
}

/*
Sends the character `plr` to the room `rm`: the room's number goes to
+0x6C and its position (x, y, z, 6 bytes from +0x02) to +0x6F, +0x71
and +0x73; the distance from room 24 (of the number in goal_room)
to room 25 (the goal) is kept in +0x30.
Original address: 4:2D90.
*/
STATIC void set_robot_goal_room(/* set robot goal room                  */
                                struct player* plr, /*   the robot */
                                struct room* rm) /*   the room it is sent to */
{
  plr->warn_id = rm->number;
  movmem(&rm->x, &plr->priv_x, 6);
  plr->goal_distance = room_distance(get_room_by_number(24, goal_room),
                                     get_room_by_number(25, plr->warn_id));
}

/*
Chooses the item the robots are after (wanted_item) from what lies in
room number `newest_room` (looked up as kind 26): when the room has
all five of its exits missing and the rocket rifle lies there without
rocket ammo, the ammo; when the rifle does not lie there and is not the
item already wanted, the rifle; otherwise a bomb.  When the bomb is
the item and the room has no exit missing, the room's kind (+0x13) is
cleared, the last room with a free exit is found and gets kind 28, and
newest_room becomes its number.
Original address: 4:2E03.
*/
void choose_wanted_item(void) /* choose wanted item                   */
{
  struct room* rm;

  rm = get_room_by_number(26, newest_room);
  if (count_missing_exits(rm) == 5) {
    if (place_of_named_item(rm->items, "rocket rifle") >= 0) {
      if (place_of_named_item(rm->items, "rocket ammo") < 0) {
        wanted_item = item_number_of_name("rocket ammo");
        goto chosen;
      }
    } else if (item_number_of_name("rocket rifle") != wanted_item) {
      wanted_item = item_number_of_name("rocket rifle");
      goto chosen;
    }
  }
  wanted_item = item_number_of_name("bomb");
chosen:
  if (item_number_of_name("bomb") == wanted_item &&
      count_missing_exits(rm) == 0) {
    rm->kind = 0;
    rm = last_room_with_free_exit();
    rm->kind = 28;
    newest_room = rm->number;
  }
}

/*
Called by no routine in the module.  Appends the line "Entry: <text>"
to the log file "elwic.log" (opened for appending and closed again).
Original address: 4:2EEC.
*/
STATIC void write_log_entry(char* text) /* write log entry */
{
  log_file = fopen("elwic.log", "at");
  if (log_file != NULL) {
    fprintf(log_file, "Entry: ");
    fprintf(log_file, "%s\n", text);
    fclose(log_file);
  }
}

/*
Counts the player slots in use: slot_count_a those with flag bit 1
clear, slot_count_b those with bit 1 set and the gang bit (bit 12 of
the flag word), slot_count_c of those the ones whose state (+0x3D) is
above 4.
Original address: 4:2F56.
*/
STATIC void count_robot_slots(void) /* count robot slots                    */
{
  int i;

  slot_count_b = 0;
  slot_count_c = 0;
  slot_count_a = 0;
  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game) {
      if (player_array[i].status.robot == 0) {
        slot_count_a++;
      } else if (player_array[i].status.gang) {
        slot_count_b++;
        if (player_array[i].robot_state > 4) {
          slot_count_c++;
        }
      }
    }
  }
}

/*
The current character picks a victim: the first character standing in
its room (the one after itself when it is the first), kept in +0x65.
It says "You really bug me, <name>." and kicks the victim, and goes to
state 0.  A victim that is a robot (flag bit 1) in a state below 1
is then set to follow the current character (+0x65), state 1, with +0x3F
(1 when its health +0x26 is below its full health +0x24, else 0).
Original address: 4:2FF0.
*/
STATIC void robot_picks_fight(void) /* robot picks fight                    */
{
  struct player* target;

  if (cur_player->room->first_player == cur_player) {
    cur_player->watching = cur_player->next_in_room;
  } else {
    cur_player->watching = cur_player->room->first_player;
  }
  if (cur_player->watching != NULL) {
    target = cur_player->watching;
    sprintf(input, "say You really bug me, %s.", target->char_name);
    run_input_command();
    sprintf(input, "kick %s", target->char_name);
    run_input_command();
    cur_player->robot_state = 0;
    if (target->status.robot && target->robot_state < 1) {
      target->watching = cur_player;
      target->robot_state = 1;
      if (target->hits < target->max_hits) {
        target->robot_next = 1;
      } else {
        target->robot_next = 0;
      }
    }
  }
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 4:313B.
*/
void EXPORT endinfinq(void) /* marker: end of this object           */
{}
