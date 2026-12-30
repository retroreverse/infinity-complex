/***************************************************************************
 *                                                                         *
 *   INFDATA.C                                                             *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the variables the other objects share.  The    *
 *   file holds the direction names, the pronouns, the formats of a list   *
 *   of names, the rank names and a few other texts, followed by the       *
 *   counters and record buffers the game keeps for the players and the    *
 *   room being worked on.  There is no code in this file.                 *
 *                                                                         *
 **************************************************************************/

#define INFDATA_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

/*
The direction names, in the order of the six exits of a room.
*/
char* dir_names[6] = {/* offset 0000 */
                      "north", "south", "east", "west", "ceiling", "floor"};

/*
The short direction names, as typed by a player.
*/
char* dir_short[6] = {/* offset 0018 */
                      "north", "south", "east", "west", "up", "down"};

/*
The opposite of each direction: north/south, east/west, ceiling/floor.
*/
char opposite_dir[6] = {1, 0, 3, 2, 5, 4}; /* offset 0030 */

/*
The heading of a list of the things on the floor, and a one-letter text.
*/
char* floor_texts[2] = {/* offset 0036 */
                        "On the floor are: \r", "N"};

/*
The names of two fixed things in a room.
*/
char* wall_names[2] = {/* offset 003E */
                       "Eternalloy walls", "Force fields"};

/*
The pronouns: his, her, its.
*/
char* pronoun_words[3] = {/* offset 0046 */
                          "his", "her", "its"};

/*
The formats of a list of names, for none to six names.
*/
char* list_formats[7] = {/* offset 0052 */
                         "None",
                         "%s",
                         "%s and %s",
                         "%s, %s, and %s",
                         "%s, %s, %s, and %s",
                         "%s, %s, %s, %s, and %s",
                         "%s, %s, %s, %s, %s, and %s"};

/*
The names of the fixed things in the rooms.
*/
char* fixture_names[11] = {/* offset 006E */
                           "Nothing",
                           "Computer terminal",
                           "Yellow-painted floor",
                           "Medical console",
                           "Reactor controls",
                           "Velvet painting of Elvis                         ",
                           "Bust of Beethoven                              ",
                           "Shelves",
                           "Ceiling fan",
                           "Security console",
                           "Large sign"};

/*
The rank names.  The last literal runs on into the next one, a
comma missing in the original; the text is kept as it was.
(sic)
*/
char* rank_names[6] = {/* offset 009A */
                       "Citizen", "Lieutenant", "Captain",
                       "Major",   "Colonel",    "GeneralPhilosopher-King"};

/*
The text printed when a command cannot be done.
*/
char* problems_text = "There are problems with doing that.\r"; /* offset 00B2 */

/*
The variables below are not set at start-up; the compiler lays them out
in reverse order of declaration, so the highest offset comes first.
*/
/* 25:01CA the player array: a far pointer to one record per slot, from
   alcmem (2:02CB) */
struct player* player_array;
/* 25:01C6 the current player, a pointer into the player array */
struct player* cur_player;
/* 25:01C2 the other player, a pointer into the player array */
struct player* other_player;
/* 25:013F a player record buffer (the record of ELWICPLY.DAT) */
struct player plr_buf;
/* 25:013E the phase, 0 to 3, that the midnight clean-up (2:119B) steps */
char midnight_phase;
/* 25:013D 1 while a blast adds its timed events: the room cache then
   drops an unchanged room first (get_free_cache_room) */
char drop_clean_rooms;
/* 25:013B the number of player slots, nterms + 20 */
int slot_count;
int cmd_access;      /* 25:0139 access bits, command */
int high_room;       /* 25:0137 highest room number */
int goal_room;       /* 25:0135 the robots' goal room */
int team_size;       /* 25:0133 most members of a team */
int integrate_level; /* 25:0131 level to integrate */
int noloiter_area_a; /* 25:012F first no-loiter area */
int noloiter_area_b; /* 25:012D second no-loiter area */
int culprit_id;      /* 25:012B who caused the harm */
/* 25:00C6 a room record buffer (the record of ELWICRMS.DAT) */
struct room room_buf;
int newest_room;   /* 25:00C4 newest room, free exit */
int previous_room; /* 25:00C2 the one before it */
/* 25:00BE the 29 room type names, 25 bytes each (alcmem at 2:0468) */
char* room_type_names;
int shipment_pos[3]; /* 25:00B8 x, y, z of shipment */
int shipment_room;   /* 25:00B6 room of the shipment */
