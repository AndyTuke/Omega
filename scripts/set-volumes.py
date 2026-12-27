# Writes the volumes scripts/levels.sh tune found into the factory presets: python scripts/set-volumes.py <types>, from the repository root.
import re,sys,glob
ids={'sds3':'output','sy1':'ch.1.output'} # sy1: channel 2 keeps its balance with 1
only=sys.argv[1:]
for f in glob.glob('build/levels/*.txt'):
    t=f.replace('\\','/').split('/')[-1][:-4]
    if only and t not in only: continue
    p=glob.glob(f'omega-{t}/Source/Plugin/*FactoryPresets.h')[0]
    s=open(p,encoding='utf-8').read(); vid=ids.get(t,'volume')
    for line in open(f,encoding='utf-8'):
        m=re.match(r'\S+\s+(.*?)\s+-?[\d.]+ LUFS.*VOLUME ([\d.]+)',line)
        if not m: continue
        name,v=m[1],float(m[2])
        if t=='rd78': v=min(1,v)
        i=s.index('{ "%s"'%name)
        j=s.index('{ { "',i); # knob list
        d=0;k=j
        while True:
            if s[k]=='{': d+=1
            if s[k]=='}':
                d-=1
                if d==0: break
            k+=1
        knobs=s[j:k+1]
        pat=r'\{ "%s", [\d.]+f \}'%vid
        new='{ "%s", %.2ff }'%(vid,v)
        if t=='sy1':
            old=float(re.search(r'"ch.1.output", ([\d.]+)f',knobs)[1])
            knobs=re.sub(r'("ch.2.output", )([\d.]+)f',lambda o:'%s%.2ff'%(o[1],min(1,float(o[2])*v/old)),knobs)
        knobs=re.sub(pat,new,knobs) if re.search(pat,knobs) else knobs[:-1].rstrip()+', '+new+' }'
        s=s[:j]+knobs+s[k+1:]
    open(p,'w',encoding='utf-8',newline='\n').write(s)
