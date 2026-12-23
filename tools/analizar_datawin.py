"""Resumen de viabilidad de un data.win y su .exe (solo lectura)."""
import struct,sys,hashlib,re
from pathlib import Path
g=Path(sys.argv[1]); d=(g/'data.win').read_bytes()
u=lambda o:struct.unpack_from('<I',d,o)[0]
for n in ['data.win','Star of Providence.exe']:
    b=(g/n).read_bytes(); print(n,len(b),hashlib.sha256(b).hexdigest())
exe=b
ch={};o=8
while o<len(d)-8:
    n=d[o:o+4].decode('latin1');s=u(o+4);ch[n]=(o+8,s);o+=8+s
print('\nCHUNKS');
for n,(o,s) in ch.items(): print(f'  {n} {s:>10} primer_u32={u(o) if s>=4 else None}')
def st(p):
    return d[p:d.index(b'\0',p)].decode('utf8','replace') if 0<p<len(d) else '?'
o=ch['GEN8'][0]; print('\nGEN8 bytecode',d[o+1],'nombre',st(u(o+4)),'version IDE',[u(o+44+4*i) for i in range(4)],'ventana',u(o+60),u(o+64))
def lst(n):
    o=ch[n][0]; return [u(o+4+4*i) for i in range(u(o))] if n in ch and ch[n][1]>=4 else []
for n in ['SPRT','OBJT','SHDR','FONT','SOND','BGND','PATH','TMLN','EXTN']:
    l=lst(n); print(n,len(l), [st(u(p)) for p in l][:400] if n in('SHDR','FONT','EXTN') else '')
o,s=ch.get('TXTR',(0,0)); print('TXTR',u(o))
for m in re.finditer(rb'\x89PNG\r\n\x1a\n....IHDR(.{8})|(2zoq|fioq)(....)',d[o:o+s],re.S):
    print('  ',m.group(2) or b'PNG', struct.unpack('>II',m.group(1)) if m.group(1) else struct.unpack('<HH',m.group(3)))
pe=struct.unpack_from('<I',exe,0x3c)[0]; mach,ns=struct.unpack_from('<HH',exe,pe+4); os_=struct.unpack_from('<H',exe,pe+20)[0]
print('\nPE maquina',hex(mach))
for i in range(ns):
    q=pe+24+os_+40*i; vs,va,rs,ra=struct.unpack_from('<4I',exe,q+8); print('  ',exe[q:q+8].rstrip(b'\0').decode(),'virtual',vs,'raw',rs)
names=set(re.findall(rb'gml_(?:Object|Script|Room|GlobalScript|RoomCC)_[A-Za-z0-9_@]+',exe)); 
from collections import Counter
print('nombres gml_ en exe',len(names),Counter(n.split(b'_')[1].decode() for n in names))
print('PDB',re.findall(rb'[ -~]+\.pdb',exe)[:3]); print('version runtime',set(re.findall(rb'20\d\d\.\d+\.\d+\.\d+',exe+d)))
