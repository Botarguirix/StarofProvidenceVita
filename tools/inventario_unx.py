"""Inventario de un game.unx/data.win con bytecode 16: funciones, shaders, texturas, salas y objetos. Solo lee."""
import struct,sys,re
from pathlib import Path
b=Path(sys.argv[1]).read_bytes(); u=lambda o:struct.unpack_from('<I',b,o)[0]
ch={};o=8
while o<len(b)-8: ch[b[o:o+4].decode('latin1')]=(o+8,u(o+4)); o+=8+u(o+4)
def st(p): return b[p:b.index(b'\0',p)].decode('utf8','replace')
def lst(n): o=ch[n][0]; return [u(o+4+4*i) for i in range(u(o))]
g=ch['GEN8'][0]; print('juego',st(u(g+40)),'| ventana',u(g+60),u(g+64))
f=ch['FUNC'][0]; F=[(st(u(f+4+12*i)),u(f+8+12*i)) for i in range(u(f))]
sc={st(u(p)) for p in lst('SCPT')}; fn=sorted(((n,c) for n,c in F if n not in sc and not n.startswith('gml_') and c),key=lambda x:-x[1])
print('scripts',len(sc),'funciones integradas usadas',len(fn))
print('shaders',[st(u(p)) for p in lst('SHDR')])
for p in lst('TXTR'):
    q=u(p+4); i=b.find(b'IHDR',q,q+64); print('textura',struct.unpack_from('>II',b,i+4) if i>0 else b[q:q+8])
for p in lst('ROOM'): print('sala',st(u(p)),u(p+8),'x',u(p+12),'vel',u(p+16))
O=[st(u(p)) for p in lst('OBJT')]; Path(sys.argv[2]).write_text('\n'.join(O)); print('objetos',len(O))
for m in sys.argv[3:]:
    src=''.join(x.read_text('utf8','ignore') for x in Path(m).glob('*') if x.suffix in('.cpp','.h')); have=set(re.findall(r'\b([a-z][a-z0-9_]{2,})\b',src))
    no=[(n,c) for n,c in fn if n not in have]; print(f'\n{m}: faltan {len(no)} de {len(fn)}:',no)
