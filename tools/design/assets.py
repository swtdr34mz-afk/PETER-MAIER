"""The plugin's pictures from the renders of the workflow art: assets.py DIR ../../res/gui     (DIR = dark.exr lit.exr grey.exr black.exr albedo.exr)
panel.jpg 200 % at rest with what is written, lit.jpg the same with everything alight, stones.png the eleven stones (colour / light on them / shine, square roots); src/Keys.h = where things are"""
import sys,os,math,re,json,numpy as np,cv2,OpenEXR
from PIL import Image,ImageDraw,ImageFont
D,OUT=sys.argv[1],sys.argv[2]; H_=os.path.dirname(os.path.abspath(__file__)); K=2; W,H=1500*K,960*K; S=2; k=S*K; os.makedirs(OUT,exist_ok=True)
def rd(f): c=OpenEXR.File(D+'/'+f+'.exr').channels(); return c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3].astype('f4').copy()
src=open(H_+'/scene.py').read(); KN=[q[0] for q in eval(re.search(r'KN=(\[.*?\])\n',src)[1])]; KX=[106+166*i for i in range(6)]+[189+166*i for i in range(5)]; KY=[574]*6+[782]*5; DX,DY=1272,664; SW=(836,936,1072); LIT=np.array([.012,.62,.52],'f4'); MO=json.load(open(H_+'/mouth.json'))
assert 'KY=[574]*6+[782]*5; DX,DY,DR=1272,664,1.96; SW=(836,936,1072)' in src
G=lambda a,s:cv2.GaussianBlur(a,(0,0),s); down=lambda im:cv2.resize(np.asarray(im),(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
def put(im,x,y,t,s,sp=0,anchor='m'):
    d=ImageDraw.Draw(im); f=ImageFont.truetype(H_+'/fonts/BarlowCondensed-Bold.ttf',int(s*k)); w=[d.textlength(q,font=f)+sp*k for q in t]; w[-1]-=sp*k; A=x*k-(sum(w)/2 if anchor=='m' else 0); b=f.getbbox('H')
    for q,a in zip(t,w): d.text((A,y*k-(b[1]+b[3])/2),q,font=f,fill=255); A+=a
yy,xx=np.mgrid[0:H,0:W].astype('f4'); xx=(xx+.5)/K; yy=(yy+.5)/K; grain=np.random.default_rng(2).normal(size=(H,W,1)).astype('f4')*.0035
def vig(x,y): r=np.sqrt((x/1500-.5)**2*1.1+(y/960-.5)**2*1.05)*1.35; v=np.clip((r-.45)/.5,0,1); return 1-.34*v*v*(3-2*v)
film=lambda z:np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)
def bloom(z): b=np.minimum(np.maximum(z-.55,0),4.); q=cv2.resize(b,(W//(4*K),H//(4*K)),interpolation=cv2.INTER_AREA); return cv2.resize(sum(w*G(q,s) for s,w in ((2.5,.10),(8,.07),(26,.06))).astype('f4'),(W,H),interpolation=cv2.INTER_CUBIC)
def save(z,n): Image.fromarray((np.clip(film(1.1*np.maximum(z*vig(xx,yy)[...,None],0))+grain,0,1)*255+.5).astype('u1')).save(OUT+'/'+n,quality=91,subsampling=0)
z=rd('dark'); more=np.maximum(rd('lit')-z,0)
g=Image.new('L',(W*S,H*S),0); tag=Image.open(H_+'/swtdr34mz-tag.png').convert('RGBA').split()[3]; hh=int(28*k); g.paste(255,(int(40*k),int(23*k)),tag.resize((int(tag.width*hh/tag.height),hh),Image.LANCZOS))
for x,t in zip(SW,('SCALE','BLACK KEYS','MPE')): put(g,x+18,37,t,18,.8,'l')
for t,x,y in zip(KN,KX,KY): put(g,x,y-95,t,20,1.6)
m=down(g); lum=z.max(-1); tx=np.clip(lum/(G(lum,2.2*K)+1e-4),.55,1.35); sh=np.roll(np.roll(m,int(1.4*K),0),int(1.0*K),1); z*=(1-.6*np.clip(sh-m,0,1))[...,None]; z=z*(1-m[...,None])+m[...,None]*np.array([.62,.55,.42],'f4')*(.62+.38*tx)[...,None]*(1.02-.18*xx/1500)[...,None]
b0=bloom(z); save(z+b0,'panel.jpg')
add=np.zeros((H,W),'f4'); white=add.copy()
for x in SW:
    q=np.hypot(xx-x,yy-37); r=8.6; add+=.95*np.exp(-(q/(r*.92))**4)*(.55+.45*np.clip((yy-37)/r*.5+.6,0,1.2))+.22*np.exp(-q/(r*1.3))*(q<28); white+=.30*np.exp(-(q/(r*.42))**2)
on=z+more*1.12+add[...,None]*LIT*1.5+white[...,None]*np.array([.55,1.,.92],'f4'); save(on+b0+.55*(bloom(on)-b0),'lit.jpg')
# ---- the stones. grey = .18 * light + shine, black = shine
gr,bl,al=rd('grey'),rd('black'),rd('albedo'); X0,Y0=60,520; C=72; ax=[750+(x-750)*34/(34-.235) for x in KX]; ay=[480+(y-480)*34/(34-.235) for y in KY]
cut=lambda im,i:cv2.warpAffine(im,np.float32([[1,0,-((ax[i]-X0)*K-C*K/2)],[0,1,-((ay[i]-Y0)*K-C*K/2)]]),(C*K,C*K),flags=cv2.INTER_CUBIC).clip(0)
A=np.hstack([cut(al,i) for i in range(11)]); L=np.hstack([cut(np.maximum(gr-bl,0)/.18,i) for i in range(11)]); Q=np.hstack([cut(bl,i) for i in range(11)])
# only the stone counts: outside of it the last ring of the stone goes on
u=np.tile(np.hypot(*np.meshgrid(np.arange(C*K)-C*K/2+.5,np.arange(C*K)-C*K/2+.5))/K,(1,11)); print('light',np.percentile(L[u<29],(1,50,99,100)).round(2),'shine',np.percentile(Q[u<29],(50,99,100)).round(2),'colour',np.percentile(A[u<29],(1,50,99)).round(3))
ML=float(np.percentile(L[u<29.5],99.9)); MQ=min(3.,float(np.percentile(Q[u<29.5],99.95))); s=lambda a,m:np.sqrt(np.clip(a/m,0,1)); Image.fromarray((np.vstack([s(A,1),s(L,ML),s(Q,MQ)])*255+.5).astype('u1')).save(OUT+'/stones.png')
D_=np.linspace(1.50,1.02,11); GAP=.02; D_*=(13.35-10*GAP)/D_.sum(); R=[]
for i in range(11): R+=[D_[i]/2*.985*1.05*100,.5*(D_[i]+D_[min(i+1,10)])/2*.985*1.04*100]
a=lambda n,v,f='%.1ff':'constexpr float %s[%d] = { %s };\n'%(n,len(v),', '.join(f%q for q in v))
open(H_+'/../../src/Keys.h','w').write('/* made by tools/design/assets.py: where things are on the panel */\n#pragma once\n'+a('KNOB_X',KX)+a('KNOB_Y',KY)+a('AXIS_X',ax,'%.2ff')+a('AXIS_Y',ay,'%.2ff')+a('VIGNETTE',[vig(x,y) for x,y in zip(KX,KY)],'%.4ff')+a('MOUTH_X',[m[0] for m in MO])+a('MOUTH_Y',[m[1] for m in MO])+a('MOUTH_R',R)+a('STONE_X',SW)+'constexpr float STONE_Y = 37, SUN_X = %d, SUN_Y = %d, MOST_LIGHT = %.4ff, MOST_SHINE = %.4ff;\n'%(DX,DY,ML,MQ))
