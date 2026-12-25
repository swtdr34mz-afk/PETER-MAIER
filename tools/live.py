"""plays the plugin's own sound core with plain keys (single tones, a tune, the same tune with the wheel). Usage: live.py OUT.wav [seed]"""
import ctypes as C, numpy as np, sys, os
from scipy.io import wavfile
H=os.path.dirname(os.path.abspath(__file__)); E=C.CDLL('/tmp/panflute.so'); F=C.c_float; V=C.c_void_p; PF=C.POINTER(F); I=C.c_int
E.mk.restype=V; E.mk.argtypes=[F]; E.st.argtypes=[V,I,F]; E.on.argtypes=[V,I,F,F]; E.off.argtypes=[V,I]; E.rn.argtypes=[V,PF,PF,I]; E.steps.argtypes=[V,PF,I]
P=dict(inst=0,air=1,vib=2,vibhz=3,wood=4,slide=5,warm=6,life=7,wheel=8,room=9,size=10,vol=11,mono=12,expr=13,bend=14,raw=15,reed=16,pipe=17)
E.nm.restype=C.c_char_p; NAMES=[E.nm(i).decode() for i in range(E.ns())]; TONES=[[E.tn(i,j) for j in range(E.nn(i))] for i in range(E.ns())]
def engine(sr=48000,**k):
    e=E.mk(sr)
    for a,x in k.items(): E.st(e,P[a],x)
    return e
def render(ev,secs,sr=48000,scale=None,**k):
    """ev: (time, 'on'|'off'|'wheel'.., key or value, velocity)"""
    e=engine(sr,**k); n=int(secs*sr); L=np.zeros(n,'f4'); R=np.zeros(n,'f4'); at=0
    if scale: a=(F*len(scale))(*scale); E.steps(e,a,len(scale))
    def go(to):
        nonlocal at
        while at<to: m=min(128,to-at); E.rn(e,L[at:].ctypes.data_as(PF),R[at:].ctypes.data_as(PF),m); at+=m
    for q in sorted(ev,key=lambda q:q[0]):
        go(min(n,int(q[0]*sr)))
        if q[1]=='on': k_=int(np.floor(q[2]+.5)); E.on(e,k_,q[3],100*(q[2]-k_))
        elif q[1]=='off': E.off(e,int(np.floor(q[2]+.5)))
        else: E.st(e,P[q[1]],q[2])
    go(n); return np.stack([L,R],1)
B=60.5; BAYATI=[11,.5,2,4,6,7,9]
single=[[(2.6,62,.78)],(.55,),[(2.8,64,.86)],(.55,),[(2.6,59,.70)],(1.1,)]
tune=[[(2.2,64,.80),(.45,66,.86),(.45,64,.78),(.55,62,.72),(2.3,B,.68)],(.55,),[(.5,62,.70),(.5,64,.78),(2.4,67,.94),(.45,66,.84),(.5,64,.76),(1.6,62,.70)],(.55,),[(.5,64,.74),(.5,62,.70),(.6,B,.66),(3.0,59,.62)],(1.1,)]
def events(ph,wheel=(),t=.3):
    ev=[]; i=0
    for p in ph:
        if not isinstance(p,list): t+=p[0]; continue
        if i<len(wheel): ev.append((t-.01,'wheel',wheel[i],0))
        i+=1
        for d,k,v in p: ev+=[(t,'on',k,v),(t+d+.012,'off',k,0)]; t+=d
    return ev,t
if __name__=='__main__':
    ev,t=events(single+tune+tune,[0]*6+[.5,.75,1]); x=render(ev,t+1.5,scale=BAYATI,room=0,life=.6,wood=.6); print('peak',np.abs(x).max(),'nan',np.isnan(x).any(),'rms',20*np.log10(x.std())); x=x/np.abs(x).max()*.7; wavfile.write(sys.argv[1],48000,(x*32767).astype('i2'))
