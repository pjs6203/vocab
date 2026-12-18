#import "DetailLayout.h"

enum { RelatedRowsTag=9921, RelatedPaneTag=9922 };
static void paneHeader(StudyPanes panes,Str title){
    double margin=left,span=usable;
    left=panes.x;usable=panes.span;
    head(title,^{back();},NO);
    left=margin;usable=span;
}

static double detailLead(UIScrollView *parent,double span,Str w,Str previous){
    Arr d=W[w];Str word=spelling(w),part=[d[1] length]?F(@"%@.",d[1]):@"";
    BOOL large=surface.bookColumns,tight=On(opt[@"tight"]);
    ReadingType type=readerType();
    double titleSize=type.word+(large?8:6),meaning=type.meaning+2;
    double ex=type.example+(large?2:1),ko=type.translation+(large?1:.5);
    double posSize=large?16:14;
    PhoneColumn c=detailColumn(span);
    CGSize title=phoneMeasure(word,titleSize,YES,c.titleWidth);
    CGSize pos=phoneMeasure(part,posSize,NO,c.titleWidth);
    double first=phoneMeasure(@"Ag",titleSize,YES,c.titleWidth).height;
    PhoneTitle layout=phoneTitle(c,tight,title.width,title.height,first,pos.width,pos.height);
    phoneText(parent,word,box(0,layout.wordY,c.titleWidth,title.height),titleSize,YES,ink);
    if(pos.width)phoneText(parent,part,box(layout.posX,layout.posY,pos.width,pos.height),posSize,NO,muted);
    sound(parent,w,c.soundX,layout.actionY);
    starIcon(parent,w,c.starX,layout.actionY);
    double t=line(parent,d[2],meaning,YES,ink,0,layout.bodyY+3,span);
    if([d[3] length]){
        t=exampleText(parent,d[3],d[4],0,t+(tight?12:19),span,ex,ko,tight?4:7,NO);
    }
    if(previous.length){
        Str a=canonical(previous),b=canonical(w);
        Str note=C[@"notes"][F(@"%@|%@",a,b)]?:C[@"notes"][F(@"%@|%@",b,a)];
        double start=t+20;
        UIView *compare=area(parent,box(0,start,span,1),tile,16);
        double h=line(compare,spelling(previous),16,YES,accent,16,14,span-32);
        h=line(compare,W[previous][2],15,NO,ink,16,h+3,span-32);
        if(note.length)h=line(compare,note,14,NO,muted,16,h+8,span-32);
        compare.frame=box(0,start,span,h+14);t=start+h+14;
    }
    return t;
}

static double detailHeading(UIView *v,Str name,double t,double span){
    double top=t+(On(opt[@"tight"])?18:26);
    label(v,name,surface.bookColumns?18:16,YES,ink,box(0,top,span,24));
    return top+34;
}
static Str originTitle(Arr item){
    return F(@"V%@ · %@%@",item[1],EQ(item[0],@"appendix")?@"부록 ":@"",unitName(item[0],item[1],item[2]));
}
// Keep the order of the first appearance of each definition. Only equivalent
// text is grouped. The routes still reference the original book and chapter.
static Arr sourceGroups(Arr sources){
    Dict buckets=DictNew();List order=ListNew();
    for(Arr item in sources){
        Str meaning=trim(item[3]);
        List group=buckets[meaning];
        if(!group){group=ListNew();buckets[meaning]=group;Add(order,group);}
        if(!Has(group,item))Add(group,item);
    }
    return order;
}
static void sourceMenu(VButton *target,Arr group,Str term){
    List actions=ListNew();
    for(Arr o in group){
        UIAction *jump=[UIAction actionWithTitle:originTitle(o) image:nil identifier:nil handler:^(UIAction *sender){
            if(EQ(page,@"detail")&&!moving)gotoReader(o[0],o[1],o[2],term);
        }];
        Add(actions,jump);
    }
    target.menu=[UIMenu menuWithTitle:@"교재 위치" children:actions];
    target.showsMenuAsPrimaryAction=YES;
}
static double sourceList(UIView *parent,Str heading,Arr groups,Str term,double t,double span){
    if(!groups.count)return t;
    t=detailHeading(parent,heading,t,span);
    UIView *card=area(parent,box(0,t,span,1),tile,17);
    double y=0,indent=16,tw=span-53;
    for(Arr group in groups){
        Arr first=group[0];Str meaning=trim(first[3]);
        BOOL booksOnly=EQ(first[0],@"main")||EQ(first[0],@"appendix");
        BOOL several=group.count>1;
        Str summary=booksOnly?originTitle(first):first[1];
        if(several){
            List codes=ListNew();
            for(Arr o in group){
                Str code=F(@"V%@",o[1]);
                if(!Has(codes,code))Add(codes,code);
            }
            summary=[codes componentsJoinedByString:@"  ·  "];
            if(codes.count==1&&!EQ(first[0],@"appendix"))summary=originTitle(first);
        }
        if(y>0)area(card,box(indent,y,span-2*indent,.5),[ink colorWithAlphaComponent:.12],0);
        double start=y;
        UIView *text=area(card,box(0,y,span,1),[UIColor clearColor],0);
        text.accessibilityElementsHidden=YES;
        double end=0;
        if(meaning.length)end=line(text,meaning,surface.bookColumns?16:15,NO,ink,indent,12,tw);
        end=line(text,summary,meaning.length?13:15,NO,meaning.length?muted:ink,indent,end+(meaning.length?3:13),tw)+12;
        text.frame=box(0,y,span,end);y+=end;
        y=mx(y,start+48);
        symbol(card,several?@"chevron.up.chevron.down":@"chevron.right",several?accent:muted,box(span-29,(start+y)*.5-8,13,16));
        VButton *b=button(card,@"",box(0,start,span,y-start),ink,nil,15,nil);
        b.tag=VMenuTag;b.layer.cornerRadius=12;
        b.accessibilityLabel=several?F(@"%@, %@, 교재 위치 %ld곳",meaning,summary,Count(group)):F(@"%@ %@",meaning,summary);
        if(several)sourceMenu(b,group,term);
        else if(booksOnly)b.run=^{gotoReader(first[0],first[1],first[2],term);};
        else b.run=^{gotoReader(@"main",first[2],@"",term);};
    }
    card.frame=box(0,t,span,y);return t+y;
}
static double detailSources(UIView *parent,Str w,double t,double span){
    if(qItem(w)){
        Str key=qByID[w][1],group=localNames[qParents[key]]?:@"";
        Str title=group.length?F(@"%@  ›  %@",group,localNames[key]):localNames[key];
        t=sourceList(parent,@"Quizlet",@[@[@[@"set",title,key,@""]]],w,t,span);
    }
    Str term=canonical(w);
    List personal=ListNew();
    for(Map set in db[@"imports"]){
        Str key=set[@"id"],def=localDefs[key][term];if(!def)continue;
        [personal addObject:@[@[@"set",set[@"name"],key,def]]];
    }
    t=sourceList(parent,@"내 세트",personal,term,t,span);
    return sourceList(parent,@"교재별 뜻",sourceGroups(occ[term]),term,t,span);
}

static double relationList(UIView *v,Str w,Arr terms,double span){
    BOOL pad=surface.bookColumns;
    double size=pad?17:16,other=pad?15:14,largest=0;
    for(Str term in terms)largest=mx(largest,phoneMeasure(term,size,YES,20000).width);
    RelatedColumns cols=relatedColumns(span,largest);
    double y=0;
    for(Str term in terms){
        Str meaning=W[term][2]?:@"";
        double natural=phoneMeasure(term,size,YES,20000).width;
        BOOL stacked=natural>cols.wordWidth;
        double available=cols.meaningX+cols.meaningWidth;
        double tw=stacked?available:cols.wordWidth;
        double h1=phoneMeasure(term,size,YES,tw).height+2;
        double h2=phoneMeasure(meaning,other,NO,stacked?available:cols.meaningWidth).height+2;
        RelatedRow r=relatedRow(cols,natural,h1,h2,pad);
        if(y>0)area(v,box(0,y,span,.5),[ink colorWithAlphaComponent:.12],0);
        phoneText(v,term,box(0,y+r.wordY,tw,h1),size,YES,ink).accessibilityElementsHidden=YES;
        phoneText(v,meaning,box(r.meaningX,y+r.meaningY,r.meaningWidth,h2),other,NO,muted).accessibilityElementsHidden=YES;
        symbol(v,@"chevron.right",[ink colorWithAlphaComponent:.38],box(cols.arrowX,y+r.height*.5-7,11,14));
        VButton *link=button(v,@"",box(0,y,span,r.height),ink,nil,15,^{detail(term,w);});
        link.tag=VMenuTag;link.layer.cornerRadius=10;
        link.accessibilityLabel=F(@"%@, %@, 단어 비교",term,meaning);
        y+=r.height;
    }
    return y;
}
// Only the rows below the selected segment are replaced. The original view
// controller retains the controls and scroll position on a comparison push.
static void fillRelations(UIScrollView *pane,Str w,Arr categories,long index,BOOL changedTab){
    UIView *list=[pane viewWithTag:RelatedRowsTag];
    if(!list||!EQ(page,@"detail")||!EQ(detailTrail.lastObject[0],w))return;
    Arr entry=detailTrail.lastObject;
    detailTrail[detailTrail.count-1]=@[entry[0],entry[1],@(index)];
    double span=pane.bounds.size.width,base=list.frame.origin.y;
    clear(list);
    double h=relationList(list,w,W[w][Int(categories[index])],span);
    list.frame=box(0,base,span,h);
    pane.contentSize=CGSizeMake(span,base+h+24);
    double limit=mx(0,pane.contentSize.height-pane.bounds.size.height);
    if(pane.contentOffset.y>limit)pane.contentOffset=CGPointMake(0,limit);
    if(changedTab)fadeIn(list);
}

static void showDetail(void){
    Arr ref=detailTrail.lastObject;Str w=ref[0];Arr d=W[w];
    List categories=ListNew(),names=ListNew();
    Arr captions=@[@"유의어",@"혼동어",@"같은 주제"];
    for(long i=5;i<=7;i++)if(Count(d[i])){
        Add(categories,@(i));Add(names,captions[i-5]);
    }
    BOOL sources=qItem(w)||Count(occ[canonical(w)]);
    if(!sources)for(Map set in db[@"imports"])if(localDefs[set[@"id"]][canonical(w)]){sources=YES;break;}
    StudyPanes panes=studyPanes(surface,width,0,categories.count>0||sources);
    paneHeader(panes,detailTrail.count>1?@"단어 비교":@"단어 상세");
    double first=panes.first,start=top+51+(panes.split?17:0),room=bottom-start;
    scroll=scroller(box(panes.x,start,first,room));
    double t=detailLead(scroll,first,w,ref[1]);
    if(!categories.count&&panes.split){
        UIScrollView *sourcePane=scroller(box(panes.x+first+panes.gap,start,panes.second,room));
        sourcePane.scrollsToTop=NO;
        double end=detailSources(sourcePane,w,-8,panes.second);
        sourcePane.contentSize=CGSizeMake(panes.second,end+24);
    }else t=detailSources(scroll,w,t,first);
    scroll.contentSize=CGSizeMake(first,t+28);
    if(!categories.count)return;
    UIScrollView *pane=scroll;
    if(panes.split){
        double x=panes.x+first+panes.gap;
        pane=scroller(box(x,start,panes.second,room));
        pane.tag=RelatedPaneTag;pane.scrollsToTop=NO;
        t=On(opt[@"tight"])?11:18;
    }else t+=On(opt[@"tight"])?22:30;
    double span=pane.bounds.size.width;
    long index=selectedRelation(Count(ref)>2?Int(ref[2]):0,Count(categories));
    if(categories.count>1){
        picker(pane,names,index,box(0,t,span,36),^(long next){
            if(!moving)fillRelations(panes.split?(UIScrollView*)[root viewWithTag:RelatedPaneTag]:scroll,w,categories,next,YES);
        });
        t+=45;
    }else{
        label(pane,names.firstObject,panes.split?18:16,YES,ink,box(0,t,span,25));
        t+=28;
    }
    area(pane,box(0,t,span,1),[UIColor clearColor],0).tag=RelatedRowsTag;
    fillRelations(pane,w,categories,index,NO);
}
