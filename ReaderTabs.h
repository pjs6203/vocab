#import "FavoriteDelta.h"
// Each reader owns its list, height cache and revealed words. UIKit can ask
// for rows on both sides of a swipe, including during interactive navigation.
static UIScrollView *pager,*quizScroll;
static UIView *panes[4],*tools[3],*badges[4],*dock,*lens;
static UILabel *tabLabels[4];
static UIImageView *glyphs[4];
static VButton *hits[4];
static UITableView *readers[3];
static UITextField *fields[3];
static Arr snapshots[3],previousStars;
static Map tabState[3],previousOpt;
static BOOL previousExactType;
static Dict heights[3];
static NSMutableSet *opened[3];
static long chosen=-1,lit=-1,queuedTab=-1;
static BOOL autoSliding;
static BOOL parking,filterPending,quizDirty=YES,oldOpaque;
static CGRect oldSurface;
static TabFlight flight;
static Arr quizContext;
static long lastQRevision;
static UISegmentedControl *starSource;
static void updateStarSource(void){
    if(!starSource)return;
    [starSource setTitle:F(@"Vocab  %ld",Count(stars)) forSegmentAtIndex:0];
    [starSource setTitle:F(@"Quizlet  %ld",qCount(qAll)) forSegmentAtIndex:1];
    starSource.selectedSegmentIndex=qScope(tabState[2][@"v"])?1:0;
}
static void openTab(long i);
static void drawTools(long i);
static void buildQuizPane(void);
static long readerIndex(Str m){return EQ(m,@"appendix")?1:EQ(m,@"stars")?2:0;}
static Str readerMode(long i){return i==0?@"main":i==1?@"appendix":@"stars";}
static void saveTab(void){
    long i=readerIndex(mode);
    tabState[i]=@{@"v":book?:@"",@"u":unit?:@"",@"sort":sort?:@"order",@"q":query?:@"",@"search":@(searchOpen)};
    snapshots[i]=rows;heights[i]=cache;opened[i]=revealed;
}
static void flushFilter(void){
    [NSObject cancelPreviousPerformRequestsWithTarget:app selector:@selector(filter) object:nil];
    if(filterPending)[app filter];
}
static void bindTab(long i){
    if(chosen!=i)clearReaderFocus();
    chosen=i;
    if(i==3){
        page=@"quiz";table=nil;find=nil;scroll=quizScroll;
    }else{
        Map state=tabState[i];
        mode=readerMode(i);book=state[@"v"];unit=state[@"u"];query=state[@"q"];sort=state[@"sort"];
        searchOpen=On(state[@"search"]);rows=snapshots[i];cache=heights[i];revealed=opened[i];
        page=@"read";scroll=nil;table=readers[i];find=fields[i];
    }
    for(int n=0;n<4;n++){
        panes[n].accessibilityElementsHidden=n!=i;
        panes[n].userInteractionEnabled=n==i;
        if(n<3)readers[n].scrollsToTop=n==i;
    }
    quizScroll.scrollsToTop=i==3;
    if(!drawing)focusStudyPage();
}
static void badgeUpdate(void){
    for(long i=0;i<4;i++)badges[i].hidden=!incoming.count;
}
static void emptyState(long i){
    UITableView *v=readers[i];
    [[v viewWithTag:987] removeFromSuperview];
    if(snapshots[i].count)return;
    UIView *empty=area(v,box(left,46,usable,140),[UIColor clearColor],0);empty.tag=987;
    if(i==0&&!Count(C[@"order"])&&![tabState[i][@"q"] length]&&![tabState[i][@"v"] length]){
        symbol(empty,@"book",muted,box((usable-36)*.5,9,36,36));
        label(empty,@"단어장 없음",18,YES,ink,box(4,56,usable-8,29)).textAlignment=1;
        label(empty,@"설정에서 세트를 가져올 수 있습니다.",15,NO,muted,box(4,88,usable-8,25)).textAlignment=1;
        return;
    }
    BOOL none=i==2&&![tabState[2][@"q"] length];
    symbol(empty,none?@"star":@"magnifyingglass",none?gold:muted,box((usable-36)*.5,9,36,36));
    label(empty,none?@"즐겨찾기 없음":@"검색 결과 없음",18,YES,ink,box(4,56,usable-8,29)).textAlignment=1;
}
static void loadRows(long i,BOOL reset){
    UITableView *v=readers[i];
    if(v==table)clearReaderFocus();
    [v reloadData];
    if(reset||!snapshots[i].count)[v setContentOffset:CGPointMake(0,0) animated:NO];
    emptyState(i);
}
// Repeated terms in one list share their reveal state without reloading
// either row. Offscreen rows receive the current state in willDisplayCell.
static void revealWord(Str w,NSMutableSet *visibleWords){
    BOOL open=!Has(visibleWords,w);
    if(open)[visibleWords addObject:w];else [visibleWords removeObject:w];
    for(long i=0;i<3;i++)if(opened[i]==visibleWords){
        UITableView *v=readers[i];Arr data=snapshots[i];
        for(NSIndexPath *path in v.indexPathsForVisibleRows){
            if(path.row>=Count(data)||!EQ(data[path.row][0],w))continue;
            revealInside([v cellForRowAtIndexPath:path].contentView,open,YES);
        }
    }
}
static void refreshBookmarks(void){
    if(!pager||(EQ(previousStars,stars)&&lastQRevision==qRevision))return;
    BOOL qChanged=lastQRevision!=qRevision;lastQRevision=qRevision;
    updateStarSource();
    Map s=tabState[2];
    Arr old=snapshots[2],oldWords=previousStars;
    Arr next=selectRows(@"stars",s[@"v"],@"",s[@"q"],s[@"sort"]);
    if(EQ(s[@"sort"],@"random")||(![s[@"v"] length]&&EQ(s[@"sort"],@"order")&&Count(next)==Count(old))){
        // Editing one favorite must not reshuffle all the remaining rows.
        Dict needed=DictNew();List stable=ListNew();
        for(Arr r in next)needed[r[0]]=r;
        for(Arr r in old)if(needed[r[0]]){Add(stable,r);[needed removeObjectForKey:r[0]];}
        for(Arr r in next)if(needed[r[0]])Add(stable,r);
        next=stable;
    }
    if(EQ(cfg[@"source"],@"stars")){
        quizDirty=YES;
        if(chosen==3&&atHome())buildQuizPane();
    }
    previousStars=[stars copy];
    for(long i=0;i<2;i++){
        for(NSIndexPath *p in readers[i].indexPathsForVisibleRows){
            if(p.row>=Count(snapshots[i]))continue;
            Str term=snapshots[i][p.row][0];
            if(qItem(term)?!qChanged:Has(oldWords,term)==Has(stars,term))continue;
            UIView *body=[readers[i] cellForRowAtIndexPath:p].contentView;
            VButton *b=(VButton*)[body viewWithTag:991];
            styleFavorite(b,term);
        }
    }
    if(EQ(old,next))return;
    FavoriteDelta edit=favoriteDelta(Count(old),Count(next),^int(long a,long b){return EQ(old[a][0],next[b][0]);});
    if(chosen==2)clearReaderFocus();
    snapshots[2]=next;
    if(EQ(mode,@"stars")){rows=next;cache=heights[2];}
    UITableView *v=readers[2];
    if(edit.countChange){
        Arr paths=@[[NSIndexPath indexPathForRow:edit.index inSection:0]];
        BOOL animate=chosen==2&&atHome()&&v.window&&!UIAccessibilityIsReduceMotionEnabled();
        Action apply=^{
            if(edit.countChange<0)[v deleteRowsAtIndexPaths:paths withRowAnimation:animate?3:5];
            else [v insertRowsAtIndexPaths:paths withRowAnimation:animate?3:5];
        };
        if(animate)apply();else [UIView performWithoutAnimation:apply];
        emptyState(2);
    }else{
        // Only bulk replacement (backup restore, imported data or remote sync).
        [UIView performWithoutAnimation:^{loadRows(2,NO);}];
    }
}
static void changeSearch(long i,BOOL open){
    if(i!=chosen||!atHome())return;
    [NSObject cancelPreviousPerformRequestsWithTarget:app selector:@selector(filter) object:nil];
    clearReaderFocus();filterPending=NO;searchOpen=open;
    if(!open){
        [find resignFirstResponder];
        if(query.length){query=@"";rebuild();saveTab();loadRows(i,YES);}
    }
    saveTab();
    dissolve(tools[i],.18,^{drawTools(i);});
    find=fields[i];if(open)[find becomeFirstResponder];else focusStudyPage();
}
static UIMenu *readerDisplayMenu(long i){
    Arr keys=@[@"example",@"translation",@"synonyms",@"confusables",@"topics"];
    Arr titles=@[@"영어 예문",@"예문 해석",@"유의어",@"혼동어",@"같은 주제"];
    List items=ListNew();
    for(long j=0;j<Count(keys);j++){
        Str key=keys[j];
        if(EQ(key,@"translation")&&!On(opt[@"example"]))continue;
        UIAction *item=[UIAction actionWithTitle:titles[j] image:nil identifier:nil handler:^(UIAction *action){
            if(i!=chosen||!EQ(page,@"read")||moving)return;
            setOption(key,!On(opt[key]));
            render();
        }];
        item.state=On(opt[key])?1:0;Add(items,item);
    }
    return [UIMenu menuWithTitle:@"표시 항목" image:[UIImage systemImageNamed:@"text.alignleft"] identifier:nil options:0 children:items];
}
static void drawTools(long i){
    double usable=surface.readerWidth;
    UIView *bar=tools[i];clear(bar);fields[i]=nil;badges[i]=nil;
    if(i==2&&starSource)starSource.selectedSegmentIndex=qScope(tabState[2][@"v"])?1:0;
    Map s=tabState[i];Str v=s[@"v"],u=s[@"u"];
    if(On(s[@"search"])){
        UIView *fieldShell=glass(bar,box(0,0,usable-52,44),NO);
        symbol(fieldShell,@"magnifyingglass",muted,box(14,12,19,20));
        UITextField *input=field(fieldShell,s[@"q"],@"영단어 또는 뜻 검색",box(41,0,usable-102,44),1);
        input.borderStyle=0;input.backgroundColor=[UIColor clearColor];input.accessibilityLabel=@"영단어 또는 뜻 검색";
        fields[i]=input;
        roundIcon(bar,@"xmark",@"검색 닫기",usable-44,0,^{changeSearch(i,NO);});
        return;
    }
    // A plain scope title and a single compact toolbar keep focus on the word.
    double right=usable-94;
    Str name=imported(v)?localNames[v]:!v.length?@"전체 교재":!u.length?F(@"V%@",v):F(@"V%@ · %@",v,unitName(readerMode(i),v,u));
    UILabel *scope=label(bar,name,18,YES,ink,box(1,0,right-26,44));
    scope.font=[UIFont systemFontOfSize:21 weight:.35];scope.minimumScaleFactor=.82;scope.lineBreakMode=4;scope.accessibilityElementsHidden=YES;
    double textW=mn(right-26,__builtin_ceil([scope sizeThatFits:CGSizeMake(3000,44)].width));
    scope.frame=box(1,0,textW,44);
    symbol(bar,@"chevron.down",muted,box(textW+8,16,13,13));
    button(bar,@"",box(0,0,right-4,44),ink,nil,16,^{push(@"shelf");}).accessibilityLabel=F(@"교재 선택, %@",name);
    UIView *actions=glass(bar,box(right,0,94,44),NO);
    Arr names=@[@"기본순",@"A–Z",@"Z–A",@"무작위"],values=@[@"order",@"az",@"za",@"random"];
    Str value=s[@"sort"];long idx=[values indexOfObject:value];
    Str order=idx==NSNotFound?names.firstObject:names[idx];
    icon(actions,@"magnifyingglass",@"검색",2,1,ink,^{changeSearch(i,YES);}).frame=box(2,0,44,44);
    VButton *more=icon(actions,@"ellipsis",@"더 보기",48,1,ink,nil);
    more.frame=box(48,0,44,44);
    List orders=ListNew();
    for(long j=0;j<4;j++){
        Str next=values[j];
        UIAction *action=[UIAction actionWithTitle:names[j] image:nil identifier:nil handler:^(UIAction *e){
            if(i!=chosen||!EQ(page,@"read")||moving)return;
            if(!EQ(next,@"random")&&EQ(sort,next))return;
            sort=next;rebuild();saveTab();loadRows(i,YES);drawTools(i);
        }];
        action.state=EQ(next,value)?1:0;Add(orders,action);
    }
    UIMenu *arrange=[UIMenu menuWithTitle:F(@"정렬 · %@",order) image:[UIImage systemImageNamed:@"arrow.up.arrow.down"] identifier:nil options:0 children:orders];
    BOOL masked=On(opt[@"mask"]);
    UIAction *mask=[UIAction actionWithTitle:masked?@"뜻과 예문 표시":@"뜻과 예문 가리기" image:[UIImage systemImageNamed:masked?@"eye":@"eye.slash"] identifier:nil handler:^(UIAction *e){
        if(i!=chosen||!atHome()||moving)return;
        opt[@"mask"]=@(!On(opt[@"mask"]));touch(@"opt");render();
    }];
    UIAction *prefs=[UIAction actionWithTitle:@"설정" image:[UIImage systemImageNamed:@"gearshape"] identifier:nil handler:^(UIAction *e){if(i==chosen&&atHome())settings();}];
    more.menu=[UIMenu menuWithTitle:@"" children:@[mask,readerDisplayMenu(i),arrange,prefs]];more.showsMenuAsPrimaryAction=YES;
    badges[i]=area(bar,box(usable-9,2,7,7),accent,3.5);badges[i].userInteractionEnabled=NO;
    badges[i].hidden=!incoming.count;
}
static void buildQuizPane(void){
    UIView *savedRoot=root;Str savedPage=page;UIScrollView *savedScroll=scroll;
    double savedY=y,offset=quizScroll.contentOffset.y;
    root=panes[3];page=@"quiz";endGroup();clear(root);
    showQuiz();quizScroll=scroll;quizScroll.scrollsToTop=chosen==3;
    badges[3]=area(root,box(surface.setupX+surface.setupWidth-9,top+6,7,7),accent,3.5);
    badges[3].userInteractionEnabled=NO;badges[3].hidden=!incoming.count;
    scroll.contentOffset=CGPointMake(0,mn(mx(0,offset),mx(0,scroll.contentSize.height-scroll.bounds.size.height)));
    endGroup();root=savedRoot;page=savedPage;scroll=EQ(page,@"quiz")?quizScroll:savedScroll;y=savedY;
    quizDirty=NO;
}
static void prepareQuiz(void){
    Arr context=@[mode,book?:@"",unit?:@""];
    if(!EQ(quizContext,context)){
        quizContext=context;
        if(imported(book)){
            cfg[@"source"]=mode;cfg[@"localSet"]=book;cfg[@"books"]=books;cfg[@"units"]=DictNew();quizDirty=YES;
        }else if(book.length||EQ(mode,@"stars")||quizSet(cfg).length){
            [cfg removeObjectForKey:@"localSet"];
            cfg[@"source"]=mode;cfg[@"books"]=book.length?@[book]:books;
            cfg[@"units"]=unit.length?@{book:@[unit]}:DictNew();
            quizDirty=YES;
        }
    }
    if(quizDirty)buildQuizPane();
}

#import "TabStrip.h"
static void rebuildHome(long dest){
    clearReaderFocus();stopAutoSlide();parking=YES;
    double offsets[3]={0};long anchors[3]={0};
    for(long i=0;i<3;i++){
        UITableView *v=readers[i];
        offsets[i]=v.contentOffset.y;anchors[i]=v.indexPathsForVisibleRows.firstObject.row;
        v.delegate=nil;v.dataSource=nil;
        if(!tabState[i]){
            tabState[i]=@{@"v":@"",@"u":@"",@"sort":@"order",@"q":@"",@"search":@NO};
            snapshots[i]=selectRows(readerMode(i),@"",@"",@"",@"order");opened[i]=[NSMutableSet new];
        }
        heights[i]=DictNew();
    }
    pager.delegate=nil;starSource=nil;clear(root);
    oldOpaque=UIAccessibilityIsReduceTransparencyEnabled();
    oldSurface=box(surface.readerX,top,width,height);
    geometry=dockMetrics(width,usable,top,bottom);
    pager=[[UIScrollView alloc]initWithFrame:box(0,0,width,height)];
    pager.contentInsetAdjustmentBehavior=2;pager.scrollsToTop=NO;pager.pagingEnabled=YES;
    pager.directionalLockEnabled=YES;pager.bounces=NO;pager.showsHorizontalScrollIndicator=NO;
    pager.showsVerticalScrollIndicator=NO;pager.contentSize=CGSizeMake(width*4,height);
    root.backgroundColor=bg;[root addSubview:pager];
    for(long i=0;i<4;i++){
        double left=surface.readerX,usable=surface.readerWidth;
        panes[i]=area(pager,box(i*width,0,width,height),i==3?hex(0x101012):bg,0);
        panes[i].clipsToBounds=YES;
        if(i==3)continue;
        tools[i]=area(panes[i],box(left,top+4,usable,44),[UIColor clearColor],0);
        drawTools(i);
        double t=top+(surface.bookColumns?65:56);
        if(surface.bookColumns)area(panes[i],box(left,t-6,usable,.5),lineColor,0);
        if(i==2&&qLibrary){
            starSource=picker(panes[i],@[@"Vocab",@"Quizlet"],0,box(left,t,surface.bookColumns?mn(415,usable):usable,34),^(long selected){
                if(moving||chosen!=2||!atHome()){updateStarSource();return;}
                gotoReader(@"stars",selected?qAll:@"",@"",@"");
            });
            updateStarSource();t+=42;
        }
        // Scroll and clip at the page edges, not where the first glyph starts.
        // Tablet dock has its own band. Even a middle row never disappears
        // under a floating button while reading or selecting from a keyboard.
        double edge=surface.pad?geometry.y-9:height;
        double covered=surface.pad?0:height-geometry.y;
        UITableView *v=[[UITableView alloc]initWithFrame:box(0,t,width,edge-t) style:0];
        readers[i]=v;v.tag=401+i;v.separatorStyle=0;v.backgroundColor=bg;
        v.estimatedRowHeight=surface.bookColumns?(On(opt[@"tight"])?104:145):(On(opt[@"tight"])?148:208);v.contentInsetAdjustmentBehavior=2;
        v.keyboardDismissMode=1;v.directionalLockEnabled=YES;v.scrollsToTop=NO;
        v.contentInset=UIEdgeInsetsMake(0,0,covered+12,0);
        v.verticalScrollIndicatorInsets=UIEdgeInsetsMake(0,0,covered+4,surface.pad?8:left-1);
        v.dataSource=app;v.delegate=app;[panes[i] addSubview:v];emptyState(i);
        if(offsets[i]>0&&!(freshReader&&dest==i)&&anchors[i]<Count(snapshots[i]))
            [v scrollToRowAtIndexPath:[NSIndexPath indexPathForRow:anchors[i] inSection:0] atScrollPosition:1 animated:NO];
    }
    // Realize the first visible cells before the first swipe, never in didScroll.
    for(int i=0;i<3;i++)[readers[i] layoutIfNeeded];
    buildQuizPane();chosen=dest;mountDock();pager.delegate=app;parkAt(dest);
}
static void drawHome(void){
    BOOL reader=EQ(page,@"read");
    long dest=reader?readerIndex(mode):3;
    BOOL first=!pager;
    BOOL resize=first||oldSurface.size.width!=width||oldSurface.size.height!=height||
        oldSurface.origin.x!=surface.readerX||oldSurface.origin.y!=top||oldOpaque!=UIAccessibilityIsReduceTransparencyEnabled()||
        geometry.y!=dockMetrics(width,usable,top,bottom).y;
    BOOL changeType=!surface.pad&&previousExactType!=On(db[@"phoneExactType"]);
    if(!surface.pad)previousExactType=On(db[@"phoneExactType"]);
    BOOL prefs=changeType||!EQ(previousOpt,opt);
    BOOL maskChanged=On(previousOpt[@"mask"])!=On(opt[@"mask"]);
    BOOL resizedText=changeType;
    if(prefs)for(Str key in @[@"wordPx",@"meaningPx",@"examplePx",@"tight",@"synonyms",@"confusables",@"topics",@"example",@"translation"]){
        if(!EQ(previousOpt[key],opt[key])){resizedText=YES;break;}
    }
    BOOL reload=reader&&(freshReader||snapshots[dest]!=rows||heights[dest]!=cache);
    Map oldHeader=reader?tabState[dest]:nil;
    if(reader)saveTab();
    if(first){previousStars=[stars copy];lastQRevision=qRevision;}
    if(prefs){previousOpt=[opt copy];quizDirty=YES;}
    if(resize){
        rebuildHome(dest);
    }else{
        if(maskChanged||resizedText){
            for(long i=0;i<3;i++)if(!On(tabState[i][@"search"]))drawTools(i);
        }else if(reader&&!EQ(oldHeader,tabState[dest]))drawTools(dest);
        for(long i=0;i<3;i++){
            UITableView *v=readers[i];
            if(!resizedText&&!(i==dest&&reload)){
                if(maskChanged){
                    [opened[i] removeAllObjects];
                    for(NSIndexPath *index in v.indexPathsForVisibleRows){
                        if(index.row>=Count(snapshots[i]))continue;
                        setWordMask([v cellForRowAtIndexPath:index].contentView,snapshots[i][index.row][0],opened[i],i==dest);
                    }
                }
                continue;
            }
            NSIndexPath *firstVisible=v.indexPathsForVisibleRows.firstObject;
            long anchor=firstVisible.row;
            double delta=firstVisible?v.contentOffset.y-[v rectForRowAtIndexPath:firstVisible].origin.y:0;
            heights[i]=DictNew();
            if(maskChanged||(i==dest&&reload))[opened[i] removeAllObjects];
            loadRows(i,i==dest&&reload);
            if(prefs&&!(i==dest&&reload)&&firstVisible&&anchor<Count(snapshots[i])){
                [v layoutIfNeeded];
                CGRect rect=[v rectForRowAtIndexPath:firstVisible];
                double fixed=rect.origin.y+mn(mx(0,delta),mx(0,rect.size.height-1));
                double limit=mx(0,v.contentSize.height+v.contentInset.bottom-v.bounds.size.height);
                [v setContentOffset:CGPointMake(0,mn(limit,fixed)) animated:NO];
            }
        }
        if(dest==3)buildQuizPane();
        if(dest!=chosen||freshReader)parkAt(dest);else bindTab(dest);
    }
    freshReader=NO;
    refreshBookmarks();badgeUpdate();
}
