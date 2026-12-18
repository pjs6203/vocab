static void compactSettings(void){
    screen(@"설정",0,NO);
    groupLabel(@"가리기");
    toggle(@"뜻과 예문",opt,@"mask");
    toggle(@"퀴즈 보기와 예문",opt,@"quizMask");
    gapGroup();
    groupLabel(@"단어장");
    navigationRow(@"글자 크기와 간격",F(@"%ld pt",readerPoints(@"wordPx")),@"textformat.size",^{push(@"type");});
    navigationRow(@"표시 항목",@"",@"text.alignleft",^{push(@"reading");});
    gapGroup();
    groupLabel(@"데이터");
    navigationRow(@"Quizlet 가져오기",@"",@"square.and.arrow.down",^{
        if(surface.pad&&prefIndex==PrefImport)push(@"import");else openImport();
    });
    menuRow(@"동기화 및 백업",@"새 기록",@"arrow.triangle.2.circlepath",ink,1,^{push(@"sync");}).tag=SettingsSyncRow;
    refreshAccountUI();
    if(!writeOK)hint(@"저장 공간이 부족합니다. 변경 사항을 저장하지 못했습니다.");
    y+=26;
    UILabel *credit=label(scroll,@"Vocab 1.4.3",13,NO,muted,box(0,y,usable,24));
    credit.textAlignment=1;y+=24;
    finishScroll();
}
// Keep the controls in place and update only the example on the tablet.
static void displaySample(void){
    UIView *sample=[scroll viewWithTag:783];
    if(!sample)return;
    clear(sample);
    ReadingType styles=readerType();
    Arr d=@[@"단어",@"품사",@"뜻",@"영어 예문",@"예문 해석",@[@"단어 1",@"단어 2"],@[@"단어 3"]];
    double w=sample.bounds.size.width-34;
    BOOL tight=On(opt[@"tight"]);
    double column=mx(144,phoneMeasure(d[0],styles.word,YES,4000).width+25);
    if(w-column<280)column=0;
    double term=line(sample,d[0],styles.word,YES,ink,17,17,column?column-18:w);
    double x=17+column,span=w-column;
    double t=line(sample,F(@"%@. %@",d[1],d[2]),styles.meaning,YES,ink,x,column?21:term+6,span);
    if(On(opt[@"example"])){
        t=exampleText(sample,d[3],On(opt[@"translation"])?d[4]:nil,x,t+(tight?5:10),
                      span,styles.example,styles.translation,tight?2:5,NO);
    }
    if(On(opt[@"synonyms"]))
        t=line(sample,F(@"유의어    %@  ·  %@",d[5][0],d[5][1]),14,NO,hex(0xa5c4ef),x,t+(tight?8:13),span);
    if(On(opt[@"confusables"]))
        t=line(sample,F(@"혼동어    %@",d[6][0]),14,NO,accent,x,t+(tight?4:9),span);
    double height=mx(t,term)+17;
    sample.frame=box(0,sample.frame.origin.y,w+34,height);
    scroll.contentSize=CGSizeMake(w+34,sample.frame.origin.y+height+24);
}
static void readingRows(void){
    groupLabel(@"예문");
    toggle(@"영어 예문",opt,@"example");
    toggle(@"예문 해석",opt,@"translation");
    gapGroup();
    groupLabel(@"관련 단어");
    toggle(@"유의어",opt,@"synonyms");
    toggle(@"혼동어",opt,@"confusables");
    toggle(@"같은 주제",opt,@"topics");
    gapGroup();
    singleAction(@"보기 설정 초기화",red,^{
        confirm(@"보기 설정을 초기화하시겠습니까?",@"글자 크기와 간격, 가리기, 표시 항목이 기본값으로 돌아갑니다.",@"초기화",^{
            if(!surface.pad)[db removeObjectForKey:@"phoneExactType"];
            db[@"opt"]=opt=[defaults() mutableCopy];[revealed removeAllObjects];openQuiz=NO;touch(@"opt");redraw();
        });
    });
    if(padPref(PrefReading)){
        gapGroup();groupLabel(@"미리보기");
        area(scroll,box(0,y,usable,1),tile,18).tag=783;
        displaySample();
    }else finishScroll();
}
// Fixed preview bounds let a held stepper update without moving the control.
static void updatePreview(void){
    if(padPref(PrefReading)){displaySample();return;}
    if(!EQ(page,@"type")&&!padPref(PrefType))return;
    UIView *sample=[scroll viewWithTag:770];
    if(!sample)return;
    ReadingType sizes=readerType();
    double word=sizes.word,def=sizes.meaning,ex=sizes.example;
    BOOL tight=On(opt[@"tight"]);
    double heights[3]={word*1.25+2,def*1.35+2,ex*1.35+2};
    double spaces[3]={tight?2:7,tight?4:10,0};
    if(!surface.pad){spaces[0]=tight?2:5;spaces[1]=tight?5:9;}
    double top=(sample.bounds.size.height-heights[0]-heights[1]-heights[2]-spaces[0]-spaces[1])/2;
    for(int i=0;i<3;i++){
        UILabel *l=(UILabel*)[sample viewWithTag:771+i];
        l.font=font(i==0?word:i==1?def:ex,i!=2);
        l.frame=box(17,top,sample.bounds.size.width-34,heights[i]);
        if(padPref(PrefType)&&sample.bounds.size.width>=560){
            double start=mx(162,phoneMeasure(@"영단어",word,YES,3000).width+27);
            double cy=sample.bounds.size.height*.5;
            double base=cy-mx(heights[0],heights[1]+spaces[1]+heights[2])*.5;
            double rowY=i==2?base+heights[1]+spaces[1]:base;
            l.frame=box(i?17+start:17,rowY,i?sample.bounds.size.width-34-start:start-18,heights[i]);
        }else if(!i&&!surface.pad){
            UILabel *pos=(UILabel*)[sample viewWithTag:774];
            double natural=phoneMeasure(l.text,word,YES,2000).width;
            double available=sample.bounds.size.width-34-41;
            double span=mn(available,natural);
            l.frame=box(17,top,span,heights[i]);
            pos.frame=box(17+span+9,top+heights[i]*.5-8,32,20);
        }
        if(i==2){
            CGRect f=l.frame;
            ExampleLayout r=exampleLayout(f.origin.x,f.origin.y,f.size.width,f.size.height,surface.bookColumns);
            l.frame=box(r.textX,f.origin.y,r.textWidth,f.size.height);
            [sample viewWithTag:VExampleRule].frame=box(r.ruleX,r.ruleY,r.ruleWidth,r.ruleHeight);
        }
        top+=heights[i]+spaces[i];
    }
}
static void typeRows(void){
    groupLabel(@"미리보기");
    UIView *sample=area(scroll,box(0,y,usable,172),tile,18);
    sample.tag=770;y+=172;
    Arr text=@[@"영단어",surface.pad?@"품사 · 단어의 뜻":@"단어의 뜻",@"영어 예문"];
    if(!surface.pad)label(sample,@"품사",13,NO,muted,box(0,0,1,1)).tag=774;
    exampleRule(sample,exampleLayout(17,0,usable-34,0,surface.bookColumns));
    for(int i=0;i<3;i++)label(sample,text[i],16,NO,i==2?hex(0xe8e8ed):ink,box(0,0,1,1)).tag=771+i;
    updatePreview();gapGroup();
    stepper(@"영단어",@"wordPx",16,46);
    stepper(@"뜻",@"meaningPx",10,28);
    stepper(@"예문·해석",@"examplePx",10,26);
    gapGroup();
    toggle(@"간격 좁히기",opt,@"tight");
    singleAction(@"한 화면에 많이 보기",accent,^{
        [opt addEntriesFromDictionary:@{@"wordPx":@22,@"meaningPx":@13,@"examplePx":@12,@"tight":@YES}];
        touch(@"opt");redraw();
    });
    singleAction(@"글자 크기와 간격 재설정",accent,^{
        if(!surface.pad)[db removeObjectForKey:@"phoneExactType"];
        Map initial=defaults();for(Str k in @[@"wordPx",@"meaningPx",@"examplePx",@"tight"])opt[k]=initial[k];
        touch(@"opt");redraw();
    });
    finishScroll();
}

static void showType(void){screen(@"글자 크기와 간격",0,NO);typeRows();}

static void showReading(void){screen(@"표시 항목",0,NO);readingRows();}

// The sidebar is independent of the active control pane. Keep it mounted when
// switching sections, and keep the original back button during account updates.
enum { PrefNav=9460, PrefName=9470, PrefGlyph=9480, PrefBadge=9490,
       PrefPanel=9491, PrefAction=9492, PrefHeading=9493 };
static Arr preferenceNames(void){
    return @[@"글자 크기와 간격",@"표시 항목",@"Quizlet 가져오기",@"동기화 및 백업"];
}
static void preferenceSelection(void){
    for(long i=0;i<PrefCount;i++){
        BOOL selected=prefIndex==i;
        UIView *v=[root viewWithTag:PrefNav+i];
        v.backgroundColor=selected?hex(0x403028):[UIColor clearColor];
        UILabel *name=(UILabel*)[v viewWithTag:PrefName+i];
        name.textColor=selected?accent:ink;
        [v viewWithTag:PrefGlyph+i].tintColor=selected?accent:muted;
        VButton *action=(VButton*)v.subviews.lastObject;
        action.accessibilityTraits=UIAccessibilityTraitButton|(selected?UIAccessibilityTraitSelected:0);
    }
}
static void preferenceBadge(void){
    UIView *v=[root viewWithTag:PrefNav+PrefSync];
    [v viewWithTag:PrefBadge].hidden=!incoming.count;
    v.subviews.lastObject.accessibilityLabel=incoming.count?@"동기화 및 백업, 새 기록":@"동기화 및 백업";
}
static void drawPreferencePane(BOOL animate){
    StudyPanes g=studyPanes(surface,width,1,1);
    double original=usable,margin=left;
    left=g.x+g.first+g.gap;usable=g.second;
    endGroup();statusLabel=nil;
    [root endEditing:YES];
    [[root viewWithTag:PrefAction] removeFromSuperview];
    [[root viewWithTag:PrefPanel] removeFromSuperview];
    UILabel *heading=(UILabel*)[root viewWithTag:PrefHeading];
    heading.text=preferenceNames()[prefIndex];
    double start=top+104;
    scroll=scroller(box(left,start,usable,bottom-start-(prefIndex==PrefImport?72:0)));
    scroll.tag=PrefPanel;
    y=0;
    switch(prefIndex){
        case PrefType: typeRows();break;
        case PrefReading: readingRows();break;
        case PrefImport: importRows().tag=PrefAction;break;
        case PrefSync: syncRows();break;
    }
    endGroup();usable=original;left=margin;
    if(animate)fadeIn(scroll);
}
static void refreshPadAccount(void){
    preferenceBadge();
    if(!padPref(PrefSync)||scroll.tag!=PrefPanel)return;
    // Changes from the network must never reset another panel's text field.
    double original=usable,old=scroll.contentOffset.y;
    usable=scroll.bounds.size.width;
    endGroup();clear(scroll);y=0;syncRows();endGroup();
    usable=original;
    scroll.contentOffset=CGPointMake(0,mn(mx(0,old),mx(0,scroll.contentSize.height-scroll.bounds.size.height)));
}
static void preferenceLink(long i,Str glyph){
    Str title=preferenceNames()[i];
    UIView *v=area(scroll,box(0,y,usable,50),[UIColor clearColor],13);
    v.tag=PrefNav+i;
    symbol(v,glyph,muted,box(15,14,22,22));
    v.subviews.lastObject.tag=PrefGlyph+i;
    UILabel *caption=label(v,title,17,NO,ink,box(50,0,usable-76,50));
    caption.font=[UIFont systemFontOfSize:17 weight:.15];
    caption.accessibilityElementsHidden=YES;caption.tag=PrefName+i;
    if(i==PrefSync)area(v,box(usable-21,21,8,8),accent,4).tag=PrefBadge;
    VButton *link=button(v,@"",v.bounds,ink,nil,16,^{
        if(!EQ(page,@"settings")||moving||prefIndex==i||!surface.bookColumns)return;
        prefIndex=i;selection();preferenceSelection();drawPreferencePane(YES);
    });
    link.tag=VMenuTag;link.layer.cornerRadius=13;link.accessibilityLabel=title;
    y+=52;
}
static void showSettings(void){
    if(!surface.bookColumns){compactSettings();return;}
    StudyPanes g=studyPanes(surface,width,1,1);
    paneHeader(g,@"설정");
    double original=usable,offset=top+59;
    usable=g.first;
    scroll=scroller(box(g.x,offset,usable,bottom-offset));
    scroll.scrollsToTop=NO;y=0;
    groupLabel(@"단어장");
    preferenceLink(PrefType,@"textformat.size");
    preferenceLink(PrefReading,@"text.alignleft");
    gapGroup();
    groupLabel(@"가리기");
    toggle(@"뜻과 예문",opt,@"mask");toggle(@"퀴즈 보기와 예문",opt,@"quizMask");
    gapGroup();
    groupLabel(@"데이터");
    preferenceLink(PrefImport,@"square.and.arrow.down");
    preferenceLink(PrefSync,@"arrow.triangle.2.circlepath");
    if(!writeOK)hint(@"저장 공간이 부족합니다. 변경 사항을 저장하지 못했습니다.");
    label(scroll,@"Vocab 1.4.3",13,NO,muted,box(15,y+24,usable-30,22));y+=46;
    finishScroll();endGroup();usable=original;
    area(root,box(g.x+g.first+g.gap*.5,offset+9,.5,bottom-offset-32),[ink colorWithAlphaComponent:.11],0);
    UILabel *heading=label(root,@"",23,YES,ink,box(g.x+g.first+g.gap,offset+5,g.second,36));
    heading.tag=PrefHeading;
    preferenceSelection();preferenceBadge();drawPreferencePane(NO);
}
