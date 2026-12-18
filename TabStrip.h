// One display link runs only during a programmatic slide. A finger drag uses
// UIKit's live offset. Both feed the same capsule and endpoint icon weights.
static PageSpring slide;
static CADisplayLink *slideClock;
static double slideTime,releaseSpeed;
static double lastWeights[4];
static UIColor *dockColor[65];
static long lastDrag=-1;

static void paintLens(double p){
    BOOL reduced=UIAccessibilityIsReduceMotionEnabled();
    double slot=clampTab(pager.contentOffset.x/width);
    if(reduced)slot=tabAtSlot(flight,nearestTab(p));
    LensMetrics l=reduced?lensMetrics(geometry,nearestTab(p)):
        travelLens(geometry,p,slot,autoSliding?slide.v:0);
    lens.frame=box(l.x,l.y,l.w,l.h);lens.layer.cornerRadius=.5*l.h;
    long active=tabAtSlot(flight,nearestTab(slot));
    for(long i=0;i<4;i++){
        double w=tabBlend(flight,slot,i);
        if(active!=lit)hits[i].accessibilityTraits=UIAccessibilityTraitButton|(active==i?UIAccessibilityTraitSelected:0);
        if(lastWeights[i]==w)continue;
        lastWeights[i]=w;
        long step=(long)(w*64+.5);
        if(!dockColor[step]){
            double t=step/64.;
            dockColor[step]=[UIColor colorWithRed:(228+27*t)/255. green:(228-55*t)/255. blue:(234-104*t)/255. alpha:1];
        }
        tabLabels[i].textColor=dockColor[step];glyphs[i].tintColor=dockColor[step];
        if(!reduced)glyphs[i].transform=pose(.94+.06*w+.032*4*w*(1-w),-.6*w-1.35*4*w*(1-w));
        else glyphs[i].transform=pose(1,0);
    }
    lit=active;
}
static void mountDock(void){
    DockMetrics d=geometry;
    UIView *holder=area(root,box(d.x,d.y,d.w,d.h),[UIColor clearColor],0);
    dock=glass(holder,box(0,0,d.w,d.h),NO);lit=-1;
    for(int i=0;i<3;i++)attachBottomEdge(holder,readers[i]);
    LensMetrics l=lensMetrics(d,chosen);
    lens=area(dock,box(l.x,l.y,l.w,l.h),[ink colorWithAlphaComponent:.125],l.h/2);
    lens.layer.borderColor=[ink colorWithAlphaComponent:.12].CGColor;
    lens.layer.borderWidth=.5;lens.userInteractionEnabled=NO;
    Arr titles=@[@"단어장",@"부록",@"즐겨찾기",@"퀴즈"];
    Arr names=@[@"book.fill",@"list.bullet.rectangle.fill",@"star.fill",@"checkmark.circle.fill"];
    double iconH=d.h>60?23:20,ty=(d.h-iconH-17)*.5;
    for(long i=0;i<4;i++){
        double x=5+d.slot*i;
        UIView *mark=area(dock,box(x,0,d.slot,d.h),[UIColor clearColor],0);
        mark.userInteractionEnabled=NO;mark.accessibilityElementsHidden=YES;
        lastWeights[i]=-1;
        UIImageView *im=[[UIImageView alloc]initWithImage:[UIImage systemImageNamed:names[i]]];
        im.contentMode=1;im.frame=box((d.slot-29)/2,ty,29,iconH);im.userInteractionEnabled=NO;
        [mark addSubview:im];glyphs[i]=im;
        UILabel *title=label(mark,titles[i],12,YES,ink,box(1,ty+iconH+1,d.slot-2,16));
        title.font=[UIFont systemFontOfSize:d.h>60?12:11.5 weight:.26];
        title.textAlignment=1;tabLabels[i]=title;
        VButton *hit=button(dock,@"",box(x,0,d.slot,d.h),ink,nil,14,^{openTab(i);});
        hits[i]=hit;hit.accessibilityLabel=i==1?@"부록, Appendix":titles[i];
        [hit addAction:[UIAction actionWithHandler:^(UIAction *e){
            if(!UIAccessibilityIsReduceMotionEnabled())
                springUI(.14,1,^{mark.transform=pose(.915,1);});
        }] forControlEvents:1];
        [hit addAction:[UIAction actionWithHandler:^(UIAction *e){
            springUI(.34,.72,^{mark.transform=pose(1,0);});
        }] forControlEvents:(1UL<<6)|(1UL<<7)|(1UL<<8)];
    }
    UIPanGestureRecognizer *pan=[[UIPanGestureRecognizer alloc]initWithTarget:app action:@selector(dragDock:)];
    pan.maximumNumberOfTouches=1;[dock addGestureRecognizer:pan];
    paintLens(chosen);
}
static double pageProgress(void){return displayPosition(flight,pager.contentOffset.x/width);}
static void placePanes(void){
    for(long i=0;i<4;i++)panes[i].frame=box(width*tabAtSlot(flight,i),0,width,height);
}
static void stopAutoSlide(void){
    autoSliding=NO;queuedTab=-1;slideTime=0;
    [slideClock invalidate];slideClock=nil;
}
static void beginSlide(void){
    if(!atHome())return;
    if(chosen<3){
        flushFilter();[find resignFirstResponder];saveTab();
    }
}
static void parkAt(long i){
    stopAutoSlide();parking=YES;
    flight=flightFor(i,i);
    placePanes();
    [pager setContentOffset:CGPointMake(i*width,0) animated:NO];
    bindTab(i);paintLens(i);parking=NO;
}
static void pauseTabs(void){
    if(pager&&chosen>=0&&(autoSliding||pager.dragging||pager.decelerating||pager.contentOffset.x!=width*chosen))parkAt(chosen);
}
static void settle(void){
    if(parking||!atHome()||width<=0)return;
    long slot=nearestTab(pager.contentOffset.x/width),i=tabAtSlot(flight,slot);
    long next=queuedTab;BOOL change=i!=chosen;
    if(change&&chosen<3){
        flushFilter();saveTab();
        if(!incoming[@"place"])[app remember];
    }
    if(i==3&&change)prepareQuiz();
    parkAt(i);
    if(next>=0&&next!=i)openTab(next);else if(change&&lastDrag!=i)selection();
    lastDrag=-1;
}
static void advanceSlide(CADisplayLink *link){
    if(link!=slideClock||!autoSliding)return;
    if(!atHome()||!pager||pager.dragging){stopAutoSlide();return;}
    double dt=link.targetTimestamp-(slideTime>0?slideTime:link.timestamp);
    slideTime=link.targetTimestamp;
    BOOL done=stepPage(&slide,dt);
    if(UIAccessibilityIsReduceMotionEnabled()){done=YES;slide.x=slide.goal;}
    [pager setContentOffset:CGPointMake(width*slide.x,0) animated:NO];
    paintLens(pageProgress());
    if(done)settle();
}
static void moveTo(long i,BOOL tap){
    if(!atHome()||moving||!pager||parking)return;
    double speed=tap?(autoSliding?slide.v:0):releaseSpeed;
    releaseSpeed=0;
    if(tap&&autoSliding&&i!=flight.from&&i!=flight.to&&flight.from!=flight.to){
        // Do not remap a moving page. Keep only the latest request.
        queuedTab=i;return;
    }
    queuedTab=-1;
    double start=pageProgress();
    if(UIAccessibilityIsReduceMotionEnabled()){
        beginSlide();if(i==3)prepareQuiz();
        BOOL change=i!=chosen;parkAt(i);if(change&&lastDrag!=i)selection();lastDrag=-1;return;
    }
    beginSlide();
    if(i==3)prepareQuiz();
    if(tap&&!autoSliding&&__builtin_fabs(start-chosen)<.001){
        flight=flightFor(chosen,i);placePanes();
    }
    long slot=tabAtSlot(flight,i);
    double physical=clampTab(pager.contentOffset.x/width);
    if(__builtin_fabs(slot-physical)*width<.5){settle();return;}
    [pager setContentOffset:pager.contentOffset animated:NO];
    slide=pageSpring(physical,slot,speed);
    autoSliding=YES;
    if(!slideClock){
        slideTime=0;
        slideClock=[CADisplayLink displayLinkWithTarget:app selector:@selector(advanceTab:)];
        float maxRate=(float)[UIScreen mainScreen].maximumFramesPerSecond;
        if(maxRate>=60)slideClock.preferredFrameRateRange=(CAFrameRateRange){60,maxRate,maxRate};
        [slideClock addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    }
}
static void openTab(long i){moveTo(i,YES);}
static void dragTabs(UIPanGestureRecognizer *g){
    if(moving||!atHome()||parking||!pager)return;
    long state=g.state;
    double p=trackTab(geometry,[g locationInView:dock].x);
    if(state==1){
        stopAutoSlide();beginSlide();parking=YES;
        [pager setContentOffset:pager.contentOffset animated:NO];
        flight=flightFor(chosen,chosen);placePanes();parking=NO;lastDrag=chosen;
    }
    if(state==1||state==2){
        if(nearestTab(p)!=lastDrag){lastDrag=nearestTab(p);selection();}
        if(lastDrag==3&&chosen!=3)prepareQuiz();
        if(UIAccessibilityIsReduceMotionEnabled())paintLens(nearestTab(p));
        else [pager setContentOffset:CGPointMake(p*width,0) animated:NO];
    }else{
        releaseSpeed=state==3?[g velocityInView:dock].x/geometry.slot:0;
        moveTo(state==3?nearestTab(p):chosen,NO);
    }
}
