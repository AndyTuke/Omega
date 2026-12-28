import warnings; warnings.filterwarnings('ignore')
import sys,json,time,subprocess,random
src=open('tools/recordings/compare-rd9.py').read().replace('\nmain()\n','\n'); exec(src)
folder="D:/Andy Tuke/Music - Samples/Zenhiser/TR909 The Drum Machine"
voice=sys.argv[1]; budget=float(sys.argv[2]); seed=int(sys.argv[3]) if len(sys.argv)>3 else 1
cls={'bass':'BassDrum','snare':'SnareDrum','low':'Tom','mid':'Tom','hi':'Tom','toms':'Tom','rim':'Rim','clap':'Hands'}[voice]
names=json.load(open('build/rd9cmp/tune/names.json'))[cls]
vs=('low','mid','hi') if voice=='toms' else (voice,)
order={'bass':['bassTune','bassAttack','bassDecay'],'snare':['snareTune','snareTone','snareSnappy']}
SOS=[butter(2,[hz/2**.5,hz*2**.5],"band",fs=RATE,output="sos") for hz in BANDS]
g={}
for d,_,fs in os.walk(folder):
    if 'Drum Kit' not in d: continue
    for f in fs:
        if not f.lower().endswith('.wav'): continue
        v,h,k=understand(f)
        if v not in vs or (v=='bass' and h not in (0.0,)) or (v!='bass' and h): continue
        a=[k.get(n,.5) for n in order.get(v,[v+'Tune',v+'Decay'])]
        if None in a: continue
        a=(a+[.5]*5)[:5]
        g.setdefault((v,tuple(a)),[]).append(os.path.join(d,f))
keys=sorted(g); random.Random(3).shuffle(keys)
n={'toms':18}.get(voice,14)
if voice in('bass','snare'):  # corners and middle first
    want=[k for k in keys if all(x in(0.,.5,1.) or i>2 for i,x in enumerate(k[1]))]; keys=(want+[k for k in keys if k not in want])
keys=keys[:n]
sec={'bass':.7,'snare':.45,'rim':.3,'clap':.7}.get(voice,.9)
def meas(x):
    global RATE
    x=np.concatenate([x[:int(sec*RATE)],np.zeros(max(0,int((sec+.05)*RATE)-len(x)))]); return measure_s(x)
def measure_s(x):
    grid=np.array([smooth((lambda y:y*y)(sosfilt(s,x)),8 if hz>200 else 16) for s,hz in zip(SOS,BANDS)])
    top=grid.max(); at=[min(int((m+8)*RATE/1000),grid.shape[1]-1) for m in MOM]; lv=10*np.log10(grid[:,at]/top+1e-9)
    e=smooth(x*x,10); db=10*np.log10(e/e.max()+1e-12); pk=int(np.argmax(e))
    return lv,np.array([max(0,(np.nonzero(db>-d)[0][-1]-pk)/48) for d in(10,20,30,40)]),peakpitch(x)
MOM=[1,4,9,15,25,40,60,80,120,160,240,320,450,600] if voice not in('rim','clap') else [0,2,4,7,10,13,16,20,24,28,33,40,50,60,80,110,150,200]
theirs=[[np.nanmedian(np.array(m),0) for m in zip(*[meas(load(p)) for p in g[k]])] for k in keys]
V={"bass":1,"snare":2,"low":3,"mid":4,"hi":5,"rim":6,"clap":7}
P=subprocess.Popen([os.environ.get('HIT','D:/Dev/Omega/build/rd9cmp/hit.exe')],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
N=len(names); extra=2 if voice=='toms' else 0
def render(q,k):
    q=list(q)
    if voice=='toms':
        s={'low':1,'mid':q[N],'hi':q[N+1]}[k[0]]; q=q[:N]; q[0]*=s
    P.stdin.write((f"{V[k[0]]} {len(q)} "+' '.join(f'{x:.6g}' for x in q)+' '+' '.join(map(str,k[1]))+f" 6 {sec}\n").encode()); P.stdin.flush()
    m=int(sec*96000+1e-3)
    x=np.frombuffer(P.stdout.read(((m+1)//2)*4),np.float32).astype(float)
    s=np.argmax(np.abs(x)>.02*np.abs(x).max()); return x[max(0,s-24):]
def score(q,full=False):
    tot=[];res=[]
    for k,t in zip(keys,theirs):
        if voice in('clap','snare'):
            many=[meas(render(q,k)) for _ in range(6 if voice=='clap' else 2)]
            o=(np.median([m[0] for m in many],0),np.median([m[1] for m in many],0),np.nanmedian([m[2] for m in many],0))
        else: o=meas(render(q,k))
        w=np.maximum(o[0],t[0])>-45
        d=np.clip(o[0],-50,0)-np.clip(t[0],-50,0); d=np.where(w,d,0)
        off=np.abs(d).sum()/w.sum()+.02*(d*d).sum()/w.sum()
        ln=np.abs(np.log((o[1]+5)/(t[1]+5))).mean()
        pt=np.nanmean(np.minimum(.6,np.abs(np.log(o[2]/t[2])))[:4 if voice in('bass','low','mid','hi','toms') else 1]) if voice not in('rim','clap') else 0
        tot.append(off+6*ln+(12*pt if pt==pt else 0)); res.append((off,ln,pt,d,o,t))
    return (np.mean(tot),res) if full else np.mean(tot)
rng=np.random.default_rng(seed); t0=time.time()
best=np.zeros(N+extra); sb=score(np.exp(best)); first=sb; step=np.full(N+extra,.25); evals=0
state=f'build/rd9cmp/fit-{voice}.json'
if len(sys.argv)>4: best=np.log(json.load(open(state))['q']); sb=score(np.exp(best))
while time.time()-t0<budget:
    if rng.random()<.6:
        i=rng.integers(len(best)); c=best.copy(); c[i]+=rng.choice([-1,1])*step[i]*(.5+rng.random()); idx=[i]
    else:
        idx=rng.choice(len(best),min(4,len(best)),False); c=best.copy(); c[idx]+=step[idx]*rng.normal(size=len(idx))*.7
    c=np.clip(c,-1.6,1.6); s=score(np.exp(c)); evals+=1
    s+=.03*np.abs(c).mean()
    if s<sb: best,sb=c,s; step[idx]=np.minimum(.6,step[idx]*1.5)
    else: step[idx]=np.maximum(.02,step[idx]*.88)
s,r=score(np.exp(best),True)
json.dump({'q':np.exp(best).tolist(),'score':s},open(state,'w'))
np.set_printoptions(linewidth=200,suppress=True,precision=0)
print(voice,f'{first:.1f} -> {s:.1f}, evals {evals}; off {np.mean([x[0] for x in r]):.1f} len {np.mean([x[1] for x in r]):.2f} pitch {np.nanmean([x[2] for x in r]):.3f}')
print('  '+', '.join(f'{n}x{q:.2f}' for n,q in zip(names+['mid','hi'],np.exp(best))))
print(np.array(MOM)); print(np.mean([x[3] for x in r],0))
for k,x in list(zip(keys,r))[:5]: print(k,x[4][1],x[5][1],x[4][2],x[5][2])
