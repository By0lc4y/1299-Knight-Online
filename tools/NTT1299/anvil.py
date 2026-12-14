"""Build per-ID 1299 extension overlays from the exact V2 candidate set."""
import csv
from collections import defaultdict
from pathlib import Path
import re
import sys
from convert import read, crypt, write, EXT

src, out = map(Path,sys.argv[1:])
out.mkdir(exist_ok=True,parents=True)
tables = {n.stem:read(crypt(n.read_bytes(),False))[1] for n in (src/'Data/NTT').glob('*.tbl')}
org=tables['Item_Org_us']
families=defaultdict(dict)
reserved=set()
for line in (src/'Test_ITEM.sql').read_text(encoding='utf-8-sig').splitlines():
    if not line.startswith('('):
        continue
    fields=next(csv.reader([line[1:-2].replace("N'","'",1)],quotechar="'"))
    row=[v if i==1 else int(v) for i,v in enumerate(fields)]
    num=row[0]
    reserved.add(num)
    if row[3] in range(10) and not row[14] and row[2] not in (95,97):
        families[num//1000*1000][num]=row

def clean(s):
    return re.sub(r'\s*\(?\s*\+\s*\d+\s*\)?\s*$','',s).strip()

def grade(s):
    m=re.search(r'\+\s*(\d+)\s*\)?\s*$',s)
    return int(m[1]) if m else 0

records={}
extrows={}
for base,group in families.items():
    b=org[base]
    table=tables['Item_Ext_%d_us'%b[1]]
    unique=any(r[27] in (4,12) for r in group.values()) or any(x[2]==base and x[7] in (4,12) for x in table.values())
    # Never reuse an occupied client suffix, even when the SQL candidate was skipped.
    free=set(base+s for s in range(999,0,-1) if base+s not in reserved and
              (s not in table or table[s][2] not in (0,base)))
    for num,r in group.items():
        lvl=grade(r[1])
        kind=4 if r[27] in (4,12) or (unique and num==base) else 5
        title=clean(r[1]) or str(num)
        armor=r[2]==60 or r[3]>=5
        step=14 if armor else 8
        current=num
        x=table[num%1000].copy()
        while True:
            label=title[:43]+(' (+'+str(lvl)+')' if lvl else '')
            nxt=0
            if lvl<10:
                matches=[i for i,y in group.items() if grade(y[1])==lvl+1 and
                    clean(y[1]).casefold()==title.casefold() and y[2:4]==r[2:4] and
                    (y[27] in (4,12))==(kind==4) and y[13 if armor else 6]>=r[13 if armor else 6]+(lvl-grade(r[1]))]
                if len(matches)==1 or current+1 in matches:
                    nxt=current+1 if current+1 in matches else matches[0]
                else:
                    nxt=max(i for i in free if i%10==(lvl+1)%10)
                    free.remove(nxt)
            x=x.copy()
            x[0]=current
            x[1]=label.encode('cp1252','replace')
            x[2]=base
            x[7]=kind
            delta=lvl-grade(r[1])
            x[step]+=delta
            assert current not in records
            extrows[current]=x
            records[current]=(current,num,nxt,lvl,kind,0 if armor else delta,delta if armor else 0,label)
            if not nxt or nxt in group:
                break
            current=nxt
            x=table[num%1000].copy()
            lvl+=1

for num,(key,origin,target,lvl,kind,ap,ac,title) in records.items():
    assert num==key and num//1000==origin//1000
    if target:
        assert target//1000==num//1000 and records[target][3]==lvl+1
    else:
        assert lvl>=10
write(out/'Anvil_us.tbl',EXT,extrows)
with (out/'Plan.csv').open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.writer(f,delimiter=';')
    w.writerow(['ID','Source','Target','Level','Type','AP','AC','Name'])
    w.writerows(records.values())
with (out/'Plan.sql').open('w',encoding='utf-8-sig') as f:
    items=list(records.values())
    for pos in range(0,len(items),50):
        f.write('INSERT INTO #Plan VALUES\n')
        f.write(',\n'.join('('+','.join(map(str,r[:-1]))+",N'"+r[-1].replace("'","''").replace('$(','$ (')+"')" for r in items[pos:pos+50]))
        f.write(';\nGO\n')
    f.write("IF (SELECT COUNT(*) FROM #Plan)<>%d THROW 51000,'Eksik plan',1;\nGO\n"%len(items))
print('families, sources, all, unique',len(families),sum(map(len,families.values())),len(records),sum(r[4]==4 for r in records.values()))
for k in (100110000,119111000,119102000,111211000,100150000,100130000):
    print(records[k])
