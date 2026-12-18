// Keep the glass shell at alpha 1. All interactive views live inside its contentView.
@protocol VGlassAPI
+ (id)effectWithStyle:(NSInteger)style;
- (void)setInteractive:(BOOL)interactive;
@end
@protocol VCornerAPI
+ (id)capsuleConfiguration;
- (void)setCornerConfiguration:(id)value;
@end
@protocol VEdgeAPI
- (void)setEdge:(NSUInteger)edge;
- (void)setScrollView:(UIScrollView*)view;
@end
static void attachBottomEdge(UIView *host,UIScrollView *list){
    if(!list||UIAccessibilityIsReduceTransparencyEnabled())return;
    Class klass=NSClassFromString(@"UIScrollEdgeElementContainerInteraction");
    id edge=[klass new];
    if([edge respondsToSelector:@selector(setEdge:)]&&[edge respondsToSelector:@selector(setScrollView:)]){
        [(id<VEdgeAPI>)edge setScrollView:list];[(id<VEdgeAPI>)edge setEdge:4];
        [host addInteraction:edge];
    }
}
static CGAffineTransform pose(double scale,double y){
    return (CGAffineTransform){scale,0,0,scale,0,y};
}
static void springUI(double duration,double damping,Action work){
    if(UIAccessibilityIsReduceMotionEnabled()){work();return;}
    [UIView animateWithDuration:duration delay:0 usingSpringWithDamping:damping initialSpringVelocity:0
        options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction
        animations:work completion:nil];
}
static UIView *glass(UIView *parent,CGRect frame,BOOL reactive){
    double r=frame.size.height*.5;
    BOOL opaque=UIAccessibilityIsReduceTransparencyEnabled();
    Class<VGlassAPI> make=(Class<VGlassAPI>)NSClassFromString(@"UIGlassEffect");
    UIVisualEffect *effect=nil;
    if(!opaque&&make&&[(Class)make respondsToSelector:@selector(effectWithStyle:)]){
        effect=[make effectWithStyle:0];
        if([effect respondsToSelector:@selector(setInteractive:)])[(id<VGlassAPI>)effect setInteractive:reactive];
    }
    BOOL liquid=effect!=nil;
    if(!opaque&&!liquid)effect=[UIBlurEffect effectWithStyle:16];
    UIVisualEffectView *shell=[[UIVisualEffectView alloc]initWithEffect:effect];
    shell.frame=frame;
    Class<VCornerAPI> caps=(Class<VCornerAPI>)NSClassFromString(@"UICornerConfiguration");
    if(liquid&&caps&&[(Class)caps respondsToSelector:@selector(capsuleConfiguration)]&&[shell respondsToSelector:@selector(setCornerConfiguration:)]){
        [(id<VCornerAPI>)shell setCornerConfiguration:[caps capsuleConfiguration]];
    }else{
        shell.layer.cornerRadius=r;shell.clipsToBounds=YES;
    }
    if(!liquid){
        shell.layer.borderWidth=.7;shell.layer.borderColor=[ink colorWithAlphaComponent:.18].CGColor;
        shell.contentView.backgroundColor=opaque?hex(0x303034):[hex(0x35353a) colorWithAlphaComponent:.27];
    }else{
        // A slight lift on a uniform dark surface, without a second blur.
        shell.contentView.layer.cornerRadius=r;
        shell.contentView.backgroundColor=[ink colorWithAlphaComponent:.048];
    }
    [parent addSubview:shell];return shell.contentView;
}
static void roundIcon(UIView *parent,Str glyph,Str title,double x,double t,Action action){
    UIView *material=glass(parent,box(x,t,44,44),YES);
    VButton *b=icon(material,glyph,title,2,1,ink,action);b.frame=box(0,0,44,44);
}
