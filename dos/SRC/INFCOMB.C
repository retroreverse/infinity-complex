/***************************************************************************
 *                                                                         *
 *   INFCOMB.C                                                             *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: combat.  The routines here hurt a player and   *
 *   work out what a kill is worth, fire a weapon (the aim, shoot and zap  *
 *   commands), set off and defuse bombs, watch, kick and punch, attack,   *
 *   and blow up rooms and exits.  The object keeps one 30-byte buffer     *
 *   in which a kill remembers the name of the player who made it.         *
 *                                                                         *
 *   The two markers startinfcomb and endinfcomb open and close the code   *
 *   of this object and do nothing.                                        *
 *                                                                         *
 **************************************************************************/

#define INFCOMB_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
0000  A 30-byte text buffer, not initialised.  It receives the name of the
player who struck a kill (movmem of 30 bytes at 10:02B5) and INFINQ reads
it.  Shared: the header declares it for the other files.
*/
char evil_name[30];

/* routines of this file that are called before they are written */
STATIC void blast_hurts_players(struct room* rm, int power);
STATIC void announce_explosion(struct room* rm, int power);
STATIC void stun_player(struct player* plr, int ability);
STATIC void open_room_exit(struct room* rm, int dir);
STATIC void hurt_players_in_room(struct room* rm, int dmg);
STATIC void swing_weapon_at_target(void);
STATIC int exit_takes_blast(struct room* rm, int power, int dir);
STATIC int blast_sets_off_items(struct room* rm, int power);

/*
Marker that opens the code of this object; it does nothing.
Original address: 10:0000.
*/
void EXPORT startinfcomb(void) /* marker: start of this object         */
{}

/*
Hurts a player by a damage that has already been reduced by his armour.
The armour is the 4-bit field at bit 6 of the rights word (+0x69) of the
player hit: it is taken off the damage, and the damage is never less than
nothing.  Then the player really takes the damage (hurt_player).  This
routine is used as the weapon routine of a gun, through a pointer
(shoot_command), and nothing else calls it.
Original address: 10:0008.
*/
STATIC void hurt_after_armour(/* hurt a player, armour taken off      */
                              struct player* plr, /*   the player hit */
                              int dmg) /*   the damage before the armour */
{
  dmg -= plr->abilities.shield; /* the armour, +0x69 bits 6-9         */
  if (dmg < 0) {
    dmg = 0;
  }
  hurt_player(plr, dmg);
}

/*
Hurts a player by dmg points of health (+0x26) and, when that kills him,
works out who killed him and what the kill is worth.  Called by the
weapon routines of this object and by other objects that hurt a player.
  A player who is already dead (health 0 or less), or who is a newly
reborn character under protection (flag bit 15 of the word at +0x2C),
takes no damage.  In that case, unless the game is running a timer
(event_running not zero), the attacker is looked up by the number in
culprit_id, and when he is some other player he is told that the
victim is temporarily protected.
  Otherwise the health drops.  A damage greater than the player's own
constitution (+0x22) stuns him, when he is not stunned already (+0x36).  The
player is shown the damage, and a character the game plays itself
(flag bit 1) is also handed to robot_go_after_attacker by slot number.
When the health has reached 0 or less the player is dead: the attacker is
looked up among the player slots by his number (+0x1E equal to
culprit_id) and the
kill is announced to every player by MASTER CONTROL, with both ranks
and names.  What the kill is worth, in points:
  - a victim who is a person (flag bit 1 clear): 50 times his rank (+0x5B);
  - a game-played victim with a number (+0x1E): 25 times his rank;
  - otherwise 15000, 8000 or 4000 divided by five times the attacker's
    rank plus 10, so a low-ranked attacker earns the most (15000 when
    the victim's +0x79 bit 1 is set, and the attacker's name is then
    copied to the buffer evil_name; 8000 when its bit 0 is set; else
    4000).  This needs flag bit 12 of the victim's +0x2C.
The victim's word pair +0x75 remembers the numbers of the last two
attackers (made negative once counted).  A kill by a remembered attacker
is cut: a positive entry halves the points and is turned negative, a
negative entry gives a tenth of the points and raises the victim's
+0x63.  A new attacker is pushed into the pair.  Killing oneself is
worth nothing.  Killing a member of one's own team (+0x5F equal) is
worth nothing, is reported as treason (TRAITOR) and marks the attacker
(flag bit 8); a victim with that flag already set (CRIMINAL) is worth
double.  The points go to the attacker (add_player_experience) and to
his team (add_team_score), and he is shown them.  A dead person is then
told so, and he falls (player_falls) when the floor exit of his room
is of type 0.
Original address: 10:003B.
*/
void hurt_player(                    /* hurt a player and settle a kill      */
                 struct player* plr, /*   the player hurt                    */
                 int dmg)            /*   health points to take off          */
{
/* the player slot of the attacker: found by his number in the loops  */
#define KILLER player_array[i]
  long pts = 0;
  int i, j;

  if (plr->hits > 0 && plr->status.new_char == 0) {
    /* a living player takes the damage */
    plr->hits -= dmg;
    if (plr->constitution < dmg && plr->stun == 0) {
      plr->stun += dmg;
    }
    prf("*** DAMAGE %d\r", dmg);
    send_or_discard_output(plr->chan);
    /* a character the game plays itself is handed on by slot */
    if (plr->status.robot) {
      robot_go_after_attacker((int)(plr - player_array));
    }
    if (plr->hits <= 0) {
      /* he is dead: no attacker known, say so to the room */
      if (culprit_id == 0) {
        prfmsg(REDORMAT, plr);
      }
      /* the attacker is the player slot with the number */
      for (i = 0; i < slot_count && KILLER.char_id != culprit_id; i++) {
      }
      if (i < slot_count && culprit_id != 0) {
        prf("MASTER CONTROL: %s %s just reformatted %s %s",
            (KILLER.sec_level < 5) ? rank_names[KILLER.sec_level]
                                   : "Philosopher-King",
            player_array + i,
            (plr->sec_level < 5) ? rank_names[plr->sec_level]
                                 : "Philosopher-King",
            plr);
        /* what the kill is worth: 25 times the rank of a */
        /* game-played victim with a number                */
        if (plr->status.robot) {
          if (plr->char_id != 0) {
            pts = (long)plr->sec_level * 25L;
          } else if (plr->status.gang) {
            /* by the attacker's rank, three scales */
            if (plr->robot_flags.boss) {
              pts = 15000L / ((long)KILLER.sec_level * 5L + 10L);
              /* keep the attacker's name */
              movmem(player_array + i, evil_name, 30);
            } else if (plr->robot_flags.hostile) {
              pts = 8000L / ((long)KILLER.sec_level * 5L + 10L);
            } else {
              pts = 4000L / ((long)KILLER.sec_level * 5L + 10L);
            }
          }
        } else {
          /* a person: 50 times his rank */
          pts = 50L * (long)(int)plr->sec_level;
        }
        /* a repeated kill is worth less */
        for (j = 0; j < 2; j++) {
          if (abs(plr->last_killers[j]) == KILLER.char_id) {
            if (plr->last_killers[j] > 0) {
              pts /= 2;
              plr->last_killers[j] = -plr->last_killers[j];
            } else if (plr->last_killers[j] < 0) {
              pts /= 10;
              if (plr->repeat_deaths > 99) {
                plr->repeat_deaths++;
              } else {
                plr->repeat_deaths = 100;
              }
            }
            break;
          }
        }
        /* a new attacker is remembered */
        if (j == 2 && plr->char_id != 0) {
          plr->last_killers[1] = plr->last_killers[0];
          plr->last_killers[0] = KILLER.char_id;
        }
        /* no points for killing oneself, or a team mate */
        if (player_array + i != plr) {
          /* a victim marked as a criminal pays double */
          if (plr->status.criminal) {
            prfmsg(CRIMINAL);
            pts *= 2;
          }
          if (plr->team != 0 && plr->char_id != 0 && plr->team == KILLER.team) {
            /* his pronoun: his, her or its */
            prfmsg(TRAITOR, pronoun_words[KILLER.status.sex]);
            KILLER.status.criminal = 1;
            pts = 0;
          }
        } else {
          pts = 0;
        }
        /* finish the announcement and send it to everyone */
        prf(".\r");
        send_to_all_players();
        /* give the points to the attacker and his team */
        if (pts > 0) {
          add_player_experience(player_array + i, (int)pts);
          if (KILLER.team > 0) {
            add_team_score(KILLER.team, (int)pts);
          }
          prf("***\r%d POINTS\r", (int)pts);
        } else {
          prf("***\rNO POINTS\r");
        }
        send_or_discard_output(KILLER.chan);
      }
      /* a person is told he is dead */
      if (plr->status.robot == 0) {
        prfmsg(YERDEAD);
        send_or_discard_output(plr->chan);
      }
      /* a floor exit of type 0 means there is nothing to */
      /* stand on: he falls                                */
      if (plr->room->exits[5].strength == 0) {
        player_falls(plr);
      }
    }
  } else {
    /* a dead or protected player: tell the attacker */
    if (event_running == 0) {
      for (i = 0; i < slot_count && KILLER.char_id != culprit_id; i++) {
      }
      if (culprit_id != 0 && i < slot_count && player_array + i != plr) {
        prf("%s is temporarily protected from damage.\r", plr);
        send_or_discard_output(KILLER.chan);
      }
    }
  }
}
#undef KILLER

/*
The commands aim, shoot and zap.  The player fires the weapon he holds
(the item whose number is in the first of his item places, +0x43) at
another player: the one named after the command, or, when the command is
given alone, the one he is already watching (+0x65).  The target must be
a player the shooter can see from where he stands; a newly reborn player
(flag bit 15 of +0x2C) can neither shoot nor be shot, and a player
without rank (+0x5B) may not attack a ranked one or the other way round
(PICKONBG, PICKONLT).  The command counter +0x5E of the shooter goes up.
  Only an item of kind 1 is a gun; its routine is hurt_after_armour.  A gun
whose charge (+0x4F, the word that goes with the item place) is used up
only beeps.  Otherwise the room is told who is firing and the shot is
rolled against the shooter's ability (+0x21) and five times the distance
between the two rooms.  A hit tells the shooter, the target and the people
near the target, and hurts the target by the item's own damage (+0x22).  A
miss tells them that it missed.  A name is shown only when the player's
room is in view of the other, otherwise it reads "Someone".  The shot uses
up the item's charge cost (item +0x21); a gun whose charge goes below
zero explodes.
Original address: 10:06D7.
*/
void shoot_command(void) /* commands aim, shoot and zap          */
{
  void (*fire)(struct player*, int) = NULL;
  struct player* tplr = NULL;
  struct item* wpn;
  char* wname;
  char* shooter;
  char* target;
  char* someone = "Someone";
  int tvis, svis;

  /* the shooter's number is the attacker of any kill that follows */
  culprit_id = cur_player->char_id;
  if (margc == 1) {
    /* no name given: the player he is watching */
    if ((other_player = cur_player->watching) == NULL) {
      prfmsg(NOWATCH);
      send_or_discard_output(cur_player->chan);
      return;
    }
    if (!room_in_sight_of_player(cur_player, other_player->room)) {
      prfmsg(NEARBY, other_player);
      send_or_discard_output(cur_player->chan);
      return;
    }
  } else {
    /* the name given after the command */
    rstrin();
    if ((other_player = find_visible_player(cur_player, margv[1])) == NULL) {
      prfmsg(NEARBY, margv[1]);
      send_or_discard_output(cur_player->chan);
      return;
    }
  }
  cur_player->attacks++;
  tplr = other_player;
  /* new characters are left alone, and leave others alone */
  if (cur_player->status.new_char) {
    prfmsg(NOFAIR);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (other_player->status.new_char) {
    prfmsg(NOTNICE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* a player without rank may not pick on a ranked one, nor back */
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      other_player->sec_level == 0 && cur_player->sec_level != 0) {
    prfmsg(PICKONBG);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      cur_player->sec_level == 0 && other_player->sec_level != 0) {
    prfmsg(PICKONLT);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* the weapon item, held in the first item place */
  wpn = item_record(cur_player->items[0]);
  wname = add_article_to_name(wpn->label);
  /* a name shows only if that player's room is in view */
  svis = room_is_visible(cur_player->room);
  tvis = room_is_visible(tplr->room);
  if (svis) {
    shooter = cur_player->char_name;
  } else {
    shooter = someone;
  }
  if (tvis) {
    target = tplr->char_name;
  } else {
    target = someone;
  }
  /* only an item of kind 1 is a gun; take its routine */
  switch (wpn->kind) {
    case 1:
      fire = hurt_after_armour;
      break;
    default:
      prfmsg(NOTGUN);
      send_or_discard_output(cur_player->chan);
  }
  if (fire == NULL) {
    return;
  }
  /* no charge left: the gun only beeps */
  if (cur_player->charges[0] <= 0) {
    prfmsg(JUSTBEEP, wpn->label);
    send_or_discard_output(cur_player->chan);
    prfmsg(BEEPING, shooter, wpn->label);
    send_to_room_except(cur_player);
    return;
  }
  /* tell the room that a shot is being fired */
  prf("***\r%s is firing %s!\r", shooter, wname);
  tell_near_room_except(cur_player->room, tplr);
  /* the shot is rolled against ability and distance */
  if (contest_roll_outcome(cur_player->dexterity,
                           room_distance(cur_player->room, tplr->room) * 5,
                           0)) {
    /* a hit */
    if (svis && tvis) {
      prf("You shot %s with the %s!\r", target, wpn->label);
    } else {
      prf("You shoot your %s blindly.\r", wpn->label);
    }
    send_or_discard_output(cur_player->chan);
    prf("%s just shot you with %s from %s!\r", (tvis) ? shooter : target, wname,
        describe_room_direction(tplr->room, cur_player->room));
    send_or_discard_output(tplr->chan);
    if (tvis) {
      prf("%s has been shot with %s!\r", target, wname);
      tell_near_room_except(tplr->room, tplr);
    }
    (*fire)(tplr, wpn->power);
  } else {
    /* a miss */
    if (svis && tvis) {
      prf("You missed...\r");
    } else {
      prf("You shoot your %s blindly.\r", wpn->label);
    }
    send_or_discard_output(cur_player->chan);
    prf("%s just missed you with %s from %s!\r", (tvis) ? shooter : target,
        wname, describe_room_direction(tplr->room, cur_player->room));
    send_or_discard_output(tplr->chan);
    if (tvis) {
      prf("%s was just missed by %s!\r", tplr, wname);
      tell_near_room_except(tplr->room, tplr);
    }
  }
  /* the shot costs charge; a gun overdrawn explodes */
  cur_player->charges[0] -= wpn->charge_step;
  if (cur_player->charges[0] < 0) {
    item_explodes(cur_player, 0);
  }
}

/*
A bomb held by a player goes off in his hand.  The item is looked up in
the player's item places (+0x43); a player who does not carry it gets
nothing (the routine returns 0).  The player is told (JUSTBOOM, with the
item's damage, item +0x22), the room hears of it (OTHRBOOM), and the blast
is spread: announce_explosion announces the explosion to the rooms in range and
blast_hurts_players hurts every player within range.  A timed event is then put
down for each of the six exits of the room that is not a solid wall (the
3-bit type of the exit word is not 0), so that the shock goes on through
them (add_timed_event, with drop_clean_rooms set while they are added).  The
armed bomb also opens an exit in the room, in the direction kept in the
item place's word (+0x4F).  At the end the item place is cleared and the
item's timer is released.  The routine returns 1 when the bomb went off.
Original address: 10:0CC5.
*/
int bomb_explodes_in_hand(/* a held bomb explodes                 */
                          struct player* plr, /*   the player who holds it */
                          int item) /*   the item number of the bomb        */
{
  int place, rmno;
  struct item* it;
  int i;

  rmno = plr->room->number; /* the room he stands in    */
  it = item_record(item);
  culprit_id = plr->char_id; /* the culprit of any kill  */
  place = place_of_item_in_list(plr->items, item);
  if (place < 0) {
    return (0);
  }
  prfmsg(JUSTBOOM, it, (int)it->power);
  send_or_discard_output(plr->chan);
  prfmsg(OTHRBOOM, it, plr);
  send_to_room_except(plr);
  announce_explosion(plr->room, it->power);
  blast_hurts_players(plr->room, it->power);
  drop_clean_rooms = 1;
  for (i = 0; i < 6; i++) {
    if (plr->room->exits[i].strength != 0) {
      add_timed_event(rmno, it->power, i, culprit_id);
    }
  }
  drop_clean_rooms = 0;
  if (sameas(it->label, "armed bomb")) {
    open_room_exit(plr->room, plr->charges[place]);
  }
  clear_item_slot(plr, place);
  release_timed_item(item);
  return (1);
}

/*
Hurts every player in the room of the current player, one after the other
along the room's list of players (room +0x14, next player +0x28), except
the player given.  Reached by nothing in the module.
Original address: 10:0E50.
*/
STATIC void
hurt_room_except(                     /* hurt all in the room but one         */
                 struct player* skip, /*   the player who is spared           */
                 int dmg)             /*   the damage                         */
{
  struct player* p;

  for (p = cur_player->room->first_player; p != NULL; p = p->next_in_room) {
    if (p != skip) {
      hurt_player(p, dmg);
    }
  }
}

/*
Hurts every player standing in a room, along the room's list of players.
Original address: 10:0EAE.
*/
STATIC void hurt_players_in_room(/* hurt all the players in a room       */
                                 struct room* rm, /*   the room */
                                 int dmg)         /*   the damage         */
{
  struct player* p;

  for (p = rm->first_player; p != NULL; p = p->next_in_room) {
    hurt_player(p, dmg);
  }
}

/*
The shock of an explosion.  Every player in the game (flag bit 0 of +0x2C)
whose room is in range of the room given is hurt: the damage is the power
of the blast less the distance from the room (room_distance), and nobody
is hurt by a blast that has died away to nothing.
Original address: 10:0EF1.
*/
STATIC void blast_hurts_players(/* hurt players near a blast            */
                                struct room* rm, /*   the room of the blast */
                                int power)       /*   the power of the blast       */
{
  int i, dmg;

  for (i = 0; i < slot_count; i++) {
    if (player_array[i].status.in_game &&
        rooms_share_number(player_array[i].room, rm)) {
      dmg = power - room_distance(player_array[i].room, rm);
      if (dmg > 0) {
        hurt_player(&player_array[i], dmg);
      }
    }
  }
}

/*
A bomb lying in a room goes off.  The item is looked up in the item
places of the room (+0x36); when the room does not hold it nothing
happens.  The room is told (ITMBOOM), the explosion is announced and
spread as in bomb_explodes_in_hand, and a timed event is put down for each open
exit.  An armed bomb also opens an exit of the room whose number it
remembers (the word of the place, +0x42).  The place is then cleared and
the item's timer released.
Original address: 10:0FAF.
*/
void bomb_explodes_in_room(/* a bomb lying in a room explodes      */
                           struct room* rm, /*   the room */
                           int item) /*   the item number of the bomb        */
{
  int place, rmno;
  struct item* it;
  int i;

  rmno = rm->number;
  it = item_record(item);
  place = place_of_item_in_list(rm->items, item);
  if (place < 0) {
    return;
  }
  prfmsg(ITMBOOM, it);
  send_to_room(rm);
  announce_explosion(rm, it->power);
  blast_hurts_players(rm, it->power);
  drop_clean_rooms = 1;
  for (i = 0; i < 6; i++) {
    if (rm->exits[i].strength != 0) {
      add_timed_event(rmno, it->power, i, culprit_id);
    }
  }
  drop_clean_rooms = 0;
  if (sameas(it->label, "armed bomb")) {
    rm = get_room_by_number(29, rmno);
    open_room_exit(rm, rm->charges[place]);
  }
  rm = get_room_by_number(30, rmno);
  clear_room_place(rm, place);
  release_timed_item(item);
}

/*
The activate, arm and engage commands.  An optional place number names the
item place (place_from_command_line), else place 0 is used.  What happens
depends on the kind of the item held there:
  kind 2   a spark: a delayed action of kind 2 is stored with the player's
           number, ten seconds of time, and the item turns into the next
           item number (the armed one); the word of the place keeps the
           slot of the action.  ITSARMED.
  kind 5   a jetpack: with charge left (the place word above 0) a delayed
           action of kind 5 is stored with the charge, the item turns into
           "jetpack (on)" and JETON is told; without charge JETHISS.
  kind 6   item_blows_up_in_hand arms it, and the item place is cleared.
  kind 8   a smoke bomb: smoke is started in the room for 30 seconds and
           the item place is cleared.
Any other kind is refused (tell_problems_message).  The slot of a delayed
action is the player's index in the player array (the pointer difference
divided by the record size, 131).
Original address: 10:1105.
*/
void activate_command(void) /* commands act, activate and arm       */
{
  int charge, slot;
  int place;
  int item;

  /* the item place named after the command, else the first one */
  if (margc > 1) {
    place = place_from_command_line(1);
  } else {
    place = 0;
  }
  item = cur_player->items[place];
  charge = cur_player->charges[place];
  switch (item_record(item)->kind) {
    case 2:
      /* a spark: the delayed action is its fuse (10 seconds) */
      slot = store_delayed_action(0, 2, (int)(cur_player - player_array), 0,
                                  cur_player->char_id, -1, 10);
      cur_player->items[place]++;
      cur_player->charges[place] = slot;
      prfmsg(ITSARMED, item_record(item));
      send_or_discard_output(cur_player->chan);
      break;
    case 5:
      /* a jetpack burns the charge it has left */
      if (charge > 0) {
        slot = store_delayed_action(0, 5, (int)(cur_player - player_array), 0,
                                    cur_player->char_id, charge, 10);
        cur_player->items[place] = item_number_of_name("jetpack (on)");
        cur_player->charges[place] = slot;
        prfmsg(JETON);
      } else {
        prfmsg(JETHISS);
      }
      send_or_discard_output(cur_player->chan);
      break;
    case 6:
      /* the kind that item_blows_up_in_hand arms and uses up */
      item_blows_up_in_hand(cur_player, place, 0);
      clear_item_slot(cur_player, place);
      break;
    case 8:
      /* a smoke bomb: smoke fills the room for 30 seconds */
      add_smoke_time(cur_player->room->number, 30);
      clear_item_slot(cur_player, place);
      break;
    default:
      /* any other kind cannot be switched on (sic: the tests below
         can never be true, the original keeps them) */
      tell_problems_message(cur_player->chan);
      item = -1;
      if (item == 0) {
        tell_problems_message(cur_player->chan);
      }
      if (item > 0) {
        cur_player->items[place] = item;
        cur_player->charges[place] = charge;
      }
  }
}

/*
The deactivate and disarm commands.  Only the item kinds -2 (an armed
spark, which cannot be stopped: STAYSON) and -5 (a jetpack that is on)
can be named.  A jetpack is switched off: its delayed action is cancelled
(the word of the place takes the result), the item turns back into
"jetpack", the player and the room are told (JETOFF, JETOFFD with his
pronoun) and, when he was holding himself up with it (player_would_fall), he
falls.  Any other kind is refused (NOSHUT).
Original address: 10:1373.
*/
void deactivate_command(void) /* commands deact, deactivate, disarm   */
{
  struct item* it;
  int place;

  if (margc > 1) {
    place = place_from_command_line(1);
  } else {
    place = 0;
  }
  it = item_record(cur_player->items[place]);
  switch (it->kind) {
    case -2:
      prfmsg(STAYSON);
      break;
    case -5:
      cur_player->charges[place] =
          cancel_delayed_action(cur_player->charges[place]);
      cur_player->items[place] = item_number_of_name("jetpack");
      prfmsg(JETOFF);
      send_or_discard_output(cur_player->chan);
      prfmsg(JETOFFD, cur_player, pronoun_words[cur_player->status.sex]);
      send_to_room_except(cur_player);
      if (player_would_fall(cur_player)) {
        player_falls(cur_player);
      }
      return;
    default:
      prfmsg(NOSHUT);
  }
  send_or_discard_output(cur_player->chan);
}

/*
Makes a copy of an item for a timed use.  A copy of the item whose number
is held in an item place of the current player, plus an increment (the
copy of the next number), is made in a free slot of the item table
(copy_item_to_free_slot).  When the slot has no number nothing is done and
0 is returned.  Otherwise the slot is given a timer (add_timer_slot, owner
minus the player's index in the player array) and, if that works, the
copy remembers its maker (+0x1A is the player's number) and its slot
number is returned.  Reached by nothing in the module.
Original address: 10:14EC.
*/
STATIC int copy_item_with_timer(/* make a timed copy of an item         */
                                int place, /*   the item place of the player */
                                int plus)  /*   added to the item number  */
{
  struct item* it;

  it = copy_item_to_free_slot(cur_player->items[place] + plus);
  if (it->number == 0) {
    return (0);
  }
  if (!add_timer_slot(it->number, -(int)(cur_player - player_array))) {
    return (0);
  }
  it->maker_id = cur_player->char_id;
  return (it->number);
}

/*
The sound of an explosion.  For the length of the call the current player
is the scratch record plr_buf, standing in the room given, and
announce_in_range (INFOUT) tells the players within range of that room
that an explosion was heard from there.  The real current player is then
put back.
Original address: 10:1582.
*/
STATIC void
announce_explosion(                 /* announce an explosion in a room      */
                   struct room* rm, /*   the room of the explosion          */
                   int power)       /*   the range of the sound             */
{
  plr_buf.next_in_room = cur_player; /* keep the real player */
  cur_player = &plr_buf;
  plr_buf.room = rm;
  announce_in_range(1, power, "You hear an explosion from");
  cur_player = plr_buf.next_in_room;
}

/*
The watch command.  With no name (or "?") it says whom the player is
watching: the player kept in +0x65, or NOWATCH.  With a name the player
must be able to see (room_is_visible, else CANTSEE) and the named player
must be in view (find_visible_player): then +0x65 is set to him, he and
the room are told (WATCHER, WATCHED, WATCHING).  An unknown name gives
NOTAROUN.
Original address: 10:15FF.
*/
void watch_command(void) /* command watch                        */
{
  if (margc == 1 || (margc == 2 && *margv[1] == '?')) {
    if (cur_player->watching != NULL) {
      prfmsg(YOUWATCH, cur_player->watching);
      send_or_discard_output(cur_player->chan);
      return;
    }
    prfmsg(NOWATCH);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (!room_is_visible(cur_player->room)) {
    prfmsg(CANTSEE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  rstrin();
  if ((cur_player->watching = find_visible_player(cur_player, margv[1])) !=
      NULL) {
    prfmsg(WATCHER, cur_player->watching);
    send_or_discard_output(cur_player->chan);
    prfmsg(WATCHED, cur_player);
    send_or_discard_output(cur_player->watching->chan);
    prfmsg(WATCHING, cur_player, cur_player->watching);
    send_to_room_except_two(cur_player->watching);
    return;
  }
  prfmsg(NOTAROUN, margv[1]);
  send_or_discard_output(cur_player->chan);
}

/*
The kick and punch commands.  The player named (or the one he is
watching, +0x65, when no name is given) must stand in the same room, and
the same protections apply as for shooting: a new character (bit 15 of
+0x2C) neither hits nor is hit, and an unranked player may not pick on a
ranked one nor the other way round (PICKONBG, PICKONLT).  The blow is
rolled against the two players' abilities (+0x21), with a bonus of 50
when the target is watching the kicker.  On a hit the players and the room
are told (KICKED, KICKER, KICKING), the roll left in roll_margin decides
whether the target is stunned (a second roll of ability +0x20 against
+0x22, then stun_player) and how hard he is hurt: 1 for a bad roll, 2
for one between 30 and 50, 3 for 50 and over.  A miss is told in the same
way (MISSKIKD, MISSKIKR, MISSKIKG).
Original address: 10:17AC.
*/
void kick_command(void) /* commands kick and punch              */
{
  struct player* target;
  int roll;

  /* the kicker's number is the attacker of any kill that follows */
  culprit_id = cur_player->char_id;
  if (margc == 1) {
    /* no name given: the player he is watching */
    if ((other_player = cur_player->watching) == NULL) {
      prfmsg(NOWATCH);
      send_or_discard_output(cur_player->chan);
      return;
    }
  } else {
    /* the name given after the command */
    rstrin();
    if ((other_player = find_visible_player(cur_player, margv[1])) == NULL) {
      prfmsg(NEARBY, margv[1]);
      send_or_discard_output(cur_player->chan);
      return;
    }
    parsin();
  }
  cur_player->attacks++; /* his command counter      */
  /* the target must stand in the same room */
  if (cur_player->room != other_player->room) {
    prfmsg(NEARBY, other_player);
    send_or_discard_output(cur_player->chan);
    return;
  }
  target = other_player;
  /* new characters are left alone, and leave others alone */
  if (cur_player->status.new_char) {
    prfmsg(NOFAIR);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (other_player->status.new_char) {
    prfmsg(NOTNICE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* a player without rank may not pick on a ranked one, nor back */
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      other_player->sec_level == 0 && cur_player->sec_level != 0) {
    prfmsg(PICKONBG);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      cur_player->sec_level == 0 && other_player->sec_level != 0) {
    prfmsg(PICKONLT);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* a target who is watching the kicker is easier to hit */
  if (target->watching == cur_player) {
    roll = 50;
  } else {
    roll = 0;
  }
  if (contest_roll_outcome(cur_player->dexterity, target->dexterity, roll)) {
    /* a hit */
    prepare_word_for_ing(0);
    prfmsg(KICKED, cur_player, margv[0]);
    send_or_discard_output(target->chan);
    roll = roll_margin;
    /* a second roll: ability +0x20 against +0x22; the target is
       stunned only if he is not already (+0x36 is the stun) */
    if (contest_roll_outcome(cur_player->strength, target->constitution, 0) &&
        target->stun == 0) {
      stun_player(target, cur_player->strength);
    }
    if (roll < 0) {
      hurt_player(target, 1);
    } else if (roll > 30 && roll < 50) {
      hurt_player(target, 2);
    } else if (roll >= 50) {
      hurt_player(target, 3);
    }
    prfmsg(KICKER, margv[0], target);
    send_or_discard_output(cur_player->chan);
    prfmsg(KICKING, cur_player, margv[0], target);
  } else {
    /* a miss */
    prfmsg(MISSKIKD, cur_player, margv[0]);
    send_or_discard_output(target->chan);
    prfmsg(MISSKIKR, target, margv[0]);
    send_or_discard_output(cur_player->chan);
    prfmsg(MISSKIKG, cur_player, margv[0], target);
  }
  send_to_room_except_two(target);
}

/*
Stuns a player.  The stun time is added to the player's stun counter
(+0x36; a command with access bit 4 is refused while it is not 0), the
player is told how long (STUN) and the text is sent to him.
Original address: 10:1BDC.
*/
STATIC void stun_player(/* stun a player                        */
                        struct player* plr, /*   the player stunned */
                        int ability) /*   the stun time added                */
{
  plr->stun += ability;
  prf("\r*** STUN %d\r", ability);
  send_or_discard_output(plr->chan);
}

/*
The attack and hit commands.  What happens depends on what the player
holds (item kind, +0x18): empty hands are a kick (kick_command), a firearm
(kind 1) is fired (shoot_command), anything else is swung at the target
(swing_weapon_at_target).
Original address: 10:1C0D.
*/
void attack_command(void) /* commands attack and hit              */
{
  switch (item_record(cur_player->items[0])->kind) {
    case 0:
      kick_command();
      break;
    case 1:
      shoot_command();
      break;
    default:
      swing_weapon_at_target();
  }
}

/*
Strikes the target with the weapon in the player's hand.  The target is
the player named (or the one he is watching, +0x65) and must stand in
the same room; the same protections apply as for kicking (NOFAIR, NOTNICE,
PICKONBG, PICKONLT).  With nothing in his hand the blow is a kick.  The
weapon's strength is +0x22 of a weapon (item kind 3), else 1.  The blow
is rolled against the two players' abilities (+0x21) with a bonus of 50
when the target is watching the attacker.  On a hit the players and the
room are told (CLUBBED, CLUBBER, CLUBBING), the target may be stunned
(ability +0x20 plus the weapon strength against +0x22) and is hurt: the
weapon strength, plus 1 for a roll over 30 and plus 3 for 50 and over.
The weapon may break: the attacker then holds the item that
item_number_by_chance gives for it.  A miss is told in the same way
(MISSCLBD, MISSCLBR, MISSCLBG).
Original address: 10:1C4D.
*/
STATIC void swing_weapon_at_target(void) /* swing the held weapon at a player */
{
  struct player* target;
  int roll, strength;
  struct item* weapon;

  /* the attacker's number is the attacker of any kill that follows */
  culprit_id = cur_player->char_id;
  if (margc == 1) {
    /* no name given: the player he is watching */
    if ((other_player = cur_player->watching) == NULL) {
      prfmsg(NOWATCH);
      send_or_discard_output(cur_player->chan);
      return;
    }
  } else {
    /* the name given after the command */
    rstrin();
    if ((other_player = find_visible_player(cur_player, margv[1])) == NULL) {
      prfmsg(NEARBY, margv[1]);
      send_or_discard_output(cur_player->chan);
      return;
    }
    parsin();
  }
  cur_player->attacks++; /* his command counter      */
  /* the target must stand in the same room */
  if (cur_player->room != other_player->room) {
    prfmsg(NEARBY, other_player);
    send_or_discard_output(cur_player->chan);
    return;
  }
  target = other_player;
  /* new characters are left alone, and leave others alone */
  if (cur_player->status.new_char) {
    prfmsg(NOFAIR);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (other_player->status.new_char) {
    prfmsg(NOTNICE);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* a player without rank may not pick on a ranked one, nor back */
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      other_player->sec_level == 0 && cur_player->sec_level != 0) {
    prfmsg(PICKONBG);
    send_or_discard_output(cur_player->chan);
    return;
  }
  if (cur_player->char_id != 0 && other_player->status.robot == 0 &&
      cur_player->sec_level == 0 && other_player->sec_level != 0) {
    prfmsg(PICKONLT);
    send_or_discard_output(cur_player->chan);
    return;
  }
  /* with nothing in his hand the blow is a kick */
  if (cur_player->items[0] == 0) {
    kick_command();
    return;
  }
  weapon = item_record(cur_player->items[0]);
  strength = (weapon->kind == 3) ? weapon->power : 1;
  /* a target who is watching the attacker is easier to hit */
  if (target->watching == cur_player) {
    roll = 50;
  } else {
    roll = 0;
  }
  prepare_word_for_ing(0);
  if (contest_roll_outcome(cur_player->dexterity, target->dexterity, roll)) {
    /* a hit */
    prfmsg(CLUBBED, cur_player, margv[0], add_article_to_name(weapon->label));
    send_or_discard_output(target->chan);
    roll = roll_margin;
    /* a second roll decides whether the target is stunned (not if
       he is already: +0x36 is the stun) */
    if (contest_roll_outcome(cur_player->strength + strength,
                             target->constitution, 0) &&
        target->stun == 0) {
      stun_player(target, cur_player->strength + strength);
    }
    if (roll <= 30) {
      hurt_player(target, strength);
    } else if (roll > 30 && roll < 50) {
      hurt_player(target, strength + 1);
    } else if (roll >= 50) {
      hurt_player(target, strength + 3);
    }
    prfmsg(CLUBBER, margv[0], target, weapon);
    send_or_discard_output(cur_player->chan);
    prfmsg(CLUBBING, cur_player, margv[0], target,
           add_article_to_name(weapon->label));
    send_to_room_except_two(target);
    /* the weapon may break */
    cur_player->items[0] = item_number_by_chance(weapon->number);
  } else {
    /* a miss */
    prfmsg(MISSCLBD, cur_player, margv[0], add_article_to_name(weapon->label));
    send_or_discard_output(target->chan);
    prfmsg(MISSCLBR, target, weapon);
    send_or_discard_output(cur_player->chan);
    prfmsg(MISSCLBG, cur_player, margv[0], target,
           add_article_to_name(weapon->label));
    send_to_room_except_two(target);
  }
}

/*
A blast comes through an exit of a room.  The wall or door in the way
takes the blow (exit_takes_blast), which returns the power that gets
through; with none, nothing more happens.  Otherwise the room behind the
exit explodes: its players are told, hurt by the power that came through,
the pending output is dropped (prfptr is set back to prfbuf) and a timed
event is put down for that room (room number, power, exit, and the culprit
of any kill in culprit_id) so that the blast goes on.  blast_sets_off_items
then works out the power that goes on from that room; with some left,
the explosion is announced, the players in range are hurt and a timed
event is put down for each exit of the first room (rm, as in the original)
that is not a solid wall.
Original address: 10:2144.
*/
void blast_through_exit(/* a blast passes through an exit       */
                        struct room* rm, /*   the room the blast comes from */
                        int power, /*   its power                          */
                        int dir)   /*   the exit it takes, 0-5             */
{
  int rmno;
  struct room* next;
  int left; /* the power through, then a counter    */

  rmno = rm->number;
  /* the exit takes its share; nothing through, nothing more to do */
  if ((left = exit_takes_blast(rm, power, dir)) == 0) {
    return;
  }
  /* the room behind the exit (found again by number through rm) */
  next = get_room_by_number(0x1F, get_room_by_number(0x20, rmno)->link[dir]);
  /* it explodes: tell and hurt its players, drop the output */
  prf("***\rThe room suddenly explodes!\r");
  send_to_room(next);
  hurt_players_in_room(next, left);
  prfptr = prfbuf;
  add_timed_event(next->number, left, dir, culprit_id);
  /* the power that goes on from there (dir is reused for it) */
  if ((dir = blast_sets_off_items(next, left)) == 0) {
    return;
  }
  announce_explosion(next, dir);
  blast_hurts_players(next, dir);
  /* a timed event for each exit that is not a solid wall */
  for (left = 0; left < 6; left++) {
    if (rm->exits[left].strength != 0) {
      add_timed_event(next->number, dir, left, culprit_id);
    }
  }
}

/*
A blast hits an exit of a room.  The exit word (+0x2A, six of them) holds
a 3-bit strength in bits 0-2: 0 is open space, 7 is no exit, anything
else a wall or door of that strength.  The function returns the power
that goes on through the exit.
 - Strength 0 lets the power less 1 through, or nothing when the power
   is less than 2.  Strength 7 lets nothing through.
 - Otherwise the strength is the field, less 1 when the opening field
   (the 2 bits at bit 5) is not 0.  Two rolls of 0-99 are made against a
   limit of 4 times the power less 10 times the strength.  The stuck bit
   is cleared.  When the damaged bit is clear and the first roll is
   under the limit, the strength goes down by one and the damaged bit is
   set (WALLBUCK).  If the exit is passable (exit_is_passable) the power
   drops by 3; else, when the second roll is under the limit, the wall is
   smashed to an open exit (opening 3, is_open set; WALLSPLT) and the
   power drops by the strength plus 1; else the power is lost.
 - The exit word is then copied to the room on the other side, the room
   at the place one step along the exit's axis (get_room_by_place) and
   the opposite exit (opposite_dir).  When the wall was smashed that
   room gets the link back to this one, and this room's link back to it.
Original address: 10:226C.
*/
STATIC int exit_takes_blast(/* a blast hits an exit of a room       */
                            struct room* rm, /*   the room */
                            int power,       /*   the power of the blast       */
                            int dir) /*   the exit 0-5                       */
{
  int limit, strength, said;
  int roll1, roll2;
  int pos[3];
  int rmno;
  struct room* other;
  struct exitbits saved;

  rmno = rm->number;
  strength = rm->exits[dir].strength;
  /* a solid wall lets a little through, no exit lets nothing */
  if (strength == 0) {
    return ((power - 2 < 0) ? 0 : power - 1);
  }
  if (strength == 7) {
    return (0);
  }
  /* the wall holds less when its 2-bit field is not 0 */
  if (rm->exits[dir].opening != 0) {
    strength--;
  }
  said = 0;
  limit = power * 4 - strength * 10;
  roll1 = rand() % 100;
  roll2 = rand() % 100;
  if (rm->exits[dir].stuck) {
    rm->exits[dir].stuck = 0;
  }
  /* the first roll weakens the wall by one step */
  if (!rm->exits[dir].damaged && roll1 < limit) {
    rm->exits[dir].strength = rm->exits[dir].strength - 1;
    rm->exits[dir].damaged = 1;
    prfmsg(WALLBUCK, dir_names[opposite_dir[dir]]);
    said = 1;
  }
  /* the blast passes a passable exit, or smashes the wall, or stops */
  if (exit_is_passable(rm, dir)) {
    power -= 3;
  } else if (roll2 < limit) {
    rm->exits[dir].opening = 3;
    rm->exits[dir].is_open = 1;
    rm->exits[dir].stuck = 0;
    prfmsg(WALLSPLT, dir_names[opposite_dir[dir]]);
    said = 2;
    power -= strength + 1;
  } else {
    power = 0;
  }
  if (power < 0) {
    power = 0;
  }
  /* the room on the other side gets the same exit word */
  saved = rm->exits[dir];
  pos[0] = rm->x;
  pos[1] = rm->y;
  pos[2] = rm->z;
  pos[dir / 2] += (dir % 2 == 0) ? 1 : -1;
  other = get_room_by_place(pos[0], pos[1], pos[2]);
  if (said != 0) {
    send_to_room(other);
  }
  other->exits[opposite_dir[dir]] = saved;
  /* a smashed wall links the two rooms in both directions */
  if (said == 2) {
    other->link[opposite_dir[dir]] = rmno;
    rmno = other->number;
    other = get_room_by_number(0x21, other->link[opposite_dir[dir]]);
    other->link[dir] = rmno;
  }
  return (power);
}

/*
Opens a new exit of a room.  An exit is free when its link is 0 and its
exit word reads "none" (type 7, state 0).  The exit is the direction asked
for when that one is free, otherwise a random one of the free exits; with
no free exit nothing happens.  The three coordinates of the room are
moved one step along the axis of the direction (the direction number
divided by 2, an even number plus one, an odd one minus one) and the exit
is opened (type 3, state 3, flag set).  When the room at the new place is
not found (create_room_at returns 0) the exit is put back to "none".
Original address: 10:2540.
*/
STATIC void open_room_exit(/* open a free exit of a room           */
                           struct room* rm, /*   the room */
                           int dir) /*   direction 0-5 asked for, else any  */
{
  int pos[3];
  int choices[6];
  int n = 0, i;

  /* collect the free exits; a busy asked-for direction is dropped */
  for (i = 0; i < 6; i++) {
    if (rm->link[i] == 0 && rm->exits[i].strength == 7 &&
        rm->exits[i].opening == 0) {
      choices[n++] = i;
    } else if (i == dir) {
      dir = -1;
    }
  }
  /* no free exit: nothing to open */
  if (n == 0) {
    return;
  }
  /* the asked direction, or a random free one */
  if (dir > 5 || dir < 0) {
    i = choices[rand() % n];
  } else {
    i = dir;
  }
  /* the place the exit leads to: one step along the direction's axis */
  pos[0] = rm->x; /* the room's x, y and z                  */
  pos[1] = rm->y;
  pos[2] = rm->z;
  pos[i / 2] += (i % 2 == 0) ? 1 : -1;
  /* open the exit */
  rm->exits[i].strength = 3;
  rm->exits[i].opening = 3;
  rm->exits[i].is_open = 1;
  /* no room there: close the exit again */
  if (create_room_at(pos[0], pos[1], pos[2]) == 0) {
    rm->exits[i].opening = 0;
    rm->exits[i].is_open = 0;
    rm->exits[i].strength = 7;
  }
}

/*
A rocket explodes in a room.  The flag event_running is set while the
blast is worked out.  The players of the room are told, the explosion is
announced and the players in range are hurt with a power of 12.  Then
every exit of the room but the one the rocket came through (dir) is
looked at: the room behind an open exit (link +0x1E) shakes with a power
of 10.  The rocket's own exit gets a timed event (power 0, flag
drop_clean_rooms set around it), the items that blow up in the room add to
the power (blast_sets_off_items), and what is left goes out through each open
exit as a timed event.  Note that rm is the room found by the last pass
of the loop (the original reuses its argument).
Original address: 10:2696.
*/
void rocket_explodes_in_room(/* a rocket explodes in a room          */
                             struct room* rm, /*   the room */
                             int dir) /*   the exit the rocket came through   */
{
  int rmno;
  int i, power;

  rmno = rm->number;
  power = 0;
  event_running = 1;
  prf("A rocket just exploded!\r");
  send_to_room(rm);
  announce_explosion(rm, 12);
  blast_hurts_players(rm, 12);
  /* the rooms behind the other open exits feel it too */
  for (i = 0; i < 6; i++) {
    if (i != dir) {
      if ((rm = get_room_by_number(34, rmno))->exits[i].strength != 0 &&
          rm->link[i] != 0) {
        blast_hurts_players(get_room_by_number(35, rm->link[i]), 10);
      }
    }
  }
  /* the rocket's own exit gets a timed event of power 0 */
  if (rm->exits[dir].strength != 0) {
    drop_clean_rooms = 1;
    add_timed_event(rm->number, power, dir, culprit_id);
    drop_clean_rooms = 0;
  }
  /* power added by the items that blow up in the room */
  if ((power = blast_sets_off_items(rm, 12)) != 0) {
    announce_explosion(rm, power);
    blast_hurts_players(rm, power);
    for (i = 0; i < 6; i++) {
      if (rm->exits[i].strength != 0) {
        add_timed_event(rm->number, power, i, culprit_id);
      }
    }
  }
  event_running = 0;
}

/*
A mine in a room goes off.  The item place of the room that holds the
item "mine" is looked for; with none nothing happens.  The place is
emptied, the room is told (MINEXPL), the explosion is announced and the
players of the room are hurt with 25.  The items that blow up in the room
add to the power (blast_sets_off_items); with some power the explosion is
announced again, the players in range are hurt and a timed event goes out
through each open exit.
Original address: 10:2818.
*/
void mine_explodes_in_room(/* a mine explodes in a room            */
                           struct room* rm) /*   the room */
{
  int place;
  int i, power;

  event_running = 1;
  if ((place = place_of_named_item(rm->items, "mine")) >= 0) {
    clear_room_place(rm, place);
    prfmsg(MINEXPL);
    send_to_room(rm);
    announce_explosion(rm, 2);
    hurt_players_in_room(rm, 25);
    if ((power = blast_sets_off_items(rm, 25)) != 0) {
      announce_explosion(rm, power);
      blast_hurts_players(rm, power);
      for (i = 0; i < 6; i++) {
        if (rm->exits[i].strength != 0) {
          add_timed_event(rm->number, power, i, culprit_id);
        }
      }
    }
  }
  event_running = 0;
}

/*
An item lying in a room explodes (the timed event of a bomb or a rocket,
called by INFTIME).  The item in item place "place" of the room is told to
the room (ITMBOOM), its damage (item +0x22) plus the power the other
items in the room add is announced and hurts the players in range, and a
timed event goes out through each open exit (drop_clean_rooms set around
them).  An armed bomb also opens an exit of the room, the direction
given; the place is then emptied.
Original address: 10:290F.
*/
void item_blows_up_in_room(/* an item in a room explodes           */
                           struct room* rm, /*   the room */
                           int place, /*   the item place of the room         */
                           int dir)   /*   the exit an armed bomb opens       */
{
  int power;
  struct item* it;
  int dmg;
  register int i, rmno; /* explicit: the only form that fits    */

  rmno = rm->number;
  it = item_record(rm->items[place]);
  prfmsg(ITMBOOM, it);
  send_to_room(rm);
  power = (dmg = it->power) + blast_sets_off_items(rm, dmg);
  announce_explosion(rm, power);
  blast_hurts_players(rm, power);
  drop_clean_rooms = 1;
  for (i = 0; i < 6; i++) {
    if (rm->exits[i].strength != 0) {
      add_timed_event(rmno, power, i, culprit_id);
    }
  }
  drop_clean_rooms = 0;
  if (sameas(it->label, "armed bomb")) {
    open_room_exit(get_room_by_number(29, rmno), dir);
  }
  rm = get_room_by_number(30, rmno);
  clear_room_place(rm, place);
}

/*
An item carried by a player explodes (the timed event of a bomb, called by
INFTIME and by the activate command).  The item in item place "place" of
the player is told to him (JUSTBOOM), to the others in the room (OTHRBOOM),
the damage plus the power the other items add is announced and hurts the
players in range, and a timed event goes out through each open exit.  An
armed bomb opens an exit of the player's room, the direction given.  The
place is then cleared.
Original address: 10:2A3A.
*/
void item_blows_up_in_hand(/* a carried item explodes              */
                           struct player* plr, /*   the player who carries it */
                           int place, /*   the item place of the player       */
                           int dir)   /*   the exit an armed bomb opens       */
{
  int rmno;
  struct item* it;
  int power, i;

  rmno = plr->room->number;
  it = item_record(plr->items[place]);
  prfmsg(JUSTBOOM, it);
  send_or_discard_output(plr->chan);
  prfmsg(OTHRBOOM, it, plr);
  send_to_room_except(plr);
  power = it->power + blast_sets_off_items(plr->room, it->power);
  announce_explosion(plr->room, power);
  blast_hurts_players(plr->room, power);
  drop_clean_rooms = 1;
  for (i = 0; i < 6; i++) {
    if (plr->room->exits[i].strength != 0) {
      add_timed_event(rmno, power, i, culprit_id);
    }
  }
  drop_clean_rooms = 0;
  if (sameas(it->label, "armed bomb")) {
    open_room_exit(plr->room, dir);
  }
  clear_item_slot(plr, place);
}

/*
Works out the power the items in a room add to a blast.  Only a blast of
power over 5 sets them off.  Each of the six item places of the room (+0x36)
is looked at: an item with bit 2 of its flags (+0x1C, a signed 1-bit field)
set adds its damage (+0x22, a signed byte) to the total, ITMBOOM tells the
room, and the place is emptied.  Returns the total.
Original address: 10:2B8F.
*/
STATIC int blast_sets_off_items(/* the power the items of a room add    */
                                struct room* rm, /*   the room */
                                int power)       /*   the power of the blast       */
{
  struct item* it;
  int total = 0;
  int i;

  if (power > 5) {
    for (i = 0; i < 6; i++) {
      if ((it = item_table + rm->items[i])->props.sets_off) {
        total += it->power;
        prfmsg(ITMBOOM, it);
        send_to_room(rm);
        clear_room_place(rm, i);
      }
    }
  }
  return (total);
}

/*
Marks the end of the code of this object.  It does nothing.
Original address: 10:2C21.
*/
void EXPORT endinfcomb(void) /* marker: end of INFCOMB's code        */
{}
