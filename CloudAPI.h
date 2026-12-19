#ifdef USE_SDK
#import <Security/Security.h>
#else
@interface NSURLResponse:NSObject @end
@interface NSHTTPURLResponse:NSURLResponse
@property(readonly) NSInteger statusCode;
@end
@interface NSURLSessionDataTask:NSObject
- (void)resume;
@end
@interface NSURLSessionConfiguration:NSObject
+ (instancetype)ephemeralSessionConfiguration;
@property BOOL HTTPShouldSetCookies;
@end
@interface NSURLSession:NSObject
+ (instancetype)sessionWithConfiguration:(NSURLSessionConfiguration*)config;
- (NSURLSessionDataTask*)dataTaskWithRequest:(NSURLRequest*)r completionHandler:(void(^)(NSData*,NSURLResponse*,NSError*))handler;
@end
@interface UIAlertController (Login)
@property(readonly) NSArray<UITextField*> *textFields;
- (void)addTextFieldWithConfigurationHandler:(void(^)(UITextField*))handler;
@end
@interface UITextField (Login)
@property(getter=isSecureTextEntry) BOOL secureTextEntry;
@property(copy) NSString *textContentType;
@end
typedef const void *CFTypeRef,*CFDictionaryRef;
extern const void *const kSecClass,*const kSecClassGenericPassword,*const kSecAttrService,*const kSecAttrAccount,*const kSecAttrAccessible,*const kSecAttrAccessibleWhenUnlockedThisDeviceOnly,*const kSecValueData,*const kSecReturnData;
extern int SecItemAdd(CFDictionaryRef,CFTypeRef*),SecItemUpdate(CFDictionaryRef,CFDictionaryRef),SecItemCopyMatching(CFDictionaryRef,CFTypeRef*),SecItemDelete(CFDictionaryRef);
#endif
#define Key(x) ((__bridge id)(x))
#define AsCF(x) ((__bridge CFDictionaryRef)(x))
#if __has_include("CloudConfig.h")
#import "CloudConfig.h"
#endif
#ifndef VOCAB_SUPABASE_URL
#define VOCAB_SUPABASE_URL @""
#endif
#ifndef VOCAB_SUPABASE_KEY
#define VOCAB_SUPABASE_KEY @""
#endif
#ifndef VOCAB_ACCOUNT_ID
#define VOCAB_ACCOUNT_ID @""
#endif
static Str const cloudBase=VOCAB_SUPABASE_URL;
static Str const publicKey=VOCAB_SUPABASE_KEY;
static Str const accountID=VOCAB_ACCOUNT_ID;
static BOOL cloudConfigured(void){return [cloudBase hasPrefix:@"https://"]&&publicKey.length&&accountID.length;}
static Str installID,accessToken,refreshToken;
static long long expiresAt;
static long cloudEpoch;
static BOOL automatic,secureSaved;
static Arr remoteList;
static Map lastUploaded;
static BOOL cloudConnected;
static Map keyQuery(void){
    return @{Key(kSecClass):Key(kSecClassGenericPassword),Key(kSecAttrService):@"app.vocab.transfer.supabase.1",Key(kSecAttrAccount):installID};
}
static BOOL storeToken(Str value){
    Map key=keyQuery();
    if(!value){int result=SecItemDelete(AsCF(key));return result==0||result==-25300;}
    Map attrs=@{Key(kSecValueData):[value dataUsingEncoding:4],Key(kSecAttrAccessible):Key(kSecAttrAccessibleWhenUnlockedThisDeviceOnly)};
    int result=SecItemUpdate(AsCF(key),AsCF(attrs));
    if(result!=-25300)return result==0;
    Dict add=[key mutableCopy];[add addEntriesFromDictionary:attrs];
    return SecItemAdd(AsCF(add),0)==0;
}
static Str devicePath(void){return [path stringByAppendingString:@".device"];}
static BOOL saveDevice(BOOL linked){
    return [encode(@{@"id":installID,@"auto":@(automatic),@"linked":@(linked)}) writeToFile:devicePath() atomically:YES];
}
static void restoreDevice(void){
    Map local=json([NSData dataWithContentsOfFile:devicePath()]);
    installID=local[@"id"]?:[NSUUID UUID].UUIDString;
    automatic=!local[@"auto"]||On(local[@"auto"]);
    if(!cloudConfigured()||!On(local[@"linked"]))return;
    Dict query=[keyQuery() mutableCopy];query[Key(kSecReturnData)]=@YES;
    CFTypeRef out=0;
    if(!SecItemCopyMatching(AsCF(query),&out)&&out){
        NSData *bytes=(__bridge_transfer NSData*)out;
        refreshToken=[[NSString alloc]initWithData:bytes encoding:4];
        secureSaved=cloudConnected=refreshToken.length>0;
    }
    setStatus(cloudConnected?@"계정 연결됨":@"다시 로그인하십시오.",!cloudConnected);
}
static void finishCloud(Str msg,BOOL warn){
    busy=NO;lastPush=now();
    setStatus(msg,warn);
    if(EQ(page,@"sync")||EQ(page,@"settings"))refreshAccountUI();
}
typedef void (^CloudReply)(long,id);
static void requestCloud(Str route,Map body,Str token,CloudReply reply){
    static NSURLSession *client;
    if(!client){
        NSURLSessionConfiguration *config=[NSURLSessionConfiguration ephemeralSessionConfiguration];
        config.HTTPShouldSetCookies=NO;client=[NSURLSession sessionWithConfiguration:config];
    }
    NSMutableURLRequest *r=[NSMutableURLRequest requestWithURL:[NSURL URLWithString:[cloudBase stringByAppendingString:route]]];
    r.timeoutInterval=35;r.cachePolicy=1;
    [r setValue:publicKey forHTTPHeaderField:@"apikey"];
    if(token)[r setValue:F(@"Bearer %@",token) forHTTPHeaderField:@"Authorization"];
    if(body){
        r.HTTPMethod=@"POST";r.HTTPBody=encode(body);
        [r setValue:@"application/json" forHTTPHeaderField:@"Content-Type"];
        if(token)[r setValue:@"return=minimal" forHTTPHeaderField:@"Prefer"];
    }
    long ticket=cloudEpoch;
    [[client dataTaskWithRequest:r completionHandler:^(NSData *bytes,NSURLResponse *resp,NSError *error){
        long code=error?0:((NSHTTPURLResponse*)resp).statusCode;
        id result=bytes.length?json(bytes):nil;
        [[NSOperationQueue mainQueue] addOperationWithBlock:^{if(ticket==cloudEpoch)reply(code,result);}];
    }] resume];
}
static void cloudError(long code){
    if(code==401){accessToken=nil;expiresAt=0;}
    finishCloud(!code?@"연결 실패 · 기기 기록 유지":code==404?@"서버 초기 설정이 필요합니다.":code==403?@"계정 접근 권한을 확인하십시오.":F(@"서버 오류 %ld · 기기 기록 유지",code),YES);
}
static void signIn(Map credentials,Action next){
    BOOL renew=credentials[@"refresh_token"]!=nil;
    requestCloud(renew?@"/auth/v1/token?grant_type=refresh_token":@"/auth/v1/token?grant_type=password",credentials,nil,^(long code,id raw){
        Map data=[raw isKindOfClass:[NSDictionary class]]?raw:nil;
        if(code==400||code==401||code==422){
            if(renew){cloudConnected=NO;accessToken=refreshToken=nil;remoteList=nil;saveDevice(NO);storeToken(nil);}
            finishCloud(renew?@"로그인이 만료되었습니다.":@"이메일과 암호를 확인하십시오.",YES);return;
        }
        if(code!=200||![data[@"access_token"] length]||![data[@"refresh_token"] length]){cloudError(code);return;}
        if(!EQ(data[@"user"][@"id"],accountID)){cloudConnected=NO;finishCloud(@"등록된 개인 계정만 사용할 수 있습니다.",YES);return;}
        accessToken=data[@"access_token"];refreshToken=data[@"refresh_token"];
        expiresAt=now()+Int(data[@"expires_in"])*1000;
        secureSaved=storeToken(refreshToken);saveDevice(secureSaved);cloudConnected=YES;next();
    });
}
static void callCloud(Str route,Map body,CloudReply fn){
    if(!cloudConnected){finishCloud(@"로그인이 필요합니다.",YES);return;}
    Action run=^{requestCloud(route,body,accessToken,fn);};
    if(accessToken&&expiresAt>now()+60000)run();
    else signIn(@{@"refresh_token":refreshToken},run);
}
static BOOL beginCloud(void){
    if(!cloudConfigured()){message(@"클라우드 서버를 먼저 설정하십시오.");return NO;}
    if(busy||moving){message(@"잠시 후 다시 시도하십시오.");return NO;}
    if(!installID||!saveDevice(cloudConnected&&secureSaved)){finishCloud(@"기기 설정 저장 실패",YES);return NO;}
    busy=YES;lastPush=now();cloudEpoch++;setStatus(@"연결 중…",NO);return YES;
}
