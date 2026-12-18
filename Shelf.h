#import "QuizletShelf.h"
// Both the reader and quiz use the same searchable list of imported sets.
// The header and keyboard stay mounted as the results change.
static Str setQuery=@"";
static void presentSets(BOOL forQuiz){setQuery=@"";if(forQuiz)push(@"pickSet");else push(@"sets");}
static void listMySets(void){
    BOOL quizMode=EQ(page,@"pickSet");
    if(!quizMode&&!EQ(page,@"sets"))return;
    clear(scroll);endGroup();y=8;
    Str q=trim(setQuery).lowercaseString;
    NSSet *saved=[NSSet setWithArray:stars];
    long n=0;
    for(Map set in db[@"imports"]){
        Str name=set[@"name"],key=set[@"id"];
        if(q.length&&![name.lowercaseString containsString:q])continue;
        long marked=0;
        for(Arr row in localRows[key])if(Has(saved,row[0]))marked++;
        Str value=F(@"%ld개  ·  ★ %ld",Count(localRows[key]),marked);
        BOOL selected=EQ(key,quizMode?quizSet(cfg):book);
        menuRow(name,value,nil,selected?accent:ink,1,^{
            if(!quizMode){gotoReader(mode,key,@"",@"");return;}
            cfg[@"localSet"]=key;cfg[@"books"]=books;cfg[@"units"]=DictNew();
            if(!EQ(cfg[@"source"],@"stars"))cfg[@"source"]=@"main";
            save();quizDirty=YES;back();
        });
        n++;
    }
    if(!n)hint(@"검색 결과 없음");
    finishScroll();[scroll setContentOffset:CGPointMake(0,0) animated:NO];
}
static void showMySets(void){
    head(@"내 세트",^{back();},NO);
    UIView *boxView=area(root,box(left,top+62,usable,44),tile,14);
    symbol(boxView,@"magnifyingglass",muted,box(13,12,19,20));
    UITextField *input=field(boxView,setQuery,@"세트 이름 검색",box(41,0,usable-50,44),5);
    input.borderStyle=0;input.backgroundColor=[UIColor clearColor];input.accessibilityLabel=@"세트 이름 검색";
    scroll=scroller(box(left,top+112,usable,bottom-top-112));listMySets();
}
static void showShelf(void){
    screen(EQ(mode,@"appendix")?@"부록":@"교재 선택",0,NO);
    y=18;
    navigationRow(@"전체 교재",F(@"%ld개",EQ(mode,@"stars")?Count(stars):Count(lists[mode])),@"books.vertical",^{gotoReader(mode,@"",@"",@"");});
    if(!EQ(mode,@"appendix")&&qLibrary){
        navigationRow(@"Quizlet",F(@"%ld개 폴더 · %ld개 세트",Count(qLibrary[@"folders"]),Count(qLibrary[@"sets"])),@"folder",^{presentQLibrary(NO);});
    }
    if(!EQ(mode,@"appendix")&&Count(db[@"imports"])){
        navigationRow(@"내 세트",F(@"%ld개",Count(db[@"imports"])),@"rectangle.stack",^{presentSets(NO);});
    }
    gapGroup();
    groupLabel(EQ(mode,@"stars")?@"교재별 즐겨찾기":@"기본 교재");
    for(Str v in books){
        long count=0;
        if(EQ(mode,@"stars"))for(Str w in stars)if(inBook(w,@[v]))count++;
        Str stats=EQ(mode,@"stars")?F(@"%ld개",count):F(@"%ld개 단원",Count(units[[mode stringByAppendingString:v]]));
        menuRow(F(@"V%@",v),stats,nil,EQ(book,v)?accent:ink,1,^{
            if(EQ(mode,@"stars"))gotoReader(mode,v,@"",@"");
            else{pickBook=v;pickFilter=@"";push(@"readerUnits");}
        });
    }
    if(EQ(mode,@"main")){
        gapGroup();
        singleAction(@"Quizlet 가져오기",accent,^{openImport();});
    }
    finishScroll();
}
