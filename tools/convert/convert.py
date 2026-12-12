# Retarget a male (mr1) head piece onto the female body: v' = v * IB_male(b) * Bind_female(b), skin-weighted.
import sys, struct, zlib, json, numpy as np
sys.path.insert(0,'/home/claude/rtools')
from skel import bones
from zdd import R
F='/home/claude/conv/fragments/packs.rpf/packs/base/models/metaped_fragments.rpf/'
def fix(m): m=m.copy(); m[:,3]=[0,0,0,1]; return m
SRC=bones(F+'ambient_malebody.zft',170192); DST=bones(F+'ambient_femalebody.zft',179056)
def xform(h):
    if h not in SRC or h not in DST: return np.eye(4)
    return fix(SRC[h]['ib']) @ np.linalg.inv(fix(DST[h]['ib']))
def convert(decoded, virt, out_dec):
    d=bytearray(open(decoded,'rb').read()); v=bytes(d[:virt]); p=bytes(d[virt:]); r=R(v,p)
    root=0x50000000; cnt=r.u16(root,0x38); ptrs=r.q(root,0x30)
    shifts=[]
    def wr(ptr,o,fmt,*vals):
        b,a=r.blk(ptr); base=(0 if ptr>>28==5 else virt)
        struct.pack_into(fmt,d,base+a+o,*vals)
    for i in range(cnt):
        dr=r.q(ptrs,8*i)
        for lod in range(4):
            ml=r.q(dr,0x50+8*lod)
            if not ml: continue
            mp=r.q(ml,0)
            for mi in range(r.u16(ml,8)):
                m=r.q(mp,8*mi); gp=r.q(m,8); nb=r.u16(m,0x14); bl=r.q(m,0x28)
                blist=[r.u32(bl,4*k) for k in range(nb)]
                X=[xform(h) for h in blist]
                for gi in range(r.u16(m,0x10)):
                    g=r.q(gp,8*gi); vb=r.q(g,8); data=r.q(vb,0x18); decl=r.q(vb,0x40)
                    offs=[r.u32(decl,4*k) for k in range(52)]; sizes=list(r.by(decl,0xD0,52)); fmts=list(r.by(decl,0x104,52))
                    assert sizes[0]==8 and fmts[0]==0x10, (sizes[0],fmts[0])
                    axis=r.u32(data,0x6C); assert axis==2, axis
                    n=(offs[4]-offs[0])//8 if sizes[4] else None
                    # vertex count: next slot offset
                    nxt=min(o for k,o in enumerate(offs) if sizes[k] and o>offs[0]); n=(nxt-offs[0])//8
                    off=np.array(r.f(data,0x60,3)); sc=np.array(r.f(data,0x70,3))
                    b,a=r.blk(data)
                    q=np.frombuffer(b,dtype='<u8',count=n,offset=a+offs[0]).copy()
                    A=((q>>8)&0xFFFFFF); B=(((q>>32)&0xFFFF)<<8)|(q&0xFF); C=q>>48
                    P=np.stack([A,B,C],1).astype(np.float64)*sc+off
                    def u8s(slot): return np.frombuffer(b,dtype=np.uint8,count=4*n,offset=a+offs[slot]).reshape(n,4).astype(np.float64)
                    W=[u8s(16)]+([u8s(17)] if sizes[17] else []); I=[u8s(20)]+([u8s(21)] if sizes[21] else [])
                    W=np.concatenate(W,1)/255.0; I=np.concatenate(I,1).astype(int)
                    Ph=np.concatenate([P,np.ones((n,1))],1); NP=np.zeros((n,3)); ws=W.sum(1,keepdims=True); ws[ws==0]=1
                    for k in range(W.shape[1]):
                        T=np.stack([X[j] if j<len(X) else np.eye(4) for j in I[:,k]])
                        NP+= W[:,k:k+1]*np.einsum('ni,nij->nj',Ph,T)[:,:3]
                    NP/=ws
                    shifts.append((NP-P).mean(0))
                    lo=NP.min(0); hi=NP.max(0); bits=np.array([24,24,16])
                    nsc=np.maximum(hi-lo,1e-6)/((1<<bits)-1)
                    nsc=nsc.astype(np.float32).astype(np.float64); lo32=lo.astype(np.float32).astype(np.float64)
                    F_=np.clip(np.round((NP-lo32)/nsc),0,(1<<bits)-1).astype(np.uint64)
                    nq=((F_[:,0]&0xFFFFFF)<<8)|(F_[:,1]&0xFF)|((F_[:,1]>>8)<<32)|(F_[:,2]<<48)
                    base=(0 if data>>28==5 else virt)
                    d[base+a+offs[0]:base+a+offs[0]+8*n]=nq.astype('<u8').tobytes()
                    wr(data,0x60,'<3f',*lo32); wr(data,0x70,'<3f',*nsc)
                    err=np.abs((np.stack([F_[:,0],F_[:,1],F_[:,2]],1)*nsc+lo32)-NP).max()
                    print(f'lod{lod} m{mi} g{gi}: {n} verts, mean shift {(NP-P).mean(0).round(4)}, requant err {err:.2e}')
                # model bounds +0x18 ? leave; drawable bounds shift by mean
        s=np.mean(shifts,0)
        for o in (0x30,0x40):
            bb=list(r.f(dr,o,4)); wr(dr,o,'<3f',*(np.array(bb[:3])+s))
    open(out_dec,'wb').write(d)
    return d
def pack(dec, chunk_sizes, w0, w1):
    out=bytearray(struct.pack('<I4BII',0x38435352,((w0&0xF)<<4)|(w1&0xF),0x1F,0,0,w0,w1))
    at=0
    for cs in chunk_sizes:
        z=zlib.compressobj(9,zlib.DEFLATED,15); c=z.compress(bytes(dec[at:at+cs]))+z.flush()
        out+=c; out+=b'\0'*((-len(out))%16); at+=cs
    assert at==len(dec), (at,len(dec))
    return bytes(out)
