"""the panel as it will look in use: writing, values, breath, what glows. draft.py IN.exr OUT.png [scale]"""
import sys,os,math,re,json,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
H_=os.path.dirname(os.path.abspath(__file__)); K=int(sys.argv[3]) if len(sys.argv)>3 else 1; W,H=1500*K,960*K; S=3; k=S*K
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4').copy()
if z.shape[1]!=W: z=cv2.resize(z,(W,H),interpolation=cv2.INTER_CUBIC).clip(0)
src=open(H_+'/scene.py').read(); KN=[q[0] for q in eval(re.search(r'KN=(\[.*?\])\n',src)[1])]; KX=[106+166*i for i in range(6)]+[189+166*i for i in range(5)]; KY=[574]*6+[782]*5; DX,DY=1272,664; DR=196; SW=(836,936,1072); LIT=np.array([.012,.62,.52]); PLAYED=8; MO=json.load(open('/tmp/mouth.json'))
new=lambda:Image.new('L',(W*S,H*S),0); G=lambda a,s:cv2.GaussianBlur(a,(0,0),s*K)
def put(im,x,y,t,s,sp=0,anchor='m',v=255):
    d=ImageDraw.Draw(im); f=ImageFont.truetype(H_+'/fonts/BarlowCondensed-Bold.ttf',int(s*k)); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; A=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H')
    for q,a in zip(t,w): d.text((A,y*k-(b[1]+b[3])/2),q,font=f,fill=v); A+=a
down=lambda im:np.asarray(im.resize((W,H),Image.LANCZOS)).astype('f4')/255
rg=np.random.default_rng(2); yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K
# ---- writing, printed in the cream of the wool: the threads show through
g=new(); tag=Image.open(H_+'/swtdr34mz-tag.png').convert('RGBA').split()[3]; hh=int(28*k); tag=tag.resize((int(tag.width*hh/tag.height),hh),Image.LANCZOS); g.paste(255,(int(40*k),int(23*k)),tag)
for x,t in zip(SW,('SCALE','BLACK KEYS','MPE')): put(g,x+18,37,t,18,.8,'l')
for t,x,y in zip(KN,KX,KY): put(g,x,y-95,t,20,1.6)
d=ImageDraw.Draw(g)
for x in (316,354): d.ellipse([(x-13)*k,24*k,(x+13)*k,50*k],outline=235,width=int(1.8*k))
put(g,316,37,'?',20); A,B=354-7.6,37-6.4; q=lambda p:[((A+u*.95)*k,(B+v*.95)*k) for u,v in p]; d.polygon(q([(1.2,3.6),(11.8,3.6),(11.8,8.4),(11,10.8),(9.6,11.9),(8,12.2),(5,12.2),(3.4,11.9),(2,10.8),(1.2,8.4)]),fill=235); d.rounded_rectangle([*q([(.4,2.2)])[0],*q([(12.6,4)])[0]],.7*k,fill=235); d.arc([*q([(9.6,4.4)])[0],*q([(15.2,8.6)])[0]],-95,95,fill=235,width=int(1.5*k))
m=down(g); lum=z.max(-1); tx=np.clip(lum/(G(lum,2.2)+1e-4),.55,1.35); sh=np.roll(np.roll(m,int(1.4*K),0),int(1.0*K),1); z*=(1-.6*np.clip(sh-m,0,1))[...,None]; z=z*(1-m[...,None])+m[...,None]*np.array([.62,.55,.42])*(.62+.38*tx)[...,None]*(1.02-.18*xx/1500)[...,None]
# ---- what glows: one colour
add=np.zeros((H,W),'f4'); white=add.copy()
def bead(x,y,r,v):
    global add,white; q=np.hypot(xx-x,yy-y); s=q<r*6; add[s]+=v*(.95*np.exp(-(q[s]/(r*.92))**4)*(.55+.45*np.clip((yy[s]-y)/r*.5+.6,0,1.2))+.22*np.exp(-q[s]/(r*1.3))); white[s]+=v*.30*np.exp(-(q[s]/(r*.42))**2)
for x,on in zip(SW,(1,0,1)): bead(x,37,8.6,on)
SC=[0,3,5,7,10]; ROOT=4; tones=[(ROOT+t)%12 for t in SC]; TN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']; at=lambda n:(DX+.795*DR*math.sin(math.radians(30*n)),DY-.795*DR*math.cos(math.radians(30*n)))
t_=new(); dim=new(); put(t_,DX,DY-20,'HUAYNO',46,2.2); put(t_,DX,DY+22,'ON E',24,2.0); put(dim,DX,DY+52,'WHITE KEYS',16,1.4)
for i,t in enumerate(TN): put(t_ if i in tones else dim,*at(i),t,20,.3)
for n,v in ((9,1.0),(4,.45)):
    x,y=at(n); q=np.hypot(xx-x,yy-y); add+=v*.55*np.exp(-((q-16.5)/1.7)**2)+v*.10*np.exp(-(q/15)**4)
put(t_,1322,37,'INIT',27,2.2); put(t_,1441,37,'SAVE',18,1.); d=ImageDraw.Draw(t_); [d.polygon([((x-s*5)*k,30*k),((x-s*5)*k,44*k),((x+s*6)*k,37*k)],fill=255) for x,s in ((1212,-1),(1398,1))]
t=down(t_); add+=1.15*t+.22*G(t,3)+.26*G(t,8); white+=.30*t; q=down(dim); z+=q[...,None]*np.array([.10,.20,.19])
# ---- the breath over the pipe that sounds: thin mist, drawn upwards and away
mx,my=MO[PLAYED]; n=sum(cv2.resize(rg.normal(size=(int(960/s)+2,int(1500/(s*.62))+2)).astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)*a for s,a in ((90,.9),(44,.6),(20,.38),(9,.18))); h=(my-yy); u=np.clip(h/115,0,1); cx=mx+16*np.sin(h/42.)+22*u*u; wd=26+38*u; mist=np.exp(-((xx-cx)/wd)**2)*np.clip((h+6)/26,0,1)*np.clip(1-u,0,1)**1.1*np.clip(.55+.42*n,0,1.6)*(yy>72); add+=.40*G(mist,1.6); white+=.045*G(mist,2)
z=z+add[...,None]*LIT*1.5+white[...,None]*np.array([.55,1.,.92])
b=np.minimum(np.maximum(z-.55,0),4.); sm=cv2.resize(b,(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); z=z+cv2.resize(sum(w*cv2.GaussianBlur(sm,(0,0),s_) for s_,w in ((2.5,.10),(8,.07),(26,.06))),(W,H),interpolation=cv2.INTER_CUBIC)
r=np.sqrt((xx/1500-.5)**2*1.1+(yy/960-.5)**2*1.05)*1.35; v=np.clip((r-.45)/.5,0,1); z*=(1-.34*v*v*(3-2*v))[...,None]; f=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
Image.fromarray((np.clip(f(1.1*np.maximum(z,0))+rg.normal(size=(H,W,1))*.0035,0,1)*255+.5).astype('u1')).save(sys.argv[2])
