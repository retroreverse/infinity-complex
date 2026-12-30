/***************************************************************************
 *                                                                         *
 *   INFITEM.C                                                             *
 *                                                                         *
 *   The items of the game: the item table (40-byte records, the first 25  *
 *   are the fixed ones, the rest are copies made while the game runs),    *
 *   the places where items are carried (the six slots of a player's       *
 *   list) and lie (the six places of a room), and the commands that       *
 *   move them: ready a carried item, get (take, grab) an item from the    *
 *   room and drop one or all.                                             *
 *                                                                         *
 **************************************************************************/

#define INFITEM_OWNER /* this file defines its shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

struct item* item_table = NULL; /* 0000 the item table                  */

static int copies_end = 25; /* 0004 one past the last copy in use   */
                            /*   (the copies start at slot 25)      */

/* uninitialised, declared highest first                                    */
int item_capacity; /* 001C size of the table in items      */
int item_count;    /* 001A number of items in the table    */

/*
Turns an item number into its record in the item table.
Original address: 6:0000.
*/
struct item* item_record(int n) /* the record of item n                 */
{
  return (item_table + n);
}

/*
Finds the first empty place (a 0 in the item list) of a room.
Returns its number from 0 to 5, or -1 when all six places hold an item.
Original address: 6:001D.
*/
int first_free_room_place(/* first empty item place of a room     */
                          struct room* rm) /*   the room */
{
  int i;

  for (i = 0; rm->items[i] != 0 && i < 6; i++) {
  }
  return ((i == 6) ? -1 : i);
}

/*
Puts item n into the first empty place of the current player's room
(+0x32 of the player) and records the byte charge_word beside it (the word at
+0x42 of the room).  Returns the place, or -1 when the room is full.
Original address: 6:004F.
*/
int put_item_in_room(       /* put an item down in the room         */
                     int n, /*   the item number                    */
                     unsigned char
                         charge_word) /*   the byte that goes with it         */
{
  int i;

  if ((i = first_free_room_place(cur_player->room)) < 0) {
    return (-1);
  }
  cur_player->room->items[i] = n;
  cur_player->room->charges[i] = charge_word;
  return (i);
}

/*
Decides between item n and the item that follows it in the table: with
a chance of the item's break_chance percent the next item number is
returned, otherwise n itself.
Original address: 6:00B9.
*/
int item_number_by_chance(int n) /* item n, or the next one on a chance  */
{
  if (rand() % 100 < item_record(n)->break_chance) {
    return (n + 1);
  }
  return (n);
}

/*
An item goes off in a player's hand.  The player and the others in the
room are told (MACGOOF, MACGOOFD) what it was, named by its label when
the item is of kind 1 or 4 and otherwise as "arms and legs", the player
is hurt by his attack strength, and an item of those kinds is taken out
of the slot.
Original address: 6:00F1.
*/
void item_explodes(                   /* a player's item slot is dropped      */
                   struct player* pl, /*   the player                         */
                   int slot)          /*   the slot of the list at +0x43      */
{
  char* what = "arms and legs"; /* what is named when no item is meant  */
  struct item* it;              /* the item in the slot                 */
  int held;                     /* nonzero when it is of kind 1 or 4    */

  it = item_record(pl->items[slot]);
  held = (it->kind == 1 || it->kind == 4);
  prfmsg(MACGOOF, held ? it->label : what);
  send_or_discard_output(pl->chan);
  prfmsg(MACGOOFD, pl, held ? it->label : what);
  send_to_room_except(pl);
  culprit_id = pl->char_id;
  hurt_player(pl, pl->attacks);
  if (held) {
    clear_item_slot(pl, slot);
  }
}

/*
Empties one slot of a player's list of carried items.
Original address: 6:01DD.
*/
void clear_item_slot(/* empty a slot of a player's list      */
                     struct player* pl, /*   the player */
                     int slot) /*   the slot                           */
{
  pl->items[slot] = 0;
}

/*
The ready command: makes a carried item the one in hand (slot 0), or
the item named by number on the command line.
Original address: 6:01F9.
*/
void ready_command(void) /* ready command                        */
{
  int i;              /* the slot of the item                 */
  unsigned char save; /* the byte of slot i                   */

  /* "ready" alone: the item already readied (the player's +0x39, the   */
  /* item number) must be in the list; "ready n" picks slot n          */
  if (margc == 1) {
    if (cur_player->ready_item == 0) {
      prfmsg(NOREADY);
      send_or_discard_output(cur_player->chan);
      return;
    }
    for (i = 0; i < 6 && cur_player->items[i] != cur_player->ready_item; i++) {
    }
    if (i == 6) {
      prfmsg(DONTHAVE);
      send_or_discard_output(cur_player->chan);
      return;
    }
  } else {
    i = place_from_command_line(1);
    cur_player->ready_item = cur_player->items[i];
  }
  /* swap slot i with slot 0, the hand: each slot is an item number   */
  /* (+0x43) and a word (+0x4F) that goes with it                      */
  save = cur_player->charges[i];
  cur_player->items[i] = cur_player->items[0];
  cur_player->charges[i] = cur_player->charges[0];
  cur_player->items[0] = cur_player->ready_item;
  cur_player->charges[0] = save;
  /* tell the player, then the others in the room (the pronoun is     */
  /* picked by the account kind, +0x2C bits 3 and 4)                   */
  prfmsg(REDTOGO, item_record(cur_player->ready_item)->label);
  send_or_discard_output(cur_player->chan);
  if (room_is_visible(cur_player->room)) {
    prfmsg(REDTOGOD, cur_player, pronoun_words[cur_player->status.sex],
           item_record(cur_player->ready_item)->label);
    send_to_room_except(cur_player);
  }
}

/*
Tells the player to give a place number instead of a word (SILLY).
Original address: 6:03F2.
*/
STATIC void tell_use_item_number(void) /* tell the player to be sensible */
{
  prfmsg(SILLY);
  send_or_discard_output(cur_player->chan);
}

/*
The get command (also take and grab): moves an item of the room into
the player's first empty hand slot.
Original address: 6:0418.
*/
void get_command(void) /* get, take and grab command           */
{
  int place;       /* the place in the room's list         */
  int slot;        /* the first empty slot of the player   */
  struct item* it; /* the item taken                       */

  /* a word instead of a place number is not understood               */
  if (margc > 1 && isalpha(*margv[1])) {
    tell_use_item_number();
    return;
  }
  if (margc == 1) {
    place = 0;
  } else {
    place = place_from_command_line(1);
  }
  /* find an empty slot in the player's list of carried items         */
  for (slot = 0; cur_player->items[slot] != 0 && slot < 6; slot++) {
  }
  if (slot == 6) {
    prfmsg(HANDFULL);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->room->items[place] == 0) {
    prfmsg(NUTHIN);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (item_cannot_be_taken(cur_player->room->items[place])) {
    prfmsg(NOTAKE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* the item in hand (slot 0) moves to the empty slot and the item   */
  /* taken from the room goes into the hand                            */
  it = item_record(cur_player->room->items[place]);
  cur_player->items[slot] = cur_player->items[0];
  cur_player->charges[slot] = cur_player->charges[0];
  cur_player->items[0] = cur_player->room->items[place];
  cur_player->charges[0] = cur_player->room->charges[place];
  clear_room_place(cur_player->room, place);
  prfmsg(GOT, it->label);
  send_or_discard_output(cur_player->chan);
  if (room_is_visible(cur_player->room)) {
    prfmsg(GOTD, cur_player, add_article_to_name(it->label));
    send_to_room_except(cur_player);
  }
  /* an item of a negative kind (not -11) is bound to the time list   */
  /* with this user's number                                           */
  if (it->kind < 0 && it->kind != -11) {
    set_timer_slot_place(it->number, -usrnum);
    if (set_delayed_action_owner(cur_player->charges[place], usrnum, 0) == 0) {
      cur_player->items[place] = 10;
    }
  }
  if (cur_player->ready_item == 0) {
    cur_player->ready_item = it->number;
  }
}

/*
The drop command: drops the item in the slot named on the command line
(slot 0 when none), or every item that can be dropped when the word
is "all".
Original address: 6:06EE.
*/
void drop_command(void) /* drop command                         */
{
  int i;           /* slot of the player's list            */
  int n;           /* number of items dropped so far       */
  int k;           /* place in the room                    */
  int cnt;         /* number of items that can be dropped  */
  struct item* it; /* the item being dropped               */

  /* the player's key number is kept in culprit_id for the others  */
  cnt = 0;
  n = 0;
  culprit_id = cur_player->char_id;
  if (margc == 1) {
    i = 0;
  } else if (sameto(margv[1], "all")) {
    /* count what can be dropped (cnt: a carried item without     */
    /* bit 5 of its flag byte, +0x1C) and the free places in the   */
    /* room (n)                                                    */
    for (i = 0; i < 6; i++) {
      if (cur_player->items[i] != 0 &&
          item_table[cur_player->items[i]].props.no_drop == 0) {
        cnt++;
      }
      if (cur_player->room->items[i] == 0) {
        n++;
      }
    }
    if (n == 0) {
      prfmsg(NOSLOT);
    } else if (cnt == 0) {
      prfmsg(NODROP);
    } else {
      if (cnt > n) {
        cnt = n;
      }
      /* drop them one by one and list them as a sentence: "a,   */
      /* b, and c"                                              */
      n = 0;
      prf("OK, you dropped ");
      for (i = 0; i < 6; i++) {
        if (cur_player->items[i] != 0) {
          it = &item_table[cur_player->items[i]];
          if (it->props.no_drop == 0) {
            k = put_item_in_room(cur_player->items[i], cur_player->charges[i]);
            if (it->kind < 0 && it->kind != -11) {
              set_timer_slot_place(it->number, cur_player->room->number);
              if (set_delayed_action_owner(cur_player->room->charges[k], 0,
                                           cur_player->room->number) == 0) {
                cur_player->room->items[k] = 10;
              }
            }
            clear_item_slot(cur_player, i);
            prf("the %s", it);
            n++;
            if (n == cnt) {
              prf(".\r");
              break;
            }
            if (cnt - 1 == n) {
              if (cnt == 2) {
                prf(" and ");
              } else {
                prf(", and ");
              }
            } else {
              prf(", ");
            }
          }
        }
      }
    }
    send_or_discard_output(cur_player->chan);
    return;
  } else {
    i = place_from_command_line(1);
  }
  /* drop the one item of slot i */
  if (cur_player->items[i] == 0) {
    prfmsg(NUTHIN);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->items[i] == 6) {
    int tab[7] = {2, 4, 5, 6, 19, 22, 23}; /* the items a 6 turns into     */

    cur_player->items[i] = tab[rand() % 7];
  }
  it = item_record(cur_player->items[i]);
  /* put it into the room (k is the place), or say the room is full   */
  if ((k = put_item_in_room(cur_player->items[i], cur_player->charges[i])) !=
      -1) {
    prfmsg(DROP, it);
    send_or_discard_output(cur_player->chan);
    if (room_is_visible(cur_player->room)) {
      prfmsg(DROPD, cur_player, pronoun_words[cur_player->status.sex], it);
      send_to_room_except(cur_player);
    }
    if (it->kind < 0 && it->kind != -11) {
      set_timer_slot_place(it->number, cur_player->room->number);
      if (set_delayed_action_owner(cur_player->room->charges[k], 0,
                                   cur_player->room->number) == 0) {
        cur_player->room->items[k] = 10;
      }
    }
    clear_item_slot(cur_player, i);
  } else {
    prfmsg(NOSLOT, it);
    send_or_discard_output(cur_player->chan);
  }
  /* a room with no floor (the low three bits of +0x34 are 0): the    */
  /* item falls and so may the player                                  */
  if (cur_player->room->exits[5].strength == 0) {
    item_falls(cur_player->room, k);
    if (player_would_fall(cur_player)) {
      player_falls(cur_player);
    }
  }
}

/*
Finds the place of an item, given by name, in a list of six item
numbers.  Returns -1 when the name is not an item or the list does not
hold it.
Original address: 6:0C26.
*/
int place_of_named_item(            /* place of a named item in a list      */
                        int* list,  /*   six item numbers                   */
                        char* name) /*   the item's name                    */
{
  int n; /* the item number of the name          */

  if ((n = item_number_of_name(name)) == 0) {
    return (-1);
  }
  return (place_of_item_in_list(list, n));
}

/*
Finds the place of an item number in a list of six item numbers.
Returns -1 when the list does not hold it.
Original address: 6:0C5E.
*/
int place_of_item_in_list(           /* place of an item in a list           */
                          int* list, /*   six item numbers                   */
                          int item)  /*   the item number                    */
{
  int i;

  for (i = 0; i < 6 && list[i] != item; i++) {
  }
  return ((i < 6) ? i : -1);
}

/*
Empties one place of a room's list of items.
Original address: 6:0C91.
*/
void clear_room_place(/* empty a place of a room              */
                      struct room* rm, /*   the room */
                      int place) /*   the place, 0 to 5                  */
{
  rm->items[place] = 0;
}

/*
Reads a place number from word arg of the command line.  A number
outside 0 to 5 gives place 0.
Original address: 6:0CAD.
*/
int place_from_command_line(int arg) /* a place number typed by the player   */
{
  int n;

  n = (int)atol(margv[arg]);
  if (n < 0 || n >= 6) {
    return (0);
  }
  return (n);
}

/*
Makes a copy of item n in the first free slot of the table from 25 up,
so that a copy can change (a charge, a timer) without changing the item
it came from.  Returns the new record.  When the table has no free slot
the player is told (NOSPACE) and the record of item 0 is returned.
Original address: 6:0CE7.
*/
struct item* copy_item_to_free_slot(int n) /* a copy of item n in a free slot */
{
  int i;

  for (i = 25; i < copies_end && item_table[i].number != 0; i++) {
  }
  if (i == 100) {
    prfmsg(NOSPACE);
    send_or_discard_output(cur_player->chan);
    return (item_table);
  }
  movmem(&item_table[n], &item_table[i], sizeof(struct item));
  item_table[i].number = i;
  if (i == copies_end) {
    copies_end++;
  }
  return (&item_table[i]);
}

/*
Frees a copy made by copy_item_to_free_slot, by clearing its number.
Original address: 6:0D91.
*/
void free_item_slot(int n) /* free the copy in slot n              */
{
  item_table[n].number = 0;
}

/*
Makes the item table the first time it is needed: room for 20 records,
of which record 0 is "nothing", then reads the item records from their
file.
Original address: 6:0DAF.
*/
void create_item_table(void) /* make the item table, once            */
{
  if (item_table == NULL) {
    item_table = (struct item*)alcmem(800);
    setmem(item_table, 800, 0);
    item_capacity = 20;
    strcpy(item_table->label, "nothing");
    item_count = 1;
    load_item_records();
  }
}

/*
Makes the item table 20 records bigger: a new table is allocated,
the old records are copied over and the old table is freed.
Original address: 6:0E0A.
*/
void grow_item_table(void) /* make the item table 20 items bigger  */
{
  struct item* old; /* the table until it is copied         */

  old = item_table;
  item_table = (struct item*)alcmem((item_capacity + 20) * 40);
  setmem(item_table, (item_capacity + 20) * 40, 0);
  movmem(old, item_table, item_capacity * 40);
  galfree(old);
  item_capacity += 20;
}

/*
Gives the number of an item record: the number of an equal record in the
table, or, when there is none, of the new one that it is added as (the
table grows when it is full, and the record is stored in the item file).
Original address: 6:0E87.
*/
int find_or_add_item(struct item* rec) /* number of an item record, adding it */
{
  int i;
  int j; /* the number of the new item           */

  for (i = 0; i < item_count; i++) {
    rec->number = i;
    if (memcmp(rec, &item_table[i], 40) == 0) {
      return (i);
    }
  }
  item_count++;
  if (item_count > item_capacity) {
    grow_item_table();
  }
  movmem(rec, &item_table[item_count - 1], 40);
  rec->number = j = item_count - 1;
  insert_item_record(j, rec);
  return (item_count - 1);
}

/*
Tells whether item n is of a kind that cannot be picked up or moved:
the kinds -8 and -11.  Returns 1 for those kinds, otherwise 0.
Original address: 6:0F2A.
*/
int item_cannot_be_taken(int n) /* is item n of a kind that can't move  */
{
  int kinds[3] = {2, -8, -11}; /* count, then the kinds                */
  int kind;                    /* the kind of item n                   */
  int i;

  kind = item_record(n)->kind;
  for (i = 1; i <= kinds[0]; i++) {
    if (kinds[i] == kind) {
      return (1);
    }
  }
  return (0);
}

/*
Finds the number of the item with a given label.  Returns 0, the number
of "nothing", when no item has it.
Original address: 6:0F7E.
*/
int item_number_of_name(char* name) /* item number of a name, 0 if none     */
{
  int i;

  for (i = 0; i < item_count; i++) {
    if (sameas(item_table[i].label, name)) {
      return (i);
    }
  }
  return (0);
}
