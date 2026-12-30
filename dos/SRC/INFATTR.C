/***************************************************************************
 *                                                                         *
 *   INFATTR.C                                                             *
 *                                                                         *
 *   Chance tests on a player's abilities.  The object holds two small     *
 *   routines that each roll a random number against a chance worked out   *
 *   from ability bytes, plus the two markers that open and close its      *
 *   code.  Nothing in the module calls the first test; the second is      *
 *   called by the combat routines (INFCOMB).                              *
 *                                                                         *
 **************************************************************************/

#define INFATTR_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
0002  The roll of the test in contest_roll_outcome: the kernel's rand()
masked with 100 (the bits of 0x64, sic: not a number from 0 to 100).
*/
static signed char die_roll;

/*
0000  A work value of the test in contest_roll_outcome: the player's chance
less the roll.  Shared: INFCOMB reads it (10:1A49, 10:1F46), so the header
declares it for the other files.
*/
int roll_margin;

/*
Marker that opens the code of this object; it does nothing.
Original address: 7:1A8D.
*/
void EXPORT startinfattr(void) /* marker: start of this object         */
{}

/*
Rolls the dice against a chance made of the player's dexterity
and a bonus.  Returns 1 when the roll is below the chance.
Nothing calls this routine (sic).
Original address: 7:1A95.
*/
STATIC int ability_roll_with_bonus(/* ability roll with a bonus            */
                                   struct player* p, /*   the player */
                                   int bonus)        /*   the bonus        */
{
  return (((rand() & 100) < (unsigned char)p->dexterity + bonus));
}

/*
Tests three ability bytes against a roll.  The chance is 50 plus 5 for
each point of the first byte, less 5 for each point of the second, less
the third, less the roll.  Returns 1 when the chance is above zero, 2 when
it is not and the roll was under 5, 0 otherwise.
Original address: 7:1AC0.
*/
int contest_roll_outcome(/* roll in a contest of abilities       */
                         unsigned char first,  /*   first ability  */
                         unsigned char second, /*   second ability */
                         unsigned char third)  /*   third value  */
{
  die_roll = rand() & 100;
  roll_margin = first * 5 + 50 - second * 5 - third - die_roll;
  if (roll_margin > 0) {
    return (1);
  } else if (die_roll < 5) {
    return (2);
  }
  return (0);
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 7:1B18.
*/
void EXPORT endinfattr(void) /* marker: end of this object           */
{}
