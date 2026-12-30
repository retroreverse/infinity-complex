/***************************************************************************
 *                                                                         *
 *   INFRCO.C                                                              *
 *                                                                         *
 *   iNfInItY CoMpLeX 6.04: the room cache.  The module keeps the rooms    *
 *   it has read from the room file in memory, up to a fixed number at a   *
 *   time, and throws out the room that has not been used for the longest  *
 *   time when a new one has to be read.  The file also holds the checksum *
 *   of a room record and a table of 30 area effects (smoke, dark).        *
 *                                                                         *
 **************************************************************************/

#define INFRCO_OWNER /* this file defines the shared data    */

#include "gcomm.h"
#include "majorbbs.h"
#include "inf.h"
#include "elwic.h"

STATIC struct room* get_free_cache_room(void);
STATIC void stamp_cache_entry(struct room* rm);
STATIC void set_room_flags(struct room* rm);
STATIC int room_checksum(int slot);

/*
0000  The table of the CRC-16 checksum (polynomial 0x1021, the CCITT
form, the bits taken from the high end), one word for each value of
the byte that is shifted out.  Used by the routine at 5:18A8, which
adds up the 101 bytes of a room record.
*/
unsigned int crc16_table[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7, 0x8108,
    0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF, 0x1231, 0x0210,
    0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6, 0x9339, 0x8318, 0xB37B,
    0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE, 0x2462, 0x3443, 0x0420, 0x1401,
    0x64E6, 0x74C7, 0x44A4, 0x5485, 0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE,
    0xF5CF, 0xC5AC, 0xD58D, 0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6,
    0x5695, 0x46B4, 0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D,
    0xC7BC, 0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B, 0x5AF5,
    0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12, 0xDBFD, 0xCBDC,
    0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A, 0x6CA6, 0x7C87, 0x4CE4,
    0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41, 0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD,
    0xAD2A, 0xBD0B, 0x8D68, 0x9D49, 0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13,
    0x2E32, 0x1E51, 0x0E70, 0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A,
    0x9F59, 0x8F78, 0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E,
    0xE16F, 0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E, 0x02B1,
    0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256, 0xB5EA, 0xA5CB,
    0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D, 0x34E2, 0x24C3, 0x14A0,
    0x0481, 0x7466, 0x6447, 0x5424, 0x4405, 0xA7DB, 0xB7FA, 0x8799, 0x97B8,
    0xE75F, 0xF77E, 0xC71D, 0xD73C, 0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657,
    0x7676, 0x4615, 0x5634, 0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9,
    0xB98A, 0xA9AB, 0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882,
    0x28A3, 0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92, 0xFD2E,
    0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9, 0x7C26, 0x6C07,
    0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1, 0xEF1F, 0xFF3E, 0xCF5D,
    0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8, 0x6E17, 0x7E36, 0x4E55, 0x5E74,
    0x2E93, 0x3EB2, 0x0ED1, 0x1EF0};

/*
0200  The table of the CRC-32 checksum (polynomial 0xEDB88320, the
bits taken from the low end), one long for each value of a byte.  No
code of the module reads it (probably a table kept beside the
CRC-16 table and never used).
*/
unsigned long crc32_table[256] = {
    0x00000000L, 0x77073096L, 0xEE0E612CL, 0x990951BAL, 0x076DC419L,
    0x706AF48FL, 0xE963A535L, 0x9E6495A3L, 0x0EDB8832L, 0x79DCB8A4L,
    0xE0D5E91EL, 0x97D2D988L, 0x09B64C2BL, 0x7EB17CBDL, 0xE7B82D07L,
    0x90BF1D91L, 0x1DB71064L, 0x6AB020F2L, 0xF3B97148L, 0x84BE41DEL,
    0x1ADAD47DL, 0x6DDDE4EBL, 0xF4D4B551L, 0x83D385C7L, 0x136C9856L,
    0x646BA8C0L, 0xFD62F97AL, 0x8A65C9ECL, 0x14015C4FL, 0x63066CD9L,
    0xFA0F3D63L, 0x8D080DF5L, 0x3B6E20C8L, 0x4C69105EL, 0xD56041E4L,
    0xA2677172L, 0x3C03E4D1L, 0x4B04D447L, 0xD20D85FDL, 0xA50AB56BL,
    0x35B5A8FAL, 0x42B2986CL, 0xDBBBC9D6L, 0xACBCF940L, 0x32D86CE3L,
    0x45DF5C75L, 0xDCD60DCFL, 0xABD13D59L, 0x26D930ACL, 0x51DE003AL,
    0xC8D75180L, 0xBFD06116L, 0x21B4F4B5L, 0x56B3C423L, 0xCFBA9599L,
    0xB8BDA50FL, 0x2802B89EL, 0x5F058808L, 0xC60CD9B2L, 0xB10BE924L,
    0x2F6F7C87L, 0x58684C11L, 0xC1611DABL, 0xB6662D3DL, 0x76DC4190L,
    0x01DB7106L, 0x98D220BCL, 0xEFD5102AL, 0x71B18589L, 0x06B6B51FL,
    0x9FBFE4A5L, 0xE8B8D433L, 0x7807C9A2L, 0x0F00F934L, 0x9609A88EL,
    0xE10E9818L, 0x7F6A0DBBL, 0x086D3D2DL, 0x91646C97L, 0xE6635C01L,
    0x6B6B51F4L, 0x1C6C6162L, 0x856530D8L, 0xF262004EL, 0x6C0695EDL,
    0x1B01A57BL, 0x8208F4C1L, 0xF50FC457L, 0x65B0D9C6L, 0x12B7E950L,
    0x8BBEB8EAL, 0xFCB9887CL, 0x62DD1DDFL, 0x15DA2D49L, 0x8CD37CF3L,
    0xFBD44C65L, 0x4DB26158L, 0x3AB551CEL, 0xA3BC0074L, 0xD4BB30E2L,
    0x4ADFA541L, 0x3DD895D7L, 0xA4D1C46DL, 0xD3D6F4FBL, 0x4369E96AL,
    0x346ED9FCL, 0xAD678846L, 0xDA60B8D0L, 0x44042D73L, 0x33031DE5L,
    0xAA0A4C5FL, 0xDD0D7CC9L, 0x5005713CL, 0x270241AAL, 0xBE0B1010L,
    0xC90C2086L, 0x5768B525L, 0x206F85B3L, 0xB966D409L, 0xCE61E49FL,
    0x5EDEF90EL, 0x29D9C998L, 0xB0D09822L, 0xC7D7A8B4L, 0x59B33D17L,
    0x2EB40D81L, 0xB7BD5C3BL, 0xC0BA6CADL, 0xEDB88320L, 0x9ABFB3B6L,
    0x03B6E20CL, 0x74B1D29AL, 0xEAD54739L, 0x9DD277AFL, 0x04DB2615L,
    0x73DC1683L, 0xE3630B12L, 0x94643B84L, 0x0D6D6A3EL, 0x7A6A5AA8L,
    0xE40ECF0BL, 0x9309FF9DL, 0x0A00AE27L, 0x7D079EB1L, 0xF00F9344L,
    0x8708A3D2L, 0x1E01F268L, 0x6906C2FEL, 0xF762575DL, 0x806567CBL,
    0x196C3671L, 0x6E6B06E7L, 0xFED41B76L, 0x89D32BE0L, 0x10DA7A5AL,
    0x67DD4ACCL, 0xF9B9DF6FL, 0x8EBEEFF9L, 0x17B7BE43L, 0x60B08ED5L,
    0xD6D6A3E8L, 0xA1D1937EL, 0x38D8C2C4L, 0x4FDFF252L, 0xD1BB67F1L,
    0xA6BC5767L, 0x3FB506DDL, 0x48B2364BL, 0xD80D2BDAL, 0xAF0A1B4CL,
    0x36034AF6L, 0x41047A60L, 0xDF60EFC3L, 0xA867DF55L, 0x316E8EEFL,
    0x4669BE79L, 0xCB61B38CL, 0xBC66831AL, 0x256FD2A0L, 0x5268E236L,
    0xCC0C7795L, 0xBB0B4703L, 0x220216B9L, 0x5505262FL, 0xC5BA3BBEL,
    0xB2BD0B28L, 0x2BB45A92L, 0x5CB36A04L, 0xC2D7FFA7L, 0xB5D0CF31L,
    0x2CD99E8BL, 0x5BDEAE1DL, 0x9B64C2B0L, 0xEC63F226L, 0x756AA39CL,
    0x026D930AL, 0x9C0906A9L, 0xEB0E363FL, 0x72076785L, 0x05005713L,
    0x95BF4A82L, 0xE2B87A14L, 0x7BB12BAEL, 0x0CB61B38L, 0x92D28E9BL,
    0xE5D5BE0DL, 0x7CDCEFB7L, 0x0BDBDF21L, 0x86D3D2D4L, 0xF1D4E242L,
    0x68DDB3F8L, 0x1FDA836EL, 0x81BE16CDL, 0xF6B9265BL, 0x6FB077E1L,
    0x18B74777L, 0x88085AE6L, 0xFF0F6A70L, 0x66063BCAL, 0x11010B5CL,
    0x8F659EFFL, 0xF862AE69L, 0x616BFFD3L, 0x166CCF45L, 0xA00AE278L,
    0xD70DD2EEL, 0x4E048354L, 0x3903B3C2L, 0xA7672661L, 0xD06016F7L,
    0x4969474DL, 0x3E6E77DBL, 0xAED16A4AL, 0xD9D65ADCL, 0x40DF0B66L,
    0x37D83BF0L, 0xA9BCAE53L, 0xDEBB9EC5L, 0x47B2CF7FL, 0x30B5FFE9L,
    0xBDBDF21CL, 0xCABAC28AL, 0x53B39330L, 0x24B4A3A6L, 0xBAD03605L,
    0xCDD70693L, 0x54DE5729L, 0x23D967BFL, 0xB3667A2EL, 0xC4614AB8L,
    0x5D681B02L, 0x2A6F2B94L, 0xB40BBE37L, 0xC30C8EA1L, 0x5A05DF1BL,
    0x2D02EF8DL};

/*
0600  Set to 1 while a room is being made by the shipment routine
(5:16C7) and back to 0 afterwards; the room maker (5:10D1) then leaves
the editing bookkeeping alone.
*/
int making_room = 0;

/*
0602  How many of the 30 entries of the table at 0616 have been used:
one more than the highest entry in use (5:0E65).
*/
int effect_count = 0;

/*
0604  The clock of the room cache: each room taken into the cache gets
the current value in its entry (+2) and the clock is advanced; it
starts at 1 and skips 0 when it wraps round, so that 0 can mean
"never used".
*/
unsigned int cache_clock = 1;

/*
The uninitialised variables, highest address first (the compiler
lays them out in the reverse order of declaration).
*/
struct area_effect { /* a 3-byte entry of the table at 0616  */
  int area;          /*   +0, 0 means the entry is free      */
  char effect;       /*   +2, 0 smoke, 1 dark (5:0F3C)       */
};

struct area_effect area_effects[30]; /* 0616 */
BTVFILE* room_file;                  /* 0612 the room file ELWICRMS.DAT      */
struct room* room_cache;             /* 060E the cached rooms, 101 bytes each */
unsigned int cache_size;             /* 060C how many rooms the cache holds  */

struct slot { /* a 5-byte entry of the table at 0608  */
  int crc;    /*   +0, checksum of the room when read */
  int stamp;  /*   +2, the clock when last used       */
  char state; /*   +4, 0 free to replace, 1 holds a   */
              /*       timed item, 2 has players in it*/
};
struct slot* cache_slots; /* 0608 one entry for each cached room  */
int unused_0606;          /* 0606 a word that no code uses */

/*
Marker that opens the code of this object; it does nothing.
Original address: 5:0000.
*/
void EXPORT startinfrco(void) /* marker: start of this object         */
{}

/*
Not called by anything in this release.  A debugging aid for the room
cache: prints the cache (for each entry the room number and the clock value
of its last use, as "room:stamp"), sends the text to the current player
(his channel is at +0x3B of the player record), and hands back the
addresses of the clock and of the cache size together with the cache
itself.
Original address: 5:0008.
*/
STATIC struct room*
print_room_cache(              /* list the room cache                  */
                 int** clockp, /*   gets the address of the clock      */
                 unsigned int** sizep) /*   gets the address of the size */
{
  unsigned int i; /* cache entry                          */

  for (i = 0; i < cache_size; i++) {
    /* the room number (+0x00) and the clock value of its last use */
    prf("%d:%d ", room_cache[i].number, cache_slots[i].stamp);
  }
  prf("\r");
  /* the channel of the player, +0x3B */
  send_or_discard_output(cur_player->chan);
  *clockp = &cache_clock;
  *sizep = &cache_size;
  return (room_cache);
}

/*
Gets a room by its number (key 0 of the room file).  Looks in the cache
first and reads the room from the room file into a free cache entry when it
is not there.  The caller's code (kind) says who asks and is only printed
when the room cannot be read; -1 means "return NULL quietly".  After a read
the entry is registered with the clock (stamp_cache_entry), the room's dark and
smoky flags are worked out (set_room_flags) and item places that hold no valid
item number are cleared.
Original address: 5:008E.
*/
struct room* get_room_by_number(/* get the room with this number        */
                                int kind, /*   who asks (printed on an error) */
                                int number) /*   the room number */
{
  int rc;          /* result of the file read              */
  int* key;        /* key for the file read: the number    */
  struct room* rm; /* the room                             */
  int i;           /* item place                           */

  setbtv(room_file);
  rm = find_cached_room_by_number(number);
  if (rm == NULL) {
    /* not cached: take a cache entry and read the room into it */
    rm = get_free_cache_room();
    key = &number;
    rc = obtbtv(rm, key, 0, 5);
    if (rc == 0) {
      /* the room is not in the file (or not readable) */
      if (kind != -1) {
        catastro("IC:NO ROOM %d Errno %d\r", number, kind);
      } else {
        return (NULL);
      }
    }
    stamp_cache_entry(rm);
    set_room_flags(rm);

    /* clear item places (+0x36, six item numbers) that hold a */
    /* number outside the item table (item_count items) */
    for (i = 0; i < 6; i++) {
      if (rm->items[i] < 0 || rm->items[i] >= item_count) {
        rm->items[i] = 0;
      }
    }
  }
  return (rm);
}

/*
Gets a room by its place: x, y and z (+0x02, +0x04, +0x06 of the room,
key 1 of the room file).  Looks in the cache first, then looks for the room
in the room file; if there is one it is read into a free cache entry and
set up as get_room_by_number does.  Returns NULL when there is no room at that
place.
Original address: 5:017E.
*/
struct room* get_room_by_place(       /* get the room at x, y, z              */
                               int x, /*   x                                  */
                               int y, /*   y                                  */
                               int z) /*   z                                  */
{
  int xyz[3];      /* key 1 of the room file: x, y, z      */
  int* key;        /* points at the key                    */
  int rc;          /* result of the file query             */
  struct room* rm; /* the room                             */
  int i;           /* item place                           */

  setbtv(room_file); /* use the room file */
  xyz[0] = x;
  xyz[1] = y;
  xyz[2] = z;
  rm = find_cached_room_by_place(x, y, z);
  if (rm == NULL) {
    key = xyz;
    rc = qrybtv(key, 1, 55); /* is there a room at x, y, z? */
    if (rc == 0) {
      return (NULL);
    }
    rm = get_free_cache_room();
    getbtv(rm, key, 1, 5);
    stamp_cache_entry(rm);
    set_room_flags(rm);

    /* clear item places (+0x36, six item numbers) that hold a */
    /* number outside the item table (item_count items) */
    for (i = 0; i < 6; i++) {
      if (rm->items[i] < 0 || rm->items[i] >= item_count) {
        rm->items[i] = 0;
      }
    }
  }
  return (rm);
}

/*
Called when a room has just been read into the cache entry rm.  Empties the
room's list of players (+0x14, which is never saved), stamps the entry with
the clock, advances the clock, and records the room's checksum so that a
later change can be seen.  When the clock wraps round to 0 the stamps of
the used entries are all brought down by the smallest one so that their
order is kept and the clock can start again at 1.
Original address: 5:027F.
*/
STATIC void stamp_cache_entry(/* a room has been read into the cache  */
                              struct room* rm) /*   the cache entry */
{
  unsigned int min; /* smallest stamp in use                */
  int slot;         /* the entry of rm                      */
  unsigned int i;   /* cache entry                          */

  min = 32000;
  slot = rm - room_cache; /* the entry's number in the cache */
  rm->first_player = NULL;
  cache_slots[slot].stamp = cache_clock++;
  if (cache_clock == 0) {
    cache_clock = 1;
    for (i = 0; i < cache_size; i++) {
      if (room_cache[i].number != 0) {
        if (cache_slots[i].stamp < min) {
          min = cache_slots[i].stamp;
        }
      }
    }
    for (i = 0; i < cache_size; i++) {
      if (room_cache[i].number != 0) {
        cache_slots[i].stamp -= min;
      }
    }
  }
  cache_slots[slot].crc = room_checksum(slot); /* checksum of the room */
}

/*
Finds a cache entry for a room that is about to be read.  In order of
preference: an entry that holds no room; (when drop_clean_rooms is 1) a room
with no players in it that has not changed since it was read; the room not
used for the longest time that has no players in it and no timed item;
the oldest room that has no players.  If every room has players the cache
is made 5 rooms bigger, every player's room pointer is moved to the new
copy, and the search starts again.  A room that has changed is first saved
to the room file.  Returns the entry.  The state of an entry (the byte at
+4) is set on the way: 0 free to replace, 1 the room holds a timed item,
2 the room has players in it.
Original address: 5:036B.
*/
STATIC struct room* get_free_cache_room(
    void) /* find a cache entry to read a room in */
{
  unsigned int stamp;     /* smallest stamp found so far          */
  struct room* old_rooms; /* the cache before it was grown        */
  struct slot* old_slots; /* the entries before they were grown   */
  int best;               /* the entry chosen, -1 for none        */
  int i;                  /* cache entry, then player             */
  int k;                  /* item place                           */
  int crc;                /* checksum of a room now               */

  best = -1;
  stamp = 0xFFFF;

  /* an entry with no room in it is the best */
  for (i = 0; i < cache_size; i++) {
    if (room_cache[i].number == 0) {
      return (&room_cache[i]);
    }
    cache_slots[i].state = 0;
  }

  /* a room with no players that is still the same as in the file */
  /* (same checksum) can be thrown away without saving */
  if (drop_clean_rooms == 1) {
    for (i = 0; i < cache_size; i++) {
      if (room_cache[i].first_player == NULL) {
        crc = room_checksum(i);
        if (cache_slots[i].crc == crc) {
          return (&room_cache[i]);
        }
      }
    }
  }

  /* mark the rooms that must not be thrown out (players: +0x14, */
  /* timed items: item kind below 0 at +0x18) and pick the oldest of */
  /* the others */
  for (i = 0; i < cache_size; i++) {
    if (room_cache[i].first_player != NULL) {
      cache_slots[i].state = 2;
    } else {
      for (k = 0; k < 6; k++) {
        if (item_table[room_cache[i].items[k]].kind < 0) {
          cache_slots[i].state = 1;
          break;
        }
      }
      if (k == 6) {
        if (cache_slots[i].stamp < stamp) {
          stamp = cache_slots[i].stamp;
          best = i;
        }
      }
    }
  }

  /* every room holds a timed item or players: take the oldest room */
  /* with no players, timed items or not */
  if (best < 0) {
    for (i = 0; i < cache_size; i++) {
      if (cache_slots[i].state < 2) {
        if (cache_slots[i].stamp < stamp) {
          stamp = cache_slots[i].stamp;
          best = i;
        }
      }
    }
  }

  if (best < 0) {
    /* every room has players: make the cache 5 rooms bigger */
    old_rooms = room_cache;
    old_slots = cache_slots;
    room_cache = (struct room*)alcmem((cache_size + 5) * sizeof(struct room));
    setmem(room_cache, (cache_size + 5) * sizeof(struct room), 0);
    cache_slots = (struct slot*)alcmem((cache_size + 5) * sizeof(struct slot));
    setmem(cache_slots, (cache_size + 5) * sizeof(struct slot), 0);
    movmem(old_rooms, room_cache, cache_size * sizeof(struct room));
    movmem(old_slots, cache_slots, cache_size * sizeof(struct slot));
    cache_size += 5;

    /* the players in the game point into the old cache with their */
    /* room pointer (+0x32): move them (bit 0 of +0x2C: in the game) */
    for (i = 0; i < slot_count; i++) {
      if (player_array[i].status.in_game) {
        player_array[i].room = room_cache + (player_array[i].room - old_rooms);
      }
    }
    galfree(old_rooms);
    galfree(old_slots);
    return (get_free_cache_room());
  }

  /* the room chosen has changed since it was read: save it first, */
  /* as an update when the file has the room, else as a new record */
  crc = room_checksum(best);
  if (cache_slots[best].crc != crc) {
    setbtv(room_file);
    if (qrybtv(&room_cache[best], 0, 55)) {
      getbtv(NULL, &room_cache[best], 0, 5);
      updbtv(&room_cache[best]);
    } else {
      insbtv(&room_cache[best]);
    }
    rstbtv();
  }
  return (&room_cache[best]);
}

/*
The cache pointer is declared again here (the original's source does it
too: from here on the compiler reaches it through a segment register, as
if it were a variable of another file).  It is the same variable.
*/
extern struct room* room_cache;

/*
Finds a room in the cache by its number (+0x00 of the room).  Returns NULL
when it is not cached.  Room number 0 is never a real room: asked for it,
the function returns the first cache entry that holds a room, and when
there is none it reports "IC FIND 0!" (catastro) and goes on to look for
an entry whose number is 0, the first empty one.
Original address: 5:0704.
*/
struct room* find_cached_room_by_number(/* find a cached room by number */
                                        int number) /*   the room number */
{
  int i; /* cache entry                          */

  if (number == 0) {
    for (i = 0; i < cache_size && room_cache[i].number == 0; i++) {
    }
    if (i == cache_size) {
      catastro("IC FIND 0!\n");
    } else {
      return (room_cache + i);
    }
  }
  for (i = 0; i < cache_size && room_cache[i].number != number; i++) {
  }
  if (i == cache_size) {
    return (NULL);
  }
  return (room_cache + i);
}

/*
Makes the room cache when the game starts: one room for each player slot
(slot_count of them), all zero, with a table of 5-byte entries (checksum,
stamp, state) beside it.  The cache grows later (get_free_cache_room).
Original address: 5:0795.
*/
void make_room_cache(void) /* make the room cache                  */
{
  cache_size = slot_count;
  room_cache = (struct room*)alcmem(cache_size * sizeof(struct room));
  setmem(room_cache, cache_size * sizeof(struct room), 0);
  cache_slots = (struct slot*)alcmem(cache_size * sizeof(struct slot));
  setmem(cache_slots, cache_size * sizeof(struct slot), 0);
}

/*
Writes every cached room back to the room file.  Item places (+0x36) that
hold a timed item (an item kind at +0x18 below 0, except -11) are emptied
first.  A room is written by finding its record in the file (the read goes
into a scratch copy) and then updating it with the cached room; if the
record is not found the program is stopped with a message.
Original address: 5:0811.
*/
void save_room_cache(void) /* save the room cache                  */
{
  int rc;           /* result of the file read              */
  int* key;         /* the room number, the file key        */
  int kind;         /* kind of an item                      */
  struct room copy; /* the record read back from the file   */
  int i;            /* cache entry                          */
  int k;            /* item place                           */

  setbtv(room_file);
  for (i = 0; i < cache_size; i++) {
    for (k = 0; k < 6; k++) {
      if ((kind = item_table[room_cache[i].items[k]].kind) < 0 && kind != -11) {
        room_cache[i].items[k] = 0;
      }
    }
    if (room_cache[i].number != 0) {
      key = &room_cache[i].number;
      rc = obtbtv(&copy, key, 0, 5);
      if (rc == 0) {
        catastro("IC: CAN'T SAVE %d %d %d", *key, room_cache[i].number, i);
      }
      updbtv(&room_cache[i]);
    }
  }
}

/*
Finds a cached room by its place (+0x02, +0x04, +0x06 of the room).  Returns
NULL when no cached room is at x, y, z.
Original address: 5:0930.
*/
struct room* find_cached_room_by_place(/* find a cached room by x, y, z */
                                       int x, /*   x */
                                       int y, /*   y */
                                       int z) /*   z */
{
  int i; /* cache entry                          */

  for (i = 0; i < cache_size; i++) {
    if (room_cache[i].number > 0 && room_cache[i].x == x &&
        room_cache[i].y == y && room_cache[i].z == z) {
      return (room_cache + i);
    }
  }
  return (NULL);
}

/*
Clears the "already described" mark (bit 0x4000 of the flag word at +0x18)
of every cached room.
Original address: 5:09B5.
*/
STATIC void clear_described_marks(
    void) /* clear the mark of every cached room  */
{
  int i; /* cache entry                          */

  for (i = 0; i < cache_size; i++) {
    room_cache[i].flag_bits &= ~0x4000;
  }
}

/*
True (1) when the room is within sight of the player: it shares a number
with the player's room (rooms_share_number), or the player's room is the
one that one of the first four exits of the room (+0x1E, north to west)
leads to and that exit can be passed.  Otherwise 0.
Original address: 5:09E3.
*/
int room_in_sight_of_player(/* can the player see this room?        */
                            struct player* plr, /*   the player */
                            struct room* rm)    /*   the room    */
{
  int i; /* exit                                 */

  if (rooms_share_number(rm, plr->room)) {
    return (1);
  }
  for (i = 0; i < 4; i++) {
    if (plr->room->number == rm->link[i] && exit_passable_or_drop(rm, i)) {
      return (1);
    }
  }
  return (0);
}

/*
Counts the players in a room (the list through +0x14 of the room and +0x28
of the players).
Original address: 5:0A49.
*/
int count_players_in_room(/* count the players in a room          */
                          struct room* rm) /*   the room */
{
  struct player* plr; /* a player in the list                 */
  int cnt;            /* players counted                      */

  cnt = 0;
  for (plr = rm->first_player; plr != NULL; plr = plr->next_in_room) {
    cnt++;
  }
  return (cnt);
}

/*
Tells the current player who is in a room: "A is here (23).", "A and B are
here (23).", "A, B, and C are here (23)."  The text after the names is
given by the caller (where).  A smoky or dark room is told as "There is
smoke ..." or "It is dark ...".  Returns the number of people named.
Original address: 5:0A81.
*/
STATIC int tell_who_is_in_room(/* tell who is in a room                */
                               struct room* rm, /*   the room */
                               char* where) /*   where it is, e.g. " here" */
{
  struct player* plr; /* the player being named               */
  int n;              /* players in the room                  */
  int i;              /* player counter                       */

  if (rm->flag_bits & 0x8000) {
    prf("There is smoke%s.\r", where);
    return (0);
  }
  if (rm->flag_bits & 1) {
    prf("It is dark%s.\r", where);
    return (0);
  }
  n = count_players_in_room(rm);
  if (n != 0) {
    plr = rm->first_player;
    switch (n) {
      case 1:
        prf("%s is", plr);
        break;
      case 2:
        prf("%s and %s are", plr, plr->next_in_room);
        break;
      default:
        for (i = 1; i < n;) {
          prf("%s, ", plr);
          i++;
          plr = plr->next_in_room;
        }
        prf("and %s are", plr);
        break;
    }
    prf("%s (%d).\r", where, rm->number);
  }
  return (n);
}

/*
Tells the current player who can be seen from the room rm: the people in
rm itself, in the cached rooms that share a number with it (told with the
direction, and "far" when they are more than one step away) and in the
rooms beside it by the four compass exits.  The flag 0x4000 of a room
(+0x18) marks it as told already.  The player is taken out of the list of
his own room while it is done so that he is not named, then put back at
the head of the list.  Says "There are no other people in sight" when
nobody was named.
Original address: 5:0B86.
*/
void show_people_in_sight(/* tell who is in sight                 */
                          struct room*
                              rm) /*   the room the player looks from     */
{
  struct room* nrm;   /* a room beside rm                     */
  char dist[6];       /* "far " or empty                      */
  struct player* plr; /* walks the list of the room           */
  int cnt;            /* people named                         */
  int i;              /* cache entry, then exit               */

  cnt = 0;
  plr = NULL;
  clear_described_marks();

  /* take the player out of the list of his room (the room is at */
  /* +0x32 of the player, the head of its list at +0x14 of the room, */
  /* the next player of the list at +0x28 of a player) */
  if (cur_player->room->first_player == cur_player) {
    cur_player->room->first_player = cur_player->next_in_room;
  } else {
    for (plr = cur_player->room->first_player; plr->next_in_room != cur_player;
         plr = plr->next_in_room) {
    }
    plr->next_in_room = cur_player->next_in_room;
  }

  /* the player's room is not told twice: mark it, tell rm, mark rm */
  cur_player->room->flag_bits |= 0x4000;
  cnt += tell_who_is_in_room(rm, " here");
  rm->flag_bits |= 0x4000;

  /* the other cached rooms that share a number with rm */
  for (i = 0; i < cache_size; i++) {
    if (rooms_share_number(rm, &room_cache[i])) {
      if (!(room_cache[i].flag_bits & 0x4000)) {
        room_cache[i].flag_bits |= 0x4000;
        if (room_distance(rm, &room_cache[i]) > 1) {
          strcpy(dist, "far ");
        } else {
          dist[0] = '\0';
        }
        cnt += tell_who_is_in_room(
            &room_cache[i],
            spr(" %s%s", dist, describe_room_direction(rm, &room_cache[i])));
      }
    }
  }

  /* the rooms beside rm by the four compass exits */
  for (i = 0; i < 4; i++) {
    if (exit_passable_or_drop(rm, i)) {
      if ((nrm = find_cached_room_by_number(rm->link[i])) != NULL &&
          !(nrm->flag_bits & 0x4000)) {
        cnt += tell_who_is_in_room(nrm, spr(" %s", dir_names[i]));
      }
    }
  }

  /* put the player back at the head of the list of his room */
  cur_player->next_in_room = cur_player->room->first_player;
  cur_player->room->first_player = cur_player;
  if (cnt == 0) {
    prf("There are no other people in sight\r");
  }
}

/* From here on the code reaches the room cache with a segment fixup.  The  */
/* declaration is repeated so that this part checks on its own.             */
extern struct room* room_cache;

/*
Adds an entry to the table of area effects (16:0616, 30 entries of an area
number and an effect).  The effect is 0 for smoke and 1 for darkness (see
refresh_area_flags).  Uses the first free entry (area 0); when none is
left in the used part of the table the used count is raised.  Returns 1,
or 0 when all 30 entries are taken.
Original address: 5:0E65.
*/
int add_area_effect(           /* add an effect to an area             */
                    int num,   /*   the area number                    */
                    char kind) /*   0 smoke, 1 dark                    */
{
  int i; /* table entry                          */

  for (i = 0; i < effect_count && area_effects[i].area != 0; i++) {
  }
  if (i == 30) {
    return (0); /* the table is full        */
  }
  area_effects[i].area = num;
  area_effects[i].effect = kind;
  if (i == effect_count) {
    effect_count++;
  }
  return (1);
}

/*
Takes an effect away from an area: finds the entry with this area number
and effect and frees it (area 0).  Returns 1, or 0 when there was no such
entry.
Original address: 5:0EB5.
*/
int remove_area_effect(           /* take an effect from an area          */
                       int num,   /*   the area number                    */
                       char kind) /*   0 smoke, 1 dark                    */
{
  int i; /* table entry                          */

  for (i = 0; i < effect_count &&
              (area_effects[i].area != num || area_effects[i].effect != kind);
       i++) {
  }
  if (i == effect_count) {
    return (0);
  }
  area_effects[i].area = 0;
  return (1);
}

/*
Tells whether an area has an effect: 1 when the table holds an entry with
this area number and effect, else 0.
Original address: 5:0EFF.
*/
int area_has_effect(           /* does the area have this effect?      */
                    int num,   /*   the area number                    */
                    char kind) /*   0 smoke, 1 dark                    */
{
  int i; /* table entry                          */

  for (i = 0; i < effect_count; i++) {
    if (area_effects[i].area == num && area_effects[i].effect == kind) {
      return (1);
    }
  }
  return (0);
}

/*
Brings the smoke and dark bits of the cached rooms of an area up to date.
The bits are worked out from the table of area effects (smoke gives 0x8000
of the room's flag word at +0x18, dark gives 0x0001), then every cached
room that has the area number in one of its two words at +0x08 and +0x0A
gets its old bits replaced by them.
Original address: 5:0F3C.
*/
void refresh_area_flags(         /* refresh the flags of an area's rooms */
                        int num) /*   the area number                    */
{
  int flags; /* the smoke and dark bits of the area  */
  int i;     /* table entry, then cached room        */
  int j;     /* which of the room's two area words   */

  flags = 0;
  for (i = 0; i < effect_count; i++) {
    if (area_effects[i].area == num) {
      if (area_effects[i].effect == 0) {
        flags |= 0x8000;
      }
      if (area_effects[i].effect == 1) {
        flags |= 1;
      }
    }
  }

  /* every used cached room (number at +0x00 not 0) that has the area */
  for (i = 0; i < cache_size; i++) {
    if (room_cache[i].number != 0) {
      for (j = 0; j < 2 && room_cache[i].area[j] != num; j++) {
      }
      if (j < 2) {
        room_cache[i].flag_bits &= 0x7FFE;
        room_cache[i].flag_bits |= flags;
      }
    }
  }
}

/*
Works out the smoke and dark bits of a room that has just been read: the
effects of the (up to two) areas it belongs to (words +0x08 and +0x0A),
as in refresh_area_flags.  A room that belongs to no area is smoky when one
of its six item places holds an item of kind -8, and any room is smoky
while a smoke timer runs in it.
Original address: 5:0FF2.
*/
STATIC void set_room_flags(/* set the smoke and dark bits          */
                           struct room* rm) /*   the room */
{
  int i;     /* which of the two area words          */
  int flags; /* the bits found                       */
  int j;     /* table entry, then item place         */
  int n;     /* how many area words are not 0        */

  n = 0;
  flags = 0;
  for (i = 0; i < 2; i++) {
    if (rm->area[i] != 0) {
      n++;
      for (j = 0; j < effect_count; j++) {
        if (area_effects[j].area == rm->area[i]) {
          if (area_effects[j].effect == 0) {
            flags |= 0x8000;
          }
          if (area_effects[j].effect == 1) {
            flags |= 1;
          }
        }
      }
    }
  }
  rm->flag_bits &= 0x7FFE;
  rm->flag_bits |= flags;

  /* no area: smoke when an item of kind -8 (+0x18 of the item) lies in */
  /* one of the six places (+0x36) of the room */
  if (n == 0) {
    for (j = 0; j < 6 && item_record(rm->items[j])->kind != -8; j++) {
    }
    if (j < 6) {
      rm->flag_bits |= 0x8000;
    }
  }
  if (room_has_smoke_timer(rm)) {
    rm->flag_bits |= 0x8000;
  }
}

/*
Makes a new room at x, y, z and puts it in the room file.  Returns 0 when
a room is there already.  The new record takes the number after the last
one of the file (the file is read for its last record by key 0), has no
players, items or area, and every exit is made "none" (first field 7).  For
each of the six directions (x up and down, y up and down, z up and down)
the room next to it is looked for: when there is one, its exit word is
copied, the two rooms are linked with each other (the opposite direction is
opposite_dir of the direction) and an exit that was "none" there is made
an open one.  Direction numbers over 3 (up and down) set the bit 0x1000 of
the new room's flag word.  One time in twenty the room gets the kind byte
(+0x0D) 3.  Unless a game editor is active (culprit_id) or the shipment
routine is running (making_room), the room becomes the newest room (kept in
newest_room, the one before it in previous_room; the old one gets its kind
byte cleared) and has kind 0x1C.  Last it is inserted in the file.
Original address: 5:10D1.
*/
int create_room_at(       /* make a room at x, y, z               */
                   int x, /*   x                                  */
                   int y, /*   y                                  */
                   int z) /*   z                                  */
{
  int xyz[3];         /* key 1 of the room file: x, y, z      */
  struct room* adj;   /* the room beside the new one          */
  struct exitbits ex; /* exit word of an exit nobody uses     */
  int i;              /* direction, then area word            */

  setbtv(room_file);
  ex.strength = 7;
  ex.opening = 0;
  ex.is_open = 0;
  ex.damaged = 0;
  ex.stuck = 0;
  ex.locked = 0;
  ex.b7_8 = 0;
  xyz[0] = x;
  xyz[1] = y;
  xyz[2] = z;
  if (qrybtv(xyz, 1, 55)) {
    return (0); /* there is a room there    */
  }

  /* read the last room of the file and start the new one from it */
  getbtv(&room_buf, NULL, 0, 13);
  movmem(xyz, &room_buf.x, 6);
  room_buf.number++;      /* the room number, +0x00  */
  room_buf.kind = 0;      /* the room kind           */
  room_buf.flag_bits = 0; /* the flag word           */
  room_buf.unk_0x1A = 0;
  for (i = 0; i < 2; room_buf.area[i++] = 0) {
  }
  room_buf.wall_style = 0;
  for (i = 0; i < 6; i++) {
    room_buf.items[i] = 0; /* no item in the place    */
    room_buf.fixtures[i] = 0;

    /* the room one step away in direction i: even directions go up, */
    /* odd ones down, along x (0, 1), y (2, 3) or z (4, 5) */
    xyz[0] = room_buf.x;
    xyz[1] = room_buf.y;
    xyz[2] = room_buf.z;
    xyz[i / 2] += (i % 2 == 0) ? 1 : -1;
    if ((adj = get_room_by_place(xyz[0], xyz[1], xyz[2])) != NULL) {
      if (adj->exits[opposite_dir[i]].strength == 7 &&
          adj->exits[opposite_dir[i]].opening == 0) {
        adj->exits[opposite_dir[i]].strength = 6;
        adj->exits[opposite_dir[i]].opening = 3;
        adj->exits[opposite_dir[i]].is_open = 1;
      }
      room_buf.exits[i] = adj->exits[opposite_dir[i]];
      room_buf.link[i] = adj->number;
      if (i > 3) {
        room_buf.flag_bits |= 0x1000;
      }
      adj->link[opposite_dir[i]] = room_buf.number;
    } else {
      room_buf.exits[i] = ex;
      room_buf.link[i] = 0;
    }
  }
  if (rand() % 100 < 5) {
    room_buf.fixtures[0] = 3;
  }
  if (culprit_id == 0 && making_room == 0) {
    if (previous_room != newest_room) {
      adj = get_room_by_number(8, previous_room);
      adj->kind = 0;
    }
    previous_room = newest_room;
    newest_room = room_buf.number;
    room_buf.kind = 28;
    room_buf.owner = 0;
    room_buf.claimer_id = 0;
  }
  insbtv(&room_buf);
  if (making_room == 0) {
    choose_wanted_item();
  }
  return (1);
}

/*
Reads the room with the given number into the room buffer room_buf (from
the cache when it is there, else from the file) and then goes on through
exit dir, room after room, as long as the exit is open to walk through
(exit_is_passable) and at most count times.  Returns the number of the room
the buffer holds at the end.
Original address: 5:1417.
*/
int follow_exits(           /* walk through a line of exits         */
                 int num,   /*   the room to start from             */
                 int dir,   /*   the direction, 0 to 5              */
                 int count) /*   how many steps at most             */
{
  int i; /* steps taken                          */

  i = 0;
  setbtv(room_file);
  if (find_cached_room_by_number(num) != NULL) {
    movmem(find_cached_room_by_number(num), &room_buf, 101);
  } else {
    obtbtv(&room_buf, &num, 0, 5);
  }
  while (i < count) {
    if (exit_is_passable(&room_buf, dir) == 0) {
      break;
    }
    i++;

    /* the room at the end of the exit: its number is at +0x1E+dir */
    if (find_cached_room_by_number(room_buf.link[dir]) != NULL) {
      movmem(find_cached_room_by_number(room_buf.link[dir]), &room_buf, 101);
    } else {
      obtbtv(&room_buf, &room_buf.link[dir], 0, 5);
    }
  }
  return (room_buf.number);
}

/*
Reads the room file backwards from its last record for the first room of
kind 0 or 0x1C (+0x13) that has at least one exit left unused, and returns
that room from the cache (get_room_by_number).  The loop has no end test of
its own: it relies on finding such a room (sic).
Original address: 5:14DC.
*/
struct room* last_room_with_free_exit(
    void) /* the last room with an unused exit    */
{
  setbtv(room_file);
  getbtv(&room_buf, NULL, 0, 13);
  while ((room_buf.kind != 0 && room_buf.kind != 28) ||
         !count_missing_exits(&room_buf)) {
    getbtv(&room_buf, NULL, -1, 7);
  }
  return (get_room_by_number(9, room_buf.number));
}

/*
Counts the exits of a room that are "none": those whose exit word has 7 in
its first three bits.
Original address: 5:154F.
*/
int count_missing_exits(/* count the unused exits               */
                        struct room* rm) /*   the room */
{
  int count; /* unused exits found                   */
  int i;     /* direction                            */

  count = 0;
  for (i = 0; i < 6; i++) {
    if (rm->exits[i].strength == 7) {
      count++;
    }
  }
  return (count);
}

/*
The command "radar" followed by a direction word (command table access 8).
Needs the right in bit 3 of the player's word at +0x69, else says there is
no table (NOTABLE).  Starting at the room the player stands in (its x, y, z
at +0x02) it steps along the axis of the direction and prints "RADAR: "
and, for each step, the number of the room found there, or 0 when there is
none, until five steps in a row found no room.  With a wrong number of
words it tells the problem message instead (and sends no prompt).
Original address: 5:157D.
*/
void radar_command(void) /* command: radar                       */
{
  int key[3];       /* key 1 of the room file: x, y, z      */
  int axis;         /* 0 x, 1 y, 2 z                        */
  int delta;        /* 1 up the axis, -1 down it            */
  register int run; /* steps in a row without a room        */
  int k;            /* the direction, then the file result  */

  run = 0;
  if (cur_player->abilities.radar) {
    if (margc == 2 && (k = direction_from_word(1)) >= 0) {
      setbtv(room_file);
      prf("RADAR: ");
      movmem(&cur_player->room->x, key, 6);
      axis = k / 2;
      delta = (k % 2 != 0) ? -1 : 1;
      while (run < 5) {
        k = obtbtv(&room_buf, key, 1, 5);
        prf("%d ", k ? room_buf.number : 0);
        if (k == 0) {
          run++;
        } else {
          run = 0;
        }
        key[axis] += delta;
      }
      prf("\r");
    } else {
      tell_problems_message(cur_player->chan);
      return;
    }
  } else {
    prfmsg(NOTABLE);
  }
  send_or_discard_output(cur_player->chan);
}

/*
Called when a parts shipment is made (parts_shipment_made).  Takes the room
of the last shipment (shipment_room, or the newest room newest_room the
first time), picks one of its exits that is unused and has no room behind
it (any direction when there is none) and makes a room six steps away in
that direction, at x, y, z rounded down to even numbers, stepping on until
no room is there.  The room is made with the room maker while making_room
is set, then each of its six item places gets item 6, and its number is
kept in shipment_room.
Original address: 5:16C7.
*/
void make_shipment_room(void) /* make the room of a shipment          */
{
  int axis;        /* 0 x, 1 y, 2 z                        */
  int delta;       /* 6 up the axis, -6 down it            */
  struct room* rm; /* the room of the last shipment        */
  int exits[6];    /* the directions with a free exit      */
  int n;           /* free exits found, then the direction */
  int i;           /* direction, then item place           */

  n = 0;
  setbtv(room_file);
  rm = get_room_by_number(49,
                          (shipment_room == 0) ? newest_room : shipment_room);
  for (i = 0; i < 6; i++) {
    if (rm->link[i] == 0 && rm->exits[i].strength == 7) {
      exits[n++] = i;
    }
  }
  if (n != 0) {
    n = exits[rand() % n];
  } else {
    n = rand() % 6;
  }

  /* shipment_pos is the x, y, z being tried; the even position is */
  /* kept by taking off the remainder of a division by 2 */
  movmem(&rm->x, shipment_pos, 6);
  shipment_pos[0] -= shipment_pos[0] % 2;
  shipment_pos[1] -= shipment_pos[1] % 2;
  axis = n / 2;
  delta = (n % 2 != 0) ? -6 : 6;
  do {
    shipment_pos[axis] += delta;
  } while (qrybtv(shipment_pos, 1, 55));
  making_room = 1;
  create_room_at(shipment_pos[0], shipment_pos[1], shipment_pos[2]);
  making_room = 0;
  rm = get_room_by_place(shipment_pos[0], shipment_pos[1], shipment_pos[2]);
  for (i = 0; i < 6; i++) {
    rm->items[i] = 6; /* item 6 in each place    */
  }
  shipment_room = rm->number;
}

/*
Gives the address of the room cache (16:060E).
Original address: 5:1892.
*/
struct room* get_room_cache(void) /* where the cached rooms are           */
{
  return (room_cache);
}

/*
The CRC-16 checksum (the table at 16:0000, polynomial 0x1021) of the 101
bytes of the cached room with this index, starting from 0.
Original address: 5:18A8.
*/
STATIC int room_checksum(          /* checksum of a cached room            */
                         int slot) /*   the cache entry                    */
{
  unsigned char c;  /* the byte being added                 */
  unsigned char* p; /* walks over the room                  */
  unsigned int crc; /* the checksum so far                  */
  unsigned int i;   /* bytes done                           */

  crc = 0;
  i = 0;
  p = (unsigned char*)&room_cache[slot];
  while (i < 101) {
    c = *p;
    crc = crc16_table[(crc >> 8) & 0xFF] ^ (crc << 8) ^ c;
    i++;
    p++;
  }
  return (crc);
}

/*
Fills a room with smoke.  Marks it smoky (0x8000 of +0x18) if it was not
already, tells the people in it (AREASMOK), then does the same for every
other cached room that is not yet smoky and shares one of its two area
words (+0x08, +0x0A, when not 0) with the room.
Original address: 5:190D.
*/
void start_area_smoke(/* smoke fills a room and its area      */
                      struct room* rm) /*   the room */
{
  unsigned int i; /* cached room                          */

  if (!(rm->flag_bits & 0x8000)) {
    rm->flag_bits |= 0x8000;
    prfmsg(AREASMOK);
    send_to_room(rm);
  }
  for (i = 0; i < cache_size; i++) {
    if (room_cache[i].number != 0 && room_cache[i].number != rm->number) {
      if ((!(room_cache[i].flag_bits & 0x8000) && rm->area[0] != 0 &&
           (rm->area[0] == room_cache[i].area[0] ||
            rm->area[0] == room_cache[i].area[1])) ||
          (rm->area[1] != 0 && !(room_cache[i].flag_bits & 0x8000) &&
           (rm->area[1] == room_cache[i].area[0] ||
            rm->area[1] == room_cache[i].area[1]))) {
        prfmsg(AREASMOK);
        send_to_room(&room_cache[i]);
        room_cache[i].flag_bits |= 0x8000;
      }
    }
  }
}

/*
Clears the smoke of the cached rooms that are smoky (0x8000 of +0x18) but
have no smoke timer running any more, and tells the people in them
(THINSMOK).
Original address: 5:1A73.
*/
void thin_out_smoke(void) /* smoke thins out where no timer runs  */
{
  unsigned int i; /* cached room                          */

  for (i = 0; i < cache_size; i++) {
    if (!room_has_smoke_timer(&room_cache[i]) &&
        (room_cache[i].flag_bits & 0x8000)) {
      prfmsg(THINSMOK);
      send_to_room(&room_cache[i]);
      room_cache[i].flag_bits &= 0x7FFF;
    }
  }
}

/*
Not called by anything in this release.  A timing loop: works out the
CRC-16 checksum of the first 101 bytes of the room cache 100 x 1000 times
(the author's test of the speed of the checksum, probably).  The result is
not kept.
Original address: 5:1B0D.
*/
STATIC void time_room_checksum(void) /* time the checksum                    */
{
  unsigned char c;  /* the byte being added                 */
  unsigned char* p; /* walks over the first room            */
  unsigned int crc; /* the checksum so far                  */
  register int i;   /* bytes done                           */
  register int a;   /* outer count, 100                     */
  register int b;   /* inner count, 1000                    */

  for (a = 0; a < 100; a++) {
    for (b = 0; b < 1000; b++) {
      crc = 0;
      i = 0;
      p = (unsigned char*)room_cache;
      while (i < 101) {
        c = *p;
        crc = crc16_table[(crc >> 8) & 0xFF] ^ (crc << 8) ^ c;
        i++;
        p++;
      }
    }
  }
}

/*
Marker that closes the code of this object; it does nothing.
Original address: 5:1B80.
*/
void EXPORT endinfrco(void) /* marker: end of this object           */
{}
