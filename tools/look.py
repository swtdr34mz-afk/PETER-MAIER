"""numbers instead of ears: overtones, breath between them, how fast a tone speaks, clicks. Usage: look.py"""
from demo import *
D={**K,'room':0,'raw':1}; sr=48000
def tone(k,v,secs=2.6,**q): return render([(.1,'on',k,v),(.1+secs,'off',k,0)],secs+.6,**{**D,**q}).mean(1)
def spec(x,f):
    n=16384; w=np.hanning(n); S=np.mean([np.abs(np.fft.rfft(x[i:i+n]*w))**2 for i in range(0,len(x)-n,n//4)],0); fr=np.fft.rfftfreq(n,1/sr); h=[10*np.log10(S[np.abs(fr-f*i)<max(9,.012*f*i)].sum()) for i in range(1,12)]; T=10*np.log10(S.sum())
    # breath: at the middle between two overtones per 100 Hz
    gap=[10*np.log10(S[(np.abs(fr-f*(i+.5))<.12*f)].mean()*(100/(sr/n)))-T for i in range(1,9)]; return np.array(h)-max(h),np.array(gap)
if __name__=='__main__':
    for k in (55,62,67,74,81,88):
        f=440*2**((k-69)/12)
        for v in (.45,.88):
            x=tone(k,v,vib=0); h,g=spec(x[int(.7*sr):int(2.5*sr)],f); e=np.sqrt(np.convolve(x**2,np.ones(240)/240,'same')); top=np.median(e[int(.8*sr):int(2*sr)]); on=np.argmax(e>.5*top)/sr-.1; print(k,v,'H',np.round(h).astype(int),'breath',np.round(g).astype(int),'half after %3.0f ms'%(on*1e3),'level %.1f'%(20*np.log10(top)))
    ev,t,m=score(); x=render(ev,t+1,**D).mean(1)
    # clicks: the second difference against its surroundings
    d=np.abs(np.diff(x,3)); from scipy.ndimage import maximum_filter1d,median_filter; b=np.array([d[i:i+480].max() for i in range(0,len(d)-480,480)]); q=median_filter(b,9)+1e-5; j=np.where((b/q>7)&(b>.01))[0]; print('clicks',len(j),np.round(j/100,2)[:12])
    # a bound change: how deep the level falls
    y=render([(.1,'on',62,.8),(1.3,'on',64,.8),(1.31,'off',62,0),(2.4,'on',71,.8),(2.41,'off',64,0),(3.5,'off',71,0)],4,**{**D,'vib':0,'life':.2}).mean(1); e=20*np.log10(np.sqrt(np.convolve(y**2,np.ones(480)/480,'same'))+1e-9)
    for a in (1.3,2.4): s=e[int((a-.03)*sr):int((a+.16)*sr):480]; print('change',np.round(s-e[int((a-.1)*sr)],0).astype(int))
    from scipy.signal import stft
    for k in (55,64,74,86):
        f=440*2**((k-69)/12); x=tone(k,.84,vib=0,life=0); n=8192; w=np.hanning(n); fr=np.fft.rfftfreq(n,1/sr); hn=np.round(fr/f); near=np.abs(fr-hn*f)<18
        def parts(a,b):
            S=np.mean([np.abs(np.fft.rfft(x[i:i+n]*w))**2 for i in range(int(a*sr),int(b*sr)-n+1,n//4)],0); T=S.sum(); no=S*(~near); return 10*np.log10(no.sum()/T),[int(round(10*np.log10(no[(fr>=a_)&(fr<b_)].sum()/T))) for a_,b_ in ((60,500),(500,1000),(1000,2000),(2000,4000),(4000,8000),(8000,16000))]
        # hump on the odd ones? the breath right beside overtone 5 against beside 4 and 6
        S=np.mean([np.abs(np.fft.rfft(x[i:i+n]*w))**2 for i in range(int(.8*sr),int(2.5*sr)-n,n//4)],0); z=lambda i:10*np.log10(S[(np.abs(fr-i*f)>22)&(np.abs(fr-i*f)<max(40,.16*f))].mean())
        n2=1024; at=[]
        for i in range(int(.09*sr),int(.22*sr),480): q=np.abs(np.fft.rfft(x[i:i+n2]*np.hanning(n2)))**2; fq=np.fft.rfftfreq(n2,1/sr); at.append(10*np.log10(q[fq>1500].sum()+1e-12))
        ref=10*np.log10((np.abs(np.fft.rfft(x[int(1.5*sr):int(1.5*sr)+n2]*np.hanning(n2)))**2).sum())
        print(k,'breath, whole %.1f dB'%parts(.8,2.5)[0],parts(.8,2.5)[1],'odd above even %.1f'%(z(5)-.5*(z(4)+z(6))),'above 1.5 kHz while it begins',np.round(np.array(at)-ref).astype(int))
