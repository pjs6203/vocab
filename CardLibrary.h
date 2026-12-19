#import "CardState.h"
// Each occurrence is an independent study item, including identical neighboring
// pairs. No term keys, cloud favorites, or locally imported sets are rewritten.
static Str const qAll=@"ql.all";
static Map qLibrary;
static Dict qByID,qBaseline,qParents;
static NSMutableSet *qSaved;
static long qRevision;
static Str qSetKey(Str sid){return F(@"ql.set.%@",sid);}
static Str qFolderKey(Map folder){return F(@"ql.folder.%@",folder[@"name"]);}
static BOOL qScope(Str key){return [key hasPrefix:@"ql."]&&localNames[key]!=nil;}
static BOOL qItem(Str w){return w&&qByID[w]!=nil;}
static Str spelling(Str w){return qItem(w)?qByID[w][3]:w;}
static Str canonical(Str w){return qItem(w)&&[qByID[w][4] length]?qByID[w][4]:w;}
static BOOL favorite(Str w){return qItem(w)?Has(qSaved,w):Has(stars,w);}
static long qCount(Str scope){
    if(EQ(scope,qAll))return Count(qSaved);
    long n=0;for(Arr r in localRows[scope])if(Has(qSaved,r[0]))n++;
    return n;
}
static void rebuildQFlags(void){
    qSaved=[NSMutableSet new];
    Map edits=db[@"cardOverrides"];
    for(Str w in qBaseline){
        NSNumber *value=edits[w];
        if(cardResolved(On(qBaseline[w]),value?On(value):CardDefault))[qSaved addObject:w];
    }
    qRevision++;
}
static void toggleQItem(Str w){
    BOOL on=!Has(qSaved,w);
    Dict edits=db[@"cardOverrides"];
    if(!edits)db[@"cardOverrides"]=edits=DictNew();
    int edit=cardChange(On(qBaseline[w]),on);
    if(edit==CardDefault)[edits removeObjectForKey:w];else edits[w]=@(on);
    if(on)[qSaved addObject:w];else [qSaved removeObject:w];
    qRevision++;save();
}
static void readQLibrary(void){
    if(qLibrary)return;
    Str file=[[NSBundle mainBundle] pathForResource:@"QuizletCards" ofType:@"json"];
    Str copy=[NSSearchPathForDirectoriesInDomains(NSDocumentDirectory,NSUserDomainMask,YES).firstObject stringByAppendingPathComponent:@"Vocab-Quizlet-v1.json"];
    NSData *old=[NSData dataWithContentsOfFile:copy];
    NSData *blob=file?[NSData dataWithContentsOfFile:file]:old;
    Str edition=db[@"cloudEdition"];
    if([edition isKindOfClass:[NSString class]]&&edition.length==64){
        BOOL safe=YES;
        for(NSUInteger i=0;i<edition.length;i++){
            unsigned short c=[edition characterAtIndex:i];if(!((c>='a'&&c<='f')||(c>='0'&&c<='9'))){safe=NO;break;}
        }
        if(safe){
            NSData *restored=[NSData dataWithContentsOfFile:[path stringByAppendingString:F(@".quizlet-%@.json",edition)]];
            Map candidate=json(restored);
            if([candidate isKindOfClass:[NSDictionary class]]&&EQ(candidate[@"edition"],edition))blob=restored;
        }
    }
    Map pack=blob?[NSJSONSerialization JSONObjectWithData:blob options:0 error:0]:nil;
    if(![pack isKindOfClass:[NSDictionary class]]||!EQ(pack[@"format"],@"Vocab/CardLibrary/1"))return;
    qLibrary=pack;
    // An update without a personal bundle can still display the original data.
    if(file&&!old)[blob writeToFile:copy atomically:YES];
}
static void indexQLibrary(Dict dictionary,Dict index){
    readQLibrary();if(!qLibrary)return;
    qByID=DictNew();qBaseline=DictNew();qParents=DictNew();
    List all=ListNew();Arr empty=ListNew();
    for(Map set in qLibrary[@"sets"]){
        Str sid=set[@"id"],key=qSetKey(sid);
        List rows=ListNew();localRows[key]=rows;localNames[key]=set[@"title"];
        long pos=0;
        for(Arr c in set[@"cards"])@autoreleasepool{
            Str w=F(@"@Q/%@/%ld",sid,++pos);
            Str term=c[0],def=c[1],base=c[3];
            Arr d=C[@"words"][base],i=C[@"info"][base];
            Arr row=@[w,key,def,term,base];
            Add(rows,row);Add(all,row);
            qByID[w]=row;qBaseline[w]=c[2];
            dictionary[w]=@[term,d[1]?:@"",def,d[3]?:@"",d[4]?:@"",d[5]?:empty,d[6]?:empty,d[7]?:empty];
            index[w]=@[c[4],c[5],i[2]?:@"",c[6],i[4]?:empty];
        }
    }
    for(Map f in qLibrary[@"folders"]){
        Str key=qFolderKey(f);List rows=ListNew();
        localNames[key]=f[@"name"];localRows[key]=rows;
        for(Str sid in f[@"ids"]){
            Str child=qSetKey(sid);qParents[child]=key;
            [rows addObjectsFromArray:localRows[child]];
        }
    }
    localRows[qAll]=all;localNames[qAll]=@"Quizlet 전체";
    rebuildQFlags();
}
