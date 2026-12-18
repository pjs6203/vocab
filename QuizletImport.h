#import "QuizletTSV.h"
// Only user-supplied text is read. No Quizlet credentials or network requests.
static Str importTitle=@"",importTerms=@"",importFlags=@"";
static Arr importBundle;
static BOOL readingStars=NO,reverseImport=NO;
static Map problem(Str why){return @{@"error":why};}
static BOOL qText(id s){return [s isKindOfClass:[NSString class]];}
static Str qFold(Str s){
    s=[trim(s) stringByReplacingOccurrencesOfString:@"\u00a0" withString:@" "];
    s=[s stringByReplacingOccurrencesOfString:@"’" withString:@"'"];
    while([s containsString:@"  "])s=[s stringByReplacingOccurrencesOfString:@"  " withString:@" "];
    return s.lowercaseString;
}
static Str qField(QZReader r,QZField part){
    Str s=[[NSString alloc]initWithBytes:r.p+part.start length:(NSUInteger)part.length encoding:NSUTF8StringEncoding];
    if(part.quoted)s=[s stringByReplacingOccurrencesOfString:@"\"\"" withString:@"\""];
    return trim(s);
}
static Map qCards(Str text,BOOL flags){
    NSData *src=[text dataUsingEncoding:NSUTF8StringEncoding];
    QZReader r=qzReader(src.bytes,(long)src.length);
    List rows=ListNew();long lineNo=0;
    while(r.at<r.n)@autoreleasepool{
        lineNo++;
        QZField a=qzNext(&r);Str w=qField(r,a),def=@"";
        if(a.delimiter=='\t'){
            QZField b=qzNext(&r);def=qField(r,b);
            if(b.delimiter=='\t')return problem(F(@"%ld행에 열이 너무 많습니다. 단어와 뜻 사이에만 탭을 사용하십시오.",lineNo));
        }
        if(!w.length&&!def.length)continue;
        if(!w.length||(!flags&&!def.length))
            return problem(F(@"%ld행을 확인하십시오. 단어와 뜻은 탭, 카드는 줄바꿈으로 구분합니다.",lineNo));
        if(w.length>512||def.length>12000||[w containsString:@"\n"]||[w containsString:@"\r"]||[w containsString:@"\t"])
            return problem(F(@"%ld행의 단어 또는 뜻이 너무 길거나 잘못 구분되었습니다.",lineNo));
        if(rows.count>=15000)return problem(@"한 번에 카드 15,000개까지 가져올 수 있습니다.");
        if(reverseImport&&def.length){
            if(def.length>512||[def containsString:@"\n"]||[def containsString:@"\r"]||[def containsString:@"\t"])
                return problem(F(@"%ld행의 영단어를 확인하십시오.",lineNo));
            [rows addObject:@[def,w]];
        }else [rows addObject:@[w,def]];
    }
    if(!rows.count&&!flags)return problem(@"가져올 단어와 뜻이 없습니다.");
    return @{@"rows":rows};
}
static Map qEnvelope(Str raw){
    if(raw.length>6000000)return problem(@"파일을 600만 자 이하로 나누십시오.");
    if(![trim(raw) hasPrefix:@"{"])return @{@"text":raw};
    id bundle=json([raw dataUsingEncoding:NSUTF8StringEncoding]);
    if(![bundle isKindOfClass:[NSDictionary class]]||!EQ(bundle[@"format"],@"Vocab/Quizlet/1")||
        ![bundle[@"sets"] isKindOfClass:[NSArray class]]||!Count(bundle[@"sets"])||Count(bundle[@"sets"])>300)
        return problem(@"Vocab용 세트 파일을 확인하십시오.");
    for(id s in bundle[@"sets"]){
        if(![s isKindOfClass:[NSDictionary class]]||!qText(s[@"name"])||!qText(s[@"text"])||!qText(s[@"stars"]))
            return problem(@"세트 이름, 전체 카드, 즐겨찾기 목록을 확인하십시오.");
    }
    return @{@"sets":bundle[@"sets"]};
}
static void qIndex(Dict lookup,Str w){
    Str key=qFold(w),prior=lookup[key];
    lookup[key]=prior&&!EQ(prior,w)?@"":w;
}
static Str qResolve(Dict lookup,Str word){
    if(W[word])return word;
    Str key=qFold(word),hit=lookup[key];
    if(hit.length)return hit;
    if(!hit)lookup[key]=word;
    return word;
}
// A plan contains only new objects. Canceling or rejecting any row cannot
// modify a stored set, its favorites or a running quiz.
static Map planSets(Arr sources){
    Dict lookup=DictNew(),byName=DictNew();
    for(Str w in W)if(!qItem(w))qIndex(lookup,w);
    List sets=[db[@"imports"] mutableCopy]?:ListNew(),preview=ListNew(),flags=ListNew();
    for(long i=0;i<Count(sets);i++)byName[qFold(sets[i][@"name"])]=@(i);
    NSMutableSet *seen=[NSMutableSet new],*seenStars=[NSMutableSet new];
    NSSet *oldStars=[NSSet setWithArray:stars];
    long totalCards=0,added=0,duplicates=0,starCount=0,unknown=0;
    for(Map source in sources)@autoreleasepool{
        Str title=trim(source[@"name"]),key=qFold(title);
        if(!key.length||title.length>100||[title containsString:@"\n"])return problem(@"세트 이름은 1~100자로 입력하십시오.");
        if(Has(seen,key))return problem(F(@"‘%@’ 세트 이름이 중복됩니다.",title));
        [seen addObject:key];
        Map data=qCards(source[@"text"],NO),marked=qCards(source[@"stars"],YES);
        if(data[@"error"]||marked[@"error"])return problem(F(@"%@ · %@%@",title,data[@"error"]?@"":@"즐겨찾기 ",data[@"error"]?:marked[@"error"]));
        totalCards+=Count(data[@"rows"]);
        if(totalCards>15000)return problem(@"파일을 카드 15,000개 이하로 나누십시오.");
        NSNumber *position=byName[key];Map previous=position?sets[Int(position)]:nil;
        Str ident=previous[@"id"]?:F(@"qz-%@",[NSUUID UUID].UUIDString);
        List cards=[previous[@"cards"] mutableCopy]?:ListNew();
        Dict locations=DictNew(),incomingWords=DictNew(),senses=DictNew();
        for(long j=0;j<Count(cards);j++){
            Arr existing=cards[j];locations[existing[0]]=@(j);
            senses[existing[0]]=[(existing.count>3?existing[3]:@[existing[2]]) mutableCopy];
        }
        long delta=0;
        for(Arr pair in data[@"rows"]){
            Str raw=pair[0],def=pair[1];
            if([raw hasPrefix:@"@Q/"])return problem(@"이 표기는 카드 식별자에 사용됩니다.");
            Str w=qResolve(lookup,raw);
            qIndex(incomingWords,w);
            if(!locations[w]){
                locations[w]=@(Count(cards));senses[w]=ListNew();
                [cards addObject:@[w,raw,def]];added++;delta++;
            }
            List meanings=senses[w];long j=Int(locations[w]);
            if(!Has(meanings,def)){
                Add(meanings,def);
                Str joined=[meanings componentsJoinedByString:@"\n"];
                if(joined.length>12000)return problem(F(@"‘%@’의 뜻이 너무 깁니다.",w));
                cards[j]=@[w,cards[j][1],joined,meanings];
            }else duplicates++;
        }
        NSMutableSet *seenHere=[NSMutableSet new];long count=0;
        for(Arr pair in marked[@"rows"]){
            Str raw=pair[0],w=locations[raw]?raw:incomingWords[qFold(raw)];
            if(!w.length||!locations[w])return problem(F(@"%@ · 즐겨찾기의 ‘%@’ 단어가 이 세트에 없습니다. 전체 목록과 즐겨찾기가 같은 세트인지 확인하십시오.",title,raw));
            if(Has(seenHere,w))continue;
            [seenHere addObject:w];count++;
            if(!Has(seenStars,w)){
                [seenStars addObject:w];starCount++;
                if(!Has(oldStars,w)){Add(flags,w);if(!builtIn(w))unknown++;}
            }
        }
        Map saved=@{@"id":ident,@"name":title,@"cards":cards};
        if(position)sets[Int(position)]=saved;else Add(sets,saved);
        [preview addObject:@{@"title":title,@"key":ident,@"count":@(Count(cards)),@"added":@(delta),@"stars":@(count),@"merge":@(position!=nil),@"sample":data[@"rows"][0],@"all":@(count>0&&count==Count(cards))}];
    }
    return @{@"sets":sets,@"preview":preview,@"added":@(added),@"duplicates":@(duplicates),@"flags":flags,@"marked":@(starCount),@"unknown":@(unknown),@"input":@(totalCards)};
}
static void clearImport(void){reverseImport=NO;importBundle=nil;importTerms=@"";importFlags=@"";importTitle=@"";}
static Str suggestedName(void){
    long i=Count(db[@"imports"])+1;
    for(;;i++){
        Str s=F(@"Quizlet %ld",i);BOOL unique=YES;
        for(Map set in db[@"imports"])if(EQ(qFold(set[@"name"]),qFold(s)))unique=NO;
        if(unique)return s;
    }
}
static void openImport(void){clearImport();push(@"import");}
static void acceptText(Str raw,Str filename,BOOL onlyStars){
    if(!importing())return;
    if(!raw.length){message(@"UTF-8 텍스트를 확인하십시오.");return;}
    Map envelope=qEnvelope(raw);
    if(envelope[@"error"]){message(envelope[@"error"]);return;}
    if(envelope[@"sets"]){
        if(onlyStars){message(@"전체 세트에서 파일을 여십시오.");return;}
        clearImport();importBundle=envelope[@"sets"];
    }else{
        if(onlyStars)importFlags=raw;
        else{
            if(importBundle||(!EQ(importTerms,raw)&&importTerms.length))importFlags=@"";
            importBundle=nil;importTerms=raw;
            if(!importTitle.length&&filename.length)importTitle=filename;
        }
    }
    redraw();
}
static void chooseImport(BOOL flags){
    readingStars=flags;
    UIDocumentPickerViewController *picker=[[UIDocumentPickerViewController alloc]
        initForOpeningContentTypes:@[[UTType typeWithIdentifier:@"public.text"],[UTType typeWithIdentifier:@"public.json"]] asCopy:YES];
    picker.delegate=app;
    [navigation.topViewController presentViewController:picker animated:YES completion:nil];
}
static void importFile(NSURL *url){
    if(!url||!importing())return;
    NSData *bytes=[NSData dataWithContentsOfFile:url.path];
    if(!bytes.length||bytes.length>25000000){message(@"파일 크기와 형식을 확인하십시오.");return;}
    Str raw=[[NSString alloc]initWithData:bytes encoding:NSUTF8StringEncoding];
    const unsigned char *data=bytes.bytes;
    if(bytes.length>=2&&((data[0]==255&&data[1]==254)||(data[0]==254&&data[1]==255)))
        raw=[[NSString alloc]initWithData:bytes encoding:10];
    acceptText(raw,url.lastPathComponent.stringByDeletingPathExtension,readingStars);
}
static void commitSets(Map plan){
    List merged=[stars mutableCopy];Dict queue=[pending mutableCopy];
    NSMutableSet *added=[NSMutableSet new];for(Str term in stars)[added addObject:term];
    for(Str w in plan[@"flags"])if(!Has(added,w)){
        Add(merged,w);[added addObject:w];if(builtIn(w))queue[w]=@YES;
    }
    Dict next=[db mutableCopy];next[@"stars"]=merged;next[@"pending"]=queue;next[@"imports"]=plan[@"sets"];
    NSData *payload=encode(next);
    if(!payload||![payload writeToFile:path atomically:YES]){message(@"저장 공간을 확인하십시오. 기존 기록은 유지됩니다.");return;}
    db=next;indexSets();attach();changed=YES;writeOK=YES;
    quizDirty=YES;quizContext=nil;previousStars=nil;
    Str key=plan[@"preview"][0][@"key"];
    clearImport();gotoReader(@"main",key,@"",@"");[app syncNow];
}
static void importSource(BOOL onlyStars){
    double pad=insetRow(52);
    Str text=onlyStars?importFlags:importTerms;
    Str title=onlyStars?@"즐겨찾기":@"전체 세트";
    BOOL filled=text.length||(!onlyStars&&importBundle);
    label(scroll,title,16,NO,ink,box(pad,y,usable-2*pad-169,52));
    double start=usable-pad-163;
    VButton *p=button(scroll,@"붙여넣기",box(start,y,87,52),accent,nil,15,^{
        acceptText([UIPasteboard generalPasteboard].string,@"",onlyStars);
    });
    p.accessibilityLabel=F(@"%@ 붙여넣기",title);
    button(scroll,@"파일",box(start+87,y,54,52),accent,nil,15,^{chooseImport(onlyStars);}).accessibilityLabel=F(@"%@ 파일 선택",title);
    if(filled)icon(scroll,@"xmark.circle.fill",F(@"%@ 지우기",title),usable-pad-29,y+5,muted,^{
        if(onlyStars)importFlags=@"";
        else{reverseImport=NO;importTerms=@"";importBundle=nil;importFlags=@"";}
        redraw();
    });
    y+=52;
}
static Str quoteCell(Str s){
    return F(@"\"%@\"",[s stringByReplacingOccurrencesOfString:@"\"" withString:@"\"\""]);
}
static void copySets(void){
    List out=ListNew();NSSet *marked=[NSSet setWithArray:stars];
    for(Map set in db[@"imports"]){
        List lines=ListNew(),flags=ListNew();
        for(Arr card in set[@"cards"]){
            for(Str d in (Count(card)>3?card[3]:@[card[2]]))
                Add(lines,F(@"%@\t%@",quoteCell(card[1]),quoteCell(d)));
            if(Has(marked,card[0]))Add(flags,quoteCell(card[1]));
        }
        [out addObject:@{@"name":set[@"name"],@"text":[lines componentsJoinedByString:@"\n"],@"stars":[flags componentsJoinedByString:@"\n"]}];
    }
    NSData *data=encode(@{@"format":@"Vocab/Quizlet/1",@"sets":out});
    [UIPasteboard generalPasteboard].string=[[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding];
    message(@"세트와 즐겨찾기 복사 완료");
}
static VButton *importRows(void){
    if(!importBundle){
        groupLabel(@"세트 이름");
        double pad=insetRow(50);
        UITextField *name=field(scroll,importTitle,suggestedName(),box(pad,y,usable-2*pad,50),4);
        name.backgroundColor=[UIColor clearColor];name.borderStyle=0;name.accessibilityLabel=@"세트 이름";y+=50;
    }
    gapGroup();importSource(NO);if(!importBundle)importSource(YES);
    if(importBundle)hint(F(@"묶음 파일 · 세트 %ld개",Count(importBundle)));
    else hint(@"Quizlet 웹에서 단어와 뜻은 탭, 카드는 줄바꿈으로 구분해 내보냅니다. 즐겨찾기에는 ★ 표시한 단어만 넣습니다.");
    Map plan=nil;
    if(importBundle||importTerms.length){
        Str title=trim(importTitle);if(!title.length)title=suggestedName();
        plan=planSets(importBundle?:@[@{@"name":title,@"text":importTerms,@"stars":importFlags}]);
        if(plan[@"error"])hint(plan[@"error"]);
        else{
            groupLabel(F(@"미리보기 · 원본 %ld장",Int(plan[@"input"])));
            for(Map item in plan[@"preview"]){
                insetRow(52);
                Str tag=On(item[@"merge"])?@"병합":@"새 세트";
                label(scroll,item[@"title"],16,YES,ink,box(16,y,usable*.56-16,52));
                UILabel *stat=label(scroll,F(@"%@ · %ld개  ★ %ld",tag,Int(item[@"count"]),Int(item[@"stars"])),14,NO,muted,box(usable*.56,y,usable*.44-16,52));stat.textAlignment=2;y+=52;
                if(Count(plan[@"preview"])==1){
                    Arr pair=item[@"sample"];
                    y=line(scroll,pair[0],19,YES,ink,12,y+13,usable-24);
                    y=line(scroll,pair[1],15,NO,muted,12,y+4,usable-24)+6;
                    if(!importBundle)rowAction(@"단어와 뜻 순서",reverseImport?@"뜻 → 단어":@"단어 → 뜻",^{reverseImport=!reverseImport;redraw();});
                }
                if(On(item[@"all"]))hint(@"이 세트의 모든 단어가 즐겨찾기로 표시됩니다.");
            }
            if(Int(plan[@"unknown"]))hint(F(@"새 즐겨찾기 중 %ld개는 기본 사전에 없어 기기에만 저장됩니다.",Int(plan[@"unknown"])));
            hint(F(@"새 단어 %ld개 · 새 즐겨찾기 %ld개\n같은 세트의 중복 단어는 뜻을 합칩니다. 기존 즐겨찾기는 유지됩니다.",Int(plan[@"added"]),Count(plan[@"flags"])));
        }
    }else if(importFlags.length)hint(@"즐겨찾기 목록이 준비되었습니다. 전체 세트를 추가하십시오.");
    hint(syncConfigured()?@"세트와 해당 퀴즈는 이 기기에 저장됩니다. 기본 사전에 있는 단어의 즐겨찾기만 Sites와 동기화됩니다.":@"세트와 퀴즈, 즐겨찾기는 이 기기에 저장됩니다.");
    finishScroll();
    return primary(@"가져오기",plan&&!plan[@"error"],^{
        [root endEditing:YES];
        // Re-evaluate the name and the current favorites after keyboard edits and sync.
        Str title=trim(importTitle);if(!title.length)title=suggestedName();
        Map current=planSets(importBundle?:@[@{@"name":title,@"text":importTerms,@"stars":importFlags}]);
        if(current[@"error"]){redraw();return;}
        long merges=0;for(Map p in current[@"preview"])if(On(p[@"merge"]))merges++;
        Str note=merges?F(@"\n같은 이름의 세트 %ld개에 단어와 뜻을 추가합니다.",merges):@"";
        Str names=Count(current[@"preview"])==1?current[@"preview"][0][@"title"]:F(@"세트 %ld개",Count(current[@"preview"]));
        confirm(@"세트를 가져오시겠습니까?",F(@"%@\n새 단어 %ld개 · 새 즐겨찾기 %ld개%@",names,Int(current[@"added"]),Count(current[@"flags"]),note),@"가져오기",^{commitSets(current);});
    });
}

static void showImport(void){
    screen(@"Quizlet 가져오기",72,NO);importRows();
}
