// V502 has hundreds of long titles. Keep only visible cells mounted and
// update the result count without replacing the search field or keyboard.
enum { TopicCheckTag=8809 };
@interface VTopicList:NSObject<UITableViewDataSource,UITableViewDelegate>{
@public
    Arr matches;
    BOOL multiple;
    UILabel *summary;
}
@end
static VTopicList *topicsDelegate;
static double topicHeight(Str u){
    return mx(52,menuSize(C[@"topics"][u],17,usable-82).height+22);
}
static void topicCount(void){
    if(!topicsDelegate)return;
    long count=Count(topicsDelegate->matches);
    topicsDelegate->summary.text=topicsDelegate->multiple&&draft.count?
        F(@"%ld개 선택",Count(draft)):F(@"주제 %ld개",count);
}
@implementation VTopicList
-(NSInteger)tableView:(UITableView*)view numberOfRowsInSection:(NSInteger)section{return Count(matches);}
-(CGFloat)tableView:(UITableView*)view heightForRowAtIndexPath:(NSIndexPath*)p {
    return p.row<Count(matches)?topicHeight(matches[p.row]):52;
}
-(UITableViewCell*)tableView:(UITableView*)view cellForRowAtIndexPath:(NSIndexPath*)p {
    UITableViewCell *cell=[view dequeueReusableCellWithIdentifier:@"topic"]?:[[UITableViewCell alloc]initWithStyle:0 reuseIdentifier:@"topic"];
    UIView *body=cell.contentView;clear(body);cell.selectionStyle=0;cell.backgroundColor=bg;
    if(p.row>=Count(matches))return cell;
    Str u=matches[p.row],title=C[@"topics"][u];
    double h=topicHeight(u);
    BOOL on=multiple?Has(draft,u):EQ(book,@"502")&&EQ(unit,u);
    label(body,F(@"%03ld",Int(u)),14,NO,muted,box(2,0,43,h)).accessibilityElementsHidden=YES;
    UILabel *text=label(body,title,17,NO,ink,box(49,0,usable-82,h));
    text.numberOfLines=0;text.adjustsFontSizeToFitWidth=NO;text.font=[UIFont systemFontOfSize:17 weight:0];text.accessibilityElementsHidden=YES;
    symbol(body,@"checkmark",accent,box(usable-24,(h-18)*.5,19,18));
    UIView *check=body.subviews.lastObject;check.tag=TopicCheckTag;
    check.hidden=!on;check.accessibilityElementsHidden=YES;
    area(body,box(48,h-.5,usable-48,.5),[ink colorWithAlphaComponent:.12],0);
    BOOL multi=multiple;
    VButton *hit=button(body,@"",box(0,0,usable,h),ink,nil,16,^{
        if(!multi){gotoReader(@"main",@"502",u,@"");return;}
        BOOL remove=Has(draft,u);
        if(remove)[draft removeObject:u];else Add(draft,u);
        check.hidden=remove;
        UIView *tap=[check.superview viewWithTag:VMenuTag];
        tap.accessibilityTraits=UIAccessibilityTraitButton|(remove?0:UIAccessibilityTraitSelected);
        selection();topicCount();
    });
    hit.tag=VMenuTag;hit.accessibilityLabel=F(@"%@, %@",u,title);
    hit.accessibilityTraits=UIAccessibilityTraitButton|(on?UIAccessibilityTraitSelected:0);
    return cell;
}
@end
static void filterTopics(void){
    if(!topicsDelegate||scroll.tag!=2810)return;
    List list=ListNew();
    Str filter=clean(trim(pickFilter));
    for(Str u in units[@"main502"]){
        if(!filter.length||[clean(unitName(@"main",@"502",u)) containsString:filter])Add(list,u);
    }
    topicsDelegate->matches=list;topicCount();
    UITableView *table=(UITableView*)scroll;
    [table reloadData];[table setContentOffset:CGPointMake(0,0) animated:NO];
    [[table viewWithTag:2811] removeFromSuperview];
    if(!list.count){
        UILabel *empty=label(table,@"검색 결과 없음",16,NO,muted,box(0,18,usable,40));
        empty.textAlignment=1;empty.tag=2811;
    }
}
static void showTopicRows(BOOL multi){
    CGRect f=scroll.frame;
    scroll.frame=box(f.origin.x,f.origin.y,usable,y);scroll.scrollsToTop=NO;
    double start=f.origin.y+y;
    VTopicList *provider=[VTopicList new];provider->multiple=multi;
    provider->summary=label(root,@"",14,NO,muted,box(left+2,start,usable-4,32));
    topicsDelegate=provider;
    UITableView *list=[[UITableView alloc]initWithFrame:box(left,start+32,usable,f.size.height-y-32) style:0];
    list.tag=2810;list.keyboardDismissMode=1;list.estimatedRowHeight=52;
    list.contentInsetAdjustmentBehavior=2;list.separatorStyle=0;list.backgroundColor=bg;
    list.delegate=provider;list.dataSource=provider;scroll=list;[root addSubview:list];filterTopics();
}
