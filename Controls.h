// Shared controls for settings, filters and quiz setup.
static UIView *group;
static double groupTop,groupEnd;
static BOOL inGroups(void){
    return EQ(page,@"library")||EQ(page,@"quizLibrary")||EQ(page,@"sets")||EQ(page,@"pickSet")||EQ(page,@"reading")||EQ(page,@"type")||EQ(page,@"import")||EQ(page,@"settings")||EQ(page,@"quiz")||EQ(page,@"shelf")||EQ(page,@"scope")||EQ(page,@"moreQuiz")||EQ(page,@"sync");
}
static void endGroup(void){group=nil;groupEnd=-1;}
static double insetRow(double height){
    if(!inGroups())return 0;
    if(!group||group.superview!=scroll||groupEnd!=y){
        groupTop=y;
        group=area(scroll,box(0,y,usable,height),tile,16);
    }else area(scroll,box(16,y,usable-16,.5),[ink colorWithAlphaComponent:.13],0);
    groupEnd=y+height;
    group.frame=box(0,groupTop,usable,groupEnd-groupTop);
    return 16;
}
static void symbol(UIView *parent,Str name,UIColor *color,CGRect r){
    UIImageView *view=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:name]];
    view.frame=r;view.tintColor=color;view.contentMode=1;view.userInteractionEnabled=NO;
    [parent addSubview:view];
}
#import "MenuRows.h"
static void section(Str title){
    endGroup();y+=10;
    label(scroll,title,17,YES,ink,box(inGroups()?5:0,y,usable-6,34));y+=40;
}
static void hint(Str s){
    endGroup();double pad=inGroups()?10:1;
    y=line(scroll,s,14,NO,muted,pad,y+8,usable-2*pad)+9;
}
static VButton *primary(Str title,BOOL enabled,Action run){
    VButton *b=button(root,title,box(left,bottom-60-quizLift(),usable,51),bg,accent,18,run);b.enabled=enabled;b.alpha=enabled?1:.35;
    b.layer.cornerRadius=25.5;return b;
}
static void rowAction(Str text,Str value,Action action){
    BOOL link=EQ(page,@"shelf")||EQ(value,@"연결하기")||EQ(page,@"sets")||EQ(page,@"pickSet");
    menuRow(text,value,nil,EQ(value,@"중지")?red:ink,link?1:0,action);
}
static UISegmentedControl *picker(UIView *p,Arr labels,long index,CGRect frame,void(^select)(long)){
    UISegmentedControl *seg=[[UISegmentedControl alloc]initWithItems:labels];
    seg.frame=frame;seg.backgroundColor=tile;seg.selectedSegmentTintColor=hex(0x55555b);
    seg.selectedSegmentIndex=index;
    [seg addAction:[UIAction actionWithHandler:^(UIAction *event){
        UISegmentedControl *sender=event.sender;
        long i=sender.selectedSegmentIndex;if(i<0||i>=Count(labels))return;
        selection();select(i);
    }] forControlEvents:UIControlEventValueChanged];
    [p addSubview:seg];return seg;
}
static void segments(Arr names,Arr values,Arr active,long cols,void(^select)(Str)){
    endGroup();
    if(Count(active)==1&&Count(values)==cols&&cols<=4){
        long selected=[values indexOfObject:active.firstObject];
        picker(scroll,names,selected==NSNotFound?-1:selected,box(0,y,usable,36),^(long i){select(values[i]);});
        y+=46;return;
    }
    double w=(usable-6*(cols-1))/cols;
    for(long i=0;i<Count(values);i++){
        Str v=values[i];BOOL selected=Has(active,v);
        button(scroll,names[i],box((w+6)*(i%cols),y+(i/cols)*46,w,40),selected?bg:ink,selected?accent:tile,14,^{selection();select(v);});
    }
    y+=((Count(values)+cols-1)/cols)*46+3;
}
static void updatePreview(void);
static void setOption(Str key,BOOL value){
    opt[key]=@(value);
    if(EQ(key,@"synonyms")||EQ(key,@"confusables")||EQ(key,@"topics"))normalizeRelations();
    openQuiz=NO;touch(@"opt");
}
static void toggle(Str title,Dict obj,Str key){
    UISwitch *sw=[[UISwitch alloc]initWithFrame:box(0,0,51,31)];
    sw.on=On(obj[key]);sw.onTintColor=hex(0x34c759);sw.accessibilityLabel=title;
    CGSize size=[sw sizeThatFits:CGSizeMake(88,44)];
    double tw=usable-32-size.width-12;
    double h=mx(mx(51,size.height+14),menuSize(title,17,tw).height+20),pad=insetRow(h);
    menuLabel(title,17,ink,box(pad,y,tw,h));
    sw.frame=box(usable-pad-size.width,y+(h-size.height)*.5,size.width,size.height);
    [sw addAction:[UIAction actionWithHandler:^(UIAction *event){
        UISwitch *sender=event.sender;
        if(obj==opt)setOption(key,sender.on);
        else{obj[key]=@(sender.on);save();}
        if(EQ(key,@"example")){
            UISwitch *translation=(UISwitch*)[scroll viewWithTag:8754];
            translation.enabled=sender.on;
        }
        if(EQ(key,@"tight")||padPref(PrefReading))updatePreview();
    }] forControlEvents:UIControlEventValueChanged];
    if(EQ(key,@"translation")){sw.tag=8754;sw.enabled=On(opt[@"example"]);}
    [scroll addSubview:sw];y+=h;
}
static void stepper(Str title,Str key,long lower,long upper){
    UIStepper *step=[[UIStepper alloc]initWithFrame:box(0,0,94,32)];
    step.minimumValue=lower;step.maximumValue=upper;step.stepValue=1;step.value=readerPoints(key);step.accessibilityLabel=title;
    CGSize natural=[step sizeThatFits:CGSizeMake(142,46)];
    double sw=mx(94,natural.width),sh=mx(32,natural.height);
    double tw=usable-32-sw-72;
    double h=mx(mx(54,sh+14),menuSize(title,16,tw).height+18),pad=insetRow(h);
    step.frame=box(usable-pad-sw,y+(h-sh)*.5,sw,sh);
    menuLabel(title,16,ink,box(pad,y,tw,h));
    UILabel *value=label(scroll,F(@"%ld pt",readerPoints(key)),15,NO,muted,box(usable-pad-sw-67,y,54,h));value.textAlignment=2;
    [step addAction:[UIAction actionWithHandler:^(UIAction *event){
        UIStepper *sender=event.sender;long n=(long)sender.value;
        editReaderPoints(key,n);value.text=F(@"%ld pt",n);updatePreview();
    }] forControlEvents:UIControlEventValueChanged];
    [scroll addSubview:step];y+=h;
}
