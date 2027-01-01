import numpy as np, sys
from PIL import Image
from scipy.ndimage import uniform_filter, gaussian_filter, map_coordinates
R=np.random.default_rng(7)
W,H=640,360
L=np.array([1,-.45,-.75])          # light travel direction
RAMP={ # dark->light
 1:[(26,24,46),(62,62,92),(112,114,146),(164,168,194),(218,222,236)],   # hull
 2:[(40,14,30),(92,22,40),(150,34,46),(206,56,54),(240,112,84)],        # red
 3:[(48,26,22),(98,54,28),(152,90,36),(206,136,54),(240,186,96)],       # crate
 4:[(12,18,56),(22,38,98),(32,62,146),(58,104,198),(122,172,240)],      # solar/canopy
 5:[(250,170,40)]*2+[(255,196,70)]*2+[(255,226,130)],                   # window (emissive)
 6:[(40,120,230),(60,150,255),(100,190,255),(170,225,255),(230,250,255)],# engine blue
 7:[(200,30,30),(230,50,40),(255,90,60),(255,150,110),(255,220,190)],   # engine red
 8:[(30,26,38),(66,58,72),(108,96,104),(150,136,136),(200,186,178)],    # rock
 9:[(20,18,34),(40,38,58),(66,66,90),(92,94,120),(130,134,160)],        # dark hull
}
EM={5,6,7}
class M:
    def __init__(s,x,y,z): s.a=np.zeros((x,y,z),np.uint8); s.X,s.Y,s.Z=np.meshgrid(*[np.arange(n)+.5 for n in(x,y,z)],indexing='ij'); s.c=y/2
    def box(s,x0,x1,y0,y1,z0,z1,m,mir=False):
        s.a[x0:x1,y0:y1,z0:z1]=m
        if mir:
            n=s.a.shape[1]; s.a[x0:x1,n-y1:n-y0,z0:z1]=m
        return s
    def f(s,cond,m): s.a[cond]=m; return s
def fighter(red=False):
    m=M(44,48,16); X,Y,Z=m.X,abs(m.Y-24),m.Z; hull=9 if red else 1; tr=2
    m.f((Y<23*np.clip(1.32-X/24,0,1))&(Y>3)&(X>3)&(X<32)&(abs(Z-6)<1.5),hull)            # wings
    m.f((Y<23*np.clip(1.32-X/24,0,1))&(Y>13)&(X>3)&(X<30)&(abs(Z-6)<1.6)&(((X+Y)%9)<4),tr)
    m.f(((Y/6)**2+((Z-7)/4.5)**2<np.clip(1.15-(np.clip(X-16,0,99)/28)**2,0,1))&(X>4),hull)
    m.f(((X-27)/8)**2+(Y/3.4)**2+((Z-10)/3.5)**2<1,2 if red else 4)
    m.f((abs(Y-8)<3)&(abs(Z-7)<3)&(X>1)&(X<15),hull)
    m.f((abs(Y-8)<2)&(abs(Z-7)<2)&(X<3),7 if red else 6)
    m.f((abs(Y-21)<1)&(X>2)&(X<16)&(abs(Z-6)<1.5),tr)
    m.f((Y<1)&(X>5)&(X<14)&(Z>9)&(Z<15-(14-X)*.1),tr)
    return m.a
def freighter():
    m=M(104,30,26); X,Y,Z=m.X,abs(m.Y-15),m.Z
    m.box(8,96,11,19,8,13,9)
    for i in range(4):
        x=28+i*13; m.box(x,x+11,3,14,10,20,3).box(x,x+11,16,27,10,20,3 if i%3 else 2)
        m.box(x+5,x+6,3,27,10,20,9)
    m.f((X>80)&((Y/11)**2+((Z-12)/9)**2<np.clip(1.1-((X-80)/24)**2,0,1)),1)
    m.f((X>88)&(X<93)&(Y<8)&(Z>16)&(m.a>0),4)
    m.box(6,26,4,26,5,19,1); m.box(12,20,9,21,19,24,1); m.box(19,20,10,20,20,23,5)
    m.f((abs(Y-7)<4)&(abs(Z-12)<4)&(X<7),1); m.f((abs(Y-7)<3)&(abs(Z-12)<3)&(X<2),6)
    return m.a
def station():
    n=170; m=M(n,n,120); X,Y,Z=m.X-85,m.Y-85,m.Z; r=np.hypot(X,Y); ang=np.degrees(np.arctan2(Y,X))
    m.f((abs(X)<9)&(abs(Y)<80)&(Z>26)&(Z<34),9); m.f((abs(Y)<9)&(abs(X)<80)&(Z>26)&(Z<34),9)
    m.f((r<50)&(Z>16)&(Z<40),1); m.f((r<51)&(Z>27)&(Z<29),9)
    m.f((r>48)&(r<51)&(Z>31)&(Z<37)&((ang%15)<9),5)
    m.f((r<36)&(Z>=40)&(Z<54),1); m.f((r>34)&(r<37)&(Z>44)&(Z<50)&((ang%20)<13),5)
    m.f((r<36-(Z-54)*2.2)&(Z>=54)&(Z<64),1)
    for sx,sy in((1,0),(0,1),(-1,0),(0,-1)):
        cx,cy=sx*64,sy*64
        m.f((abs(X-cx)<15)&(abs(Y-cy)<15)&(Z>18)&(Z<42),1)
        m.f((abs(X-cx)<15.6)&(abs(Y-cy)<15.6)&(Z>29)&(Z<35)&(((X+Y)%8)<5)&(m.a>0)&((abs(X-cx)>13.5)|(abs(Y-cy)>13.5)),5)
        m.f((np.hypot(X-cx,Y-cy)<2)&(Z>=42)&(Z<74),9); m.f((np.hypot(X-cx,Y-cy)<2.2)&(Z>=73)&(Z<77),7)
    # hangar, opening on +y face
    m.f((abs(X-0)<13)&(Y>62)&(Z>20)&(Z<37),0); m.f((abs(X)<13)&(Y>62)&(Z>19)&(Z<21),9)
    m.f((abs(X)<13)&(Y>75)&(Z>19)&(Z<21)&((X%6)<3),3); m.f((abs(X)<13)&(Y>62)&(Y<64)&(Z>21)&(Z<37),5)
    # dish
    m.f((r<4)&(Z>=62)&(Z<78),9)
    u=(X*.45+Y*.35+(Z-88)*.82); d2=X**2+Y**2+(Z-88)**2-u**2
    m.f((d2<24**2)&(abs(u-(d2/60-4))<1.4),1); m.f((d2<3)&(u>-3)&(u<14),2)
    return m.a
def panel():
    m=M(26,74,8); m.box(0,26,0,74,3,5,4); m.box(12,14,0,74,2,6,9)
    for y in range(0,74,12): m.box(0,26,y,y+1,3,6,9)
    return m.a
def rock(s,seed):
    rr=np.random.default_rng(seed); n=int(s*2.6); g=[np.linspace(-1.3,1.3,n)]*3; X,Y,Z=np.meshgrid(*g,indexing='ij')
    no=gaussian_filter(rr.normal(size=(n,)*3),n*.13); no/=no.std(); no2=gaussian_filter(rr.normal(size=(n,)*3),n*.045); no2/=no2.std()
    return np.where(X**2+(Y*1.25)**2+(Z*1.3)**2<.75+.2*no+.07*no2,8,0).astype(np.uint8)
P=[];C=[];Sh=[]
def put(a,cx,cy,cz,deg=0):
    nx,ny,nz=a.shape
    if deg:
        n=int(np.hypot(nx,ny))+2; I,J=np.meshgrid(np.arange(n)-n/2,np.arange(n)-n/2,indexing='ij'); t=np.radians(deg)
        u=np.round(I*np.cos(t)+J*np.sin(t)+nx/2-.5).astype(int); v=np.round(-I*np.sin(t)+J*np.cos(t)+ny/2-.5).astype(int)
        ok=(u>=0)&(u<nx)&(v>=0)&(v<ny); b=np.zeros((n,n,nz),np.uint8); b[ok]=a[u[ok],v[ok]]; a=b; nx=ny=n
    a=np.pad(a,2); o=(a>0).astype(float); s=gaussian_filter(o,1.3)
    g=-np.stack(np.gradient(s),-1); inner=uniform_filter(o,3)>.999
    idx=np.argwhere((a>0)&~inner); N=g[tuple(idx.T)]; N/=np.linalg.norm(N,axis=1)[:,None]+1e-6
    P.append(idx-np.array([a.shape[0]/2,a.shape[1]/2,2])+[cx,cy,cz]); C.append(a[tuple(idx.T)]); Sh.append(N)
def w(sx,sy): # screen position on plane -> world x,y
    return (sx/2+sy, sy-sx/2)
def at(sx,sy,z,a,deg=0): x,y=w(sx-W/2,sy); put(a,x,y,z,deg)
fz=34
at(300,150,22,station())
at(168,120,52,panel(),0); at(432,120,52,panel(),90)
at(480,262,40,freighter(),158)
at(292,300,fz,fighter(),-62)
at(590,104,46,fighter(True),140)
for i,(x,y,s,z) in enumerate([(70,232,34,8),(118,278,18,30),(40,300,14,4),(150,330,12,14),(596,330,24,10),(560,190,9,30),(92,170,8,40),(20,190,10,20),(560,352,9,2)]): at(x,y,z,rock(s,i+3))
P=np.concatenate(P);C=np.concatenate(C);N=np.concatenate(Sh)
# shadow map on the z=0 plane
k=-P[:,2]/L[2]; qx=np.round(P[:,0]+L[0]*k).astype(int); qy=np.round(P[:,1]+L[1]*k).astype(int)
O=1200; S=np.full((2400,2400),-1e9)
for dx in(0,1):
    for dy in(0,1): np.maximum.at(S,(qx+O+dx,qy+O+dy),P[:,2])
def render(plane,grid=False):
    yy,xx=np.mgrid[0:H,0:W]; X,Y=w(xx-W/2,yy)
    img=np.zeros((H,W,3)); img[:]=(8,7,18)
    st=R.random((H,W)); img[st>.9975]=(150,150,210); img[st>.9992]=(240,240,255)
    if plane:
        d=np.hypot(X+900,Y-1500)                       # distance to the planet = ring radius
        r1=np.random.default_rng(3); prof=gaussian_filter(r1.normal(size=4000),1.6); prof/=prof.std()
        prof2=gaussian_filter(r1.normal(size=4000),14); prof2/=prof2.std(); di=d.astype(int)%4000
        v=.50+.045*prof[di]+.085*prof2[di]+R.normal(size=(H,W))*.03
        bay=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.; B=bay[yy%4,xx%4]
        pal=np.array([(44,50,88),(60,70,112),(78,92,136),(102,118,158),(138,152,184)])
        lit=pal[np.clip(np.floor(v*5+B-.3),0,4).astype(int)]
        gx=np.clip(np.round(X).astype(int)+O,0,2399); gy=np.clip(np.round(Y).astype(int)+O,0,2399)
        sh=S[gx,gy]>-1e8
        shp=np.array([(14,16,42),(19,22,52),(24,29,62),(30,36,72),(38,45,84)])
        dark=shp[np.clip(np.floor(v*5+B-.3),0,4).astype(int)]
        g=np.where(sh[...,None],dark,lit)
        dg=gaussian_filter(np.random.default_rng(4).normal(size=(H,W)),9); dg/=dg.std()
        gap=(d>np.percentile(d,96.5)+5*dg)
        G2=np.random.default_rng(9)
        for _ in range(420):
            a,b=G2.integers(2,W-9),G2.integers(2,H-4)
            if not sh[b,a]:
                g[b,a]=(196,206,226); g[b,a+1]=(150,162,196); g[b+1,a+1:a+4+G2.integers(0,3)]=(20,24,56)                                 # a gap in the ring
        img=np.where(gap[...,None],img,g)
    if grid:
        # planet far below, lower left
        px,py,pr=18,392,215; u=(xx-px)/pr; v=(yy-py)/pr; q=u*u+v*v; on=q<1; zc=np.sqrt(np.clip(1-q,0,1))
        n=gaussian_filter(np.random.default_rng(12).normal(size=(H,W)),(9,15)); n/=n.std(); n2=gaussian_filter(np.random.default_rng(5).normal(size=(H,W)),(3,10)); n2/=n2.std()
        li=np.clip(.15+.9*(-.75*u-.45*v+.45*zc),0,1); bay=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.; B=bay[yy%4,xx%4]
        lv=np.clip(np.floor(li*4+B*.9),0,4).astype(int)
        sea=np.array([(8,10,30),(14,26,66),(22,48,108),(34,78,150),(60,112,184)]); land=np.array([(10,14,26),(24,40,46),(48,72,60),(86,104,70),(124,128,88)]); cl=np.array([(16,18,40),(54,62,100),(104,116,156),(156,168,200),(196,206,226)])
        pc=np.where((n2>1.0)[...,None],cl[lv],np.where((n>.55)[...,None],land[lv],sea[lv])); img=np.where(on[...,None],pc*.8,img)
        img[(q>=1)&(q<1.022)]=(48,84,160)
        # grid = scanner coverage round the player
        gx=np.clip(np.round(X).astype(int)+O,0,2399); gy=np.clip(np.round(Y).astype(int)+O,0,2399); sh=S[gx,gy]>-1e8
        cx,cy=w(292-W/2,300); dd=np.hypot(X-cx,Y-cy); Rn=262; ins=dd<Rn
        img=np.where((ins&~sh)[...,None],img*.72+np.array([12,30,58]),img)
        img=np.where((ins&sh)[...,None],img*.30+np.array([3,4,12]),img)
        c=32; line=(np.floor(X)%c<1)|(np.floor(Y)%c<1)
        img=np.where((line&ins&~sh)[...,None],img*.4+np.array([24,82,116]),img)
        img=np.where((line&ins&sh&((xx//2)%2==0))[...,None],np.array([26,36,78]),img)
        e=np.zeros((H,W),bool)
        for ax,k in((0,1),(0,-1),(1,1),(1,-1)): e|=sh&~np.roll(sh,k,ax)
        img[e&ins]=(74,96,176)
        rim=(abs(dd-Rn)<1.3)&((np.degrees(np.arctan2(Y-cy,X-cx)).astype(int)%6)<4); img[rim]=(70,200,220)
    ix=np.floor(P[:,0]-P[:,1]+W/2).astype(int); iy=np.floor((P[:,0]+P[:,1])/2-P[:,2]).astype(int)
    occ=S[qx+O,qy+O]>P[:,2]+3.2
    dif=np.clip(-(N@(L/np.linalg.norm(L))),0,1); s=np.where(occ,.12+.14*np.clip(N[:,2],0,1),.24+.78*dif); s+=.10*np.clip(N[:,2],0,1)
    lv=np.clip(np.floor(s*5),0,4).astype(int); em=np.isin(C,list(EM)); lv[em]=3
    lut=np.zeros((10,5,3)); 
    for m,r in RAMP.items(): lut[m]=r
    col=lut[C,lv]; depth=P[:,0]+P[:,1]+P[:,2]
    o=np.argsort(depth,kind='stable'); D=np.full((H,W),-1e9)
    for dx,dy in((0,0),(1,0),(0,1),(1,1)):
        x=ix[o]+dx; y=iy[o]+dy; ok=(x>=0)&(x<W)&(y>=0)&(y<H); xo,yo,oo=x[ok],y[ok],o[ok]
        # last write wins per depth order
        Z=np.full((H,W),-1e9); Q=np.zeros((H,W,3)); Z[yo,xo]=depth[oo]; Q[yo,xo]=col[oo]
        b=Z>D; D[b]=Z[b]; img[b]=Q[b]
    obj=D>-1e8; ed=np.zeros((H,W),bool)
    for ax,sft in((0,1),(0,-1),(1,1),(1,-1)): ed|=(~obj)&np.roll(obj,sft,ax)
    img[ed]=(8,7,20)
    def plume(sx,sy,z,dirdeg,ln,c):
        t=np.radians(dirdeg); 
        for i in range(ln):
            wx=-np.cos(t)*i; wy=-np.sin(t)*i; px=int(sx+wx-wy); py=int(sy-z+(wx+wy)/2)
            rr=max(0,int(2.2*(1-i/ln)+.5))
            for a in range(-rr,rr+1):
                for b in range(-rr,rr+1):
                    if 0<=px+a<W and 0<=py+b<H and not obj[py+b,px+a] and (i<ln*.5 or (px+a+py+b)%2): img[py+b,px+a]=c[min(len(c)-1,i*len(c)//ln)]
    [plume(292+e[0]-e[1]-0,300+(e[0]+e[1])/2,34+6,-62,22,c) for c in [[(230,250,255),(100,190,255),(50,130,240),(30,60,160)]] for e in EN]
    0 and plume(0,0,0,0,0,[(230,250,255),(100,190,255),(50,130,240),(30,60,160)])
    return np.clip(img,0,255).astype(np.uint8)
t=np.radians(-62); EN=[(np.cos(t)*-23-np.sin(t)*v,np.sin(t)*-23+np.cos(t)*v) for v in(-8,8)]
a=render(False,True); b=render(True)
Image.fromarray(a).save('grid.png'); Image.fromarray(b).save('ring.png')
for n in('grid','ring'): Image.open(n+'.png').resize((1280,720),0).save(n+'_2x.png')
