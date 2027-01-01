# Items study: the stores at the station, the locker in flight, and a transfer between two ships.
# Needs study-finds.py and what that needs, in the same folder.
src=open('study-finds.py').read()
exec(src[:src.index("PL=[")])
LINE=(40,52,96)
def room(title,sub,right):
    s=S(640,360,F5); s.r(0,0,640,360,(12,14,30))
    for i in range(0,640,16): s.r(i,0,i+1,360,(17,20,42))
    for i in range(0,360,16): s.r(0,i,640,i+1,(17,20,42))
    s.r(0,0,640,20,(20,24,50)); w=large(s,8,6,title,YE); s.t(18+w,8,sub,GY); s.t(632,8,right,GY,right=True); s.r(0,338,640,360,(20,24,50)); return s
RACKS=[('Field crate','half the mass',[('Coil',6),('Lens',3),None,None]),('Crate','',[('Cells',4),('Servo',2),None,None]),('Ore bin','metal and ice',[('Metal',9),None,None,None,None,None]),('Bare rack','one stack',[None])]
STORE=[('Materials',[('Metal',31,20,4),('Ice',5,0,3),('Cells',12,10,1)]),('Parts',[('Coil',9,10,1),('Lens',4,10,1),('Servo',13,5,2)]),('Made here',[('Beacon',2,None,1),('Probe',1,None,1)]),('Containers',[('Crate',1,None,None),('Ore bin',1,None,None)])]
def stores():
    s=room('Stores','Everything from the locker is in storage','Esc: the station   W: back into the ship'); t=s.t
    s.pan(8,28,188,330); large(s,16,36,'Racks',YE); t(180,37,'for the next trip',GY,right=True); y=54
    for n,d,pl in RACKS:
        t(16,y,n,WH if n!='Bare rack' else DM); t(180,y,d,GY,right=True); y+=11
        for k in range(len(pl)): s.fr(16+k*13,y,26+k*13,y+9,GY); 
        y+=22
    t(16,y+4,'Packed: 2 beacons, 1 probe',GY); t(16,y+18,'Mass',GY); s.bar(48,y+19,90,4,.03,CY); t(180,y+18,'3 of 100',WH,right=True)
    s.pan(196,28,436,330); large(s,204,36,'Storage',YE)
    for x,m in((340,'have'),(384,'keep'),(428,'spare')): t(x,38,m,GY,right=True)
    y=54
    for g,items in STORE:
        t(204,y,g,YE); y+=12
        for n,a,k,m in items:
            sel=n=='Servo'
            if sel: s.r(198,y-3,434,y+9,LINE)
            t(212,y,n,WH); t(340,y,str(a),WH,right=True)
            if k is not None: t(384,y,str(k),GY,right=True); sp=a-k; t(428,y,str(max(sp,0)) if sp>0 else '-',GR if sp>0 else DM,right=True)
            y+=12
        y+=8
    t(204,316,'Left and right: how many to keep',GY)
    s.pan(444,28,632,330,(120,104,50)); large(s,452,36,'Servo',YE); t(624,37,'mass 2',GY,right=True); y=56
    y=s.para(452,y,'Turns the heavy plates of a Ram. Still warm when you get it.',WH,172)+6
    t(452,y,'Comes from',GY); t(624,y,'Rams',WH,right=True); y+=16
    t(452,y,'Used for',GR); y+=11
    for a,b in(('Ore bin','1'),('The door of the radio room','2'),('Supplies for the front','any')): t(460,y,a,WH); t(624,y,b,GY,right=True); y+=11
    y+=8; t(452,y,'Farshield pays',GR); t(624,y,'6 credits each',WH,right=True); y+=11; t(452,y,'This supply ship can still pay 180',GY)
    face(s,452,272,48,((60,60,70),(120,122,134)),((44,54,84),(66,80,118))); large(s,508,272,'Captain Vos',GR)
    for i,l in enumerate(('Eight I can use.','The rest is yours.')): large(s,508,286+i*12,l,WH)
    t(8,346,'Credits  212',YE); t(632,346,'S: sell everything spare, for 104 credits',WH,right=True); return s
def locker():
    s=S(640,360,F5); t=s.t
    s.pan(456,84,636,262,(120,104,50),.93); large(s,464,91,'Locker',YE); t(628,92,'I: close',GY,right=True); y=108
    for n,a,m in(('Metal',9,36),('Cells',4,4),('Servo',2,4),('Coil',6,3),('Lens',3,1.5),('Probe',1,1)):
        if n=='Metal': s.r(458,y-3,634,y+9,LINE)
        t(464,y,n,WH); t(560,y,str(a),WH,right=True); t(628,y,f'{m:g}',GY,right=True); y+=12
    t(464,y+4,'9 places free',DM); y+=22
    t(464,y,'Mass',GY); s.bar(500,y+1,80,4,.5,CY); t(628,y,'49.5 of 100',WH,right=True); y+=12
    t(464,y,'Top speed',GY); t(628,y,'140 of 170',OR,right=True); y+=18
    s.r(464,y,628,y+1,BG); y+=6; t(464,y,'X: put this stack overboard',GY)
    s.pan(4,318,100,336,a=.8); t(10,324,'Hold, 0 of 4',GY); return s
def transfer():
    s=room('Transfer','with Okafor, level 7, 40 units away','Esc: stop. Nothing has changed hands'); t=s.t
    def side(x0,x1,name,col,items,ok):
        s.pan(x0,28,x1,250); large(s,x0+8,36,name,col); t(x1-8,37,'gives',GY,right=True); y=58
        for n,a,st in items:
            if st[:3]=='was': s.r(x0+2,y-4,x1-2,y+10,(74,44,30))
            t(x0+12,y,n,WH); t(x1-70,y,str(a),WH,right=True); t(x1-10,y,st,OR if st[:3]=='was' else GY,right=True); y+=16
        s.fr(x0+8,228,x0+16,236,GR if ok else DM)
        if ok: s.r(x0+10,230,x0+14,234,GR)
        t(x0+22,229,'Agrees' if ok else 'Has not agreed yet',GR if ok else GY)
    side(8,316,'You',GR,[('Coil',6,''),('Beacon',1,''),('Prow plate',1,'find')],False)
    side(324,632,'Okafor',(130,180,250),[('Lens',4,'was 5'),('Field crate',1,''),('Credits',40,'')],False)
    s.pan(8,258,632,330,(120,104,50)); large(s,16,266,'Okafor changed the offer. Look again.',OR)
    t(16,284,'Both marks are off again after every change. When both are on, everything changes hands at once.',WH)
    t(16,298,'After this: locker 12 of 15 places, mass 44 of 100, hold 0 of 4',GY); t(16,312,'A find can be given until it was on a ship.',GY)
    t(8,346,'Click or Enter: add from your locker',GY); t(632,346,'Y: agree, in 2 seconds',WH,right=True); return s
fl=Image.open('fight-lurker-test.png').convert('RGBA').resize((640,360),0)
for n,b,fn in(('stores',None,stores),('locker',fl,locker),('transfer',None,transfer)):
    im=(b or Image.new('RGBA',(640,360),(0,0,0,255))).copy(); s=fn(); im.alpha_composite(Image.fromarray(s.img()))
    print(n,'covers %.1f%%'%(100*(s.a>0).mean())); im.convert('RGB').resize((1280,720),0).save(f'study-items-{n}.png')
