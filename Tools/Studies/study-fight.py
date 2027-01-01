# The recommended way of fighting, as it was proposed before the one fight. Needs Sprites.dds in the same folder.
import math,random
from PIL import Image,ImageDraw
d=open('Sprites.dds','rb').read()
S=Image.frombytes('RGBA',(1536,1120),d[148:148+1536*1120*4])
W,H=640,360; im=Image.new('RGBA',(W,H),(5,5,14,255))
def cut(x,y,w,h): return S.crop((x,y,x+w,y+h))
def put(s,cx,cy): im.alpha_composite(s,(int(cx-s.width/2),int(cy-s.height/2))) if cx-s.width/2>=0 and cy-s.height/2>=0 else im.paste(s,(int(cx-s.width/2),int(cy-s.height/2)),s)
def text(t,x,y,c):
    for ch in t:
        if ch==' ': x+=6; continue
        g=cut((ord(ch)-32)*6,336,6,8); t2=Image.new('RGBA',g.size,c+(0,)); t2.putalpha(g.getchannel('A')); im.alpha_composite(t2,(x,y)); x+=6
random.seed(5); px=im.load()
for _ in range(330):
    b=random.choice((90,155,220)); px[random.randrange(W),random.randrange(H)]=(b,b,240,255)
put(cut(0,352,440,440),40,430)
C=(300,205)
def scr(x,y): return (C[0]+x-y,C[1]+(x+y)/2)
def poly(pts,fill,outline=None):
    o=Image.new('RGBA',(W,H),(0,0,0,0)); ImageDraw.Draw(o).polygon([scr(*p) for p in pts],fill=fill,outline=outline); im.alpha_composite(o)
def face(row0,h,flame): return cut((round(h/(2*math.pi)*16)%16)*96,row0+80*flame,96,80)
for i,(x,y) in enumerate(((-150,20),(130,-190),(60,190),(-60,-210))): put(cut((i%4)*96,240,96,96),*scr(x,y))
ram=(-120,-95); h=math.atan2(95,120)      # the Ram and the lane of its charge, straight through where the ship was
c,s=math.cos(h),math.sin(h); n=(-s,c)
L=300
poly([(ram[0]+n[0]*18,ram[1]+n[1]*18),(ram[0]+c*L+n[0]*18,ram[1]+s*L+n[1]*18),(ram[0]+c*L-n[0]*18,ram[1]+s*L-n[1]*18),(ram[0]-n[0]*18,ram[1]-n[1]*18)],(240,78,66,70),(240,78,66,255))
f=L*0.62
poly([(ram[0]+n[0]*18,ram[1]+n[1]*18),(ram[0]+c*f+n[0]*18,ram[1]+s*f+n[1]*18),(ram[0]+c*f-n[0]*18,ram[1]+s*f-n[1]*18),(ram[0]-n[0]*18,ram[1]-n[1]*18)],(240,78,66,90))
put(face(800,h,1),*scr(*ram))
ship=(48,-42); aim=(ram[0]-ship[0],ram[1]-ship[1]); a=math.atan2(aim[1],aim[0])
g=face(0,a,0); ghost=g.copy(); ghost.putalpha(g.getchannel('A').point(lambda v:v*70//255)); put(ghost,*scr(2,2))
gh=g.copy(); gh.putalpha(g.getchannel('A').point(lambda v:v*120//255)); put(gh,*scr(25,-20)); put(g,*scr(*ship))
dr=ImageDraw.Draw(im)
Y=(255,206,84,255)
for t in (.30,.42,.54,.66):
    x,y=scr(ship[0]+aim[0]*t,ship[1]+aim[1]*t); x2,y2=scr(ship[0]+aim[0]*(t+.035),ship[1]+aim[1]*(t+.035)); dr.line((x,y,x2,y2),fill=Y,width=2)
q=scr(ram[0]+4,ram[1]+2)                # the mouse, with heat around it
dr.arc((q[0]-15,q[1]-15,q[0]+15,q[1]+15),-90,270,fill=(60,66,96,255),width=2)
dr.arc((q[0]-15,q[1]-15,q[0]+15,q[1]+15),-90,130,fill=(255,112,48,255),width=2)
for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)): dr.line((q[0]+dx*4,q[1]+dy*4,q[0]+dx*8,q[1]+dy*8),fill=(232,236,248,255))
x,y=scr(*ship); dr.rectangle((x-20,y+32,x+20,y+34),fill=(34,38,60,255)); dr.rectangle((x-20,y+32,x+14,y+34),fill=(92,170,255,255)); dr.rectangle((x-20,y+36,x+20,y+38),fill=(34,38,60,255)); dr.rectangle((x-20,y+36,x+20,y+38),fill=(94,214,120,255))
o=Image.new('RGBA',(W,H),(0,0,0,0)); ImageDraw.Draw(o).rectangle((0,0,178,16),fill=(10,12,28,205)); ImageDraw.Draw(o).rectangle((420,300,628,322),fill=(10,12,28,205)); im.alpha_composite(o)
text('DESTROY THE RAIDERS  1/3',6,5,(255,206,84)); text('SURI: MISSED YOU! HIT ITS FLANK',430,307,(232,236,248))
im.convert('RGB').save('study-fight-controls.png')
