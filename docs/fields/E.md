Worker E: 1:75AE to 1:92F2 (`src/wap/E_rooms.c`)
=================================================

> These are the conversion's working notes, written while everything still had offset names
> (`sub_1_9dea`, `g_29a6`, `f1c`...), and before the source files were renamed. [docs/NAMES.md](../NAMES.md)
> gives the real name of each. Where a note and the comments in `src/wap/wap.h` or `src/game/data.h`
> disagree, the comments are the later, checked reading.

(a) Functions
-------------

| Address | Name | Prototype | What it does |
|---|---|---|---|
| 1:75AE | WAP_CheckCollisions | `int16_t (WAP *w)` | Collisions between sprite classes (1 vs 0/2 box-box; 4 point vs 1; 3 point vs 0/2; 5 box vs 0/2/1): damage, hit points, behaviour switch, score. Returns 1 |
| 1:82C4 | WAP_InitRooms | `BOOL (WAP *w, int16_t arg)` | Clears the 256 room records; current room 0xFFFF |
| 1:8314 | WAP_LoadRooms | `uint16_t (WAP *w, LPCSTR path)` | Loads MICRO1.RMP; returns the room count or 0 |
| 1:86D6 | WAP_SetObjectProc | `BOOL (WAP *w, WAPPROC proc, uint16_t type)` | Sets the sprite-making procedure for object type 1..255 |
| 1:8716 | WAP_SpawnObject | `WAPSPRITE *(WAP *w, uint16_t n)` | Makes the sprite for object n (1-based) of the current room via sub_1_432e and copies the object into it |
| 1:89E2 | WAP_SpawnRoomObjects | `int16_t (WAP *w)` | WAP_SpawnObject for every object of the current room; returns how many |
| 1:8A4E | WAP_StoreObject | `BOOL (WAP *w, WAPSPRITE *spr)` | Writes an object-made sprite (f20 & 0x2000) back to its object record (if f20 & 2) |
| 1:8BAC | WAP_StoreAllObjects | `int16_t (WAP *w)` | WAP_StoreObject on all w->f85da sprites; returns the sum |
| 1:8BFC | WAP_SetRoom | `BOOL (WAP *w, uint16_t room)` | Sets the current room (1-based): under-room layer, a pattern per tile, draws all patterns, sub_1_03f0(w,1,2) |
| 1:8E04 | WAP_ChangeRoom | `BOOL (WAP *w, uint16_t room)` | Same, but only tiles differing from the current room get a pattern. The game calls it when the player leaves by an edge |
| 1:9084 | WAP_DrawRoomLayer | `BOOL (WAP *w, uint16_t room)` | Patterns for every tile of a room and draws all patterns; no room change, no page flip. Used for a room's f0c "under" room |
| 1:9222 | WAP_GetRoomUp | `int16_t (WAP *w)` | Current room's f04 (game: player y < -6) |
| 1:9256 | WAP_GetRoomDown | `int16_t (WAP *w)` | f06 (player y > 0x146) |
| 1:928A | WAP_GetRoomRight | `int16_t (WAP *w)` | f08 (player x > 0x201) |
| 1:92BE | WAP_GetRoomLeft | `int16_t (WAP *w)` | f0a (player x < 0) |

The directions are confirmed by the callers at 2:6CDA-2:6DF9 (each then calls WAP_ChangeRoom).

(b) Fields
----------

WAP context:

| Offset | C type | Meaning |
|---|---|---|
| 0104 | `WAPIMAGE images[256]` | images[n].f00 (-1 none), .f04 width, .f06 height checked against the tile size |
| 2624 | `int16_t` | set to 1 after a room is set: "page needs showing/dirty"? |
| 4BAE | `uint16_t` | number of patterns in use (pattern list length) |
| 4BB2 | `WAPPAT *` | the pattern list (40 KB buffer, 0x28-byte records) |
| 4BB8 | `uint16_t` | rooms loaded (count) |
| 4BBA | `uint16_t` | current room, 1-based; 0 or 0xFFFF none |
| 4BBC | `uint16_t` | tile height (20) |
| 4BBE | `uint16_t` | tile width (32) |
| 4BC0 | `int16_t` | map left (0) |
| 4BC2 | `int16_t` | map top (0) |
| 4BC4 | `uint16_t` | map rows (16) |
| 4BC6 | `uint16_t` | map columns (16) |
| 4BC8 | `int16_t` | WAP_InitRooms' argument |
| 4BCA | `WAPPROC f4bca[255]` | per object type (1..255), the procedure that makes its sprite (far code pointers; 0x4BCA-0x4FC5) |
| 4FCA | `WAPTILE f4fca[256]` | tile records, 0x18 bytes each, copied raw from the RMP (see e) |
| 67CA | `WAPROOM rooms[256]` | |
| 85CC..85D6 | `uint16_t` | sprite class counts 0..5 (85D8 class 6) |
| 85DA | `uint16_t` | total sprites |
| 85EC | `WAPSPRITE *` | the whole sprite block |
| 85F0, 85F4, 85F8, 85FC, 8600, 8604 (8608) | `WAPSPRITE *` | start of class 0, 1, 2, 3, 4, 5 (6) |

`WAPROOM` (0x1E bytes, in memory only):

| Offset | C type | Meaning |
|---|---|---|
| 00 | `int16_t` | room index 0..255, -1 none |
| 02 | `int16_t` | tile image number (1-based into images[]; must be tile-sized) |
| 04 | `int16_t` | room above (1-based, 0 none) |
| 06 | `int16_t` | room below |
| 08 | `int16_t` | room to the right |
| 0A | `int16_t` | room to the left |
| 0C | `int16_t` | "under" room drawn first by WAP_SetRoom/ChangeRoom (0 none) |
| 0E | `uint16_t` | object count (compared unsigned) |
| 10 | - | not used here |
| 12 | `HGLOBAL` | handle of the tile map |
| 14 | `uint16_t *` | tile map, rows x cols words (frame numbers in the tile image) |
| 18 | `HGLOBAL` | handle of the objects |
| 1A | `WAPOBJ *` | the objects, 0x66 bytes each |

`WAPOBJ` (0x66 bytes, read raw from the file, written back by WAP_StoreObject):
00 id passed to sub_1_432e; 02..26 words copied to sprite 04,06,0C,0E,10,12,14,16,1A,1C,1E,22,24,26,28,2A,2C,2E,30;
28 -> sprite f4a (zero-extended, score); 2A -> f4e (points); 2C -> f50 (health); 2E..3C -> f56,f58,f5a,f5c,f5e,f60,f62,f64 (64 = damage);
3E,40,42,44 -> sprite hit box fc2..fc8; 46 <- f6a, 48 <- f70 (written back only); 4A <- sprite's fa2 (a far code pointer, written back only);
50 type (1..255, index into f4bca); 52 `uint16_t` flags (-> sprite f20; |= 0x3000 once spawned; 0x0001+0x1000 or 0x0002+0x4000 prevent spawning); 54 second argument of sub_1_432e; 56..65 unknown.

`WAPSPRITE` fields used (0xF6 bytes):
00 id (-1 free); 04 x (centre); 06 y (centre); 0C, 0E, 14, 1A, 1E, 22..30 copied state; 10 image width (`uint16_t`, halved unsigned); 12 image height;
16 frame timer (reset to 0); 1C `uint16_t` flags (0x01 used up/remove, 0x0C touch calls its own hit handler, 0x10 invulnerable, 0x80 reflects shots);
20 `uint16_t` object flags (0x0002 write back, 0x2000 made from a room object); 4A `uint32_t` score; 4E `int16_t` points value; 50 `int16_t` health;
52, 54 `int16_t` where last hit; 56..62 state; 64 `int16_t` damage it does; 6A, 70 state written back;
8E `WAPSPRITE *` who touched it (set by the class-1 vs class-0 hit handler path); 92 `WAPSPRITE *` owner of a shot (gets the points);
9E `WAPOBJ *` its object record; A2 `WAPPROC` current behaviour; A6 default behaviour; AA "hit" behaviour; B2 "killed" behaviour;
C2, C4, C6, C8 `int16_t` hit box left, top, right, bottom relative to (x - w/2 + 1, y - h/2 + 1).

`WAPPAT` (0x28 bytes, the records in the pattern buffer at 4BB2): 00 id (-1 free), 0A and 0C `uint16_t` flags (bit 0 of 0C chooses sub_1_1336 over sub_1_179a for drawing). The 1:179A blitter's "sprite" in CONVERTING.md is actually this record: 02 x, 04 y, 06 image, 08 frame, 0C flags, 0E..14 clip.

(c) Globals
-----------

None.

(d) Called outside the range (assumed)
--------------------------------------

| Function | Assumed prototype |
|---|---|
| 1:432E | `WAPSPRITE *sub_1_432e(WAP *w, WAPPROC proc, int16_t id, int16_t arg)`: adds a sprite (WAP_AddSprite?) |
| 1:1226 | `WAPPAT *sub_1_1226(WAP *w, int16_t x, int16_t y, uint16_t image, uint16_t frame)`: adds a pattern |
| 1:1336 | `int16_t sub_1_1336(WAP *w, WAPPAT *p)`: draws a pattern (flag 0C bit 0) |
| 1:179A | `int16_t sub_1_179a(WAP *w, WAPPAT *p)`: draws a pattern (the big blitter) |
| 1:03F0 | `sub_1_03f0(WAP *w, int16_t a, int16_t b)` called with (1, 2): shows the page? |

(e) MICRO1.RMP (69,840 bytes, little-endian, checked against the file: it adds up exactly)
-------------------------------------------------------------------------------------------

```
0x0000  header, 0x18 bytes: int16 +00 ?(0), +02 map left (0), +04 map top (0), +06 rows (16),
        +08 columns (16), +0A tile width (32), +0C tile height (20), +0E..17 unused (0)
0x0018  256 tile records x 0x18 bytes (to 0x1818), copied as is to WAP+4FCA:
        int16 +00 flags (0, 2, 4 or 6 in the file); +02..+10 eight int16: two rectangles
        (left, top, right, bottom) inside the tile, -1 for none, e.g. (16,0,31,19)(0,0,15,19);
        +12..+17 zero
0x1818  256 room records x 0x35 bytes (to 0x4D18):
        +00 int16 id (-1: no room; otherwise the index)
        +02 char[0x17] name ("Start Room", "Lower Right", ...), not loaded
        +19 int16 tile image   +1B up   +1D down   +1F right   +21 left
        +23 int16 under-room   +25 int16 object count   +27..+2C unused (0)
        +2D int32 file offset of the tile map   +31 int32 file offset of the objects
0x4D18  for each room in order: the tile map (rows x columns int16, 512 bytes), then its objects
        (count x 0x66 bytes)
```

62 rooms are used; map size = rows x columns x 2 (16-bit arithmetic).

(f) Doubtful
------------

- `WAPOBJ.f4a` receives a far code pointer (the sprite's behaviour) in WAP_StoreObject, inside a
  record that is read raw from the file. With 64-bit pointers it does not fit: the integrator should
  keep it as a 32-bit handle or move the objects into an in-memory struct after loading.
- WAP_InitRooms leaves 4BBA = 0xFFFF; WAP_GetRoomUp/Down/Right/Left and WAP_ChangeRoom check only
  for 0, so the original read outside the room table when no room was set (C: out of bounds).
  WAP_ChangeRoom is only called with a room set.
- In WAP_CheckCollisions, section 3, class 2: a reflecting (0x80) target ends the loop with the
  class-0 count (kept, commented).
- WAP_LoadRooms keeps the original's oddities: GlobalUnlock instead of GlobalFree on a failed lock;
  the old map handle is cleared only when GlobalFree fails (harmless: it is reassigned at once);
  buffers leak on failure.
- Sprite f10/f12 are taken as the image width/height from their use (halved to find the left/top).
- The class names (player, shots, enemies) are guesses from the MicroMan counts (3,1,6,15,6,5,2):
  class 1 = the player is the most likely.
