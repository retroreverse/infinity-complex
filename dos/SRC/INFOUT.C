/***************************************************************************
 *                                                                         *
 *   INFOUT.C                                                              *
 *                                                                         *
 *   Output to groups of players.  The game builds a message in the        *
 *   kernel's output buffer with prf() and then calls one of the           *
 *   routines here, which queues that buffer on the channel of every       *
 *   player who should see it (players standing in one room, players       *
 *   within a range of distance, players who are close to a room, or       *
 *   players of one team) and finally throws the buffer away.  Only        *
 *   players whose "in the game" status flag is set take part.  Another    *
 *   status flag is a "has already been told" mark that two of the         *
 *   routines set and one clears, so that a player who qualifies several   *
 *   times in a pass is told only once.                                    *
 *                                                                         *
 *   The two markers startinfout and endinfout open and close the code     *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

STATIC void send_to_next_room(int dir);
STATIC void send_to_all_next_rooms(void);
STATIC void tell_players_near_room(struct room* rm);

static struct player* each_player; /* 0000 the player the list walks   */
                                   /*   past in 00CB and 0140          */

/*
Marker that opens the code of this object; it does nothing.
Original address: 8:0000.
*/
void EXPORT startinfout(void) /* marker: start of this object         */
{}

/*
Tells the players in the room that lies in direction dir that noises come
from the opposite direction, as seen from there (the text names it).
Original address: 8:0008.
*/
void hear_noises_next_door(         /* tell a room that noises come from    */
                           int dir) /*   direction dir (0-5)                */
{
  /* opposite_dir maps a direction to its opposite, dir_names */
  /* holds the direction names, so the text names the direction    */
  /* the noise comes from as seen from the other room.             */
  prf("You hear noises from the %s!\r", dir_names[opposite_dir[dir]]);
  send_to_next_room(dir);
}

/*
Sends the pending output to the players in the room that lies next to
the current player's room in direction dir.  If there is no room that
way the output is simply dropped.  Called by hear_noises_next_door and,
once for each direction, by send_to_all_next_rooms.
Original address: 8:004C.
*/
STATIC void send_to_next_room(/* output to the room next door         */
                              int dir) /*   direction 0-5 */
{
  struct room* rm;

  if (cur_player->room->link[dir] != 0 &&
      (rm = find_cached_room_by_number(cur_player->room->link[dir])) != NULL) {
    send_to_room(rm);
  } else {
    prfptr = prfbuf;
  }
}

/*
Sends the pending output to every player standing in the same room as
player who, except who himself, then drops the output.
Original address: 8:00CB.
*/
void send_to_room_except(/* output to a room, except one player  */
                         struct player* who) /*   the player who is left out */
{
  for (each_player = who->room->first_player; each_player != NULL;
       each_player = each_player->next_in_room) {
    if (each_player != who) {
      send_or_discard_output(each_player->chan);
    }
  }
  prfptr = prfbuf;
}

/*
Same as send_to_room_except, but the current player (the one whose command is
running) is left out as well as who.
Original address: 8:0140.
*/
void send_to_room_except_two(/* output to a room, except two players */
                             struct player*
                                 who) /*   the second player left out         */
{
  for (each_player = cur_player->room->first_player; each_player != NULL;
       each_player = each_player->next_in_room) {
    if (each_player != who && cur_player != each_player) {
      send_or_discard_output(each_player->chan);
    }
  }
  prfptr = prfbuf;
}

/*
Not called by anything in this release.  Sends the pending output to the
room next door in each of the six directions, then drops it.
Original address: 8:01D6.
*/
STATIC void send_to_all_next_rooms(void) /* output to all six neighbour rooms */
{
  int i;

  for (i = 0; i < 6; i++) {
    if (cur_player->room->link[i] != 0 &&
        find_cached_room_by_number(cur_player->room->link[i]) != NULL) {
      send_to_next_room(i);
    }
  }
  prfptr = prfbuf;
}

/*
For every player in the game whose room is at a distance from the
current player's room of lo to hi (both included), formats a line
"***", name, a blank or " the ", and the direction text that leads from
that player's room to the current one, and sends it to that player.  The
article is left out (a single blank is used) when the direction text
starts with 'a' or 'b'.  Unlike the other routines here it does not
reset the output buffer when it is done.
Original address: 8:0247.
*/
void announce_in_range(             /* announce to players within a range   */
                       unsigned lo, /*   nearest distance told              */
                       unsigned hi, /*   farthest distance told             */
                       char* name)  /*   the text that is announced         */
{
  int i, dist;
  char* where;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game) {
      dist = room_distance(cur_player->room, player_array[i].room);
      where = describe_room_direction(player_array[i].room, cur_player->room);
      if (dist >= lo && dist <= hi) {
        prf("***\r%s%s%s!\r", name,
            (*where == 'a' || *where == 'b') ? " " : " the ", where);
        send_or_discard_output(player_array[i].chan);
      }
    }
  }
}

/*
Clears flag bit 5 ("already told") of every player, ready for the next
pass of tell_near_room_except or tell_players_by_room_tag.
Original address: 8:035A.
*/
void clear_told_marks(void) /* clear every "already told" mark      */
{
  int i;

  for (i = 0; i < slot_count; i++) {
    player_array[i].status.told = 0;
  }
}

/*
Not called by anything in this release.  Tells every player who is next
to room rm (the player's room is linked to rm) and has not been told yet
in this pass, and marks him as told.  Does not touch the output buffer.
Original address: 8:038A.
*/
STATIC void tell_players_near_room(/* output to players next to a room     */
                                   struct room* rm) /*   the room */
{
  int i;
  struct player* p;

  for (i = 0; i < slot_count; i++) {
    p = &player_array[i];
    if (p->status.in_game && room_in_sight_of_player(p, rm) &&
        !p->status.told) {
      send_or_discard_output(p->chan);
      p->status.told = 1;
    }
  }
}

/*
Tells every player who is next to room rm, except the current player and
player who, once each (flag bit 5 marks the ones already told; the marks
are cleared by clear_told_marks), then drops the pending output.
Original address: 8:0414.
*/
void tell_near_room_except(/* output to players next to a room     */
                           struct room* rm,    /*   the room    */
                           struct player* who) /*   a player left out */
{
  int i;
  struct player* p;

  for (i = 0; i < slot_count; i++) {
    p = &player_array[i];
    if (p->status.in_game && room_in_sight_of_player(p, rm) &&
        cur_player != p && p != who) {
      send_or_discard_output(p->chan);
      p->status.told = 1;
    }
  }
  prfptr = prfbuf;
}

/*
Tells every player in the game who has not been told yet and whose room
has the number num in one of its two words at +0x08, and marks him as
told, then drops the pending output.
Original address: 8:04D5.
*/
void tell_players_by_room_tag(/* output to players of a room number   */
                              int num) /*   the number looked for */
{
  int i, j;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game && !player_array[i].status.told) {
      for (j = 0; j < 2 && player_array[i].room->area[j] != num; j++) {
      }
      if (j < 2) {
        send_or_discard_output(player_array[i].chan);
        player_array[i].status.told = 1;
      }
    }
  }
  prfptr = prfbuf;
}

/*
Sends the pending output to every player in the game who has flag bit 0
set, then drops it.
Original address: 8:05A9.
*/
void send_to_all_players(void) /* output to everyone in the game       */
{
  int i;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game) {
      send_or_discard_output(player_array[i].chan);
    }
  }
  prfptr = prfbuf;
}

/*
Sends the pending output to every player in the room's list (the head is
at +0x14 of the room, the players are linked through +0x28) who has flag
bit 0 set, then drops it.
Original address: 8:061D.
*/
void send_to_room(                 /* output to the players in a room      */
                  struct room* rm) /*   the room                           */
{
  struct player* p;

  for (p = rm->first_player; p != NULL; p = p->next_in_room) {
    if (p->status.in_game) {
      send_or_discard_output(p->chan);
    }
  }
  prfptr = prfbuf;
}

/*
Sends the pending output to every player in the game with flag bit 0 set
whose +0x5F word (a team or group number) equals team, then drops it.
Original address: 8:0688.
*/
void send_to_team(          /* output to the players of one team    */
                  int team) /*   the team number                    */
{
  int i;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game && player_array[i].team == team) {
      send_or_discard_output(player_array[i].chan);
    }
  }
  prfptr = prfbuf;
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 8:070E.
*/
void EXPORT endinfout(void) /* marker: end of this object           */
{}
