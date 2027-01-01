#!/usr/bin/env python3
"""Acrescenta o nome da funcao (analysis/symbols.txt) a cada endereco pc=/ra=/entry= de um log."""
import bisect, pathlib, re, sys

raiz = pathlib.Path(__file__).resolve().parent.parent
funcs = [(int(a, 16), int(s, 16), n) for a, s, n in
         (l.split(' ', 2) for l in (raiz / 'analysis/symbols.txt').read_text().splitlines())]
inicios = [f[0] for f in funcs]

def nome(m):
    addr = int(m.group(2), 16)
    i = bisect.bisect(inicios, addr) - 1
    if i >= 0 and addr < funcs[i][0] + max(funcs[i][1], 4):
        return f'{m.group(0)}<{funcs[i][2]}+{addr - funcs[i][0]:x}>'
    return m.group(0)

for linha in open(sys.argv[1], errors='replace'):
    sys.stdout.write(re.sub(r'\b(pc|ra|entry)=(?:0x)?([0-9a-f]+)', nome, linha))
