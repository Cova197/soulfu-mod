import struct
class DDD:
    def __init__(s,path):
        d=open(path,'rb').read(); s.raw=d; p=0
        def u8():
            nonlocal p; v=d[p]; p+=1; return v
        def u16():
            nonlocal p; v=struct.unpack_from('>H',d,p)[0]; p+=2; return v
        def i16():
            nonlocal p; v=struct.unpack_from('>h',d,p)[0]; p+=2; return v
        s.scale=u16(); s.flags=u16(); s.pad=u8(); nb=u8(); nf=u16(); s.shadow=[u8() for _ in range(4)]
        s.ext=None
        if s.flags&0x4000 : s.ext=d[p:p+8]; p+=8
        s.base=[]
        for b in range(nb):
            nv,nt,nj,nbn=u16(),u16(),u16(),u16(); m={}
            m['v']=[(i16(),i16(),i16(),u8(),u8(),u8()) for _ in range(nv)]
            m['t']=[(i16(),i16()) for _ in range(nt)]
            m['tex']=[]
            for t in range(4):
                mode=u8()
                if mode:
                    fl,al,n=u8(),u8(),u16(); m['tex'].append((mode,fl,al,[[(u16(),u16()) for _ in range(3)] for _ in range(n)]))
                else: m['tex'].append(None)
            m['j']=[u8() for _ in range(nj)]
            m['b']=[(u8(),u16(),u16()) for _ in range(nbn)]
            s.base.append(m)
        s.fstart=p; s.frames=[]
        if not s.ext:
            for f in range(nf):
                fr={'a':u8(),'fl':u8(),'bm':u8()}; fr['mv']=[i16(),i16()]
                m=s.base[fr['bm']]
                fr['n']=[[i16(),i16(),i16()] for _ in m['b']]; fr['j']=[[i16(),i16(),i16()] for _ in m['j']]
                fr['s']=[]
                for t in range(4):
                    a=u8(); fr['s'].append((a,[(i16(),i16()) for _ in range(4)] if a else None))
                s.frames.append(fr)
        s.end=p
    def frame_bytes(s,fr):
        o=bytearray([fr['a'],fr['fl'],fr['bm']]); q=lambda v:max(-32768,min(32767,int(round(v))))
        o+=struct.pack('>hh',*map(q,fr['mv']))
        for v in fr['n']+fr['j']: o+=struct.pack('>hhh',*map(q,v))
        for a,c in fr['s']:
            o.append(a)
            if a:
                for v in c: o+=struct.pack('>hh',*map(q,v))
        return bytes(o)
    def save(s,path):
        d=bytearray(s.raw[:s.fstart]); struct.pack_into('>H',d,6,len(s.frames))
        for f in s.frames: d+=s.frame_bytes(f)
        d+=s.raw[s.end:]; open(path,'wb').write(d)
