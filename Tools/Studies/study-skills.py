# Skills study: how practice shows in flight, and the skills screen at home.
# Needs study-interface-room.py and what that needs, and fight-lurker-test.png, in the same folder.
src=open('study-interface-room.py').read()
exec(src[:src.index("V={'640'")])
BG=(50,62,100); G5['%']=[17,8,4,2,17]
shot=np.array(Image.open('fight-lurker-test.png').convert('RGB').resize((640,360),0))
def large(s,x,y,m,c):
    f=s.f; s.f=F7; s.t(x,y,m,c); w=s.tw(m); s.f=f; return w
def flight_():
    s=S(640,360,F5)
    s.pan(4,4,118,24,a=.72); s.t(10,7,'Destroy the Raiders 2/3',YE); s.t(10,15,'Unseen',CY)
    m='Level 4. The crew can learn more now.'; s.f=F7; w=s.tw(m); s.pan(320-w//2-6,6,320+w//2+6,24,(120,104,50),a=.8); s.t(320-w//2,11,m,YE); s.f=F5
    s.pan(4,288,150,336,a=.8); y=293
    for m,c in (('The Lurker is destroyed.',WH),('Lance is better now: 19',CY),('Jam is better now: 17',CY),('Experience: 120, a hard fight',YE)): s.t(10,y,m,c); y+=10
    s.t(10,344,'Level 4',YE); s.bar(42,345,70,4,.08,YE)
    s.pan(514,4,636,58,(120,50,60)); s.t(520,8,'Ram',RD); s.t(630,8,'level 7',YE,right=True)
    s.bar(520,18,110,3,1,RD); s.t(520,26,'Has not seen you',CY); s.t(520,36,'Bad odds',OR); s.t(630,36,'3 above you',GY,right=True); s.t(520,46,'Half as much experience again',GY)
    return s
ROWS=[('Cannon','Renn',20,.4),('Lance','Renn',19,.1),('Burner','Renn',17,.7),('Vent','Ines',14,.3),('Shields','Ines',20,.5),('Jam','Suri',17,.05),('Scanner','Suri',11,.6),('Salvage','Marrow',6,.8)]
def screen():
    s=S(640,360,F5); s.r(0,0,640,360,(12,14,30)); t=s.t
    for i in range(0,640,16): s.r(i,0,i+1,360,(17,20,42))
    for i in range(0,360,16): s.r(0,i,640,i+1,(17,20,42))
    s.r(0,0,640,20,(20,24,50)); w=large(s,8,6,'Commander, level 4',YE); s.bar(8+w+14,9,120,5,.08,YE); t(8+w+140,8,'140 of 1740 to level 5',GY); t(632,7,'K or Esc: back',GY,right=True)
    s.pan(8,28,330,330); t(16,34,'Skill',DM); t(100,34,'Limit at level 4: 25',DM); t(322,34,'Better at it',DM,right=True)
    for i,(n,who,v,p) in enumerate(ROWS):
        y=48+i*34; on=n=='Lance'
        if on: s.r(10,y-4,328,y+27,(40,52,96))
        large(s,16,y,n,WH if on else GY); t(16,y+13,who,GR if on else DM)
        s.bar(100,y+2,150,6,v/25,CY); t(256,y+2,f'{v} of 25',WH if on else GY); t(322,y+2,f'+{v}%',GR,right=True)
        s.bar(100,y+14,150,2,p,YE); t(256,y+12,'practice',DM)
    s.pan(338,28,632,330,(120,104,50)); large(s,348,36,'Lance',YE); t(622,37,'Renn, gunner',GR,right=True)
    t(348,56,'Damage with three aim points',GY); t(622,56,'109, was 92',WH,right=True)
    t(348,68,'Next point',GY); t(622,68,'9 of 88 practice',WH,right=True)
    t(348,80,'Counts as practice',GY); t(622,80,'Fired with all three aim points',WH,right=True)
    s.r(348,94,622,95,BG); t(348,102,'Opens later',YE)
    for i,(l,n,d) in enumerate([('Level 4','Silence','Another way to jam'),('Level 6','Long barrel','Another way to use the cannon'),('Level 8','Slow burn','Another way to burn'),('Level 10','Second shot','The cannon now and then fires twice')]):
        y=116+i*22; c=GR if i==0 else GY; t(348,y,l,c); t(394,y,n,WH if i==0 else GY); t(394,y+9,d,DM)
        if i==0: t(622,y,'open now',GR,right=True)
    face(s,348,268,48,((86,52,30),(140,92,48)),((92,52,48),(140,76,62))); large(s,406,268,'Renn',CY)
    for i,l in enumerate(["Wait for the third mark, Commander.","You learn nothing from a hurry."]): large(s,406,282+i*12,l,WH)
    s.r(0,338,640,360,(20,24,50)); t(8,346,'Up and down: skill',GY); t(632,346,'Every level raises the limit of all skills by 5',GY,right=True); return s
u=U(fly); arrow(u,633,190,'r',YE); b=np.clip(u.p,0,255).astype(np.uint8); b[320:360,240:400]=shot[320:360,240:400]
for n,bg,fn in (('flight',b,flight_),('screen',b,screen)):
    s=fn(); im=Image.fromarray(bg).convert('RGBA'); im.alpha_composite(Image.fromarray(s.img())); im=im.convert('RGB')
    im.resize((1280,720),0).save(f'study-skills-{n}.png'); print(n,'covers %.1f%%'%(100*(s.a>0).mean()))
