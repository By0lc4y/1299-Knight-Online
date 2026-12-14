from pathlib import Path
import sys,struct,re
from convert import read,crypt,ORG,EXT
root=Path(sys.argv[1])
item=root/'NTT/Item'
def check_skin(data):
    off=4+struct.unpack_from('<I',data)[0]
    for lod in range(4):
        off+=4+struct.unpack_from('<I',data,off)[0]
        f,v,u=struct.unpack_from('<III',data,off)
        off+=12
        if not f or not v:
            continue
        off+=24*v+6*f
        if u:
            off+=8*u+6*f
        for _ in range(v):
            n=struct.unpack_from('<I',data,off+12)[0]
            if n>256:
                raise ValueError(n)
            off+=24+(4 if n==1 else n*8)
    if off>len(data):
        raise ValueError(off)

bad=set()
for p in item.glob('*.n3cskins'):
    try:
        check_skin(p.read_bytes())
    except (struct.error,ValueError):
        bad.add(p.name)
print('skin errors',len(bad))
for p in item.glob('*.n3cp*'):
    b=p.read_bytes()
    offset=4+int.from_bytes(b[:4],'little')+(96 if p.suffix=='.n3cpart' else 188)
    for i in range(2):
        size=struct.unpack_from('<I',b,offset)[0]
        path=b[offset+4:offset+4+size].decode().replace('\\','/')
        assert (root/path).is_file(),path
        offset+=4+size
for p in (root/'NTT/UI').glob('*.dxt'):
    b=p.read_bytes()
    assert b[4:8]==b'NTF\3' and len(b)==24+4*struct.unpack_from('<I',b,8)[0]*struct.unpack_from('<I',b,12)[0]
tables={}
for p in (root/'Data/NTT').glob('*.tbl'):
    types,rows=read(crypt(p.read_bytes(),False))
    if 'Org' in p.name:
        assert types==ORG
        org=rows
    else:
        assert types==EXT and max(rows)<1000
        tables[int(p.name.split('_')[2])]=rows
assert all(r[1] in tables for r in org.values())
ids=list(map(int,re.findall(r"^\((\d+),N'",(root/'Test_ITEM.sql').read_text(),re.M)))
assert len(ids)==len(set(ids))
for i in ids:
    k=i//1000*1000
    assert tables[org[k][1]][i%1000][2] in (0,k)
print(len(org),len(tables),len(ids))
if bad:
    raise ValueError(sorted(bad)[:4])
