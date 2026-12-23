"""Mide el codigo gml_* de un YYC x64: nombre->funcion (tabla del exe) y tamano (.pdata)."""
import struct,sys,bisect,re
from collections import Counter,defaultdict
from pathlib import Path
import numpy as np
b=Path(sys.argv[1]).read_bytes(); pe=struct.unpack_from('<I',b,0x3c)[0]
base=struct.unpack_from('<Q',b,pe+24+24)[0]; ns=struct.unpack_from('<H',b,pe+6)[0]; os_=struct.unpack_from('<H',b,pe+20)[0]
S={}
for i in range(ns):
    q=pe+24+os_+40*i; n=b[q:q+8].rstrip(b'\0').decode(); vs,va,rs,ra=struct.unpack_from('<4I',b,q+8); S[n]=(va,vs,ra,rs)
tva,tvs=S['.text'][:2]
def off(r):
    for va,vs,ra,rs in S.values():
        if va<=r<va+rs: return r-va+ra
pd=S['.pdata']; a=np.frombuffer(b,'<u4',count=pd[3]//12*3,offset=pd[2]).reshape(-1,3); a=a[a[:,0]>0]
beg=a[:,0]; end=a[:,1]
# trozos encadenados: unir a su funcion raiz
root={}
rows={int(x[0]):x for x in a}
def raiz(x):
    for _ in range(20):
        o=off(int(x[2])); 
        if o is None or not (b[o]>>3)&4: return int(x[0])
        c=b[o+2]; p=o+4+2*((c+1)&~1); nb=struct.unpack_from('<I',b,p)[0]
        if nb not in rows: return int(x[0])
        x=rows[nb]
    return int(x[0])
size=Counter()
for x in a: size[raiz(x)]+=int(x[1]-x[0])
print('funciones .pdata',len(a),'raices',len(size),'MiB en .pdata %.1f'%(sum(size.values())/2**20))
f={}
for sn in ['.rdata','.data']:
    va,vs,ra,rs=S[sn]; w=np.frombuffer(b,'<u8',count=rs//8,offset=ra)
    r=w-np.uint64(base)
    rd0,rd1=S['.rdata'][0],S['.rdata'][0]+S['.rdata'][1]
    isstr=(r>=rd0)&(r<rd1); istx=(r>=tva)&(r<tva+tvs)
    for i in np.nonzero(isstr[:-1]&istx[1:])[0]:
        o=off(int(r[i]))
        if b[o:o+4]==b'gml_':
            f[b[o:b.index(b'\0',o)].decode()]=int(r[i+1])
print('gml_ con direccion',len(f)); g=defaultdict(lambda:[0,0]); top=[]; seen=set()
for n,r in f.items():
    if r in seen: continue
    seen.add(r); s=size.get(r,0); k=n.split('_')[1]; g[k][0]+=1; g[k][1]+=s; top.append((s,n))
for k,(c,s) in g.items(): print(f'  {k}: {c} funciones, {s/2**20:.1f} MiB')
T=sum(s for s,_ in top); print('TOTAL gml %.1f MiB; sin tamano %d'%(T/2**20,sum(1 for s,_ in top if not s)))
top.sort(reverse=True)
for s,n in top[:25]: print(f'  {s/1024:8.0f} KiB {n}')
