"""Consulta rapida del GML decompilado (decomp/, solo local). Primera vez: une todo en decomp/todo.txt.
gml.py usos FUNCION...   primeras llamadas de cada funcion      gml.py re EXPRESION [max]   lineas que casan      gml.py ver NOMBRE"""
import re, sys
from pathlib import Path
T = Path('decomp/todo.txt')
if not T.exists():
    with open(T, 'w', encoding='utf8') as o:
        for f in sorted(Path('decomp/CodeEntries').glob('*.gml')):
            n = f.stem[4:]; o.writelines(f'{n}:{i}: {l}\n' for i, l in enumerate(f.read_text('utf8', 'replace').splitlines(), 1))
s = T.read_text('utf8'); q = sys.argv[1]; sys.stdout.reconfigure(encoding='utf8')
if q == 'usos':
    from collections import Counter
    for f in sys.argv[2:]:
        c = Counter(re.sub(r'^(\S+?):\d+:\s*', '', m[0]).strip()[:190] for m in re.finditer(r'^.*\b' + re.escape(f) + r'\(.*$', s, re.M))
        print('##', f, sum(c.values()));  [print('   ', n, l) for l, n in c.most_common(4)]
elif q == 're':
    k = 0
    for m in re.finditer(r'^.*(?:' + sys.argv[2] + r').*$', s, re.M):
        print(m[0][:220]); k += 1
        if k >= int(sys.argv[3] if len(sys.argv) > 3 else 40): break
else: print(re.sub(r'(?m)^\S+?:(\d+): ', r'\1 ', '\n'.join(re.findall(r'(?m)^' + re.escape(sys.argv[2]) + r':\d+: .*$', s))))
