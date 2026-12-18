#import "UIKitAPI.h"
typedef NSString *Str;
typedef NSDictionary *Map;
typedef NSMutableDictionary *Dict;
typedef NSArray *Arr;
typedef NSMutableArray *List;
typedef void (^Action)(void);
#define F(...) [NSString stringWithFormat:__VA_ARGS__]
#define EQ(x,y) [(x) isEqual:(y)]
#define Has(a,x) [(a) containsObject:(x)]
#define Int(x) [(x) integerValue]
#define On(x) [(x) boolValue]
#define Count(x) ((long)[(x) count])
#define Add(a,b) [(a) addObject:(b)]
#define ListNew() [NSMutableArray new]
#define DictNew() [NSMutableDictionary new]
static long lo(long x,long y){return x<y?x:y;}
static long hi(long x,long y){return x>y?x:y;}
static double mx(double x,double y){return x>y?x:y;}
static double mn(double x,double y){return x<y?x:y;}
static long long now(void){return (long long)([[NSDate date] timeIntervalSince1970]*1000);}
static id json(NSData *d){return d?[NSJSONSerialization JSONObjectWithData:d options:NSJSONReadingMutableContainers error:0]:nil;}
static NSData *encode(id x){return [NSJSONSerialization dataWithJSONObject:x options:0 error:0];}
static Map C,W,I,occ,lists,units;
static Arr books;
static Dict db,opt,cfg,quiz,progress,stamps,pending,sent;
static Map deck;
static List stars;
static Str path;
static BOOL writeOK=YES,changed=NO;
static void save(void){writeOK=[encode(db) writeToFile:path atomically:YES];}
static BOOL localQuiz(Map q);
static void touch(Str k){
    if(EQ(k,@"quiz")&&localQuiz(quiz)){save();return;}
    stamps[k]=@(hi(now(),[stamps[k] longLongValue]+1));changed=YES;save();}
#import "DisplayRules.h"
static void normalizeRelations(void){
    int legacy=opt[@"related"]?On(opt[@"related"]):-1;
    BOOL any=NO;
    for(Str key in @[@"synonyms",@"confusables",@"topics"]){
        if(!opt[key])opt[key]=@(relationSetting(-1,legacy)!=0);
        any=any||On(opt[key]);
    }
    opt[@"related"]=@(any);
}
static BOOL visibleRelation(Arr d,long field){
    Str key=field==5?@"synonyms":field==6?@"confusables":@"topics";
    return showRelation(field,On(opt[key]),Count(d[5]),Count(d[6]),Count(d[7]));
}
#import "QuizBounds.h"
// Check once on restore/import, not by walking the entire deck with each key.
static BOOL playableQuiz(Map saved){
    if(![saved isKindOfClass:[NSDictionary class]])return NO;
    Map d=saved[@"deck"],p=saved[@"progress"];
    if(![d isKindOfClass:[NSDictionary class]]||![p isKindOfClass:[NSDictionary class]]||
       ![d[@"config"] isKindOfClass:[NSDictionary class]])return NO;
    Arr qs=d[@"questions"],answers=p[@"answers"];
    if(![qs isKindOfClass:[NSArray class]]||![answers isKindOfClass:[NSArray class]]||
       ![p[@"index"] isKindOfClass:[NSNumber class]]||
       !validQuizPosition(Int(p[@"index"]),Count(qs),Count(answers)))return NO;
    if(d[@"id"]&&p[@"id"]&&!EQ(d[@"id"],p[@"id"]))return NO;
    for(long i=0;i<Count(qs);i++){
        Map q=qs[i];
        if(![q isKindOfClass:[NSDictionary class]]||![q[@"words"] isKindOfClass:[NSArray class]]||
           ![q[@"correct"] isKindOfClass:[NSNumber class]]||![answers[i] isKindOfClass:[NSNumber class]]||
           !validQuizChoices(Count(q[@"words"]),Int(q[@"correct"]),Int(answers[i])))return NO;
        for(Str w in q[@"words"])if(![w isKindOfClass:[NSString class]]||!W[w])return NO;
    }
    return YES;
}
static void attach(void){
    opt=db[@"opt"];normalizeRelations();cfg=db[@"config"];
    // Keep an unsupported saved game intact on disk and out of the sync queue.
    quiz=playableQuiz(db[@"quiz"])?db[@"quiz"]:nil;
    deck=quiz[@"deck"];progress=quiz[@"progress"];
    stars=db[@"stars"];stamps=db[@"stamps"];pending=db[@"pending"];sent=db[@"sent"];
}
static Map defaults(void){
    return @{@"wordPx":@28,@"meaningPx":@16,@"examplePx":@14,@"mask":@NO,@"quizMask":@NO,@"translation":@YES,@"related":@YES,@"synonyms":@YES,@"confusables":@YES,@"topics":@YES,@"tight":@NO,@"example":@YES};
}
static Dict initial(void){
    return [@{@"source":@"main",@"books":books,@"units":DictNew(),@"count":@"20",@"byBook":@NO,@"direction":@"meaning",@"instant":@YES,@"random":@YES,@"distractors":@"pos",@"examples":@YES,@"timed":@NO,@"minutes":@"10"} mutableCopy];
}
// Local snapshot is never an outbound batch. Retain offline additions and removals.
static long restoreSnapshot(void){
    Str file=[[NSBundle mainBundle] pathForResource:@"restore" ofType:@"json"];
    if(!file)return 0;
    Arr ids=json([NSData dataWithContentsOfFile:file]);long n=0;
    for(NSNumber *index in ids){
        long i=Int(index);if(i<0||i>=Count(C[@"order"]))continue;
        Str w=C[@"order"][i];
        if(W[w]&&!Has(stars,w)&&!pending[w]){Add(stars,w);n++;}
    }
    return n;
}
static Str clean(Str s);
#import "LocalSets.h"
static void loadData(void){
    C=json([NSData dataWithContentsOfFile:[[NSBundle mainBundle] pathForResource:@"catalog" ofType:@"json"]]);
    W=C[@"words"];I=C[@"info"];books=C[@"books"];occ=C[@"occ"];lists=C[@"lists"];units=C[@"units"];
    path=[NSSearchPathForDirectoriesInDomains(NSDocumentDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"Vocab-state-v1.json"];
    db=json([NSData dataWithContentsOfFile:path])?:DictNew();
    if(!db[@"opt"])db[@"opt"]=[defaults() mutableCopy];
    if(!db[@"config"])db[@"config"]=initial();
    if(!db[@"stars"])db[@"stars"]=ListNew();
    for(Str k in @[@"pending",@"stamps",@"sent"])if(!db[k])db[k]=DictNew();
    indexSets();attach();
    if(!On(db[@"restore101"])){
        if(!On(db[@"hadCloudStars"])&&(!stars.count||pending.count))restoreSnapshot();
        db[@"restore101"]=@YES;save();
    }
}
static void star(Str w){
    if(qItem(w)){toggleQItem(w);return;}
    if(Has(stars,w)){[stars removeObject:w];if(builtIn(w))pending[w]=@NO;}
    else{[stars insertObject:w atIndex:0];if(builtIn(w))pending[w]=@YES;}
    changed=YES;save();
}
static Str trim(Str s){return [s stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];}
static Str clean(Str s){
    s=s.lowercaseString;
    for(Str sep in @[@" ",@"-",@"'",@"(",@")",@".",@",",@"/",@"~",@"’"])s=[s stringByReplacingOccurrencesOfString:sep withString:@""];
    return s;
}
static Str unitName(Str m,Str v,Str u){
    if(!u.length)return @"전체";
    if(EQ(m,@"appendix"))return u;
    if(EQ(v,@"502"))return F(@"%03ld  %@",Int(u),C[@"topics"][u]?:@"");
    return F(@"%@ %02ld",EQ(v,@"501")?@"Day":@"Ch.",Int(u));
}
static Str sourceName(Str m){return (@{@"main":@"단어장",@"appendix":@"부록",@"both":@"통합",@"stars":@"즐겨찾기"})[m];}
static void shuffle(List arr){
    for(long i=Count(arr)-1;i>0;i--)[arr exchangeObjectAtIndex:i withObjectAtIndex:arc4random_uniform((unsigned)i+1)];
}
static BOOL inBook(Str w,Arr bs){
    for(Arr o in occ[w])if(Has(bs,o[1]))return YES;
    return Count(bs)==Count(books);
}
static Arr selectRows(Str m,Str v,Str u,Str q,Str sort){
    Arr base=imported(v)?localRows[v]:lists[[m stringByAppendingString:v]];
    if(EQ(m,@"stars")){
        List a=ListNew();
        if(imported(v)){
            NSSet *flagged=[NSSet setWithArray:stars];
            for(Arr row in base)if(qScope(v)?Has(qSaved,row[0]):Has(flagged,row[0]))Add(a,row);
        }else for(Str w in stars)if(W[w]&&(!v.length||inBook(w,@[v])))[a addObject:@[w,@"",@""]];
        base=a;
    }
    if(!q.length&&!u.length&&EQ(sort,@"order"))return base;
    List result=ListNew();
    q=clean(q);Str target=C[@"aliases"][q]?:q;
    Arr buckets=@[result,ListNew(),ListNew(),ListNew()];
    NSMutableSet *seen=[NSMutableSet new];
    if(q.length&&EQ(m,@"main")&&!v.length){
        List extended=[base mutableCopy];for(Str w in C[@"order"])if(!Count(occ[w]))[extended addObject:@[w,@"",@""]];base=extended;
    }
    for(Arr row in base){
        if(u.length&&!EQ(u,row[1]))continue;
        if(!q.length){Add(result,row);continue;}
        Str w=row[0],k=I[w][0];
        if(Has(seen,w))continue;
        long i=EQ(k,target)?0:[k hasPrefix:q]?1:[k containsString:q]?2:([I[w][1] containsString:q]||(Count(row)==4&&[clean(row[2]) containsString:q]))?3:-1;
        if(i>=0){[buckets[i] addObject:row];[seen addObject:w];}
    }
    for(int i=1;i<4;i++)[result addObjectsFromArray:buckets[i]];
    if(EQ(sort,@"random"))shuffle(result);
    if(EQ(sort,@"az")||EQ(sort,@"za"))return [result sortedArrayUsingComparator:^NSComparisonResult(id a,id b){long diff=[I[a[0]][0] compare:I[b[0]][0]];return diff?(EQ(sort,@"az")?1L:-1L)*diff:[a[0] compare:b[0]];}];
    return result;
}
static Arr pool(Map c){
    List list=ListNew();NSMutableSet *seen=[NSMutableSet new];
    Str s=c[@"source"];BOOL gap=EQ(c[@"direction"],@"gap");
    void (^take)(Str)=^(Str w){
        if(W[w]&&!Has(seen,w)&&(!gap||[I[w][2] length])){[seen addObject:w];Add(list,w);}
    };
    Str key=quizSet(c);
    if(key.length){
        NSSet *flagged=[NSSet setWithArray:stars];
        for(Arr r in localRows[key])if(!EQ(s,@"stars")||(qScope(key)?Has(qSaved,r[0]):Has(flagged,r[0])))take(r[0]);
    }else if(EQ(s,@"stars")){for(Str w in stars)if(inBook(w,c[@"books"]))take(w);}
    else for(Str m in (EQ(s,@"both")?@[@"main",@"appendix"]:@[s]))for(Str b in c[@"books"]){
        Arr us=c[@"units"][b];for(Arr row in lists[[m stringByAppendingString:b]])if(!Count(us)||Has(us,row[1]))take(row[0]);
    }
    return list;
}
static Str meaning(Str w,Map c){
    Str own=(c[@"frozen"]?:localDefs[quizSet(c)])[w];if(own)return own;
    if(On(c[@"byBook"])&&!EQ(c[@"direction"],@"gap"))for(Arr o in occ[w]){
        Arr us=c[@"units"][o[1]];
        if(EQ(o[0],c[@"source"])&&Has(c[@"books"],o[1])&&(!Count(us)||Has(us,o[2]))&&[o[3] length]&&![o[3] hasPrefix:@"p."])return o[3];
    }
    return W[w][2];
}
static BOOL overlaps(Str a,Str b){
    if(EQ(I[a][0],I[b][0])||Has(W[a][5],canonical(b))||Has(W[b][5],canonical(a))||Has(W[a][7],canonical(b))||Has(W[b][7],canonical(a)))return YES;
    for(int n=3;n<5;n++)for(Str s in I[a][n])if(Has(I[b][n],s))return YES;
    return NO;
}
static void draw(List choices,Arr from,Str gap,Map c){
    long n=Count(from);if(!n||choices.count==4)return;
    long start=arc4random_uniform((unsigned)n);
    for(long k=0;k<n+12&&choices.count<4;k++){
        Str b=from[k<12?arc4random_uniform((unsigned)n):(start+k-12)%n];
        if(!W[b]||(gap&&[gap containsString:spelling(b).lowercaseString]))continue;
        BOOL ok=YES;for(Str a in choices)if(overlaps(a,b)||EQ(meaning(a,c),meaning(b,c))){ok=NO;break;}
        if(ok)Add(choices,b);
    }
}
static Arr makeQuestions(Map c,Arr words,long count,Arr retry){
    List order=ListNew(),out=ListNew();
    Dict byPos=DictNew(),types=DictNew();
    if(retry)for(Map q in retry){Str w=q[@"words"][Int(q[@"correct"])];Add(order,w);types[w]=q[@"type"];}
    else [order addObjectsFromArray:words];
    if(On(c[@"random"]))shuffle(order);
    for(Str w in words){Str p=W[w][1];if(!byPos[p])byPos[p]=ListNew();[byPos[p] addObject:w];}
    NSSet *allowed=[NSSet setWithArray:words];Arr all=C[@"order"];
    long first=arc4random_uniform(2);
    for(long i=0;i<lo(count,Count(order));i++)@autoreleasepool{
        Str w=order[i],type=types[w]?:c[@"direction"];
        if(EQ(type,@"mixed"))type=(i+first)%2?@"word":@"meaning";
        Str gap=EQ(type,@"gap")?[I[w][2] lowercaseString]:nil;
        List choices=[@[w] mutableCopy];
        if(EQ(c[@"distractors"],@"similar")){
            List hints=ListNew();for(Str b in W[w][6])if(Has(allowed,b))Add(hints,b);
            draw(choices,hints,gap,c);
        }
        if(!EQ(c[@"distractors"],@"random"))draw(choices,byPos[W[w][1]],gap,c);
        draw(choices,words,gap,c);
        if(EQ(c[@"distractors"],@"similar"))draw(choices,W[w][6],gap,c);
        draw(choices,all,gap,c);
        if(choices.count<4)return nil;
        shuffle(choices);
        [out addObject:@{@"words":choices,@"type":type,@"correct":@([choices indexOfObject:w])}];
    }
    return out;
}
static long total(void){return Count(deck[@"questions"]);}
static long current(void){return Int(progress[@"index"]);}
static Map question(long i){return deck[@"questions"][i];}
static long answer(long i){return Int(progress[@"answers"][i]);}
static Str target(Map q){return q[@"words"][Int(q[@"correct"])];}
static BOOL right(long i){return answer(i)==Int(question(i)[@"correct"]);}
static void beginQuiz(Map c,Arr words,long count,Arr retry){
    Arr qs=makeQuestions(c,words,count,retry);
    if(!qs.count)return;
    List answers=ListNew();for(long i=0;i<Count(qs);i++)Add(answers,@(-1));
    Str ident=[NSUUID UUID].UUIDString;
    Str scope=F(@"%@ · %@",sourceName(c[@"source"]),Count(c[@"books"])==Count(books)?@"전 권":F(@"V%@",[c[@"books"] componentsJoinedByString:@" · V"]));
    Str key=quizSet(c);BOOL local=key.length>0;
    if(!local)for(Map question in qs){
        for(Str term in question[@"words"])if(!builtIn(term)){local=YES;break;}
        if(local)break;
    }
    Dict frozen=[c mutableCopy];
    if(key.length){
        scope=F(@"%@ · %@",localNames[key],EQ(c[@"source"],@"stars")?@"즐겨찾기":@"전체");
        if(!qScope(key)&&!frozen[@"frozen"])frozen[@"frozen"]=localDefs[key];
    }
    long long time=now();
    deck=@{@"id":ident,@"config":[frozen copy],@"local":@(local),@"scopeName":scope,@"start":@(time),@"deadline":@(On(c[@"timed"])?time+Int(c[@"minutes"])*60000:0),@"questions":qs};
    if(!local){
        Dict web=[deck mutableCopy];[web removeObjectForKey:@"local"];deck=web;
    }
    progress=[@{@"id":ident,@"index":@0,@"answers":answers,@"end":@0} mutableCopy];
    db[@"quiz"]=quiz=[@{@"deck":deck,@"progress":progress,@"setup":@NO} mutableCopy];touch(@"quiz");
}
