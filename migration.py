"""Read only the declared data members of a Quizlet migration archive, never its code."""
from collections import Counter
import csv, hashlib, io, json, re, zipfile
from pathlib import Path
from prepare import norm
def packed(x):
    return json.dumps(x,ensure_ascii=False,separators=(',',':')).encode('utf-8')
def digest(b): return hashlib.sha256(b).hexdigest()
def read_archive(path):
    with zipfile.ZipFile(path) as z:
        assert len(z.namelist())==len(set(z.namelist()))
        assert sum(f.file_size for f in z.infolist())<96_000_000
        checks={s[66:]:s[:64] for s in z.read('SHA256SUMS.txt').decode('utf-8-sig').splitlines()}
        assert set(checks)==set(z.namelist())-{'SHA256SUMS.txt'}
        for f,h in checks.items():assert digest(z.read(f))==h, f
        data=json.loads(z.read('Quizlet-Full-Backup.json'))
        assert data['format']=='Quizlet/FullBackup/1'
        sets={s['set_id']:s for s in data['sets']}
        total=data['totals']
        assert len(sets)==len(data['sets'])==total['expected_sets']
        assert len(data['folders'])==total['folders']
        assert [sid for f in data['folders'] for sid in f['set_ids']]==list(sets)
        for f in data['folders']:
            assert f['expected_set_count']==len(f['set_ids'])
            check=json.loads(z.read('원본_폴더/'+f['name']+'.json'))
            assert check['folder']==f and check['sets']==[sets[sid] for sid in f['set_ids']]
            assert all(sets[sid]['folders']==[f['name']] for sid in f['set_ids'])
        tsv=json.loads(z.read('Quizlet-Vocab-Import.json'))['sets']
        assert len(tsv)==len(sets)
        marked=[];count=0
        for s,other in zip(sets.values(),tsv):
            sid=s['set_id'];assert sid.isascii() and sid.isdigit()
            cp=json.loads(z.read('checkpoints/'+sid+'.json'))
            assert cp['id']==sid and cp['title']==s['title'] and other['name']==s['import_name']
            cards=s['cards'];assert len(cards)==s['expected_card_count']==cp['expectedCards']
            count+=len(cards)
            for pos,c in enumerate(cards,1):
                assert c['order']==pos and type(c['starred']) is bool
                assert c['term'] and c['definition'] and '\ufffd' not in c['term']+c['definition']
            pairs=[[c['term'],c['definition']] for c in cards]
            starred=[p for p,c in zip(pairs,cards) if c['starred']]
            assert pairs==cp['full']==list(csv.reader(io.StringIO(other['text']),delimiter='\t'))
            assert Counter(map(tuple,starred))==Counter(map(tuple,cp['starred']))
            assert [r[0] for r in csv.reader(io.StringIO(other['stars']),delimiter='\t')]==[p[0] for p in starred]
            assert len(starred)==s['expected_starred_count']==cp['expectedStars']
            marked.extend(p[0] for p in starred)
        assert z.read('Quizlet-Starred.txt').decode('utf-8-sig').splitlines()==marked
        assert len(marked)==total['expected_stars'] and count==total['expected_cards']
        print(f"Checked {len(checks)} SHA-256 digests, {len(sets)} sets, {count} cards, {len(marked)} flags against the source exports.")
        return data
def compile_library(path, catalog):
    raw=read_archive(path)
    words=catalog['words']
    lookup={}
    for w in words:
        k=w.lower().replace('’',"'")
        lookup[k]=w if k not in lookup else ''
    sets=[];linked=0
    for s in raw['sets']:
        cards=[]
        for c in s['cards']:
            term,definition=c['term'],c['definition']
            base=term if term in words else lookup.get(term.lower().replace('’',"'"),'')
            linked+=bool(base)
            senses={norm(re.sub(r'\([^)]*\)|\[[^]]*\]','',v)) for v in re.split('[,;/·]',definition)}
            senses.add(norm(definition));senses.discard('')
            # Position in this list is the original 1-based sequence, not a word key.
            cards.append([term,definition,c['starred'],base,norm(term) or term.lower(),norm(definition),sorted(senses)])
        sets.append(dict(id=s['set_id'],title=s['title'],cards=cards))
    folders=[dict(name=f['name'],ids=f['set_ids']) for f in raw['folders']]
    payload=dict(format='Vocab/CardLibrary/1',snapshot=raw['snapshot_date'],folders=folders,sets=sets)
    payload['edition']=digest(packed([[s['id'],[c[:3] for c in s['cards']]] for s in sets]))
    print(f"Linked {linked} cards to dictionary entries for optional examples, keeping every source definition.")
    return packed(payload)
if __name__=='__main__':
    import sys
    compile_library(sys.argv[1],json.loads(Path('catalog.json').read_bytes()))
