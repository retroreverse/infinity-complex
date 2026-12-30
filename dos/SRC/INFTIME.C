/***************************************************************************
 *                                                                         *
 *   INFTIME.C                                                             *
 *                                                                         *
 *   The clock of the game.  A routine started every 10 seconds (and one   *
 *   started every 2 seconds) looks after the characters the game plays    *
 *   itself, wounded and dead characters, the chatter of the game's        *
 *   robots, and the timed items: sparks, jetpacks that run out of fuel    *
 *   and smoke bombs that explode.  The object keeps the table of timed    *
 *   events and the table of timer slots that these use.                   *
 *                                                                         *
 *   The two markers startinftime and endinftime open and close the code   *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#define INFTIME_OWNER /* this file defines its shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

int nliniu(void); /* kernel: number of lines in use       */

STATIC void ten_second_game_tick(void);
STATIC void two_second_tick(void);
STATIC int run_delayed_action(struct tact* act, int action_no);

/*
The variables are in the order of their addresses; all of the first group
are initialised (to 0, or to 561), the rest are not.  The number at the
start of each comment is the offset of the variable in the data segment.
*/
static int timer_slots_used = 0;     /* 0000 loop limit over the 50 timer    */
                                     /*   slots (read here, set elsewhere)   */
struct tact* delayed_actions = NULL; /* 0002 the 14-byte delayed actions     */
static int action_capacity = 0; /* 0006 read in 3:1365 (later in INFTIME) */
static int tick_phase = 0;      /* 0008 ticks of 10 seconds, 0 to 6     */
static int round_count = 0;     /* 000A rounds of 7 ticks, 0 to 4       */
int event_count = 0;            /* 000C read by INF (2:0EF9)            */
static int talk_message = 561;  /* 000E message number of the next      */
                                /*   round of robot talk, 561 to 624    */

/* uninitialised, declared highest first                                    */
struct tslot* timer_slots;   /* 001C the 50 timer slots              */
static int nobody_online;    /* 001A 1 while no one is on line       */
struct tevent* timed_events; /* 0016 the 100 timed events            */
static int talk_lines;       /* 0014 lines of the robot talk left    */
int event_running;           /* 0012 read by INFCOMB (10:0630)       */
static int talk_on;          /* 0010 1 while a round of robot talk   */
                             /*   is on                              */

/*
Marker that opens the code of this object; it does nothing.
Original address: 3:0000.
*/
void EXPORT startinftime(void) /* marker: start of this object         */
{}

/*
Starts the two clocks of the game: the tick routine ten_second_game_tick every
10 seconds and two_second_tick every 2 seconds.  Returns 1.
Original address: 3:0008.
*/
int start_game_clocks(void) /* start the game's clocks              */
{
  rtkick(10, ten_second_game_tick);
  rtkick(2, two_second_tick);
  return (1);
}

/*
The 10-second tick of the game, started by start_game_clocks and by itself.
Each tick it runs through every player slot.  A character that plays
itself (flag bit 1 of the word at +0x2C) acts (INFINQ); a dead one is
dealt with (a robot says its last words and drops its things, a person
is made again and put back at the start); a stun wears off; a
character who stays too long in a room marked for no loitering is
warned and then thrown out; a new character's protection runs down;
the health heals by one point every seventh tick; and the proximity
alarm of a character tells it that the character it watches has come
within range.  It counts the people and the active robots and wakes
another robot when there are more people than robots, and it lets the
robots talk in rounds (a round is announced together with the parts
shipment every fifth round of 7 ticks; the lines are the messages from
561 on, taken in turn; a likely reading).  Robots are put to sleep when no
one is on line and woken when someone is.  After that it goes through
the table of timer slots: a spark, a jetpack and a smoke bomb each
count down in the room or in the hands of the player that holds them,
and do their thing when the count runs out.  The routine starts itself
again, 10 seconds later, at the end.
Original address: 3:0033.
*/
STATIC void ten_second_game_tick(void) /* the 10-second tick of the game */
{
  int i, k;
  int place, item;
  int* slot;
  int j, humans, bots;
  int* count;
  struct room* rm;
  int found;

  /* nobody has been counted yet */
  humans = 0;
  bots = 0;

  /* the game's messages are the ones to read from now on */
  setmbk(msg_block);

  /* a round of robot talk is on: the option numbered talk_message holds
     the number of lines of the round, 0 when the round is over */
  if (talk_on != 0) {
    talk_lines = numopt(talk_message, 0, 32767);
    if (talk_lines == 0) {
      talk_on = 0;
      talk_message++;
      if (talk_message == 625) {
        talk_message = 561;
      }
    }
  }

  /* look after every player slot */
  for (i = 0; i < slot_count; i++) {
    usrnum = i;
    cur_player = &player_array[i];
    if (cur_player->status.in_game) {
      /* a character that plays itself gets to act (INFINQ) */
      if (cur_player->status.robot) {
        robot_turn();
      }
      if (cur_player->hits <= 0) {
        /* the character is dead (health +0x26 is 0 or less) */
        if (cur_player->status.robot) {
          /* a robot says a last word and drops its items */
          cur_player->hits = 1;
          strcpy(input, getmsg(ALAS + rand() % 5));
          run_input_command();
          for (k = 0; k < 6; k++) {
            sprintf(input, "drop %d", k);
            run_input_command();
          }
          cur_player->hits = 0;
        }
        prfmsg(DEAD);
        send_or_discard_output(cur_player->chan);
        remove_player_from_room(cur_player, getmsg(CRUMBLE));
        if (cur_player->status.robot == 0) {
          /* a person: the timers of the items carried stop */
          for (k = 0; k < 6; k++) {
            if (item_record(cur_player->items[k])->kind < 0) {
              cancel_delayed_action(cur_player->charges[k]);
            }
          }
          /* nobody fights the dead one any more */
          for (k = 0; k < slot_count; k++) {
            if (player_array[k].status.in_game &&
                player_array[k].watching == cur_player) {
              player_array[k].watching = NULL;
            }
          }
          /* make the character again: the creation routine
             runs with the in-game flag off */
          cur_player->status.in_game = 0;
          create_player_record(usrnum);
          cur_player->status.in_game = 1;
          put_player_in_room(cur_player, get_room_by_number(36, 1),
                             getmsg(EMERGED));
          /* +0x63 above 100: INFINQ 4:2BDB runs once for
             each step above 99, and the characters with
             flag bit 12 who fight this one get bit 0 of
             their +0x79 word (purpose unknown) */
          if (cur_player->repeat_deaths > 100) {
            for (k = cur_player->repeat_deaths; k > 99; k--) {
              send_robot_after_player(cur_player);
            }
            for (k = 0; k < slot_count; k++) {
              if (player_array[k].status.gang &&
                  player_array[k].watching == cur_player) {
                player_array[k].robot_flags.hostile = 1;
              }
            }
          }
        } else {
          /* a robot's end: the INFINQ clean-up routines */
          robot_to_real_player(cur_player);
          save_and_clear_player(cur_player);
          setup_robot_slot(cur_player);
        }
        continue;
      }

      /* a stun (+0x36) wears off by the constitution each tick */
      if (cur_player->stun != 0) {
        cur_player->stun -= cur_player->constitution;
        if (cur_player->stun < 0) {
          cur_player->stun = 0;
        }
      }
      /* more than 11 commands since the last tick: an item
         slot is lost (item_explodes) */
      if (cur_player->attacks > 11) {
        item_explodes(cur_player, 0);
      }
      cur_player->attacks = 0;

      /* rooms tagged as no-loitering areas: two tags per room
         (+0x08, +0x0A) are compared with the two numbers
         noloiter_area_b and noloiter_area_a; the counter in
         bits 10-11 of the flag word runs 0 to 3 */
      if ((cur_player->room->area[0] != 0 &&
           (cur_player->room->area[0] == noloiter_area_a ||
            cur_player->room->area[0] == noloiter_area_b)) ||
          (cur_player->room->area[1] != 0 &&
           (cur_player->room->area[1] == noloiter_area_a ||
            cur_player->room->area[1] == noloiter_area_b))) {
        if (cur_player->status.loiter == 3) {
          prfmsg(NOLOITER);
          send_or_discard_output(cur_player->chan);
          teleport_player_out(cur_player);
          cur_player->status.loiter = 0;
        } else {
          cur_player->status.loiter++;
        }
      } else if (cur_player->status.loiter != 0) {
        cur_player->status.loiter--;
      }

      /* count the active robots and the people */
      if (cur_player->status.gang && cur_player->goal_distance != 0) {
        bots++;
      } else if (cur_player->status.robot == 0) {
        humans++;
      }

      /* the protection of a new character runs down (+0x38 ticks) */
      if (cur_player->status.new_char) {
        if (--cur_player->protect_ticks == 0) {
          cur_player->status.new_char = 0;
        }
      }

      /* every seventh tick: one point of health is healed,
         up to +0x24 */
      if (tick_phase == 6) {
        cur_player->abilities.announced = 0;
        cur_player->hits += (cur_player->hits == cur_player->max_hits) ? 0 : 1;
      }

      /* proximity alarm: +0x6C is the number of the character
         watched, +0x6E the range in rooms */
      if (cur_player->warn_id != 0) {
        for (j = 0; j < slot_count; j++) {
          if (player_array[j].status.in_game &&
              player_array[j].char_id == cur_player->warn_id) {
            if ((k = room_distance(cur_player->room, player_array[j].room)) <=
                cur_player->warn_range) {
              prfmsg(WARNING, player_array[j].char_name, k);
              send_or_discard_output(cur_player->chan);
              break;
            }
          }
        }
      }
    }

    /* a robot in the room goal_room takes part in the talk round:
       one less line to wait for */
    if (talk_on != 0 && cur_player->status.robot &&
        cur_player->room->number == goal_room) {
      talk_lines--;
    }
  }

  /* the round is due: the robots in the room goal_room speak its lines
     in turn */
  if (talk_on != 0 && talk_lines <= 0) {
    talk_lines = numopt(talk_message++, 0, 32767);
    for (i = 0; i < slot_count; i++) {
      if (player_array[i].status.robot &&
          player_array[i].room->number == goal_room) {
        cur_player = &player_array[i];
        usrnum = i;
        strcpy(input, getmsg(talk_message++));
        run_input_command();
        if (--talk_lines == 0) {
          break;
        }
      }
    }
    if (talk_lines != 0) {
      talk_message += talk_lines;
    }
  }

  /* count the ticks: seven make a round, five rounds a shipment */
  if (++tick_phase == 7) {
    tick_phase = 0;
    if (++round_count == 5) {
      announce_shipment();
      talk_on = 1;
      round_count = 0;
    }
  }

  /* more people than robots: wake one more robot */
  if (humans > bots) {
    for (k = 0; k < slot_count; k++) {
      if (player_array[k].status.in_game && player_array[k].status.robot &&
          player_array[k].status.gang) {
        if (player_array[k].robot_state == -1 ||
            player_array[k].robot_state == 0) {
          player_array[k].robot_state = 7;
          break;
        }
      }
    }
  }

  /* nobody is on line: stop the robots, and start them when someone is */
  if (nobody_online != 0 && nliniu() != 0) {
    nobody_online = 0;
    for (k = 0; k < slot_count; k++) {
      if (player_array[k].robot_state == 0) {
        player_array[k].robot_state = -1;
      }
    }
  }
  if (nobody_online == 0 && nliniu() == 0) {
    nobody_online = 1;
    for (k = 0; k < slot_count; k++) {
      if (player_array[k].status.in_game && player_array[k].status.robot &&
          player_array[k].robot_state == -1) {
        player_array[k].robot_state = 0;
      }
    }
  }

  /* the timer slots: items that count down, in a room or in a pocket */
  for (i = 0; i < timer_slots_used; i++) {
    if (timer_slots[i].item == 0) {
      continue;
    }
    item = timer_slots[i].item;
    if (timer_slots[i].place < 1) {
      /* held by a player: minus the player's slot number */
      usrnum = -timer_slots[i].place;
      cur_player = &player_array[usrnum];
      rm = NULL;
    } else {
      /* lying in a room: the room number */
      rm = get_room_by_number(37, timer_slots[i].place);
      cur_player = NULL;
    }
    switch (item_record(item)->kind) {
      case -2:
        /* a spark */
        prf("***\rSpark!\r");
        if (rm != NULL) {
          send_to_room(rm);
          if (--rm->charges[place_of_item_in_list(rm->items, item)] == 0) {
            culprit_id = item_record(item)->maker_id;
            bomb_explodes_in_room(rm, item);
          }
        } else {
          send_to_room(cur_player->room);
          if (--cur_player
                    ->charges[place_of_item_in_list(cur_player->items, item)] ==
              0) {
            bomb_explodes_in_hand(cur_player, item);
          }
        }
        break;
      case -5:
        /* a jetpack: the fuel runs out */
        if (rm != NULL) {
          slot = &rm->items[place = place_of_item_in_list(rm->items, item)];
          count = &rm->charges[place];
        } else {
          slot = &cur_player->items[place = place_of_item_in_list(
                                        cur_player->items, item)];
          count = &cur_player->charges[place];
        }
        (*count)--;
        if (*count <= 0) {
          release_timed_item(*slot);
          *slot = 12;
          if (rm != NULL) {
            prfmsg(ROOMSPUT, floor_texts[rm->wall_style]);
            send_to_room(rm);
          } else {
            prfmsg(WHOSPUT, cur_player->char_name);
            send_to_room_except(cur_player);
            prfmsg(YOURSPUT);
            send_or_discard_output(cur_player->chan);
            if (player_would_fall(cur_player)) {
              player_falls(cur_player);
            }
          }
        }
        break;
      case -8:
        /* a smoke bomb on the floor */
        if (rm != NULL) {
          place = place_of_item_in_list(rm->items, item);
          if (item_record(item)->power == rm->charges[place]) {
            /* it explodes: smoke fills the area */
            found = 0;
            clear_told_marks();
            for (k = 0; k < 2; k++) {
              if (rm->area[k] != 0) {
                found++;
                if (area_has_effect(rm->area[k], 0) == 0) {
                  prfmsg(AREASMOK);
                  tell_players_by_room_tag(rm->area[k]);
                }
                add_area_effect(rm->area[k], 0);
                refresh_area_flags(rm->area[k]);
              }
            }
            if (found == 0 && (rm->flag_bits & 0x8000) == 0) {
              prfmsg(HERESMOK);
              send_to_room(rm);
              rm->flag_bits |= 0x8000;
            }
            rm->charges[place]--;
          } else if (rm->charges[place] == 0) {
            /* it burns out: the smoke thins out */
            found = 0;
            clear_told_marks();
            for (k = 0; k < 2; k++) {
              if (rm->area[k] != 0) {
                found++;
                remove_area_effect(rm->area[k], 0);
                if (area_has_effect(rm->area[k], 0) == 0) {
                  refresh_area_flags(rm->area[k]);
                  prfmsg(THINSMOK);
                  tell_players_by_room_tag(rm->area[k]);
                }
              }
            }
            clear_room_place(rm, place);
            if (found == 0) {
              for (k = 0; k < 6 && item_record(rm->items[k])->kind != -8; k++) {
              }
              if (k == 6) {
                prfmsg(THINSMOK);
                send_to_room(rm);
                rm->flag_bits &= 0x7FFF;
              }
            }
            release_timed_item(item);
            break;
          } else {
            rm->charges[place]--;
          }
        }
        break;
    }
  }
  rtkick(10, ten_second_game_tick);
}

/*
Puts a word pair in the first free timer slot (slot table timer_slots,
50 slots, at most timer_slots_used in use).  The first word (the key, an item
number) is what the slot is later found by; the second is what goes with it.
Returns 1, or 0 when all 50 slots are taken.
Original address: 3:102C.
*/
int add_timer_slot(              /* take a free timer slot               */
                   int item_no,  /*   the key (an item number)           */
                   int place_no) /*   the word stored with it            */
{
  int i;

  for (i = 0; i < timer_slots_used && timer_slots[i].item != 0; i++) {
  }
  if (i == 50) {
    return (0);
  }
  timer_slots[i].item = item_no;
  timer_slots[i].place = place_no;
  if (i == timer_slots_used) {
    timer_slots_used++;
  }
  return (1);
}

/*
Finds the timer slot whose key is item_no and replaces its second word with
place_no.  Returns 1, or 0 when there is no such slot.
Original address: 3:108D.
*/
int set_timer_slot_place(             /* change what a timer slot holds       */
                         int item_no, /*   the key of the slot                */
                         int place_no) /*   the new second word */
{
  int i;

  for (i = 0; i < timer_slots_used && timer_slots[i].item != item_no; i++) {
  }
  if (i == timer_slots_used) {
    return (0);
  }
  timer_slots[i].place = place_no;
  return (1);
}

/*
Frees the timer slot whose key is item_no (its key is set to 0).  Does
nothing when there is no such slot.
Original address: 3:10D6.
*/
STATIC int free_timer_slot(/* free a timer slot                    */
                           int item_no) /*   the key of the slot */
{
  int i;

  for (i = 0; i < timer_slots_used && timer_slots[i].item != item_no; i++) {
  }
  if (i == timer_slots_used) {
    return (0);
  }
  timer_slots[i].item = 0;
  return (1);
}

/*
Returns the second word of the timer slot whose key is item_no, or -999 when
there is no such slot.
Original address: 3:111D.
*/
int get_timer_slot_place(             /* read what a timer slot holds         */
                         int item_no) /*   the key of the slot                */
{
  int i;

  for (i = 0; i < timer_slots_used && timer_slots[i].item != item_no; i++) {
  }
  if (i == timer_slots_used) {
    return (-999);
  }
  return (timer_slots[i].place);
}

/*
Frees the timer slot of item item and then gives the item's own slot back
(free_item_slot).  Returns 1.
Original address: 3:1161.
*/
int release_timed_item(          /* drop an item and its timer slot      */
                       int item) /*   the item number                    */
{
  free_timer_slot(item);
  free_item_slot(item);
  return (1);
}

/*
Goes through the timer slots; for each slot in use with a positive second
word (a room number) it looks up that room, finds the slot's item among the
room's six places and empties that place.  Returns 1.
Original address: 3:1182.
*/
int clear_timed_room_items(void) /* clear the items of timed rooms       */
{
  int place;
  struct room* rm;
  int i;

  for (i = 0; i < timer_slots_used; i++) {
    if (timer_slots[i].item != 0 && timer_slots[i].place > 0) {
      rm = get_room_by_number(38, timer_slots[i].place);
      if ((place = place_of_item_in_list(rm->items, timer_slots[i].item)) !=
          -1) {
        rm->items[place] = 0;
      }
    }
  }
  return (1);
}

/*
Adds blast_power to the count of the timed event with the room room_no, the
exit exit_dir and the culprit cause; when there is none, appends one (at
most 100 events).
Returns 1.
Original address: 3:1223.
*/
int add_timed_event(                 /* add a timed event                    */
                    int room_no,     /*   the id of the event                */
                    int blast_power, /*   what to add to its count           */
                    int exit_dir,    /*   the kind of the event              */
                    int cause)       /*   its argument word                  */
{
  int i;

  for (i = 0; i < event_count; i++) {
    if (timed_events[i].room == room_no && timed_events[i].dir == exit_dir &&
        timed_events[i].cause_id == cause) {
      timed_events[i].power += blast_power;
      return (1);
    }
  }
  if (event_count < 100) {
    timed_events[event_count].room = room_no;
    timed_events[event_count].dir = exit_dir;
    timed_events[event_count].power = blast_power;
    timed_events[event_count].cause_id = cause;
    event_count++;
  }
  return (1);
}

/*
Runs the first timed event and removes it from the table: sets
event_running while it works (INFCOMB reads it), copies the event's
argument to culprit_id, hands the room (number 56 of kind 0x38) and the
event's count and kind to blast_through_exit, and shifts the rest of the table
down by one.  Returns 1.
Original address: 3:12CB.
*/
int run_first_timed_event(void) /* run the oldest timed event           */
{
  event_running = 1;
  if (event_count > 0) {
    culprit_id = timed_events->cause_id;
    blast_through_exit(get_room_by_number(56, timed_events->room),
                       timed_events->power, timed_events->dir);
    event_count--;
    movmem(timed_events + 1, timed_events, event_count * 6);
  }
  event_running = 0;
  return (1);
}

/*
Stores a delayed action (seven words) in the first free record of the
table delayed_actions (a record is free while its kind is 0) and returns its
index.  When all action_capacity records are in use, the table is replaced
by one that holds 10 more (zeroed, the old contents moved over) and the
action goes to the first new record.
Original address: 3:1351.
*/
int store_delayed_action(/* store a delayed action               */
                         int addon_no, /*   stored at +0x00 (add-on number) */
                         int act_kind, /*   stored at +0x02 (the kind) */
                         int owner_no, /*   stored at +0x04 */
                         int room_no, /*   stored at +0x06                    */
                         int cause,   /*   stored at +0x08                    */
                         int act_param, /*   stored at +0x0A */
                         int seconds) /*   stored at +0x0C (seconds)          */
{
  struct tact* old;
  int i;

  for (i = 0; i < action_capacity; i++) {
    if (delayed_actions[i].kind == 0) {
      delayed_actions[i].addon = addon_no;
      delayed_actions[i].kind = act_kind;
      delayed_actions[i].owner = owner_no;
      delayed_actions[i].room = room_no;
      delayed_actions[i].cause_id = cause;
      delayed_actions[i].param = act_param;
      delayed_actions[i].seconds_left = seconds;
      return (i);
    }
  }
  old = delayed_actions;
  delayed_actions = alcmem((action_capacity + 10) * 14);
  setmem(delayed_actions, (action_capacity + 10) * 14, 0);
  if (old != NULL) {
    movmem(old, delayed_actions, action_capacity * 14);
    galfree(old);
  }
  delayed_actions[action_capacity].addon = addon_no;
  delayed_actions[action_capacity].kind = act_kind;
  delayed_actions[action_capacity].owner = owner_no;
  delayed_actions[action_capacity].room = room_no;
  delayed_actions[action_capacity].cause_id = cause;
  delayed_actions[action_capacity].param = act_param;
  delayed_actions[action_capacity].seconds_left = seconds;
  action_capacity += 10;
  return (action_capacity - 10);
}

/*
Replaces the seven words of the delayed action number action_no (counting
from 0) with addon_no to seconds, if that record is in use.  Returns 1, or
0 for a number outside the table or a free record.  Nothing calls it.
Original address: 3:14C2.
*/
STATIC int
rewrite_delayed_action(               /* rewrite a delayed action (unused)    */
                       int action_no, /*   the number of the delayed action   */
                       int addon_no,  /*   stored at +0x00                    */
                       int act_kind,  /*   stored at +0x02                    */
                       int owner_no,  /*   stored at +0x04                    */
                       int room_no,   /*   stored at +0x06                    */
                       int cause,     /*   stored at +0x08                    */
                       int act_param, /*   stored at +0x0A                    */
                       int seconds)   /*   stored at +0x0C                    */
{
  if (action_no >= 0 && action_no < action_capacity &&
      delayed_actions[action_no].kind != 0) {
    delayed_actions[action_no].addon = addon_no;
    delayed_actions[action_no].kind = act_kind;
    delayed_actions[action_no].owner = owner_no;
    delayed_actions[action_no].room = room_no;
    delayed_actions[action_no].cause_id = cause;
    delayed_actions[action_no].param = act_param;
    delayed_actions[action_no].seconds_left = seconds;
    return (1);
  }
  return (0);
}

/*
Sets the owner (+4) and room (+6) words of the delayed action number
action_no to owner_no and room_no when that record is in use.  Returns 1,
or 0 for a number outside the table or a free record.
Original address: 3:1552.
*/
int set_delayed_action_owner(/* change a delayed action              */
                             int action_no, /*   the number of the delayed
                                               action   */
                             int owner_no,  /*   stored at +0x04  */
                             int room_no)   /*   stored at +0x06   */
{
  if (action_no >= 0 && action_no < action_capacity &&
      delayed_actions[action_no].kind != 0) {
    delayed_actions[action_no].owner = owner_no;
    delayed_actions[action_no].room = room_no;
    return (1);
  }
  return (0);
}

/*
Cancels the delayed action number action_no: clears its record and returns the
word at +0x0A (the fuel or turns it had left).  Returns 0 for a number
outside the table.
Original address: 3:15A5.
*/
int cancel_delayed_action(/* cancel a delayed action              */
                          int action_no) /*   the number of the delayed action
                                          */
{
  int left;

  if (action_no >= 0 && action_no < action_capacity) {
    left = delayed_actions[action_no].param;
    setmem(&delayed_actions[action_no], 14, 0);
    return (left);
  }
  return (0);
}

/*
The 2-second tick of the game, started by start_game_clocks and by itself.
Takes 2 seconds off the time left of every delayed action in use; one that
reaches 0 is copied out, its record is cleared, and it is run: through the
add-on hook when it belongs to an add-on module, else by run_delayed_action.
Then, when timed events are waiting (event_count is not 0), every
character in use (bit 0 of the flags at +0x2C) that is not one the game
plays itself (bit 1) is sent the injected message number 245 (btuinj).
Original address: 3:15EE.
*/
STATIC void two_second_tick(void) /* the 2-second tick                    */
{
  struct tact todo;
  int i;

  setmbk(msg_block);
  for (i = 0; i < action_capacity; i++) {
    if (delayed_actions[i].kind != 0 &&
        (delayed_actions[i].seconds_left -= 2) <= 0) {
      movmem(&delayed_actions[i], &todo, 14);
      setmem(&delayed_actions[i], 14, 0);
      if (todo.addon != 0) {
        call_addon_hook(todo.addon, &todo, i);
      } else {
        run_delayed_action(&todo, i);
      }
    }
  }
  if (event_count != 0) {
    /* wake up every human character: the +0x2C flags, bit 0 in use */
    for (i = 0; i < nterms; i++) {
      if (player_array[i].status.in_game && !player_array[i].status.robot) {
        btuinj(i, 245);
      }
    }
  }
  rtkick(2, two_second_tick);
}

/*
Runs one delayed action that has come due.  act is a copy of its record,
action_no its index in the table delayed_actions.  The kind (+0x02) decides:

   2, 3  a spark: the item is looked up, in the room (+0x06) or with the
         player (+0x04), by action_no, the number kept in its charges
         word (room +0x42, player +0x4F).  Kind 2 shows "Spark!" to the
         room and schedules kind 3 after 10 more seconds; kind 3 passes
         the result to INFCOMB (item_blows_up_in_room for a room,
         item_blows_up_in_hand for a player).
   4     a smoke-bomb timer of a room (thin_out_smoke).
   5     a jetpack's fuel: one turn is used up; when it is gone the jetpack
         is removed (the item number is set to the "jetpack" item's slot
         and the place word to 0), the room or the player gets the
         "sputters" message, and the player may fall.  Otherwise the
         action is scheduled again after 10 seconds.

Returns 1, or 0 when the room, the player or the item is not found.
Original address: 3:1718.
*/
STATIC int
run_delayed_action(                  /* run one delayed action               */
                   struct tact* act, /*   a copy of the record that fell due */
                   int action_no)    /*   its number in the table            */
{
  struct room* rm = NULL;
  int* cnt;
  int* itm;
  int k = 6;

  /* no character is chosen until the item's owner is found */
  cur_player = NULL;
  switch (act->kind) {
    case 2:
    case 3:
      /* find the item's place: in the room, else with the player */
      if (act->room != 0) {
        if ((rm = get_room_by_number(0, act->room)) == NULL) {
          return (0);
        }
        for (k = 0; k < 6; k++) {
          if (item_table[rm->items[k]].kind < 0 &&
              rm->charges[k] == action_no) {
            cnt = &rm->charges[k];
            break;
          }
        }
      } else if (act->owner != 0 && act->owner < slot_count &&
                 act->owner >= 0 && player_array[act->owner].status.in_game) {
        /* the player's slot number is the channel number */
        cur_player = &player_array[act->owner];
        usrnum = cur_player - player_array;
        rm = player_array[act->owner].room;
        for (k = 0; k < 6; k++) {
          if (item_table[cur_player->items[k]].kind < 0 &&
              cur_player->charges[k] == action_no) {
            cnt = &cur_player->charges[k];
            break;
          }
        }
      }
      if (k == 6) {
        /* the item is no longer there */
        return (0);
      }
      if (act->kind == 2) {
        /* first stage: tell the room, schedule the second */
        prf("***\rSpark!\r");
        send_to_room(rm);
        *cnt = store_delayed_action(0, 3, act->owner, act->room, act->cause_id,
                                    act->param, 10);
        break;
      } else if (act->kind == 3) {
        /* second stage: INFCOMB deals with the spark */
        culprit_id = act->cause_id;
        event_running = 1;
        if (act->room != 0) {
          item_blows_up_in_room(rm, k, act->param);
        } else if (act->owner != 0) {
          item_blows_up_in_hand(cur_player, k, act->param);
        }
        event_running = 0;
      }
      break;
    case 4:
      /* a room's smoke timer ran out */
      thin_out_smoke();
      break;
    case 5:
      /* a jetpack: find the item's place as above, with its item word */
      if (act->room != 0) {
        if ((rm = get_room_by_number(0, act->room)) == NULL) {
          return (0);
        }
        for (k = 0; k < 6; k++) {
          if (item_table[rm->items[k]].kind < 0 &&
              rm->charges[k] == action_no) {
            cnt = &rm->charges[k];
            itm = &rm->items[k];
            break;
          }
        }
      } else if (act->owner != 0) {
        if (!(act->owner < slot_count && act->owner >= 0 &&
              player_array[act->owner].status.in_game)) {
          return (0);
        }
        /* the player's slot number is the channel number */
        cur_player = &player_array[act->owner];
        usrnum = cur_player - player_array;
        rm = player_array[act->owner].room;
        for (k = 0; k < 6; k++) {
          if (item_table[cur_player->items[k]].kind < 0 &&
              cur_player->charges[k] == action_no) {
            cnt = &cur_player->charges[k];
            itm = &cur_player->items[k];
            break;
          }
        }
      }
      if (k == 6) {
        return (0);
      }
      if (--act->param == 0) {
        /* the fuel is gone: the jetpack item is replaced */
        *itm = item_number_of_name("jetpack");
        *cnt = 0;
        if (act->room != 0) {
          prfmsg(ROOMSPUT, "on the floor");
          send_to_room(rm);
        } else {
          /* the player is told, the others in the room too */
          prfmsg(WHOSPUT, cur_player->char_name);
          send_to_room_except(cur_player);
          prfmsg(YOURSPUT);
          send_or_discard_output(cur_player->chan);
          /* in the air with no fuel: the player may fall */
          if (player_would_fall(cur_player)) {
            player_falls(cur_player);
          }
        }
      } else {
        /* fuel left: use it up again in 10 seconds */
        *cnt = store_delayed_action(0, 5, act->owner, act->room, act->cause_id,
                                    act->param, 10);
      }
      break;
  }
  return (1);
}

/*
Adds seconds seconds to the smoke-bomb timers (kind 4) that belong to room
room_no: the timer of the room itself and the timers of its two room tags
(the words at +0x08 and +0x0A of the room record).  A timer that is missing
is created (kind 4, with seconds seconds).  Then the room is redrawn
(start_area_smoke).
Original address: 3:1CCA.
*/
void add_smoke_time(             /* add time to a room's smoke timers    */
                    int room_no, /*   the room number                    */
                    int seconds) /*   the seconds to add                 */
{
  int tag1;
  int tag2;
  struct room* rm;
  int found = 0;
  int i;

  /* bit 0 of found: the room's own timer, bits 1 and 2: its tags' */
  rm = get_room_by_number(0, room_no);
  if (rm == NULL) {
    return;
  }
  /* a room without a tag needs no timer for it */
  if ((tag1 = rm->area[0]) == 0) {
    found |= 2;
  }
  if ((tag2 = rm->area[1]) == 0) {
    found |= 4;
  }
  /* lengthen every smoke timer that is already there */
  for (i = 0; i < action_capacity; i++) {
    if (delayed_actions[i].kind == 4) {
      if (delayed_actions[i].room == room_no) {
        delayed_actions[i].seconds_left += seconds;
        found |= 1;
      } else if (delayed_actions[i].room == 0 && tag1 != 0 &&
                 delayed_actions[i].owner == tag1) {
        delayed_actions[i].seconds_left += seconds;
        found |= 2;
      } else if (delayed_actions[i].room == 0 && tag2 != 0 &&
                 delayed_actions[i].owner == tag2) {
        delayed_actions[i].seconds_left += seconds;
        found |= 4;
      }
    }
    if (found == 7) {
      break;
    }
  }
  if (found < 7) {
    /* start the timers that were missing */
    if ((found & 1) == 0) {
      store_delayed_action(0, 4, 0, room_no, 0, 0, seconds);
    }
    if ((found & 2) == 0) {
      store_delayed_action(0, 4, tag1, 0, 0, 0, seconds);
    }
    if ((found & 4) == 0) {
      store_delayed_action(0, 4, tag2, 0, 0, 0, seconds);
    }
  }
  /* show the room again */
  start_area_smoke(rm);
}

/*
Tells whether a smoke-bomb timer (kind 4) is running for room rm:
one for the room's own number, or one for either of its two room tags
(+0x08, +0x0A).  Returns 1 or 0.
Original address: 3:1E2C.
*/
int room_has_smoke_timer(/* is there a smoke timer here?         */
                         struct room* rm) /*   the room */
{
  int i;

  for (i = 0; i < action_capacity; i++) {
    if (delayed_actions[i].kind == 4) {
      if (delayed_actions[i].room == rm->number) {
        return (1);
      }
      if (delayed_actions[i].room == 0 &&
          (delayed_actions[i].owner == rm->area[0] ||
           delayed_actions[i].owner == rm->area[1])) {
        return (1);
      }
    }
  }
  return (0);
}

/*
Returns the delayed action number action_no (a pointer to its record), or NULL
for a number outside the table or a free record.
Original address: 3:1EA0.
*/
struct tact*
get_delayed_action(               /* find a delayed action                */
                   int action_no) /*   the number of the delayed action   */
{
  if (action_no >= 0 && action_no < action_capacity &&
      delayed_actions[action_no].kind != 0) {
    return (&delayed_actions[action_no]);
  }
  return (NULL);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 3:1EDC.
*/
void EXPORT endinftime(void) /* marker: end of this object           */
{}
