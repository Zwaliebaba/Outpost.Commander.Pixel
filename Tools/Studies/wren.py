import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, uniform_filter
L=np.array([1,-.45,-.75]); LN=L/np.linalg.norm(L)
HU,GR,DK,GL,EN=1,2,3,4,5
RAMP={HU:[(34,32,58),(70,70,104),(120,122,154),(174,178,202),(228,232,242)],
 GR:[(10,40,44),(18,78,66),(34,124,84),(78,178,104),(160,224,140)],
 DK:[(20,18,36),(36,34,54),(56,56,80),(82,82,110),(116,118,146)],
 GL:[(14,20,60),(26,44,110),(44,84,170),(96,160,226),(214,240,255)],
 EN:[(70,150,255)]*2+[(130,205,255)]*2+[(235,250,255)]}
def tint(c): return tuple(int(v) for v in np.array(c)*[.42,.46,.66]+[2,3,12])
RS={m:([tint(c) for c in r] if m!=EN else r) for m,r in RAMP.items()}
def model(X,Yr,Z):
    """Wren: nose at +X, starboard/port symmetric, origin mid-hull"""
    Y=abs(Yr); a=np.zeros(X.shape,np.uint8)
    def f(c,m): a[c]=m
    # swept wings with drooped tips
    te=-17+.18*Y; le=9-.75*Y; zw=-1.2-.06*Y
    f((X>te)&(X<le)&(Y<23)&(abs(Z-zw)<1.5),HU)
    f((X>te)&(X<le)&(Y>14.5)&(Y<18.5)&(abs(Z-zw)<1.7),GR)
    f((X>te-3)&(X<te+11)&(abs(Y-22.5)<1.6)&(abs(Z-zw-.5)<2.4),DK)
    # fuselage
    t=np.clip((X+16)/40,0,1); r=1-np.clip((X-2)/22,0,1)**1.8*.86
    f(((Y/(6.3*r+.01))**2+((Z-.6)/(4.8*r+.01))**2<1)&(X>-17)&(X<24.5),HU)
    f(((Y/(6.3*r+.01))**2+((Z-.6)/(4.8*r+.01))**2<1)&(X>17.5)&(X<20.5),GR)
    # canopy
    f(((X-5)/7.5)**2+(Y/3.3)**2+((Z-3.6)/3.6)**2<1,GL)
    f((((X-5)/7.5)**2+(Y/3.3)**2+((Z-3.6)/3.6)**2<1)&(X<-.2),DK)
    # engines
    f((np.hypot(Y-8,Z-.6)<3.9)&(X>-20)&(X<-2),HU); f((np.hypot(Y-8,Z-.6)<4.1)&(X>-15)&(X<-12),DK)
    f((np.hypot(Y-8,Z-.6)<2.9)&(X<-18.2)&(X>-21),EN)
    # dorsal fin, spine slot
    f((Y<1.1)&(X>-17)&(X<-6)&(Z>3)&(Z<11+.45*(-6-X)*.6)&(Z<3+(-4-X)*1.1),GR)
    return a
S=76
ax=np.arange(-S/2,S/2); 
def cells(deg,alt,hs=1.0):
    X,Y,Z=np.meshgrid(ax,ax,np.arange(-12,20.),indexing='ij'); t=np.radians(deg)
    a=model(X*np.cos(t)+Y*np.sin(t),-X*np.sin(t)+Y*np.cos(t),Z)
    o=(a>0).astype(float); s=gaussian_filter(o,1.25); inner=uniform_filter(o,3)>.999
    idx=np.argwhere((a>0)&~inner); g=-np.stack(np.gradient(s),-1)[tuple(idx.T)]; g/=np.linalg.norm(g,axis=1)[:,None]+1e-6
    P=idx+np.array([-S/2,-S/2,-12+alt]); return P,a[tuple(idx.T)],g
def shadowmap(P):
    k=-P[:,2]/L[2]; q=np.round(P[:,:2]+L[:2]*k[:,None]).astype(int)+150; M=np.full((302,302),-1e9)
    for dx in(0,1):
        for dy in(0,1): np.maximum.at(M,(q[:,0]+dx,q[:,1]+dy),P[:,2])
    return M,q
def draw(img,cx,cy,deg,alt=12,shade=False,shadow=True,flame=0):
    H,W=img.shape[:2]; P,C,N=cells(deg,alt); M,q=shadowmap(P); yy,xx=np.mgrid[0:H,0:W]
    sx=xx-cx; sy=yy-cy; gx=np.round(sx/2+sy).astype(int)+150; gy=np.round(sy-sx/2).astype(int)+150
    ok=(gx>=0)&(gx<302)&(gy>=0)&(gy<302); sh=np.zeros((H,W),bool); sh[ok]=M[gx[ok],gy[ok]]>-1e8
    if shadow and not shade:
        img[sh]=img[sh]*.22+np.array([3,4,12])
        e=sh&~(np.roll(sh,1,0)&np.roll(sh,-1,0)&np.roll(sh,1,1)&np.roll(sh,-1,1)); img[e]=(74,96,176)
    occ=M[q[:,0],q[:,1]]>P[:,2]+3
    dif=np.clip(-(N@LN),0,1); s=np.where(occ,.12+.14*np.clip(N[:,2],0,1),.24+.78*dif)+.10*np.clip(N[:,2],0,1)
    lv=np.clip(np.floor(s*5),0,4).astype(int); lv[C==EN]=3
    lut=np.zeros((6,5,3)); R=RS if shade else RAMP
    for m,r in R.items(): lut[m]=r
    col=lut[C,lv]; ix=np.floor(P[:,0]-P[:,1]+cx).astype(int); iy=np.floor((P[:,0]+P[:,1])/2-P[:,2]+cy).astype(int)
    dep=P.sum(1); o=np.argsort(dep,kind='stable'); D=np.full((H,W),-1e9); T=np.zeros((H,W),int)
    t=np.radians(deg); F=[]
    for v in(-8,8):
        for i in range(flame):
            bx=np.cos(t)*(-21-i)-np.sin(t)*v; by=np.sin(t)*(-21-i)+np.cos(t)*v; F.append((bx,by,alt+.6,i))
    fl=np.array(F) if F else np.zeros((0,4)); pal=[(235,250,255),(120,200,255),(50,130,240),(30,60,160)]
    for dx,dy in((0,0),(1,0),(0,1),(1,1)):
        x=ix[o]+dx;y=iy[o]+dy; k=(x>=0)&(x<W)&(y>=0)&(y<H); Z=np.full((H,W),-1e9);Q=np.zeros((H,W,3)); Z[y[k],x[k]]=dep[o][k]; Q[y[k],x[k]]=col[o][k]
        b=Z>D; D[b]=Z[b]; img[b]=Q[b]
    obj=D>-1e8
    ed=np.zeros((H,W),bool)
    for a_,k in((0,1),(0,-1),(1,1),(1,-1)): ed|=(~obj)&np.roll(obj,k,a_)
    img[ed]=(8,7,20)
    for bx,by,bz,i in fl[::-1]:
        px=int(cx+bx-by); py=int(cy+(bx+by)/2-bz); r=1 if i<flame*.6 else 0
        for a_ in range(-r,r+1):
            for b_ in range(-r,r+1):
                if 0<=px+a_<W and 0<=py+b_<H and D[py+b_,px+a_]<bx+by+bz: img[py+b_,px+a_]=pal[min(3,int(i*4/flame))]
    return obj
def grid(H,W,ox,oy,shade=None,cell=16,seed=1):
    yy,xx=np.mgrid[0:H,0:W]; img=np.zeros((H,W,3)); img[:]=(18,35,66)
    X=(xx-ox)/2+(yy-oy); Y=(yy-oy)-(xx-ox)/2; line=(np.floor(X)%cell<1)|(np.floor(Y)%cell<1); img[line]=(30,92,130)
    if shade is not None:
        img[shade]=(6,7,20); img[shade&line&((xx//2)%2==0)]=(26,36,78)
    return img
if __name__=='__main__':
    H,W=360,640; yy=np.mgrid[0:H,0:W][0]; sh=yy>=180
    img=grid(H,W,40,30,sh,cell=32); img[180]=(74,96,176)
    objs=[]
    for i in range(16):
        c,r=i%8,i//8
        for s in(0,1): objs.append(draw(img,40+c*80-1,52+r*90+s*180,i*22.5,alt=8,shade=bool(s)))
    Image.fromarray(img.clip(0,255).astype(np.uint8)).save('wren-sheet.png'); Image.fromarray(img.clip(0,255).astype(np.uint8)).resize((1280,720),0).save('wren-sheet-2x.png')
    # turning, crossing from light to shade
    fr=[]
    for i in range(32):
        a=grid(120,320,80,70,np.mgrid[0:120,0:320][1]>=160,cell=32); a[:,160]=(74,96,176)
        draw(a,72,66,(i%16)*22.5,alt=16,flame=11); draw(a,240,66,(i%16)*22.5,alt=16,shade=True,flame=11)
        fr.append(Image.fromarray(a.clip(0,255).astype(np.uint8)).resize((960,360),0).quantize(64,dither=0))
    fr[0].save('wren-turn.gif',save_all=True,append_images=fr[1:16],duration=140,loop=0)
    print('sprite w',[int(np.ptp(np.where(o)[1])+1) for o in objs[::2]],'h',[int(np.ptp(np.where(o)[0])+1) for o in objs[::2]],'colours',len(np.unique(img.reshape(-1,3).astype(int),axis=0)))
