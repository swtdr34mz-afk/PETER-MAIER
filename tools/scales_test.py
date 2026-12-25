"""every scale on every root: only its own tones, each key one tone, no tone left out, middle C (and the black key beside it) is the root"""
from live import *
bad=0; tilted={}
for s,(nm,T) in enumerate(zip(NAMES,TONES)):
    for root in range(12):
        ok={(root+t)%12 for t in T}; maj={(7+E.pp(s,root)+t)%12 for t in (0,2,4,5,7,9,11)}; tilted[nm]=len(ok-maj)
        for mode in (1,2):
            ks=[k for k in range(24,108) if E.mp(k,mode,s,root)>=0]; q=[E.mp(k,mode,s,root) for k in ks]; full=[x for x in range(q[0],q[-1]+1) if x%12 in ok]
            bad+=(q!=full)+any((k%12 in (1,3,6,8,10))!=(mode==2) for k in ks)+(E.mp(60 if mode==1 else 61,mode,s,root)%12!=root)
print('errors',bad,'tones on a tilted pipe',tilted); print('HUAYNO on E, white keys from middle C:',[E.mp(k,1,0,4) for k in (60,62,64,65,67,69,71,72)]); sys.exit(bad>0)
