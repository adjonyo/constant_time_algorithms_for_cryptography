#!/usr/bin/env python3
"""Convert a Stream/Teams transcript (.vtt) into plain text with one time mark per minute."""
import re
import sys

text = open(sys.argv[1], encoding='utf-8-sig').read().replace('\r', '')
out, last = [], -999
for block in re.split(r'\n\n+', text):
    lines = block.split('\n')
    for i, line in enumerate(lines):
        m = re.match(r'(\d+):(\d+):(\d+)\.\d+ -->', line)
        if m:
            seconds = int(m.group(1)) * 3600 + int(m.group(2)) * 60 + int(m.group(3))
            words = re.sub(r'</?v[^>]*>', '', ' '.join(lines[i + 1:]))
            if seconds - last >= 60:
                out.append('\n[%d:%02d:%02d] ' % (seconds // 3600, seconds % 3600 // 60, seconds % 60))
                last = seconds
            out.append(words + ' ')
            break
open(sys.argv[2], 'w').write(''.join(out).strip() + '\n')
