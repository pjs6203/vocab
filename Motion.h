// Keep the reading view still when answering or revealing text.
// UIKit owns the page stack and its interactive pop transition.
static UINavigationController *navigation;
static UISelectionFeedbackGenerator *feedback;
#import "NavigationState.h"
static BOOL returning=NO,buttonPop=NO;
static UIView *backSource;
static long transitionID;
static BOOL gestureActive(void){
    long state=navigation.interactivePopGestureRecognizer.state;
    return state==1||state==2;
}
static void checkNavigationAfter(double seconds){
    [NSObject cancelPreviousPerformRequestsWithTarget:app selector:@selector(finishNavigation) object:nil];
    [app performSelector:@selector(finishNavigation) withObject:nil afterDelay:seconds];
}
static List draft;
static void back(void);
static void clearLoginOnSwipe(void);
static void selection(void){
    if(!feedback)feedback=[UISelectionFeedbackGenerator new];
    [feedback selectionChanged];
}
static void dissolve(UIView *v,double seconds,Action change){
    if(!v||UIAccessibilityIsReduceMotionEnabled()||moving){change();return;}
    [UIView transitionWithView:v duration:seconds
        options:UIViewAnimationOptionTransitionCrossDissolve|UIViewAnimationOptionAllowUserInteraction|UIViewAnimationOptionBeginFromCurrentState
        animations:change completion:nil];
}
static void fadeIn(UIView *v){
    if(!v||UIAccessibilityIsReduceMotionEnabled())return;
    v.alpha=0;
    [UIView animateWithDuration:.17 delay:0 options:UIViewAnimationOptionCurveEaseOut|UIViewAnimationOptionAllowUserInteraction animations:^{v.alpha=1;} completion:nil];
}
// Reading surfaces stay mounted underneath the navigation stack.
static void push(Str name){
    if(moving)return;
    if(atHome())pauseTabs();
    if(EQ(page,@"read")){flushFilter();saveTab();if(!incoming[@"place"])[app remember];}
    BOOL reusable=EQ(name,@"detail")&&(EQ(page,@"results")||EQ(page,@"detail"));
    id keep=reusable&&scroll?(id)scroll:@0;
    [history addObject:@[page,keep,@(scroll.contentOffset.y),@(width),@(height),@(top),@(bottom)]];
    [root endEditing:YES];
    UIViewController *child=[UIViewController new];root=child.view;
    root.frame=app.view.bounds;root.backgroundColor=bg;root.tintColor=accent;
    page=name;render();
    [navigation pushViewController:child animated:!UIAccessibilityIsReduceMotionEnabled()];
}
static void restorePage(UIViewController *target,BOOL gesture){
    if(!history.count||!target)return;
    if(EQ(page,@"login")&&gesture)clearLoginOnSwipe();
    if(EQ(page,@"detail")&&detailTrail.count)[detailTrail removeLastObject];
    if(EQ(page,@"units")||EQ(page,@"readerUnits"))draft=nil;
    Arr prev=history.lastObject;[history removeLastObject];
    root=target.view;page=prev[0];
    if(prev.count==7&&[prev[1] isKindOfClass:[UIScrollView class]]&&[prev[3] doubleValue]==width&&
       [prev[4] doubleValue]==height&&[prev[5] doubleValue]==top&&[prev[6] doubleValue]==bottom){
        scroll=prev[1];table=nil;find=nil;timerLabel=nil;statusLabel=nil;
        updateVisibleStars(scroll);return;
    }
    render();
    if(EQ(page,@"read"))return;
    if(scroll&&prev.count>2)scroll.contentOffset=CGPointMake(0,mn(mx(0,[prev[2] doubleValue]),mx(0,scroll.contentSize.height-scroll.bounds.size.height)));
}
static void back(void){
    if(returning||buttonPop)return;
    if(moving||gestureActive()||navigation.transitionCoordinator){
        backSource=root;checkNavigationAfter(.05);return;
    }
    Arr vcs=navigation.viewControllers;
    if(Count(vcs)<2||!history.count)return;
    if(navigation.topViewController.view!=root||history.count+1!=vcs.count){
        backSource=root;checkNavigationAfter(0);return;
    }
    [root endEditing:YES];
    UIViewController *dest=vcs[Count(vcs)-2];
    returning=YES;buttonPop=YES;backSource=nil;
    // Commit history only after UIKit accepts the pop. A nil result must
    // leave both the current page and its history fully intact.
    UIViewController *removed=[navigation popViewControllerAnimated:!UIAccessibilityIsReduceMotionEnabled()];
    if(removed&&navigation.topViewController==dest)restorePage(dest,NO);
    returning=NO;
    if(!removed){buttonPop=NO;moving=NO;}
    checkNavigationAfter(0);
}
static void settleNavigation(void){
    UIViewController *visible=navigation.topViewController;
    BOOL busy=returning||gestureActive()||navigation.transitionCoordinator!=nil;
    NavDecision action=navDecision(busy,Count(navigation.viewControllers),Count(history),
                                   visible.view==root,backSource&&backSource==root);
    if(action==NavWait){checkNavigationAfter(.08);return;}
    moving=NO;buttonPop=NO;backSource=nil;
    if(action==NavRestore)restorePage(visible,YES);
    navigation.interactivePopGestureRecognizer.enabled=mayStartGesture(NO,Count(navigation.viewControllers),Count(history));
    if(action==NavRetry){back();return;}
}
static void beginNavigation(void){
    UIViewController *reader=[UIViewController new];
    navigation=[[UINavigationController alloc]initWithRootViewController:reader];
    [navigation setNavigationBarHidden:YES animated:NO];
    [app addChildViewController:navigation];
    navigation.view.frame=app.view.bounds;navigation.view.backgroundColor=bg;
    [app.view addSubview:navigation.view];[navigation didMoveToParentViewController:app];
    root=reader.view;root.backgroundColor=bg;root.tintColor=accent;
    navigation.delegate=app;
    navigation.interactivePopGestureRecognizer.delegate=app;
    navigation.interactivePopGestureRecognizer.enabled=YES;
}
