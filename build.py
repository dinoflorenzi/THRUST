import re, subprocess, sys
if len(sys.argv) > 1:   # python3 build.py <clone di thrust-c64>: sprite originali al posto di quelli propri
    subprocess.run(['python3', 'conv_sprites_m5.py', sys.argv[1]], check=True)
L = 'lwasm'
def run():
    return subprocess.run([L, '--decb', '--6809', '-s', '-lall.lst', '-othrust_m5_all.bin', 'thrust_m5_bank.asm'], capture_output=True, text=True)
for _ in range(30):
    r = run(); out = r.stdout + r.stderr
    if r.returncode == 0: break
    errs = re.findall(r'(\S+)\((\d+)\) : ERROR : Byte overflow', out)
    if not errs: print(out); sys.exit(1)
    for f, n in errs:
        s = open(f).read().split('\n'); n = int(n)
        new = re.sub(r'(\s)B(RA|SR|EQ|NE|CS|CC|LO|HS|HI|LS|MI|PL|LT|GT|LE|GE)( +)', r'\1LB\2\3', s[n-1], count=1)
        assert new != s[n-1], s[n-1]; s[n-1] = new; open(f, 'w').write('\n'.join(s)); print('lungo', f, n, new.strip())
else: sys.exit('troppi tentativi')
r = subprocess.run([L, '--decb', '--6809', '-s', '-lb5.lst', '-othrb5.bin', 'thrust_m5_b5.asm']); 
subprocess.run(['python3', 'split_m4a.py', 'thrust_m5_all.bin'])
