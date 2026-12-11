/* wap.h: Brian Goble's WAP engine, the first part of MICRO1.EXE (segment 1 and the end of segment
 * 2): page buffers, images, pats, sprites, rooms, the palette, sound and music glue, save slots.
 *
 * The structures keep the original's records; each field's comment starts with its offset there
 * (hex). Fields still named fXX are ones whose meaning is unknown, or differs from one kind of
 * sprite to another. Their layout here is not the original's: pointers are native and the
 * compiler lays the fields out. Only records read from files keep their exact layout: WAPTILE and
 * WAPOBJ (MICRO1.RMP); the player sprite in a save slot is converted by wap_sprite_pack/unpack. */
#ifndef WAP_H
#define WAP_H

#include "win16.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct WAP WAP;
typedef struct WAPSPRITE WAPSPRITE;

/* a sprite's behaviour, called once a frame; every one returns 1 */
typedef int (*SPRITEPROC)(WAPSPRITE *spr);

/* an image: a set of frames (0x1C bytes at WAP+0x104 + (n-1)*0x1C) */
typedef struct {
    int16_t slot;                       /* 00 its own slot index, 0-based (images[slot]); -1: empty
                                           (header comment "0: none" is wrong) */
    uint16_t frame_count;               /* 02 number of frames */
    int16_t width;                      /* 04 frame width in pixels */
    int16_t height;                     /* 06 frame height in pixels */
    int16_t f08;                        /* 08 IMG directory entry word +1A (always 0), stored by
                                           WAP_ReadImage, never read */
    HGLOBAL frame_offset_mem;           /* 0A HGLOBAL of frame_offset */
    HGLOBAL frame_size_mem;             /* 0C HGLOBAL of frame_size */
    HGLOBAL data_mem;                   /* 0E HGLOBAL of data */
    uint32_t *frame_offset;             /* 10 each frame's offset in data (uint32 per frame) */
    uint32_t *frame_size;               /* 14 each frame's size in bytes (written, never read) */
    uint8_t *data;                      /* 18 the frames, each a bottom-up BI_RLE8 bitmap; frame n
                                           at data + frame_offset[n] */
} WAPIMAGE;

/* a pat: an image drawn once at a place, and the rectangle it changed (0x28 bytes) */
typedef struct {
    int16_t index;                      /* 00 its index in the pat list (WAP.pats); -1: none */
    int16_t x;                          /* 02 centre x (left = x - width/2 + 1) */
    int16_t y;                          /* 04 centre y */
    int16_t image;                      /* 06 image number, 1-based (0: none) */
    int16_t frame;                      /* 08 frame number, 1-based (0: none); past the frame count
                                           picks flipped copies (1:179A) */
    uint16_t flags;                     /* 0A bit 0: drawn on page 1 only, not copied to page 2
                                           (set for room tiles) */
    uint16_t draw_flags;                /* 0C bit 0: draw with 1:1336 (RLE, unclipped) instead of
                                           1:179A; 2 vflip, 4 hflip, 8 both (1:179A), as sprite f1e
                                           */
    int16_t clip_left;                  /* 0E clip rectangle left; -1 on add: the whole view
                                           (1:179A fills in 0,0,width-1,height-1); f0e..f14 is a
                                           RECT */
    int16_t clip_top;                   /* 10 clip rectangle top */
    int16_t clip_right;                 /* 12 clip rectangle right (inclusive) */
    int16_t clip_bottom;                /* 14 clip rectangle bottom (inclusive) */
    int16_t dib_y;                      /* 16 first scan line of the drawn rectangle counted from
                                           the page bottom (height - drawn_height - drawn_top),
                                           SetDIBitsToDevice's ySrc */
    int16_t drawn_left;                 /* 18 rectangle drawn, left; -1: nothing drawn; drawn_left..f1e is
                                           a RECT (same layout as sprite fd4..fda) */
    int16_t drawn_top;                  /* 1A rectangle drawn, top */
    int16_t drawn_right;                /* 1C rectangle drawn, right (inclusive) */
    int16_t drawn_bottom;               /* 1E rectangle drawn, bottom (inclusive) */
    int16_t drawn_width;                /* 20 width of the rectangle drawn */
    int16_t drawn_height;               /* 22 height of the rectangle drawn */
    int32_t drawn_offset;               /* 24 page offset of the drawn rectangle's top-left pixel
                                           (row_offset[top] + left) */
} WAPPAT;

/* a tile (0x18 bytes, from MICRO1.RMP) */
typedef struct {
    uint16_t flags;                     /* 00 2: solid (rect solid), 4: ladder (rect ladder), 0x40:
                                           solid only from above (a floor, not a wall/ceiling) */
    RECT solid;                         /* 02 solid part, relative to the tile (left -1: the whole
                                           tile) */
    RECT ladder;                        /* 0A ladder part, relative to the tile (left -1: the whole
                                           tile) */
    uint8_t f12[6];                     /* 12 unused (zero in MICRO1.RMP) */
} WAPTILE;

/* an object of a room (0x66 bytes, from MICRO1.RMP): what a sprite is made from, and where its
 * state is kept while the room is not shown */
#pragma pack(push, 1)
typedef struct {
    int16_t f00;                        /* 00 passed as WAP_AddSprite's 3rd argument (-> sprite
                                           x), which nothing reads */
    int16_t x;                          /* 02 <-> sprite y: x (centre) */
    int16_t y;                          /* 04 <-> sprite image: y (centre) */
    int16_t image;                      /* 06 <-> sprite height: image, 1-based */
    int16_t frame;                      /* 08 <-> sprite f0e: frame, 1-based */
    int16_t width;                      /* 0A <-> sprite wait: width (halved to find the left) */
    int16_t height;                     /* 0C <-> sprite f12: height */
    int16_t f0e;                        /* 0E <-> sprite f14: unused (0 in every object of
                                           MICRO1.RMP, only ever copied) */
    int16_t wait;                       /* 10 <-> sprite draw_flags: frames before its behaviour runs
                                           again */
    int16_t f12;                        /* 12 <-> sprite f1a: unused (0 in every object of
                                           MICRO1.RMP, only ever copied) */
    int16_t sprite_flags;               /* 14 <-> sprite f1c: flags (1 remove, 0x10 can't be hurt,
                                           0x40 platform, 0x80 reflects shots ...) */
    int16_t draw_flags;                 /* 16 <-> sprite f1e: draw flags (1 uncompressed, 2 vflip,
                                           4 hflip, 0x20 hidden ...) */
    int16_t f18;                        /* 18 <-> sprite f22: per-behaviour parameter */
    int16_t f1a;                        /* 1A <-> sprite f24: per-behaviour parameter */
    int16_t f1c;                        /* 1C <-> sprite f26: per-behaviour parameter (patrol left
                                           in several) */
    int16_t f1e;                        /* 1E <-> sprite score: per-behaviour parameter (patrol right
                                           in several) */
    int16_t f20;                        /* 20 <-> sprite points: per-behaviour counter/parameter */
    int16_t f22;                        /* 22 <-> sprite energy: per-behaviour counter/parameter */
    int16_t f24;                        /* 24 <-> sprite f2e: per-behaviour (table index) */
    int16_t f26;                        /* 26 <-> sprite f30: per-behaviour */
    int16_t score;                      /* 28 <-> sprite proc (low word; zero-extended on spawn):
                                           score */
    int16_t points;                     /* 2A <-> sprite f4e: points given to the shooter's owner
                                           when killed */
    int16_t energy;                     /* 2C <-> sprite type: energy / health */
    int16_t f2e;                        /* 2E <-> sprite f56 (direction in shots; per-behaviour);
                                           could follow the WAPSPRITE name */
    int16_t f30;                        /* 30 <-> sprite f58 (dx in some behaviours) */
    int16_t f32;                        /* 32 <-> sprite f5a (dy in some behaviours) */
    int16_t f34;                        /* 34 <-> sprite f5c (facing in some behaviours) */
    int16_t f36;                        /* 36 <-> sprite f5e (gun offset x in some behaviours) */
    int16_t f38;                        /* 38 <-> sprite f60 (gun offset y in some behaviours) */
    int16_t f3a;                        /* 3A <-> sprite f62 (never read) */
    int16_t damage;                     /* 3C <-> sprite f64: damage it does on touch */
    int16_t box_left;                   /* 3E <-> sprite fc2: hit box left, relative to the image's
                                           top-left; box_left..f44 is a RECT */
    int16_t box_top;                    /* 40 <-> sprite fc4: hit box top */
    int16_t box_right;                  /* 42 <-> sprite fc6: hit box right */
    int16_t box_bottom;                 /* 44 <-> sprite fc8: hit box bottom */
    int16_t f46;                        /* 46 <- sprite f6a (written back only; touch state?) */
    int16_t state;                      /* 48 <- sprite f70: behaviour/movement state (written back
                                           only) */
    uint32_t proc;                      /* 4A <- sprite fa2: its behaviour then (a far code
                                           pointer; written back, never read) */
    int16_t f4e;                        /* 4E never used */
    int16_t type;                       /* 50 object type 1..255: index+1 of the sprite-making
                                           procedure in WAP.object_proc */
    uint16_t flags;                     /* 52 <-> sprite f20: 1 once only, 2 write back on store,
                                           |=0x3000 when spawned, 0x4000 gone; 1+0x1000 or
                                           2+0x4000: not spawned again */
    int16_t sprite_class;               /* 54 sprite class 1-7 for WAP_AddSprite */
    uint8_t f56[0x10];                  /* 56 unused bytes */
} WAPOBJ;
#pragma pack(pop)

/* a room (0x1E bytes at WAP+0x67CA + (n-1)*0x1E) */
typedef struct {
    int16_t index;                      /* 00 its own index 0..255; -1: no room */
    int16_t tile_image;                 /* 02 image number (1-based) holding the tiles as frames */
    int16_t room_up;                    /* 04 room above, 1-based (0 none); WAP_GetRoomUp */
    int16_t room_down;                  /* 06 room below; WAP_GetRoomDown */
    int16_t room_right;                 /* 08 room to the right; WAP_GetRoomRight */
    int16_t room_left;                  /* 0A room to the left; WAP_GetRoomLeft */
    int16_t under_room;                 /* 0C room whose tiles are drawn under this one (1-based, 0
                                           none) */
    int16_t object_count;               /* 0E number of objects */
    int16_t f10;                        /* 10 never used */
    HGLOBAL tile_map_mem;               /* 12 HGLOBAL of tile_map */
    uint16_t *tile_map;                 /* 14 map rows x columns of tile numbers (1-based frames of
                                           tile_image / WAP tiles) */
    HGLOBAL objects_mem;                /* 18 HGLOBAL of objects */
    WAPOBJ *objects;                    /* 1A the room's objects (object_count of them) */
} WAPROOM;

/* a sprite (0xF6 bytes in the original)
 *
 * The fields still named fXX are the ones each kind of sprite uses its own way:
 * - f14 f1a f22 f24 f26 f28 f2a f2c f2e f30 f62: the object's parameters from the level file
 *   (WAP_SpawnObject copies them from the WAPOBJ, WAP_StoreObject back).
 * - f08: x speed (2:1352, 2:1C50, 2:1E2C, 2:2B2E); target x (2:276E). f0a: saved y (2:0990);
 *   target y (2:276E).
 * - f22: left limit (walkers 2:0000, 2:1C50, 2:1E2C); start delay copied into wait (2:0B0C,
 *   0D26, 10D8, 1352, 15D4, 24E2, 6666, 6866); rest y (2:1954); x speed (2:2D7A); countdown
 *   reload (2:5A34, 5BAA, 5CE0); saved flags, image or a toggle (2:6066, 74BA, 690C).
 * - f24: right limit (2:0000, 1C50, 1E2C); clip bottom (2:0B0C); second y (2:1954); saved frame
 *   (2:74BA).
 * - f26, f28: patrol left and right (2:10D8, 1352, 1954, 2B2E); the power-up's kind and time
 *   (2:5EAC); teleport x and y, x 999 the end (2:6066); push dx and dy (2:6602); tile values
 *   (2:6666).
 * - f2a: a countdown in most (2:0230, 0608, 0740, 2240, 5A34, 5BAA, 5CE0, 6066, 690C, 6BC4,
 *   7572, the music's end in MainWndProc), the rise limit in 2:0B0C. f2c: shots per burst
 *   (2:0B0C); a countdown (2:2240).
 * - f58, f5a: x and y speed of shots and missiles; the tile column and row in 2:6666.
 * - f92: on a platform, the sprite riding it; on a shot, the sprite that scores its kills (the
 *   game never sets that). */
struct WAPSPRITE {
    int16_t id;                         /* 00 index of the sprite within its class; -1: a free slot
                                           */
    int16_t tag;                        /* 02 WAP_AddSprite's 3rd argument (room object's id when
                                           spawned; game passes 1, player 4); never read */
    int16_t x;                          /* 04 x of the image's centre */
    int16_t y;                          /* 06 y of the image's centre */
    int16_t f08;                        /* 08 KEEP: per behaviour: x speed (2:1352, 2:1c50, 2:1e2c,
                                           2:2b2e) or target x (2:276e) */
    int16_t f0a;                        /* 0A KEEP: per behaviour: saved y (2:0990) or target y
                                           (2:276e) */
    uint16_t image;                     /* 0C image number, 1-based (0: none) */
    uint16_t frame;                     /* 0E frame number, 1-based (0: none) */
    int16_t width;                      /* 10 width (hit box and tile tests are relative to x -
                                           width/2 + 1) */
    int16_t height;                     /* 12 height (relative to y - height/2 + 1) */
    int16_t f14;                        /* 14 KEEP: object parameter copied to/from the room object
                                           (WAPOBJ f0e), otherwise unused */
    int16_t wait;                       /* 16 frames before the behaviour runs again (counted down
                                           by WAP_MoveSprites) */
    int16_t cls;                        /* 18 sprite class 1-7 (WAP_AddSprite's 4th argument) */
    int16_t f1a;                        /* 1A KEEP: object parameter copied to/from the room object
                                           (WAPOBJ f12), otherwise unused */
    uint16_t flags;                     /* 1C 1 remove, 4 dying/not a target, 0x0C touch runs own
                                           hit proc, 0x10 not hurt, 0x40 platform, 0x80 bounces
                                           shots */
    uint16_t draw_flags;                /* 1E 1 uncompressed/unclipped, 2 vflip, 4 hflip, 8 both,
                                           0x20 hidden, 0x80 blink, 0x100 blink phase */
    uint16_t obj_flags;                 /* 20 the room object's flags (WAPOBJ hit_x): 2 write back,
                                           0x2000 made from an object, 0x4000 gone */
    int16_t f22;                        /* 22 KEEP: object parameter; per behaviour: left limit,
                                           start delay, rest y, speed, saved image, saved player
                                           flags */
    int16_t f24;                        /* 24 KEEP: object parameter; per behaviour: right limit,
                                           clip bottom, other y, saved frame */
    int16_t f26;                        /* 26 KEEP: object parameter; per behaviour: patrol left,
                                           teleport x, save x, push dx, tile value */
    int16_t f28;                        /* 28 KEEP: object parameter; per behaviour: patrol right,
                                           teleport y, save y, push dy, tile value */
    int16_t f2a;                        /* 2A KEEP: object parameter; a counter/countdown in all
                                           behaviours but 2:0b0c (rise length limit) */
    int16_t f2c;                        /* 2C KEEP: object parameter; per behaviour: shots per
                                           burst (2:0b0c) or countdown (2:2240) */
    int16_t step;                       /* 2E object parameter; step count / index into a movement
                                           or animation table */
    int16_t step2;                      /* 30 object parameter; index into an animation table
                                           (2:74ba only) */
    uint16_t counter1;                  /* 32 counter (shots fired, or a countdown) */
    int16_t counter2;                   /* 34 counter (shots fired, or a countdown) */
    int16_t timer;                      /* 36 countdown timer (lifetime of homing shots, firing
                                           picture of the player, fire delay) */
    int16_t timer2;                     /* 38 second countdown timer (steering delay of homing
                                           shots, pauses) */
    int16_t f3a;                        /* 3A KEEP: never used */
    int16_t f3c;                        /* 3C KEEP: never used */
    int16_t f3e;                        /* 3E KEEP: never used */
    int16_t f40;                        /* 40 KEEP: never used */
    int16_t f42;                        /* 42 KEEP: never used */
    int16_t f44;                        /* 44 KEEP: never used */
    int16_t f46;                        /* 46 KEEP: never used */
    int16_t f48;                        /* 48 KEEP: never used */
    uint32_t score;                     /* 4A score: a shot's owner gets the points of what
                                           it kills; from/to the object's f28 */
    int16_t points;                     /* 4E points scored for killing it */
    int16_t energy;                     /* 50 energy / hit points; hurt by damage, killed at
                                           0 */
    int16_t hit_x;                      /* 52 x where it was last hit or touched */
    int16_t hit_y;                      /* 54 y where it was last hit or touched */
    int16_t dir;                        /* 56 direction, keypad style (4 left, 6 right, 8 up, 2
                                           down, 7 9 1 3) */
    int16_t f58;                        /* 58 KEEP: x velocity of shots and missiles, but tile
                                           column in 2:6666 */
    int16_t f5a;                        /* 5A KEEP: y velocity of shots and missiles, but tile row
                                           in 2:6666 */
    int16_t facing;                     /* 5C the way it faces (4 / 6; 2 / 8 in 2:2240) */
    int16_t gun_x;                      /* 5E x offset of its gun from x */
    int16_t gun_y;                      /* 60 y offset of its gun from y */
    int16_t f62;                        /* 62 KEEP: object parameter copied to/from the room object
                                           (WAPOBJ f3a), otherwise unused */
    int16_t damage;                     /* 64 damage it does to what it hits or touches (0: none) */
    int16_t f66;                        /* 66 KEEP: never used */
    int16_t anim_step;                  /* 68 index into the player's walking/climbing frame tables
                                           */
    int16_t hit_state;                  /* 6A 1 normal, 2 touched/hurt, 3 dying (set 1 by
                                           WAP_AddSprite) */
    int16_t prev_state;                 /* 6C player: the state whose picture is shown (0 forces a
                                           new picture) */
    int16_t f6e;                        /* 6E KEEP: never used */
    int16_t state;                      /* 70 state: 1 new; engine movement 2 stand, 3 walk, 4
                                           jump, 5 fall, 6 ladder, 7 duck; else per behaviour */
    int16_t f72;                        /* 72 KEEP: only ever set to 0 */
    uint16_t move_flags;                /* 74 movement flags: 1 catch ladder (up held), 8 ladder
                                           below, 0x10 may duck, 0x40 on a platform, 0x80 firing
                                           picture */
    int16_t jump_step;                  /* 76 index into jump_table */
    int16_t *jump_table;                /* 78 rise per frame while jumping, ends with 0xDCBA (NULL:
                                           jump_rise) */
    int16_t jump_rise;                  /* 7C rise per frame when jump_table is NULL */
    int16_t jump_count;                 /* 7E frames jumped so far */
    int16_t jump_len;                   /* 80 jump length in frames when jump_table is NULL */
    int16_t fall_step;                  /* 82 index into fall_table (stays on the last entry) */
    int16_t *fall_table;                /* 84 fall per frame, ends with 0xDCBA (NULL: fall_accel) */
    int16_t fall_accel;                 /* 88 fall = min(fall_accel * fall_count, fall_max) when
                                           fall_table is NULL */
    int16_t fall_count;                 /* 8A frames fallen so far (player dies past 500) */
    int16_t fall_max;                   /* 8C maximum fall per frame */
    WAPSPRITE *touched_by;              /* 8E the class-1 sprite (player) that touched it; written,
                                           never read */
    WAPSPRITE *f92;                     /* 92 KEEP: platform: the sprite riding it; shot: its owner
                                           who scores (never set by the game) */
    WAPSPRITE *platform;                /* 96 the platform sprite it last stood on (not cleared
                                           when it leaves) */
    WAPSPRITE *target;                  /* 9A target sprite of a homing missile */
    WAPOBJ *obj;                        /* 9E the room object it was made from */
    SPRITEPROC proc;                    /* A2 the behaviour now (NULL: frozen) */
    SPRITEPROC proc_default;            /* A6 the default behaviour (given to WAP_AddSprite) */
    SPRITEPROC proc_hit;                /* AA behaviour when touched or hurt */
    SPRITEPROC fae;                     /* AE KEEP: never used */
    SPRITEPROC proc_killed;             /* B2 behaviour when killed */
    uint32_t fb6;                       /* B6 KEEP: never used */
    int16_t clip_left;                  /* BA clip rectangle left; -1: the whole view */
    int16_t clip_top;                   /* BC clip rectangle top */
    int16_t clip_right;                 /* BE clip rectangle right (inclusive) */
    int16_t clip_bottom;                /* C0 clip rectangle bottom (inclusive) */
    int16_t box_left;                   /* C2 collision box left, relative to the image's top left
                                           (hits, touches, platform top) */
    int16_t box_top;                    /* C4 collision box top */
    int16_t box_right;                  /* C6 collision box right */
    int16_t box_bottom;                 /* C8 collision box bottom */
    int16_t body_left;                  /* CA body box left, relative to the image's top left
                                           (walls, floors, ladders) */
    int16_t body_top;                   /* CC body box top */
    int16_t body_right;                 /* CE body box right */
    int16_t body_bottom;                /* D0 body box bottom */
    int16_t drawn_row;                  /* D2 first scan line of the drawn rectangle, counted from
                                           the page's bottom */
    union {
        RECT drawn;                     /* D4 the rectangle drawn this frame (left -1: none) */
        struct {
            int16_t drawn_left;         /* D4 drawn rectangle left (-1: nothing drawn) */
            int16_t drawn_top;          /* D6 drawn rectangle top */
            int16_t drawn_right;        /* D8 drawn rectangle right (inclusive) */
            int16_t drawn_bottom;       /* DA drawn rectangle bottom (inclusive) */
        };
    };
    int16_t drawn_width;                /* DC drawn rectangle width */
    int16_t drawn_height;               /* DE drawn rectangle height */
    int32_t drawn_ofs;                  /* E0 page offset of the drawn rectangle's top-left pixel */
    int16_t old_row;                    /* E4 drawn_row of the frame before */
    union {
        RECT old_drawn;                 /* E6 the rectangle drawn the frame before (left -1: none)
                                           */
        struct {
            int16_t old_left;           /* E6 previous drawn rectangle left (-1: none) */
            int16_t old_top;            /* E8 previous drawn rectangle top */
            int16_t old_right;          /* EA previous drawn rectangle right */
            int16_t old_bottom;         /* EC previous drawn rectangle bottom */
        };
    };
    int16_t old_width;                  /* EE previous drawn rectangle width */
    int16_t old_height;                 /* F0 previous drawn rectangle height */
    int16_t ff2;                        /* F2 KEEP: never used */
    int16_t ff4;                        /* F4 KEEP: never used */
};

#define WAPSPRITE_SIZE 0xF6     /* in the original, and in a save slot */
void wap_sprite_pack(uint8_t *dst, const WAPSPRITE *spr);
void wap_sprite_unpack(WAPSPRITE *spr, const uint8_t *src);

/* the engine's context (0x8F2C bytes in the original, GlobalAlloc'ed by WAP_Init) */
struct WAP {
    int16_t image_count;                /* 00 images loaded (WAP_ReadImage ++; never read) */
    int16_t f0002;                      /* 02 WAP_InitImages' argument, stored, never read */
    uint8_t f0004[0x100];               /* 04 unused bytes */
    WAPIMAGE images[256];               /* 0104 already named */
    int16_t f1d04;                      /* 1D04 unused */
    HPALETTE f1d06;                     /* 1D06 an HPALETTE deleted by WAP_Done, never created */
    uint8_t f1d08[0x0a];                /* 1D08 unused bytes (in the original 1D0E/1D10 would be a
                                           LOGPALETTE header before identity_pal) */
    PALETTEENTRY identity_pal[256];     /* 1D12 the identity palette's entries, copied by 1:B1D4;
                                           never read */
    uint8_t f2112[0x504];               /* 2112 unused bytes */
    RECT view;                          /* 2616 the view's rectangle in the window (inclusive) */
    int16_t width;                      /* 261E view (and page) width; multiple of 4, at most 0x500
                                           */
    int16_t height;                     /* 2620 view (and page) height, at most 0x500 */
    int16_t f2622;                      /* 2622 WAP_InitPages' last argument, stored, never read */
    int16_t full_redraw;                /* 2624 1: next 1:0602 shows the whole page 1 (set after a
                                           room is drawn) */
    int16_t wipe;                       /* 2626 wipe effect for the next page show (1:11A6 sets,
                                           1:0346 uses once) */
    HPALETTE f262a;                     /* 262A an HPALETTE zeroed by InitPages, deleted by
                                           WAP_Done, never created */
    int16_t f262c;                      /* 262C zeroed by InitPages, never read */
    LOGPALETTE f2632;                   /* 2632 LOGPALETTE whose header InitPages sets; never used
                                           */
    HGLOBAL page1_mem;                  /* 2F3A HGLOBAL of page 1 */
    HGLOBAL page2_mem;                  /* 2F3C HGLOBAL of page 2 */
    HDC hdc;                            /* 2F3E the window DC everything is drawn on */
    uint8_t *page1;                     /* 2F40 page 1: the frame being drawn (bottom-up 8-bit DIB)
                                           */
    uint8_t *page2;                     /* 2F44 page 2: the background page 1 is restored from */
    BITMAPINFO_PAL page1_info;          /* 2F48 page 1's BITMAPINFO (DIB_PAL_COLORS; biCompression
                                           BI_RLE8 if loaded RLE) */
    BITMAPINFO_PAL page2_info;          /* 3374 page 2's BITMAPINFO */
    int16_t f37a0;                      /* 37A0 zeroed by WAP_Init only */
    int16_t f37a2;                      /* 37A2 zeroed by WAP_Init only */
    uint32_t f37a4;                     /* 37A4 zeroed by WAP_Init only */
    uint32_t page_size;                 /* 37A8 a page's size in bytes (width * height) */
    uint16_t stride;                    /* 37AC bytes per page row (= width) */
    uint32_t row_offset[0x500];         /* 37AE each row's offset in a page, row y (from the top)
                                           at (height-1-y)*width */
    uint16_t pat_count;                 /* 4BAE pats in use this frame */
    uint16_t f4bb0;                     /* 4BB0 WAP_InitPats' argument, stored, never read */
    WAPPAT *pats;                       /* 4BB2 the pat list (0x400 WAPPATs) */
    HGLOBAL pats_mem;                   /* 4BB6 HGLOBAL of pats (never freed) */
    uint16_t room_count;                /* 4BB8 rooms loaded from MICRO1.RMP */
    uint16_t room;                      /* 4BBA current room, 1-based (0 or 0xFFFF: none) */
    uint16_t tile_height;               /* 4BBC tile height in pixels (20) */
    uint16_t tile_width;                /* 4BBE tile width in pixels (32) */
    uint16_t map_left;                  /* 4BC0 x of the map's left edge in the view (0) */
    uint16_t map_top;                   /* 4BC2 y of the map's top edge in the view (0) */
    uint16_t map_rows;                  /* 4BC4 map height in tiles (16) */
    uint16_t map_cols;                  /* 4BC6 map width in tiles (16), the map's row stride */
    int16_t f4bc8;                      /* 4BC8 WAP_InitRooms' argument, stored, never read */
    SPRITEPROC object_proc[255];        /* 4BCA each object type's sprite procedure, [type - 1]
                                           (WAP_SetObjectProc) */
    WAPTILE tiles[256];                 /* 4FCA the 256 tile records; map value v -> tiles[v - 1] */
    WAPROOM rooms[256];                 /* 67CA already named */
    int16_t f85ca;                      /* 85CA WAP_InitSprites' last argument, stored, never read
                                           */
    uint16_t class2_size;               /* 85CC sprite slots of class 2 (first in the block);
                                           E_rooms.c calls it class 0 */
    uint16_t class1_size;               /* 85CE sprite slots of class 1 (the player) */
    uint16_t class3_size;               /* 85D0 sprite slots of class 3 */
    uint16_t class4_size;               /* 85D2 sprite slots of class 4 (player shots) */
    uint16_t class5_size;               /* 85D4 sprite slots of class 5 (enemy shots) */
    uint16_t class6_size;               /* 85D6 sprite slots of class 6 (puffs) */
    uint16_t class7_size;               /* 85D8 sprite slots of class 7 */
    int16_t sprite_count;               /* 85DA sprite slots in all (at most 64) */
    int16_t class2_used;                /* 85DC class 2 count; only ever decreased (AddSprite never
                                           increases it: bug) */
    int16_t class1_used;                /* 85DE class 1 count (same) */
    int16_t class3_used;                /* 85E0 class 3 count (same) */
    int16_t class4_used;                /* 85E2 class 4 count (same) */
    int16_t class5_used;                /* 85E4 class 5 count (same) */
    int16_t class6_used;                /* 85E6 class 6 count (same) */
    int16_t class7_used;                /* 85E8 class 7 count (same) */
    int16_t sprites_live;               /* 85EA sprites in use in all */
    WAPSPRITE *sprites;                 /* 85EC all the sprites (sprite_count of them) */
    WAPSPRITE *class2_sprites;          /* 85F0 class 2's first sprite (= sprites) */
    WAPSPRITE *class1_sprites;          /* 85F4 class 1's first sprite */
    WAPSPRITE *class3_sprites;          /* 85F8 class 3's first sprite */
    WAPSPRITE *class4_sprites;          /* 85FC class 4's first sprite */
    WAPSPRITE *class5_sprites;          /* 8600 class 5's first sprite */
    WAPSPRITE *class6_sprites;          /* 8604 class 6's first sprite */
    WAPSPRITE *class7_sprites;          /* 8608 class 7's first sprite */
    WAPSPRITE *sprite_block;            /* 860C the sprite block again (GlobalLock result;
                                           WAP_InitSprites, WAP_RandomSprite) */
    HGLOBAL sprites_mem;                /* 8610 HGLOBAL of the sprite block */
    int16_t pal_device;                 /* 8612 1: the screen is a palette device (RC_PALETTE);
                                           palette functions need it */
    HPALETTE palette;                   /* 8614 the game's current HPALETTE */
    HPALETTE old_palette;               /* 8616 the game palette before the last WAP_LoadPal (kept,
                                           never deleted or used) */
    HPALETTE orig_palette;              /* 8618 the palette selected before the game's first, put
                                           back by 1:AF24 */
    int16_t f861a;                      /* 861A WAP_InitPal's argument, stored, never read */
    LOGPALETTE logpal;                  /* 861C the game's colours (LOGPALETTE, from MICRO1.IMG's
                                           first 0x400 bytes) */
    uint8_t remap[256];                 /* 8E24 colour remap table, game colour -> palette index */
    HGLOBAL self_mem;                   /* 8F24 HGLOBAL of the context itself */
    HWND hwnd;                          /* 8F26 the main window (WAP_Init's argument) */
    int16_t pal_device_init;            /* 8F28 1: the screen is a palette device, noted by
                                           WAP_Init; never read */
    int16_t f8f2a;                      /* 8F2A WAP_Init's second argument, stored, never read */
};

#include "data.h"

/* the engine's functions, in the original's order */
BOOL WAP_InitPages(WAP *w, RECT rc, HDC hdc, int16_t arg);                                       /* 1:0000 */
BOOL WAP_ShowPage(WAP *w, uint16_t page);                                                          /* 1:0346 */
BOOL WAP_CopyPage(WAP *w, uint16_t from, uint16_t to);                                             /* 1:03f0 */
BOOL WAP_ShowFrame(WAP *w);                                                                         /* 1:0602 */
BOOL WAP_LoadPage(WAP *w, LPCSTR name, int16_t page);                                            /* 1:0780 */
BOOL WAP_WipePage(WAP *w, int16_t page, int16_t effect);                                           /* 1:0a48 */
BOOL WAP_SetWipe(WAP *w, int16_t effect);                                                         /* 1:11a6 */
BOOL WAP_InitPats(WAP *w, uint16_t arg);                                                         /* 1:11c8 */
WAPPAT *WAP_AddPat(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame);                  /* 1:1226 */
uint16_t WAP_DrawPats(WAP *w);                                                                     /* 1:12b4 */
BOOL WAP_DrawPatNoClip(WAP *w, WAPPAT *pat);                                                            /* 1:1336 */
int16_t WAP_DrawPat(WAP *w, WAPPAT *spr);                                                         /* 1:179a */
int16_t WAP_ShowPats(WAP *w);                                                                      /* 1:3c74 */
int WAP_InitImages(WAP *w, int16_t limit);                                                       /* 1:3d26 */
int WAP_ReadImage(WAP *w, LPCSTR file, uint16_t index, uint16_t slot);                           /* 1:3d7c */
int WAP_LoadImage(WAP *w, LPCSTR file);                                                          /* 1:4108 */
/* 1:416e */
int WAP_InitSprites(WAP *w, uint16_t n2, uint16_t n1, uint16_t n3, uint16_t n4, uint16_t n5, uint16_t n6, uint16_t n7, int16_t f85ca);
WAPSPRITE *WAP_AddSprite(WAP *w, SPRITEPROC proc, int16_t f02, int16_t cls);                     /* 1:432e */
int WAP_DelSprites(WAP *w, int16_t cls);                                                         /* 1:4522 */
int WAP_DelSprite(WAP *w, WAPSPRITE *spr);                                                       /* 1:475e */
WAPSPRITE *WAP_RandomSprite(WAP *w, int16_t key);                                                /* 1:4816 */
int WAP_MoveSprites(WAP *w);                                                                     /* 1:48fe */
int WAP_DrawSprites(WAP *w);                                                                     /* 1:4968 */
int WAP_DrawSpriteNoClip(WAP *w, WAPSPRITE *spr);                                                /* 1:49e4 */
int16_t WAP_DrawSprite(WAP *w, WAPSPRITE *spr);                                                      /* 1:4cd8 */
int WAP_ShowSprites(WAP *w);                                                                     /* 1:70c8 */
int WAP_ForgetSprites(WAP *w);                                                                   /* 1:748a */
int16_t WAP_CheckCollisions(WAP *w);                                                             /* 1:75ae */
BOOL WAP_InitRooms(WAP *w, int16_t arg);                                                         /* 1:82c4 */
uint16_t WAP_LoadRooms(WAP *w, LPCSTR path);                                                     /* 1:8314 */
BOOL WAP_SetObjectProc(WAP *w, SPRITEPROC proc, uint16_t type);                                  /* 1:86d6 */
WAPSPRITE *WAP_SpawnObject(WAP *w, uint16_t n);                                                  /* 1:8716 */
int16_t WAP_SpawnRoomObjects(WAP *w);                                                            /* 1:89e2 */
BOOL WAP_StoreObject(WAP *w, WAPSPRITE *spr);                                                    /* 1:8a4e */
int16_t WAP_StoreAllObjects(WAP *w);                                                             /* 1:8bac */
BOOL WAP_SetRoom(WAP *w, uint16_t r);                                                            /* 1:8bfc */
BOOL WAP_ChangeRoom(WAP *w, uint16_t r);                                                         /* 1:8e04 */
BOOL WAP_DrawRoomLayer(WAP *w, uint16_t r);                                                      /* 1:9084 */
int16_t WAP_GetRoomUp(WAP *w);                                                                   /* 1:9222 */
int16_t WAP_GetRoomDown(WAP *w);                                                                 /* 1:9256 */
int16_t WAP_GetRoomRight(WAP *w);                                                                /* 1:928a */
int16_t WAP_GetRoomLeft(WAP *w);                                                                 /* 1:92be */
int16_t WAP_MoveInRoom(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y);                                /* 1:92f2 */
BOOL WAP_LadderAt(WAP *w, int16_t x, int16_t y, int16_t *outx);                                    /* 1:9886 */
BOOL WAP_OnFloor(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:9990 */
uint16_t WAP_GetTile(WAP *w, int16_t tx, int16_t ty);                                             /* 1:9d7e */
BOOL WAP_SetTile(WAP *w, int16_t tx, int16_t ty, uint16_t value);                                 /* 1:9dea */
BOOL WAP_DrawUnderTile(WAP *w, int16_t tx, int16_t ty);                                                 /* 1:9ede */
void WAP_TileRect(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out);                  /* 1:9fc6 */
BOOL WAP_HitWallRight(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);                    /* 1:a056 */
BOOL WAP_HitWallLeft(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);                    /* 1:a1dc */
BOOL WAP_HitCeiling(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a35e */
BOOL WAP_ClimbUp(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a580 */
BOOL WAP_ClimbDown(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a8b0 */
BOOL WAP_OnPlatform(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:ab3e */
BOOL WAP_InitPal(WAP *w, int16_t arg);                                                           /* 1:ad2a */
BOOL WAP_LoadPal(WAP *w, LPCSTR path);                                                            /* 1:adbc */
BOOL WAP_RealizePal(WAP *w);                                                                         /* 1:aeb0 */
BOOL WAP_RestorePal(WAP *w);                                                                         /* 1:af24 */
BOOL WAP_Remap16(WAP *w);                                                                         /* 1:af8e */
BOOL WAP_IdentityPal(WAP *w);                                                                         /* 1:b1d4 */
BOOL WAP_RemapImages(WAP *w);                                                                         /* 1:b3cc */
BOOL WAP_RemapPage(WAP *w, int16_t page);                                                           /* 1:b52e */
BOOL WAP_RemapPages(WAP *w);                                                                         /* 1:b6a4 */
BOOL Save_CreateFile(const char *name);                                                               /* 1:b91e */
BOOL Save_ReadFile(const char *name);                                                               /* 1:b980 */
BOOL Save_WriteFile(const char *name);                                                               /* 1:b9d2 */
int16_t Save_AskSaveSlot(HWND hwnd, HINSTANCE inst);                                                   /* 1:ba16 */
int16_t Save_AskRestoreSlot(HWND hwnd, HINSTANCE inst);                                                   /* 1:ba58 */
BOOL DlgSaveGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                               /* 1:bac0 */
BOOL DlgRestoreGame(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                               /* 1:bba0 */
BOOL Save_StoreSlot(int16_t slot);                                                                   /* 1:bc38 */
BOOL Save_LoadSlot(int16_t slot);                                                                   /* 1:bc9e */
void Music_Init(HINSTANCE inst, HWND hwnd);                                                      /* 1:bd72 */
void Music_Done(void);                                                                           /* 1:bda0 */
void Music_Play(const char *file);                                                               /* 1:bdbe */
void Music_Stop(void);                                                                           /* 1:be46 */
void Music_Replay(void);                                                                           /* 1:be64 */
void Music_Pause(void);                                                                           /* 1:bee0 */
void Music_Resume(void);                                                                           /* 1:bf0a */
/* 2:a220 */
BOOL WAP_MergeRects(const int16_t *a, uint16_t ka, const int16_t *b, uint16_t kb, int16_t dx, int16_t dy, int16_t *out);
BOOL WAP_LoadPageRLE(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page);                     /* 2:a30c */
WAP *WAP_Init(HWND hwnd, int16_t arg);                                                           /* 2:a602 */
void WAP_Done(WAP *w);                                                                         /* 2:a77a */

#endif
