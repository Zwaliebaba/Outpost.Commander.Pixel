# Interface study: the scene of study3 with a real game camera (ship in the middle), plus the interface.
import re, math, numpy as np
from PIL import Image
src=open('study3.py').read()
a=src.index("at(300,150,22,station()"); b=src.index("ID=np.concatenate(ID)")
scene='''
at(70,62,22,station(),big=True)
at(202,32,52,panel(),90,True)
at(470,352,44,freighter(),158)
X,Y,Z=np.meshgrid(wren.ax,wren.ax,np.arange(-12,20.),indexing='ij'); t=np.radians(-62)
wr=wren.model(X*np.cos(t)+Y*np.sin(t),-X*np.sin(t)+Y*np.cos(t),Z)
at(300,228,40,np.where(wr>0,wr+10,0).astype(np.uint8))
at(500,146,46,fighter(True),140)
for i,(x,y,s_,z) in enumerate([(395,190,34,30),(150,300,18,34),(585,262,24,34),(560,60,9,40),(40,230,10,40),(250,96,9,38)]): at(x,y,z,rock(s_,i+3),0,s_>=24)
'''
src=src[:a]+scene+src[b:]
src=src.replace("292-W/2,330","300-W/2,228").replace("plume(292+ex-ey,330+","plume(300+ex-ey,228+").replace("px,py,pr=18,392,215","px,py,pr=-40,470,215")
src=src[:src.index("for m in('fly','pause')")]
exec(src)
fly=render('fly'); pau=render('pause')
F=open('font5x7.txt').read().split('\n')
G={}
for l in F:
    if l: G[l[0]]=[int(v,16) for v in l[2:].split()]
def tw(s): return sum((3 if c==' ' else len(G[c])+1) for c in s)-1
class U:
    def __init__(s,im): s.p=im.astype(float)
    def r(s,x0,y0,x1,y1,c,a=1.):
        x0,y0=max(0,x0),max(0,y0); q=s.p[y0:y1,x0:x1]; q[:]=q*(1-a)+np.array(c)*a
    def px(s,x,y,c):
        if 0<=x<W and 0<=y<H: s.p[int(y),int(x)]=c
    def t(s,x,y,m,c,sh=True):
        for ch in m:
            if ch==' ': x+=3; continue
            for i,col in enumerate(G[ch]):
                for j in range(8):
                    if col>>j&1:
                        if sh: s.px(x+i+1,y+j+1,(6,6,16))
            for i,col in enumerate(G[ch]):
                for j in range(8):
                    if col>>j&1: s.px(x+i,y+j,c)
            x+=len(G[ch])+1
        return x
    def fr(s,x0,y0,x1,y1,c):
        s.r(x0,y0,x1,y0+1,c);s.r(x0,y1-1,x1,y1,c);s.r(x0,y0,x0+1,y1,c);s.r(x1-1,y0,x1,y1,c)
    def pan(s,x0,y0,x1,y1,c=(50,62,100)): s.r(x0,y0,x1,y1,(10,12,28),.86); s.fr(x0,y0,x1,y1,c)
    def line(s,a,b,c,on=1,off=0):
        n=int(max(abs(b[0]-a[0]),abs(b[1]-a[1])))
        for i in range(n+1):
            if i%(on+off)<on: s.px(round(a[0]+(b[0]-a[0])*i/n),round(a[1]+(b[1]-a[1])*i/n),c)
    def bar(s,x,y,w,h,v,c):
        s.r(x,y,x+w,y+h,(34,38,60)); s.r(x,y,x+round(w*v),y+h,c)
WH=(232,236,248);GY=(146,154,184);DM=(92,100,134);GR=(90,220,130);RD=(255,84,74);YE=(255,206,84);CY=(96,210,236);OR=(255,150,50)
HEAT=[(70,130,240),(110,190,255),(210,235,255),(255,190,80),(255,120,30)]
def heat(u,x,y,n,seg=5,w=9,h=5):
    for i in range(seg): u.r(x+i*(w+1),y,x+i*(w+1)+w,y+h,HEAT[i] if i<n else (34,38,60))
def ship(u,x,y,state,col,ram=False,sel=None):
    """top-down outline, nose up, 6 slots. ok = filled, damaged = half, off = cross, empty = hollow"""
    pts=[(17,0),(22,10),(22,18),(33,30),(33,36),(23,36),(21,42),(13,42),(11,36),(1,36),(1,30),(12,18),(12,10),(17,0)]
    if ram: pts=[(9,0),(25,0),(28,8),(25,20),(32,32),(30,40),(20,38),(14,38),(4,40),(2,32),(9,20),(6,8),(9,0)]
    for a_,b_ in zip(pts,pts[1:]): u.line((x+a_[0],y+a_[1]),(x+b_[0],y+b_[1]),col)
    S={'nose':(15,5),'left':(5,29),'right':(25,29),'spine':(15,15),'belly':(15,24),'stern':(15,34)}
    for k,(a_,b_) in S.items():
        X0,Y0=x+a_,y+b_; st=state.get(k,'empty')
        if st=='ok': u.r(X0,Y0,X0+5,Y0+5,GR if not ram else (176,182,206))
        elif st=='dam': u.fr(X0,Y0,X0+5,Y0+5,YE); u.r(X0,Y0+2,X0+5,Y0+5,YE)
        elif st=='arm': u.r(X0-4,Y0-1,X0+9,Y0+4,(176,182,206))
        elif st=='off':
            for i in range(5): u.px(X0+i,Y0+i,RD); u.px(X0+4-i,Y0+i,RD)
        else: u.fr(X0,Y0,X0+5,Y0+5,DM)
        if k==sel: u.fr(X0-2,Y0-2,X0+7,Y0+7,YE)
def foe(u,x,y,w,h,c=RD):   # enemy: sharp corner angles
    for sx in(-1,1):
        for sy in(-1,1):
            X0,Y0=x+sx*w,y+sy*h
            for i in range(8): u.px(X0-sx*i,Y0,c); u.px(X0,Y0-sy*min(i,6),c)
def friend(u,x,y,c=GR):    # friend: a chevron under the ship
    for i in range(6): 
        for d in(0,1): u.px(x-i,y+i//2+d,c); u.px(x+i,y+i//2+d,c)
def arrow(u,x,y,d,c):
    for i in range(6):
        for j in range(-i,i+1):
            u.px(*( (x+i,y+j) if d=='l' else (x-i,y+j) if d=='r' else (x+j,y+i) if d=='u' else (x+j,y-i)),c)
def scanner(u,cx,cy,rx=46,ry=23):
    rr=np.random.default_rng(2)
    for y in range(-ry,ry+1):
        for x in range(-rx,rx+1):
            q=(x/rx)**2+(y/ry)**2
            if q<1:
                u.r(cx+x,cy+y,cx+x+1,cy+y+1,(8,18,30),.85)
                quiet=((x+27)/8)**2+((y+5)/4)**2<1            # a quiet patch: no noise at all
                if rr.random()<.20 and not quiet: u.px(cx+x,cy+y,(26,74,92))
            elif q<1.07: u.px(cx+x,cy+y,(60,120,146))
    for i in(-1,0,1): u.px(cx+i,cy,WH); u.px(cx,cy+i,WH)
    for i in range(4): u.px(cx+17+i,cy-9,RD);u.px(cx+17+i,cy-6,RD);u.px(cx+17,cy-9+i,RD);u.px(cx+20,cy-9+i,RD)
    for i in(-2,-1,0,1,2): u.px(cx+15+i,cy+9+abs(i)//2,GR)
    u.t(cx+28,cy-1,'?',YE,False)
    u.r(cx-24,cy-15,cx-19,cy-11,OR)
def order(u,x,y,n,txt,v,left,c=CY,w=92):
    u.r(x,y,x+w,y+17,(10,12,28),.72); u.t(x+3,y+3,n,c); u.t(x+12,y+3,txt,WH); u.t(x+w-3-tw(left),y+3,left,GY); u.bar(x+3,y+13,w-6,2,v,c)
# ---------- in flight ----------
u=U(fly)
def common(u):
    foe(u,500,96,36,24); friend(u,470,326)
common(u)
u.r(468,64,532,69,(10,12,28),.7); u.bar(469,65,62,3,.8,RD)
u.t(469,54,'Ram',WH)
u.r(0,2,tw('Bring the freighter home')+13,17,(10,12,28),.8); u.t(6,6,'Bring the freighter home',YE)
arrow(u,633,214,'r',YE); u.t(620,210,'?',YE)
u.r(3,306,136,356,(10,12,28),.72); ship(u,8,310,{'nose':'ok','left':'empty','right':'empty','spine':'dam','belly':'ok','stern':'empty'},GR)
for i,(n,v,c) in enumerate([('Shield',.45,CY),('Hull',.85,GR)]):
    u.t(48,312+i*14,n,GY); u.bar(82,313+i*14,49,5,v,c)
u.t(48,340,'Heat',GY); heat(u,82,341,4)
scanner(u,588,331)
order(u,240,338,'1','Radiator',.6,'2s'); order(u,336,338,'4','Focus',.3,'3s')
Image.fromarray(np.clip(u.p,0,255).astype(np.uint8)).save('study-interface-flight.png')
# ---------- command pause ----------
u=U(pau*.8)
common(u)
# route: behind the rock, out on the flank; ghost = where the ship is when the order is ready
pts=[(326,176),(352,196),(392,206),(432,196),(456,170),(474,140)]
def cr(ps,n=90):
    q=[ps[0]]+ps+[ps[-1]]; o=[]
    for i in range(1,len(q)-2):
        p0,p1,p2,p3=[np.array(v,float) for v in q[i-1:i+3]]
        for t in np.linspace(0,1,n//(len(ps)-1),endpoint=False): o.append(.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3))
    return o
for i,p in enumerate(cr(pts,300)):
    if i%8<5: u.px(p[0],p[1],GR); u.px(p[0],p[1]+1,GR)
gx,gy=446,184
for a_,b_ in [((gx-9,gy),(gx,gy-5)),((gx,gy-5),(gx+9,gy)),((gx+9,gy),(gx,gy+5)),((gx,gy+5),(gx-9,gy))]: u.line(a_,b_,WH)
u.t(gx+13,gy-3,'4s',WH)
u.r(0,0,W,1,CY);u.r(0,H-1,W,H,CY);u.r(0,0,1,H,CY);u.r(W-1,0,W,H,CY)
m='Command pause'; u.r(320-tw(m)//2-6,1,320+tw(m)//2+7,14,(10,12,28),.9); u.t(320-tw(m)//2,4,m,CY)
# own ship and energy
u.pan(6,182,112,292); u.t(11,186,'Wren',GR)
ship(u,12,199,{'nose':'ok','spine':'dam','belly':'ok'},GR)
u.t(54,200,'Shield',GY); u.bar(54,209,52,4,.45,CY); u.t(54,216,'Hull',GY); u.bar(54,225,52,4,.85,GR); u.t(54,232,'Heat',GY); heat(u,56,241,4,5,9,4)
u.t(11,250,'Energy 4',WH)
for i,(n,v) in enumerate([('Shields',1),('Engines',1),('Scanner',2)]):
    y=261+i*10; u.t(11,y,n,GY)
    for k in range(2):
        X0=62+k*16
        (u.r if k<v else u.fr)(X0,y,X0+13,y+7,CY if k<v else DM)
# target
u.pan(528,182,634,292,(120,50,60)); u.t(533,186,'Ram',RD); pass
ship(u,534,199,{'nose':'arm','left':'ok','right':'ok','stern':'ok','spine':'ok'},(190,80,80),True,'stern')
u.t(576,200,'Hull',GY); u.bar(576,209,52,4,.8,RD); u.t(576,216,'Heat',GY); heat(u,576,225,3,5,9,4)
u.t(533,248,'Aim: stern',YE); u.t(533,259,'Front: armoured',GY); u.t(533,270,'Stern turned away',OR); u.t(533,280,'Ready in 4s',GY)
# six stations
crew=[('1','Repair','Ines','Radiator',.6,'2s',CY),('2','Weapons','Renn','Fire at stern',0,'4s',YE),('3','Cargo','Marrow','No order',None,'',DM),('4','Scanner','Suri','Focus on ?',.3,'3s',CY),('5','Crew','','Move someone',None,'',DM),('6','Escorts','Pim','Follow',1,'',GR)]
for i,(n,s_,who,o_,v,l,c) in enumerate(crew):
    x=6+i*105; sel=i==1
    u.pan(x,298,x+103,354,YE if sel else (50,62,100))
    u.r(x+4,302,x+13,312,YE if sel else (50,62,100)); u.t(x+6,304,n,(10,12,28) if sel else WH,False)
    u.t(x+17,304,s_,WH); u.t(x+99-tw(who),304,who,GY)
    u.t(x+5,322,o_,WH if v is not None else DM); 
    if l: u.t(x+99-tw(l),322,l,GY)
    if v is not None: u.bar(x+5,335,94,4,v,c)
    u.t(x+5,343,{0:'Running',1:'Planned',3:'Running',5:'Freighter'}.get(i,''),c)
Image.fromarray(np.clip(u.p,0,255).astype(np.uint8)).save('study-interface-pause.png')
for f in('flight','pause'):
    im=Image.open(f'study-interface-{f}.png'); im.resize((1280,720),0).save(f'{f}-2x.png'); im.resize((1920,1080),0).save(f'{f}-3x.png')
