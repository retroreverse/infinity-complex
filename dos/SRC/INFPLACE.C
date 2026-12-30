/***************************************************************************
 *                                                                         *
 *   INFPLACE.C                                                            *
 *                                                                         *
 *   Two routines that pick a room of the game at random and mark it or    *
 *   put something in it.  The first picks a random room that qualifies    *
 *   (it has no room kind set and the first field of its sixth exit word   *
 *   is not zero; room number 1 is never taken), notes it in the list of   *
 *   fixed things of the room and flags the rooms that lie in its column   *
 *   from its z level to level 0 with bit 0x1000 of the flag word.  The    *
 *   second reads a random record from the room file, with the same        *
 *   tests, and puts item number 21 into the first empty place among the   *
 *   six item places of the room; it hands back the room, or the current   *
 *   player's room when it found no place.  The first is called once, by   *
 *   the game's start-up; the second by the robot routines (INFINQ).       *
 *                                                                         *
 **************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
Chooses a random room (not room 1, room kind zero, first field of the
sixth exit word not zero) and puts the value 10 into the first free place
of its list of fixed things, then sets bit 0x1000 of the flag word of
every room in the column at the chosen room's x and y: from the chosen
room's z level up to level -1 when it is negative, or down to level 0
when it is positive.  Called once, by setup_game_once.
Original address: 8:0716.
*/
void flag_random_room_column(void) /* flag a random room's column          */
{
  int i;           /* place in the list, then z level      */
  int x;           /* x of the chosen room, +0x02          */
  int y;           /* y of the chosen room, +0x04          */
  struct room* rm; /* the chosen room, then a column room  */
  int n;           /* z of the chosen room, +0x06          */

  /* high_room is the number of rooms; goal_room is the room   */
  /* number that was drawn.  Draw again until the room qualifies.      */
  do {
    goal_room = rand() % high_room + 1;
  } while ((rm = get_room_by_number(6, goal_room))->exits[5].strength == 0 ||
           rm->kind != 0 || goal_room == 1);

  /* find the first place of the list that is free (0) or has the      */
  /* mark (10) already, and store the mark there                       */
  for (i = 0; i < 6 && rm->fixtures[i] != 0 && rm->fixtures[i] != 10; i++) {
  }
  if (i < 6) {
    rm->fixtures[i] = 10;
  }

  /* flag the rooms at the same x and y, level by level               */
  x = rm->x;
  y = rm->y;
  n = rm->z;
  if (n < 0) {
    for (i = n; i < 0; i++) {
      if ((rm = get_room_by_place(x, y, i)) != NULL) {
        rm->flag_bits |= 0x1000;
      }
    }
  } else if (n > 0) {
    for (i = n; i >= 0; i--) {
      if ((rm = get_room_by_place(x, y, i)) != NULL) {
        rm->flag_bits |= 0x1000;
      }
    }
  }
}

/*
Reads a random record of the room file (the same tests as
flag_random_room_column) and, when a room qualifies, puts item number 21
into the first empty one of the six item places of the cached room and
returns that room.  Otherwise it returns the room the current player
stands in.  The robot routines call it to choose a room to walk to.
Original address: 8:0825.
*/
struct room* place_item_in_random_room(
    void) /* put item 21 into a random room       */
{
  struct room* rm; /* the cached copy of the room          */
  int key;         /* random room number, then item place  */
  struct room rec; /* the record read from the room file   */

  setbtv(room_file);
  key = rand() % high_room + 1;
  obtbtv(&rec, &key, 0, 5);
  if (rec.kind == 0 && rec.exits[5].strength != 0 && rec.number != 1) {
    rm = get_room_by_number(7, rec.number);
    for (key = 0; key < 6 && rm->items[key] != 0; key++) {
    }
    if (key != 6) {
      rm->items[key] = 21;
      return (rm);
    }
  }
  return (cur_player->room);
}
