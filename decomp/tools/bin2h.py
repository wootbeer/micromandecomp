#!/usr/bin/env python3
"""bin2h.py FILE NAME OUT.h: a file as a C array (for data built into the program)."""
import sys
data = open(sys.argv[1], 'rb').read()
name = sys.argv[2]
lines = ['/* %s, %d bytes, written by decomp/tools/bin2h.py */' % (sys.argv[1].replace('\\', '/').split('/')[-1], len(data)),
         'static const unsigned char %s[%d] = {' % (name, len(data))]
for i in range(0, len(data), 24):
    lines.append('    ' + ','.join(str(b) for b in data[i:i + 24]) + ',')
lines.append('};')
open(sys.argv[3], 'w').write('\n'.join(lines) + '\n')
