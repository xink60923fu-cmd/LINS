"""Pack the supplied .ico as RT_ICON and RT_GROUP_ICON Win32 resources."""
from pathlib import Path
from struct import pack,pack_into,unpack_from
def resource(base):
    src=Path("AIHub.ico").read_bytes()
    n=unpack_from("<H",src,4)[0]
    group=bytearray(src[:6]); images={}
    for i in range(n):
        pos=6+16*i
        length,offset=unpack_from("<II",src,pos+8)
        images[i+1]={0:src[offset:offset+length]}
        group+=src[pos:pos+12]+pack("<H",i+1)
    data=bytearray()
    leaves=[]
    def directory(tree):
        pos=len(data)
        data.extend(pack("<IIHHHH",0,0,0,0,0,len(tree))+bytes(8*len(tree)))
        for k,(key,obj) in enumerate(tree.items()):
            if isinstance(obj,dict):
                target=directory(obj)|0x80000000
            else:
                target=len(data);leaves.append((target,obj));data.extend(bytes(16))
            pack_into("<II",data,pos+16+k*8,key,target)
        return pos
    directory({3:images,14:{101:{0:group}}})
    for target,blob in leaves:
        data.extend(bytes(-len(data)%4))
        pack_into("<IIII",data,target,base+len(data),len(blob),0,0)
        data.extend(blob)
    Path('out/resources.bin').write_bytes(data)
