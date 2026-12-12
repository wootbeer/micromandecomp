"""bdf2h.py BDF NAME > font8x16.h: characters 32-126 of an 8x16 BDF font as the port's table
(the menu and dialog font, src/sys/font8x16.h)."""
import sys
path, name = sys.argv[1], sys.argv[2]
glyphs = {}; asc = 12; cur = None
for line in open(path, encoding='latin-1'):
    w = line.split()
    if not w: continue
    if w[0] == 'FONT_ASCENT': asc = int(w[1])
    elif w[0] == 'ENCODING': cur = {'enc': int(w[1])}
    elif w[0] == 'BBX' and cur is not None: cur['bbx'] = list(map(int, w[1:5]))
    elif w[0] == 'BITMAP' and cur is not None: cur['rows'] = []
    elif w[0] == 'ENDCHAR' and cur is not None:
        glyphs[cur['enc']] = cur; cur = None
    elif cur is not None and 'rows' in cur: cur['rows'].append(int(w[0], 16) >> (len(w[0]) * 4 - 8) if len(w[0]) > 2 else int(w[0], 16))
print('/* font8x16.h - %s, characters 32-126 converted from its BDF by tools/bdf2h.py (see FONT-LICENSE). */' % name)
print('/* characters 32-126, 16 rows of 8 pixels each, high bit on the left */')
print('static const unsigned char font8x16[95][16] = {')
for c in range(32, 127):
    g = glyphs[c]; bw, bh, bx, by = g['bbx']
    out = [0] * 16
    top = asc - (by + bh)          # row of the glyph's first bitmap row
    for i, r in enumerate(g['rows']):
        y = top + i
        if 0 <= y < 16: out[y] = (r >> bx if bx >= 0 else r << -bx) & 0xFF
    ch = repr(chr(c)) if chr(c) != "'" else '"\'"'
    print('    {%s}, /* %s */' % (','.join('0x%02X' % v for v in out), ch.replace('*/', '* /')))
print('};')
