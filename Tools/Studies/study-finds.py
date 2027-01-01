# Finds study: the hangar screen with storage and three places, and the hold in flight.
# Needs study-interface-room.py and what that needs, fight-lurker-test.png (repository) and Wren.png, Finds.png (Art/Preview) in the same folder.
src=open('study-interface-room.py').read()
exec(src[:src.index("V={'640'")])
BG=(50,62,100)
W=Image.open('Wren.png').convert('RGBA')
def sprite(b,x,y,box,k=1,im=W):
    q=im.crop(box); q=q.resize((q.width*k,q.height*k),0); b.alpha_composite(q,(x,y))
def large(s,x,y,m,c):
    f=s.f; s.f=F7; s.t(x,y,m,c); w=s.tw(m); s.f=f; return w
PL=[('Nose',[('Short cannon',2),('Focused scanner',1),('Prow plate',0)]),
    ('Spine',[('Heat radiator',2),('Deep shield',1),('Heat store',0)]),
    ('Stern',[('Nothing yet',3),('Afterburner',0),('Decoy',0),('Side racks',0)])]
def screen():
    s=S(640,360,F5); s.r(0,0,640,360,(12,14,30)); t=s.t
    for i in range(0,640,16): s.r(i,0,i+1,360,(17,20,42))
    for i in range(0,360,16): s.r(0,i,640,i+1,(17,20,42))
    s.r(0,0,640,20,(20,24,50)); large(s,8,6,'Hangar',YE); t(74,8,'Wren, level 5',GY); t(632,7,'Esc: back',GY,right=True)
    s.pan(8,28,212,330); y=36
    for name,items in PL:
        large(s,16,y,name,YE); y+=15
        for n,st in items:
            if n=='Nothing yet': continue
            if n=='Deep shield': s.r(10,y-3,210,y+9,(40,52,96))
            c={2:GR,1:WH,0:DM}[st]; t(24,y,n if st else 'Not found yet',c)
            t(204,y,{2:'on the ship',1:'in storage',0:''}[st],GR if st==2 else GY,right=True); y+=14
        y+=14
    t(16,y+4,'In storage nothing can be lost.',GY)
    s.pan(220,28,424,330)
    for k,(a,b_) in enumerate((('Nose','Short cannon'),('Spine','Heat radiator'),('Stern','Empty'))):
        x=232+k*66; t(x,38,a,YE); t(x,48,b_,DM if b_=='Empty' else WH)
    t(232,262,'Hull',GY); s.bar(280,263,100,4,1,GR); t(416,262,'120',WH,right=True)
    t(232,276,'Shield',GY); s.bar(280,277,100,4,.5,CY); t(416,276,'40',WH,right=True)
    t(232,290,'With Deep shield',GY); t(416,290,'80',GR,right=True)
    t(232,304,'Hold',GY); t(416,304,'empty, 4 places',WH,right=True)
    s.pan(432,28,632,330,(120,104,50)); large(s,440,36,'Deep shield',YE); t(624,37,'Spine',GR,right=True)
    t(440,58,'Gives',GR); t(440,68,'The shield holds twice as much',WH)
    t(440,86,'Costs',OR); t(440,96,'It no longer fills by itself.',WH); t(440,106,'Only Vent (4) fills it',WH)
    s.r(440,122,624,123,BG); t(440,130,'Good for',GY); t(440,140,'Whoever vents on time',WH)
    t(440,156,'Bad for',GY); t(440,166,'Whoever only lets the cannon fire',WH)
    s.r(440,182,624,183,BG); t(440,190,'Takes the place of',GY); t(624,190,'Heat radiator',WH,right=True)
    face(s,440,272,48,*INES); large(s,496,272,'Ines',GR)
    for i,l in enumerate(["Your choice. But do","press 4, Commander."]): large(s,496,286+i*12,l,WH)
    s.r(0,338,640,360,(20,24,50)); t(8,346,'Up and down: find',GY); t(632,346,'Enter: put it on the ship. You can change it here as often as you like',GY,right=True); return s
def flight_():
    s=S(640,360,F5); s.r(4,4,150,30,(10,12,28),1); s.pan(4,4,118,24,a=1); s.t(10,7,'Bring it home',YE); s.t(10,15,'They see you',RD)
    s.pan(4,276,140,336,a=.95); s.t(10,281,'Hold, 3 of 4',YE)
    for i,(n,c) in enumerate((('Prow plate',WH),('Afterburner',WH),('Heat store',WH),('room for one more',DM))): s.t(18,292+i*10,n,c); s.fr(10,292+i*10,15,297+i*10,GY if i<3 else DM)
    s.t(10,344,'Shield',CY)
    for i in range(4): s.r(44+i*18,345,60+i*18,350,CY if i==0 else (60,40,48))
    s.t(120,344,'three parts carry the finds',GY); return s
bg=Image.new('RGBA',(640,360),(0,0,0,255)); fl=Image.open('fight-lurker-test.png').convert('RGBA').resize((640,360),0)
for n,b,fn in (('screen',bg,screen),('flight',fl,flight_)):
    im=b.copy(); im.alpha_composite(Image.fromarray(fn().img()))
    if n=='screen': sprite(im,228,100,(466,485,560,545),2)
    im.convert('RGB').resize((1280,720),0).save(f'study-finds-{n}.png')
