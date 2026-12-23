import struct,pefile,re,subprocess
from keystone import *
ks=Ks(KS_ARCH_X86,KS_MODE_64); B=0x180000000
b=bytearray(open('v050.dll','rb').read())
T=lambda va:va-B-0x1000+0x400
R=lambda va:va-B-0x4000+0x2400
api,mask,var,rej4,mis4=(B+x for x in(0x710d0,0x710ac,0x710d8,0x71040,0x71060))
arr=B+0x4b28; A1=arr+40; A2=A1+20; PATH=A2+20
strs=b'Courier (automatic)\0Courier (always on)\0assets/gear/courier-mask.glb\0'
ptr=[B+0x48c8,B+0x45d1,B+0x4049,A1,A2]
assert not any(b[R(arr):R(arr)+40+len(strs)]) and len(strs)==69
b[R(arr):R(arr)+40+len(strs)]=struct.pack('<5Q',*ptr)+strs
arr2=B+0x4b98; BN=arr2+56; assert not any(b[R(arr2):R(B+0x4c00)])
b[R(arr2):R(arr2)+56+14]=struct.pack('<7Q',*struct.unpack_from('<6Q',b,R(B+0x4a00)),BN)+b'Courier Armor\0'
armor,choice=B+0x710dc,B+0x710c0; Q=f'dword ptr [{{{armor}}}]'; CH=f'dword ptr [{{{choice}}}]'
SEC=B+0x75000; cave=SEC; code=bytearray()
def asm(c,at): return bytes(ks.asm(c,at)[0])
def emit(lines):
    global cave
    start=cave; labels={}
    for _ in range(3):
        at=start; out=b''
        for l in lines:
            if l.endswith(':'): labels[l[:-1]]=at; continue
            l2=re.sub(r'@(\w+)',lambda m:hex(labels.get(m[1],start)),l); m=re.search(r'\{(\d+)\}',l2)
            if m:
                n=len(asm(l2.replace(m[0],'rip+0x11223344'),at)); x=int(m[1])-(at+n); c=asm(l2.replace(m[0],('rip+0x%x'%x) if x>=0 else 'rip-0x%x'%-x),at); assert len(c)==n
            else: c=asm(l2,at)
            out+=c; at+=len(c)
    code.extend(out); cave=at; return start
def hook(at,end,target,expect):
    e=bytes.fromhex(expect); assert bytes(b[T(at):T(at)+len(e)])==e,b[T(at):T(at)+8].hex(); j=asm('jmp 0x%x'%target,at); assert len(j)==5; b[T(at):T(end)]=j+b'\x90'*(end-at-5)
V=f'dword ptr [{{{var}}}]'; M=f'dword ptr [{{{mask}}}]'; H=lambda x:hex(B+x)
c=emit(['cmp ecx,4',f'jne {H(0x2d70)}',f'cmp {V},0',f'je {H(0x2d70)}',f'lea rax,[{{{PATH}}}]','ret']); hook(B+0x1011,B+0x1016,c,'e9')
c=emit(['cmp eax,4',f'ja {H(0x1264)}','xor esi,esi','cmp eax,3','jb @s','sub eax,3','inc esi','s:',f'mov {M},eax',f'cmp {V},esi',f'je {H(0x1264)}',f'mov {V},esi','mov ecx,4',f'call {H(0x10c1)}','xor r10d,r10d',f'mov dword ptr [{{{rej4}}}],r10d',f'mov dword ptr [{{{mis4}}}],r10d',f'jmp {H(0x1264)}'])
hook(B+0x130d,B+0x1321,c,'83f8020f87')
c=emit(['mov eax,esi','xor eax,1',f'cmp {V},0','jne @s','or eax,edi','s:',f'jmp {H(0x1b21)}']); hook(B+0x1b1a,B+0x1b21,c,'89f083f00109f8')
def pick(a,m): return [f'lea rdx,[{{{a}}}]',f'call {H(0x1500)}','test eax,eax',f'je @n{m}',f'mov eax,{m}',f'mov {M},eax','mov eax,1',f'mov {V},eax',f'n{m}:']
c=emit(pick(A1,0)+pick(A2,1)+[f'mov rax,qword ptr [{{{api}}}]',f'jmp {H(0x2b56)}']); hook(B+0x2b4f,B+0x2b56,c,'488b05')
c=emit([f'mov eax,{M}',f'cmp {V},0','je @s','add eax,3','s:',f'jmp {H(0x2c4b)}']); hook(B+0x2c45,B+0x2c4b,c,'8b05')
assert b[T(B+0x2c4b):T(B+0x2c51)]==bytes.fromhex('41b903000000'); b[T(B+0x2c4d)]=5
assert b[T(B+0x2c59):T(B+0x2c5c)]==bytes.fromhex('4c8d05'); struct.pack_into('<i',b,T(B+0x2c5c),arr-(B+0x2c60))
# Body: choice 6 is the Commando Suit with the plates on
c=emit(['cmp eax,6',f'ja {H(0x1264)}','xor ecx,ecx','cmp eax,6','jne @s','mov eax,1','inc ecx','s:',f'mov {Q},ecx',f'jmp {H(0x1336)}']); hook(B+0x132d,B+0x1336,c,'83f8050f87')
c=emit([f'lea rdx,[{{{BN}}}]',f'call {H(0x1500)}','test eax,eax','je @s','mov eax,1',f'mov {CH},eax',f'mov {Q},eax','s:',f'mov rax,qword ptr [{{{api}}}]',f'jmp {H(0x2aca)}']); hook(B+0x2ac3,B+0x2aca,c,'488b05')
c=emit([f'mov eax,{CH}',f'cmp {Q},0','je @s','mov eax,6','s:',f'jmp {H(0x2beb)}']); hook(B+0x2be5,B+0x2beb,c,'8b05')
assert b[T(B+0x2beb):T(B+0x2bf1)]==bytes.fromhex('41b906000000'); b[T(B+0x2bed)]=7
assert b[T(B+0x2bf9):T(B+0x2bfc)]==bytes.fromhex('4c8d05'); struct.pack_into('<i',b,T(B+0x2bfc),arr2-(B+0x2c00))
# courier_armor.c
CB=0x200; assert len(code)<=CB; code+=b'\xcc'*(CB-len(code)); code+=open('csrc/a.bin','rb').read()
sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.run(['nm','csrc/a.elf'],capture_output=True,text=True).stdout.splitlines()}
for at in(B+0x2635,B+0x272e):
    assert b[T(at)]==0xe8 and struct.unpack_from('<i',b,T(at)+1)[0]==B+0x15e2-(at+5); struct.pack_into('<i',b,T(at)+1,sym['courier_frame']-(at+5))
# head_visual's moby_visuals call
assert b[T(B+0x2437):T(B+0x2439)]==bytes.fromhex('ffd0') and b[T(B+0x2430):T(B+0x2433)]==bytes.fromhex('488b0d')
b[T(B+0x2430):T(B+0x2439)]=b'\xe8'+struct.pack('<i',sym['courier_visuals']-(B+0x2435))+bytes.fromhex('0f1f4000')
# the menu's registration
assert b[T(B+0x2bbd):T(B+0x2bc3)]==bytes.fromhex('ff9088020000'); b[T(B+0x2bbd):T(B+0x2bc3)]=b'\xe8'+struct.pack('<i',sym['courier_menu']-(B+0x2bc2))+b'\x90'
assert b[T(B+0x2cb7):T(B+0x2cba)]==bytes.fromhex('488d15') and struct.unpack_from('<i',b,T(B+0x2cba))[0]==B+0x1253-(B+0x2cbe); struct.pack_into('<i',b,T(B+0x2cba),sym['courier_boundary']-(B+0x2cbe))
# on_frame gets courier_tick
assert b[T(B+0x2cd6):T(B+0x2cd9)]==bytes.fromhex('488d15') and struct.unpack_from('<i',b,T(B+0x2cd9))[0]==B+0x25cf-(B+0x2cdd); struct.pack_into('<i',b,T(B+0x2cd9),sym['courier_tick']-(B+0x2cdd))
i=R(B+0x427c); assert b[i:i+6]==b'0.5.0\0'; b[i:i+6]=b'2.0.0\0'
r=0x3400+0x1c; pg,sz=struct.unpack_from('<II',b,r); assert pg==0x4000
e=sorted([x for x in struct.unpack_from('<%dH'%((sz-8)//2),b,r+8) if x]+[0xA000|(arr-B-0x4000+8*k) for k in range(5)]+[0xA000|(arr2-B-0x4000+8*k) for k in range(7)]); e+=[0]*(len(e)%2)
sz=8+2*len(e); struct.pack_into('<II%dH'%len(e),b,r,0x4000,sz,*e); rs=0x1c+sz; assert rs<0x200; assert len(code)<=0x22000
b+=b'\0'*(-len(b)%0x200); raw=len(b); b+=bytes(code)+b'\0'*(-len(code)%0x200)
pe0=pefile.PE(data=bytes(b)); n=pe0.FILE_HEADER.NumberOfSections; off=pe0.sections[-1].get_file_offset()+40; assert off+40<=0x400 and not any(b[off:off+40])
struct.pack_into('<8sIIIIIIHHI',b,off,b'.courier',0x22000,0x75000,len(b)-raw,raw,0,0,0,0,0x60000020)
struct.pack_into('<H',b,pe0.FILE_HEADER.get_file_offset()+2,n+1)
# the import table once more, in a section of its own, with the four functions more_looks.c calls
IV=0x97000; NAMES=['GetModuleHandleW', 'VirtualProtect', 'FlushInstructionCache', 'GetCurrentProcess', 'GetModuleFileNameW', 'CreateFileW', 'GetFileSize', 'ReadFile', 'CloseHandle', 'VirtualAlloc']
d1=pe0.OPTIONAL_HEADER.DATA_DIRECTORY[1]; o0=pe0.get_offset_from_rva(d1.VirtualAddress); old=b''
while any(b[o0:o0+20]): old+=bytes(b[o0:o0+20]); o0+=20
imp=bytearray(0x1000); at=0x260; rv=[]
for nm in NAMES: imp[at:at+3+len(nm)]=b'\0\0'+nm.encode()+b'\0'; rv.append(IV+at); at+=(3+len(nm)+1)//2*2
kn=at; imp[kn:kn+13]=b'KERNEL32.dll\0'; assert kn+13<=0x400 and len(old)+40<=0x180
struct.pack_into('<11Q',imp,0x180,*rv,0); struct.pack_into('<11Q',imp,0x200,*rv,0)
tab=old+struct.pack('<5I',IV+0x180,0,0,IV+kn,IV+0x200)+bytes(20); imp[:len(tab)]=tab
off2=off+40; assert off2+40<=0x400 and not any(b[off2:off2+40]); b+=b'\0'*(-len(b)%0x200); r2=len(b); b+=imp
struct.pack_into('<8sIIIIIIHHI',b,off2,b'.imports',0x1000,IV,0x1000,r2,0,0,0,0,0xC0000040); # the relocation table once more, with the pointers in the C code's tables of names, after the imports
import collections
dr=pe0.OPTIONAL_HEADER.DATA_DIRECTORY[5]; ro=pe0.get_offset_from_rva(dr.VirtualAddress); blocks=collections.defaultdict(set); at=0
rlen=rs
while at<rlen:
    pgv,szv=struct.unpack_from('<II',b,ro+at)
    if szv<8: break
    blocks[pgv]|={x&0xfff for x in struct.unpack_from('<%dH'%((szv-8)//2),b,ro+at+8) if x>>12==10}; at+=szv
more=[int(l.split()[0],16) for l in subprocess.run(['readelf','-r','-W','csrc/a.elf'],capture_output=True,text=True).stdout.splitlines() if 'R_X86_64_64' in l]
for va in more:
    rva=va-B; assert 0x75200<=rva<0x97000 and rva%8==0; blocks[rva&~0xfff].add(rva&0xfff)
rel=b''
for pgv in sorted(blocks):
    e2=[0xA000|x for x in sorted(blocks[pgv])]; e2+=[0]*(len(e2)%2); rel+=struct.pack('<II%dH'%len(e2),pgv,8+2*len(e2),*e2)
print(len(rel),{hex(k):len(v) for k,v in blocks.items()}); assert len(rel)<=0xC00; print('relocations',sum(map(len,blocks.values())),'of them new',len(more))
off3=off2+40; assert off3+40<=0x400 and not any(b[off3:off3+40]); b[r2+0x400:r2+0x400+len(rel)]=rel; struct.pack_into('<8sIIIIIIHHI',b,off3,b'.room',0x8000,0x98000,0,0,0,0,0,0,0xC0000080); struct.pack_into('<H',b,pe0.FILE_HEADER.get_file_offset()+2,n+3)
pe=pefile.PE(data=bytes(b)); pe.OPTIONAL_HEADER.DATA_DIRECTORY[1].VirtualAddress=IV; pe.OPTIONAL_HEADER.DATA_DIRECTORY[1].Size=len(tab); pe.OPTIONAL_HEADER.DATA_DIRECTORY[5].VirtualAddress=IV+0x400; pe.OPTIONAL_HEADER.DATA_DIRECTORY[5].Size=len(rel); pe.OPTIONAL_HEADER.SizeOfInitializedData+=0x200; pe.OPTIONAL_HEADER.SizeOfImage=0x98000; pe.OPTIONAL_HEADER.SizeOfCode+=r2-raw; pe.OPTIONAL_HEADER.DATA_DIRECTORY[5].Size=len(rel)
for s in pe.sections:
    q=s.Name.rstrip(b'\0')
    if q==b'.reloc': s.Misc_VirtualSize=rs
    if q==b'.bss': s.Misc_VirtualSize=0x6d000
pe.OPTIONAL_HEADER.SizeOfImage=0xa0000
pe.OPTIONAL_HEADER.CheckSum=pe.generate_checksum(); pe.write('new/lib/windows-x86_64/customize_ratchet.dll')
q=pefile.PE('new/lib/windows-x86_64/customize_ratchet.dll'); print([(s.Name.rstrip(b'\0').decode(),hex(s.VirtualAddress),hex(s.Characteristics)) for s in q.sections],q.verify_checksum(),q.get_warnings())
import pecheck; r=pecheck.check('new/lib/windows-x86_64/customize_ratchet.dll'); assert not r,r; print('good for Windows')

f=pefile.PE('new/lib/windows-x86_64/customize_ratchet.dll'); im=f.get_memory_mapped_image(); have={e.rva for bl in f.DIRECTORY_ENTRY_BASERELOC for e in bl.entries if e.type==10}
assert have=={p+x for p,v in blocks.items() for x in v} and all(0x180001000<=struct.unpack_from('<Q',im,r)[0]<0x1800a0000 for r in have); print('every pointer relocated:',len(have))
