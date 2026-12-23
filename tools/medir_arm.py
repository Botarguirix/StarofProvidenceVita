"""Traduce ventanas de codigo gml_* con x64c.py (CarrionVita, solo lectura) y mide el tamano ARM. Salida solo en work/."""
import sys,os,subprocess,struct,time,io,contextlib
from concurrent.futures import ThreadPoolExecutor,as_completed
from pathlib import Path
exe=sys.argv[1]; tr=sys.argv[2]; out=Path('work/muestra'); opt=sys.argv[3] if len(sys.argv)>3 else '-Os'
with contextlib.redirect_stdout(io.StringIO()):
    sys.argv=['m',exe]; g={}; exec(compile(open('tools/medir_yyc.py',encoding='utf8').read(),'m','exec'),g)
rv=sorted({r for n,r in g['f'].items() if g['size'].get(r,0)}); sz=g['size']
W=[]; 
for k in range(12):
    i=int(len(rv)*(k+.5)/12); lo=rv[i]; j=i; acc=0
    while j<len(rv) and acc<30000 and sz[rv[j]]<25000 and (j==i or rv[j]-(rv[j-1]+sz[rv[j-1]])<4096): acc+=sz[rv[j]]; j+=1
    if j==i: continue
    hi=rv[j-1]+sz[rv[j-1]]; W.append((lo,hi,acc,j-i))
env=dict(os.environ,PATH='C:/msys64/ucrt64/bin;C:/vitasdk/bin;'+os.environ['PATH'])
def una(a):
    k,(lo,hi,acc,n)=a; d=out/f'v{k}'; d.mkdir(exist_ok=True); dis=out/f'dis{k}.txt'
    with open(dis,'w') as f: subprocess.run(['C:/msys64/ucrt64/bin/objdump.exe','-d','-M','intel','--no-show-raw-insn',f'--start-address={0x140000000+lo:#x}',f'--stop-address={0x140000000+hi:#x}',exe],stdout=f,env=env,check=True)
    open(str(dis)+'.extra','w').close()
    p=subprocess.run([sys.executable,'-I',tr+'/x64c.py',exe,str(dis),str(d),f'rva:{lo:X}-{hi:X}','200000'],capture_output=True,text=True,env=env)
    log=p.stdout+p.stderr[-600:]; T=0; ok=0; err=''; t=time.time()
    cs=list(d.glob('t*.c'))
    for c in cs:
        o=c.with_suffix('.o')
        q=subprocess.run(['C:/vitasdk/bin/arm-vita-eabi-gcc.exe',opt,'-w','-mthumb','-mcpu=cortex-a9','-mfpu=neon','-mfloat-abi=hard','-I',tr,'-c',str(c),'-o',str(o)],capture_output=True,text=True,env=env)
        if q.returncode: err=q.stderr[:300]; continue
        r=subprocess.run(['C:/vitasdk/bin/arm-vita-eabi-size.exe',str(o)],capture_output=True,text=True,env=env).stdout.split('\n')[1].split(); T+=int(r[0]); ok+=1
    return k,hi-lo,acc,n,T,ok,len(cs),time.time()-t,log,err
A=B=0
with ThreadPoolExecutor(3) as ex:
    for k,span,acc,n,T,ok,nc,t,log,err in (f.result() for f in as_completed([ex.submit(una,a) for a in enumerate(W)])):
        print(f'ventana {k}: {n} func, x64 {span} B -> ARM {T} B (x{T/span:.2f}) {ok}/{nc} archivos {t:.0f}s\n   {log.strip()[:500]}\n   {err}',flush=True)
        if ok==nc and nc: A+=span;B+=T
if A: print(f'MEDIA x{B/A:.2f} -> {40.6*B/A:.0f} MiB de ARM para 40,6 MiB')
