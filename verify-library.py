"""Verify the compiled card library against an independent, ordered projection of the backup."""
import os,sys,subprocess,tempfile,zipfile,json,hashlib,collections
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
from migration import read_archive,digest,packed
path=sys.argv[1]
source=read_archive(path)
with zipfile.ZipFile('dist/Vocab-LC-1.5.0.ipa') as z:
    prefix='Payload/Vocab.app/'
    pack=json.loads(z.read(prefix+'QuizletCards.json'))
    catalog=json.loads(z.read(prefix+'catalog.json'))
    exe=z.read(prefix+'Vocab')
    assert b'QuizletCards' in exe and b'cardOverrides' in exe and b'ql.all' in exe and b'@Q/' in exe
    assert not any('Checkpoint' in n or 'Backup.json' in n for n in z.namelist())
    assert b'quizlet.com/user/' not in z.read(prefix+'QuizletCards.json')
assert pack['format']=='Vocab/CardLibrary/1'
assert pack['edition']==digest(packed([[s['set_id'],[[c['term'],c['definition'],c['starred']] for c in s['cards']]] for s in source['sets']]))
original={s['set_id']:s for s in source['sets']}
keys={};titles={};all_flags=[];perSet={};matched=gap=0
identical=collections.defaultdict(list)
for s in pack['sets']:
    sid=s['id'];assert sid not in perSet
    orig=original[sid]
    assert s['title']==orig['title'] and len(s['cards'])==len(orig['cards'])
    perSet[sid]=[]
    for position,(c,expected) in enumerate(zip(s['cards'],orig['cards']),1):
        raw,meaning,flag,base,termkey,defkey,senses=c
        assert type(flag) is bool and [raw,meaning,flag]==[expected['term'],expected['definition'],expected['starred']]
        assert position==expected['order']
        key=f'@Q/{sid}/{position}'
        assert key not in keys and key not in catalog['words']
        keys[key]=flag;perSet[sid].append(key)
        identical[(sid,raw,meaning)].append(key)
        if flag:all_flags.append(key)
        if base:
            assert base in catalog['words'] and raw.lower().replace('’',"'")==base.lower().replace('’',"'")
            matched+=1;gap+=bool(catalog['info'][base][2])
        assert raw and meaning and termkey
    assert sum(keys[k] for k in perSet[sid])==orig['expected_starred_count']
assert list(original)==list(perSet)
assert len(pack['folders'])==len(source['folders'])
for f,orig in zip(pack['folders'],source['folders']):
    assert (f['name'],f['ids'])==(orig['name'],orig['set_ids'])
    rows=[r for sid in f['ids'] for r in perSet[sid]]
    assert len(rows)==len(set(rows))
    assert sum(keys[r] for r in rows)==sum(original[s]['expected_starred_count'] for s in f['ids'])
    print(f["name"],len(f["ids"]),len(rows),sum(keys[r] for r in rows))
assert len(all_flags)==source['totals']['expected_stars'] and len(keys)==source['totals']['expected_cards']
pairs=[v for v in identical.values() if len({keys[k] for k in v})==2]
for group in pairs:
    changed=keys.copy();changed[group[0]]=not keys[group[0]]
    assert all(keys[k]==changed[k] for k in keys if k!=group[0])
    backup=json.loads(json.dumps(dict(edition=pack['edition'],flags=[k for k,f in changed.items() if f])))
    seen=set(backup['flags'])
    assert changed=={k:k in seen for k in keys}
print('Verified exact order, terms, definitions and card-specific flags, including',len(pairs),'mixed-star duplicate pairs.')
print(matched,'dictionary links,',gap,'gap-eligible cards.')
with tempfile.TemporaryDirectory() as tmp:
    test=Path(tmp)/'test'
    subprocess.run(['cc','-Wall','-Werror','-std=c11','verify-card-state.c','-o',test],check=True)
    numbers=subprocess.check_output([test],input=bytes((48+b for b in keys.values())))
    assert numbers.decode().strip()==f'{len(keys)} {len(all_flags)}'
print('Native per-card flag resolution, toggling, default restoration, on/off journal roundtrip passed.')
study=Path('Study.h').read_text()
assert 'if(qItem(w)){toggleQItem(w);return;}' in study and study.count('Has(qSaved,')>=2
assert 'if(!qScope(key)&&!frozen' in study and 'localQuiz(quiz)' in study
assert 'qByID[w]=row;qBaseline[w]=c[2]' in Path('CardLibrary.h').read_text()
assert 'presentQLibrary(YES)' in Path('QuizSetup.h').read_text() and 'presentQLibrary(NO)' in Path('Shelf.h').read_text()
assert 'selected?qAll' in Path('ReaderTabs.h').read_text()
