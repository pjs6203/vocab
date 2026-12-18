// Quiz setup stays short. The two deeper lists retain every original option.
static BOOL supportsChapters(void){
    return !quizSet(cfg).length&&(EQ(cfg[@"source"],@"main")||EQ(cfg[@"source"],@"appendix"));
}
static Str bookSummary(void){
    Arr selected=cfg[@"books"];long chapters=0;
    for(Str key in selected)chapters+=Count(cfg[@"units"][key]);
    Str value=Count(selected)==Count(books)?@"전체 교재":Count(selected)==1?F(@"V%@",selected.firstObject):F(@"%ld권",Count(selected));
    if(!chapters||!supportsChapters())return value;
    if(Count(selected)==1)return F(@"%@ · %ld개 단원",value,chapters);
    return F(@"%@ · 일부 단원",value);
}
static void selectBook(Str v){
    Arr selected=cfg[@"books"];
    List b=[selected mutableCopy];
    if(!v.length||(b.count==1&&Has(b,v)))b=[books mutableCopy];
    else if(Count(b)==Count(books))b=[@[v] mutableCopy];
    else if(Has(b,v))[b removeObject:v];else Add(b,v);
    cfg[@"books"]=b;
    Dict d=[cfg[@"units"] mutableCopy]?:DictNew();
    for(Str k in [d allKeys])if(!Has(b,k))[d removeObjectForKey:k];
    if(!v.length)d=DictNew();
    cfg[@"units"]=d;save();selection();redraw();
}
static void showScope(void){
    screen(supportsChapters()?@"교재 및 단원":@"교재",0,NO);
    Arr selected=cfg[@"books"];BOOL all=Count(selected)==Count(books);
    checkRow(@"전체 교재",all&&!Count(cfg[@"units"]),^{selectBook(@"");});
    for(Str v in books)checkRow(F(@"V%@",v),(!all||Count(cfg[@"units"]))&&Has(selected,v),^{selectBook(v);});
    if(supportsChapters()){
        groupLabel(@"단원");
        for(Str v in books){
            if(!Has(selected,v))continue;
            long n=Count(cfg[@"units"][v]);
            settingRow(F(@"V%@",v),n?F(@"%ld개 단원",n):@"전체",NO,^{pickBook=v;pickFilter=@"";push(@"units");});
        }
    }
    finishScroll();
}
static void showMoreQuiz(void){
    screen(@"세부 설정",0,NO);
    groupLabel(@"문제와 해설");
    toggle(@"문제 순서 섞기",cfg,@"random");
    toggle(@"채점 후 예문 표시",cfg,@"examples");
    toggle(@"보기와 예문 가리기",opt,@"quizMask");
    gapGroup();
    optionRow(@"오답 보기",@"distractors",@[@"무작위",@"같은 품사",@"혼동어 우선"],@[@"random",@"pos",@"similar"]);
    if(!EQ(cfg[@"direction"],@"gap")&&supportsChapters())toggle(@"교재 뜻 우선",cfg,@"byBook");
    gapGroup();
    singleAction(@"퀴즈 설정 초기화",red,^{
        confirm(@"퀴즈 설정 초기화",@"진행 중인 퀴즈는 유지됩니다.",@"초기화",^{
            db[@"config"]=cfg=initial();opt[@"quizMask"]=@NO;openQuiz=NO;
            touch(@"opt");redraw();
        });
    });
    finishScroll();
}
static void resumeRow(void){
    BOOL done=Int(progress[@"end"])>0;long n=0;
    for(NSNumber *a in progress[@"answers"])if(Int(a)>=0)n++;
    double h=58;
    insetRow(h);
    Str title=done?@"최근 결과":@"이어서 풀기";
    Str value=F(@"%ld / %ld",n,total());
    symbol(scroll,done?@"chart.bar.fill":@"play.fill",accent,box(16,y+17,20,21));
    UILabel *l=label(scroll,title,17,YES,ink,box(47,y+2,usable*.48-30,50));l.font=[UIFont systemFontOfSize:17 weight:.28];
    UILabel *v=label(scroll,value,15,NO,muted,box(usable*.55,y+2,usable*.45-39,50));v.textAlignment=2;
    l.accessibilityElementsHidden=v.accessibilityElementsHidden=YES;
    symbol(scroll,@"chevron.right",[ink colorWithAlphaComponent:.4],box(usable-27,y+20,11,15));
    if(!done){
        area(scroll,box(16,y+h-7,usable-32,2),lineColor,1);
        if(n)area(scroll,box(16,y+h-7,(usable-32)*n/hi(1,total()),2),accent,1);
    }
    button(scroll,@"",box(0,y,usable,h),ink,nil,16,^{
        // The timer may have ended since this row was created.
        openQuiz=NO;filter=0;gridStart=0;push(Int(progress[@"end"])?@"results":@"play");
    }).accessibilityLabel=F(@"%@, %@",title,value);
    y+=h;gapGroup();
}
static void quizOptions(long available){
    groupLabel(@"문제 구성");
    Str key=quizSet(cfg);
    List sources=[@[@"main",@"appendix",@"both",@"stars"] mutableCopy],labels=[@[@"단어장",@"부록",@"통합",@"즐겨찾기"] mutableCopy];
    if(qLibrary){Add(sources,@"archive");Add(labels,@"Quizlet");}
    if(Count(db[@"imports"])){Add(sources,@"mine");Add(labels,@"내 세트");}
    Str name=qScope(key)?@"Quizlet":key.length?@"내 세트":sourceName(cfg[@"source"]);
    Str selected=qScope(key)?@"archive":key.length?@"mine":cfg[@"source"];
    menuValue(@"출제 범위",name,labels,sources,selected,^(Str choice){
        if(EQ(choice,@"archive")){presentQLibrary(YES);return;}
        if(EQ(choice,@"mine")){
            presentSets(YES);return;
        }else{
            if(!key.length&&EQ(choice,cfg[@"source"]))return;
            [cfg removeObjectForKey:@"localSet"];cfg[@"source"]=choice;
        }
        cfg[@"units"]=DictNew();save();redraw();
    });
    if(key.length){
        if(qScope(key))settingRow(@"폴더 및 세트",localNames[key],NO,^{presentQLibrary(YES);});
        else settingRow(@"세트",localNames[key],NO,^{presentSets(YES);});
        optionRow(@"대상",@"source",@[@"전체",@"즐겨찾기"],@[@"main",@"stars"]);
        if(EQ(cfg[@"direction"],@"gap"))hint(@"예문 빈칸은 기본 사전에 빈칸 예문이 있는 단어만 출제됩니다.");
    }else settingRow(supportsChapters()?@"교재 및 단원":@"교재",bookSummary(),NO,^{push(@"scope");});
    Str countLabel=EQ(cfg[@"count"],@"all")?F(@"전체 (%ld)",available):F(@"%@문항",cfg[@"count"]);
    Arr counts=@[@"10",@"20",@"30",@"50",@"100",@"all",@"custom"];
    menuValue(@"문항 수",countLabel,@[@"10문항",@"20문항",@"30문항",@"50문항",@"100문항",F(@"전체 (%ld)",available),@"직접 입력…"],counts,Has(counts,cfg[@"count"])?cfg[@"count"]:@"custom",^(Str value){
        if(EQ(value,@"custom")){push(@"count");return;}
        cfg[@"count"]=value;save();redraw();
    });
    if(!available)hint(@"선택한 범위에 출제할 단어가 없습니다.");
    else if(!EQ(cfg[@"count"],@"all")&&Int(cfg[@"count"])>available)hint(F(@"이 범위에서 출제할 수 있는 문항은 %ld개입니다.",available));
    optionRow(@"문제 유형",@"direction",@[@"뜻 고르기",@"단어 고르기",@"혼합",@"예문 빈칸"],@[@"meaning",@"word",@"mixed",@"gap"]);
    gapGroup();groupLabel(@"진행 방식");
    BOOL instant=On(cfg[@"instant"]);
    menuValue(@"채점 방식",instant?@"즉시 채점":@"제출 후 채점",@[@"즉시 채점",@"제출 후 채점"],@[@"now",@"after"],instant?@"now":@"after",^(Str value){
        cfg[@"instant"]=@(EQ(value,@"now"));save();redraw();
    });
    BOOL timed=On(cfg[@"timed"]);
    Arr times=@[@"off",@"5",@"10",@"15",@"20",@"30",@"60",@"custom"];
    Str currentTime=timed?(Has(times,cfg[@"minutes"])?cfg[@"minutes"]:@"custom"):@"off";
    menuValue(@"시간 제한",timed?F(@"%@분",cfg[@"minutes"]):@"없음",@[@"없음",@"5분",@"10분",@"15분",@"20분",@"30분",@"60분",@"직접 입력…"],times,currentTime,^(Str value){
        if(EQ(value,@"custom")){push(@"minutes");return;}
        cfg[@"timed"]=@(!EQ(value,@"off"));
        if(On(cfg[@"timed"]))cfg[@"minutes"]=value;
        save();redraw();
    });
    settingRow(@"세부 설정",On(cfg[@"random"])?@"무작위 순서":@"기본 순서",NO,^{push(@"moreQuiz");});
    endGroup();
}
// Each lane hosts the existing native controls. Only the containing view
// scrolls, so there is no second pan gesture competing with the tab pager.
static UIScrollView *setupLane(UIView *parent,double x,double w){
    UIScrollView *lane=[[UIScrollView alloc]initWithFrame:box(x,0,w,1)];
    lane.contentInsetAdjustmentBehavior=2;lane.scrollEnabled=NO;lane.scrollsToTop=NO;
    [parent addSubview:lane];return lane;
}
static void padSetup(long available,long n,Str title){
    double saved=usable,span=surface.setupWidth;
    double gap=span>=880?42:26;
    double first=__builtin_floor((span-gap)*.54),second=span-gap-first;
    UIScrollView *form=scroller(box(surface.setupX,top+62,span,bottom-top-62-quizLift()));
    scroll=setupLane(form,0,first);usable=first;y=8;
    quizOptions(available);
    double formHeight=y;scroll.frame=box(0,0,first,formHeight);
    scroll=setupLane(form,first+gap,second);usable=second;y=8;
    groupLabel(@"퀴즈");
    if(quiz)resumeRow();
    VButton *begin=button(scroll,title,box(0,y,second,54),bg,accent,18,^{launch();});
    begin.enabled=n>0;begin.alpha=n?1:.35;begin.layer.cornerRadius=27;y+=72;
    groupLabel(@"키보드 단축키");
    Arr names=@[@"보기 선택",@"즐겨찾기 전환",@"이전 · 다음 문항",@"다음 · 제출 확인",@"가리기 전환",@"발음 듣기"];
    Arr keys=@[@"1 – 4",@"F",@"←   →",@"Return",@"Space",@"P"];
    for(long i=0;i<Count(names);i++){
        insetRow(46);
        label(scroll,names[i],15,NO,ink,box(16,y,second-112,46));
        label(scroll,keys[i],15,YES,muted,box(second-96,y,80,46)).textAlignment=2;
        y+=46;
    }
    endGroup();scroll.frame=box(first+gap,0,second,y);
    form.contentSize=CGSizeMake(span,mx(formHeight,y)+22);
    scroll=form;usable=saved;
}
static void showQuiz(void){
    double x=surface.setupX,span=surface.setupWidth;
    UILabel *title=label(root,@"퀴즈",27,YES,ink,box(x+3,top+4,span-64,44));
    title.font=[UIFont systemFontOfSize:27 weight:.4];
    roundIcon(root,@"gearshape",@"설정",x+span-44,top+4,^{settings();});
    candidates=pool(cfg);
    long available=Count(candidates);
    long n=EQ(cfg[@"count"],@"all")?available:lo(Int(cfg[@"count"]),available);
    Str start=n?F(@"%ld문항 시작",n):@"퀴즈 시작";
    if(surface.bookColumns){padSetup(available,n,start);return;}
    scroll=scroller(box(left,top+56,usable,bottom-top-56-72-quizLift()));y=6;
    if(quiz)resumeRow();
    quizOptions(available);finishScroll();
    primary(start,n>0,^{launch();});
}
