"""PETER MAIER, the panel: a siku (two rows of cane, tones in turn) lying on Andean cloth, silver discs. One unit = 100 px, 1500 x 960, z = up. scene.py OUT.exr SPP PERCENT [x0 y0 x1 y1]
MODE (environment): use = the draft with values; dark, lit = the plugin's two pictures, nothing and everything alight; grey, black = the light and the shine on the stones; albedo = their colour"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from common import *; import common as C, cloth, numpy as np
OUT,SPP,PC=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); TMP='/tmp/pmtex'; os.makedirs(TMP,exist_ok=True)
KN=[('EDGE',.50),('AIR',.50),('WOOD',.22),('WARM',.40),('LIFE',.50),('GLISS',.30),('VIB',.55),('RATE',.53),('ROOM',.34),('SIZE',.64),('VOLUME',.71)]
KX=[106+166*i for i in range(6)]+[189+166*i for i in range(5)]; KY=[574]*6+[782]*5; DX,DY,DR=1272,664,1.96; SW=(836,936,1072); LIT=(.012,.62,.52); PLAYED=8
X=lambda px:(px-750)/100; Y=lambda py:(480-py)/100
MODE=os.environ.get('MODE','use'); PLUG=MODE!='use'; ALL=MODE=='lit'
sc=C.reset(5); np.random.seed(4)
def tex(name,col,h,rough=.85,bump=.9,dist=.02,sheen=.3):
    im=bpy.data.images.new(name,col.shape[1],col.shape[0],float_buffer=True); im.colorspace_settings.name='Non-Color'; im.pixels.foreach_set(np.dstack([col,h])[::-1].astype('f4').ravel()); im.pack() if 0 else None
    m=bpy.data.materials.new(name); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value=rough; b.inputs['Sheen Weight'].default_value=sheen; b.inputs['Specular IOR Level'].default_value=.25
    t=nt.nodes.new('ShaderNodeTexImage'); t.image=im; t.interpolation='Cubic'; im.alpha_mode='CHANNEL_PACKED'; nt.links.new(t.outputs[0],b.inputs['Base Color']); p=nt.nodes.new('ShaderNodeBump'); p.inputs['Strength'].default_value=bump; p.inputs['Distance'].default_value=dist; nt.links.new(t.outputs[1],p.inputs['Height']); nt.links.new(p.outputs[0],b.inputs['Normal']); return m
def grid(P,U,V,m,name,close=False):
    """P: n x k x 3 points"""
    n,k=P.shape[:2]; me=bpy.data.meshes.new(name); idx=np.arange(n*k).reshape(n,k); a=idx if not close else np.vstack([idx,idx[:1]]); f=np.stack([a[:-1,:-1],a[1:,:-1],a[1:,1:],a[:-1,1:]],-1).reshape(-1,4)
    me.vertices.add(n*k); me.vertices.foreach_set('co',P.astype('f4').ravel()); me.loops.add(f.size); me.loops.foreach_set('vertex_index',f.ravel()); me.polygons.add(len(f)); me.polygons.foreach_set('loop_start',np.arange(len(f))*4); me.polygons.foreach_set('loop_total',np.full(len(f),4)); me.update(calc_edges=True)
    if U is not None: uv=me.uv_layers.new(name='u'); uv.data.foreach_set('uv',np.stack([U.ravel()[f],V.ravel()[f]],-1).astype('f4').ravel())
    me.polygons.foreach_set('use_smooth',np.ones(len(f),bool)); me.materials.append(m); return me
def attr(me,name,v): a=me.attributes.new(name,'FLOAT','POINT'); a.data.foreach_set('value',v.astype('f4').ravel())
smooth=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def snoise(x,y,s): return sum(np.sin(x*a*s+p)*np.cos(y*b*s+q) for a,b,p,q in ((1,.8,.3,1.1),(1.7,1.3,2.,.4),(.6,2.1,4.,3.)))/3
# ---- the cloth, with soft folds
gx,gy=np.meshgrid(np.linspace(-7.9,7.9,320),np.linspace(5.1,-5.1,200),indexing='ij'); gz=-.05+.055*snoise(gx,gy,.9)*(np.clip((-gy-.2)*0+1,0,1))+.03*np.sin(gx*.7+gy*2.3)
c,h=cloth.ground(2); link(grid(np.dstack([gx,gy,gz]),(gx+7.5)/15,(gy+4.8)/9.6,tex('cloth',c,h,dist=.016),'cloth'),'cloth',None)
# ---- cane
def cane(name,lo,hi):
    """smoked cane, after a photo the owner likes: straight fine fibres, soft burnt clouds along the pipe, satin, charred at the mouth"""
    m=mat(name,hi,.34,rvar=0,coat=.22); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; N=nt.nodes.new; b.inputs['Coat Roughness'].default_value=.22
    tc=N('ShaderNodeTexCoord'); oi=N('ShaderNodeObjectInfo'); sc_=N('ShaderNodeVectorMath'); sc_.operation='SCALE'; sc_.inputs['Scale'].default_value=7.3; L(oi.outputs['Location'],sc_.inputs[0]); ad=N('ShaderNodeVectorMath'); L(tc.outputs['Object'],ad.inputs[0]); L(sc_.outputs[0],ad.inputs[1])
    def noise(k,sc,det,rough=.5):
        mp=N('ShaderNodeMapping'); mp.inputs['Scale'].default_value=k; L(ad.outputs[0],mp.inputs['Vector']); n=N('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=sc; n.inputs['Detail'].default_value=det; n.inputs['Roughness'].default_value=rough; L(mp.outputs[0],n.inputs['Vector']); return n.outputs[0]
    def rng(x,a,b_,c,d,sm=False):
        r=N('ShaderNodeMapRange'); r.interpolation_type='SMOOTHSTEP' if sm else 'LINEAR'
        for i,v in enumerate((a,b_,c,d)): r.inputs[i+1].default_value=v
        L(x,r.inputs['Value']); return r.outputs[0]
    def mix(f,a,b_):
        x=N('ShaderNodeMix'); x.data_type='RGBA'; L(f,x.inputs[0])
        for i,v in ((6,a),(7,b_)):
            if isinstance(v,tuple): x.inputs[i].default_value=(*v,1)
            else: L(v,x.inputs[i])
        return x.outputs[2]
    fine=noise((34,34,.35),1.5,4,.6); broad=noise((6,6,.22),1.4,3); cloud=noise((2.1,2.1,.62),1.05,3,.45); grime=noise((3,3,2),2.2,8,.7)
    c=mix(rng(broad,.32,.68,0,1),lo,hi); c=mix(rng(fine,.40,.72,0,.62),c,tuple(.34*q for q in lo)); c=mix(rng(fine,.40,.26,0,.40),c,tuple(1.45*q for q in hi)); c=mix(rng(cloud,.49,.66,0,.90,True),c,(.030,.012,.007)); c=mix(rng(grime,.58,.80,0,.35),c,(.040,.015,.007))
    at=N('ShaderNodeAttribute'); at.attribute_name='dark'; L(mix(at.outputs['Fac'],c,(.012,.006,.004)),b.inputs['Base Color']); L(rng(fine,.3,.7,.27,.46),b.inputs['Roughness'])
    bp=N('ShaderNodeBump'); bp.inputs['Strength'].default_value=.35; bp.inputs['Distance'].default_value=.010; L(fine,bp.inputs['Height']); L(bp.outputs[0],b.inputs['Normal']); return m
CANE=[cane('cane%d'%i,*q) for i,q in enumerate((((.190,.077,.025),(.370,.165,.055)),((.140,.055,.018),(.290,.118,.037)),((.205,.095,.032),(.400,.190,.068))))]
T=math.radians(27); AX=np.array([0,math.cos(T),math.sin(T)]); NO=np.array([0,-math.sin(T),math.cos(T)])
def pipe(x,yb,zb,L,R,i,lit,node):
    """a tube along its own z from the closed end up"""
    wall=.17*R; ns=160; th=np.linspace(0,2*np.pi,ns,endpoint=False); pr=[(0,0,1),(R*.55,.0,.8),(R*.86,.05,.5),(R*1.03,.14,.25),(R*1.07,.21,.05),(R*1.0,.30,.55),(R*.985,.38,.1)]
    for z in np.linspace(.5,L-.05,40): pr.append((R*(1+.012*math.sin(z*2+i)),z,.0))
    pr+=[(R,L-.16,.05),(R,L-.09,.40),(R-.004,L-.045,.72),(R-.020,L-.012,.93),(R-.045,L+.002,.90),(R-wall*.6,L+.003,.84),(R-wall+.02,L-.010,.70),(R-wall+.004,L-.032,.8),(R-wall,L-.07,.35),(R-wall,L-.4,.75),(R-wall,L-1.6,1),(R-wall,max(.4,L-2.5),1)]
    pr=np.array(pr); oval=1+.018*np.cos(2*th+i); P=np.stack([np.outer(oval*np.cos(th+.0),pr[:,0]),np.outer(np.sin(th)/oval,pr[:,0]),np.repeat(pr[None,:,1],ns,0)],-1); top=pr[:,1]>L-.03; P[:,:,2]+=smooth(L-.6,L,pr[:,1])[None]*(-.10*R*np.cos(2*th))[:,None]; P[:,:,2]+=top*(.004*np.sin(3*th+i*2)+.004*np.sin(11*th+i))[:,None]
    me=grid(P,None,None,CANE[i%3],'pipe',True); attr(me,'dark',np.repeat(pr[None,:,2],ns,0)); q=Vector(AX).to_track_quat('Z','Y'); o=bpy.data.objects.new('pipe',me); sc.collection.objects.link(o); o.rotation_mode='QUATERNION'; o.rotation_quaternion=q; o.location=(x,yb,zb)
    mo=Vector((x,yb,zb))+Vector(AX)*L
    if (ALL if PLUG else lit):
        for d,e in ((.30,26),(1.0,40)):
            l=bpy.data.lights.new('b','POINT'); l.energy=e; l.color=(.03,1,.82); l.shadow_soft_size=.12; b=bpy.data.objects.new('b',l); sc.collection.objects.link(b); b.location=mo-Vector(AX)*d
        l=bpy.data.lights.new('b','POINT'); l.energy=12; l.color=(.03,1,.82); l.shadow_soft_size=.3; b=bpy.data.objects.new('b',l); sc.collection.objects.link(b); b.location=mo+Vector(AX)*.42
    return o,mo
D=np.linspace(1.50,1.02,11); GAP=.02; D*=(13.35-10*GAP)/D.sum(); xs=np.cumsum(D+GAP)-D/2-6.98; YT=2.90; LEN=lambda i:2.86-.070*i; MOUTH=[]
for i in range(11):
    R=D[i]/2; L=LEN(i); zt=R*math.cos(T)+.02+L*AX[2]; yb=YT-L*AX[1]; zb=R*math.cos(T)+.02; MOUTH.append(pipe(xs[i],yb,zb,L,R*.985,i,2*i==PLAYED,[1.02,.86,1.12,.94,1.05,.80,1.0,.88,.96,.84,.92][i])[1])
    # the second row: half a pipe on, behind
    if i<11:
        x2=xs[i]+(D[i]+GAP)/2 if i<10 else xs[i]+(D[i]+GAP)/2; R2=.5*(D[i]+D[min(i+1,10)])/2; off=(R+R2)*.86; base=np.array([x2,YT+.02,zt-.05])-NO*off; L2=L-.1; b=base-AX*L2; MOUTH.append(pipe(x2,b[1],b[2],L2,R2*.985,i+13,2*i+1==PLAYED,1.3)[1])
# ---- the woven strap over the front row, between two twisted cords; height over the plane of the pipes' axes
def env(x):
    e=np.max([np.sqrt(np.clip((D[i]/2)**2-(x-xs[i])**2,0,None)) for i in range(11)],0); low=np.interp(x,xs,D/2)*.72; return np.logaddexp(e*16,low*16)/16-.02
def onplane(x,s,h):   # s: how far below the mouths along the pipes
    z0=np.interp(x,xs,D/2)*math.cos(T)+.02+np.interp(x,xs,LEN(np.arange(11)))*AX[2]; return np.stack([x,YT+AX[1]*(-s)+NO[1]*h,z0+AX[2]*(-s)+NO[2]*h],-1)
u=np.linspace(-7.6,7.6,1500); w=np.linspace(0,1,36); UU,WW=np.meshgrid(u,w,indexing='ij'); S0,S1=1.36,1.86; hh=env(u)[:,None]+.035+.02*np.sin(WW*np.pi)+.012*snoise(UU,WW*3,2.2); arc=np.concatenate([[0],np.cumsum(np.hypot(np.diff(u),np.diff(env(u))))]); cols=int(arc[-1]*100/4.6)+1; c,h=cloth.strap(cols,2)
sag=.03*snoise(UU,WW,1.1); P=onplane(UU,S0+(S1-S0)*WW+sag,hh); link(grid(P,np.repeat((arc/arc[-1])[:,None],36,1),1-WW,tex('strap',c,h,dist=.016),'strap'),'strap',None)
CORD=mat('cord',(.50,.40,.27),.85,0,.4,60,cvar=.0,sheen=.3)
def cord(s,r,ph,nturn=5.2):
    n=2600; v=np.linspace(0,2*np.pi,20,endpoint=False); x=np.linspace(-7.6,7.6,n); cen=env(x)+r*.7; X_,V_=np.meshgrid(x,v,indexing='ij'); rr=r*(1+.20*np.abs(np.cos(1.5*V_+X_*nturn*2.2+ph))); P=onplane(X_,s+rr*np.cos(V_)+.018*np.sin(X_*1.3+ph),cen[:,None]+rr*np.sin(V_)); link(grid(np.concatenate([P,P[:,:1]],1),None,None,CORD,'cord'),'cord',None)
for s,r,p in ((1.30,.040,0),(1.92,.040,2),(2.00,.036,4)): cord(s,r,p)
# ---- silver
def silver():
    m=mat('silver',(.70,.67,.62),.24,1,.0,rvar=.10); nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; a=nt.nodes.new('ShaderNodeAttribute'); a.attribute_name='dark'; g=nt.nodes.new('ShaderNodeAttribute'); g.attribute_name='glow'
    ns=nt.nodes.new('ShaderNodeTexNoise'); ns.inputs['Scale'].default_value=5; ns.inputs['Detail'].default_value=8; mr=nt.nodes.new('ShaderNodeMapRange'); mr.inputs[1].default_value=.45; mr.inputs[2].default_value=.8; mr.inputs[4].default_value=.55; tc=nt.nodes.new('ShaderNodeTexCoord'); oi=nt.nodes.new('ShaderNodeObjectInfo'); ad=nt.nodes.new('ShaderNodeVectorMath'); L(tc.outputs['Object'],ad.inputs[0]); L(oi.outputs['Location'],ad.inputs[1]); L(ad.outputs[0],ns.inputs['Vector']); L(ns.outputs[0],mr.inputs['Value']); mm=nt.nodes.new('ShaderNodeMath'); mm.operation='MAXIMUM'; L(a.outputs['Fac'],mm.inputs[0]); L(mr.outputs[0],mm.inputs[1])
    mx=nt.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; L(mm.outputs[0],mx.inputs[0]); mx.inputs[6].default_value=(.74,.70,.64,1); mx.inputs[7].default_value=(.022,.020,.026,1); L(mx.outputs[2],b.inputs['Base Color']); b.inputs['Emission Color'].default_value=(*LIT,1); L(g.outputs['Fac'],b.inputs['Emission Strength'])
    ham=nt.nodes.new('ShaderNodeTexVoronoi'); ham.inputs['Scale'].default_value=15; L(ad.outputs[0],ham.inputs['Vector']); bp=nt.nodes.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=.22; bp.inputs['Distance'].default_value=.03; L(ham.outputs[0],bp.inputs['Height']); L(bp.outputs[0],b.inputs['Normal']); return m
SIL=silver(); smooth=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
STONE=mat('stone',(.015,.20,.185),.16,0,0,rvar=.05,coat=1); GLOW=mat('glow',(0,0,0),.4,rvar=0,emit=LIT,es=9)
def vein(m):
    nt=m.node_tree; b=nt.nodes['Principled BSDF']; L=nt.links.new; tc=nt.nodes.new('ShaderNodeTexCoord'); oi=nt.nodes.new('ShaderNodeObjectInfo'); ad=nt.nodes.new('ShaderNodeVectorMath'); L(tc.outputs['Object'],ad.inputs[0]); L(oi.outputs['Location'],ad.inputs[1]); n=nt.nodes.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=3.1; n.inputs['Detail'].default_value=9; n.inputs['Distortion'].default_value=1.4; L(ad.outputs[0],n.inputs['Vector']); r=nt.nodes.new('ShaderNodeValToRGB'); e=r.color_ramp.elements; e[0].position=.36; e[0].color=(.010,.13,.125,1); e[1].position=.62; e[1].color=(.05,.36,.31,1)
    for p,c in ((.485,(.02,.24,.22,1)),(.50,(.035,.018,.008,1)),(.515,(.03,.27,.25,1))): q=e.new(p); q.color=c
    L(n.outputs[0],r.inputs[0]); L(r.outputs[0],b.inputs['Base Color'])
if MODE in ('grey','black'):
    b=STONE.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value=(*[.18 if MODE=='grey' else 0.]*3,1)
else:
    vein(STONE)
    if MODE=='albedo': nt=STONE.node_tree; b=nt.nodes['Principled BSDF']; e=nt.nodes.new('ShaderNodeEmission'); nt.links.new(b.inputs['Base Color'].links[0].from_socket,e.inputs[0]); o=[n for n in nt.nodes if n.type=='OUTPUT_MATERIAL'][0]; nt.links.new(e.outputs[0],o.inputs['Surface'])
FACE=C.lathe([(.0001,.0),(.405,.0),(.405,.10),(.385,.135),(.33,.165),(.24,.187),(.12,.20),(.01,.204)],STONE,96)
def disc(x,y,name,val,k):
    r_=np.random.default_rng(k); n=960; nr=230; th=np.linspace(0,2*np.pi,n,endpoint=False); r=np.concatenate([np.linspace(.38,.875,170),np.linspace(.88,1.0,60)]); TH,RR=np.meshgrid(th,r,indexing='ij'); im=cloth.relief(name); im=cloth.cv2.GaussianBlur(im,(0,0),3.2); N=im.shape[0]; px=(N/2+N/2*RR*np.sin(TH)).astype('f4'); py=(N/2-N/2*RR*np.cos(TH)).astype('f4'); up=cloth.cv2.remap(im,px,py,cloth.cv2.INTER_LINEAR); up=smooth(.25,.75,up)
    ring=smooth(.462,.478,RR)*(1-smooth(.852,.868,RR)); z=.085*up*ring+(1-ring)*.105; z+=.030*np.exp(-((RR-.435)/.018)**2)
    beads=np.abs(np.cos(TH*42)); z+=np.where((RR>.885)&(RR<.945),.050*np.sqrt(np.clip(1-((RR-.915)/.03)**2,0,1))*np.sqrt(np.clip(1-(1-beads)**2*1.0,0,1))*(.3+.7*beads),0); z-=.10*smooth(.955,1.0,RR)**2; z+=.004*np.sin(TH*3+k)+.003*np.sin(TH*7+k*2)*RR
    a=(TH-math.pi*1.25)%(2*np.pi); on=((a<1.5*np.pi)*(1. if ALL else 0.) if PLUG else (a<val*1.5*np.pi)).astype('f4'); gl=on*ring*(1-smooth(.05,.45,up))*(.40+.60*np.exp(-((RR-.60)/.16)**2))*(.78+.22*np.sin(TH*9+k)*np.sin(RR*31+TH*4))*(.75+.25*np.abs(np.cos(TH*42))); dead=(a>1.5*np.pi)
    edge=smooth(.02,.5,up)*(1-smooth(.6,1.,up)); dk=np.clip(ring*(1-up)*1.0+.55*edge*ring+.6*np.exp(-((RR-.878)/.008)**2)+.6*np.exp(-((RR-.952)/.006)**2)+.5*np.exp(-((RR-.459)/.006)**2),0,1)
    rot=r_.normal()*.0; R=.765; P=np.dstack([RR*np.sin(TH)*R,RR*np.cos(TH)*R,z*.95+.03]); me=grid(P,None,None,SIL,'disc',True); attr(me,'dark',dk); attr(me,'glow',gl*.95)
    tilt=(r_.normal()*.008,r_.normal()*.008,0); o=link(me,'disc',None,(x,y,.0),tilt); s=bpy.data.objects.new('stone',FACE); sc.collection.objects.link(s); s.location=(x,y,.09); s.scale=(.765,.765,1.); an=0. if PLUG else math.pi*1.25+val*1.5*math.pi; s.rotation_euler=(0,0,-an)
    if PLUG: return
    # the pointer: a silver-set slit of light in the stone
    q=.205; ps=(x+q*math.sin(an),y+q*math.cos(an),.272); b=box(*ps,.070,.180,.020,SILP,.018,rot=(0,0,-an)); b=box(ps[0],ps[1],ps[2]+.008,.030,.138,.020,GLOW,.009,rot=(0,0,-an))
SILP=mat('silverplain',(.74,.70,.64),.22,1,.05,30)
for k,((n,v),x,y) in enumerate(zip(KN,KX,KY)): disc(X(x),Y(y),n,v,k)
# ---- the sun disc: twelve tones round a mirror of black stone
def sun(x,y,R):
    n=1440; nr=260; th=np.linspace(0,2*np.pi,n,endpoint=False); r=np.linspace(.50,1.0,nr); TH,RR=np.meshgrid(th,r,indexing='ij'); lob=np.abs(np.cos(TH*6)); edge=.94+.06*lob**.6
    z=np.full_like(RR,.10); z+=.055*np.exp(-((RR-.515)/.016)**2)
    ray=(TH*36/(2*np.pi)+.5)%1; t=np.abs(ray*2-1); band=smooth(.545,.556,RR)*(1-smooth(.655,.666,RR)); wd=1-(RR-.55)/.115; up=1-smooth(.86,1.0,t/np.clip(wd,.05,1)); z+=band*(.075*up-.05)
    seat=np.zeros_like(RR); 
    for q in range(12):
        a=2*np.pi*q/12; dx=RR*np.sin(TH)-.795*np.sin(a); dy=RR*np.cos(TH)-.795*np.cos(a); dd=np.hypot(dx,dy); seat=np.maximum(seat,1-smooth(.088,.096,dd)); z+=.045*np.exp(-((dd-.104)/.009)**2)
    z-=.045*seat; step=np.zeros_like(RR)
    for q in range(12):
        a=2*np.pi*(q+.5)/12; ux=RR*np.sin(TH-a); vy=RR*np.cos(TH-a)-.795; c=.021; ix=np.abs(np.round(ux/c)); iy=np.abs(np.round(vy/c)); ck=((ix+iy<=3)&(ix<3)&(iy<3)&~((ix==0)&(iy==0)))*1.; step=np.maximum(step,ck)
    z+=.035*step; beads=np.abs(np.cos(TH*66)); z+=np.where((RR>.688)&(RR<.700),.020,0)
    P=np.dstack([RR*np.sin(TH)*R*edge**smooth(.88,1,RR),RR*np.cos(TH)*R*edge**smooth(.88,1,RR),z-.12*smooth(.972,1.,RR)**2+.03]); dk=np.clip(band*(1-up)+seat*.93+.5*np.exp(-((RR-.538)/.006)**2)+.45*np.exp(-((RR-.68)/.006)**2)+.40*(1-step)*np.exp(-0*RR)*(np.abs(RR-.795)<.09)*(1-seat)*.8,0,1); me=grid(P,None,None,SIL,'sun',True); attr(me,'dark',dk); attr(me,'glow',0*dk); link(me,'sun',None,(x,y,0))
    link(C.lathe([(.0001,0),(R*.515,0),(R*.515,.11),(R*.49,.135),(R*.30,.152),(.01,.158)],mat('obsidian',(.006,.007,.010),.10,0,0,rvar=.04,coat=1),128),'ob',None,(x,y,.0))
sun(X(DX),Y(DY),DR)
# ---- the name, a woven label sewn on; the frame of the sound's name; the stones of the switches
c,h,lw,lh=cloth.label('PETER MAIER',2); lx,ly=X(568),Y(37); LW,LH=lw/100*.93,lh/100*.93; a,b=np.meshgrid(np.linspace(-.5,.5,160),np.linspace(.5,-.5,40),indexing='ij'); lz=.085+.018*np.sin(a*9+.6)*np.cos(b*3)-.05*smooth(.485,.5,np.abs(a))-.05*smooth(.46,.5,np.abs(b)); link(grid(np.dstack([lx+a*LW,ly+b*LH+.012*np.sin(a*5),lz]),a+.5,b+.5,tex('label',c,h,dist=.016),'label'),'label',None)
TH_=mat('thread',(.60,.34,.05),.8)
for sx in (-1,1):
    for j in range(7): box(lx+sx*(LW/2-.012),ly+(j-3)*LH*.14,.085,.095,.022,.03,TH_,.010,rot=(0,0,.15*math.sin(j*3)))
bx,by,bw,bh=X(1328),Y(37),2.86,.42; me=C.cube(bw,bh,.10,mat('glassbox',(.006,.007,.010),.12,0,0,rvar=.04,coat=1),.03); link(me,'disp',None,(bx,by,.05))
for sy in (-1,1): box(bx,by+sy*(bh/2+.012),.075,bw+.10,.050,.13,SILP,.020)
for sx in (-1,1): box(bx+sx*(bw/2+.012),by,.075,.050,bh+.10,.13,SILP,.020)
for i,px in enumerate(SW):
    link(C.lathe([(.0001,0),(.125,0),(.128,.05),(.115,.075),(.098,.075),(.094,.05)],SILP,48),'set',None,(X(px),Y(37),.02)); link(C.lathe([(.0001,.02),(.093,.02),(.088,.06),(.06,.095),(.01,.11)],STONE,40),'st',None,(X(px),Y(37),.02))
# ---- pompoms at the end of the strap
def pom(x,y,z,R,col,seed):
    r=np.random.default_rng(seed); n=9000; v=r.normal(size=(n,3)); v/=np.linalg.norm(v,axis=1)[:,None]; t=np.cross(v,r.normal(size=(n,3))); t/=np.linalg.norm(t,axis=1)[:,None]; l=R*(1+.10*r.normal(size=n))[:,None]; w=.011; g=v+.16*r.normal(size=(n,3)); tip=g/np.linalg.norm(g,axis=1)[:,None]*l; mid=v*l*.72; P=np.stack([v*l*.35-t*w,v*l*.35+t*w,mid+t*w,mid-t*w,tip+t*w*.7,tip-t*w*.7],1)+np.array([x,y,z]); f=[]; 
    me=bpy.data.meshes.new('pom'); b=np.arange(n)[:,None]*6; F=np.concatenate([b+np.array([[0,1,2,3]]),b+np.array([[3,2,4,5]])]); me.vertices.add(n*6); me.vertices.foreach_set('co',P.astype('f4').ravel()); me.loops.add(F.size); me.loops.foreach_set('vertex_index',F.ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start',np.arange(len(F))*4); me.polygons.foreach_set('loop_total',np.full(len(F),4)); me.update(calc_edges=True); me.materials.append(mat('wool%d'%seed,col,.9,sheen=.5,rvar=0)); link(me,'pom',None)
for x,y,R,col,s in ((1446,464,.235,(.55,.015,.15),1),(1398,478,.20,(.60,.27,.02),2),(1474,512,.19,(.01,.30,.28),3)): pom(X(x),Y(y),R+.02,R,col,s)
STR=mat('string',(.42,.012,.10),.9,rvar=0,sheen=.3)
def string(P,r=.020):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='3D'; cu.bevel_depth=r; cu.bevel_resolution=3; q=cu.splines.new('NURBS'); q.points.add(len(P)-1); q.use_endpoint_u=True; q.order_u=3
    for p,v in zip(q.points,P): p.co=(*v,1)
    cu.materials.append(STR); o=bpy.data.objects.new('s',cu); sc.collection.objects.link(o)
for tx,ty in ((1446,464),(1398,478),(1474,512)): string([(X(1462),Y(345),.55),(X(1470),Y(390),.25),(X((1462+tx)/2),Y(420),.12),(X(tx),Y(ty-8),.22)])
# ---- light: one lamp upper left, a cold sky on the right
C.world((.10,.13,.22),.30); C.area((-6.5,7.5,10),(0,-.3,0),4.2,3.0,1900,(1,.84,.66)); C.area((9,3,7),(2,-1,0),5,5,260,(.45,.62,1)); C.area((0,-9,5),(0,0,0),12,1.6,150,(1,.62,.42)); C.area((-2,2,13),(0,0,0),7,.8,150,(1,.93,.84))
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); co.location=(0,0,34); cam.sensor_width=36; cam.lens=36*34/15; cam.clip_end=100; sc.camera=co
r=sc.render; r.resolution_x,r.resolution_y,r.resolution_percentage=1500,960,PC; r.image_settings.file_format='OPEN_EXR'; r.image_settings.color_depth='32'
if len(sys.argv)>7: x0,y0,x1,y1=map(int,sys.argv[4:8]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x,r.border_max_x,r.border_min_y,r.border_max_y=x0/1500,x1/1500,1-y1/960,1-y0/960
import json; from bpy_extras.object_utils import world_to_camera_view as wv; bpy.context.view_layer.update(); json.dump([[wv(sc,co,m).x*1500,(1-wv(sc,co,m).y)*960] for m in MOUTH],open('/tmp/mouth.json','w'))
C.go(OUT,SPP)
