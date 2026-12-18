#import "MenuMetrics.h"
enum { SettingsSyncLabel=9311, SettingsSyncRow=9312 };
static void nativeMenu(VButton *target,Arr labels,Arr values,Str current,void(^pick)(Str)){
    List actions=ListNew();
    for(long i=0;i<Count(values);i++){
        Str key=values[i];
        UIAction *item=[UIAction actionWithTitle:labels[i] image:nil identifier:nil handler:^(UIAction *event){
            pick(key);
        }];
        item.state=EQ(key,current)?1:0;
        Add(actions,item);
    }
    target.menu=[UIMenu menuWithTitle:@"" children:actions];
    target.showsMenuAsPrimaryAction=YES;
}
static void gapGroup(void){endGroup();y+=20;}
static void groupLabel(Str title){
    endGroup();y+=7;
    UILabel *l=label(scroll,title,14,NO,muted,box(14,y,usable-28,29));
    l.font=[UIFont systemFontOfSize:14 weight:.13];y+=32;
}
static CGSize menuSize(Str text,double size,double span){
    static UILabel *meter;
    if(!text.length)return CGSizeMake(0,0);
    if(!meter){meter=[[UILabel alloc]initWithFrame:box(0,0,1,1)];meter.numberOfLines=0;}
    meter.font=[UIFont systemFontOfSize:size weight:0];meter.text=text;
    CGSize r=[meter sizeThatFits:CGSizeMake(span,20000)];
    return CGSizeMake(__builtin_ceil(r.width),__builtin_ceil(r.height)+1);
}
static UILabel *menuLabel(Str text,double size,UIColor *color,CGRect frame){
    UILabel *l=label(scroll,text,size,NO,color,frame);
    l.font=[UIFont systemFontOfSize:size weight:0];l.adjustsFontSizeToFitWidth=NO;
    l.numberOfLines=0;l.accessibilityElementsHidden=YES;return l;
}
// arrow: 0 = action, 1 = push, 2 = native pop-up. The entire row is a target.
static VButton *menuRow(Str name,Str value,Str iconName,UIColor *color,int arrow,Action tap){
    double pad=inGroups()?16:1;
    double s=17,v=16;
    UIColor *keyColor=color?:ink;
    RowPlan r=planRow(usable,pad,iconName?38:0,menuSize(name,s,30000).width,menuSize(value,v,30000).width,arrow);
    double h1=menuSize(name,s,r.titleW).height;
    double h2=value.length?menuSize(value,v,r.valueW).height:0;
    double lines=r.stacked&&h2?h1+h2+4:mx(h1,h2);
    double h=mx(iconName?54:51,lines+22),ty=y+(h-lines)*.5;
    insetRow(h);
    if(iconName){
        symbol(scroll,iconName,muted,box(pad,y+(h-22)*.5,23,22));
    }
    menuLabel(name,s,keyColor,box(r.titleX,r.stacked?ty:y,r.titleW,r.stacked?h1:h));
    if(value.length){
        UILabel *val=menuLabel(value,v,arrow?muted:accent,box(r.valueX,r.stacked?ty+h1+4:y,r.valueW,r.stacked?h2:h));
        val.textAlignment=r.stacked?0:2;
        if(EQ(page,@"settings")&&EQ(iconName,@"arrow.triangle.2.circlepath"))val.tag=SettingsSyncLabel;
    }
    if(arrow)symbol(scroll,arrow==2?@"chevron.up.chevron.down":@"chevron.right",[ink colorWithAlphaComponent:.42],box(r.arrowX,y+(h-15)*.5,12,15));
    VButton *b=button(scroll,@"",box(0,y,usable,h),ink,nil,16,tap);
    b.tag=VMenuTag;b.layer.cornerRadius=12;
    b.accessibilityLabel=value.length?F(@"%@, %@",name,value):name;
    y+=h;
    if(!inGroups())area(scroll,box(0,y,usable,.5),lineColor,0);
    return b;
}
static VButton *settingRow(Str name,Str value,BOOL popup,Action tap){
    return menuRow(name,value,nil,ink,popup?2:1,tap);
}
static void navigationRow(Str name,Str value,Str image,Action tap){
    menuRow(name,value,image,ink,1,tap);
}
static void menuValue(Str name,Str value,Arr labels,Arr keys,Str selected,void(^pick)(Str)){
    nativeMenu(settingRow(name,value,YES,nil),labels,keys,selected,pick);
}
static void optionRow(Str name,Str key,Arr labels,Arr keys){
    long pos=[keys indexOfObject:cfg[key]];
    Str value=pos==NSNotFound?labels.firstObject:labels[pos];
    menuValue(name,value,labels,keys,cfg[key],^(Str choice){
        if(EQ(choice,cfg[key]))return;
        cfg[key]=choice;
        if(EQ(key,@"source"))cfg[@"units"]=DictNew();
        save();redraw();
    });
}
static void checkRow(Str name,BOOL checked,Action tap){
    double pad=insetRow(49);
    UILabel *l=label(scroll,name,17,NO,ink,box(pad,y,usable-60,49));
    l.font=[UIFont systemFontOfSize:17 weight:0];l.accessibilityElementsHidden=YES;
    if(checked)symbol(scroll,@"checkmark",accent,box(usable-pad-19,y+15,19,19));
    VButton *b=button(scroll,@"",box(0,y,usable,49),ink,nil,16,tap);
    b.tag=VMenuTag;b.accessibilityLabel=name;b.accessibilityTraits=UIAccessibilityTraitButton|(checked?UIAccessibilityTraitSelected:0);
    y+=49;
}
static void singleAction(Str title,UIColor *color,Action act){menuRow(title,@"",nil,color,0,act);}
