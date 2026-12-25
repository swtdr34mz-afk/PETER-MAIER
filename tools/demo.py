"""the listening example, on the plugin's own core: three single tones, a slow line bound from pipe to pipe, the same line with gaps between the keys, a run over
the pipes, the deepest ones. Usage: demo.py OUT.wav"""
from live import *
def line(ph,t,over):
    ev=[]
    for p in ph:
        if not isinstance(p,list): t+=p[0]; continue
        for i,(d,k,v) in enumerate(p): ev+=[(t,'on',k,v),(t+d+(over if i<len(p)-1 else 0),'off',k,0)]; t+=d
    return ev,t
single=[[(3.0,55,.84)],(.8,),[(3.0,64,.84)],(.8,),[(3.0,71,.80)],(1.1,)]
tune=[[(.75,59,.74),(.40,62,.78),(2.3,64,.88),(.40,66,.80),(.40,67,.84),(1.9,62,.76)],(.6,),[(.45,64,.76),(.45,67,.82),(2.5,71,.92),(.45,69,.84),(.45,67,.80),(.45,66,.76),(2.6,64,.80)],(.6,),[(.6,62,.74),(.6,59,.72),(3.0,57,.80)],(1.1,)]
run=[[(.11,k,.66+.018*i) for i,k in enumerate((55,57,59,60,62,64,66,67,69,71,72))]+[(2.4,74,.90),(.22,72,.80),(.22,71,.78),(.22,69,.76),(2.2,67,.80)],(1.,)]
low=[[(.7,59,.76),(.7,57,.76),(3.8,55,.86)],(1.4,)]
K=dict(room=.34,size=.64,slide=0,life=.50,vib=.55,vibhz=4.9,wood=.22,reed=.50,air=.5,warm=.40,vol=.42)
def score():
    ev,t=line(single,.4,0); m=[.4,t]
    for ph,over in ((tune,.015),(tune,-.06),(run,.010),(low,.015)): e,t=line(ph,t,over); ev+=e; m.append(t)
    return ev,t,m
if __name__=='__main__':
    ev,t,m=score(); x=render(ev,t+1.8,**K); print('parts begin at',np.round(m,1),'end',round(t,1),'peak',np.abs(x).max().round(3),'nan',np.isnan(x).any()); wavfile.write(sys.argv[1],48000,(x/np.abs(x).max()*.8*32767).astype('i2'))
