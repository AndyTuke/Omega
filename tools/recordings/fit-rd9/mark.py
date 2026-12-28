# numbers in «» of these snippets become tunable
M={
'BassDrum':["osc.prepare (sampleRate, 47.0e3, 0.033e-6, «4.32f»)","body.tune (sampleRate, «5260.0», «3.4»)","breath.prepare (sampleRate, «522.0»)","(int) («0.060» * sampleRate)","bend.raise («12.3f»)","70.0e3f + «1.0e6f» * audioTaper","(«70.0e3f» + ","1.0f / («26.0e3f» + «105.0e3f» * tune * tune)","click.fall («0.006f»)","gateOf (loud.volts, «470.0e3f»)","(0.12f + 0.5f * attack) * («1.0f» * snap + «1.6f» * breath","(«0.12f» + «0.5f» * attack)","-1.0 / («0.00015» * sampleRate)","edge.prepare (sampleRate, «0.66e-3», 1.0f)","(tone + struck, «0.0f»)"],
'SnareDrum':["0.01e-6, «6.75f»)","0.0068e-6, «6.75f», 2.0f)","top.tune (sampleRate, «9000.0», «0.8»)","lowEdge.prepare (sampleRate, «1540.0»)","highEdge.tune (sampleRate, «4050.0», 1.31)","bend.raise («14.0f»)","bend.fall («0.0057f»)","firstLoud.fall («0.036f»)","secondLoud.fall («0.0207f»)","lowWires.fall («0.030f» + «0.110f» * tone)","highWires.fall («0.010f»)","«0.69f» * through","gateOf (lowWires.volts, «220.0e3f»)","«0.9f» * gateOf","drum + «0.45f» * snappy","gateOf (firstLoud.volts, «470.0e3f»)","gateOf (secondLoud.volts, «470.0e3f»)","1.48f * («1.0f» + tune)"],
'Tom':["farads[i], «6.75f»,","dull.prepare (sampleRate, «1540.0»)","thin.tune (sampleRate, «722.0», «2.35»)","longBend.fall («0.220f»)","shortBend.fall («0.022f»)","parts.loud * «470.0e3f»","parts.third2 * «470.0e3f»","hard.fall («0.010f»)","puff.fall («0.001f»)","/ «100.0e3f»,","(«36.0e3f» + «200.0e3f» * decay * decay)","«0.045f» * longBend","«0.213f» * shortBend","gateOf (loud.volts, «470.0e3f»)","gateOf (under.volts, «470.0e3f»)","+ gateOf (after, «220.0e3f»),","«0.7f» * hard","«0.35f» + «2.4f» * puff","«0.5f» * through"],
'Rim':["«2.5f» + 0.55f * hit.volts","loud.fall («0.030f»)","1.2e3f) / «3.6f»","1.2e3f) / «1.7f»","1.2e3f) / «2.4f»","tanh («1.7f» * all)","thin.tune (sampleRate, «229.0», «1.58»)","dull.prepare (sampleRate, «3000.0»)","duller.prepare (sampleRate, «7000.0»)","-1.0 / («0.0004» * sampleRate)","«0.055f» * duller","0.0135e-6, «470.0e3»","0.0357e-6, «330.0e3»","0.0067e-6, «470.0e3»","gateOf (loud.volts, «470.0e3f»)"],
'Hands':["band.tune (sampleRate, «1080.0», «1.4»)","edge.prepare (sampleRate, «900.0»)","edgeOfRoom.prepare (sampleRate, «500.0»)","dark.prepare (sampleRate, «1200.0»)","(«0.0108» * sampleRate)","«0.0030f» : «0.010f»","room * dt / «0.062f»","dt / «0.004f»","«0.35f» * edgeOfRoom","-1.0 / («0.00015» * sampleRate)"],
}
import re,json
def split(s):
    names=['BassDrum','SnareDrum','Tom','Rim','Hands']
    at=[re.search(r'^class '+n+r'\n',s,re.M).start() for n in names]+[len(s)]
    return s[:at[0]],{n:s[a:b] for n,a,b in zip(names,at,at[1:])}
if __name__=='__main__':
    s=open('omega-rd9/Source/Audio/Rd9Voices.h').read(); head,c=split(s); out=head.replace('#include <cmath>\n','#include <cmath>\n#include <cstdio>\n').replace('using namespace omega::circuit;','using namespace omega::circuit;\ninline float q[64];',1); names={}
    for n in c:
        k=0; t=c[n]; names[n]=[]
        for m in M[n]:
            plain=m.replace('«','').replace('»','')
            if plain not in t:
                print('missing',n,m); continue
            def r(x):
                global k; names[n].append(x.group(1)); k+=1; return f"({x.group(1)} * q[{k-1}])"
            # earlier wraps change text, so mark in the original by position
            i=t.index(plain); new=re.sub('«([^»]*)»',r,m); t=t[:i]+new+t[i+len(plain):]
        out+=t
    open('build/rd9cmp/tune/Audio/Tuned.h','w').write(out); json.dump(names,open('build/rd9cmp/tune/names.json','w')); print({n:len(v) for n,v in names.items()})
