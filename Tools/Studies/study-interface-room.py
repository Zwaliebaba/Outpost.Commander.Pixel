# Interface room study: the same three screens in each way of getting more room. Needs study4.py and what it needs.
import re, sys, json, numpy as np
from PIL import Image
src=open('study4.py').read()
exec(src[:src.index("# ---------- in flight ----------")])     # scene, font G, colours, helpers
F7=dict(g=G,cap=7,lh=11,sp=3)
S5='''A 2 5 5 7 5|.#. #.# ### #.# #.#
B|##. #.# ##. #.# ##.
C|.## #.. #.. #.. .##
D|##. #.# #.# #.# ##.
E|### #.. ##. #.. ###
F|### #.. ##. #.. #..
G|.### #... #.## #..# .###
H|#.# #.# ### #.# #.#
I|# # # # #
J|..# ..# ..# #.# .#.
K|#.# #.# ##. #.# #.#
L|#.. #.. #.. #.. ###
M|#...# ##.## #.#.# #...# #...#
N|#..# ##.# #.## #..# #..#
O|.##. #..# #..# #..# .##.
P|##. #.# ##. #.. #..
Q|.##. #..# #..# #.#. .#.#
R|##. #.# ##. #.# #.#
S|.## #.. .#. ..# ##.
T|### .#. .#. .#. .#.
U|#.# #.# #.# #.# ###
V|#.# #.# #.# #.# .#.
W|#...# #...# #.#.# ##.## #...#
X|#.# #.# .#. #.# #.#
Y|#.# #.# .#. .#. .#.
Z|### ..# .#. #.. ###
a|... .## #.# #.# .##
b|#.. ##. #.# #.# ##.
c|.. .# #. #. .#
d|..# .## #.# #.# .##
e|... .#. #.# ##. .##
f|.# #. ## #. #.
g|... .## #.# .## ..# ##.
h|#.. ##. #.# #.# #.#
i|# . # # #
j|.# .. .# .# .# #.
k|#.. #.# ##. ##. #.#
l|# # # # #
m|..... ####. #.#.# #.#.# #.#.#
n|... ##. #.# #.# #.#
o|... .#. #.# #.# .#.
p|... ##. #.# #.# ##. #..
q|... .## #.# #.# .## ..#
r|.. ## #. #. #.
s|... .## ##. .## ##.
t|#. ## #. #. .#
u|... #.# #.# #.# .##
v|... #.# #.# #.# .#.
w|..... #.#.# #.#.# #.#.# .#.#.
x|... #.# .#. .#. #.#
y|... #.# #.# .## ..# ##.
z|... ### .## ##. ###
0|### #.# #.# #.# ###
1|.# ## .# .# .#
2|##. ..# .#. #.. ###
3|##. ..# .#. ..# ##.
4|#.# #.# ### ..# ..#
5|### #.. ##. ..# ##.
6|.## #.. ### #.# ###
7|### ..# .#. .#. .#.
8|### #.# ### #.# ###
9|### #.# ### ..# ##.
.|. . . . #
,|. . . . # #
:|. # . # .
?|##. ..# .#. ... .#.
!|# # # . #
'|# # . . .
-|.. .. ## .. ..
+|... .#. ### .#. ...
/|..# ..# .#. #.. #..
(|.# #. #. #. .#
)|#. .# .# .# #.
"|#.# #.# ... ... ...'''
G5={}
for l in S5.split('\n'):
    k=l[0]; rows=l.split('|',1)[1].split(); w=max(map(len,rows))
    G5[k]=[sum(1<<j for j,r in enumerate(rows) if r.ljust(w,'.')[i]=='#') for i in range(w)]
F5=dict(g=G5,cap=5,lh=8,sp=2)
class S:                                       # an interface surface with its own alpha
    def __init__(s,w,h,f): s.w,s.h,s.f=w,h,f; s.c=np.zeros((h,w,3)); s.a=np.zeros((h,w))
    def r(s,x0,y0,x1,y1,c,a=1.):
        x0,y0,x1,y1=[int(round(v)) for v in(x0,y0,x1,y1)]; x0,y0=max(0,x0),max(0,y0)
        q=s.c[y0:y1,x0:x1]; b=s.a[y0:y1,x0:x1]; n=a+b*(1-a); q[:]=(np.array(c)*a+q*(b*(1-a))[...,None])/n[...,None]; b[:]=n
    def px(s,x,y,c):
        if 0<=x<s.w and 0<=y<s.h: s.c[int(y),int(x)]=c; s.a[int(y),int(x)]=1
    fr=U.fr; line=U.line; bar=U.bar
    def pan(s,x0,y0,x1,y1,c=(50,62,100),a=.86): s.r(x0,y0,x1,y1,(10,12,28),a); s.fr(x0,y0,x1,y1,c)
    def tw(s,m): return sum(s.f['sp'] if c==' ' else len(s.f['g'][c])+1 for c in m)-1
    def t(s,x,y,m,c,right=False,sh=True):
        x=int(x); y=int(y)
        if right: x-=s.tw(m)
        for k in((1,0) if sh else (0,)):
            X=x
            for ch in m:
                if ch==' ': X+=s.f['sp']; continue
                for i,col in enumerate(s.f['g'][ch]):
                    for j in range(8):
                        if col>>j&1: s.px(X+i+k,y+j+k,(6,6,16) if k else c)
                X+=len(s.f['g'][ch])+1
        return X
    def wrap(s,m,w):
        o=['']
        for q in m.split():
            n=(o[-1]+' '+q).strip()
            if s.tw(n)>w: o.append(q)
            else: o[-1]=n
        return o
    def para(s,x,y,m,c,w):
        for l in s.wrap(m,w): s.t(x,y,l,c); y+=s.f['lh']
        return y
    def img(s): return np.dstack([s.c,s.a*255]).clip(0,255).round().astype(np.uint8)
def wren_top(k):                               # the Wren from above, nose up, k pixels per model unit
    n=int(52*k); ax=(np.arange(n)+.5)/k-26; zz=np.arange(-6,14,.5)
    X,Y,Z=np.meshgrid(-ax,ax,zz,indexing='ij'); a=wren.model(X,Y,Z); hit=a>0
    top=len(zz)-1-np.argmax(hit[:,:,::-1],2); on=hit.any(2); m=np.take_along_axis(a,top[...,None],2)[...,0]
    z=np.where(on,zz[top],-6); gy,gx=np.gradient(gaussian_filter(z,.5*k)); g=(-gx*1.-gy*.6)*-k
    lv=np.clip(np.round(2.6+g*1.1),0,4).astype(int); im=np.zeros((n,n,3))
    for q,r in wren.RAMP.items():
        for i in range(5): im[(m==q)&on&(lv==i)]=r[i]
    ed=on&~(np.roll(on,1,0)&np.roll(on,-1,0)&np.roll(on,1,1)&np.roll(on,-1,1)); im[ed]=(14,16,34)
    return im,on
def face(s,x,y,n,hair,suit,skin=((122,74,62),(178,118,92),(222,164,128))):   # placeholder portrait
    s.r(x,y,x+n,y+n,(22,28,56)); yy,xx=np.mgrid[0:n,0:n]; u=(xx+.5)/n*2-1; v=(yy+.5)/n*2-1
    def f(c,col): 
        for b,a in np.argwhere(c): s.px(x+a,y+b,col)
    f((v>.42+.5*u*u),suit[0]); f((v>.42+.5*u*u)&(u<.0),suit[1]); f((abs(u)<.17)&(v>.2)&(v<.62),skin[0])
    f((u/.52)**2+((v+.22)/.64)**2<1,hair[0]); h=(u/.4)**2+((v+.1)/.5)**2<1
    f(h,skin[1]); f(h&(u>.16),skin[0]); f(h&(u<-.12)&(v>-.2)&(v<.12),skin[2])
    f(((u/.5)**2+((v+.42)/.34)**2<1)&(v<-.28+.2*u),hair[0]); f(((u/.42)**2+((v+.5)/.2)**2<1)&(u<.1),hair[1])
    for e in(-.17,.17): f((abs(u-e)<.075)&(abs(v+.08)<.045),(16,16,30))
    f((abs(u)<.13)&(abs(v-.2)<.03),(110,54,54)); s.fr(x,y,x+n,y+n,(80,96,146))
INES=((60,30,24),(112,60,38)),((44,74,72),(62,110,100)); SURI=((24,24,44),(54,56,92)),((62,56,108),(88,84,152)); REN=((134,118,92),(190,172,130)),((92,52,48),(140,76,62))
def flight(w,h,f):
    s=S(w,h,f); lh=f['lh']; big=w>=800; m=4
    pw=max(s.tw('They see you'),s.tw('Bring the radiator home'))+14
    s.pan(m,m,m+pw,m+2*lh+7,a=.72); s.t(m+6,m+5,'Bring the radiator home',YE); s.t(m+6,m+5+lh,'They see you',RD)
    y=m+2*lh+12
    for n,a,b in(('Marlowe',.9,.7),('Okafor',.3,.55)):
        s.r(m,y,m+pw,y+lh+6,(10,12,28),.72); s.t(m+6,y+3,n,GR); s.bar(m+pw-50,y+4,44,2,a,CY); s.bar(m+pw-50,y+8,44,2,b,GR); y+=lh+7
    s.pan(m,h-54,m+136,h-m,a=.72); ship(s,m+5,h-50,{'nose':'ok','spine':'dam','belly':'ok'},GR)
    for i,(n,v,c) in enumerate([('Shield',.45,CY),('Hull',.85,GR)]): s.t(m+45,h-47+i*14,n,GY); s.bar(m+80,h-46+i*14,49,5,v,c)
    s.t(m+45,h-19,'Heat',GY); heat(s,m+80,h-18,4)
    rx,ry=(62,31) if big else (46,23); scanner(s,w-rx-m-2,h-ry-m-2,rx,ry)
    tx="Something heard us. It is coming from the side of the outpost, and with that on board you are only just faster. Q drops the load."
    n=30 if f['cap']==7 else 24; W0=300 if f['cap']==7 else 230; x=(w-W0-n)//2; L=s.wrap(tx,W0-n-14); H0=max(n+8,(len(L)+1)*lh+8); y=h-m-H0
    s.pan(x,y,x+W0+n,h-m,a=.8); face(s,x+4,y+4,n,*SURI); s.t(x+n+10,y+5,'Suri',CY); s.t(x+n+16+s.tw('Suri'),y+5,'scanner, on duty',DM)
    for i,l in enumerate(L): s.t(x+n+10,y+5+(i+1)*lh,l,WH)
    return s
def talk(w,h,f):
    s=S(w,h,f); lh=f['lh']; big=w>=800; m=6
    tx="Commander, look at this before the generator crew sweeps it up. These burn marks are on the inside of the hangar. The doors were closed when somebody fired, and nothing here was hit from outside. Whoever did this had already been let in, or had been here all along."
    ans=['Could it have been one of our own people?','Show me. Is there anything left of the weapon?','Later. First I want light and air in this place.']
    n=(96 if big else 64) if f['cap']==7 else 64; W0=min(w-2*m,560 if f['cap']==7 else 430); x=(w-W0)//2; tw_=W0-n-24
    L=s.wrap(tx,tw_); H0=max(n+16,(len(L)+1+len(ans))*lh+lh+16+len(ans)*3); y=h-m-H0
    s.pan(x,y,x+W0,h-m,a=.92); face(s,x+8,y+8,n,*INES); X=x+n+16
    s.t(X,y+8,'Ines',GR); s.t(X+6+s.tw('Ines'),y+8,'engineer',DM); Y=y+8+lh+2
    for l in L: s.t(X,Y,l,WH); Y+=lh
    Y+=5
    for i,a in enumerate(ans):
        if i==1: s.r(X-3,Y-2,x+W0-8,Y+lh,(40,52,96),1)
        s.t(X,Y,str(i+1),YE); s.t(X+10,Y,a,WH if i==1 else GY); Y+=lh+3
    return s
ITEMS=[('Heat radiator','Spine',1),('Focused scanner','Nose',0),('Tow cable','Stern',0),('Decoy launcher','Stern',0),('Flank gun','Flank',2),('Mine rack','Belly',0),('Mining laser','Nose',0),('Silent engine','Stern',0)]
SLOTS=[('Nose','Cannon','ok'),('Spine','Heat radiator','new'),('Left flank','Flank gun','ok'),('Right flank','Flank gun','dam'),('Belly','Cargo hold','ok'),('Stern','Empty','empty')]
def fitting(w,h,f):
    s=S(w,h,f); lh=f['lh']; c7=f['cap']==7; s.r(0,0,w,h,(12,14,30)); m=6
    for i in range(0,w,16): s.r(i,0,i+1,h,(17,20,42))
    for i in range(0,h,16): s.r(0,i,w,i+1,(17,20,42))
    s.r(0,0,w,lh+9,(20,24,50)); s.t(m+2,5,'Hangar',YE); s.t(m+12+s.tw('Hangar'),5,'Wren, "Second Chance"',WH); s.t(w-m,5,'Esc: back to the outpost',GY,right=True)
    top=lh+14; bot=h-lh-10; L0=round(w*.245); R0=round(w*.30); a,b=m+L0,w-m-R0
    s.r(0,bot+4,w,h,(20,24,50)); s.t(m+2,bot+7,'Click a slot, then a find',GY); s.t(w-m,bot+7,'Enter: fit   Del: dismantle for its blueprint',GY,right=True)
    # finds
    s.pan(m,top,a,bot); s.t(m+6,top+5,'In the hold',YE); s.t(a-6,top+5,'8 of 12',GY,right=True); y=top+lh+8; row=lh+(5 if w>=800 or not c7 else 3)
    for i,(n,p,q) in enumerate(ITEMS):
        if i==0: s.r(m+2,y-2,a-2,y+lh,(40,52,96))
        s.t(m+6,y,n,WH if i==0 else GY); s.t(a-6,y,p,CY if i==0 else DM,right=True); y+=row
    y+=4; s.r(m+6,y,a-6,y+1,(50,62,100)); y+=6; s.t(m+6,y,'Blueprints',YE); y+=lh+1
    y=s.para(m+6,y,'Cannon, flank gun, cargo hold, tow cable',GY,L0-12); Yl=y
    # ship
    k=(3.6 if w>=900 else 3.0) if w>=800 else (2.3 if c7 else 2.3); im,on=wren_top(k); n=len(on); X=(a+b-n)//2; Y=top+4+(8 if w>=800 else 0)
    for q,p in np.argwhere(on): s.px(X+p,Y+q,im[q,p])
    P={'Nose':(26,7),'Spine':(26,31),'Left flank':(10,38),'Right flank':(42,38),'Belly':(26,21),'Stern':(26,46)}; z=5 if w<800 else 7
    for nme,(px,py) in P.items():
        cx,cy=X+px*k,Y+py*k; st=dict((q[0],q[2]) for q in SLOTS)[nme]
        s.r(cx-z,cy-z,cx+z,cy+z,(10,12,28),.9); s.fr(int(cx-z),int(cy-z),int(cx+z),int(cy+z),YE if st=='new' else DM if st=='empty' else GR if st=='ok' else OR)
        if st!='empty': s.r(cx-z+3,cy-z+3,cx+z-3,cy+z-3,YE if st=='new' else GR if st=='ok' else OR)
    y=max(Y+n+4,bot-6*(lh+1)-8); Ys=y; s.pan(a+6,y-4,b-6,bot); 
    for nme,it,st in SLOTS:
        s.t(a+12,y+1,nme,YE if st=='new' else GY); s.t(a+12+s.tw('Right flank')+10,y+1,it,YE if st=='new' else DM if st=='empty' else WH)
        s.t(b-12,y+1,{'new':'trying','dam':'damaged'}.get(st,''),YE if st=='new' else OR,right=True); y+=lh+1
    # detail
    s.pan(b,top,w-m,bot,(120,104,50)); x=b+7; W1=R0-14; y=top+5; s.t(x,y,'Heat radiator',YE); s.t(w-m-6,y,'Spine',CY,right=True); y+=lh+3
    y=s.para(x,y,'The guns cool much faster, also while they fire.',GR,W1)+3
    y=s.para(x,y,'Glows on your back: Raiders see you from a third further away.',OR,W1)+3
    y=s.para(x,y,'On the belly it stays hidden, but it cools slowly there.',GY,W1)+5
    s.r(x,y-2,x+W1,y-1,(50,62,100)); y+=2; s.t(x,y,'Now',DM); s.t(w-m-6,y,'With this',DM,right=True); y+=lh+1
    for n_,v,v2,g in(('Cooling',.4,.8,1),('Seen from',.45,.6,0),('Speed',.7,.7,1),('Turning',.8,.8,1),('Scanner',.35,.35,1)):
        s.t(x,y,n_,GY); q=x+s.tw('Seen from')+8; wd=x+W1-q; s.bar(q,y+1,wd,f['cap']-2,v2,GR if g else OR); s.r(q,y+1,q+round(wd*min(v,v2)),y+f['cap']-1,CY); y+=lh+1
    y+=4; s.r(x,y-2,x+W1,y-1,(50,62,100)); y+=2
    s.t(x,y,'Ines',GR); y+=lh; y=s.para(x,y,"I can have it on in an hour. Just don't sit behind a rock with that and call it hiding.",WH,W1)
    s.over=dict(list=int(bot-Yl),detail=int(bot-y),ship=int(Ys-4-Y-n)); return s
V={'640':(640,360,F7),'640s':(640,360,F5),'960':(960,540,F7),'853':(853,480,F7),'1280':(1280,720,F7)}
sc={'flight':flight,'talk':talk,'fitting':fitting}
u=U(fly); foe(u,500,96,36,24); friend(u,470,326); u.bar(469,65,62,3,.8,RD); arrow(u,633,214,'r',YE)
world=np.clip(u.p,0,255).astype(np.uint8); Image.fromarray(world).save('world.png')
for v,(w,h,f) in V.items():
    for n,fn in sc.items():
        s=fn(w,h,f); im=s.img(); Image.fromarray(im).save(f'ui-{n}-{v}.png')
        print(n,v,'covers %.1f%%'%(100*(s.a>0).mean()),getattr(s,'over',''))
def comp(n,v,ws,us):
    W0,H0=640*ws,360*ws; b=Image.fromarray(world).resize((W0,H0),0).convert('RGBA'); i=Image.open(f'ui-{n}-{v}.png'); i=i.resize((i.width*us,i.height*us),0)
    b.alpha_composite(i,((W0-i.width)//2,(H0-i.height)//2)); return b.convert('RGB')
if __name__=='__main__':
    for n in sc:
        for v,us in(('640',3),('640s',3),('960',2)): comp(n,v,3,us).save(f'room-{n}-{v}-1080p.png')
