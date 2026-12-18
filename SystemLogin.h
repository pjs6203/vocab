// The system session authenticates directly with Sites. No password, cookie,
// credential, service key or general-purpose redirect URI is requested by Vocab.
// Only the user-selected app data is exchanged for this one foreground operation.
static ASWebAuthenticationSession *systemSession;
static Str systemID,systemNonce;
static long long beganAt;
static void systemSync(void);
static Str encode64(NSData *d){
    Str raw=[d base64EncodedStringWithOptions:0];
    return [[[raw stringByReplacingOccurrencesOfString:@"+" withString:@"-"] stringByReplacingOccurrencesOfString:@"/" withString:@"_"] stringByReplacingOccurrencesOfString:@"=" withString:@""];
}
static NSData *decode64(Str s){
    if(!s.length||s.length>2800000||s.length%4==1)return nil;
    s=[[s stringByReplacingOccurrencesOfString:@"-" withString:@"+"] stringByReplacingOccurrencesOfString:@"_" withString:@"/"];
    while(s.length%4)s=[s stringByAppendingString:@"="];
    return [[NSData alloc]initWithBase64EncodedString:s options:0];
}
static Str encodeTransfer(Map body){
    NSData *d=encode(body);
    if(!d.length||d.length>1900000)return nil;
    if(d.length>1200){
        unsigned long length=compressBound(d.length);
        NSMutableData *zip=[NSMutableData dataWithLength:length];
        if(!compress2(zip.mutableBytes,&length,d.bytes,d.length,6)&&length<d.length){
            zip.length=length;return [@"z" stringByAppendingString:encode64(zip)];
        }
    }
    return [@"j" stringByAppendingString:encode64(d)];
}
static Map decodeTransfer(Str s){
    if(!([s hasPrefix:@"j"]||[s hasPrefix:@"z"]))return nil;
    NSData *d=decode64([s substringFromIndex:1]);if(!d.length)return nil;
    if([s hasPrefix:@"z"]){
        unsigned long length=2200000;
        NSMutableData *data=[NSMutableData dataWithLength:length];
        if(uncompress(data.mutableBytes,&length,d.bytes,d.length)!=0)return nil;
        data.length=length;d=data;
    }
    id value=json(d);
    return [value isKindOfClass:[NSDictionary class]]?value:nil;
}
static void endSystem(Str msg,BOOL warn){
    systemSession=nil;systemActive=NO;systemID=systemNonce=nil;sentEvents=nil;sentUpdates=nil;
    busy=NO;lastPush=now();setStatus(msg,warn);
    if(EQ(page,@"sync")||EQ(page,@"settings"))refreshAccountUI();
}
static void acceptSystem(Str payload){
    if(!systemActive||now()-beganAt>600000){endSystem(@"연결 시간 만료 · 다시 시도",YES);return;}
    Map body=decodeTransfer(payload);
    if(!validMobileData(body)||!EQ(body[@"id"],systemID)||!EQ(body[@"nonce"],systemNonce)||
       !EQ(body[@"ack"],sentEvents)||Count(body[@"stars"])>40000){
        endSystem(@"수신 미확인 · 기기 기록 유지",YES);return;
    }
    for(id term in body[@"stars"])if(![term isKindOfClass:[NSString class]]){
        endSystem(@"잘못된 단어 목록 · 기기 기록 유지",YES);return;
    }
    Map study=body[@"study"];
    if(![study isKindOfClass:[NSDictionary class]]||![study[@"ok"] isKindOfClass:[NSNumber class]]){
        endSystem(@"학습 기록 형식 확인 필요",YES);return;
    }
    if(On(study[@"ok"])){
        Map changes=study[@"changes"],versions=study[@"versions"];
        if(![changes isKindOfClass:[NSDictionary class]]||![versions isKindOfClass:[NSDictionary class]]){
            endSystem(@"학습 기록 형식 확인 필요",YES);return;
        }
        for(Str key in @[@"quiz",@"opt",@"place"]){
            Map change=changes[key];
            if((versions[key]&&![versions[key] isKindOfClass:[NSNumber class]])||
               (change&&(![change isKindOfClass:[NSDictionary class]]||![change[@"stamp"] isKindOfClass:[NSNumber class]]||![change[@"value"] isKindOfClass:[NSDictionary class]]))){
                endSystem(@"학습 기록 검증 실패",YES);return;
            }
        }
    }
    systemActive=NO;systemID=systemNonce=nil;
    receive(body,YES);
}
static void finishSystem(NSURL *callback,NSError *error,Str identifier){
    if(!systemActive||!EQ(systemID,identifier))return;
    systemSession=nil;
    if(error||!callback){
        endSystem(error.code==1?@"로그인 취소 · 기기 기록 유지":@"시스템 연결 실패 · 다시 시도",YES);return;
    }
    Str scheme=[@"vocab" stringByAppendingString:identifier];
    if(!EQ(callback.scheme,scheme)||!EQ(callback.host,@"sync")||!EQ(callback.path,@"/return")||now()-beganAt>600000){
        endSystem(@"연결 응답 미확인 · 기기 기록 유지",YES);return;
    }
    Str payload=callback.query;
    if(EQ(payload,@"ready")){
        db[@"systemUsed"]=@YES;save();endSystem(@"로그인 완료 · 동기화 필요",NO);
        message(@"시스템 동기화가 한 번 더 필요합니다.");return;
    }
    if(EQ(payload,@"paste")){
        Str prefix=F(@"VocabReply3.%@.",identifier);
        Str text=[UIPasteboard generalPasteboard].string;
        if(![text hasPrefix:prefix]){endSystem(@"기록 붙여넣기 실패 · 다시 동기화",YES);return;}
        payload=[text substringFromIndex:prefix.length];
    }
    acceptSystem(payload);
}
static void beginSystem(Str identifier,Str nonce,Arr events,Map updates,Str packet,BOOL large){
    if(busy||systemActive||!app.view.window){message(@"잠시 후 다시 시도하십시오.");return;}
    if(large)[UIPasteboard generalPasteboard].string=F(@"Vocab3.%@.%@",identifier,packet);
    Str scheme=[@"vocab" stringByAppendingString:identifier];
    Str address=F(@"https://sync.invalid/iphone?id=%@#%@",identifier,large?@"paste":packet);
    if(!packet)address=F(@"https://sync.invalid/iphone?id=%@&pull=%@",identifier,nonce);
    NSURL *url=[NSURL URLWithString:address];if(!url){message(@"동기화 주소를 열 수 없습니다.");return;}
    systemID=identifier;systemNonce=nonce;sentEvents=events;sentUpdates=updates;
    beganAt=now();busy=YES;systemActive=YES;
    setStatus(@"시스템 로그인 진행 중",NO);
    systemSession=[[ASWebAuthenticationSession alloc] initWithURL:url callbackURLScheme:scheme completionHandler:^(NSURL *callback,NSError *error){
        [[NSOperationQueue mainQueue] addOperationWithBlock:^{finishSystem(callback,error,identifier);}];
    }];
    systemSession.presentationContextProvider=app;
    systemSession.prefersEphemeralWebBrowserSession=NO;
    if(![systemSession start])endSystem(@"로그인 창을 열 수 없습니다.",YES);
}
static void systemSync(void){
    if(!syncConfigured())return;
    if(busy||systemActive||moving){message(@"연결이 완료된 후 다시 시도하십시오.");return;}
    Str identifier=[[[NSUUID UUID].UUIDString lowercaseString] stringByReplacingOccurrencesOfString:@"-" withString:@""];
    Str nonce=[NSUUID UUID].UUIDString;
    if(!On(db[@"systemUsed"])){
        confirm(F(@"연결 번호 %@",[identifier substringToIndex:6].uppercaseString),@"로그인 창의 번호가 일치하면 ‘확인하고 가져오기’를 선택하십시오. 처음 연결할 때는 사이트의 기록만 가져옵니다.",@"계속",^{
            beginSystem(identifier,nonce,ListNew(),DictNew(),nil,NO);
        });
        return;
    }
    List events=ListNew();Dict updates=DictNew();
    for(Str term in pending){Add(events,(@{@"term":term,@"on":pending[term]}));if(events.count==32)break;}
    for(Str k in @[@"place",@"opt",@"quiz"])
        if(canUpload(k))updates[k]=@{@"stamp":stamps[k],@"value":db[k]};
    Str packet=encodeTransfer(@{@"id":identifier,@"time":@(now()),@"nonce":nonce,@"events":events,@"study":@{@"known":stamps,@"updates":updates}});
    if(!packet){message(@"학습 기록의 크기를 확인하십시오.");return;}
    BOOL large=packet.length>48000;
    Str msg=@"로그인 창의 번호가 일치하는지 확인하십시오. 즐겨찾기와 최근 학습 기록이 동기화됩니다.";
    if(large)msg=[msg stringByAppendingString:@" 학습 기록을 복사하면 기존 클립보드 내용이 대체됩니다. 이 기기에서만 붙여넣으십시오."];
    confirm(F(@"연결 번호 %@",[identifier substringToIndex:6].uppercaseString),msg,large?@"복사하고 계속":@"계속",^{
        beginSystem(identifier,nonce,events,updates,packet,large);
    });
}
