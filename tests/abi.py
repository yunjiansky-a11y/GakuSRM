"""Emulate only the two pure x64 exports. No DllMain, GakuLoader, Windows or Unity."""
import pefile,struct,sys
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64
from unicorn.x86_const import *
pe=pefile.PE(sys.argv[1])
assert pe.FILE_HEADER.Machine==0x8664 and pe.FILE_HEADER.Characteristics&0x2000
base=pe.OPTIONAL_HEADER.ImageBase
u=Uc(UC_ARCH_X86,UC_MODE_64)
u.mem_map(base,pe.OPTIONAL_HEADER.SizeOfImage)
u.mem_write(base,pe.get_memory_mapped_image())
entries={x.name.decode():base+x.address for x in pe.DIRECTORY_ENTRY_EXPORT.symbols}
out,sp,stop=0x100000,0x10f008,0x108000
u.mem_map(out,0x10000)
def call(name,abi=1,size=512,ptr=out):
    u.mem_write(out,b'\xaa'*512)
    u.mem_write(sp,struct.pack('<Q',stop))
    for reg,value in [(UC_X86_REG_RCX,abi),(UC_X86_REG_RDX,size),(UC_X86_REG_R8,ptr),(UC_X86_REG_RSP,sp)]:
        u.reg_write(reg,value)
    u.emu_start(entries[name],stop,count=500)
    assert u.reg_read(UC_X86_REG_RIP)==stop
    return struct.unpack('<i',struct.pack('<I',u.reg_read(UC_X86_REG_EAX)))[0]
for name in ['GakuPlugin_Query','GakuPlugin_QueryMetadata']:
    assert call(name,abi=2)==-2 and call(name,ptr=0)==-1 and call(name,size=1)==-3
    assert u.mem_read(out,512)==b'\xaa'*512
    assert call(name)==0
    abi,size=struct.unpack('<II',u.mem_read(out,8))
    assert abi==1 and call(name,size=size-1)==-3 and call(name,size=size)==0
    assert u.mem_read(out+size,1)==b'\xaa'
    if name=='GakuPlugin_Query':
        assert size==80
        desc=struct.unpack('<9Q',u.mem_read(out+8,72))
        assert [bytes(u.mem_read(ptr,40)).split(b'\0')[0] for ptr in desc[:3]]==[b'gakusrm',b'GakuSRM',b'0.4.1']
        assert all(base<=desc[i]<base+pe.OPTIONAL_HEADER.SizeOfImage for i in [3,4,5,7,8])
    else:
        channel=struct.unpack('<Q',u.mem_read(out+40,8))[0]
        assert bytes(u.mem_read(channel,8))==b'preview\x00'
    print('PASS',name,abi,size)
print('Imports:',[x.dll.decode() for x in pe.DIRECTORY_ENTRY_IMPORT])
