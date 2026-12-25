#!/usr/bin/env python3
"""Actions au hasard sur les fausses manettes de manettes.sh :  singe.py <manettes> <secondes> <graine>"""
import random,time,os,sys
n=int(sys.argv[1]);T=float(sys.argv[2]);random.seed(int(sys.argv[3]))
B=[1,1,1,2,2,2,4,8,8,128,512,1024,2048,4096,8192,16384]
end=time.time()+T;state=[None]*n
while time.time()<end:
    for i in range(n):
        if random.random()<.5: continue
        lx,ly=(random.choice([-30000,0,30000]) for _ in 'ab') if random.random()<.8 else (0,0)
        rx,ry=(random.randint(-32000,32000) for _ in 'ab') if random.random()<.4 else (0,0)
        b=random.choice(B)|(random.choice(B) if random.random()<.3 else 0) if random.random()<.75 else 0
        f='/tmp/pad%s'%('' if i==0 else i+1)
        open(f+'.t','w').write(f'{lx} {ly} {rx} {ry} -32768 -32768 {b}');os.replace(f+'.t',f)
    time.sleep(.06)
