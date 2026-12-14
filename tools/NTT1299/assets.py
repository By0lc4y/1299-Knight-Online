"""Prepare local resources. Run on Linux with Pillow and libarchive."""
import ctypes as c
import io
from pathlib import Path
import re
import struct
import sys
import zipfile
from PIL import Image

root=Path(sys.argv[2])/'NTT'
src=Path(sys.argv[1])
for folder in ('Item','UI'):
    (root/folder).mkdir(parents=True,exist_ok=True)
a=c.CDLL('libarchive.so.13')
def fn(n,r,*args):
    f=getattr(a,'archive_'+n)
    f.restype=r
    f.argtypes=args
    return f
P,S,I=c.c_void_p,c.c_char_p,c.c_int
x=fn('read_new',P)()
fn('read_support_format_rar5',I,P)(x)
if fn('read_open_filename',I,P,S,I)(x,bytes(src/'KO_PNG.rar'),10240):
    raise ValueError('RAR')
nextfile=fn('read_next_header',I,P,P)
name=fn('entry_pathname',S,P)
read=fn('read_data',c.c_long,P,P,c.c_size_t)
entry=P()
while (s:=nextfile(x,c.byref(entry)))==0:
    n=name(entry).decode(errors='replace').split('/')[-1].lower()
    if not re.fullmatch(r'itemicon_\d+_\d{4}_\d\d_\d.png',n):
        continue
    buf=c.create_string_buffer(2000000)
    size=read(x,buf,len(buf))
    if size<=0:
        raise ValueError(n)
    im=Image.open(io.BytesIO(buf.raw[:size])).convert('RGBA')
    (root/'UI'/('ItemIcon_'+n[9:-4]+'.dxt')).write_bytes(struct.pack('<I4sIIII',0,b'NTF\x03',*im.size,21,0)+im.tobytes('raw','BGRA'))
if s!=1:
    raise ValueError('RAR read')
fn('read_free',I,P)(x)
z=zipfile.ZipFile(src/'KO_ITEM_FULL.zip')
files={n.split('/')[-1].lower():n for n in z.namelist()}
rejected=[]
for n,original in files.items():
    if not n.endswith(('.n3cplug','.n3cpart')):
        continue
    b=z.read(original)
    part=n.endswith('.n3cpart')
    offset=4+int.from_bytes(b[:4],'little')+(96 if part else 188)
    result=bytearray(b[:offset])
    refs=[]
    for suffix in (('.dxt','.n3cskins') if part else ('.n3pmesh','.dxt')):
        size=int.from_bytes(b[offset:offset+4],'little')
        key=b[offset+4:offset+4+size].lower().replace(b'/',b'\\').split(b'\\')[-1].decode('ascii','replace')
        offset+=4+size
        if not re.fullmatch('[a-z0-9_. -]+',key) or key not in files or not key.endswith(suffix) or len(key)>220:
            break
        path=('NTT\\Item\\'+key).encode()
        result.extend(struct.pack('<I',len(path))+path)
        refs.append(key)
    if len(refs)!=2 or not re.fullmatch('[a-z0-9_. -]+',n):
        rejected.append(n)
        continue
    for key in refs:
        target=root/'Item'/key
        if not target.exists():
            target.write_bytes(z.read(files[key]))
    if not part:
        # Keep the 1299 trace fields. Omit optional embedded meshes and new FX.
        trace=b[offset:offset+16] if int.from_bytes(b[offset:offset+4],'little',signed=True) in range(1,65) else bytes(4)
        result.extend(trace+bytes(8))
    (root/'Item'/n).write_bytes(result)
(root.parent/'SkippedModels.txt').write_text('\n'.join(rejected))
print(len(rejected))
