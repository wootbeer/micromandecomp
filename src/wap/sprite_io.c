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
    F2(0x00, f00), F2(0x02, f02), F2(0x04, f04), F2(0x06, f06), F2(0x08, f08), F2(0x0a, f0a),
    F2(0x0c, f0c), F2(0x0e, f0e), F2(0x10, f10), F2(0x12, f12), F2(0x14, f14), F2(0x16, f16),
    F2(0x18, f18), F2(0x1a, f1a), F2(0x1c, f1c), F2(0x1e, f1e), F2(0x20, f20), F2(0x22, f22),
    F2(0x24, f24), F2(0x26, f26), F2(0x28, f28), F2(0x2a, f2a), F2(0x2c, f2c), F2(0x2e, f2e),
    F2(0x30, f30), F2(0x32, f32), F2(0x34, f34), F2(0x36, f36), F2(0x38, f38), F2(0x3a, f3a),
    F2(0x3c, f3c), F2(0x3e, f3e), F2(0x40, f40), F2(0x42, f42), F2(0x44, f44), F2(0x46, f46),
    F2(0x48, f48), F4(0x4a, f4a), F2(0x4e, f4e), F2(0x50, f50), F2(0x52, f52), F2(0x54, f54),
    F2(0x56, f56), F2(0x58, f58), F2(0x5a, f5a), F2(0x5c, f5c), F2(0x5e, f5e), F2(0x60, f60),
    F2(0x62, f62), F2(0x64, f64), F2(0x66, f66), F2(0x68, f68), F2(0x6a, f6a), F2(0x6c, f6c),
    F2(0x6e, f6e), F2(0x70, f70), F2(0x72, f72), F2(0x74, f74), F2(0x76, f76), F2(0x7c, f7c),
    F2(0x7e, f7e), F2(0x80, f80), F2(0x82, f82), F2(0x88, f88), F2(0x8a, f8a), F2(0x8c, f8c),
    F4(0xb6, fb6), F2(0xba, fba), F2(0xbc, fbc), F2(0xbe, fbe), F2(0xc0, fc0), F2(0xc2, fc2),
    F2(0xc4, fc4), F2(0xc6, fc6), F2(0xc8, fc8), F2(0xca, fca), F2(0xcc, fcc), F2(0xce, fce),
    F2(0xd0, fd0), F2(0xd2, fd2), F2(0xd4, fd4), F2(0xd6, fd6), F2(0xd8, fd8), F2(0xda, fda),
    F2(0xdc, fdc), F2(0xde, fde), F4(0xe0, fe0), F2(0xe4, fe4), F2(0xe6, fe6), F2(0xe8, fe8),
    F2(0xea, fea), F2(0xec, fec), F2(0xee, fee), F2(0xf0, ff0), F2(0xf2, ff2), F2(0xf4, ff4),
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
