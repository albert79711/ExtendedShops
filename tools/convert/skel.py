import struct, sys
sys.path.insert(0,'/home/claude/rtools')
from zdd import R
import numpy as np
def find_skel(path, virt):
    d=open(path,'rb').read(); v,p=d[:virt],d[virt:]; r=R(v,p)
    for off in range(0,len(v)-0x70,16):
        n=struct.unpack_from('<H',v,off+0x6C)[0]
        if not (300<n<700): continue
        bp=struct.unpack_from('<Q',v,off+0x28)[0]
        if bp>>28!=5: continue
        try:
            np_=r.q(bp,0x30)
            if np_>>28!=5: continue
            b,a=r.blk(np_); name=b[a:b.index(b'\0',a)]
            if not name.isascii(): continue
        except Exception: continue
        return r, off|0x50000000, bp, n
def bones(path, virt):
    r,sk,bp,n=find_skel(path,virt)
    out={}
    invb=r.q(sk,0x30); loc=r.q(sk,0x38)  # inverse bind, local matrices
    for i in range(n):
        o=i*0x50
        b,a=r.blk(r.q(bp,o+0x30)); name=b[a:b.index(b'\0',a)].decode()
        h=r.u32(bp,o+0x1C); parent=struct.unpack_from('<h',*[r.blk(bp)[0]],r.blk(bp)[1]+o+0x46)[0]
        rot=r.f(bp,o,4); tr=r.f(bp,o+0x10,3); sc=r.f(bp,o+0x20,3)
        ib=np.array(r.f(invb,64*i,16)).reshape(4,4) if invb else None
        out[h]=dict(i=i,name=name,parent=parent,rot=rot,tr=tr,sc=sc,ib=ib)
    return out
if __name__=='__main__':
    bs=bones(sys.argv[1],int(sys.argv[2]))
    for h,b in list(bs.items())[:5]: print(hex(h),b['name'],b['parent'],b['tr']); print(b['ib'])
    print(len(bs))
