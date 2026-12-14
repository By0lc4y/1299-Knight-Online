"""Build a test database import for explicit variants and base items only."""
from convert import read,crypt
from pathlib import Path
import csv,sys,re

root=Path(sys.argv[1])
data=root/'Data/NTT'
def load(name):
    return read(crypt((data/(name+'_us.tbl')).read_bytes(),False))[1]

defs=(Path(__file__).resolve().parents[2]/'db/02_tablolar.sql').read_text(encoding='utf16')
columns=re.findall(r'\[(\w+)\] (\w+)',defs.split('CREATE TABLE [ITEM] (')[1].split('CONSTRAINT')[0])
if len(columns)!=58:
    raise ValueError('Unexpected ITEM schema')
names=','.join('['+n+']' for n,t in columns)
limits={'tinyint':(0,255),'int':(-2147483648,2147483647),'smallint':(-32768,32767)}
extensions={}
records=[]
skip=[]
for k,b in load('Item_Org').items():
    idx=b[1]
    if idx not in extensions:
        extensions[idx]=load('Item_Ext_'+str(idx))
    for suffix,e in extensions[idx].items():
        if e[2]!=k and not (suffix==0 and e[2]==0):
            continue
        num=k+suffix
        title=(e[1] if e[2] and e[1] else b[2]).decode('cp1252','replace').strip()
        if not title or '?' in title:
            title=b[2].decode('cp1252','replace').strip() or str(num)
        # Data files do not specify server economy or executable effect logic.
        if any((b[24],b[25],e[43],e[44])):
            skip.append((num,'effect'))
            continue
        req=[b[26]+e[45],b[27],*[b[i]+e[i+18] for i in range(28,35)]]
        values=[num,title[:50],b[10],*b[12:15],b[15]+e[8],b[16]*(e[9] or 100)//100,
                b[17],b[18],b[19]+e[12],b[20],0,b[22]+e[14],b[23],0,0,*req,
                0,e[7],*e[10:12],*e[15:29],0,*e[30:43]]
        if len(values)!=58:
            raise ValueError(len(values))
        bad=[name for (name,t),v in zip(columns,values) if t in limits and not limits[t][0]<=v<=limits[t][1]]
        if bad:
            skip.append((num,','.join(bad)))
            continue
        values[1]="N'"+values[1].replace("'","''").replace('\r',' ').replace('\n',' ')+"'"
        records.append('('+','.join(map(str,values))+')')
with (root/'Test_ITEM.sql').open('w',encoding='utf-8-sig') as f:
    print("""SET NOCOUNT ON;
SET XACT_ABORT ON;
DECLARE @Apply bit=0;
IF DB_NAME() IN ('master','model','tempdb','msdb') THROW 50000,'Select a test database',1;
BEGIN TRANSACTION;
SELECT TOP (0) """+names+""" INTO #Candidates FROM dbo.ITEM;
CREATE UNIQUE INDEX candidate_id ON #Candidates(Num);""",file=f)
    for i in range(0,len(records),500):
        print('INSERT INTO #Candidates ('+names+') VALUES\n'+',\n'.join(records[i:i+500])+';',file=f)
    print("""SELECT c.* INTO #New FROM #Candidates c
WHERE NOT EXISTS (SELECT 1 FROM dbo.ITEM i WITH (UPDLOCK,HOLDLOCK)
WHERE i.Num BETWEEN (c.Num/1000)*1000 AND (c.Num/1000)*1000+999);
SELECT Num,strName FROM #New ORDER BY Num;
IF @Apply=1
BEGIN
 INSERT INTO dbo.ITEM ("""+names+""") SELECT """+names+""" FROM #New;
 DROP TABLE #Candidates,#New;
 COMMIT;
END
ELSE ROLLBACK;""",file=f)
with (root/'SkippedSQL.csv').open('w',newline='') as f:
    csv.writer(f).writerows(skip)
print(len(records),len(skip))
