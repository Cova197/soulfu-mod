"""Creates the sprint and combo animations of the heroes: reads PLAYER.DDD & PLAYERSM.DDD, adds the new frames at the end.
Usage: python3 make.py <datadir>        (safe to run again, old generated frames are replaced)
A pose is the standing pose plus angles in degrees.  +Y is forward, Z is up, the right hand is on the -X side."""
import math,copy,sys
from ddd import DDD
SPRINT=64; C1R,C1L,T1R,T1L,C2R,C2L,C3R,C3L=65,66,67,68,69,70,71,72
FIRST=64; LAST=72
def mul(a,b): return [[sum(a[i][k]*b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
def app(m,v): return [sum(m[i][k]*v[k] for k in range(3)) for i in range(3)]
I=[[1,0,0],[0,1,0],[0,0,1]]
def rot(ax,ay,az):
    ax,ay,az=map(math.radians,(ax,ay,az)); c,s=math.cos,math.sin
    X=[[1,0,0],[0,c(ax),-s(ax)],[0,s(ax),c(ax)]]; Y=[[c(ay),0,s(ay)],[0,1,0],[-s(ay),0,c(ay)]]; Z=[[c(az),-s(az),0],[s(az),c(az),0],[0,0,1]]
    return mul(Z,mul(Y,X))
ARM={'R':dict(sh=4,el=6,wr=8,g=(53,55),pad=(0,2)),'L':dict(sh=5,el=7,wr=9,g=(54,56),pad=(1,3))}
LEG={'R':dict(hip=10,kn=12,an=14,toe=51,sk=(18,20)),'L':dict(hip=11,kn=13,an=15,toe=52,sk=(19,21))}
HEAD=[16,32,33,34,35,36]
TORSO=[27,28,17,0,1,2,3,4,5,57,58,46,47,48,31]+HEAD
for s in 'RL': TORSO+=[ARM[s]['el'],ARM[s]['wr'],*ARM[s]['g']]
CAPE1=[37,38,43,44,30]; CAPE2=[39,40,49,50,45,29]; CAPE3=[41,42]        # Upper, middle & lower robe / plait
TOP=[22,23,24,25]                                                       # Skirt, top corners
def pose(rest,A):
    """A: angles {'root':(x,y,z),'torso','head','armR','foreR','handR','thighR','shinR','footR',...,'cape':deg,'move':(x,y,z),'plant':'R'/'L'/None/'low'}"""
    P=[list(map(float,j)) for j in rest['j']]; R=[I for _ in P]
    def turn(js,piv,ang,f=1.0):
        if not any(ang): return
        m=rot(*[a*f for a in ang]); c=list(P[piv]) if isinstance(piv,int) else piv
        for j in js:
            d=app(m,[P[j][k]-c[k] for k in range(3)]); P[j]=[c[k]+d[k] for k in range(3)]; R[j]=mul(m,R[j])
    g=lambda n:A.get(n,(0,0,0))
    for s in 'RL':
        a=ARM[s]; turn(a['g'],a['wr'],g('hand'+s)); turn((a['wr'],*a['g']),a['el'],g('fore'+s)); turn((a['el'],a['wr'],*a['g']),a['sh'],g('arm'+s))
        turn((a['pad'][1],),a['pad'][0],g('arm'+s),.35)
        l=LEG[s]; turn((l['toe'],),l['an'],g('foot'+s)); turn((l['an'],l['toe']),l['kn'],g('shin'+s)); turn((l['kn'],l['an'],l['toe']),l['hip'],g('thigh'+s))
        turn(l['sk'],l['hip'],g('thigh'+s),.6)
    turn(HEAD,17,g('head')); turn((33,34,35,36),16,(A.get('hair',0),0,0),.5); turn((31,30,29),32,(A.get('hair',0),0,0),.6)
    cp=A.get('cape',0); turn(CAPE3,39,(cp,0,0),.5); turn(CAPE2+CAPE3,46,(cp,0,0),.5); turn(CAPE1+CAPE2+CAPE3,46,(cp,0,0),.5)
    t=g('torso'); turn(TORSO+CAPE1,26,t); turn(CAPE2,26,t,.7); turn(CAPE3,26,t,.4)
    turn(range(len(P)),26,g('root'))
    for s in 'RL':
        w=A.get('W'+s)
        if w: hold(P,R,rest,s,w)
    # Feet on the ground...
    mv=list(A.get('move',(0,0,0))); pl=A.get('plant','low'); feet=[14,51,15,52]; low=min(P[j][2] for j in feet); base=min(rest['j'][j][2] for j in feet)
    if pl in('R','L'):
        an=LEG[pl]['an']; q=[(P[LEG[pl]['toe']][k]) for k in range(3)]; o=rest['j'][LEG[pl]['toe']]
        mv[0]+=o[0]-q[0]; mv[1]+=o[1]-q[1]
    mv[2]+=base-low
    for p in P:
        for k in range(3): p[k]+=mv[k]
    return P,R
def sub(a,b): return [p-q for p,q in zip(a,b)]
def add(a,b,f=1): return [p+q*f for p,q in zip(a,b)]
def ln(a): return math.sqrt(sum(x*x for x in a))
def unit(a):
    l=ln(a) or 1; return [x/l for x in a]
def cross(a,b): return [a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
def dot(a,b): return sum(p*q for p,q in zip(a,b))
def align(a,b):
    """Smallest rotation from a to b"""
    a,b=unit(a),unit(b); v=cross(a,b); c=dot(a,b)
    if c<-.9999: return rot(180,0,0)
    k=1/(1+c); x,y,z=v
    return [[1-k*(y*y+z*z),k*x*y-z,k*x*z+y],[k*x*y+z,1-k*(x*x+z*z),k*y*z-x],[k*x*z-y,k*y*z+x,1-k*(x*x+y*y)]]
def direction(s,az,el):
    """az: 0 is forward, 90 is on the weapon's side.  el: 90 is up, more than 90 goes over the head"""
    az,el=math.radians(az),math.radians(el); x=math.sin(az)*math.cos(el); return [-x if s=='R' else x,math.cos(az)*math.cos(el),math.sin(el)]
def angles(s,v):
    v=unit(v); return math.degrees(math.atan2(-v[0] if s=='R' else v[0],v[1])),math.degrees(math.asin(max(-1,min(1,v[2]))))
GRIP=800
def middle(P): return [(P[4][k]+P[5][k])/2 for k in range(3)]
def rest_hold(rest,s):
    P=[list(map(float,j)) for j in rest['j']]; a=ARM[s]; v=sub(P[a['wr']],middle(P)); return (*angles(s,v),ln(v),*angles(s,sub(P[a['g'][1]],P[a['g'][0]])))
def hold(P,R,rest,s,w):
    """Puts the hand and the weapon in place: (hand az, hand el, distance from the chest, weapon az, weapon el)"""
    a=ARM[s]; J=[list(map(float,j)) for j in rest['j']]; sh=P[a['sh']]; D=direction(s,w[3],w[4])
    W=add(middle(P),direction(s,w[0],w[1]),w[2]); u=sub(W,sh); L1=ln(sub(J[a['el']],J[a['sh']])); L2=ln(sub(J[a['wr']],J[a['el']])); d=ln(u)
    d=max(abs(L1-L2)+150,d); mx=(L1+L2)*1.1
    if d>mx: u=[x*mx/d for x in u]; d=mx
    W=add(sh,u); f=max(1,d/(L1+L2)/.985); L1*=f; L2*=f
    q=unit(u); pole=[(-.7 if s=='R' else .7),-.45,-.6]; pole=unit(add(pole,q,-dot(pole,q)))
    c=(L1*L1+d*d-L2*L2)/(2*d); h=math.sqrt(max(0,L1*L1-c*c)); E=add(add(sh,q,c),pole,h)
    pads=a['pad']; r=align(sub(P[pads[1]],P[pads[0]]),add(sub(P[pads[1]],P[pads[0]]),sub(E,sh),.45)); P[pads[1]]=add(P[pads[0]],app(r,sub(P[pads[1]],P[pads[0]]))); R[pads[1]]=mul(r,R[pads[1]])
    R[a['el']]=align(sub(J[a['el']],J[a['sh']]),sub(E,sh)); R[a['wr']]=align(sub(J[a['wr']],J[a['el']]),sub(W,E))
    P[a['el']]=E; P[a['wr']]=W; g0,g1=a['g']; l=ln(sub(J[g1],J[g0])); P[g0]=add(W,D,-GRIP); P[g1]=add(P[g0],D,l); R[g1]=align(sub(J[g1],J[g0]),D)
DEPTH={}
def depth():
    order=[26,27,28,17,16,33,34,35,36,32,31,30,29,0,1,2,3,4,5,6,7,8,9,53,54,55,56,57,58,10,11,12,13,14,15,51,52,22,23,24,25,18,19,20,21,46,47,48,37,38,43,44,39,40,49,50,45,41,42]
    return {j:i for i,j in enumerate(order)}
DEPTH=depth()
SIDE={'R':'L','L':'R'}
def mirror(A):
    B={}
    for k,v in A.items():
        n=k[:-1]+SIDE[k[-1]] if k[-1] in 'RL' and k not in('L','R') else k
        if k=='plant': n,v='plant',SIDE.get(v,v)
        elif k=='move': v=(-v[0],v[1],v[2])
        elif k[0]=='W': pass
        elif isinstance(v,tuple): v=(v[0],-v[1],-v[2])
        B[n]=v
    return B
def lerp(a,b,t):
    o={}
    for k in set(a)|set(b):
        if k=='plant': o[k]=a.get(k,'low') if t<.5 else b.get(k,'low'); continue
        x=a.get(k); y=b.get(k); z=(0,0,0) if isinstance(x if x is not None else y,tuple) else 0
        x=z if x is None else x; y=z if y is None else y
        o[k]=tuple(p+(q-p)*t for p,q in zip(x,y)) if isinstance(x,tuple) else x+(y-x)*t
    return o
EASE={'lin':lambda t:t,'out':lambda t:1-(1-t)**2.2,'in':lambda t:t**2,'io':lambda t:t*t*(3-2*t)}
def keys(ks,n):
    """ks: [(frame, ease used to arrive here, pose)]"""
    out=[]
    for f in range(n):
        for (f0,_,a),(f1,e,b) in zip(ks,ks[1:]):
            if f0<=f<=f1: out.append(lerp(a,b,EASE[e]((f-f0)/(f1-f0)))); break
    return out
def tip_y(s,j): g0,g1=ARM[s]['g']; return j[g0][1]+2.6*(j[g1][1]-j[g0][1])
def same_reach(m,rest,poses,flags,side,act):
    """The new moves must not hit from farther (or nearer) than the original ones, or the game would be easier (or harder)"""
    old={C1R:15,C1L:14,C2R:15,C2L:14,T1R:13,T1L:12,C3R:11,C3L:10}[act]; goal=max(tip_y(side,f['j']) for f in m.frames if f['a']==old)
    n=len(poses); cut=max(i for i,f in enumerate(flags) if f&48); W='W'+side
    def make(f,push):
        out=[]
        for i,A in enumerate(poses):
            t=1 if i<=cut else (n-1-i)/(n-1-cut); A=dict(A); w=A[W]; A[W]=(w[0],w[1],w[2]*(1+(f-1)*t),*w[3:])
            v=A.get('move',(0,0,0)); A['move']=(v[0],v[1]+push*t,v[2]); out.append(pose(rest,A))
        return out,max(tip_y(side,P) for (P,_),fl in zip(out,flags) if fl&48)
    lo,hi=.76,1.05
    for _ in range(14):
        f=(lo+hi)/2; r=make(f,0)[1]
        if r>goal: hi=f
        else: lo=f
    push=goal-make(lo,0)[1]; made,r=make(lo,push); print('  move',act,'arm x%.2f'%lo,'body',int(push),'reach',int(r),'goal',int(goal)); return made
from moves import MOVES
def build(m):
    rest=m.frames[1]; m.frames=[f for f in m.frames if not FIRST<=f['a']<=LAST]
    bones=m.base[0]['b']
    for act,(poses,flags,mv) in MOVES(SPRINT,(C1R,C1L,T1R,T1L,C2R,C2L,C3R,C3L),keys,mirror,rest_hold(rest,'R'),rest_hold(rest,'L')).items():
        side='R' if poses[0].get('WR') else 'L' if poses[0].get('WL') else None
        made=same_reach(m,rest,poses,flags,side,act) if side else [pose(rest,A) for A in poses]; flat=[None]*len(made)
        if side:
            # The flat of the blade: across the weapon and its path, so it cuts with the edge and the trail follows
            g0,g1=ARM[side]['g']; tip=[add(P[g0],sub(P[g1],P[g0]),3) for P,_ in made]; D=[unit(sub(P[g1],P[g0])) for P,_ in made]
            rn=[unit(app(R[g1],rest['n'][[b[1:] for b in bones].index((g0,g1))])) for _,R in made]; cut=[i for i,fl in enumerate(flags) if fl&48]
            stab=act in(T1R,T1L)
            last=None if stab else next(cross(D[i],sub(tip[i+1],tip[i])) for i in cut if ln(sub(tip[i+1],tip[i]))>250)     # Slow start: same as the first fast frame
            for i in range(len(made)):
                if stab: n=rn[i]
                elif i in cut and i+1<len(made) and ln(sub(tip[i+1],tip[i]))>250: n=last=cross(D[i],sub(tip[i+1],tip[i]))
                else:
                    if i<=cut[-1] : n=last
                    t=max(0,min(1,(i-cut[-1])/(len(made)-1-cut[-1]))); n=add([x*(1-t) for x in unit(last)],rn[i],t) if last else rn[i]
                n=unit(n); n=unit(add(n,D[i],-dot(n,D[i]))); flat[i]=(g0,g1,n)
        for (P,R),fl,fx in zip(made,flags,flat):
            f=copy.deepcopy(rest); f['a']=act; f['fl']=fl; f['mv']=[0,mv]; f['j']=P
            f['n']=[app(R[max(a,b,key=DEPTH.get)],n) for (_,a,b),n in zip(bones,rest['n'])]
            if fx: f['n'][[b[1:] for b in bones].index(fx[:2])]=[x*32700 for x in fx[2]]
            m.frames.append(f)
if __name__=='__main__':
    for n in('PLAYER','PLAYERSM'):
        p=sys.argv[1]+'/'+n+'.DDD'; m=DDD(p); build(m); m.save(sys.argv[2]+'/'+n+'.DDD' if len(sys.argv)>2 else p); print(n,len(m.frames),'frames')
