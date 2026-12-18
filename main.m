#import "Study.h"
#import "DockGeometry.h"
#import "TabletLayout.h"
#import "StudyKeys.h"
enum {VMenuTag=9172};
@interface VButton:UIButton
@property(nonatomic,copy) Action run;
@property(nonatomic,copy) Str favoriteKey;
@property(nonatomic) BOOL favoriteOn;
@end
@implementation VButton
-(void)invoke:(id)sender {Action fn=self.run;if(fn)fn();}
-(void)setHighlighted:(BOOL)down {
    if(self.favoriteKey){[super setHighlighted:NO];return;}
    [super setHighlighted:down];
    if(!self.enabled)return;
    if(self.tag==VMenuTag){
        if(down)self.backgroundColor=[UIColor colorWithRed:1 green:1 blue:1 alpha:.07];
        else if(UIAccessibilityIsReduceMotionEnabled())self.backgroundColor=[UIColor clearColor];
        else [UIView animateWithDuration:.19 delay:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{self.backgroundColor=[UIColor clearColor];} completion:nil];
        return;
    }
    if(down||UIAccessibilityIsReduceMotionEnabled()){self.alpha=down?.59:1;return;}
    [UIView animateWithDuration:.15 delay:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction animations:^{self.alpha=1;} completion:nil];
}
@end
@interface VocabController:UIViewController<UITableViewDelegate,UITableViewDataSource,UITextFieldDelegate,UIDocumentPickerDelegate,WKNavigationDelegate,UINavigationControllerDelegate,UIGestureRecognizerDelegate,ASWebAuthenticationPresentationContextProviding>
-(void)remember;
-(void)finishNavigation;
-(void)syncNow;
-(void)filter;
-(void)hideNote;
-(void)dragDock:(UIPanGestureRecognizer*)gesture;
-(void)advanceTab:(CADisplayLink*)link;
@end
static VocabController *app;
static UIView *root;
static UITableView *table;
static UIScrollView *scroll;
static UITextField *find;
static UILabel *note,*timerLabel,*statusLabel;
static AVSpeechSynthesizer *speaker;
static CGRect lastFrame;
static UIEdgeInsets lastInset;
static double width,height,left,top,usable,bottom,y;
static StudySurface surface;
static Arr rows;
static List history,detailTrail;
static NSMutableSet *revealed;
static Dict cache;
static Str mode=@"main",book=@"",unit=@"",sort=@"order",query=@"",page=@"read",pickBook=@"",pickFilter=@"",status=@"연결 안 됨";
static BOOL searchOpen=NO,openQuiz=NO,ready=NO,drawing=NO;
static long filter=0,gridStart=0;
static long long lastPush;
static WKWebView *auth;
static BOOL busy=NO,connected=NO;
static Dict incoming;
static void focusStudyPage(void);
enum { VReaderFocus=8821 };
static long focusRow=-1;
static void clearReaderFocus(void){
    if(focusRow<0)return;
    focusRow=-1;
    for(UITableViewCell *cell in table.visibleCells)[cell.contentView viewWithTag:VReaderFocus].hidden=YES;
}
static void render(void),syncNow(void),showSettings(void),play(void),showQuiz(void),showPicker(void),showResults(void),showGrid(void),showLogin(void),startLink(BOOL),rebuild(void),showDetail(void),showShelf(void);
static UIColor *hex(unsigned int rgb){return [UIColor colorWithRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255. blue:(rgb&255)/255. alpha:1];}
#define bg hex(0x151517)
#define tile hex(0x242427)
#define ink hex(0xf6f6f7)
#define muted hex(0xb4b4bc)
#define accent hex(0xffa776)
#define gold hex(0xffbd55)
#define mint hex(0x82dbb0)
#define red hex(0xff998e)
#define lineColor hex(0x3a3a3e)
static UIFont *font(double s,BOOL bold){
    static UIFont *bank[2][97];
    long i=(long)(s*2);BOOL known=i>=0&&i<97&&s*2==i;
    if(known&&bank[bold][i])return bank[bold][i];
    UIFont *f=[UIFont fontWithName:bold?@"Pretendard-Bold":@"PretendardVariable-Regular" size:s]?:[UIFont systemFontOfSize:s weight:bold?.45:0];
    if(known)bank[bold][i]=f;
    return f;
}
static CGRect box(double x,double t,double w,double h){return CGRectMake(x,t,mx(0,w),mx(0,h));}
static void clear(UIView *p){for(UIView *v in p.subviews)if(v!=auth)[v removeFromSuperview];}
static UIView *area(UIView *p,CGRect f,UIColor *color,double radius){
    UIView *v=[[UIView alloc]initWithFrame:f];v.backgroundColor=color;v.layer.cornerRadius=radius;[p addSubview:v];return v;
}
static UILabel *label(UIView *p,Str text,double s,BOOL bold,UIColor *color,CGRect f){
    UILabel *l=[[UILabel alloc]initWithFrame:f];l.text=text;l.font=font(s,bold);l.textColor=color;l.adjustsFontSizeToFitWidth=YES;l.minimumScaleFactor=.72;[p addSubview:l];return l;
}
static double line(UIView *p,Str text,double s,BOOL bold,UIColor *color,double x,double t,double w){
    static UILabel *measure;
    UILabel *l;
    if(!p){
        if(!measure)measure=[[UILabel alloc]initWithFrame:box(0,0,0,0)];
        l=measure;l.font=font(s,bold);l.text=text;
    }else l=label(p,text,s,bold,color,box(x,t,w,5));
    l.numberOfLines=0;l.adjustsFontSizeToFitWidth=NO;
    double h=__builtin_ceil([l sizeThatFits:CGSizeMake(w,20000)].height)+2;
    if(p)l.frame=box(x,t,w,h);return t+h;
}
static VButton *button(UIView *p,Str text,CGRect f,UIColor *fg,UIColor *fill,double size,Action run){
    VButton *b=[[VButton alloc]initWithFrame:f];b.run=run;b.backgroundColor=fill?:[UIColor clearColor];b.layer.cornerRadius=fill?11:0;
    [b setTitle:text forState:0];[b setTitleColor:fg forState:0];b.titleLabel.font=font(size,YES);b.titleLabel.adjustsFontSizeToFitWidth=YES;b.titleLabel.minimumScaleFactor=.68;
    b.tintColor=fg;[b addTarget:b action:@selector(invoke:) forControlEvents:UIControlEventTouchUpInside];[p addSubview:b];return b;
}
static VButton *icon(UIView *p,Str name,Str hint,double x,double t,UIColor *fg,Action run){
    VButton *b=button(p,@"",box(x,t,40,42),fg,nil,16,run);[b setImage:[UIImage systemImageNamed:name] forState:0];b.accessibilityLabel=hint;return b;
}
#import "Glass.h"
static void selection(void);
static BOOL atHome(void){return !history.count&&(EQ(page,@"read")||EQ(page,@"quiz"));}
static void saveTab(void),flushFilter(void),pauseTabs(void);
static BOOL freshReader=NO,moving=NO;
static DockMetrics geometry;
static double quizLift(void){return atHome()&&EQ(page,@"quiz")?geometry.foot:0;}
static void refreshBookmarks(void);
static void styleFavorite(VButton *b,Str w){
    if(!b)return;
    BOOL yes=favorite(w);
    if(EQ(b.favoriteKey,w)&&b.favoriteOn==yes)return;
    b.favoriteKey=w;b.favoriteOn=yes;
    [UIView performWithoutAnimation:^{
        [b setImage:[UIImage systemImageNamed:yes?@"star.fill":@"star"] forState:0];
        b.tintColor=yes?gold:muted;
        b.accessibilityLabel=F(@"%@ 즐겨찾기 %@",spelling(w),yes?@"해제":@"추가");
        b.accessibilityTraits=UIAccessibilityTraitButton|(yes?UIAccessibilityTraitSelected:0);
    }];
}
static void updateVisibleStars(UIView *v){
    if([v isKindOfClass:[VButton class]]){
        VButton *b=(VButton*)v;if(b.favoriteKey)styleFavorite(b,b.favoriteKey);
        return;
    }
    for(UIView *child in v.subviews)updateVisibleStars(child);
}
static void starIcon(UIView *p,Str w,double x,double t){
    BOOL wideAction=surface.bookColumns&&EQ(page,@"read");
    VButton *b=button(p,@"",box(x,t,wideAction?44:40,wideAction?44:42),muted,nil,16,nil);
    b.tag=991;styleFavorite(b,w);
    [b addAction:[UIAction actionWithHandler:^(UIAction *event){
        VButton *sender=event.sender;
        if(moving||!EQ(sender.favoriteKey,w))return;
        star(w);selection();styleFavorite(sender,w);
        if(EQ(page,@"read"))refreshBookmarks();
        else if(EQ(page,@"results"))updateVisibleStars(scroll);
        if(builtIn(w))[app syncNow];
    }] forControlEvents:UIControlEventTouchUpInside];
}
static void speak(Str w){
    if(!speaker)speaker=[AVSpeechSynthesizer new];
    [speaker stopSpeakingAtBoundary:0];AVSpeechUtterance *u=[AVSpeechUtterance speechUtteranceWithString:w];
    u.voice=[AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"];u.rate=.45f;[speaker speakUtterance:u];
}
static void sound(UIView *p,Str w,double x,double t){
    VButton *b=icon(p,@"speaker.wave.2",F(@"%@ 발음",spelling(w)),x,t,muted,^{speak(spelling(w));});
    if(surface.bookColumns&&EQ(page,@"read"))b.frame=box(x,t,44,44);
}
#import "ExampleText.h"
#import "Mask.h"
static void message(Str s){
    [note removeFromSuperview];[NSObject cancelPreviousPerformRequestsWithTarget:app selector:@selector(hideNote) object:nil];
    note=label(root,s,14,YES,ink,box(left+9,(atHome()?geometry.y-56-quizLift()*.8:bottom-118),usable-18,44));note.textAlignment=1;note.backgroundColor=hex(0x39393d);note.layer.cornerRadius=22;note.clipsToBounds=YES;note.userInteractionEnabled=NO;
    if(!UIAccessibilityIsReduceMotionEnabled()){UILabel *toast=note;toast.alpha=0;[UIView animateWithDuration:.16 delay:0 options:UIViewAnimationOptionAllowUserInteraction animations:^{toast.alpha=1;} completion:nil];}
    [app performSelector:@selector(hideNote) withObject:nil afterDelay:2.2];
}
static void confirm(Str title,Str desc,Str yes,Action action){
    UIAlertController *a=[UIAlertController alertControllerWithTitle:title message:desc preferredStyle:1];
    [a addAction:[UIAlertAction actionWithTitle:@"취소" style:1 handler:nil]];
    [a addAction:[UIAlertAction actionWithTitle:yes style:0 handler:^(UIAlertAction *x){action();}]];
    [app presentViewController:a animated:YES completion:nil];
}
static UIScrollView *scroller(CGRect f){
    UIView *parent=root;
    BOOL allowInk=EQ(page,@"play")||EQ(page,@"results");
    if(allowInk){
        // The wrapper clips only at the outside of the page and at the
        // fixed header/footer. The text keeps its original x and hit areas.
        // A full-width answer wrapper would swallow taps over the left pane.
        BOOL split=surface.split&&EQ(page,@"play");
        double bleed=inkMargin(inkRadius(48));
        double x=split?mx(0,f.origin.x-bleed):0;
        double xmax=split?mn(width,f.origin.x+f.size.width+bleed):width;
        parent=area(root,box(x,f.origin.y,xmax-x,f.size.height),[UIColor clearColor],0);
        parent.clipsToBounds=YES;f.origin.y=0;f.origin.x-=x;
    }
    UIScrollView *v=[[UIScrollView alloc]initWithFrame:f];
    v.contentInsetAdjustmentBehavior=2;v.keyboardDismissMode=1;v.showsVerticalScrollIndicator=NO;
    if(allowInk)v.clipsToBounds=NO;
    [parent addSubview:v];return v;
}
static void finishScroll(void){scroll.contentSize=CGSizeMake(usable,y+24);}
static void redraw(void){
    double off=scroll.contentOffset.y;render();if(scroll)scroll.contentOffset=CGPointMake(0,mn(mx(0,off),mx(0,scroll.contentSize.height-scroll.bounds.size.height)));
}
static long visibleRow(void){return table.indexPathsForVisibleRows.firstObject.row;}
static void goRow(long i){if(i>0&&i<Count(rows))[table scrollToRowAtIndexPath:[NSIndexPath indexPathForRow:i inSection:0] atScrollPosition:1 animated:NO];}
static long rowIndex(Str w){if(w.length)for(long i=0;i<Count(rows);i++)if(EQ(rows[i][0],w))return i;return 0;}
#import "Motion.h"
enum { PrefType,PrefReading,PrefImport,PrefSync,PrefCount };
static long prefIndex;
static BOOL padPref(long index){
    return surface.bookColumns&&EQ(page,@"settings")&&prefIndex==index;
}
static BOOL importing(void){return EQ(page,@"import")||padPref(PrefImport);}
static void clearImport(void);
static void settings(void){
    if(moving)return;
    prefIndex=PrefType;
    clearImport();push(@"settings");
}
static void head(Str title,Action leave,BOOL gear){
    VButton *goBack=icon(root,@"chevron.left",@"뒤로",left-9,top+3,ink,leave);
    goBack.frame=box(mx(0,left-16),top,58,50);
    double pad=EQ(page,@"login")?80:46;
    UILabel *heading=label(root,title,17,YES,ink,box(left+pad,top+1,usable-2*pad,46));
    heading.font=[UIFont systemFontOfSize:17 weight:.35];heading.textAlignment=1;
    if(gear)icon(root,@"slider.horizontal.3",@"설정",left+usable-33,top+3,muted,^{settings();});

}
static void screen(Str title,double foot,BOOL gear){
    head(title,^{back();},gear);
    scroll=scroller(box(left,top+51,usable,bottom-top-51-foot));y=10;
}
#import "PhoneType.h"
#import "Controls.h"
static UITextField *field(UIView *p,Str value,Str placeholder,CGRect f,long tag){
    UITextField *t=[[UITextField alloc]initWithFrame:f];t.tag=tag;t.text=value;t.placeholder=placeholder;t.borderStyle=3;t.backgroundColor=tile;t.textColor=ink;t.tintColor=accent;
    t.autocapitalizationType=0;t.autocorrectionType=1;t.returnKeyType=9;t.clearButtonMode=1;t.font=font(16,NO);t.delegate=app;
    [t addTarget:app action:@selector(edited:) forControlEvents:UIControlEventEditingChanged];[p addSubview:t];return t;
}
static void gotoReader(Str m,Str v,Str u,Str term){
    if(EQ(page,@"read")){flushFilter();saveTab();if(!incoming[@"place"])[app remember];}
    freshReader=YES;revealed=[NSMutableSet new];
    mode=m;book=v;unit=u;query=@"";sort=@"order";searchOpen=NO;
    BOOL nested=history.count>0;
    page=@"read";[history removeAllObjects];[detailTrail removeAllObjects];draft=nil;
    if(nested)root=navigation.viewControllers.firstObject.view;
    rebuild();render();goRow(rowIndex(term));
    if(nested)[navigation popToRootViewControllerAnimated:!UIAccessibilityIsReduceMotionEnabled()];
}
static void detail(Str w,Str origin){
    if(moving)return;
    [detailTrail addObject:@[w,origin?:@""]];push(@"detail");
}
static void rebuild(void){rows=selectRows(mode,book,unit,query,sort);cache=DictNew();[revealed removeAllObjects];}
static void setWordMask(UIView *cell,Str w,NSMutableSet *openWords,BOOL animate);
#import "ReaderTabs.h"
static void openImport(void);
#import "Shelf.h"
enum { VDefinitionTag=8590 };
@interface VDefinition:UIView {
@public
    double textHeight;
}
@end
@implementation VDefinition
@end
// Keep the header, controls and separator mounted when the global mask changes.
// A visible row pays the cost of preparing the soft layer only on first use.
static void setWordMask(UIView *cell,Str w,NSMutableSet *openWords,BOOL animate){
    VDefinition *body=(VDefinition*)[cell viewWithTag:VDefinitionTag];
    if(!body)return;
    BOOL enabled=On(opt[@"mask"]),open=!enabled||Has(openWords,w);
    VMaskControl *control=(VMaskControl*)[cell viewWithTag:VMaskTag];
    if(!control&&enabled){
        CGRect hit=body.frame;hit.size.height=body->textHeight;
        control=mountMask(body,mx(Int(opt[@"meaningPx"]),Int(opt[@"examplePx"])),animate||open,hit,@"뜻과 예문 보기",@"뜻과 예문 가리기",^{
            revealWord(w,openWords);
        });
    }
    if(control){
        control.hidden=!enabled;control.userInteractionEnabled=enabled;
        control.accessibilityElementsHidden=!enabled;
        showMaskContent(control,open,animate);
    }
}
#import "PhoneReader.h"
static double card(UIView *p,Arr row,BOOL full,NSMutableSet *visibleWords){
    if(!surface.pad)return phoneCard(p,row,full,visibleWords);
    Str w=row[0];Arr d=W[w];BOOL dense=On(opt[@"tight"]);
    double size=Int(opt[@"wordPx"]),def=Int(opt[@"meaningPx"]),ex=Int(opt[@"examplePx"]),t=dense?8:16;
    BOOL local=Count(row)>3;
    // A single table row owns the word and its definition. Keeping their
    // identity together avoids reflow when a saved word is removed.
    BOOL columns=!full&&surface.bookColumns;
    double span=full?usable:surface.readerWidth;
    double bodyX=columns?surface.meaningX:0,textWidth=span-bodyX;
    double titleWidth=columns?surface.wordWidth:span-88;
    double end=line(p,local?row[3]:w,size,YES,ink,0,t+3,titleWidth);
    double actionsY=columns?mx(t+44,end+(dense?0:5)):t;
    if(p){
        if(!full)button(p,@"",box(0,t,columns?titleWidth:span-86,columns?actionsY-t:mx(42,end-t)),ink,nil,12,^{detail(w,nil);}).accessibilityLabel=F(@"%@ 상세",spelling(w));
        sound(p,w,columns?0:span-83,actionsY);
        starIcon(p,w,columns?48:span-40,actionsY);
    }
    double start=columns?t+6:mx(t+42,end)+(dense?0:3);
    VDefinition *body=nil;
    if(p){
        body=[[VDefinition alloc]initWithFrame:box(bodyX,start,textWidth,1)];
        body.tag=VDefinitionTag;body.backgroundColor=[UIColor clearColor];[p addSubview:body];
    }
    t=0;
    Str headline=local?row[2]:[d[1] length]?F(@"%@. %@",d[1],d[2]):d[2];
    t=line(body,headline,def,YES,ink,0,t,textWidth);
    if(!local&&[row[2] length]&&![d[2] containsString:row[2]])t=line(body,F(@"교재 뜻   %@",row[2]),def,NO,accent,0,t+4,textWidth);
    if([d[3] length]&&(full||On(opt[@"example"]))){
        t=exampleText(body,d[3],(full||On(opt[@"translation"]))?d[4]:nil,
                      0,t+(dense?5:10),textWidth,ex,ex,dense?2:5,NO);
    }
    double textHeight=t;
    if(!full){
        BOOL related=NO;
        double h=dense?26:32,lastEnd=0;
        for(long g=5;g<=7;g++){
            if(!visibleRelation(d,g))continue;
            if(!related){t+=dense?5:10;related=YES;}
            Str title=(@[@"유의어",@"혼동어",@"같은 주제"])[g-5];
            double base=0,labelWidth=g==7?67:51;
            if(columns&&g==6&&lastEnd>0){
                double need=labelWidth+mx(44,menuSize(d[g][0],14,2000).width+10);
                if(lastEnd+24+need<=textWidth){base=lastEnd+24;t-=h;}
            }
            double startX=base+labelWidth,x=startX;
            if(p)label(body,title,13,YES,g==5?hex(0xa5c4ef):g==6?accent:mint,box(base,t,labelWidth,h));
            for(long i=0;i<lo(g==6?1:2,Count(d[g]));i++){
                Str term=d[g][i];
                double span=mn(textWidth-startX,mx(44,menuSize(term,14,2000).width+10));
                if(x+span>textWidth){x=startX;t+=h;}
                if(p&&x>startX)label(body,@"·",14,YES,muted,box(x-10,t,9,h));
                if(p){
                    VButton *b=button(body,term,box(x,t,span,h),hex(0xe0e0e6),nil,14,^{detail(term,w);});
                    b.titleLabel.font=font(14,NO);b.accessibilityLabel=F(@"%@, %@",title,term);
                }
                x+=span+14;
            }
            lastEnd=x;t+=h;
        }
    }
    body.frame=box(bodyX,start,textWidth,t);
    if(p&&!full){
        body->textHeight=textHeight;
        if(On(opt[@"mask"]))setWordMask(p,w,visibleWords,NO);
    }
    t+=start;
    if(columns)t=mx(t,actionsY+44);
    t+=dense?11:20;
    if(p&&!full){
        area(p,box(0,t-.5,span,.5),[ink colorWithAlphaComponent:.145],0);
        if(surface.pad){
            UIView *mark=area(p,box(-12,(t-32)/2,3,32),accent,1.5);
            mark.tag=VReaderFocus;mark.hidden=YES;mark.userInteractionEnabled=NO;
        }
    }
    return t;
}
#import "WordDetail.h"
static void paintQuizStar(void);
static void refreshAccountUI(void);
#import "Mobile.h"
#import "SystemLogin.h"
#import "QuizletImport.h"
static void applyRemote(void);
static void syncRows(void);
#import "Appearance.h"
#import "CardBackup.h"
static void showSync(void){
    screen(@"동기화 및 백업",0,NO);syncRows();
}
// Never replace the navigation button while a first-party sync callback
// arrives. Leave the selected reading or import controls mounted.
static void refreshAccountUI(void){
    if(EQ(page,@"settings")&&surface.bookColumns){
        refreshPadAccount();
    }else if(EQ(page,@"settings")){
        UILabel *value=(UILabel*)[scroll viewWithTag:SettingsSyncLabel];
        value.text=incoming.count?@"새 기록":(connected||On(db[@"systemUsed"]))?@"Sites":@"";
        [scroll viewWithTag:SettingsSyncRow].accessibilityLabel=F(@"동기화 및 백업 %@",value.text);
    }else if(EQ(page,@"sync")){
        double offset=scroll.contentOffset.y;
        endGroup();clear(scroll);y=10;syncRows();
        scroll.contentOffset=CGPointMake(0,mn(mx(0,offset),mx(0,scroll.contentSize.height-scroll.bounds.size.height)));
    }else if(EQ(page,@"play"))paintQuizStar();
    else if(EQ(page,@"detail")||EQ(page,@"results"))updateVisibleStars(scroll);
}
static void syncRows(void){
    if(syncConfigured()){
        groupLabel(@"Sites");
        insetRow(48);
        statusLabel=label(scroll,status,15,YES,warning?accent:(On(db[@"link"])||On(db[@"systemUsed"]))?mint:muted,box(16,y,usable-32,48));y+=48;
        if(incoming.count)rowAction(@"다른 기기의 새 기록",@"가져오기",^{applyRemote();});
        rowAction(surface.pad?@"iPad 시스템 로그인":@"iPhone 시스템 로그인",On(db[@"systemUsed"])?@"동기화":@"연결하기",^{systemSync();});
        hint(@"시스템 로그인은 동기화할 때마다 확인이 필요합니다.");
        groupLabel(@"자동 동기화");
        if(!On(db[@"link"])||!connected)rowAction(@"앱 내 로그인",@"자동 연동",^{startLink(YES);});
        if(On(db[@"link"])){
            rowAction(@"지금 동기화",@"새로고침",^{if(loginRequired)startLink(YES);else syncNow();});
            rowAction(@"자동 동기화 중지",@"중지",^{db[@"link"]=@NO;discardSession();incoming=DictNew();setStatus(@"자동 동기화 꺼짐",NO);save();refreshAccountUI();});
        }
    }
    if(qLibrary){
        groupLabel(@"Quizlet · 이 기기");
        rowAction(@"카드별 즐겨찾기 복사",F(@"%ld장",qCount(qAll)),^{copyQState();});
        rowAction(@"카드별 즐겨찾기 붙여넣기",@"복원",^{pasteQState();});
        hint(@"Quizlet 카드와 즐겨찾기는 기기에 저장됩니다. 동일한 세트가 있는 기기에서 복원할 수 있습니다.");
    }
    if(Count(db[@"imports"])){
        groupLabel(@"내 세트 백업");
        rowAction(@"세트와 즐겨찾기 복사",F(@"%ld개 세트",Count(db[@"imports"])),^{copySets();});
    }
    groupLabel(@"Vocab 즐겨찾기 백업");
    rowAction(@"목록 복사",F(@"%ld개",Count(stars)),^{[UIPasteboard generalPasteboard].string=[stars componentsJoinedByString:@"\n"];message(@"즐겨찾기 복사 완료");});
    rowAction(@"목록 붙여넣기",@"추가",^{
        List add=ListNew();for(Str term in [[UIPasteboard generalPasteboard].string componentsSeparatedByString:@"\n"]){
            Str w=trim(term);if(W[w]&&!qItem(w)&&!Has(stars,w)&&!Has(add,w))Add(add,w);
        }
        if(!add.count){message(@"추가할 단어가 없습니다.");return;}
        confirm(@"즐겨찾기 가져오기",F(@"단어 %ld개를 추가하시겠습니까?",Count(add)),@"추가",^{
            for(Str w in add){Add(stars,w);if(builtIn(w))pending[w]=@YES;}changed=YES;save();refreshAccountUI();syncNow();
        });
    });
    if([[NSBundle mainBundle] pathForResource:@"restore" ofType:@"json"]){
        rowAction(@"기본 백업",@"복원",^{
            confirm(@"즐겨찾기를 복원하시겠습니까?",@"이 기기에 없는 단어만 추가됩니다. 사이트의 즐겨찾기는 변경되지 않습니다.",@"복원",^{
                long n=restoreSnapshot();save();refreshAccountUI();message(F(@"즐겨찾기 %ld개 복원",n));
            });
        });
    }
    finishScroll();
}
static Arr candidates;

static void startTest(Arr retry){
    Map c=retry?deck[@"config"]:cfg;
    Arr words=retry?pool(c):candidates;
    long count=retry?Count(retry):EQ(c[@"count"],@"all")?Count(words):lo(Int(c[@"count"]),Count(words));
    if(count<=0||(On(c[@"timed"])&&(Int(c[@"minutes"])<=0||Int(c[@"minutes"])>999))){message(@"문항 수와 시간 제한을 확인하십시오.");return;}
    Map old=deck;beginQuiz(c,words,count,retry);
    if(old==deck){message(@"이 범위에서 문제를 만들 수 없습니다.");return;}
    if(retry&&EQ(page,@"results")){page=@"play";openQuiz=NO;render();}
    else {openQuiz=NO;push(@"play");}
}
static void launch(void){
    [root endEditing:YES];
    if(quiz&&!Int(progress[@"end"])){
        confirm(@"새 퀴즈를 시작하시겠습니까?",@"진행 중인 퀴즈의 기록이 삭제됩니다.",@"새 퀴즈 시작",^{startTest(nil);});
    }
    else startTest(nil);
}
#import "QuizSetup.h"
static void showNumeric(void){
    BOOL minutes=EQ(page,@"minutes");
    screen(minutes?@"시간 제한":@"문항 수",0,NO);section(minutes?@"전체 풀이 시간 (분)":@"출제할 문항 수");
    UITextField *t=field(scroll,EQ(cfg[page],@"all")?@"":cfg[page],minutes?@"1–999":@"1–9999",box(0,y,usable,49),3);t.keyboardType=4;y+=65;
    button(scroll,@"적용",box(0,y,usable,48),bg,accent,17,^{
        long n=Int(t.text);if(n<=0||n>(minutes?999:9999)){message(@"입력 범위를 벗어났습니다.");return;}
        cfg[page]=@(n).stringValue;if(minutes)cfg[@"timed"]=@YES;save();back();
    });y+=60;finishScroll();[t becomeFirstResponder];
}
#import "Topics.h"
enum { UnitButtonBase=24000, UnitCountTag=23701 };
static void updateUnits(Arr keys,BOOL topics){
    if(topics){
        UITableView *list=(UITableView*)scroll;
        if(list.tag!=2810||!topicsDelegate)return;
        for(NSIndexPath *path in list.indexPathsForVisibleRows){
            if(path.row>=Count(topicsDelegate->matches))continue;
            BOOL on=Has(draft,topicsDelegate->matches[path.row]);
            UIView *body=[list cellForRowAtIndexPath:path].contentView;
            [body viewWithTag:TopicCheckTag].hidden=!on;
            [body viewWithTag:VMenuTag].accessibilityTraits=UIAccessibilityTraitButton|(on?UIAccessibilityTraitSelected:0);
        }
        topicCount();return;
    }
    UILabel *summary=(UILabel*)[scroll viewWithTag:UnitCountTag];
    summary.text=draft.count?F(@"%ld개 선택",Count(draft)):@"전체";
    for(UIView *v in scroll.subviews){
        long i=v.tag-UnitButtonBase;
        if(i<0||i>=Count(keys)||![v isKindOfClass:[VButton class]])continue;
        VButton *b=(VButton*)v;BOOL on=Has(draft,keys[i]);
        b.backgroundColor=on?accent:tile;[b setTitleColor:on?bg:ink forState:0];
        b.accessibilityTraits=UIAccessibilityTraitButton|(on?UIAccessibilityTraitSelected:0);
    }
}
static void showPicker(void){
    BOOL select=EQ(page,@"units");Str src=select?cfg[@"source"]:mode;
    Arr keys=units[[src stringByAppendingString:pickBook]];
    if(select&&!draft)draft=[cfg[@"units"][pickBook] mutableCopy]?:ListNew();
    BOOL topics=EQ(pickBook,@"502")&&EQ(src,@"main");
    head(F(@"V%@  ·  %@",pickBook,EQ(src,@"appendix")?@"부록":topics?@"주제":@"단원 선택"),^{draft=nil;back();},NO);
    double start=top+56;
    if(topics){
        find=field(root,pickFilter,@"주제나 번호 검색",box(left,start,usable,40),2);start+=49;
    }
    scroll=scroller(box(left,start,usable,bottom-start-(select?70:0)));y=2;
    if(select){
        VButton *reset=button(scroll,@"선택 초기화",box(0,y,91,48),accent,nil,16,^{
            [draft removeAllObjects];updateUnits(keys,topics);
        });
        reset.accessibilityLabel=@"단원 선택 초기화";
        if(!topics){
            UILabel *summary=label(scroll,@"",16,NO,muted,box(98,y,usable-98,48));
            summary.tag=UnitCountTag;summary.textAlignment=2;
        }
        y+=48;
    }
    else rowAction(@"전체 보기",F(@"%ld개 단원",Count(keys)),^{gotoReader(mode,pickBook,@"",@"");});
    if(select&&!EQ(src,@"appendix")){
        double w=(usable-96)/2;
        UITextField *a=field(scroll,@"",@"시작",box(0,y+8,w,40),3),*b=field(scroll,@"",@"끝",box(w+5,y+8,w,40),3);
        a.keyboardType=4;b.keyboardType=4;
        button(scroll,@"구간 선택",box(2*w+10,y+8,86,40),ink,tile,14,^{
            long n=Int(a.text),m=Int(b.text);if(n<1||m<n||m>Int(keys.lastObject)){message(@"단원 번호를 확인하십시오.");return;}
            [draft removeAllObjects];for(Str u in keys)if(Int(u)>=n&&Int(u)<=m)Add(draft,u);[root endEditing:YES];updateUnits(keys,topics);
        });y+=58;
    }
    if(topics)showTopicRows(select);
    else{
    long i=0,cols=5;double w=(usable-(cols-1)*8)/cols;
    for(Str u in keys){
        Str title=u;
        BOOL chosen=select?Has(draft,u):(EQ(book,pickBook)&&EQ(unit,u));
        button(scroll,title,box((i%cols)*(w+8),y+7+(i/cols)*53,w,45),chosen?bg:ink,chosen?accent:tile,16,^{
            if(!select){gotoReader(mode,pickBook,u,@"");return;}
            if(Has(draft,u))[draft removeObject:u];else Add(draft,u);updateUnits(keys,NO);
        }).tag=UnitButtonBase+i;i++;
    }
    y+=((i+cols-1)/cols)*53+16;if(select)updateUnits(keys,NO);finishScroll();
    }
    if(select)primary(@"선택 적용",YES,^{
        Dict d=[cfg[@"units"] mutableCopy];
        if(draft.count&&Count(cfg[@"books"])==Count(books)&&!Count(d))cfg[@"books"]=@[pickBook];
        if(draft.count)d[pickBook]=[draft copy];else [d removeObjectForKey:pickBook];
        cfg[@"units"]=d;draft=nil;save();back();
    });
}
static BOOL expired(void){return Int(deck[@"deadline"])&&Int(deck[@"deadline"])<=now();}
static void doneQuiz(void){
    // The timer can finish a test while the submit alert is visible.
    if(!deck||Int(progress[@"end"])||(!EQ(page,@"play")&&!EQ(page,@"grid")))return;
    if(EQ(page,@"grid"))back();
    progress[@"end"]=expired()?deck[@"deadline"]:@(now());quiz[@"setup"]=@NO;touch(@"quiz");
    page=@"results";filter=0;gridStart=0;dissolve(root,.2,^{render();});
}
static void submit(void){
    long missing=0;for(NSNumber *a in progress[@"answers"])if(Int(a)<0)missing++;
    confirm(@"퀴즈를 제출하시겠습니까?",missing?F(@"미응답 %ld문항은 오답으로 처리됩니다.",missing):@"제출 후에는 답을 변경할 수 없습니다.",@"제출",^{doneQuiz();});
}
static void jump(long i){
    if(!EQ(page,@"play")||Int(progress[@"end"])||i<0||i>=total())return;
    if(expired()){doneQuiz();return;}
    double direction=i<current()?-1:1;
    progress[@"index"]=@(i);openQuiz=NO;touch(@"quiz");render();
    if(!UIAccessibilityIsReduceMotionEnabled()){
        UIView *prompt=scroll;
        prompt.transform=(CGAffineTransform){1,0,0,1,direction*13,0};prompt.alpha=.35;
        springUI(.28,.91,^{prompt.transform=pose(1,0);prompt.alpha=1;});
    }
}
static Str durationText(long ms){
    long sec=hi(0,(ms+999)/1000);return F(@"%02ld:%02ld",sec/60,sec%60);
}
#import "QuizPlay.h"
static void pages(long n,long step){
    if(n<=step)return;
    VButton *b=button(scroll,@"이전",box(0,y,74,40),ink,tile,15,^{gridStart-=step;render();});b.enabled=gridStart>0;b.alpha=b.enabled?1:.3;
    label(scroll,F(@"%ld–%ld / %ld",gridStart+1,lo(gridStart+step,n),n),14,NO,muted,box(76,y,usable-152,40)).textAlignment=1;
    b=button(scroll,@"다음",box(usable-74,y,74,40),ink,tile,15,^{gridStart+=step;render();});b.enabled=gridStart+step<n;b.alpha=b.enabled?1:.3;y+=54;
}
static void showGrid(void){
    screen(@"문항 목록",68,NO);
    long count=0;for(NSNumber *a in progress[@"answers"])if(Int(a)>=0)count++;
    section(F(@"응답   %ld / %ld",count,total()));
    if(count<total())rowAction(@"미응답 문항",F(@"%ld문항",total()-count),^{back();jump([progress[@"answers"] indexOfObject:@(-1)]);});
    double w=(usable-24)/5;y+=10;
    long stop=lo(total(),gridStart+40);
    for(long i=gridStart;i<stop;i++){
        long j=i-gridStart;UIColor *color=answer(i)<0?tile:!On(deck[@"config"][@"instant"])?accent:right(i)?mint:red;
        button(scroll,F(@"%ld",i+1),box((j%5)*(w+6),y+(j/5)*48,w,42),answer(i)<0?ink:bg,color,15,^{back();jump(i);});
    }
    y+=((stop-gridStart+4)/5)*48+14;pages(total(),40);finishScroll();
    primary(@"제출",YES,^{submit();});
}
static void showResults(void){
    screen(@"퀴즈 결과",0,NO);List all=ListNew(),correct=ListNew(),wrong=ListNew(),missed=ListNew(),retry=ListNew();
    for(long i=0;i<total();i++){
        Add(all,@(i));if(right(i))Add(correct,@(i));
        else{Add(retry,question(i));if(answer(i)<0)Add(missed,@(i));else Add(wrong,@(i));}
    }
    y=line(scroll,F(@"%ld점", (Count(correct)*100+total()/2)/total()),40,YES,accent,0,y+10,usable)+6;
    hint(F(@"%@    ·    %ld / %ld 정답    ·    %@",deck[@"scopeName"],Count(correct),total(),durationText(Int(progress[@"end"])-Int(deck[@"start"]))));
    if(retry.count){
        button(scroll,F(@"오답 및 미응답 %ld문항 다시 풀기",Count(retry)),box(0,y,usable,48),bg,accent,16,^{startTest(retry);});y+=56;
    }
    button(scroll,@"전체 다시 풀기",box(0,y,usable,45),ink,tile,16,^{startTest(deck[@"questions"]);});y+=62;
    segments(@[@"전체",F(@"정답 %ld",Count(correct)),F(@"오답 %ld",Count(wrong)),F(@"미응답 %ld",Count(missed))],@[@"0",@"1",@"2",@"3"],@[@(filter).stringValue],4,^(Str s){filter=Int(s);gridStart=0;render();});
    Arr subset=(@[all,correct,wrong,missed])[filter];
    if(!subset.count)hint(@"해당 문항 없음");
    for(long k=gridStart;k<lo(Count(subset),gridStart+20);k++){
        long i=Int(subset[k]);Map q=question(i);Str w=target(q);long a=answer(i);
        label(scroll,F(@"%ld번   %@",i+1,right(i)?@"정답":a<0?@"미응답":@"오답"),14,YES,right(i)?mint:red,box(0,y,usable-85,42));
        sound(scroll,w,usable-80,y);starIcon(scroll,w,usable-40,y);y+=43;
        double s=y;y=0;
        UIView *review=area(scroll,box(0,s,usable,1),[UIColor clearColor],0);
        y=line(review,face(quizSet(deck[@"config"]),w),21,YES,ink,0,y,usable)+4;y=line(review,meaning(w,deck[@"config"]),16,YES,ink,0,y,usable)+6;
        if(a>=0&&!right(i)){Str v=q[@"words"][a];y=line(review,F(@"선택한 답   %@   %@",face(quizSet(deck[@"config"]),v),meaning(v,deck[@"config"])),14,NO,red,0,y,usable)+5;}
        if(On(deck[@"config"][@"examples"])&&[W[w][3] length]){
            double ex=Int(opt[@"examplePx"]);
            y=exampleText(review,W[w][3],W[w][4],0,y+4,usable,ex,ex,4,NO);
        }
        review.frame=box(0,s,usable,y);y+=s;
        if(On(opt[@"quizMask"])){
            Str key=F(@"result%@-%ld",deck[@"id"],i);
            BOOL shown=Has(revealed,key);
            long tag=VResultMaskTag+k;
            VMaskControl *control=mountMask(review,mx(19,Int(opt[@"examplePx"])),shown,review.frame,@"정답과 예문 표시",@"정답과 예문 가리기",^{
                BOOL open=!Has(revealed,key);
                if(open)[revealed addObject:key];else [revealed removeObject:key];
                showMaskContent((VMaskControl*)[scroll viewWithTag:tag],open,YES);
            });
            control.tag=tag;
        }else button(scroll,@"",box(0,s,usable,y-s),ink,nil,15,^{detail(w,nil);});
        y+=14;area(scroll,box(0,y,usable,.6),lineColor,0);y+=9;
    }
    pages(Count(subset),20);finishScroll();
}
static void applyRemote(void){
    confirm(@"학습 기록을 가져오시겠습니까?",@"더 최근에 저장된 항목만 가져옵니다. 퀴즈 기록을 가져오면 이 기기의 퀴즈가 교체됩니다.",@"가져오기",^{
        for(Str k in @[@"quiz",@"opt",@"place"]){
            Map item=incoming[k];if(!item||Int(item[@"stamp"])<=Int(stamps[k]))continue;
            Map data=item[@"value"];
            if(EQ(k,@"quiz")){
                if(!playableQuiz(data)){message(@"퀴즈 기록과 단어장을 확인하십시오.");continue;}
                db[@"config"]=[data[@"deck"][@"config"] mutableCopy];
            }else if(EQ(k,@"place")&&!W[data[@"term"]])continue;
            db[k]=data;stamps[k]=sent[k]=item[@"stamp"];
        }
        incoming=DictNew();attach();save();openQuiz=NO;quizDirty=YES;quizContext=nil;Map pos=db[@"place"];
        gotoReader(pos[@"mode"]?:@"main",pos[@"volume"]?:@"",pos[@"chapter"]?:@"",pos[@"term"]);
        if(pos&&!EQ(pos[@"sort"],@"order")){sort=pos[@"sort"];rebuild();render();goRow(rowIndex(pos[@"term"]));}
        message(@"학습 기록 업데이트 완료");
    });
}
static void render(void){
    if(!ready||drawing||width<200||height<160)return;
    drawing=YES;[root endEditing:YES];
    endGroup();timerLabel=nil;statusLabel=nil;[note removeFromSuperview];note=nil;
    if(atHome()){drawHome();mountSession();drawing=NO;focusStudyPage();return;}
    table=nil;scroll=nil;find=nil;clear(root);
    root.backgroundColor=inGroups()?hex(0x111113):bg;
    if(EQ(page,@"settings"))showSettings();
    else if(EQ(page,@"detail"))showDetail();
    else if(EQ(page,@"shelf"))showShelf();
    else if(isQPicker())showQLibrary();
    else if(EQ(page,@"sets")||EQ(page,@"pickSet"))showMySets();
    else if(EQ(page,@"type"))showType();
    else if(EQ(page,@"reading"))showReading();
    else if(EQ(page,@"scope"))showScope();
    else if(EQ(page,@"moreQuiz"))showMoreQuiz();
    else if(EQ(page,@"sync"))showSync();
    else if(EQ(page,@"import"))showImport();
    else if(EQ(page,@"readerUnits")||EQ(page,@"units"))showPicker();
    else if(EQ(page,@"count")||EQ(page,@"minutes"))showNumeric();
    else if(EQ(page,@"play"))play();
    else if(EQ(page,@"grid"))showGrid();
    else if(EQ(page,@"results"))showResults();
    else if(EQ(page,@"login"))showLogin();
    mountSession();drawing=NO;focusStudyPage();
}
#import "PadInput.h"
@implementation VocabController
-(BOOL)canBecomeFirstResponder {return studyPage();}
-(void)pressesBegan:(NSSet*)presses withEvent:(UIPressesEvent*)event {
    if(!acceptsStudyKeys()){[super pressesBegan:presses withEvent:event];return;}
    NSMutableSet *remaining=[NSMutableSet new];
    BOOL used=NO;
    for(UIPress *press in presses){
        UIKey *key=press.key;
        StudyKey code=key?studyKey(key.keyCode,key.modifierFlags):StudyIgnore;
        // Take at most one study action per physical event. Changed, ended
        // and cancelled events never re-run a command.
        if(code==StudyIgnore||(!used&&!handleStudyPress(code)))[remaining addObject:press];
        else used=YES;
    }
    if(remaining.count)[super pressesBegan:remaining withEvent:event];
}
-(ASPresentationAnchor)presentationAnchorForWebAuthenticationSession:(ASWebAuthenticationSession*)session {
    return self.view.window;
}
-(void)viewDidLoad {
    [super viewDidLoad];app=self;self.view.backgroundColor=bg;self.view.tintColor=accent;beginNavigation();
    history=ListNew();detailTrail=ListNew();revealed=[NSMutableSet new];incoming=DictNew();
    loadData();
    Map place=qScope(db[@"cardPlace"][@"volume"])?db[@"cardPlace"]:db[@"place"];
    if(place){mode=place[@"mode"];book=place[@"volume"];unit=place[@"chapter"];sort=place[@"sort"];}
    rebuild();ready=YES;
    [NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    if(On(db[@"link"]))startLink(NO);
    else if(On(db[@"systemUsed"]))setStatus(@"수동 동기화",NO);
}
-(void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect r=self.view.bounds;UIEdgeInsets inset=self.view.safeAreaInsets;
    if(r.size.width==lastFrame.size.width&&r.size.height==lastFrame.size.height&&inset.top==lastInset.top&&inset.bottom==lastInset.bottom&&inset.left==lastInset.left&&inset.right==lastInset.right)return;
    navigation.view.frame=r;
    BOOL first=width==0;long old=visibleRow();lastFrame=r;lastInset=inset;
    width=r.size.width;height=r.size.height;left=mx(mx(inset.left,inset.right)+16,(width-740)*.5);
    usable=width-left*2;top=inset.top;bottom=height-mx(inset.bottom,6);
    surface=studySurface([UIDevice currentDevice].userInterfaceIdiom==UIUserInterfaceIdiomPad,
                         width,height,mx(inset.left,inset.right),bottom-top);
    render();
    if(EQ(page,@"read"))goRow(first?rowIndex(db[qScope(book)?@"cardPlace":@"place"][@"term"]):old);
}
-(BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer*)gesture {
    return mayStartGesture(moving||returning||buttonPop||navigation.transitionCoordinator!=nil,
                           Count(navigation.viewControllers),Count(history));
}
-(void)finishNavigation {settleNavigation();focusStudyPage();}
-(void)navigationController:(UINavigationController*)nav willShowViewController:(UIViewController*)vc animated:(BOOL)animated {
    moving=YES;
    long token=++transitionID;
    id<UIViewControllerTransitionCoordinator> coordinator=nav.transitionCoordinator;
    if(coordinator){
        [coordinator animateAlongsideTransition:nil completion:^(id<UIViewControllerTransitionCoordinatorContext> context){
            if(token!=transitionID)return;
            // A cancelled interactive pop can omit the destination's didShow.
            // Wait for UIKit to restore the original stack before checking it.
            if([context isCancelled])buttonPop=NO;
            checkNavigationAfter(0);
        }];
    }
    checkNavigationAfter(animated?.55:0);
}
-(void)navigationController:(UINavigationController*)nav didShowViewController:(UIViewController*)vc animated:(BOOL)animated {
    // Defer a queued back by one main-loop turn so UIKit can finish didShow.
    if(!returning&&!backSource&&vc==nav.topViewController&&!gestureActive()&&!nav.transitionCoordinator)settleNavigation();
    else checkNavigationAfter(0);
    focusStudyPage();
    if((EQ(page,@"minutes")||EQ(page,@"count"))&&scroll)[[scroll viewWithTag:3] becomeFirstResponder];
}
-(void)hideNote {
    UILabel *toast=note;note=nil;
    if(UIAccessibilityIsReduceMotionEnabled()){[toast removeFromSuperview];return;}
    [UIView animateWithDuration:.18 delay:0 options:UIViewAnimationOptionAllowUserInteraction animations:^{toast.alpha=0;} completion:^(BOOL finished){[toast removeFromSuperview];}];
}
-(void)remember {
    if(EQ(page,@"read")&&table&&!query.length&&!EQ(sort,@"random")&&EQ(mode,@"main")){
        if(qScope(book)){
            long pos=visibleRow();
            if(table.indexPathsForVisibleRows.count&&pos<Count(rows)){
                Map here=@{@"mode":mode,@"volume":book,@"chapter":@"",@"sort":sort,@"term":rows[pos][0]};
                if(!EQ(here,db[@"cardPlace"])){db[@"cardPlace"]=here;save();}
            }
            return;
        }
    }
    if(EQ(page,@"read")&&!qScope(book)&&!EQ(mode,@"stars")&&db[@"cardPlace"]){[db removeObjectForKey:@"cardPlace"];save();}
    if(imported(book)||incoming[@"place"]||!EQ(page,@"read")||!table||!rows.count||query.length||EQ(sort,@"random")||EQ(mode,@"stars"))return;
    long i=visibleRow();if(i>=Count(rows)||!table.indexPathsForVisibleRows.count)return;
    Map place=@{@"mode":mode,@"volume":book,@"chapter":unit,@"sort":sort,@"term":rows[i][0]};
    if(i==0&&!book.length&&EQ(mode,@"main")&&EQ(sort,@"order")&&!db[@"place"])return;
    if(!EQ(db[@"place"],place)){db[@"place"]=place;touch(@"place");}
}
-(void)dragDock:(UIPanGestureRecognizer*)gesture {dragTabs(gesture);}
-(void)advanceTab:(CADisplayLink*)link {advanceSlide(link);}
-(void)scrollViewWillBeginDragging:(UIScrollView*)view {
    if(view==table)clearReaderFocus();
    if(view==pager){stopAutoSlide();beginSlide();}
}
-(void)scrollViewDidScroll:(UIScrollView*)view {
    if(view==pager&&!parking&&width>0&&!autoSliding)paintLens(pageProgress());
}
-(void)scrollViewDidEndScrollingAnimation:(UIScrollView*)view {if(view==pager)settle();}
-(void)scrollViewDidEndDecelerating:(UIScrollView*)view {
    if(view==pager)settle();else if(view==table)[self remember];
}
-(void)scrollViewDidEndDragging:(UIScrollView*)view willDecelerate:(BOOL)decelerate {
    if(decelerate)return;
    if(view==pager)settle();else if(view==table)[self remember];
}
-(NSInteger)tableView:(UITableView*)v numberOfRowsInSection:(NSInteger)section {return Count(snapshots[v.tag-401]);}
-(CGFloat)tableView:(UITableView*)v heightForRowAtIndexPath:(NSIndexPath*)p {
    long i=v.tag-401;Arr data=snapshots[i];Dict memo=heights[i];
    if(p.row>=Count(data))return 60;
    // A favorites row retains its measured height when another row disappears.
    id identity=i==2?data[p.row][0]:@(p.row);
    NSNumber *n=memo[identity];
    if(!n)memo[identity]=n=@(card(nil,data[p.row],NO,opened[i]));
    return n.doubleValue;
}
-(UITableViewCell*)tableView:(UITableView*)v cellForRowAtIndexPath:(NSIndexPath*)p {
    long i=v.tag-401;Arr data=snapshots[i];
    UITableViewCell *cell=[v dequeueReusableCellWithIdentifier:@"entry"]?:[[UITableViewCell alloc]initWithStyle:0 reuseIdentifier:@"entry"];
    cell.backgroundColor=bg;cell.selectionStyle=0;clear(cell.contentView);
    if(p.row<Count(data)){
        // The transparent ink view may extend into both margins.
        double x=surface.pad?surface.readerX-1:0,usable=surface.pad?surface.readerWidth:width;
        UIView *column=area(cell.contentView,box(x,0,usable,1),[UIColor clearColor],0);
        column.clipsToBounds=NO;
        double h=card(column,data[p.row],NO,opened[i]);
        column.frame=box(x,0,usable,h);
    }
    return cell;
}
-(void)tableView:(UITableView*)v willDisplayCell:(UITableViewCell*)cell forRowAtIndexPath:(NSIndexPath*)path {
    long i=v.tag-401;
    if(i<0||i>=3||path.row>=Count(snapshots[i]))return;
    Str term=snapshots[i][path.row][0];
    [cell.contentView viewWithTag:VReaderFocus].hidden=v!=table||path.row!=focusRow;
    styleFavorite((VButton*)[cell.contentView viewWithTag:991],term);
    setWordMask(cell.contentView,term,opened[i],NO);
}
-(void)documentPicker:(UIDocumentPickerViewController*)picker didPickDocumentsAtURLs:(NSArray<NSURL*>*)urls {
    importFile(urls.firstObject);
}
-(void)edited:(UITextField*)sender {
    if(sender.tag==6){libraryQuery=sender.text?:@"";listQLibrary(YES);return;}
    if(sender.tag==5){setQuery=sender.text?:@"";listMySets();return;}
    if(sender.tag==4&&importing())importTitle=sender.text?:@"";
    if(sender.tag==1&&sender==find){filterPending=YES;query=sender.text?:@"";[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(filter) object:nil];[self performSelector:@selector(filter) withObject:nil afterDelay:.12];}
    if(sender.tag==2){pickFilter=sender.text?:@"";filterTopics();}
}
-(void)filter {
    filterPending=NO;
    if(!EQ(page,@"read")||!searchOpen)return;
    rebuild();saveTab();loadRows(chosen,YES);
}
-(BOOL)textFieldShouldReturn:(UITextField*)sender {
    [sender resignFirstResponder];if(sender.tag==4)redraw();return YES;
}
-(void)syncNow {[NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(upload) object:nil];[self performSelector:@selector(upload) withObject:nil afterDelay:.4];}
-(void)upload {syncNow();}
-(void)tick:(NSTimer*)timer {
    if(!moving&&deck&&!Int(progress[@"end"])&&expired()){
        if(EQ(page,@"grid")){back();}
        if(EQ(page,@"play"))doneQuiz();
        else{
            progress[@"end"]=deck[@"deadline"];touch(@"quiz");
            if(EQ(page,@"settings")&&EQ([history.lastObject firstObject],@"play")){history[history.count-1]=@[@"results",@0];filter=gridStart=0;}
            quizDirty=YES;if(EQ(page,@"quiz"))redraw();
        }
    }
    if(timerLabel&&Int(deck[@"deadline"]))timerLabel.text=durationText(Int(deck[@"deadline"])-now());
    if(busy&&!systemActive&&!EQ(page,@"login")&&now()-lastPush>45000){
        discardSession();syncFailure(@"연결 시간 초과 · 기기 기록 유지",NO);
    }
    if(On(db[@"link"])&&!loginRequired&&!EQ(page,@"login")&&!busy&&now()-lastPush>(changed&&connected?1200:45000))syncNow();
}
-(void)webView:(WKWebView*)web didStartProvisionalNavigation:(WKNavigation*)nav {
    if(web!=auth)return;
    serial++;busy=YES;lastPush=now();
    if(EQ(page,@"login"))loginMessage(@"연결 중…");
}
-(void)webView:(WKWebView*)web didCommitNavigation:(WKNavigation*)nav {
    if(web==auth&&EQ(page,@"login"))loginMessage(@"로그인 후 자동으로 연결됩니다.");
}
-(void)webView:(WKWebView*)web didFinishNavigation:(WKNavigation*)nav {
    if(web!=auth)return;
    if(EQ(page,@"login")&&EQ(web.URL.host,@"sync.invalid")&&(EQ(web.URL.path,@"/")||EQ(web.URL.path,@"/sync.html"))){
        busy=NO;sendRequest(YES);return;
    }
    readResponse(web);
}
-(void)webView:(WKWebView*)web didFailProvisionalNavigation:(WKNavigation*)nav withError:(NSError*)error {
    if(web!=auth||error.code==-999)return;
    Str msg=F(@"네트워크 오류 %ld · 기기 기록 유지",error.code);
    syncFailure(msg,NO);
    if(EQ(page,@"login"))loginMessage(msg);
}
-(void)webView:(WKWebView*)web didFailNavigation:(WKNavigation*)nav withError:(NSError*)error {[self webView:web didFailProvisionalNavigation:nav withError:error];}
-(void)webViewWebContentProcessDidTerminate:(WKWebView*)web {
    if(web!=auth)return;discardSession();syncFailure(@"연결 종료 · 재연결 필요",NO);
    if(EQ(page,@"login"))back();
}
@end
@interface VocabDelegate:NSObject<UIApplicationDelegate>
@property(nonatomic,strong) UIWindow *window;
@end
@implementation VocabDelegate
-(BOOL)application:(UIApplication*)appInstance didFinishLaunchingWithOptions:(NSDictionary*)options {
    self.window=[[UIWindow alloc]initWithFrame:[UIScreen mainScreen].bounds];
    self.window.rootViewController=[VocabController new];[self.window makeKeyAndVisible];return YES;
}
-(void)applicationDidEnterBackground:(UIApplication*)a {if(ready){if(atHome()&&pager&&autoSliding)settle();[app remember];save();if(changed)syncNow();}}
-(void)applicationDidBecomeActive:(UIApplication*)a {
    if(ready)checkNavigationAfter(0);
    if(ready&&atHome()&&pager&&oldOpaque!=UIAccessibilityIsReduceTransparencyEnabled())render();
    if(ready&&On(db[@"link"])&&!loginRequired&&!EQ(page,@"login")&&now()-lastPush>2500)syncNow();}
@end
int main(int argc,char **argv){@autoreleasepool{return UIApplicationMain(argc,argv,nil,NSStringFromClass([VocabDelegate class]));}}
