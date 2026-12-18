from pathlib import Path
import re,json
from collections import defaultdict
def norm(w):
    return re.sub('[^가-힣ㄱ-ㅎㅏ-ㅣa-z0-9]','',w.lower())
def gap(w,en,ko):
    if w.lower() in ko.lower():return ''
    z=re.sub(r'(?<![a-z])'+re.escape(w)+r'(?![a-z])','_____',en,flags=re.I)
    return z if z!=en and w.lower() not in z.lower() and re.search('[a-zA-Z]',z) else ''
def make():
    source=Path('Assets/vocab.json')
    if source.is_file():
        data=json.loads(source.read_text(encoding='utf-8'))
    else:
        data={'words':[], 'sources':{}, 'topics':{}, 'notes':{}, 'aliases':{}}
    words={a[0]:a for a in data['words']}
    books=list(data['sources'])
    lists,units,occ={},{},defaultdict(list)
    for m in (0,1):
        key=['main','appendix'][m]
        total={}
        for b in books:
            rows=data['sources'][b][m]
            target=key+b
            units[target]=sorted(set(str(c) for w,c,v in rows),key=str if m else int)
            entries=[]
            for w,c,v in rows:
                assert w in words
                total.setdefault(w,[w,'',''])
                occ[w].append([key,b,str(c),v or words[w][2]])
                entries.append([w,str(c),v])
            lists[target]=sorted(entries,key=lambda u:norm(u[0])) if m else entries
        lists[key]=sorted(total.values(),key=lambda r:norm(r[0])) if m else list(total.values())
    info={}
    for w,d in words.items():
        meanings=[d[2]]+[r[3] for r in occ[w]]
        senses=set()
        for v in meanings:
            senses.add(norm(v))
            senses.update(norm(re.sub(r'\([^)]*\)|\[[^]]*\]','',t)) for t in re.split('[,;/·]',v))
        senses.discard('')
        info[w]=[norm(w),' '.join(dict.fromkeys(map(norm,meanings))),gap(w,d[3],d[4]),sorted(senses),[r[2] for r in occ[w] if r[0]=='main' and r[1]=='502']]
        assert all(t in words for g in d[5:] for t in g)
    return dict(order=list(words),books=books,lists=lists,units=units,occ=occ,words=words,info=info,topics=data['topics'],notes=data['notes'],aliases={norm(k):norm(v) for k,v in data['aliases'].items()})
if __name__=='__main__':
    c=make()
    print(len(c['words']),len(c['lists']['main']),len(c['lists']['appendix']),sum(bool(x[2]) for x in c['info'].values()))
    Path('catalog.json').write_text(json.dumps(c,ensure_ascii=False,separators=(',',':')))
