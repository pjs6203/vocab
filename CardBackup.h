// A backup is tied to this exact ordered card edition. It contains no session
// information or quiz answers, and its payload cannot add new card IDs.
static void copyQState(void){
    List flags=ListNew();
    for(Arr row in localRows[qAll])if(Has(qSaved,row[0]))Add(flags,row[0]);
    NSData *data=encode(@{@"format":@"Vocab/CardStars/1",@"edition":qLibrary[@"edition"],@"flags":flags});
    [UIPasteboard generalPasteboard].string=[[NSString alloc]initWithData:data encoding:NSUTF8StringEncoding];
    message(@"Quizlet 즐겨찾기 복사 완료");
}
static void pasteQState(void){
    Str raw=[UIPasteboard generalPasteboard].string;
    Map content=raw.length<=2000000?json([raw dataUsingEncoding:NSUTF8StringEncoding]):nil;
    if(![content isKindOfClass:[NSDictionary class]]||!EQ(content[@"format"],@"Vocab/CardStars/1")||
       !EQ(content[@"edition"],qLibrary[@"edition"])||![content[@"flags"] isKindOfClass:[NSArray class]]||
       Count(content[@"flags"])>Count(qByID)){
        message(@"동일한 Quizlet 카드의 즐겨찾기 백업을 복사하십시오.");return;
    }
    NSMutableSet *flags=[NSMutableSet new];
    for(id key in content[@"flags"]){
        if(![key isKindOfClass:[NSString class]]||!qItem(key)||Has(flags,key)){
            message(@"즐겨찾기 백업을 확인하십시오.");return;
        }
        [flags addObject:key];
    }
    Dict edits=DictNew();
    for(Str w in qBaseline)if(On(qBaseline[w])!=Has(flags,w))edits[w]=@(Has(flags,w));
    if(EQ(edits,db[@"cardOverrides"]?:DictNew())){message(@"현재 즐겨찾기와 같습니다.");return;}
    confirm(@"Quizlet 즐겨찾기 복원",F(@"이 기기의 Quizlet 즐겨찾기를 백업의 %ld장으로 교체합니다. Vocab 즐겨찾기는 유지됩니다.",Count(flags)),@"복원",^{
        Dict prev=db[@"cardOverrides"];db[@"cardOverrides"]=edits;save();
        if(!writeOK){db[@"cardOverrides"]=prev;message(@"저장 공간을 확인하십시오.");return;}
        rebuildQFlags();quizDirty=YES;refreshAccountUI();message(@"Quizlet 즐겨찾기 복원 완료");
    });
}
