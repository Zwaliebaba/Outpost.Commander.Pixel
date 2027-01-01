# EverQuest study: the same moment with every window of the description, with the proposed interface, and a talk with words.
# Needs study-interface-room.py and what that needs, in the same folder.
src=open('study-interface-room.py').read()
exec(src[:src.index("V={'640'")])
BG=(50,62,100)
def base(n):
    u=U(fly); n=='words' or foe(u,500,96,36,24); friend(u,470,326); arrow(u,633,190,'r',YE); return np.clip(u.p,0,255).astype(np.uint8)
def pips(s,x,y,n):
    for i in range(5):
        (s.r if i<n else s.fr)(x+i*7,y,x+i*7+5,y+5,WH if i<n else DM)
def every():
    s=S(640,360,F5); t=s.t
    s.pan(4,4,120,54); t(10,8,'Wren, "Second Chance"',GR)
    for i,(n,v,c) in enumerate([('Shield',.45,CY),('Hull',.85,GR),('Heat',.62,OR)]): t(10,19+i*11,n,GY); s.bar(40,19+i*11,74,5,v,c)
    s.pan(4,58,120,100); t(10,62,'Group',YE)
    for i,(n,a,b) in enumerate([('F2 Marlowe',.9,.7),('F3 Okafor',.3,.55)]): t(10,73+i*12,n,GR); s.bar(64,74+i*12,50,2,a,CY); s.bar(64,78+i*12,50,2,b,GR)
    s.pan(4,104,120,178); t(10,108,'Fitted',YE)
    for i,(a,b) in enumerate([('Nose','Focused scanner'),('Flank','Cannon'),('Spine','Heat radiator'),('Belly','Shield'),('Stern','Decoy launcher')]): t(10,120+i*11,a,GY); t(38,120+i*11,b,WH)
    s.pan(500,4,636,68,(120,50,60)); t(506,8,'Ram',RD); t(630,8,'310 away',GY,right=True)
    for i,(n,v,c) in enumerate([('Hull',.8,RD),('Heat',.5,OR)]): t(506,20+i*10,n,GY); s.bar(534,20+i*10,96,5,v,c)
    t(506,42,'Armored in front',GY); t(506,54,'Even fight',WH); pips(s,560,54,3)
    s.pan(4,274,214,356); L=[('Your cannon hits the Ram for 12.',WH),('The Ram turns towards Marlowe.',YE),('Your cannon glances off its armor: 3.',GY),('Marlowe is hit for 45.',RD),('Your lance hits the Ram for 46.',WH),('The Ram is open.',YE),('Your cannon hits the Ram for 19.',WH),('The Ram calls. Nobody hears it.',GY)]
    for i,(a,c) in enumerate(L): t(10,279+i*9,a,c)
    for i,(a,cd) in enumerate([('Lance',0),('Jam','4s'),('Flare',0),('Vent','12s'),('Decoy',0),('Missile','3s')]):
        x=222+i*47; s.pan(x,330,x+45,356); t(x+4,334,str(i+1),YE); t(x+11,334,a,DM if cd else WH)
        if cd: t(x+4,345,cd,OR)
    s.pan(222,310,316,326,(120,104,50)); t(228,315,'Guns by themselves: on',YE)
    scanner(s,588,331,44,22); return s
def proposed():
    s=S(640,360,F5); t=s.t
    s.pan(4,4,118,24,a=.72); t(10,7,'Bring the freighter home',YE); t(10,15,'Unseen',CY)
    s.r(280,214,320,216,CY); s.r(280,218,314,220,GR)
    s.pan(514,4,636,58,(120,50,60)); t(520,8,'Ram',RD); t(630,8,'warm, under power',GY,right=True)
    s.bar(520,18,110,3,.8,RD); t(520,26,'Has not seen you',CY); t(520,36,'Even fight',WH); pips(s,572,36,3)
    t(520,46,'One more would hear it',OR)
    f=s.f; s.f=F7; m='Renn: Its nose is armor. Get beside it.'; w=s.tw(m); s.pan(320-w//2-6,340,320+w//2+6,356,a=.8); s.t(320-w//2,344,m,WH); s.f=f
    t(10,331,'You looked at the freighter.',DM); t(10,340,'You looked at the Ram.',DM); t(10,349,'Suri: something cold behind the big rock.',GY)
    return s
def words():
    s=S(640,360,F7); x,y=60,214
    s.pan(x,y,580,354,a=.92); face(s,x+8,y+8,64,((90,90,100),(150,150,160)),((56,60,52),(88,92,78)))
    X=x+82; s.t(X,y+8,'Marrow',GR); s.t(X+44,y+8,'quartermaster',DM)
    rows=[["Commander. I keep the stores, I don't keep the past."],["If it is about the ",("supply ship",YE),", it comes when it comes."],["If it is about the ",("locks",YE),", ask Ines. I never touched them."]]
    for i,r in enumerate(rows):
        q=X
        for p in r:
            m,c=p if isinstance(p,tuple) else (p,WH); s.t(q,y+22+i*12,m,c)
            if c==YE: s.r(q,y+31+i*12,q+s.tw(m),y+32+i*12,YE)
            q+=s.tw(m)+(3 if m.endswith(' ') else 1)
    s.r(X,y+66,572,y+67,BG); s.t(X,y+72,'Ask about',GY)
    W_=['burn marks','the locks','supply ship','courier','access card','Halden','the Belt','old beacon']
    q=X;Y=y+86
    for i,w in enumerate(W_):
        n=s.tw(w)+12
        if q+n>572: q=X;Y+=17
        on=w=='Halden'; s.r(q,Y,q+n,Y+13,(40,52,96) if on else (20,24,50)); s.fr(q,Y,q+n,Y+13,YE if on else BG); s.t(q+6,Y+3,w,WH if on else GY); q+=n+5
    s.f=F5; s.t(X,y+126,'H or Esc: leave',DM); s.t(572,y+126,'Learned today: burn marks, the locks',DM,right=True); return s
for n,fn in(('everything',every),('proposed',proposed),('words',words)):
    s=fn(); im=Image.fromarray(base(n)).convert('RGBA'); im.alpha_composite(Image.fromarray(s.img())); im=im.convert('RGB')
    im.resize((1280,720),0).save(f'study-everquest-{n}.png'); print(n,'covers %.1f%%'%(100*(s.a>0).mean()))
