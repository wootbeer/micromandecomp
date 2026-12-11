/* sprite_io.c: a sprite to and from the 0xF6 bytes the original kept in a save slot (MICRO1.GSF),
 * the sprite's memory as it was. Words and dwords are little-endian at their offsets. Pointers
 * (tables, other sprites, the room object, the behaviours) were far pointers into that run of the
 * game: they are written as 0, and loading keeps the sprite's own. */
#include "wap.h"


typedef struct {
    size_t field;               /* offset in WAPSPRITE */
    uint16_t ofs;               /* offset in the original */
    uint8_t size;               /* 2 or 4 */
} FIELD;

/* F2(offset in the original, field): a word; F4: a dword */
#define F2(o, f) {offsetof(WAPSPRITE, f), o, 2}
#define F4(o, f) {offsetof(WAPSPRITE, f), o, 4}

static const FIELD fields[] = {
    F2(0x00, id), F2(0x02, tag), F2(0x04, x), F2(0x06, y), F2(0x08, f08), F2(0x0a, f0a),
    F2(0x0c, image), F2(0x0e, frame), F2(0x10, width), F2(0x12, height), F2(0x14, f14), F2(0x16, wait),
    F2(0x18, cls), F2(0x1a, f1a), F2(0x1c, flags), F2(0x1e, draw_flags), F2(0x20, obj_flags), F2(0x22, f22),
    F2(0x24, f24), F2(0x26, f26), F2(0x28, f28), F2(0x2a, f2a), F2(0x2c, f2c), F2(0x2e, step),
    F2(0x30, step2), F2(0x32, counter1), F2(0x34, counter2), F2(0x36, timer), F2(0x38, timer2), F2(0x3a, f3a),
    F2(0x3c, f3c), F2(0x3e, f3e), F2(0x40, f40), F2(0x42, f42), F2(0x44, f44), F2(0x46, f46),
    F2(0x48, f48), F4(0x4a, score), F2(0x4e, points), F2(0x50, energy), F2(0x52, hit_x), F2(0x54, hit_y),
    F2(0x56, dir), F2(0x58, f58), F2(0x5a, f5a), F2(0x5c, facing), F2(0x5e, gun_x), F2(0x60, gun_y),
    F2(0x62, f62), F2(0x64, damage), F2(0x66, f66), F2(0x68, anim_step), F2(0x6a, hit_state), F2(0x6c, prev_state),
    F2(0x6e, f6e), F2(0x70, state), F2(0x72, f72), F2(0x74, move_flags), F2(0x76, jump_step), F2(0x7c, jump_rise),
    F2(0x7e, jump_count), F2(0x80, jump_len), F2(0x82, fall_step), F2(0x88, fall_accel), F2(0x8a, fall_count), F2(0x8c, fall_max),
    F4(0xb6, fb6), F2(0xba, clip_left), F2(0xbc, clip_top), F2(0xbe, clip_right), F2(0xc0, clip_bottom), F2(0xc2, box_left),
    F2(0xc4, box_top), F2(0xc6, box_right), F2(0xc8, box_bottom), F2(0xca, body_left), F2(0xcc, body_top), F2(0xce, body_right),
    F2(0xd0, body_bottom), F2(0xd2, drawn_row), F2(0xd4, drawn_left), F2(0xd6, drawn_top), F2(0xd8, drawn_right), F2(0xda, drawn_bottom),
    F2(0xdc, drawn_width), F2(0xde, drawn_height), F4(0xe0, drawn_ofs), F2(0xe4, old_row), F2(0xe6, old_left), F2(0xe8, old_top),
    F2(0xea, old_right), F2(0xec, old_bottom), F2(0xee, old_width), F2(0xf0, old_height), F2(0xf2, ff2), F2(0xf4, ff4),
};

void wap_sprite_pack(uint8_t *dst, const WAPSPRITE *spr)
{
    const uint8_t *s = (const uint8_t *)spr;
    size_t i;

    memset(dst, 0, WAPSPRITE_SIZE);
    for (i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        uint32_t v = 0;
        if (fields[i].size == 2) {
            uint16_t w;
            memcpy(&w, s + fields[i].field, 2);
            v = w;
        } else {
            memcpy(&v, s + fields[i].field, 4);
        }
        dst[fields[i].ofs] = (uint8_t)v;
        dst[fields[i].ofs + 1] = (uint8_t)(v >> 8);
        if (fields[i].size == 4) {
            dst[fields[i].ofs + 2] = (uint8_t)(v >> 16);
            dst[fields[i].ofs + 3] = (uint8_t)(v >> 24);
        }
    }
}

void wap_sprite_unpack(WAPSPRITE *spr, const uint8_t *src)
{
    uint8_t *d = (uint8_t *)spr;
    size_t i;

    for (i = 0; i < sizeof fields / sizeof fields[0]; i++) {
        const uint8_t *p = src + fields[i].ofs;
        if (fields[i].size == 2) {
            uint16_t w = (uint16_t)(p[0] | p[1] << 8);
            memcpy(d + fields[i].field, &w, 2);
        } else {
            uint32_t v = p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
            memcpy(d + fields[i].field, &v, 4);
        }
    }
}

/* the records read from files must keep the original's sizes */
_Static_assert(sizeof(WAPPAT) == 0x28, "WAPPAT");
_Static_assert(sizeof(WAPTILE) == 0x18, "WAPTILE");
_Static_assert(sizeof(WAPOBJ) == 0x66, "WAPOBJ");
