#!/usr/bin/env python3
"""privacy.py FILE-OR-FOLDER.. : looks for anything of the person or the computer it was made on in what is going to be public. Stops with 1 when it finds some.
What to look for is asked from this computer when it runs; none of it stands here. It never prints what it found, only what kind and where.
An APK may hold nothing but the files in ALLOWED. First it proves on made-up files that it finds every kind."""
import io, os, re, subprocess, sys, tempfile, zipfile

ALLOWED = [r'AndroidManifest\.xml', r'resources\.arsc', r'classes\d*\.dex', r'lib/(arm64-v8a|x86_64)/libdrawslop\.so', r'res/mipmap[\w-]*/icon[\w]*\.(png|xml|webp)', r'META-INF/(DRAWSLOP\.(SF|RSA)|MANIFEST\.MF)']

def ask(*c):
    try: return subprocess.run(c, capture_output=True, text=True, timeout=20).stdout.strip()
    except Exception: return ''

def words():
    w = {}
    def put(kind, s, least=4):
        s = (s or '').strip().lower()
        if len(s) >= least: w.setdefault(s, kind)
    put('account name', ask('id', '-un'), 3)
    put('home folder', os.path.expanduser('~'))
    for n in (ask('id', '-F'), ask('git', 'config', '--global', 'user.name'), ask('git', 'config', 'user.name')):
        put('name of a person', n)
        for p in n.split(): put('name of a person', p)
    for n in (ask('git', 'config', '--global', 'user.email'), ask('git', 'config', 'user.email')):
        put('e-mail', n)
        if '@' in n and not re.search(r'@(gmail|icloud|me|outlook|hotmail|users\.noreply\.github)\.', n): put('e-mail domain', n.split('@')[1])
    for n in (ask('hostname'), ask('hostname', '-s'), ask('scutil', '--get', 'LocalHostName'), ask('scutil', '--get', 'ComputerName')): put('name of this computer', n, 5)
    try: everyday = {x.strip().lower() for x in open('/usr/share/dict/words')}
    except OSError: everyday = set()
    try:
        for l in open(os.path.expanduser('~/.ssh/config')):
            p = l.split()
            if len(p) > 1 and p[0].lower() in ('host', 'hostname'):
                for h in p[1:]:
                    if re.search(r'[*?]|^(git\.|ssh\.)?(github|gitlab|bitbucket)\.', h): continue
                    # An everyday word (Android calls what it draws on a Surface) counts only where it is the name of a computer.
                    for q in ['//' + h, '@' + h, h + '.local', h + '.lan'] if h.lower() in everyday else [h]: put('name of another computer', q, 5)
    except OSError: pass
    d = os.environ.get('LICENSED', '')
    if os.path.isdir(d):
        for f in os.listdir(d):
            if f.endswith('.slopbrush'): put('licensed brush set', f[:-10], 8)
    return w

PATTERNS = {'path of a home folder': rb'(?i)(/users/|/home/|[a-z]:\\users\\)[a-z0-9_.-]+', 'e-mail': rb'(?i)[a-z0-9][a-z0-9._+-]{2,}@[a-z0-9-]{2,}(\.[a-z0-9-]{2,})*\.[a-z]{2,6}\b',
            'address in a network': rb'(?<![\d.])(10\.\d{1,3}|192\.168|172\.(1[6-9]|2\d|3[01])|100\.(6[4-9]|[7-9]\d|1[01]\d|12[0-7])|169\.254)\.\d{1,3}\.\d{1,3}(?![\d.])', 'brush file': rb'(?i)"presets":\[\{', 'private key': rb'-----BEGIN [A-Z ]*PRIVATE KEY'}

def look(name, b, w, out):
    """b as it is, and what is left of it when every second byte is a zero (how Android and Windows keep text)."""
    wide = b''.join(m.group(0)[::2] + b'\n' for m in re.finditer(rb'(?:[\x20-\x7e]\x00){4,}', b))
    for t in (b, wide):
        low = t.lower()
        for s, kind in w.items():
            if s.encode() in low or s.encode('utf-16-le') in low: out.add((kind, name))
        for kind, p in PATTERNS.items():
            if re.search(p, t): out.add((kind, name))
    for s, kind in w.items():
        if s in os.path.basename(name).lower(): out.add((kind + ' in the name of a file', name))
    if b[:4] == b'PK\x03\x04':
        z = zipfile.ZipFile(io.BytesIO(b))
        for i in z.namelist():
            if name.endswith('.apk') and not any(re.fullmatch(a, i) for a in ALLOWED): out.add(('a file that does not belong in the app', name + ' > ' + i))
            look(name + ' > ' + i, z.read(i), w, out)

def check(paths, w):
    out = set(); n = 0
    for p in paths:
        for f in [p] if os.path.isfile(p) else [os.path.join(r, f) for r, _, fs in os.walk(p) for f in fs]:
            n += 1; look(f, open(f, 'rb').read(), w, out)
    return n, out

def prove(w):
    tries = [(k, s) for s, k in w.items()] + [('path of a home folder', '/Users/someone/x.c'), ('path of a home folder', 'C:\\Users\\someone\\x'), ('e-mail', 'some.one@example.org'), ('address in a network', 'at 192.168.1.20 now'), ('address in a network', '100.101.2.3'), ('brush file', '{"presets":[{"name"'), ('private key', '-----BEGIN PRIVATE KEY')]
    with tempfile.TemporaryDirectory() as d:
        for kind, s in tries:
            for enc in ('utf-8', 'utf-16-le'):
                z = io.BytesIO()
                with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as q: q.writestr('classes.dex', b'\x01\x02\xff' + s.encode(enc) + b'\x00\x00\xff')
                f = os.path.join(d, 't.apk'); open(f, 'wb').write(z.getvalue())
                if not any(k == kind for k, _ in check([f], w)[1]): sys.exit(f'privacy check BROKEN: does not find: {kind} ({enc})')
        z = io.BytesIO()
        with zipfile.ZipFile(z, 'w') as q: q.writestr('assets/painting.slop', b'x')
        open(f, 'wb').write(z.getvalue())
        if not check([f], w)[1]: sys.exit('privacy check BROKEN: lets a strange file through')
    return len(tries)

w = words(); kinds = sorted(set(w.values()))
if not {'account name', 'home folder', 'name of this computer'} <= set(kinds): sys.exit('privacy check BROKEN: this computer did not say its names')
k = prove(w); n, out = check(sys.argv[1:], w)
if n == 0: sys.exit('privacy check: nothing to look at')
for kind, f in sorted(out): print(f'PRIVATE: {kind} in {f}')
print(f'privacy check: {n} files, {len(w)} words of {len(kinds)} kinds, {k} proofs: ' + (f'{len(out)} FOUND' if out else 'clean'))
sys.exit(1 if out else 0)
