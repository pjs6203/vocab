"""Validate the packaged executable, ad hoc code directory, offline content and sync bridge."""
from pathlib import Path
import plistlib,struct,json,hashlib,zipfile,os,sys,subprocess,re
from prepare import make
os.chdir(Path(__file__).resolve().parent)
file=Path('dist/Vocab-LC-1.4.3.ipa')
with zipfile.ZipFile(file) as z:
    assert not z.testzip()
    prefix='Payload/Vocab.app/'
    p=plistlib.loads(z.read(prefix+'Info.plist'))
    assert p['CFBundleIdentifier']=='app.vocab.transfer.native'
    assert p['CFBundleShortVersionString']=='1.4.3' and p['CFBundleVersion']=='19'
    assert p['UIDeviceFamily']==[1,2] and len(p['UISupportedInterfaceOrientations~ipad'])==4
    exe=prefix+p['CFBundleExecutable']
    assert (z.getinfo(exe).external_attr>>16)&0o111
    b=z.read(exe)
    assert not any(x.endswith(('.html','.js','.css')) for x in z.namelist())
    for f in p['UIAppFonts']:assert len(z.read(prefix+f))>500000
    data=json.loads(z.read(prefix+'catalog.json'))
    assert data==make()
    assert data['order']==list(data['words'])
    if prefix+'restore.json' in z.namelist():
        ids=json.loads(z.read(prefix+'restore.json'))
        assert all(type(i)==int and 0<=i<len(data['order']) for i in ids)
        terms=[data['order'][i] for i in ids]
        assert len(set(terms))==len(terms) and all(w in data['words'] for w in terms)
        print(len(terms),'unique offline favorites resolved')
    if not Path('Assets/vocab.json').exists():
        assert not any(data[k] for k in ('order','books','occ','words','info','aliases','notes','topics'))
        assert data['lists']=={'main':[], 'appendix':[]}
    if not os.getenv('VOCAB_QUIZLET_ZIP'):assert prefix+'QuizletCards.json' not in z.namelist()
    if not os.getenv('VOCAB_RESTORE'):assert prefix+'restore.json' not in z.namelist()
    for w,d in data['words'].items():
        assert len(d)==8 and d[0]==w and d[2] and all(isinstance(d[i],str) for i in range(5))
        blank=data['info'][w][2]
        if blank:assert '_____' in blank and w.lower() not in blank.lower()
    print('Word and resource checks passed',len(data['words']),'dictionary entries,',len(data['lists']['main']),'main,',len(data['lists']['appendix']),'appendix')
magic,cpu,sub,filetype,n,size,flags,res=struct.unpack_from('<8I',b)
assert magic==0xfeedfacf and cpu==0x100000c and filetype==2 and flags&0x200000
pos=32;libs=[];entry=sig=plat=0
for _ in range(n):
    cmd,length=struct.unpack_from('<II',b,pos)
    if cmd==12:libs.append(b[pos+24:pos+length].split(b'\x00')[0].decode())
    if cmd==0x32:plat,minimum=struct.unpack_from('<II',b,pos+8)
    if cmd==0x80000028:entry=struct.unpack_from('<Q',b,pos+8)[0]
    if cmd==0x1d:sig=struct.unpack_from('<I',b,pos+8)[0]
    pos+=length
assert pos==32+size and sig>entry>pos and plat==2 and minimum==0x100000
assert all(v.startswith(('/System/Library/Frameworks/','/usr/lib/')) for v in libs)
assert all(any(v.endswith('/'+name) for v in libs) for name in ['UIKit','Foundation','AVFoundation','WebKit'])
assert any(x.endswith('/AuthenticationServices') for x in libs)
assert '/usr/lib/libz.1.dylib' in libs
for selector in ('ASWebAuthenticationSession','initWithURL:callbackURLScheme:completionHandler:', 'presentationAnchorForWebAuthenticationSession:', 'setPresentationContextProvider:', 'setPrefersEphemeralWebBrowserSession:', 'sync.invalid/iphone?id=','_compress2','_uncompress'):
    assert selector.encode() in b,selector
assert 'CFBundleURLTypes' not in p
print('System login framework, callback methods, presentation anchor, compression and iPhone URL present')
assert b'\x00enabled\x00' not in b and b'isEnabled\x00' in b
assert b'sync.invalid' in b
assert not any(t in b for t in [b'OAI-Sites-Authorization',b'http.extraHeader',b'Bearer ',b'api_key'])
u32=lambda i:struct.unpack_from('>I',b,i)[0]
assert u32(sig)==0xfade0cc0
cd=sig+u32(sig+16)
assert u32(cd)==0xfade0c02 and u32(cd+12)&2
hashoff,slots,limit=u32(cd+16),u32(cd+28),u32(cd+32)
hs,ht,platform,log=struct.unpack_from('4B',b,cd+36)
assert ht==2 and hs==32 and limit==sig
ps=1<<log
assert slots==(limit+ps-1)//ps
for i in range(slots):
    ref=cd+hashoff+i*hs
    assert b[ref:ref+hs]==hashlib.sha256(b[i*ps:min((i+1)*ps,limit)]).digest()
print('iOS arm64 Mach-O, LC_MAIN, iOS 16, system libraries,',slots,'ad hoc SHA-256 pages verified')
assert b'evaluateJavaScript:completionHandler:' in b and b'callAsyncJavaScript:' not in b and b'vocab-sync-v2' in b
from tempfile import TemporaryDirectory
with TemporaryDirectory() as temp:
    navcheck=Path(temp)/'verify-navigation'
    subprocess.run(['cc','-std=c11','-O2','-Wall','-Werror','verify-navigation.c','-o',navcheck],check=True)
    subprocess.run([navcheck],check=True)
    tabcheck=Path(temp)/'verify-quizlet'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-quizlet.c','-o',tabcheck],check=True)
    def readtsv(value):
        from io import BytesIO
        fp=BytesIO(subprocess.run([tabcheck],input=value.encode(),stdout=subprocess.PIPE,check=True).stdout)
        rows=[];row=[]
        while head:=fp.readline():
            end,escaped,length=map(int,head.split())
            s=fp.read(length).decode()
            row.append((s.replace('""','"') if escaped else s).strip())
            if end!=9:
                if any(row):rows.append(row)
                row=[]
        if row:
            row.append('')
            if any(row):rows.append(row)
        return rows
    assert readtsv('\ufeffA1\t값 1, 값 2\r\n\r\n"X Y"\t"값 ""번호""\n두 번째 뜻"\r한국어\tEnglish')==[
        ['A1','값 1, 값 2'],['X Y','값 "번호"\n두 번째 뜻'],['한국어','English']]
    assert readtsv('A B\nB C\t새 단어\n')==[['A B'],['B C','새 단어']]
    assert readtsv('a\tb\tc\n\twrong\nend\t')==[['a','b','c'],['','wrong'],['end','']]
    full=[[w,data['words'][w][2]] for w in data['order']]
    def quote(x):return '"'+x.replace('"','""')+'"'
    assert readtsv('\r\n'.join('\t'.join(map(quote,pair)) for pair in full))==full
    print('Native Quizlet tokenizer passed for',len(full),'entries plus synthetic cases.')
    if len(sys.argv)==2:
        payload=json.loads(Path(sys.argv[1]).read_text())
        assert payload['format']=='Vocab/Quizlet/1' and payload['sets']
        for sample in payload['sets']:
            terms={row[0].lower() for row in readtsv(sample['text'])}
            marked={row[0].lower() for row in readtsv(sample['stars'])}
            assert marked<=terms
        print('External test input passed the native tokenizer.')
    reveal=Path(temp)/'verify-reveal'
    subprocess.run(['cc','-std=c11','-Wall','-Werror','verify-reveal.c','-o',reveal],check=True)
    subprocess.run([reveal],check=True)
    quizcheck=Path(temp)/'verify-quiz'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-quiz.c','-lm','-o',quizcheck],check=True)
    subprocess.run([quizcheck],check=True)
    padcheck=Path(temp)/'verify-pad'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-pad.c','-lm','-o',padcheck],check=True)
    subprocess.run([padcheck],check=True)
    phonecheck=Path(temp)/'verify-phone'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-phone.c','-lm','-o',phonecheck],check=True)
    subprocess.run([phonecheck],check=True)
    detailcheck=Path(temp)/'verify-detail'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-detail.c','-lm','-o',detailcheck],check=True)
    subprocess.run([detailcheck],check=True)
    displaycheck=Path(temp)/'verify-display'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-display.c','-o',displaycheck],check=True)
    subprocess.run([displaycheck],check=True)
    examplecheck=Path(temp)/'verify-example'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-example.c','-lm','-o',examplecheck],check=True)
    subprocess.run([examplecheck],check=True)
    ink=Path(temp)/'verify-ink'
    subprocess.run(['cc','-O2','-std=c11','-Wall','-Werror','verify-ink.c','-o',ink],check=True)
    subprocess.run([ink],check=True)
    dock=Path(temp)/'verify-dock'
    subprocess.run(['cc','-std=c11','-Wall','-Werror','verify-dock.c','-lm','-o',dock],check=True)
    subprocess.run([dock],check=True)
    exe=Path(temp)/'verify-session'
    subprocess.run(['cc','-std=c11','-Wall','-Werror','verify-session.c','-o',exe],check=True)
    subprocess.run([exe],check=True)
for name in ['UINavigationController','UISegmentedControl','UISwitch','UIStepper','UISelectionFeedbackGenerator','UIAccessibilityIsReduceMotionEnabled','interactivePopGestureRecognizer','transitionWithView:duration:options:animations:completion:','/signin-with-chatgpt']:
    assert name.encode() in b,name
assert '연동 응답 확인 필요 · M2' not in Path('Mobile.h').read_text()
assert 'Vocab-state-v1.json' in Path('Study.h').read_text()
print('Native UIKit navigation, controls, gesture, motion preference, gate detector and state file checks passed')
for method in ('UIGlassEffect','UICornerConfiguration','UIAccessibilityIsReduceTransparencyEnabled',
    'setInteractive:', 'capsuleConfiguration','setCornerConfiguration:','UIPanGestureRecognizer',
    'setPagingEnabled:', 'scrollViewDidScroll:', 'scrollViewDidEndScrollingAnimation:', 'dragDock:',
    'setContentOffset:animated:', 'setVerticalScrollIndicatorInsets:', 'setAccessibilityTraits:'):
    assert method.encode() in b,method
for bad in (b'snapshotViewAfterScreenUpdates:',b'_OBJC_CLASS_$_UIGlassEffect',b'_OBJC_CLASS_$_UICornerConfiguration'):
    assert bad not in b,bad
for symbol in ('CADisplayLink','targetTimestamp','setPreferredFrameRateRange:','advanceTab:', 'setTransform:',
        'UIScrollEdgeElementContainerInteraction','setScrollView:', 'addInteraction:', 'setEdge:',
        'animateWithDuration:delay:usingSpringWithDamping:initialSpringVelocity:options:animations:completion:'):
    assert symbol.encode() in b,symbol
assert any(v.endswith('/QuartzCore') for v in libs)
assert b'_OBJC_CLASS_$_UIScrollEdgeElementContainerInteraction' not in b
assert 'stepPage(&slide,dt)' in Path('TabStrip.h').read_text()
assert 'slideClock invalidate' in Path('TabStrip.h').read_text()
assert 'tabBlend(flight,slot,i)' in Path('TabStrip.h').read_text()
assert 'advanceTab:' in Path('main.m').read_text()
assert 'addInteraction:edge' in Path('Glass.h').read_text()
assert all(s in Path('main.m').read_text() for s in ['showMySets()', 'listMySets()', 'showType()', 'showReading()','filterTopics()'])
assert all(data['topics'][u] for u in data['units'].get('main502',[]))
print('Native tab timing, optional scroll edges, search and available topic labels checked in app and data.')
ui=''.join(x.read_text() for x in [Path('main.m'),*Path('.').glob('*.h')])
for sel in ('UIDocumentPickerViewController','documentPicker:didPickDocumentsAtURLs:', 'initForOpeningContentTypes:asCopy:', 'typeWithIdentifier:'):
    assert sel.encode() in b
assert any(lib.endswith('/UniformTypeIdentifiers') for lib in libs)
imports=Path('QuizletImport.h').read_text()
assert 'writeToFile:path atomically:YES' in imports and imports.index('writeToFile:path atomically:YES')<imports.index('db=next;')
assert 'queue[w]=@YES' in imports and 'if(builtIn(w))queue[w]' in imports
assert all('if(canUpload(k))' in Path(f).read_text() for f in ['Mobile.h','SystemLogin.h'])
assert 'if(!builtIn(w)||On(pending[w]))' in Path('Mobile.h').read_text()
assert 'if(imported(book)||incoming' in ui and 'localQuiz(quiz)' in ui
assert 'Vocab/Quizlet/1' in Path('Quizlet-to-Vocab.html').read_text() and 'Vocab/Quizlet/1' in imports
assert 'localRows[key]' in ui and 'frozen' in ui and 'quizSet(cfg)' in ui
print('Picker ABI, import confirmation, atomic storage, local quiz and favorite sync separation checked in source and executable.')
assert '즐겨찾기' in ui and '별표' not in ui
assert '즐겨찾기'.encode('utf-16-le') in b and '별표'.encode('utf-16-le') not in b
assert 'freezeReader(' not in ui and 'snapshots[v.tag-401]' in ui
assert all(k in ui for k in ('@"stars"', '@"Vocab-state-v1.json"', '@"pending"', '@"restore101"'))
print('Pager, dock gesture, optional glass APIs, accessibility fallbacks and favorite labels checked')
for sel in ('renderInContext:', 'setMenu:', 'setShowsMenuAsPrimaryAction:', 'menuWithTitle:children:',
            'actionWithTitle:image:identifier:handler:', '_CGBitmapContextCreate', '_CGBitmapContextCreateImage'):
    assert sel.encode() in b,sel
for text in ('골라 봐','골라봐','알맞은 뜻을','정답이야','할까?', '이야"', '했어', '눌러 줘', '있어요','해 줘','그대로 남아'):
    assert text not in ui and text.encode('utf-16-le') not in b,text
for text in ('출제 범위','문항 수','시간 제한','문제 유형','채점 방식','세부 설정','동기화 및 백업','정답'):
    assert text.encode('utf-16-le') in b,text
assert 'static void fog(' not in ui and 'UIBlurEffect' not in Path('Mask.h').read_text()
assert ui.count('mountMask(body,')==1 and 'mountMask(txt,' in ui and 'mountMask(review,' in ui
assert 'if(!quizRevealed()){flip();return;}' in ui and 'if(minutes)cfg[@"timed"]=@YES;' in ui
for word in ('moreQuiz','scope','sync','minutes','count','units'):
    assert ('push(@"'+word+'")') in ui and ('EQ(page,@"'+word+'")') in ui
assert 'box(0,t,width,edge-t) style:0' in ui and 'column.clipsToBounds=NO;' in ui
assert 'if(allowInk)v.clipsToBounds=NO;' in ui and 'parent.clipsToBounds=YES;' in ui
assert 'box(f.origin.x-pad,f.origin.y-pad,w,h)' in ui
print('Full-width readers and quiz windows with padded text layers verified in source.')
print('Text masking, answer reveal, native menus, quiz routes and localized labels verified in source and binary.')
play=Path('QuizPlay.h').read_text()
assert play.count('mountQuizHeader(i,mask,vis,flip);')==1
assert play.count('@"speaker.wave.2"')==1 and 'sound(' not in play
assert 'speak(face(quizSet(config),target(q)))' in play
assert 'QSoundTag].hidden=!canPronounce(askMeaning,graded)' in play
assert 'mountQuizHeader(' not in play.split('static void pickAnswer(',1)[1].split('static VButton *headerIcon(',1)[0]
assert 'usable-48' not in play and 'box(0,pos,usable,h)' in play
assert '발음 듣기'.encode('utf-16-le') in b
mask=Path('Mask.h').read_text()
reader=Path('ReaderTabs.h').read_text()
entry=reader.split('static void revealWord(',1)[1].split('static void refreshBookmarks(',1)[0]
flip=play.split('static void flipQuizMask(',1)[1].split('static void pickAnswer(',1)[0]
change=mask.split('static void showMaskContent(',1)[1].split('static VMaskControl *mountMask(',1)[0]
results=Path('main.m').read_text().split('control=mountMask(review,',1)[1].split('control.tag=tag;',1)[0]
assert b'reloadRowsAtIndexPaths:withRowAnimation:' not in b
assert b'tableView:willDisplayCell:forRowAtIndexPath:' in b and b'VMaskControl' in b
for block in (change,entry,flip,results):
    assert not any(t in block for t in ('render(', 'dissolve(', 'reload', 'redraw(', 'card(', 'contentOffset', 'setContentOffset:', 'softenText(', 'removeFromSuperview', 'clear(', 'quizPrompt(', 'layoutIfNeeded', 'addSubview:'))
assert 'indexPathsForVisibleRows' in entry and 'cellForRowAtIndexPath:path' in entry and 'revealInside(' in entry
assert 'setWordMask(cell.contentView,term,opened[i],NO)' in ui
assert 'retainPrompt=adding&&!gap' in play and 'if(adding&&vis)fadeIn(detail)' in play
assert 'paintChoices(i,open)' in flip and 'revealInside([scroll viewWithTag:QPromptTag]' in flip
assert 'showMaskContent(' in results and 'UIViewAnimationOptionBeginFromCurrentState' in change
assert 'sharp.alpha=target.sharp;haze.alpha=target.haze;' in change and 'completion:nil' in change
assert 'UIAccessibilityIsReduceMotionEnabled()' in change and 'sharp.accessibilityElementsHidden=!target.interactive' in change
print('Reader, quiz and result reveal paths checked for in-place updates without row reloads, new rasters or scrolling.')
choiceHandler=play.split('static void pickAnswer(',1)[1].split('static void play(',1)[0]
assert 'paintChoices(i,YES)' in choiceHandler and 'quizPrompt(i,YES,flip)' in choiceHandler
assert not any(x in choiceHandler for x in ('redraw();','render();','quizLayout(','quizFooter(','clear(root)'))
assert 'Str term=target(question(i));' in play and 'star(term);selection();paintQuizStar();' in play
assert 'if(builtIn(term))[app syncNow]' in play
assert 'if(!acceptQuizInput(i))return;' in play and 'if(!liveQuestion(i))return NO;' in Path('PadInput.h').read_text()
assert 'scroll=scroller(box(surface.promptX,l.promptY,surface.promptWidth,l.promptHeight))' in play
assert 'list=scroller(box(surface.answersX,l.choicesY,usable,l.choicesHeight))' in play
assert 'layoutForSurface(surface,top,bottom,measured)' in play and 'left=surface.answersX' in play
assert 'surface.pad?geometry.y-9:height' in reader and 'surface.readerWidth' in reader
assert 'box(bodyX,start,textWidth,t)' in ui and 'split?mx(0,f.origin.x-bleed)' in ui
assert 'padSetup(available,n,start)' in ui and 'scroll=form;usable=saved' in ui
for selector in ('pressesBegan:withEvent:', 'keyCode', 'modifierFlags', 'isFirstResponder','sendActionsForControlEvents:', 'userInterfaceIdiom', 'presentedViewController','UIDevice'):
    assert selector.encode() in b,selector
# Check real selector names in the Mach-O. Substring matching fails here
# because the setter and the getter use different Objective-C names.
cursor=32
selectors=set()
for _ in range(struct.unpack_from('<I',b,16)[0]):
    command,size=struct.unpack_from('<II',b,cursor)
    if command==0x19:  # LC_SEGMENT_64
        for j in range(struct.unpack_from('<I',b,cursor+64)[0]):
            section=cursor+72+80*j
            if b[section:section+16].rstrip(b'\0')==b'__objc_methname':
                length,offset=struct.unpack_from('<QI',b,section+40)
                selectors.update(b[offset:offset+length].split(b'\0'))
    cursor+=size
for suffix in ('Hidden','Enabled','UserInteractionEnabled','Dragging','Decelerating','On'):
    getter=('is'+suffix).encode()
    wrong=(suffix[0].lower()+suffix[1:]).encode()
    assert getter in selectors and wrong not in selectors,(getter,wrong)
assert b'setHidden:' in selectors
print('Packaged UIKit getters verified, including isHidden for iPad shortcut routing.')
keyinput=Path('PadInput.h').read_text()
assert 'case StudyChoose:pickAnswer(i,key-StudyOne' in keyinput
assert 'if(!playableQuiz(data))' in ui and 'playableQuiz(db[@"quiz"])' in ui
assert 'indexSets();attach();' in ui and 'if(!deck||Int(progress[@"end"])' in ui
assert 'if(EQ(page,@"play"))paintQuizStar();' in ui
assert '[target isHidden]' in keyinput and '[cursor isHidden]' in keyinput
assert '[view isKindOfClass:[VButton class]]' in keyinput and 'view.window!=root.window' in keyinput
assert 'case StudyPronounce:triggerStudyButton(root,QSoundTag)' in keyinput
assert 'case StudyFavorite:triggerStudyButton(root,QFavoriteTag)' in keyinput
assert 'triggerStudyButton(entry,991)' in keyinput and 'triggerStudyButton(scroll,991)' in keyinput
assert all(test in keyinput for test in ('!searchOpen','!moving','!app.presentedViewController','!navigation.transitionCoordinator','!systemActive','expired()', 'case StudyConfirm:submit()'))
assert 'studyKey(key.keyCode,key.modifierFlags)' in ui and 'super pressesBegan:' in ui
assert '키보드 단축키'.encode('utf-16-le') in b
print('iPad two-pane reader, setup and quiz, responder guards, physical key and touch paths verified in source/binary.')
assert 'if(On(c[@"examples"])&&[d[3] length])' in play and 'if(graded)' in play
assert 'if(instant)' in choiceHandler and 'quizNextTitle(i)' in choiceHandler
print('In-place choice updates, independent prompt, grading modes and bottom favorite control verified in source.')
main=Path("main.m").read_text()
phone=Path("PhoneReader.h").read_text()
pfont=Path("PhoneType.h").read_text()
assert 'if(!surface.pad)return phoneCard(p,row,full,visibleWords);' in main
assert 'surface.pad?surface.readerX-1:0,usable=surface.pad?surface.readerWidth:width' in main
assert 'phoneTitle(c,tight,title.width,title.height,first,pos.width,pos.height)' in phone
assert 'sound(p,w,c.soundX,layout.actionY)' in phone and 'starIcon(p,w,c.starX,layout.actionY)' in phone
assert 'phoneText(p,part,' in phone and 'line(body,local?row[2]:d[2]' in phone
assert 'phoneGroup(span,top' in phone and 'detail(term,w)' in phone
assert 'setWordMask(p,w,visibleWords,NO)' in phone and 'body->textHeight=textHeight' in phone
assert all(x not in phone for x in ('reloadData', 'render();', 'redraw();', 'touch(@', 'save();', 'star(w);'))
assert 'readingType(surface.pad,' in pfont and 'if(!surface.pad)' in pfont
assert b'phoneExactType' in b and 'updatePreview()' in Path('Appearance.h').read_text()
print('Phone-only B layout routing, linked related terms, data references, existing mask and favorite controls verified.')
detail=Path('WordDetail.h').read_text()
prefs=Path('Appearance.h').read_text()
assert 'starIcon(parent,w,c.starX,layout.actionY)' in detail and 'sound(parent,w,c.soundX,layout.actionY)' in detail
assert 'qByID[w][1]' in detail and 'Str term=canonical(w);' in detail and 'localDefs[key][term]' in detail
assert 'spelling(previous)' in detail and 'canonical(previous)' in detail
assert 'sourceGroups(occ[term])' in detail and 'gotoReader(o[0],o[1],o[2],term)' in detail
assert 'if(!Has(group,item))Add(group,item)' in detail and 'Str meaning=trim(item[3]);' in detail
assert 'detail(term,w)' in detail and 'index=selectedRelation(' in detail and 'detailTrail[detailTrail.count-1]' in detail
assert 'clear(list);' in detail and 'clear(scroll)' not in detail and 'clear(root)' not in detail
assert all(x not in detail for x in ('reloadData','redraw();','render();','touch(@','save();'))
assert 'if(!surface.bookColumns){compactSettings();return;}' in prefs
assert 'if(!EQ(page,@"type")&&!padPref(PrefType))return;' in prefs and 'importRows().tag=PrefAction' in prefs
assert 'refreshPadAccount();' in main and 'if(!padPref(PrefSync)||scroll.tag!=PrefPanel)return;' in prefs
assert 'prefIndex=i;selection();preferenceSelection();drawPreferencePane(YES);' in prefs
assert 'if(sender.tag==4&&importing())' in main and imports.count('!importing()')==2
assert b'Vocab 1.4.3' in b and '교재 위치'.encode('utf-16-le') in b
routes={(key,r[1],r[0]) for key,values in data['lists'].items() for r in values}
total=0
groups=0
for w,values in data['occ'].items():
    order={}
    for value in values:
        mode,book,unit,meaning=value
        bucket=order.setdefault(meaning.strip(),[])
        if value not in bucket:bucket.append(value)
        assert (mode+book,unit,w) in routes
    assert {tuple(r) for grp in order.values() for r in grp}==set(map(tuple,values))
    total+=sum(map(len,order.values()))
    groups+=len(order)
    assert all(k in data['words'] for a in data['words'][w][5:8] for k in a)
print('Catalog grouping model checked',total,'unique book references in',groups,'groups. Source paths, segmented relations, pane updates and controls verified statically.')
controls=Path('Controls.h').read_text()
studytext=Path('Study.h').read_text()
for title,key in [('영어 예문','example'),('예문 해석','translation'),('유의어','synonyms'),('혼동어','confusables'),('같은 주제','topics')]:
    assert f'toggle(@"{title}",opt,@"{key}");' in prefs
    assert f'@"{key}":@YES' in studytext and reader.count(f'@"{key}"')>=2
assert 'setOption(key,sender.on)' in controls and 'setOption(key,!On(opt[key]))' in reader
assert 'translation.enabled=sender.on;' in controls and 'sw.enabled=On(opt[@"example"]);' in controls
assert 'readerDisplayMenu(i)' in reader and 'if(maskChanged||resizedText)' in reader
assert 'opt=db[@"opt"];normalizeRelations();' in studytext
assert 'if(On(opt[@"confusables"]))' in prefs and 'if(On(opt[@"synonyms"]))' in prefs
for src in [main,Path('PhoneReader.h').read_text()]:
    assert 'if(!visibleRelation(d,g))continue;' in src
    assert 'On(opt[@"related"])' not in src
print('Display settings, menu state, preview, phone and tablet reader integration verified in source.')
example=Path('ExampleText.h').read_text()
assert 'if(!english.length)return start;' in example
assert 'if(translation.length)end=line(' in example and 'if(parent)exampleRule(' in example
assert 'rule.userInteractionEnabled=NO' in example and 'rule.accessibilityElementsHidden=YES' in example
assert '[accent colorWithAlphaComponent:.65]' in example and 'end-start,surface.bookColumns' in example
assert mask.index('if(v.tag==VExampleRule)return;')<mask.index('v.backgroundColor=[UIColor clearColor]')
for source in (phone,main):
    assert 'exampleText(body,d[3],(full||On(opt[@"translation"]))?d[4]:nil' in source
    assert 'if([d[3] length]&&(full||On(opt[@"example"])))' in source
    assert source.index('exampleText(body,')<source.index('body->textHeight=textHeight;')
assert 'exampleText(parent,d[3],d[4]' in detail and 'exampleText(sample,' in prefs
assert 'exampleText(review,W[w][3],W[w][4]' in main and main.index('exampleText(review,')<main.index('mountMask(review,')
assert play.index('exampleText(prompt,I[w][2]')<play.index('mountMask(prompt,')
assert play.index('if(graded){')<play.index('exampleText(detail,d[3]')<play.index('mountMask(detail,')
assert 'exampleText(' not in play.split('static void paintChoices(',1)[1]
assert 'exampleText(' not in change+entry+flip+results
print('Shared example treatment in both readers, detail, gap prompt, answer, review and previews verified in source.')
motion=Path("Motion.h").read_text()
style=main.split('static void styleFavorite(',1)[1].split('static void speak(',1)[0]
quizstar=play.split('static void paintQuizStar(',1)[1].split('VButton *next=',1)[0]
for block in [style,quizstar]:
    assert not any(x in block for x in ('redraw(', 'render(', 'dissolve(', 'reloadData', 'layoutIfNeeded','clear(', 'removeFromSuperview','setContentOffset:','mountMask('))
assert main.count('starIcon(')==3 and 'starIcon(scroll,w,usable-40,y);' in main
assert 'styleFavorite(sender,w)' in style and 'if(self.favoriteKey)' in main
assert 'updateVisibleStars(scroll)' in motion and 'if(removed&&navigation.topViewController==dest)' in motion
assert motion.index('popViewControllerAnimated:') < motion.index('restorePage(dest,NO)')
assert 'backSource&&backSource==root' in motion and 'navDecision(' in motion
assert 'setWordMask(' in reader and 'resizedText' in reader
assert 'if(!control&&enabled)' in main and 'if(maskChanged)' in reader
assert 'if(EQ(key,@"example"))dissolve' not in Path('Controls.h').read_text()
assert 'redraw(' not in main.split('static void showPicker(void){',1)[1].split('static BOOL expired',1)[0]
for token in (b'insertRowsAtIndexPaths:withRowAnimation:', b'deleteRowsAtIndexPaths:withRowAnimation:', b'performWithoutAnimation:', b'animateAlongsideTransition:completion:',b'isCancelled',b'finishNavigation',b'VDefinition'):
    assert token in b,token
for f in ['Mobile.h','SystemLogin.h']:
    account=Path(f).read_text()
    assert 'refreshAccountUI()' in account and 'redraw()' not in account
assert 'SettingsSyncRow' in main and 'SettingsSyncLabel' in main
assert 'box(mx(0,left-16),top,58,50)' in main
print('Favorite button paths across reader, detail/compare, quiz, review and per-card library checked. In-place mask and unit filters verified.')
script=Path('Mobile.h').read_text().split('Str script=@"',1)[1].split('";',1)[0]
harness="""const assert=require('node:assert/strict');
const read=(location,document)=>{return SCRIPT};
const origin='https://sync.invalid',pathname='/mobile';
const out={v:2,stars:['A1','C3'],ack:[],study:{ok:false}};
const doc={getElementById:id=>id==='vocab-sync-v2'?{textContent:JSON.stringify(out)}:null};
assert.equal(read({origin:'https://example.org',pathname},doc),'');
assert.equal(read({origin,pathname:'/'},doc),'');
const login={title:'Sign in required',getElementById:()=>null,links:[
  {origin:'https://chatgpt.com',pathname:'/'},
  {origin,pathname:'/signin-with-chatgpt',search:'?return_to=%2Fmobile',textContent:'Continue with ChatGPT'}
]};
assert.equal(read({origin,pathname},login),'@signin');
assert.equal(read({origin,pathname},{...login,title:'로그인이 필요합니다'}),'@signin');
assert.equal(read({origin,pathname},{...login,links:[]}),'@signin');
assert.equal(read({origin,pathname},{getElementById:()=>null}),'@intermediate');
assert.equal(read({origin,pathname},{getElementById:()=>null,links:[{origin:'https://example.org',pathname:'/signin-with-chatgpt'}]}),'@intermediate');
const explicit={getElementById:()=>({textContent:JSON.stringify({v:2,error:'login'})})};
assert.equal(JSON.parse(read({origin,pathname},explicit)).error,'login');
assert.equal(read({origin:'https://example.org',pathname},login),'');
assert.deepEqual(JSON.parse(read({origin,pathname},doc)),out);
assert.deepEqual(JSON.parse(read({origin,pathname:'/mobile/'},doc)),out);
console.log('DOM fixtures passed for observed sign-in gate, localized sign-in, expired session, partial data, missing marker, origins and paths');
"""
subprocess.run(['node','-e',harness.replace('SCRIPT',script)],check=True)
print('SHA-256',hashlib.sha256(file.read_bytes()).hexdigest())
