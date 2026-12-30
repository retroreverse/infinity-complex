/***************************************************************************
 *                                                                         *
 *   INFUTL.C                                                              *
 *                                                                         *
 *   Utility routines of the game: the commands that show what a player    *
 *   carries (inv, inventory), open a door (open) and close a door         *
 *   (close), the routine that turns a typed word into a direction         *
 *   number, and small tests of a room and of the exits of a room.         *
 *   The object has no variables of its own.                               *
 *                                                                         *
 *   The two markers startinfutl and endinfutl open and close the code     *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
The close-a-door routine is called by the close command before it is
defined.
*/
STATIC int close_door(int dir);

/*
Marker that opens the code of this object; it does nothing.
Original address: 7:0000.
*/
void EXPORT startinfutl(void) /* marker: start of this object         */
{}

/*
Tells what keeps a player from seeing in a room, from the room's flag
word at +0x18: 1 when bit 0 is set (the room is dark: the caller prints
"It's too dark to see anything."), otherwise 2 when bit 15 is set (smoke:
"It's too smoky to see anything."), otherwise 0.
Original address: 7:0008.
*/
int room_view_blocker(/* what blocks the view in the room?    */
                      struct room* rm) /*   the room */
{
  int flags;

  flags = rm->flag_bits;
  if (flags & 1) {
    return (1);
  }
  if (flags & 0x8000) {
    return (2);
  }
  return (0);
}

/*
Tells whether the door in exit dir of room rm is open: bit 9 of the exit
word is set.
Original address: 7:0033.
*/
int door_is_open(                 /* is the door in this exit open?       */
                 struct room* rm, /*   the room                           */
                 int dir)         /*   direction 0-5                      */
{
  if (rm->exits[dir].is_open == 1) {
    return (1);
  }
  return (0);
}

/*
Tells whether exit dir of room rm holds a door that is shut: the 2-bit
field at bit 5 of the exit word is 1 (a door) and bit 9 (open) is clear.
Original address: 7:005E.
*/
int door_is_shut(                 /* is the door in this exit shut?       */
                 struct room* rm, /*   the room                           */
                 int dir)         /*   direction 0-5                      */
{
  if (rm->exits[dir].opening == 1 && rm->exits[dir].is_open == 0) {
    return (1);
  }
  return (0);
}

/*
Turns the word the player typed into a direction number: 0 north, 1
south, 2 east, 3 west, 4 up, 5 down.  The word is margv[i].  Each
direction is known by its one-letter or short text and by its full name
(dir_names); for up and down any beginning of the full name will do
(sameto).  Returns -1 when the word is no direction.
Original address: 7:00A2.
*/
int direction_from_word(       /* what direction is the typed word?    */
                        int i) /*   index of the word in margv         */
{
  if (sameas(margv[i], "n") || sameas(margv[i], dir_names[0])) {
    return (0);
  }
  if (sameas(margv[i], "s") || sameas(margv[i], dir_names[1])) {
    return (1);
  }
  if (sameas(margv[i], "e") || sameas(margv[i], dir_names[2])) {
    return (2);
  }
  if (sameas(margv[i], "w") || sameas(margv[i], dir_names[3])) {
    return (3);
  }
  if (sameas(margv[i], "u") || sameas(margv[i], "up") ||
      sameto(margv[i], dir_names[4])) {
    return (4);
  }
  if (sameas(margv[i], "d") || sameas(margv[i], "down") ||
      sameto(margv[i], dir_names[5])) {
    return (5);
  }
  return (-1);
}

/*
The command inv (and inventory): lists the six places the current player
carries items in (+0x43), each with its place number and the item's name,
and sends the text out.
Original address: 7:0312.
*/
void inventory_command(void) /* command: inv, inventory              */
{
  int i;

  prf("You are carrying:\r");
  for (i = 0; i < 6; i++) {
    prf("%d: %s  ", i, item_record(cur_player->items[i])->label);
  }
  prf("\r");
  send_or_discard_output(cur_player->chan);
}

/*
The list of the inv command without its heading, for player p: each of
the six places with its number and the item's name, then a line end.  The
text is put in the output buffer but not sent.
Original address: 7:037A.
*/
void list_player_items(/* list what a player carries           */
                       struct player* p) /*   the player */
{
  int i;

  for (i = 0; i < 6; i++) {
    prf("%d: %s  ", i, item_record(p->items[i])->label);
  }
  prf("\r");
}

/*
Opens the door in exit dir of the room the current player stands in.  It
cannot be done when the door is open already, locked (bit 10 of the exit
word) or stuck (bit 4); the player is told.  Otherwise bit 9 (open) is set
in this room's exit word and in the exit word of the room on the other
side (the opposite direction), the player is told, and the players in
either room who can see a door are told that it opened.  Returns 1 when the
door was opened, 0 when not.
Original address: 7:03BE.
*/
STATIC int open_door(         /* open the door in an exit             */
                     int dir) /*   direction 0-5                      */
{
  struct room* other;

  /* the player's room is +0x32 of the player record, the channel +0x3B */
  if (door_is_open(cur_player->room, dir)) {
    prf("The door is already open.\r");
  } else if (cur_player->room->exits[dir].locked) {
    prfmsg(DOORLOCK); /* bit 10: locked                */
  } else if (cur_player->room->exits[dir].stuck) {
    prfmsg(ITSTUCK); /* bit 4: stuck                  */
  } else {
    /* open the door on this side, then the room beyond (the
       number of the room reached is at +0x1E + 2 * dir) on its
       side, which faces the opposite way */
    cur_player->room->exits[dir].is_open = 1;
    other = get_room_by_number(14, cur_player->room->link[dir]);
    other->exits[opposite_dir[dir]].is_open = 1;
    prf("OK, the door is now open.\r");
    send_or_discard_output(cur_player->chan);
    /* tell the others in this room and the room beyond */
    if (room_is_visible(cur_player->room)) {
      prf("%s has just opened the %s door!\r", cur_player, dir_names[dir]);
      send_to_room_except(cur_player);
    }
    if (room_is_visible(other)) {
      prf("The %s door just opened!\r", dir_names[opposite_dir[dir]]);
      send_to_room(other);
    }
    return (1);
  }
  /* nothing was opened: send what the player has been told */
  send_or_discard_output(cur_player->chan);
  hear_noises_next_door(dir);
  return (0);
}

/*
The command open.  The word after it is the direction (direction_from_word with
margv[1]); the player is told when it is no direction.  An exit that holds
a door (the 2-bit field at bit 5 of the exit word is 1) is opened by
open_door; for any other exit the player is told there is no door
(WHATDOOR).
Original address: 7:059F.
*/
void open_command(void) /* command: open                        */
{
  int dir;

  dir = direction_from_word(1);
  if (dir < 0) {
    tell_problems_message(cur_player->chan);
  } else if (cur_player->room->exits[dir].opening == 1) {
    open_door(dir);
  } else {
    prfmsg(WHATDOOR);
    send_or_discard_output(cur_player->chan);
  }
}

/*
The command close, the mirror of the command open: it reads the
direction, and closes the door with close_door.
Original address: 7:0611.
*/
void close_command(void) /* command: close                       */
{
  int dir;

  dir = direction_from_word(1);
  if (dir < 0) {
    tell_problems_message(cur_player->chan);
  } else if (cur_player->room->exits[dir].opening == 1) {
    close_door(dir);
  } else {
    prfmsg(WHATDOOR);
    send_or_discard_output(cur_player->chan);
  }
}

/*
Closes the door in exit dir of the room the current player stands in.  It
cannot be done when the door is shut already (ALRDCLOS) or stuck (bit 4).
Otherwise bit 9 (open) is cleared in this room's exit word, the player and
the room are told, and when the exit leads to another room the same bit is
cleared in the exit word on the other side and that room is told.
Returns 1 when the door was closed, 0 when not.
Original address: 7:0684.
*/
STATIC int close_door(         /* close the door in an exit            */
                      int dir) /*   direction 0-5                      */
{
  struct room* other;

  if (door_is_shut(cur_player->room, dir)) {
    prfmsg(ALRDCLOS);
  } else if (cur_player->room->exits[dir].stuck) {
    prfmsg(ITSTUCK); /* bit 4: stuck                  */
  } else {
    /* close the door on this side and tell the room */
    cur_player->room->exits[dir].is_open = 0;
    if (room_is_visible(cur_player->room)) {
      prf("%s has just closed the %s door.\r", cur_player, dir_names[dir]);
      send_to_room_except(cur_player);
    }
    prf("OK, the door is now closed.\r");
    send_or_discard_output(cur_player->chan);
    /* close the other side too when the exit leads to a room */
    if (cur_player->room->link[dir] != 0) {
      other = get_room_by_number(15, cur_player->room->link[dir]);
      other->exits[opposite_dir[dir]].is_open = 0;
      if (room_is_visible(other)) {
        prf("The %s door just closed!\r", dir_names[opposite_dir[dir]]);
        send_to_room(other);
      }
    }
    return (1);
  }
  /* nothing was closed: send what the player has been told */
  send_or_discard_output(cur_player->chan);
  hear_noises_next_door(dir);
  return (0);
}

/*
Turns the end of the typed words into text again: every word of the
command line from index first to the second but last gets a blank in
place of its first character (that character is the zero that ended the
word).  The caller then has the rest of the line as one string.
Original address: 7:0852.
*/
void restore_word_breaks(           /* blank the zeros that end words       */
                         int first) /*   index of the first word to mend    */
{
  for (; first < margc - 1; first++) {
    *margn[first] = ' ';
  }
}

/*
Tells whether player p stands in the same room as the current player.
Original address: 7:0885.
*/
int player_in_my_room(/* is player p in my room?              */
                      struct player* p) /*   the player */
{
  if (p->room == cur_player->room) {
    return (1);
  }
  return (0);
}

/*
Finds a player by the name that was typed.  The name must first equal the
beginning of no player's name exactly (sameas, case ignored); when none
equals it, a player whose name begins with it will do (sameto).  Returns
the player, or NULL when nobody is found.
Original address: 7:08B9.
*/
struct player* find_player_by_name(/* find a player by a typed name        */
                                   char* name) /*   the name as typed */
{
  int i;

  for (i = 0; i < slot_count && !sameas(name, player_array[i].char_name); i++) {
  }
  if (slot_count == i) {
    for (i = 0; i < slot_count && !sameto(name, player_array[i].char_name);
         i++) {
    }
    if (slot_count == i) {
      return (NULL);
    }
  }
  return (&player_array[i]);
}

/*
Tells whether two rooms share a number in the pair of words at +0x08: the
same room counts, and so does any non-zero word that one room has in
either place and the other room has in either place.
Original address: 7:0973.
*/
int rooms_share_number(/* do two rooms share a number?         */
                       struct room* a, /*   the first room */
                       struct room* b) /*   the second room */
{
  int i;
  int j;

  if (a == b) {
    return (1);
  }
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      if (!(a->area[i] - b->area[j]) && a->area[i] != 0) {
        return (1);
      }
    }
  }
  return (0);
}

/*
Tells whether people in a room can be seen from outside: 1 when neither
bit 0 (dark) nor bit 15 (smoke) of the room's flag word at +0x18 is set.
Original address: 7:09D4.
*/
int room_is_visible(                 /* is the room clear of dark and smoke? */
                    struct room* rm) /*   the room                           */
{
  if (rm->flag_bits & 0x8001) {
    return (0);
  }
  return (1);
}

/*
Takes player p out of the list of players of the room he stands in (the
list starts at the room's +0x14 and is linked through the players' +0x28),
after telling the others in the room "<name> has just <what>!" when they
can be seen.  The check first makes sure that the list head points into
the player array; if not the module stops with "BAD ROOMHEADER!".
Original address: 7:09F2.
*/
void remove_player_from_room(/* take a player out of his room's list */
                             struct player* p, /*   the player */
                             char* what) /*   what he did: left, fell ... */
{
  struct player** link;

  if (!(slot_count > p->room->first_player - player_array &&
        p->room->first_player - player_array >= 0)) {
    catastro("BAD ROOMHEADER!\n");
  }
  if (room_is_visible(p->room)) {
    prf("%s has just %s!\r", p, what);
    send_to_room_except(p);
  }
  /* walk the list to the link that points at p and mend it */
  for (link = &p->room->first_player; *link != p;
       link = &(*link)->next_in_room) {
  }
  *link = p->next_in_room;
}

/*
Puts player p into room rm: he becomes the head of the room's list of
players (the room's +0x14, linked through the players' +0x28), the room
is his new room (+0x32), and the others in the room are told "<name> has
just <what>!" when they can be seen.  Then the room is looked into: a
player for whom player_would_fall says so falls (player_falls), and a room of
kind 0x1A, 0x1B or 0x1C (the room's +0x13) that does not belong to the
player (the room's +0x4E must equal the player's +0x1E or +0x5F, or the
player's flag bit 12 must be set for kind 0x1C) shows PRIVATE and throws
him out again at once (teleport_player_out).  Last, while an item called "mine"
lies in the room (place_of_named_item) and player_holds_glue says no, the
player's number is stored in culprit_id and mine_explodes_in_room is
called for the room (the mine goes off, as far as the code shows).
Original address: 7:0B01.
*/
void put_player_in_room(/* put a player into a room             */
                        struct player* p, /*   the player */
                        struct room* rm,  /*   the room he enters  */
                        char* what) /*   what he did: arrived, fell ...     */
{
  p->next_in_room = rm->first_player;
  rm->first_player = p;
  p->room = rm;
  if (room_is_visible(rm)) {
    prf("%s has just %s!\r", p, what);
    send_to_room_except(p);
  }
  if (player_would_fall(p)) {
    player_falls(p);
  }
  describe_room_to_player(p->room);
  send_or_discard_output(p->chan);
  if (p->room->number == shipment_room) {
    parts_shipment_made();
  }
  /* a room of kind 0x1A, 0x1B or 0x1C that the player may not enter */
  if ((rm->kind == 0x1A || rm->kind == 0x1B || rm->kind == 0x1C) &&
      ((rm->kind == 0x1C && !p->status.gang) ||
       (rm->kind == 0x1A && p->char_id != rm->owner) ||
       (rm->kind == 0x1B && p->team != rm->owner))) {
    prfmsg(PRIVATE);
    send_or_discard_output(p->chan);
    teleport_player_out(p);
  }
  while (place_of_named_item(p->room->items, "mine") >= 0 &&
         !player_holds_glue(p)) {
    culprit_id = p->char_id;
    mine_explodes_in_room(p->room);
  }
}

/*
Finds a player in the room of the current player by the beginning of his
name (sameto), walking the room's list of players (the room's +0x14,
linked through the players' +0x28).  Returns NULL when nobody fits.
Original address: 7:0CC0.
*/
struct player* find_player_here(/* find a player here by typed name     */
                                char* name) /*   the beginning of the name */
{
  struct player* q;

  for (q = cur_player->room->first_player; q != NULL; q = q->next_in_room) {
    if (sameto(name, q->char_name)) {
      return (q);
    }
  }
  return (NULL);
}

/*
Strips the small words "at", "to" and "of" from the command line: each
time one of them is a word, the zeros that end the words are mended
(restore_word_breaks), the word is cut out by copying the next word over
it, and the line is parsed again (parsin).  "look at sword" thus reads "look
sword".
Original address: 7:0D22.
*/
void drop_filler_words(void) /* drop at, to and of from the line     */
{
  int i;

  for (i = 0; i < margc - 1; i++) {
    if (sameas(margv[i], "at") || sameas(margv[i], "to") ||
        sameas(margv[i], "of")) {
      restore_word_breaks(0);
      strcpy(margv[i], margv[i + 1]);
      parsin();
    }
  }
}

/*
Teleports player p out of the room he has just entered (it is private):
he is told ENGAGED ("Teleport sequence engaged."), the others
DISAPPR ("disappeared in a blue flash.") as he is taken out of the room's
list, and he is put into another room with APPEAR ("appeared in a flash of
light").  A player with both flag bits 14 and 15 of the rights word at
+0x69, or with flag bit 12 of the word at +0x2C, goes through the exit
that is the opposite of the direction typed in the first or the second
word, if there is such an exit.  Everyone else, and anyone for whom that
finds no room, lands in a room drawn at random, never one of the numbers
174-423 or 96-117.
Original address: 7:0DEB.
*/
void teleport_player_out(/* throw a player out of a room         */
                         struct player* p) /*   the player */
{
  int to;
  int dir;

  to = 0;
  prfmsg(ENGAGED);
  send_or_discard_output(p->chan);
  remove_player_from_room(p, getmsg(DISAPPR));
  if ((p->abilities.telerupt && p->abilities.telerupt_on) || p->status.gang) {
    if ((dir = direction_from_word(0)) >= 0 ||
        (dir = direction_from_word(1)) >= 0) {
      to = p->room->link[opposite_dir[dir]];
    }
  }
  if (to == 0) {
    do {
      to = rand() % high_room + 1;
    } while ((to > 173 && to < 424) || (to > 95 && to < 118));
  }
  put_player_in_room(p, get_room_by_number(16, to), getmsg(APPEAR));
}

/*
Tells everyone that a parts shipment has been made: calls make_shipment_room,
then the announcement to the players (announce_shipment).
Original address: 7:0EE6.
*/
void parts_shipment_made(void) /* a parts shipment has been made       */
{
  make_shipment_room();
  announce_shipment();
}

/*
Tells every player in the game whose flag bit 0 is set and bit 1 clear
where a parts shipment was made: the room number (shipment_room) and the
place of the shipment relative to the player's own room, north, east and
up (shipment_pos holds x, y and z of the shipment room).
Original address: 7:0EF8.
*/
void announce_shipment(void) /* announce the shipment to players     */
{
  int i;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game && !player_array[i].status.robot) {
      prf("ATTENTION: Parts shipment made to Room %d, "
          "located N: %d E: %d U: %d relative to your present "
          "position.\r",
          shipment_room, shipment_pos[0] - player_array[i].room->x,
          shipment_pos[1] - player_array[i].room->y,
          shipment_pos[2] - player_array[i].room->z);
      send_or_discard_output(player_array[i].chan);
    }
  }
}

/*
Sends the text problems_text ("There are problems with doing that.") to
the player on channel chan.
Original address: 7:0FE8.
*/
void tell_problems_message(          /* tell a channel of a problem          */
                           int chan) /*   the channel                        */
{
  prf(problems_text);
  send_or_discard_output(chan);
}

/*
Finds the last place in a string where the character c stands, looking
from the terminating zero back to the beginning.  Returns a pointer to
it, or NULL.
Original address: 7:1015.
*/
char* find_last_char(         /* find the last c in a string          */
                     char* s, /*   the string                         */
                     int c)   /*   the character looked for           */
{
  char* p;

  p = s + strlen(s);
  do {
    if (*p == c) {
      return (p);
    }
  } while (--p >= s);
  return (NULL);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 7:1062.
*/
void EXPORT endinfutl(void) /* marker: end of this object           */
{}
