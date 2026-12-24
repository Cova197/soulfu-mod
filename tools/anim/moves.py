import math
def MOVES(SPRINT,C,keys,mirror,restR,restL):
    M={}
    # --- Sprint: leaning forward, long strides, knees high, arms pumping, both feet off the ground between steps
    n=20; P=[]
    for i in range(n):
        a=2*math.pi*i/n; A={}
        for s,o in(('R',0),('L',math.pi)):
            p=a+o; sw=math.sin(p); c=math.cos(p)                 # sw=1: leg fully in front
            knee=18+ (62*max(0,c)**1.2) + 22*max(0,-sw)          # Folded while the leg comes forward
            A['thigh'+s]=(14+46*sw,0,0); A['shin'+s]=(-knee,0,0); A['foot'+s]=(-10-22*max(0,-sw)+14*max(0,sw),0,0)
        for s,o in(('R',math.pi),('L',0)):
            sw=math.sin(a+o); sg=1 if s=='R' else -1
            A['arm'+s]=(4+38*sw,sg*8,0); A['fore'+s]=(62+16*sw,0,sg*-12); A['hand'+s]=(-30,0,0)
        tw=9*math.sin(a)
        A['torso']=(-24+2*math.cos(2*a),0,tw); A['root']=(0,0,-tw*.6); A['head']=(17,0,-tw*.5)
        A['cape']=-34-7*math.sin(2*a); A['hair']=-26-8*math.sin(2*a+.6)
        A['move']=(0,0,190*max(0,math.sin(2*a+.5))); P.append(A)
    M[SPRINT]=(P,[128]*n,51)
    C1R,C1L,T1R,T1L,C2R,C2L,C3R,C3L=C
    # W is the weapon: (hand side angle, hand height angle, distance from the chest, blade side angle, blade height angle)
    def add(r,l,ks,n,trail):
        fl=lambda t:[128+(t if trail[0]<=i<=trail[1] else 0)+(8 if i==trail[0] else 0) for i in range(n)]
        M[r]=(keys(ks+[(n-1,'io',dict(WR=restR))],n),fl(32),0)
        M[l]=([mirror(p) for p in keys(ks+[(n-1,'io',dict(WR=restL))],n)],fl(16),0)
    lunge=dict(thighR=(-28,0,0),shinR=(-14,0,0),footR=(24,0,0),thighL=(46,0,0),shinL=(-50,0,0),footL=(4,0,0),plant='L')
    deep =dict(thighR=(-40,0,0),shinR=(-10,0,0),footR=(30,0,0),thighL=(60,0,0),shinL=(-66,0,0),footL=(6,0,0),plant='L')
    back =dict(thighR=(-10,0,0),shinR=(-34,0,0),footR=(26,0,0),thighL=(28,0,0),shinL=(-28,0,0),footL=(0,0,0),plant='L')
    # --- 1: wide cut, from high on the weapon side to low on the other side, the whole body turns
    add(C1R,C1L,[
        (0,'lin',dict(back, root=(0,0,14), torso=(6,0,42),  head=(0,0,-44),WR=(75,42,2300,125,62), armL=(44,10,0), foreL=(46,0,0),cape=8)),
        (6,'in', dict(lunge,root=(0,0,-2), torso=(-18,0,-4),head=(8,0,4),  WR=(8,-2,2900,22,8),    armL=(-10,20,0),foreL=(46,0,0),cape=-8)),
        (10,'out',dict(lunge,root=(0,0,-14),torso=(-26,0,-40),head=(14,0,40),WR=(-42,-34,2350,-88,-12),armL=(-50,24,0),foreL=(30,0,0),cape=-26)),
        (14,'io',dict(lunge,root=(0,0,-14),torso=(-26,0,-42),head=(14,0,42),WR=(-46,-36,2300,-94,-14),armL=(-52,24,0),foreL=(30,0,0),cape=-30))],26,(0,10))
    # --- 1 for daggers & short swords: long lunge, straight ahead
    add(T1R,T1L,[
        (0,'lin',dict(back,root=(0,0,14),torso=(6,0,34),head=(0,0,-38),WR=(115,-48,1500,4,4),armL=(56,6,0),foreL=(20,0,0),cape=8)),
        (7,'io',dict(deep,root=(0,0,-10),torso=(-30,0,-30),head=(22,0,34),WR=(4,-6,3000,-2,-4),armL=(-58,20,0),foreL=(16,0,0),cape=-24)),
        (10,'out',dict(deep,root=(0,0,-10),torso=(-31,0,-31),head=(22,0,35),WR=(3,-7,3000,-2,-4),armL=(-60,20,0),foreL=(16,0,0),cape=-32))],20,(0,8))
    # --- 2: backhand on the way back, from low on the other side to high on the weapon side
    add(C2R,C2L,[
        (0,'lin',dict(lunge,root=(0,0,-14),torso=(-26,0,-44),head=(14,0,42),WR=(-52,-36,2200,-108,-18),armL=(-50,24,0),foreL=(34,0,0),cape=-28)),
        (6,'in', dict(lunge,root=(0,0,0), torso=(-18,0,2),head=(8,0,0),   WR=(4,-20,2900,-6,-14),  armL=(-10,16,0),foreL=(54,0,0),cape=-10)),
        (10,'out',dict(back,root=(0,0,14),torso=(2,0,42),head=(0,0,-38),  WR=(64,16,2650,92,34),   armL=(50,8,0),  foreL=(56,0,0),cape=12)),
        (13,'io',dict(back,root=(0,0,15),torso=(3,0,45),head=(0,0,-41),   WR=(68,20,2600,100,40),  armL=(54,8,0),  foreL=(56,0,0),cape=16))],24,(0,10))
    # --- 3: leap with the weapon above the head, crashing down on the front foot
    air=dict(thighR=(-24,0,0),shinR=(-66,0,0),footR=(-14,0,0),thighL=(64,0,0),shinL=(-82,0,0),footL=(4,0,0),plant='low')
    land=dict(thighR=(-36,0,0),shinR=(-46,0,0),footR=(40,0,0),thighL=(78,0,0),shinL=(-96,0,0),footL=(18,0,0),plant='low')
    add(C3R,C3L,[
        (0,'lin',dict(air,root=(0,0,6),torso=(16,0,18),head=(-10,0,-18),WR=(14,74,2300,10,150),armL=(146,-6,0),foreL=(48,0,0),cape=22,hair=16,move=(0,0,800))),
        (3,'out',dict(air,root=(0,0,4),torso=(10,0,12),head=(-6,0,-12),WR=(12,66,2400,8,132),armL=(130,-4,0),foreL=(40,0,0),cape=26,hair=22,move=(0,0,1000))),
        (8,'in', dict(land,root=(0,0,-4),torso=(-44,0,-14),head=(32,0,12),WR=(2,-20,2900,0,-2),armL=(-20,26,0),foreL=(50,0,0),cape=30,hair=26)),
        (10,'out',dict(land,root=(0,0,-5),torso=(-50,0,-18),head=(38,0,16),WR=(0,-30,2900,0,-14),armL=(-44,30,0),foreL=(40,0,0),cape=-6)),
        (20,'io',dict(land,root=(0,0,-5),torso=(-46,0,-16),head=(34,0,14),WR=(0,-30,2850,0,-12),armL=(-36,28,0),foreL=(40,0,0),cape=-26,hair=-10))],32,(0,10))
    return M
