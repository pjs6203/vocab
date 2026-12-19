// User-specific, device-scoped snapshots. Network callbacks are serialized on main.
#import "CloudAPI.h"
static BOOL mapObject(id o){return [o isKindOfClass:[NSDictionary class]];}
static BOOL arrayObject(id o){return [o isKindOfClass:[NSArray class]];}
static BOOL textObject(id o){return [o isKindOfClass:[NSString class]];}
static BOOL numberObject(id o){return [o isKindOfClass:[NSNumber class]];}
static Arr stateKeys(void){return @[@"opt",@"config",@"stars",@"imports",@"cardOverrides",@"cardPlace",@"place",@"quiz",@"stamps",@"phoneExactType"];}
static Map snapshot(void){
    Dict state=DictNew();
    for(Str k in stateKeys())if(db[k])state[k]=db[k];
    return json(encode(@{@"format":@"vocab1",@"edition":qLibrary[@"edition"]?:@"",@"state":state}));
}
static Str deviceLabel(void){return [UIDevice currentDevice].userInterfaceIdiom==1?@"iPad":@"iPhone";}
static Str labelWithID(void){return F(@"%@ · %@",deviceLabel(),[installID substringToIndex:6]);}
static BOOL okHTTP(long c){return c>=200&&c<300;}
static void fetchBackups(void){
    callCloud(@"/rest/v1/vocab_backups?select=id,device,label,kind,stars,cards,created_at&order=created_at.desc&limit=100",nil,^(long code,id result){
        if(!okHTTP(code)||!arrayObject(result)){cloudError(code);return;}
        remoteList=result;finishCloud(F(@"클라우드 백업 %ld개",Count(remoteList)),NO);
    });
}
static void pushBackup(Map payload,Str device,Str label,Str kind,long cardCount,Action done){
    Map body=@{@"device":device,@"label":label,@"kind":kind,@"stars":@(Count(payload[@"state"][@"stars"])),@"cards":@(cardCount),@"payload":payload};
    callCloud(@"/rest/v1/vocab_backups",body,^(long code,id value){
        if(!okHTTP(code)){cloudError(code);return;}
        done();
    });
}
static void withArchive(Action done){
    Str edition=qLibrary[@"edition"];
    if(!edition.length){done();return;}
    callCloud(F(@"/rest/v1/vocab_library?select=edition&edition=eq.%@",edition),nil,^(long code,id raw){
        if(!okHTTP(code)||!arrayObject(raw)){cloudError(code);return;}
        if(Count(raw)){done();return;}
        Str archive=[[NSString alloc]initWithData:encode(qLibrary) encoding:4];
        if(!archive.length){finishCloud(@"단어장 백업 생성 실패",YES);return;}
        callCloud(@"/rest/v1/vocab_library",@{@"edition":edition,@"archive":archive},^(long c,id result){
            if(okHTTP(c)||c==409)done();else cloudError(c);
        });
    });
}
static void backupNow(BOOL manual){
    if(!cloudConnected||busy||moving||systemActive||EQ(page,@"login"))return;
    Map snap=snapshot();if(!snap){finishCloud(@"백업 생성 실패",YES);return;}
    if(!manual&&EQ(snap,lastUploaded)){lastPush=now();return;}
    if(!beginCloud())return;
    long cards=Count(qSaved);
    withArchive(^{pushBackup(snap,installID,labelWithID(),manual?@"manual":@"auto",cards,^{
        lastUploaded=snap;fetchBackups();
    });});
}
static void syncNow(void){if(automatic&&!app.presentedViewController&&now()-lastPush>60000)backupNow(NO);}
static void cloudLogin(void){
    if(busy)return;
    UIAlertController *a=[UIAlertController alertControllerWithTitle:@"Vocab 로그인" message:@"Supabase에 생성한 개인 계정으로 로그인하십시오." preferredStyle:1];
    [a addTextFieldWithConfigurationHandler:^(UITextField *t){t.placeholder=@"이메일";t.keyboardType=7;t.autocapitalizationType=0;t.autocorrectionType=1;t.textContentType=@"username";}];
    [a addTextFieldWithConfigurationHandler:^(UITextField *t){t.placeholder=@"암호";t.secureTextEntry=YES;t.textContentType=@"password";}];
    [a addAction:[UIAlertAction actionWithTitle:@"취소" style:1 handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:@"로그인" style:0 handler:^(UIAlertAction *x){
        Str email=trim(a.textFields[0].text),password=a.textFields[1].text;
        if(!email.length||!password.length){message(@"이메일과 암호를 입력하십시오.");return;}
        if(!beginCloud())return;
        signIn(@{@"email":email,@"password":password},^{fetchBackups();});
    }]];
    [app presentViewController:a animated:YES completion:nil];
}
static void logoutCloud(void){
    if(busy)return;
    cloudEpoch++;cloudConnected=NO;accessToken=refreshToken=nil;expiresAt=0;secureSaved=NO;remoteList=nil;lastUploaded=nil;
    BOOL ok=storeToken(nil);saveDevice(NO);
    finishCloud(ok?@"로그아웃 · 기기 기록 유지":@"키체인 삭제 확인 필요",!ok);
}
// All field types and imported rows are checked before replacing the local file.
static BOOL validateState(Map state,BOOL full){
    if(!mapObject(state)||!arrayObject(state[@"stars"]))return NO;
    for(id w in state[@"stars"])if(!textObject(w))return NO;
    for(Str k in @[@"opt",@"config",@"place",@"cardPlace",@"quiz",@"stamps",@"cardOverrides"])
        if(state[k]&&!mapObject(state[k]))return NO;
    if(full&&(!mapObject(state[@"opt"])||!mapObject(state[@"config"])))return NO;
    if(state[@"imports"]&&!arrayObject(state[@"imports"]))return NO;
    for(Map set in state[@"imports"]){
        if(!mapObject(set)||!textObject(set[@"id"])||!textObject(set[@"name"])||!arrayObject(set[@"cards"]))return NO;
        for(Arr c in set[@"cards"])if(!arrayObject(c)||Count(c)<3||!textObject(c[0])||!textObject(c[1])||!textObject(c[2]))return NO;
    }
    for(Str w in state[@"cardOverrides"])if(!numberObject(state[@"cardOverrides"][w]))return NO;
    return YES;
}
static BOOL safeEdition(Str edition){
    if(!textObject(edition)||edition.length!=64)return NO;
    for(NSUInteger i=0;i<edition.length;i++){
        unsigned short c=[edition characterAtIndex:i];
        if(!((c>='a'&&c<='f')||(c>='0'&&c<='9')))return NO;
    }
    return YES;
}
static Str editionPath(Str edition){return [path stringByAppendingString:F(@".quizlet-%@.json",edition)];}
static BOOL validArchive(Map pack,Str edition){
    if(!mapObject(pack)||!EQ(pack[@"format"],@"Vocab/CardLibrary/1")||!EQ(pack[@"edition"],edition)||!arrayObject(pack[@"sets"])||!arrayObject(pack[@"folders"]))return NO;
    NSMutableSet *ids=[NSMutableSet new];
    for(Map set in pack[@"sets"]){
        if(!mapObject(set)||!textObject(set[@"id"])||!textObject(set[@"title"])||!arrayObject(set[@"cards"])||Has(ids,set[@"id"]))return NO;
        [ids addObject:set[@"id"]];
        for(Arr card in set[@"cards"]){
            if(!arrayObject(card)||Count(card)!=7||!numberObject(card[2])||!arrayObject(card[6]))return NO;
            for(NSNumber *i in @[@0,@1,@3,@4,@5])if(!textObject(card[Int(i)]))return NO;
            for(id word in card[6])if(!textObject(word))return NO;
        }
    }
    for(Map f in pack[@"folders"]){
        if(!mapObject(f)||!textObject(f[@"name"])||!arrayObject(f[@"ids"]))return NO;
        for(id sid in f[@"ids"])if(!textObject(sid)||!Has(ids,sid))return NO;
    }
    return YES;
}
static void restorePayload(Map payload);
static void restoreWithLibrary(Map payload, Map restoredLibrary);
static void restorePayload(Map payload){
    if(!mapObject(payload)){finishCloud(@"백업 형식 확인 필요",YES);return;}
    BOOL full=EQ(payload[@"format"],@"vocab1"),legacy=EQ(payload[@"format"],@"sites1");
    if((!full&&!legacy)||!validateState(payload[@"state"],full)){finishCloud(@"백업 형식 확인 필요 · 기기 기록 유지",YES);return;}
    Str edition=payload[@"edition"]?:@"";
    if(full&&!EQ(edition,qLibrary[@"edition"]?:@"")&&edition.length){
        if(!safeEdition(edition)){finishCloud(@"Quizlet 백업 형식 확인 필요",YES);return;}
        callCloud(F(@"/rest/v1/vocab_library?select=archive&edition=eq.%@",edition),nil,^(long code,id result){
            if(!okHTTP(code)||!arrayObject(result)||Count(result)!=1){cloudError(code);return;}
            Str text=result[0][@"archive"];
            Map library=textObject(text)?json([text dataUsingEncoding:4]):nil;
            if(!validArchive(library,edition)){finishCloud(@"Quizlet 백업 검증 실패",YES);return;}
            restoreWithLibrary(payload,library);
        });
        return;
    }
    restoreWithLibrary(payload,nil);
}
static void restoreWithLibrary(Map payload,Map restoredLibrary){
    BOOL full=EQ(payload[@"format"],@"vocab1"),legacy=!full;
    Map before=snapshot();
    Str recovery=[path stringByAppendingString:@".before-restore"];
    if(![encode(db) writeToFile:recovery atomically:YES]){finishCloud(@"복원 전 기기 백업 실패",YES);return;}
    // Confirm the remote safety copy succeeded before touching the local file.
    withArchive(^{pushBackup(before,installID,labelWithID(),@"before",Count(qSaved),^{
        if(!EQ(before,snapshot())){finishCloud(@"복원 중 기록이 변경되었습니다. 다시 시도하십시오.",YES);return;}
        Dict next=[db mutableCopy];Map state=payload[@"state"];Map oldLibrary=qLibrary;
        if(restoredLibrary){
            Str edition=restoredLibrary[@"edition"];
            if(![encode(restoredLibrary) writeToFile:editionPath(edition) atomically:YES]){
                finishCloud(@"Quizlet 복원 파일 저장 실패",YES);return;
            }
            next[@"cloudEdition"]=edition;
        }

        if(full)for(Str k in stateKeys())[next removeObjectForKey:k];
        for(Str k in stateKeys())if(state[k])next[k]=state[k];
        for(Str k in @[@"pending",@"sent"])next[k]=DictNew();
        if(!next[@"stamps"])next[@"stamps"]=DictNew();
        if(!next[@"config"])next[@"config"]=initial();
        if(!next[@"opt"])next[@"opt"]=[defaults() mutableCopy];
        if(legacy){
            // Legacy Sites has no Quizlet or locally imported favorite data.
            List merged=[state[@"stars"] mutableCopy];
            for(Str w in stars)if(!builtIn(w)&&!Has(merged,w))Add(merged,w);
            next[@"stars"]=merged;
            if(state[@"quiz"]&&state[@"quiz"][@"deck"][@"config"])next[@"config"]=[state[@"quiz"][@"deck"][@"config"] mutableCopy];
            [next removeObjectForKey:@"cardPlace"];
        }
        // Resolve all imported words against the candidate state. Abort on invalid quiz.
        Dict old=db;db=json(encode(next));if(restoredLibrary)qLibrary=restoredLibrary;indexSets();
        if(db[@"quiz"]&&!playableQuiz(db[@"quiz"])){
            db=old;qLibrary=oldLibrary;indexSets();attach();finishCloud(@"백업의 퀴즈와 단어장이 일치하지 않습니다.",YES);return;
        }
        if(![encode(db) writeToFile:path atomically:YES]){
            db=old;qLibrary=oldLibrary;indexSets();attach();finishCloud(@"복원 저장 실패 · 기기 기록 유지",YES);return;
        }
        attach();writeOK=YES;changed=YES;openQuiz=NO;incoming=DictNew();quizDirty=YES;quizContext=nil;previousStars=nil;
        for(int i=0;i<3;i++){tabState[i]=nil;snapshots[i]=nil;}
        Map pos=db[@"cardPlace"]?:db[@"place"];
        // Rebuild all reader panes after a deliberate restore.
        pager.delegate=nil;[pager removeFromSuperview];pager=nil;
        gotoReader(pos[@"mode"]?:@"main",pos[@"volume"]?:@"",pos[@"chapter"]?:@"",pos[@"term"]);
        if(pos[@"sort"]&&!EQ(pos[@"sort"],@"order")){sort=pos[@"sort"];rebuild();render();goRow(rowIndex(pos[@"term"]));}
        finishCloud(@"복원 완료 · 이전 기록 보관됨",NO);message(@"복원 완료");lastUploaded=nil;
        
    });});
}
static Str backupKind(Str kind);
static void chooseBackup(Map row){
    if(!beginCloud())return;
    callCloud(F(@"/rest/v1/vocab_backups?select=payload&id=eq.%@",row[@"id"]),nil,^(long code,id result){
        if(!okHTTP(code)||!arrayObject(result)||Count(result)!=1){cloudError(code);return;}
        Map payload=result[0][@"payload"];
        if(!mapObject(payload)||!validateState(payload[@"state"],EQ(payload[@"format"],@"vocab1"))){finishCloud(@"백업 형식 확인 필요",YES);return;}
        Map state=payload[@"state"];List preview=ListNew();
        for(Str word in state[@"stars"]){if(Count(preview)>=12)break;Add(preview,word);}
        Str detail=F(@"%@ · %@\nVocab %@개 · Quizlet %@개\n내 세트 %ld개\n읽던 단어: %@",
            row[@"label"],backupKind(row[@"kind"]),row[@"stars"],row[@"cards"],Count(state[@"imports"]),(state[@"cardPlace"]?:state[@"place"])[@"term"]?:@"—");
        if(state[@"quiz"])detail=F(@"%@\n퀴즈 %ld / %ld",detail,Int(state[@"quiz"][@"progress"][@"index"])+1,Count(state[@"quiz"][@"deck"][@"questions"]));
        if(Count(preview))detail=F(@"%@\n\n즐겨찾기 미리보기\n%@%@",detail,[preview componentsJoinedByString:@", "],Count(state[@"stars"])>Count(preview)?@" …":@"");
        if(!EQ(payload[@"format"],@"vocab1"))detail=[detail stringByAppendingString:@"\n\nQuizlet 및 개인 세트는 그대로 유지됩니다."];
        busy=NO;lastPush=now();setStatus(@"백업 조회 완료",NO);
        confirm(@"백업 상세",F(@"%@\n\n복원하면 현재 기기 기록이 바뀝니다. 현재 기록은 복원 전 별도 저장됩니다.",detail),@"복원",^{
            if(beginCloud())restorePayload(payload);
        });
    });
}
static void archiveSites(Map result){
    if(!cloudConnected){finishCloud(@"먼저 Vocab 계정에 로그인하십시오.",YES);return;}
    Dict state=DictNew();state[@"stars"]=result[@"stars"];
    Map study=result[@"study"];
    if(!mapObject(study)||!On(study[@"ok"])){finishCloud(@"Sites 학습 기록을 읽지 못했습니다.",YES);return;}
    Dict versions=DictNew();
    for(Str key in @[@"opt",@"place",@"quiz"]){
        Map item=study[@"changes"][key];if(item[@"value"]){state[key]=item[@"value"];versions[key]=item[@"stamp"];}
    }
    state[@"stamps"]=versions;
    Map payload=@{@"format":@"sites1",@"state":state};
    if(!validateState(state,NO)){finishCloud(@"Sites 기록 검증 실패",YES);return;}
    if(!beginCloud())return;
    pushBackup(payload,@"sites",@"Sites",@"sites",0,^{fetchBackups();message(@"Sites 기록 보관 완료");});
}
static Str backupKind(Str kind){return EQ(kind,@"auto")?@"자동":EQ(kind,@"manual")?@"수동":EQ(kind,@"before")?@"복원 전":@"이전 Sites";}
static void cloudRows(void){
    groupLabel(@"클라우드 백업");
    insetRow(48);statusLabel=label(scroll,status,15,YES,warning?accent:mint,box(16,y,usable-32,48));y+=48;
    if(!cloudConfigured()){hint(@"CloudConfig.h에서 클라우드 서버를 설정하십시오.");return;}
    if(!cloudConnected){rowAction(@"계정 로그인",@"연결",^{cloudLogin();});return;}
    rowAction(@"현재 기기",labelWithID(),^{message(@"이 기기의 백업은 독립적으로 보관됩니다.");});
    rowAction(@"지금 백업",@"저장",^{backupNow(YES);});
    rowAction(@"자동 백업",automatic?@"켜짐":@"꺼짐",^{automatic=!automatic;saveDevice(secureSaved);refreshAccountUI();if(automatic)backupNow(NO);});
    rowAction(@"백업 목록",@"새로고침",^{if(beginCloud())fetchBackups();});
    groupLabel(@"저장된 백업");
    if(!remoteList.count)hint(@"새로고침하여 클라우드에 저장된 백업을 확인하십시오.");
    for(Map row in remoteList){
        Str date=row[@"created_at"];if(date.length>16)date=[date substringToIndex:16];date=[date stringByReplacingOccurrencesOfString:@"T" withString:@" "];
        rowAction(F(@"%@ · %@",row[@"label"],backupKind(row[@"kind"])),@"보기",^{chooseBackup(row);});
        hint(F(@"%@ UTC  ·  Vocab %@개  ·  Quizlet %@개",date,row[@"stars"],row[@"cards"]));
    }
    groupLabel(@"계정 및 이전 기록");
    if(syncConfigured()){
    rowAction(@"Sites 기록 가져오기",@"가져오기",^{if(!busy)startLink(YES);});
    rowAction(@"Sites 시스템 로그인",@"가져오기",^{if(!busy)systemSync();});
    }
    rowAction(@"로그아웃",@"로그아웃",^{confirm(@"로그아웃",@"기기와 클라우드 백업은 유지됩니다.",@"로그아웃",^{logoutCloud();});});
}
