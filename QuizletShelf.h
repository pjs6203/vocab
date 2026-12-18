// Keep a single picker on the stack, even when expanding a folder from quiz setup.
static Str libraryQuery=@"",expandedFolder=@"";
static BOOL isQPicker(void){return EQ(page,@"library")||EQ(page,@"quizLibrary");}
static void presentQLibrary(BOOL forQuiz){
    libraryQuery=@"";
    Str key=forQuiz?quizSet(cfg):book;
    expandedFolder=qParents[key]?:([key hasPrefix:@"ql.folder."]?key:@"");
    push(forQuiz?@"quizLibrary":@"library");
}
static void selectQScope(Str key){
    if(EQ(page,@"quizLibrary")){
        cfg[@"localSet"]=key;cfg[@"books"]=books;cfg[@"units"]=DictNew();
        if(!EQ(cfg[@"source"],@"stars"))cfg[@"source"]=@"main";
        save();quizDirty=YES;back();
    }else gotoReader(mode,key,@"",@"");
}
static Str qStats(Str key){return F(@"%ld장  ·  ★ %ld",Count(localRows[key]),qCount(key));}
static void libraryItem(Str key,Str name,Str active){
    menuRow(name,qStats(key),nil,EQ(key,active)?accent:ink,1,^{selectQScope(key);});
}
static void listQLibrary(BOOL reset){
    if(!isQPicker())return;
    double old=reset?0:scroll.contentOffset.y;
    clear(scroll);endGroup();y=8;
    Str active=EQ(page,@"quizLibrary")?quizSet(cfg):book;
    Str query=trim(libraryQuery).lowercaseString;
    if(!query.length){libraryItem(qAll,localNames[qAll],active);gapGroup();}
    long shown=0;
    for(Map f in qLibrary[@"folders"]){
        Str folder=qFolderKey(f),title=f[@"name"];
        BOOL whole=!query.length||[title.lowercaseString containsString:query];
        List keys=ListNew();
        for(Str sid in f[@"ids"]){
            Str k=qSetKey(sid),name=localNames[k];
            if(whole||[name.lowercaseString containsString:query])Add(keys,k);
        }
        if(!keys.count)continue;
        BOOL open=query.length||EQ(expandedFolder,folder);
        BOOL focus=EQ(folder,active)||EQ(qParents[active],folder);
        if(query.length)groupLabel(title);
        else menuRow(title,F(@"%ld개 세트",Count(keys)),open?@"folder.fill":@"folder",focus?accent:ink,open?0:1,^{
            expandedFolder=open?@"":folder;selection();listQLibrary(NO);
        });
        if(open){
            if(whole)libraryItem(folder,@"폴더 전체",active);
            for(Str key in keys)libraryItem(key,localNames[key],active);
            gapGroup();
        }
        shown++;
    }
    if(!shown)hint(@"검색 결과 없음");
    finishScroll();
    [scroll setContentOffset:CGPointMake(0,mn(mx(0,old),mx(0,scroll.contentSize.height-scroll.bounds.size.height))) animated:NO];
}
static void showQLibrary(void){
    head(@"Quizlet",^{back();},NO);
    UIView *bar=area(root,box(left,top+56,usable,44),tile,14);
    symbol(bar,@"magnifyingglass",muted,box(13,12,19,20));
    UITextField *t=field(bar,libraryQuery,@"폴더 또는 세트 검색",box(41,0,usable-50,44),6);
    t.borderStyle=0;t.backgroundColor=[UIColor clearColor];t.accessibilityLabel=@"폴더 또는 세트 검색";
    scroll=scroller(box(left,top+110,usable,bottom-top-110));scroll.keyboardDismissMode=1;
    listQLibrary(YES);
}
