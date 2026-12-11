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

#define F2(n) {offsetof(WAPSPRITE, f##n), 0x##n, 2}
#define F4(n) {offsetof(WAPSPRITE, f##n), 0x##n, 4}

static const FIELD fields[] = {
    F2(00), F2(02), F2(04), F2(06), F2(08), F2(0a), F2(0c), F2(0e), F2(10), F2(12), F2(14), F2(16),
    F2(18), F2(1a), F2(1c), F2(1e), F2(20), F2(22), F2(24), F2(26), F2(28), F2(2a), F2(2c), F2(2e),
    F2(30), F2(32), F2(34), F2(36), F2(38), F2(3a), F2(3c), F2(3e), F2(40), F2(42), F2(44), F2(46),
    F2(48), F4(4a), F2(4e), F2(50), F2(52), F2(54), F2(56), F2(58), F2(5a), F2(5c), F2(5e), F2(60),
    F2(62), F2(64), F2(66), F2(68), F2(6a), F2(6c), F2(6e), F2(70), F2(72), F2(74), F2(76), F2(7c),
    F2(7e), F2(80), F2(82), F2(88), F2(8a), F2(8c), F4(b6), F2(ba), F2(bc), F2(be), F2(c0), F2(c2),
    F2(c4), F2(c6), F2(c8), F2(ca), F2(cc), F2(ce), F2(d0), F2(d2), F2(d4), F2(d6), F2(d8), F2(da),
    F2(dc), F2(de), F4(e0), F2(e4), F2(e6), F2(e8), F2(ea), F2(ec), F2(ee), F2(f0), F2(f2), F2(f4),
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
