/* wap.h: Brian Goble's WAP engine, the first part of MICRO1.EXE (segment 1 and the end of segment
 * 2): page buffers, images, pats, sprites, rooms, the palette, sound and music glue, save slots.
 *
 * The structures keep the original's records, with each field named by its offset there (f1c is
 * the word at offset 0x1C). Their layout here is not the original's: pointers are native and the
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
    int16_t f00;                /* the image's number, 0: none */
    uint16_t f02;               /* frames */
    int16_t f04, f06;           /* width, height */
    int16_t f08;
    HGLOBAL f0a, f0c, f0e;      /* memory of f10, f14, f18 */
    uint32_t *f10;              /* each frame's offset in f18 */
    uint32_t *f14;              /* each frame's size */
    uint8_t *f18;               /* the frames: BMP-style RLE8 */
} WAPIMAGE;

/* a pat: an image drawn once at a place, and the rectangle it changed (0x28 bytes) */
typedef struct {
    int16_t f00, f02, f04, f06, f08;
    uint16_t f0a, f0c;
    int16_t f0e, f10, f12, f14, f16, f18, f1a, f1c, f1e, f20, f22;
    int32_t f24;
} WAPPAT;

/* a tile (0x18 bytes, from MICRO1.RMP) */
typedef struct {
    uint16_t f00;               /* flags */
    RECT f02;                   /* solid part, relative to the tile */
    RECT f0a;                   /* ladder part */
    uint8_t f12[6];
} WAPTILE;

/* an object of a room (0x66 bytes, from MICRO1.RMP): what a sprite is made from, and where its
 * state is kept while the room is not shown */
#pragma pack(push, 1)
typedef struct {
    int16_t f00, f02, f04, f06, f08, f0a, f0c, f0e, f10, f12, f14, f16, f18, f1a, f1c, f1e, f20, f22,
        f24, f26, f28, f2a, f2c, f2e, f30, f32, f34, f36, f38, f3a, f3c, f3e, f40, f42, f44, f46, f48;
    uint32_t f4a;               /* a far code pointer in the original: written, never read */
    int16_t f4e, f50;           /* f50: the object's type (its procedure, WAP+0x4BCA) */
    uint16_t f52;               /* flags */
    int16_t f54;
    uint8_t f56[0x10];
} WAPOBJ;
#pragma pack(pop)

/* a room (0x1E bytes at WAP+0x67CA + (n-1)*0x1E) */
typedef struct {
    int16_t f00, f02, f04, f06, f08, f0a, f0c, f0e;
    int16_t f10;
    HGLOBAL f12;                /* memory of f14 */
    uint16_t *f14;              /* the tile map */
    HGLOBAL f18;                /* memory of f1a */
    WAPOBJ *f1a;                /* the objects (f0e of them) */
} WAPROOM;

/* a sprite (0xF6 bytes in the original) */
struct WAPSPRITE {
    int16_t f00;                /* id; -1: a free slot */
    int16_t f02;
    int16_t f04, f06;           /* x, y */
    int16_t f08, f0a;
    uint16_t f0c, f0e;          /* image, frame (1-based) */
    int16_t f10, f12, f14, f16, f18, f1a;
    uint16_t f1c;               /* flags: 1 remove */
    uint16_t f1e;               /* flags: 1 uncompressed, 2 vflip, 4 hflip, 8 both, 0x20 hidden,
                                   0x80 blink, 0x100 blink phase */
    uint16_t f20;
    int16_t f22, f24, f26, f28, f2a, f2c, f2e, f30;
    uint16_t f32;
    int16_t f34, f36, f38, f3a, f3c, f3e, f40, f42, f44, f46, f48;
    uint32_t f4a;
    int16_t f4e, f50, f52, f54, f56, f58, f5a, f5c, f5e, f60, f62, f64, f66, f68, f6a, f6c, f6e,
        f70, f72;
    uint16_t f74;
    int16_t f76;
    int16_t *f78;               /* a movement table */
    int16_t f7c, f7e, f80, f82;
    int16_t *f84;               /* a movement table */
    int16_t f88, f8a, f8c;
    WAPSPRITE *f8e, *f92, *f96, *f9a;
    WAPOBJ *f9e;                /* the room object it came from */
    SPRITEPROC fa2;             /* the behaviour now */
    SPRITEPROC fa6;             /* the default */
    SPRITEPROC faa;             /* when hit */
    SPRITEPROC fae;
    SPRITEPROC fb2;             /* when killed */
    uint32_t fb6;
    int16_t fba, fbc, fbe, fc0; /* clip rectangle; fba -1: the view */
    int16_t fc2, fc4, fc6, fc8, fca, fcc, fce, fd0;
    int16_t fd2;
    union {                     /* the rectangle drawn this frame */
        RECT rc_d4;
        struct { int16_t fd4, fd6, fd8, fda; };
    };
    int16_t fdc, fde;
    int32_t fe0;
    int16_t fe4;
    union {                     /* the rectangle drawn the frame before */
        RECT rc_e6;
        struct { int16_t fe6, fe8, fea, fec; };
    };
    int16_t fee, ff0, ff2, ff4;
};

#define WAPSPRITE_SIZE 0xF6     /* in the original, and in a save slot */
void wap_sprite_pack(uint8_t *dst, const WAPSPRITE *spr);
void wap_sprite_unpack(WAPSPRITE *spr, const uint8_t *src);

/* the engine's context (0x8F2C bytes in the original, GlobalAlloc'ed by WAP_Init) */
struct WAP {
    int16_t f0000, f0002;
    uint8_t f0004[0x100];
    WAPIMAGE images[256];       /* 0104 */
    int16_t f1d04;
    HPALETTE f1d06;
    uint8_t f1d08[0x0a];
    PALETTEENTRY f1d12[256];
    uint8_t f2112[0x504];
    RECT f2616;                 /* the view in the window */
    int16_t f261e, f2620;       /* the pages' width and height */
    int16_t f2622, f2624, f2626;
    HPALETTE f262a;
    int16_t f262c;
    LOGPALETTE f2632;
    HGLOBAL f2f3a, f2f3c;       /* memory of the pages */
    HDC f2f3e;
    uint8_t *f2f40, *f2f44;     /* page 1 (drawn on), page 2 (the background) */
    BITMAPINFO_PAL f2f48, f3374;
    int16_t f37a0, f37a2;
    uint32_t f37a4;
    uint32_t f37a8;             /* a page's size in bytes */
    uint16_t f37ac;
    uint32_t f37ae[0x500];      /* each row's offset in a page, from the top */
    uint16_t f4bae;             /* pats in use */
    uint16_t f4bb0;
    WAPPAT *f4bb2;              /* the pats */
    HGLOBAL f4bb6;
    uint16_t f4bb8, f4bba, f4bbc, f4bbe, f4bc0, f4bc2, f4bc4, f4bc6;    /* f4bba: the room */
    int16_t f4bc8;
    SPRITEPROC f4bca[255];      /* each object type's procedure */
    WAPTILE f4fca[256];         /* the tiles */
    WAPROOM rooms[256];         /* 67CA */
    int16_t f85ca;
    uint16_t f85cc, f85ce, f85d0, f85d2, f85d4, f85d6, f85d8;   /* sprite slots per class */
    int16_t f85da, f85dc, f85de, f85e0, f85e2, f85e4, f85e6, f85e8, f85ea; /* in use */
    WAPSPRITE *f85ec;           /* all the sprites */
    WAPSPRITE *f85f0, *f85f4, *f85f8, *f85fc, *f8600, *f8604, *f8608, *f860c;  /* each class's */
    HGLOBAL f8610;              /* memory of f85ec */
    int16_t f8612;
    HPALETTE f8614, f8616, f8618;
    int16_t f861a;
    LOGPALETTE f861c;
    uint8_t f8e24[256];         /* colour remap */
    HGLOBAL f8f24;              /* the context's own memory */
    HWND f8f26;
    int16_t f8f28, f8f2a;
};

#include "data.h"

/* the engine's functions, in the original's order */
BOOL WAP_InitPages(WAP *w, RECT rc, HDC hdc, int16_t arg);                                       /* 1:0000 */
BOOL sub_1_0346(WAP *w, uint16_t page);                                                          /* 1:0346 */
BOOL sub_1_03f0(WAP *w, uint16_t from, uint16_t to);                                             /* 1:03f0 */
BOOL sub_1_0602(WAP *w);                                                                         /* 1:0602 */
BOOL WAP_LoadPage(WAP *w, LPCSTR name, int16_t page);                                            /* 1:0780 */
BOOL sub_1_0a48(WAP *w, int16_t page, int16_t effect);                                           /* 1:0a48 */
BOOL sub_1_11a6(WAP *w, int16_t effect);                                                         /* 1:11a6 */
BOOL WAP_InitPats(WAP *w, uint16_t arg);                                                         /* 1:11c8 */
WAPPAT *sub_1_1226(WAP *w, int16_t x, int16_t y, int16_t image, int16_t frame);                  /* 1:1226 */
uint16_t sub_1_12b4(WAP *w);                                                                     /* 1:12b4 */
BOOL sub_1_1336(WAP *w, WAPPAT *pat);                                                            /* 1:1336 */
int16_t sub_1_179a(WAP *w, WAPPAT *spr);                                                         /* 1:179a */
int16_t sub_1_3c74(WAP *w);                                                                      /* 1:3c74 */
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
int16_t sub_1_4cd8(WAP *w, WAPSPRITE *spr);                                                      /* 1:4cd8 */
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
int16_t sub_1_92f2(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y);                                /* 1:92f2 */
BOOL sub_1_9886(WAP *w, int16_t x, int16_t y, int16_t *outx);                                    /* 1:9886 */
BOOL sub_1_9990(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:9990 */
uint16_t sub_1_9d7e(WAP *w, int16_t tx, int16_t ty);                                             /* 1:9d7e */
BOOL sub_1_9dea(WAP *w, int16_t tx, int16_t ty, uint16_t value);                                 /* 1:9dea */
BOOL sub_1_9ede(WAP *w, int16_t tx, int16_t ty);                                                 /* 1:9ede */
void sub_1_9fc6(WAP *w, int16_t x, int16_t y, const RECT *tilerect, RECT *out);                  /* 1:9fc6 */
BOOL sub_1_a056(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);                    /* 1:a056 */
BOOL sub_1_a1dc(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outx);                    /* 1:a1dc */
BOOL sub_1_a35e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a35e */
BOOL sub_1_a580(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a580 */
BOOL sub_1_a8b0(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:a8b0 */
BOOL sub_1_ab3e(WAP *w, WAPSPRITE *spr, int16_t x, int16_t y, int16_t *outy);                    /* 1:ab3e */
BOOL WAP_InitPal(WAP *w, int16_t arg);                                                           /* 1:ad2a */
BOOL sub_1_adbc(WAP *w, LPCSTR path);                                                            /* 1:adbc */
BOOL sub_1_aeb0(WAP *w);                                                                         /* 1:aeb0 */
BOOL sub_1_af24(WAP *w);                                                                         /* 1:af24 */
BOOL sub_1_af8e(WAP *w);                                                                         /* 1:af8e */
BOOL sub_1_b1d4(WAP *w);                                                                         /* 1:b1d4 */
BOOL sub_1_b3cc(WAP *w);                                                                         /* 1:b3cc */
BOOL sub_1_b52e(WAP *w, int16_t page);                                                           /* 1:b52e */
BOOL sub_1_b6a4(WAP *w);                                                                         /* 1:b6a4 */
BOOL sub_1_b91e(const char *name);                                                               /* 1:b91e */
BOOL sub_1_b980(const char *name);                                                               /* 1:b980 */
BOOL sub_1_b9d2(const char *name);                                                               /* 1:b9d2 */
int16_t sub_1_ba16(HWND hwnd, HINSTANCE inst);                                                   /* 1:ba16 */
int16_t sub_1_ba58(HWND hwnd, HINSTANCE inst);                                                   /* 1:ba58 */
BOOL sub_1_bac0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                               /* 1:bac0 */
BOOL sub_1_bba0(HWND dlg, UINT msg, WPARAM wParam, LPARAM lParam);                               /* 1:bba0 */
BOOL sub_1_bc38(int16_t slot);                                                                   /* 1:bc38 */
BOOL sub_1_bc9e(int16_t slot);                                                                   /* 1:bc9e */
void sub_1_bd72(HINSTANCE inst, HWND hwnd);                                                      /* 1:bd72 */
void sub_1_bda0(void);                                                                           /* 1:bda0 */
void sub_1_bdbe(const char *file);                                                               /* 1:bdbe */
void sub_1_be46(void);                                                                           /* 1:be46 */
void sub_1_be64(void);                                                                           /* 1:be64 */
void sub_1_bee0(void);                                                                           /* 1:bee0 */
void sub_1_bf0a(void);                                                                           /* 1:bf0a */
/* 2:a220 */
BOOL sub_2_a220(const int16_t *a, uint16_t ka, const int16_t *b, uint16_t kb, int16_t dx, int16_t dy, int16_t *out);
BOOL sub_2_a30c(WAP *w, HFILE f, const BITMAPINFOHEADER *bih, int16_t page);                     /* 2:a30c */
WAP *WAP_Init(HWND hwnd, int16_t arg);                                                           /* 2:a602 */
void sub_2_a77a(WAP *w);                                                                         /* 2:a77a */

#endif
