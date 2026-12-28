import re,json,sys
sys.path.insert(0,'build/rd9cmp'); from mark import M,split
p='omega-rd9/Source/Audio/Rd9Voices.h'; s=open('build/rd9cmp/base.h').read(); head,c=split(s)
def fmt(v,old):
    f=old.endswith('f'); t=old.rstrip('f'); v=float(f'{v:.3g}')
    if 'e' in t:
        e=int(t.split('e')[1]); m=f'{v/10**e:.4g}'; m=m if '.' in m else m+'.0'; out=f'{m}e{e}'
    else:
        out=f'{v:.6g}'; out=out if '.' in out else out+'.0'
    return out+('f' if f else '')
for voice,cls in (('bass','BassDrum'),('snare','SnareDrum'),('toms','Tom'),('rim','Rim'),('clap','Hands')):
    if voice not in sys.argv[1:]: continue
    q=json.load(open(f'build/rd9cmp/fit-{voice}.json'))['q']; k=0; t=c[cls]
    todo=[]
    for m in M[cls]:
        plain=m.replace('«','').replace('»','')
        if plain not in t: print('missing',m); continue
        def r(x):
            global k; k+=1; return fmt(float(x.group(1).rstrip('f'))*q[k-1],x.group(1))
        todo.append((t.index(plain),plain,m,r))
    # mark every number first, then write, since neighbouring snippets share text
    spans=[]
    for i,plain,m,r in todo:
        pos=i
        for part in re.split('(«[^»]*»)',m):
            if part.startswith('«'):
                old=part[1:-1]; spans.append((pos,pos+len(old),fmt(float(old.rstrip('f'))*q[k],old))); k+=1; pos+=len(old)
            else: pos+=len(part)
    for a,b,n in sorted(spans,reverse=True): t=t[:a]+n+t[b:]
    c[cls]=t; print(voice,k,len(q),q[k:])
open(p,'w',newline='\n').write(head+''.join(c.values()))
