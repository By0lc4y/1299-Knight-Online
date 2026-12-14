"""Convert decoded NTT item tables into an additive 1299 package."""
from pathlib import Path
import struct
import sys
import csv

ORG = [6,2,7,7,6,2,6,6,6,6,2,2,2,2,2,3,3,3,3,3,5,5,3,2,6,6,1,1]+[2]*9
EXT = [6,7,6,7,6,6,6,2]+[3]*13+[2]*9+[3]*13+[6,6]+[3]*8
FMT = 'XbBhHiI'

def read(data):
    pos = 0
    def take(fmt):
        nonlocal pos
        val = struct.unpack_from('<'+fmt,data,pos)[0]
        pos += struct.calcsize('<'+fmt)
        return val
    count = take('I')
    if not 1 <= count <= 64:
        raise ValueError('column count')
    types = [take('I') for _ in range(count)]
    rows = {}
    for _ in range(take('I')):
        row = []
        for t in types:
            if t == 7:
                n = take('I')
                row.append(data[pos:pos+n])
                pos += n
            else:
                row.append(take(FMT[t]))
        if row[0] in rows:
            raise ValueError('duplicate ID')
        rows[row[0]] = row
    if pos != len(data):
        raise ValueError('length')
    return types,rows

def crypt(data, encode):
    key = 0x816
    out = bytearray()
    for b in data:
        v = b ^ (key >> 8)
        out.append(v)
        key = ((key + (v if encode else b))*0x6081 + 0x1608) & 65535
    return out

def write(path, types, rows):
    data = bytearray(struct.pack('<'+'I'*(len(types)+2),len(types),*types,len(rows)))
    for row in rows.values():
        for t,v in zip(types,row,strict=True):
            data.extend(struct.pack('<I',len(v))+v if t==7 else struct.pack('<'+FMT[t],v))
    path.write_bytes(crypt(data,True))
    if read(crypt(path.read_bytes(),False)) != (types,rows):
        raise ValueError(str(path))

def convert(src,root):
    out = root/'Data'/'NTT'
    out.mkdir(parents=True,exist_ok=True)
    def load(name):
        return read((src/('item_'+name+'_us.bin')).read_bytes()[5:])
    types,org = load('org')
    if types[:37] != ORG or len(types)!=41:
        raise ValueError('unexpected Org schema')
    groups = {}
    for i in range(45):
        types,rows = load('ext_'+str(i))
        if len(types)!=56 or types[:21]+types[22:54]!=EXT:
            raise ValueError(('unexpected Ext schema',i))
        for key,row in rows.items():
            page,suffix = divmod(key,1000)
            if page>2:
                raise ValueError(key)
            idx = 24+45*page+i
            groups.setdefault(idx,{})[suffix] = [suffix]+row[1:21]+row[22:54]
    client = {}
    review = []
    for key,row in org.items():
        idx = 24+45*(key//1000000000)+row[1]
        if key%1000 or idx not in groups or row[1]>=45:
            review.append([key,'base or extension unavailable'])
            continue
        client[key]=[key,idx]+row[2:37]
    for idx,rows in groups.items():
        write(out/f'Item_Ext_{idx}_us.tbl',EXT,rows)
    write(out/'Item_Org_us.tbl',ORG,client)
    with (root/'Review.csv').open('w',newline='') as f:
        csv.writer(f).writerows(review)
    print(len(client),len(groups),sum(map(len,groups.values())),len(review))
    return client,groups

if __name__=='__main__':
    convert(Path(sys.argv[1]),Path(sys.argv[2]))
