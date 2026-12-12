import struct, sys
def load(path, virt):
    d=open(path,'rb').read(); return d[:virt], d[virt:]
class R:
    def __init__(s,v,p): s.v=v; s.p=p
    def blk(s,ptr):
        if ptr>>28==5: return s.v, ptr&0xFFFFFFF
        if ptr>>28==6: return s.p, ptr&0xFFFFFFF
        raise ValueError(hex(ptr))
    def q(s,ptr,o=0): b,a=s.blk(ptr); return struct.unpack_from('<Q',b,a+o)[0]
    def u32(s,ptr,o=0): b,a=s.blk(ptr); return struct.unpack_from('<I',b,a+o)[0]
    def u16(s,ptr,o=0): b,a=s.blk(ptr); return struct.unpack_from('<H',b,a+o)[0]
    def f(s,ptr,o,n): b,a=s.blk(ptr); return struct.unpack_from('<%df'%n,b,a+o)
    def by(s,ptr,o,n): b,a=s.blk(ptr); return b[a+o:a+o+n]
def walk(path, virt, verbose=True):
    v,p=load(path,virt); r=R(v,p); root=0x50000000
    cnt=r.u16(root,0x38); hashes=r.q(root,0x20); ptrs=r.q(root,0x30)
    out=[]
    for i in range(cnt):
        h=r.q(hashes,8*i); dr=r.q(ptrs,8*i)
        print('drawable',i,hex(h),hex(dr),'bounds',r.f(dr,0x30,4),r.f(dr,0x40,4))
        for lod in range(4):
            ml=r.q(dr,0x50+8*lod)
            if not ml: continue
            mp=r.q(ml,0); mc=r.u16(ml,8)
            for mi in range(mc):
                m=r.q(mp,8*mi); gp=r.q(m,8); gc=r.u16(m,0x10)
                nb=r.u16(m,0x14); flag=r.by(m,0x31,1)[0]; bl=r.q(m,0x28)
                bones=[r.u32(bl,4*k) for k in range(nb)] if bl and (flag&4) and not (flag&0x30) else []
                print(f' lod{lod} model{mi} geoms {gc} bones {nb} flag {flag:#x}', [hex(b) for b in bones])
                for gi in range(gc):
                    g=r.q(gp,8*gi); vb=r.q(g,8)
                    n=r.u32(vb,8); unit=r.u16(vb,0xC)&0xfff; data=r.q(vb,0x18); decl=r.q(vb,0x40)
                    offs=[r.u32(decl,4*k) for k in range(52)]; sizes=list(r.by(decl,0xD0,52)); fmts=list(r.by(decl,0x104,52))
                    slots=[(k,offs[k],sizes[k],fmts[k]) for k in range(52) if sizes[k]]
                    off=r.f(data,0x60,3); axis=r.u32(data,0x6C); sc=r.f(data,0x70,3)
                    print(f'  geom{gi} verts {n} unit {unit} data {data:#x} offset {off} axis {axis} scale {sc}')
                    print('   slots',slots)
                    out.append(dict(lod=lod,m=mi,g=gi,n=n,data=data,decl=slots,off=off,sc=sc,axis=axis,bones=bones,r=r))
    return out
if __name__=='__main__':
    walk(sys.argv[1], int(sys.argv[2]))
