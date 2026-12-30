/***************************************************************************
 *                                                                         *
 *   INFUT2.C                                                              *
 *                                                                         *
 *   Movement.  This object holds the commands that move a player from     *
 *   room to room and the falling that follows when there is no floor.     *
 *   The command routine for "go", "move" and the direction words picks    *
 *   the exit, tells the two rooms, and the exit test decides whether      *
 *   the way is open.  A player who steps onto a place with an opening     *
 *   below falls, room after room, to the first room that has a floor;     *
 *   the players in the rooms passed hear it, and a player at the bottom   *
 *   may be landed on.  An item that is dropped into such a room falls     *
 *   the same way and may break.  Two small routines give the distance     *
 *   between two rooms and the words that describe the direction from      *
 *   one room to another.                                                  *
 *                                                                         *
 *   The two markers startinfut2 and endinfut2 open and close the code     *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

STATIC struct player* random_player_in_room(struct room* rm);

/*
0000  The words that describe a direction, built by describe_room_direction
(the longest text is "north and below").
*/
static char direction_words[20];

/*
Marker that opens the code of this object; it does nothing.
Original address: 12:0000.
*/
void EXPORT startinfut2(void) /* marker: start of this object         */
{}

/*
The command routine for the words go, move and the direction words.  After
"go" or "move" the direction is the next word.  direction_from_word turns the
typed word into a direction number (0-5); a negative number means that no
direction was understood and the player is told so.
Original address: 12:0008.
*/
void move_command(void) /* command: go, move, north, east ...   */
{
  int moved, dir;

  moved = 0;
  if (margc > 1 && (sameas(margv[0], "go") || sameas(margv[0], "move"))) {
    moved = 1;
  }
  if ((dir = direction_from_word(moved)) >= 0) {
    walk_through_exit(dir);
  } else {
    tell_problems_message(cur_player->chan);
  }
}

/*
Moves the current player through exit dir of the room.  The exit must
exist (the room number of the link, +0x1E, is not 0) and must be open
(exit_is_passable).  Direction 4 is the way up: unless the room has the
bits 0x3000 of its flag word at +0x18, the player may go only if the
climb test of INFROUS 11:0EF4 allows it.  When the way is open, the
players left behind are told that the player exited, the players in the
new room are told that the player entered, and the player is placed in
the new room.  When it is not, the player is told so.
Original address: 12:0093.
*/
void walk_through_exit(         /* walk through an exit                 */
                       int dir) /*   direction 0-5                      */
{
  char* word;

  if (cur_player->room->link[dir] != 0 &&
      exit_is_passable(cur_player->room, dir) &&
      (dir != 4 || (cur_player->room->flag_bits & 0x3000) != 0 ||
       player_holds_glue(cur_player))) {
    if (dir < 4) {
      word = "to";
    } else {
      word = "through";
    }
    remove_player_from_room(cur_player,
                            spr("exited %s the %s", word, dir_names[dir]));
    if (dir < 4) {
      word = "from";
    } else {
      word = "through";
    }
    put_player_in_room(
        cur_player, get_room_by_number(10, cur_player->room->link[dir]),
        spr("entered %s the %s", word, dir_names[opposite_dir[dir]]));
  } else {
    tell_problems_message(cur_player->chan);
  }
}

/*
Tells whether exit dir of room rm lets a player pass.  Returns 1 when the
exit word has the value 0 in its first field, or has bit 9 set and the
low bit of its 2-bit field at bit 5 set; 0 otherwise.
Original address: 12:0210.
*/
int exit_is_passable(                 /* is the exit open to walk through?    */
                     struct room* rm, /*   the room                           */
                     int dir)         /*   direction 0-5                      */
{
  struct exitbits e;

  e = rm->exits[dir];
  if (e.strength == 0 || (e.is_open == 1 && (e.opening & 1) == 1)) {
    return (1);
  }
  return (0);
}

/*
Tells whether a player in room rm can fall through exit dir: the exit is
open for walking, or the 2-bit field at bit 5 of its word is 2.
Original address: 12:025D.
*/
int exit_passable_or_drop(/* does the exit let a player fall?     */
                          struct room* rm, /*   the room */
                          int dir) /*   direction 0-5                      */
{
  if (exit_is_passable(rm, dir) || rm->exits[dir].opening == 2) {
    return (1);
  }
  return (0);
}

/*
Drops player p down through the floor.  The player is told that he is
falling and the mark "has been told" is set for him.  The two words at
+0x08 of the room are the places below: the first one that is negative
ends the list.  With no place below (both words are 0 or more) the player
only drops one room through the exit at +0x28, if there is one, and the
people there hear that he fell from above.  Otherwise he drops through
every room between his own and the room at the bottom (+0x06 of each is
its height); players in those rooms are told that he fell past.  At the
bottom there is a one in four chance that somebody there is landed on:
both take damage (hurt_player), the victim is told, the people in the
room are told.  If not, the player hits the floor with a thud.  People
within hearing (announce_in_range) hear the thud, and the player is
put at the head of the bottom room's list of players.
Original address: 12:029F.
*/
void player_falls(                  /* a player falls                       */
                  struct player* p) /*   the player                         */
{
  int i, top;
  int x, y, z;
  struct room* rm;
  struct room* rm2;
  struct player* other;

  /* remember the faller's key-1 number (+0x1E) for the message code */
  culprit_id = p->char_id;
  prfmsg(YOUFALL);
  send_or_discard_output(p->chan);
  remove_player_from_room(p, "fallen!");
  clear_told_marks();
  p->status.told = 1; /* flag bit 5 of +0x2C: has been told        */
  /* find the first place below: the words at room +0x08 */
  for (i = 0; i < 2 && p->room->area[i] >= 0; i++) {
  }
  if (i == 2) {
    /* no place below: drop one room through the exit at +0x28 */
    if (p->room->link[5] != 0) {
      put_player_in_room(p, get_room_by_number(11, p->room->link[5]),
                         "fell from above");
    }
  } else {
    /* the coordinates of the room the player falls from */
    x = p->room->x;
    y = p->room->y;
    z = p->room->z;
    rm = get_room_by_number(12, -p->room->area[i]);
    top = rm->z; /* the height of the room at the bottom   */
    /* tell every room passed on the way down */
    prfmsg(FELLPAST, p->char_name);
    for (i = z - 1; i > top; i--) {
      if ((rm2 = find_cached_room_by_place(x, y, i)) != NULL) {
        send_to_room(rm2);
      }
    }
    prfptr = prfbuf;
    i = z - top; /* the height fallen, the damage          */
    /* put the player in the bottom room */
    p->room = get_room_by_place(x, y, top);
    /* one in four: somebody there is landed on */
    if (rand() % 100 < 25 && (other = random_player_in_room(p->room)) != NULL) {
      prfmsg(LANDONER, other->char_name);
      send_or_discard_output(p->chan);
      hurt_player(p, i);
      prfmsg(LANDONEE, p->char_name);
      send_or_discard_output(other->chan);
      hurt_player(other, i);
      prfmsg(LANDONNG, p->char_name, other->char_name);
      send_to_room_except(other);
    } else {
      prfmsg(HITTHUD);
      send_or_discard_output(p->chan);
      hurt_player(p, i * 2);
      prfmsg(FELLFROM, p->char_name);
      send_to_room(p->room);
    }
    /* the neighbours hear the thud, as if the faller spoke */
    other = cur_player;
    cur_player = p;
    announce_in_range(1, 2, "You hear a heavy thud from");
    cur_player = other;
    /* link the player in at the head of the room's list */
    p->next_in_room = p->room->first_player;
    p->room->first_player = p;
  }
}

/*
Drops the item lying in place n of room rm down through the floor.  The
item number is rm->items[n] and its count (+0x42) is kept; the place
is cleared and the room told.  The two words at +0x08 give the places
below as in player_falls; with none, nothing more happens.  Otherwise the
item falls to the bottom room and the rooms between are told.  An item
of a negative kind (+0x18 of the item record), except the kind -11, is
checked by the timer routines and may become number 10.  There is a
one in four chance that it lands on a player there, who takes damage;
else the room is told.  People within hearing hear a crash.  The item is
then put into the bottom room; if there is no place for it, the room is
told that it disintegrated.
Original address: 12:05A7.
*/
void item_falls(                 /* an item falls                        */
                struct room* rm, /*   the room the item is in            */
                int n)           /*   its place, 0-5                     */
{
  int item;
  int x, y, top, z, cnt;
  struct room* rm2;
  struct room* rm3;
  struct player* who; /* also keeps the saved player         */
  char* text;

  /* the item number and its count lying in place n of the room */
  item = rm->items[n];
  cnt = rm->charges[n];
  /* the item's name with "a" or "an" in front, first letter capital */
  text = capitalise_name(add_article_to_name(item_record(item)->label));
  rm->items[n] = 0; /* the place is empty now                      */
  if (room_is_visible(rm)) {
    prfmsg(ITSFALLG, text);
    send_to_room(rm);
  }
  /* find the first place below: the words at room +0x08 */
  for (n = 0; rm->area[n] > 0 && n < 2; n++) {
  }
  if (n == 2) {
    return; /* no floor missing: the item stays           */
  }
  x = rm->x;
  y = rm->y;
  z = rm->z;
  /* the room at the bottom of the fall */
  rm2 = get_room_by_number(13, -rm->area[n]);
  top = rm2->z;
  prfmsg(FELLPAST, text);
  for (n = z - 1; n > top; n--) {
    if ((rm3 = find_cached_room_by_place(x, y, n)) != NULL &&
        room_is_visible(rm3)) {
      send_to_room(rm3);
    }
  }
  prfptr = prfbuf;
  /* the bottom room is where the item ends up */
  rm = get_room_by_place(x, y, top);
  if (!room_is_visible(rm)) {
    text = "Something";
  }
  /* an item of a negative kind (not -11) is handled by the timer */
  if (item_record(item)->kind < 0 && item_record(item)->kind != -11) {
    set_timer_slot_place(item, rm->number);
    if (set_delayed_action_owner(cnt, 0, rm->number) == 0) {
      item = 10;
    }
  }
  /* one in four: it lands on a player standing there */
  if (rand() % 100 < 25 && (who = random_player_in_room(rm)) != NULL) {
    prfmsg(LANDONEE, text);
    send_or_discard_output(who->chan);
    hurt_player(who, 1);
    prfmsg(LANDONNG, text, who->char_name);
    send_to_room_except(who);
  } else {
    prfmsg(FELLFROM, text);
    send_to_room(rm);
  }
  /* the crash is heard as if made by the file buffer's player in the */
  /* bottom room */
  who = cur_player;
  cur_player = &plr_buf;
  plr_buf.room = rm;
  announce_in_range(1, 2, "You hear a crash from");
  /* put the item (or its replacement) in the room; -1 means no place */
  item = item_number_by_chance(item);
  if (put_item_in_room(item, cnt) == -1) {
    if (room_is_visible(rm)) {
      prfmsg(DISINT, item_record(item)->label);
      send_to_room(rm);
    }
    if (item_record(item)->kind < 0) {
      cancel_delayed_action(cnt);
    }
  }
  cur_player = who;
}

/*
Picks one of the players standing in room rm at random.  Returns the
player, or NULL when there is nobody.  (count_players_in_room counts the
players; the original calls it twice and uses the second result.)
Original address: 12:08F8.
*/
STATIC struct player* random_player_in_room(/* a random player in a room */
                                            struct room* rm) /*   the room */
{
  int i, pick;
  struct player* p;

  count_players_in_room(rm);
  if ((i = count_players_in_room(rm)) == 0) {
    return (NULL);
  }
  pick = rand() % i;
  p = rm->first_player;
  for (i = 0; i != pick; i++) {
    p = p->next_in_room;
  }
  return (p);
}

/*
The distance between two rooms: the whole number whose square is the
sum of the squares of the differences of the three coordinates (+0x02,
+0x04, +0x06), rounded down, found by counting up from 0.  The result is
cut to 0xFFFE.
Original address: 12:096C.
*/
unsigned int room_distance(/* distance between two rooms           */
                           struct room* a, /*   the first room */
                           struct room* b) /*   the second room */
{
  long dx, dy, dz;
  unsigned long sum, r;

  r = 0;
  dx = a->x - b->x;
  dy = a->y - b->y;
  dz = a->z - b->z;
  sum = dx * dx + dy * dy + dz * dz;
  for (; r * r < sum; r++) {
  }
  if (r * r > sum) {
    r--;
  }
  if (r > 0xFFFE) {
    r = 0xFFFE;
  }
  return ((int)r);
}

/*
Words that say where room a lies as seen from room b, built in a buffer of
the object: the direction names of the east-west difference, then the
north-south one, joined with " and " from the third difference (up or
down), for example "north and below".  Returns "here" when the rooms
have the same coordinates.
Original address: 12:0A72.
*/
char* describe_room_direction(/* direction from one room to another   */
                              struct room* a, /*   the room looked at */
                              struct room* b) /*   the room looked from */
{
  int dx, dy, dz;

  /* the three coordinate differences, x then y then z (+0x02..+0x06) */
  dx = a->x - b->x;
  dy = a->y - b->y;
  dz = a->z - b->z;
  if (dx != 0 || dy != 0 || dz != 0) {
    direction_words[0] = 0; /* start an empty text                */
    /* a word for each difference that is not 0 */
    if (dx < 0) {
      strcat(direction_words, dir_names[0]);
    } else if (dx > 0) {
      strcat(direction_words, dir_names[1]);
    }
    if (dy < 0) {
      strcat(direction_words, dir_names[2]);
    } else if (dy > 0) {
      strcat(direction_words, dir_names[3]);
    }
    /* the vertical word, joined by "and" to any word before it */
    if (dz != 0) {
      if (dx != 0 || dy != 0) {
        strcat(direction_words, " and ");
      }
      if (dz > 0) {
        strcat(direction_words, "below");
      } else {
        strcat(direction_words, "above");
      }
    }
    return (direction_words);
  }
  return ("here");
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 12:0B78.
*/
void EXPORT endinfut2(void) /* marker: end of this object           */
{}
