#import "InkBlur.h"
#import "RevealState.h"
// Render only the text layer into a transparent surface at one sample per
// point. This keeps the blur independent of screen scale and material style.
static void prepareLayer(UIView *v){
    // This stroke is intentional ink. Keep its tint on the original view
    // and blur it with the text in the transparent snapshot.
    if(v.tag==VExampleRule)return;
    v.opaque=NO;v.backgroundColor=[UIColor clearColor];
    [v layoutIfNeeded];[v.layer displayIfNeeded];
    for(UIView *child in v.subviews)prepareLayer(child);
}
// Only executed when a masked row or question is first constructed.
static UIView *softenText(UIView *content,double size){
    UIView *parent=content.superview;
    if(!parent)return nil;
    CGRect f=content.frame;
    int r=inkRadius(size),pad=inkMargin(r);
    int w=(int)__builtin_ceil(f.size.width)+2*pad,h=(int)__builtin_ceil(f.size.height)+2*pad;
    UIImage *blurred=nil;
    if(w>2*pad&&h>2*pad&&w<=1100&&h<=4096){
        @autoreleasepool {
            prepareLayer(content);
            CGColorSpaceRef rgb=CGColorSpaceCreateDeviceRGB();
            CGContextRef ctx=rgb?CGBitmapContextCreate(0,w,h,8,w*4,rgb,kCGImageAlphaPremultipliedLast):0;
            if(rgb)CGColorSpaceRelease(rgb);
            if(ctx){
                CGContextClearRect(ctx,box(0,0,w,h));
                CGContextTranslateCTM(ctx,pad,h-pad);
                CGContextScaleCTM(ctx,1,-1);
                [content.layer renderInContext:ctx];CGContextFlush(ctx);
                InkPixel *pixels=CGBitmapContextGetData(ctx);
                NSMutableData *temp=[NSMutableData dataWithLength:(NSUInteger)w*h*sizeof(InkPixel)];
                if(pixels&&temp){
                    inkSoften(pixels,temp.mutableBytes,w,h,r);
                    CGImageRef out=CGBitmapContextCreateImage(ctx);
                    if(out){blurred=[UIImage imageWithCGImage:out];CGImageRelease(out);}
                }
                CGContextRelease(ctx);
            }
        }
    }
    if(blurred){
        UIImageView *inkView=[[UIImageView alloc]initWithImage:blurred];
        inkView.frame=box(f.origin.x-pad,f.origin.y-pad,w,h);
        inkView.userInteractionEnabled=NO;inkView.accessibilityElementsHidden=YES;
        [parent addSubview:inkView];return inkView;
    }
    UILabel *fallback=label(parent,@"•••",16,NO,muted,f);
    fallback.accessibilityElementsHidden=YES;return fallback;
}

// The controller belongs to the same parent as the two visual layers. It
// never retains the cell, the scroll view or the controller that hosts them.
enum { VMaskTag=8011, VResultMaskTag=12000, VChipTag=8012 };
@interface VMaskControl:VButton {
@public
    UIView *sharp,*haze;
    CGRect expandedHit;
    Str showText,hideText;
    RevealState state;
}
@end
@implementation VMaskControl
@end

static void showMaskContent(VMaskControl *control,BOOL open,BOOL animate){
    if(!control||!setRevealState(&control->state,open,control.run!=nil))return;
    RevealState target=control->state;
    UIView *sharp=control->sharp,*haze=control->haze;
    // Disable obscured links and VoiceOver access immediately, even during
    // interrupted animations. No completion can overwrite a subsequent tap.
    sharp.accessibilityElementsHidden=!target.interactive;
    sharp.userInteractionEnabled=target.interactive;
    if(control.run){
        control.frame=open?control->expandedHit:sharp.frame;
        control.accessibilityLabel=open?control->hideText:control->showText;
    }
    Action change=^{sharp.alpha=target.sharp;haze.alpha=target.haze;};
    if(!animate||UIAccessibilityIsReduceMotionEnabled()){change();return;}
    [UIView animateWithDuration:.115 delay:0 options:UIViewAnimationOptionBeginFromCurrentState|UIViewAnimationOptionAllowUserInteraction|UIViewAnimationOptionCurveEaseOut animations:change completion:nil];
}
static VMaskControl *mountMask(UIView *content,double size,BOOL open,CGRect openHit,Str show,Str hide,Action action){
    VMaskControl *control=[[VMaskControl alloc]initWithFrame:content.frame];
    control.tag=VMaskTag;
    control->sharp=content;control->haze=softenText(content,size);
    control->expandedHit=openHit;control->showText=show;control->hideText=hide;
    control.backgroundColor=[UIColor clearColor];
    if(action){
        control.run=action;
        [control addTarget:control action:@selector(invoke:) forControlEvents:UIControlEventTouchUpInside];
    }else{
        // Quiz answers already have a full-size tap target.
        control.userInteractionEnabled=NO;control.accessibilityElementsHidden=YES;
    }
    [content.superview addSubview:control];
    showMaskContent(control,open,NO);return control;
}
static void revealInside(UIView *container,BOOL open,BOOL animate){
    showMaskContent((VMaskControl*)[container viewWithTag:VMaskTag],open,animate);
}
