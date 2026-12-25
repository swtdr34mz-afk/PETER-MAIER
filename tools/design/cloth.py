"""Weaving and silver: every thread is computed. weave() turns a small drawing (one colour number per thread float) into colour and height; relief() draws the silver discs."""
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
import os
H_=os.path.dirname(os.path.abspath(__file__))
#          0 night        1 wine red        2 magenta        3 orange         4 yellow         5 turquoise      6 cream          7 violet         8 deep blue
PAL=np.array([(.022,.015,.034),(.23,.010,.022),(.42,.018,.13),(.52,.10,.018),(.60,.32,.045),(.02,.27,.26),(.60,.50,.36),(.085,.018,.12),(.016,.030,.10)],'f4')
def weave(d,ch,cw,seed=1):
    """d: rows x cols of colour numbers. ch, cw: size of one float in texture pixels (thread thickness, float length)"""
    r=np.random.default_rng(seed); n,m=d.shape; H,W=int(n*ch),int(m*cw); yy,xx=np.mgrid[0:H,0:W].astype('f4')
    wob=cv2.GaussianBlur(r.normal(size=(H,W)).astype('f4'),(0,0),ch*2.2); wob*=.17*ch/wob.std(); yy=yy+wob
    row=np.clip((yy/ch).astype(int),0,n-1); v=(yy/ch-row)*2-1; off=(row%2)*.5; u=xx/cw+off; col=np.floor(u); w=(u-col)*2-1; c=np.clip((col-off+.5).astype(int),0,m-1)
    thick=1+.16*r.normal(size=n).astype('f4')[row]*.5; h=np.sqrt(np.clip(1-(v/thick)**2,0,1))*(1-.55*np.abs(w)**3.2)
    ply=.5+.5*np.sin(2*np.pi*(xx/ch*.62+v*.55+row*.37)); fz=r.normal(size=(H,W)).astype('f4'); fz=cv2.GaussianBlur(fz,(0,0),.7); h=h*(.86+.14*ply)+.05*fz
    tone=(1+.20*r.normal(size=(n,m+2)).astype('f4')*.7)[row,c]*(1+.10*r.normal(size=n).astype('f4'))[row]
    col3=PAL[d[row,c]]*tone[...,None]*(.30+.70*np.clip(h,0,1))[...,None]*(.80+.35*ply)[...,None]
    return np.clip(col3,0,1),np.clip(h,0,1.2)
def bits(s): return np.array([[c!='.' for c in l] for l in s.split()])
LLAMA=bits("""......#.# ......### ......#.. ......##. ......##. #######.. #######.. .######.. .#.##.#.. .#.#..#.. .#.#..#..""".replace(' ','\n'))
BIRD=bits("""#.......# ##..#..## .##.#.##. .#######. ..#####.. ...###... ..#####.. ..#.#.#..""".replace(' ','\n'))
CHAKANA=bits("""...###... ..##.##.. .##...##. ##..#..## #..###..# ##..#..## .##...##. ..##.##.. ...###...""".replace(' ','\n'))
SUN=bits("""#...#...# .#..#..#. ..#####.. ..#...#.. ###.#.### ..#...#.. ..#####.. .#..#..#. #...#...#""".replace(' ','\n'))
HOOK=bits("""######### #.......# #.#####.# #.#...#.# #.#.#.#.# #.#.###.# #.#.....# #.####### #........""".replace(' ','\n'))
def put(d,b,y,x,c):
    for i in range(b.shape[0]):
        for j in range(b.shape[1]):
            if b[i,j] and 0<=y+i<d.shape[0] and 0<=x+j<d.shape[1]: d[y+i,x+j]=c
def stripe(d,y,seq):
    for n,c in seq: d[y:y+n]=c; y+=n
    return y
def pallay(d,y,h,ground,cols,motifs,gap,x0=2):
    """a patterned band: motifs side by side, small diamonds between them"""
    d[y:y+h]=ground; x=x0; i=0
    while x<d.shape[1]:
        b=motifs[i%len(motifs)]; put(d,b,y+(h-b.shape[0])//2,x,cols[i%len(cols)]); xm=x+b.shape[1]+gap//2
        for q in range(-2,3):
            for p in range(-2,3):
                if abs(q)+abs(p)==2 or (q==0 and p==0): 
                    if 0<=xm+p<d.shape[1]: d[y+h//2+q,xm+p]=cols[(i+1)%len(cols)]
        x+=b.shape[1]+gap; i+=1
def ground(K=2):
    """the big cloth under everything, 1500 x 960: dark in the middle, patterned at the lower edge"""
    ch,cw=4.0*K,6.25*K; n,m=240,240; d=np.zeros((n,m),int)
    for y,c in ((21,8),(23,7),(118,8),(121,7),(180,7),(183,8)): d[y]=c
    y=stripe(d,217,[(1,1),(1,0),(1,3),(1,0)]); pallay(d,y,15,1,[6,4,5,3],[LLAMA,CHAKANA,BIRD,SUN],6); y=stripe(d,y+15,[(1,0),(1,2),(1,0),(1,4)]); d[y:]=7
    return weave(d,ch,cw,3)
def strap(cols,K=2):
    ch,cw=2.9*K,4.6*K; n=24; d=np.zeros((n,cols),int); y=stripe(d,0,[(1,4),(1,1),(1,5),(1,1),(1,2)]); pallay(d,y,14,1,[6,4,5,3,6,2],[CHAKANA,SUN,HOOK,BIRD],6,3); stripe(d,y+14,[(1,2),(1,1),(1,5),(1,1),(1,4)]); return weave(d,ch,cw,9)
def label(text,K=2):
    ch,cw=2.6*K,3.0*K; f=ImageFont.truetype(H_+'/fonts/BarlowCondensed-Bold.ttf',200); w=int(sum(f.getlength(c)+17 for c in text)); im=Image.new('L',(w+60,190),0); dr=ImageDraw.Draw(im); x=30
    for c in text: dr.text((x,-22),c,font=f,fill=255,stroke_width=3,stroke_fill=255); x+=f.getlength(c)+17
    a=np.asarray(im); ys=np.where(a.max(1)>0)[0]; a=a[ys[0]:ys[-1]+1]; rows=15; cols=int(a.shape[1]/a.shape[0]*rows*ch/cw); a=cv2.resize(a,(cols,rows),interpolation=cv2.INTER_AREA)>118
    n=rows+8; m=cols+10; d=np.ones((n,m),int); d[1]=4; d[-2]=4; d[4:4+rows,5:5+cols][a]=6; return weave(d,ch,cw,5)+(m*cw/K,n*ch/K)
# ---- silver discs: which parts stand up (1) and which let the light through (0)
STAIR=bits("""......## ......## ....#### ....#### ..###### ..###### ######## ########""".replace(' ','\n'))
MOUNT=bits("""......#...... .....###..... ....##.##.... ...##...##... ..##..#..##.. .##..###..##. ##..#####..##""".replace(' ','\n'))
SNAKE=bits("""##......## ###....### .###..###. ..######.. ...####... ....##....""".replace(' ','\n'))
RAY=bits("""....#.... ....#.... ...###... ...###... ..#####.. ..#####.. .#######. #########""".replace(' ','\n'))
LEAF=bits("""....#.... ...###... ..##.##.. .##.#.##. .#..#..#. .##.#.##. ..##.##.. ...###... ....#....""".replace(' ','\n'))
WAVE=bits(""".####... ##..##.. #....##. ..##..## .####..# .#....## .##..##. ..####..""".replace(' ','\n'))
MOTIF=dict(EDGE=(WAVE,8,.94),AIR=(BIRD,8,1.),WOOD=(LEAF,10,1.),WARM=(RAY,14,1.),LIFE=(LLAMA,8,1.),GLISS=(STAIR,8,.98),VIB=(SNAKE,8,.86),RATE=(None,26,1),ROOM=(MOUNT,7,.80),SIZE=(CHAKANA,9,1.),VOLUME=('wedge',22,1))
R1,R2=.50,.83
def relief(name,n=1000):
    b,cnt,sz=MOTIF[name]; im=Image.new('L',(n,n),0); d=ImageDraw.Draw(im); c=n/2; mid=(R1+R2)/2; P=lambda a,r:(c+c*r*np.sin(a),c-c*r*np.cos(a))
    for i in range(cnt):
        a=2*np.pi*(i+.5)/cnt
        if b is None: w=.055; d.polygon([P(a-w,.53),P(a-w*.72,.80),P(a+w*.72,.80),P(a+w,.53)],fill=255); continue
        if isinstance(b,str):
            if .5<(i+.5)/cnt*360/45 or 1:
                g=((a-np.pi*1.25)%(2*np.pi))/(1.5*np.pi); w=.075
                if g<=1.02: d.polygon([P(a-w,.53),P(a-w*.8,.56+.24*g),P(a+w*.8,.56+.24*g),P(a+w,.53)],fill=255)
            continue
        q=(R2-R1)*.90*sz/b.shape[0]; hh,ww=b.shape
        for y in range(hh):
            for x in range(ww):
                if b[y,x]:
                    u=(x-ww/2)*q; v=mid+(hh/2-y)*q; e=q*.03; pt=lambda uu,vv:(c+c*(vv*np.sin(a)+uu*np.cos(a)),c-c*(vv*np.cos(a)-uu*np.sin(a))); d.polygon([pt(u-e,v+e),pt(u+q+e,v+e),pt(u+q+e,v-q-e),pt(u-e,v-q-e)],fill=255)
    return np.asarray(im).astype('f4')/255
if __name__=='__main__':
    import sys; o=sys.argv[1]; sv=lambda n,a:Image.fromarray((np.clip(a,0,1)**(1/2.2)*255).astype('u1')).save(o+'/'+n)
    c,h=ground(1); sv('g.png',c); c,h=strap(110,2); sv('s.png',c); q=label('PETER MAIER',2); sv('l.png',q[0]); print(q[2:]); Image.fromarray((np.hstack([relief(k,300) for k in MOTIF])*255).astype('u1')).save(o+'/r.png')
