"""python listed_assets.py KO_ITEM_FULL.zip KO_PNG.rar Pack
PNG input may also be an unpacked directory or ZIP. RAR requires 7-Zip.
Stage into a fresh directory. Copy NTT into a test client after checking report.tsv.
"""
from pathlib import Path
import sys, re, subprocess, shutil, zipfile, tempfile

def images(src, tmp):
    if src.is_dir():
        for p in src.rglob('*'):
            if p.suffix.lower()=='.png' and p.is_file():
                yield p.name,p.read_bytes
    elif zipfile.is_zipfile(src):
        with zipfile.ZipFile(src) as z:
            for i in z.infolist():
                if i.filename.lower().endswith('.png'):
                    yield Path(i.filename).name,lambda i=i:z.read(i)
    else:
        exe=shutil.which('7z') or shutil.which('7zz') or r'C:\Program Files\7-Zip\7z.exe'
        subprocess.run([exe,'e','-aou','-y','-o'+str(tmp),str(src.resolve()),'*.png','-r'],check=True)
        yield from images(tmp,tmp)

def main(models, pictures, root):
    keys=[x.split()[0].lower() for x in Path(__file__).with_suffix('.txt').read_text(encoding='utf-8-sig').splitlines() if x.strip()]
    if len(keys)!=129 or not all(re.fullmatch('[a-z0-9_-]+',k) for k in keys):
        raise ValueError('Check listed_assets.txt')
    root.mkdir(parents=True,exist_ok=False)
    ui=root/'NTT'/'ListedUI'
    item=root/'NTT'/'Item'
    ui.mkdir(parents=True)
    item.mkdir()
    found={}
    with tempfile.TemporaryDirectory() as tmp:
        for filename,read in images(pictures,Path(tmp)):
            key=Path(filename).stem.lower()
            if key not in keys:
                continue
            data=read()
            if not data.startswith(b'\x89PNG\r\n\x1a\n'):
                raise ValueError(filename)
            if key in found:
                raise ValueError('Duplicate: '+key)
            found[key]=filename
            (ui/(key+'.png')).write_bytes(data)
            if key.startswith('itemicon_') and key.endswith('_us') and key[:-3] not in keys:
                (ui/(key[:-3]+'.png')).write_bytes(data)
    with zipfile.ZipFile(models) as z:
        names={}
        for i in z.infolist():
            name=Path(i.filename.replace('\\','/')).name.lower()
            if i.is_dir() or not re.fullmatch(r'[a-z0-9_.-]+\.(?:n3cplug|n3cpart|n3pmesh|n3cskins?|n3mesh|dxt|tga|bmp)',name):
                continue
            if name in names:
                raise ValueError('Duplicate: '+name)
            names[name]=i
        rows=['key\tpng\tmodel_candidates']
        pending=set()
        for key in keys:
            hits=[]
            if key.startswith('itemicon_'):
                code=key[9:].removesuffix('_us')
                hits=sorted(n for n in names if re.fullmatch(r'(?:\d\d_)?'+re.escape(code),Path(n).stem))
                pending.update(hits)
            rows.append('\t'.join([key,found.get(key,'-'),','.join(hits) or '-']))
        seen=set()
        while pending:
            name=pending.pop()
            if name in seen:
                continue
            seen.add(name)
            if name not in names:
                rows.append('missing_dependency\t-\t'+name)
                continue
            data=z.read(names[name])
            (item/name).write_bytes(data)
            if '.n3' in name:
                for ref in re.findall(rb'(?i)[a-z0-9_.-]+\.(?:dxt|n3pmesh|n3cskins?|n3mesh|tga|bmp)',data):
                    pending.add(ref.decode().lower())
    (root/'report.tsv').write_text('\n'.join(rows)+'\n',encoding='utf-8-sig')
    print(len(found),'PNG matches;',len(list(item.iterdir())),'item files')

if __name__=='__main__':
    main(*map(Path,sys.argv[1:]))
