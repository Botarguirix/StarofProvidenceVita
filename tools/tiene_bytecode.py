"""Dice si una build de GameMaker trae bytecode (chunk CODE). Uso: tiene_bytecode.py CARPETA. Solo lee."""
import struct, sys, hashlib
from pathlib import Path
for f in sorted(p for p in Path(sys.argv[1]).rglob('*') if p.is_file()):
    b = f.read_bytes()
    if b[:4] == b'\x7fELF':
        print(f.name, len(b), 'ELF', {1: 32, 2: 64}[b[4]], 'bits, maquina', struct.unpack_from('<H', b, 18)[0], '| nombres gml_:', b.count(b'gml_'))
    if b[:4] != b'FORM': continue
    print(f.name, len(b), hashlib.sha256(b).hexdigest())
    u = lambda o: struct.unpack_from('<I', b, o)[0]
    ch, o = {}, 8
    while o < len(b) - 8:
        ch[b[o:o+4].decode('latin1')] = (o + 8, u(o + 4)); o += 8 + u(o + 4)
    g = ch['GEN8'][0]; print('  bytecode', b[g+1], '| version IDE', [u(g + 44 + 4*i) for i in range(4)])
    print('  ', {n: (s, u(p) if s >= 4 else 0) for n, (p, s) in ch.items()})
    c = ch.get('CODE', (0, 0)); print('  >>> CODE:', f'{c[1]} bytes, {u(c[0])} entradas: TRAE BYTECODE' if c[1] > 4 else 'no hay: YYC')
