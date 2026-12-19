#include "SessionFlow.h"
// All account navigation stays inside the site's first-party WebKit session.
// No login secrets, tokens or browser cookies are read by this app.
static Str const endpoint=@"https://sync.invalid/mobile";
static BOOL syncConfigured(void){return ![endpoint containsString:@".invalid/"];}
static BOOL trustedPage(NSURL *u){
    return EQ(u.scheme,@"https")&&EQ(u.host,@"sync.invalid")&&
      (EQ(u.path,@"/mobile")||EQ(u.path,@"/mobile/"));
}
static BOOL warning=NO,loginRequired=NO,systemActive=NO;
static long serial=0;
static UILabel *loginHint, *siteHost;
static void sendRequest(BOOL initial);
static void loginMessage(Str text){
    if(!EQ(page,@"login"))return;
    loginHint.text=text;
    siteHost.text=auth.URL.host?:@"sync.invalid";
}
static Arr sentEvents;
static Map sentUpdates;
static void setStatus(Str s,BOOL warn){
    status=s;warning=warn;statusLabel.text=s;statusLabel.textColor=warn?accent:(On(db[@"link"])||On(db[@"systemUsed"]))?mint:muted;
}
static void discardSession(void){
    serial++;sentEvents=nil;sentUpdates=nil;auth.navigationDelegate=nil;[auth stopLoading];[auth removeFromSuperview];auth=nil;
    connected=NO;busy=NO;
}
static void syncFailure(Str reason,BOOL login){
    busy=NO;connected=NO;lastPush=now();loginRequired=login;
    setStatus(reason,YES);
    if(EQ(page,@"sync")||EQ(page,@"settings"))refreshAccountUI();
}
static void mountSession(void){
    if(!auth||EQ(page,@"login"))return;
    auth.frame=box(0,0,2,2);auth.userInteractionEnabled=NO;auth.accessibilityElementsHidden=YES;
    auth.alpha=.02;auth.scrollView.scrollsToTop=NO;
    if(auth.superview!=app.view)[app.view addSubview:auth];
}
static void clearLoginOnSwipe(void){
    discardSession();loginRequired=YES;setStatus(@"로그인 중단 · 기기 기록 유지",YES);
}
static void showLogin(void){
    head(@"Sites 로그인",^{clearLoginOnSwipe();back();},NO);
    auth.alpha=1;auth.accessibilityElementsHidden=NO;auth.userInteractionEnabled=YES;
    button(root,@"연동 확인",box(left+usable-80,top+2,80,44),accent,nil,15,^{
        if(!EQ(page,@"login"))return;
        serial++;[auth stopLoading];busy=NO;loginMessage(@"로그인 상태 확인 중…");sendRequest(YES);
    });
    siteHost=label(root,@"",12,NO,muted,box(left,top+54,usable,18));siteHost.textAlignment=1;
    loginHint=label(root,@"",14,YES,ink,box(left,top+74,usable,24));loginHint.textAlignment=1;
    loginMessage(@"로그인 후 자동으로 연결됩니다.");
    auth.frame=box(0,top+105,width,bottom-top-105);[root addSubview:auth];
}
static void sendRequest(BOOL initial){
    if(!auth||busy)return;
    lastPush=now();serial++;busy=YES;
    setStatus(initial?@"사이트 연결 중":@"동기화 중",NO);
    sentEvents=ListNew();sentUpdates=DictNew();
    NSMutableURLRequest *r=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:endpoint]];
    r.cachePolicy=1;r.timeoutInterval=30;
    [r setValue:@"text/html" forHTTPHeaderField:@"Accept"];
    [auth loadRequest:r];
}
static void startLink(BOOL show){
    if(!syncConfigured())return;
    if(systemActive||(show&&moving))return;
    discardSession();loginRequired=NO;
    auth=[[WKWebView alloc]initWithFrame:box(0,0,340,680) configuration:[WKWebViewConfiguration new]];
    auth.navigationDelegate=app;
    if(show)push(@"login");else mountSession();
    sendRequest(YES);
}
static BOOL validMobileData(Map body){
    return [body isKindOfClass:[NSDictionary class]]&&EQ(body[@"v"],@2)&&
        [body[@"stars"] isKindOfClass:[NSArray class]]&&[body[@"ack"] isKindOfClass:[NSArray class]];
}
static void archiveSites(Map result);
static void receive(Map result,BOOL system){
    (void)system;
    if(!validMobileData(result)||Count(result[@"ack"])){syncFailure(@"Sites 응답 확인 필요",NO);return;}
    discardSession();
    archiveSites(result);
    if(EQ(page,@"login"))back();
}
// A private Sites login gate can have exactly the same URL as the data document.
// Keep the top-level WKWebView interactive until there is an actual response.
static void handleMobilePage(SyncDecision decision,Map result,Str problem){
    switch(decision){
    case SyncIgnore: return;
    case SyncAccept: receive(result,NO);return;
    case SyncReconnect: syncFailure(@"로그인 필요",YES);return;
    case SyncSignIn:
    case SyncWait:
        busy=NO;connected=NO;loginRequired=YES;
        loginMessage(decision==SyncSignIn?@"ChatGPT 계정으로 로그인하십시오.":@"로그인 후 자동으로 연결됩니다.");
        return;
    case SyncProblem:
        syncFailure(problem,NO);
        if(EQ(page,@"login"))loginMessage(problem);
        return;
    }
}
static void readResponse(WKWebView *web){
    if(web!=auth)return;
    if(!trustedPage(web.URL)){
        handleMobilePage(decideSync(1,EQ(page,@"login"),0,0,1),nil,nil);return;
    }
    long generation=serial;
    // No reading login fields, text, tokens or cookies. Look for the protocol marker
    // or a same-origin sign-in link. The title is only a fallback for the login gate.
    Str script=@"(()=>{if(location.origin!=='https://sync.invalid'||!['/mobile','/mobile/'].includes(location.pathname))return '';const el=document.getElementById('vocab-sync-v2');if(el)return el.textContent;return Array.from(document.links||[]).some(a=>a.origin===location.origin&&a.pathname==='/signin-with-chatgpt')||document.title==='Sign in required'?'@signin':'@intermediate'})()";
    [web evaluateJavaScript:script completionHandler:^(id value,NSError *err){
        BOOL current=web==auth&&generation==serial&&trustedPage(web.URL);
        if(!current)return;
        BOOL isText=[value isKindOfClass:[NSString class]];
        BOOL interim=isText&&EQ(value,@"@intermediate");
        BOOL gate=isText&&EQ(value,@"@signin");
        Map res=isText&&!interim&&!gate?json([value dataUsingEncoding:4]):nil;
        Str reason=[res isKindOfClass:[NSDictionary class]]?res[@"error"]:nil;
        gate=gate||EQ(reason,@"login");
        SyncDecision choice=decideSync(current,EQ(page,@"login"),!err&&validMobileData(res),gate,interim);
        Str msg=EQ(reason,@"origin")?@"변경 요청 거절 · 재연결 필요":EQ(reason,@"request")?@"요청 형식 확인 필요":EQ(reason,@"size")?@"학습 데이터 용량 초과":EQ(reason,@"storage")?@"서버 저장소 응답 오류":err?F(@"화면 읽기 실패 · %ld",err.code):@"응답을 읽을 수 없습니다. ‘연동 확인’을 선택하십시오.";
        handleMobilePage(choice,res,msg);
    }];
}
