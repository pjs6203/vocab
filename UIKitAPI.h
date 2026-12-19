// Public declarations for arm64 iOS cross-compilation. Xcode builds use SDK headers.
#ifdef USE_SDK
#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#import <AVFoundation/AVFoundation.h>
#import <WebKit/WebKit.h>
#import <AuthenticationServices/AuthenticationServices.h>
#import <zlib.h>
#else
typedef _Bool BOOL;
typedef long NSInteger,NSComparisonResult;
typedef unsigned long NSUInteger,NSStringEncoding;
typedef double CGFloat,NSTimeInterval;
typedef struct CGAffineTransform {double a,b,c,d,tx,ty;} CGAffineTransform;
typedef struct {float minimum,maximum,preferred;} CAFrameRateRange;
typedef struct CGPoint{double x,y;} CGPoint;
typedef struct CGSize{double width,height;} CGSize;
typedef struct CGRect{CGPoint origin;CGSize size;} CGRect;
typedef struct UIEdgeInsets{double top,left,bottom,right;} UIEdgeInsets;
#define YES ((_Bool)1)
#define NO ((_Bool)0)
#define nil ((id)0)
#define NSNotFound 0x7fffffffffffffffL
#define NSUTF8StringEncoding 4
#define NSJSONReadingMutableContainers 1
#define NSDocumentDirectory 9
#define NSUserDomainMask 1
#define CGRectMake(a,b,c,d) ((CGRect){{(a),(b)},{(c),(d)}})
#define UIEdgeInsetsMake(a,b,c,d) ((UIEdgeInsets){(a),(b),(c),(d)})
#define CGSizeMake(a,b) ((CGSize){(a),(b)})
#define CGPointMake(a,b) ((CGPoint){(a),(b)})
#define UIControlEventTouchUpInside (1UL<<6)
#define UIControlEventEditingChanged (1UL<<17)
@class NSString,NSNumber,NSArray,NSDictionary,NSData,NSURL,NSError,UIView,UIViewController,UIApplication,UITableView,UITableViewCell,NSIndexPath,UIButton,UILabel,WKWebView,WKNavigation,WKContentWorld,WKFrameInfo;
@protocol NSCopying @end
@protocol NSFastEnumeration
- (NSUInteger)countByEnumeratingWithState:(void*)s objects:(id __unsafe_unretained *)objects count:(NSUInteger)count;
@end
@protocol UIApplicationDelegate @end
@protocol UITableViewDataSource @end
@protocol UIScrollViewDelegate @end
@protocol UITableViewDelegate <UIScrollViewDelegate> @end
@protocol UITextFieldDelegate @end
@protocol UIDocumentPickerDelegate @end
@protocol WKNavigationDelegate @end
@protocol ASWebAuthenticationPresentationContextProviding @end
@class UIWindow,ASWebAuthenticationSession;
typedef UIWindow *ASPresentationAnchor;
extern unsigned long compressBound(unsigned long);
extern int compress2(unsigned char*,unsigned long*,const unsigned char*,unsigned long,int);
extern int uncompress(unsigned char*,unsigned long*,const unsigned char*,unsigned long);
@protocol UINavigationControllerDelegate @end
@protocol UIGestureRecognizerDelegate @end
@protocol UIViewControllerTransitionCoordinatorContext
- (BOOL)isCancelled;
@end
@protocol UIViewControllerTransitionCoordinator
- (BOOL)animateAlongsideTransition:(void(^)(id<UIViewControllerTransitionCoordinatorContext>))animation completion:(void(^)(id<UIViewControllerTransitionCoordinatorContext>))done;
@end
extern BOOL UIAccessibilityIsReduceMotionEnabled(void);
extern BOOL UIAccessibilityIsReduceTransparencyEnabled(void);
extern Class NSClassFromString(NSString*);
@class UIGestureRecognizer;
extern const unsigned long long UIAccessibilityTraitSelected,UIAccessibilityTraitButton;
#define UIControlEventValueChanged (1UL<<12)
#define UIViewAnimationOptionTransitionCrossDissolve (5UL<<20)
#define UIViewAnimationOptionAllowUserInteraction (1UL<<1)
#define UIViewAnimationOptionBeginFromCurrentState (1UL<<2)
#define UIViewAnimationOptionCurveEaseOut (2UL<<16)
__attribute__((objc_root_class)) @interface NSObject {Class isa;}
+ (instancetype)alloc;
+ (BOOL)respondsToSelector:(SEL)sel;
- (BOOL)respondsToSelector:(SEL)sel;
+ (instancetype)new;
+ (Class)class;
- (Class)class;
- (instancetype)init;
- (id)copy;
- (id)mutableCopy;
- (BOOL)isKindOfClass:(Class)c;
- (BOOL)isEqual:(id)o;
- (NSString*)description;
- (void)performSelector:(SEL)s withObject:(id)o afterDelay:(double)d;
+ (void)cancelPreviousPerformRequestsWithTarget:(id)t selector:(SEL)s object:(id)o;
@end
@interface NSString:NSObject<NSCopying>
@property(readonly) NSUInteger length;
@property(readonly) NSString *lowercaseString,*uppercaseString;
@property(readonly) NSInteger integerValue;
+ (instancetype)stringWithFormat:(NSString*)fmt,...;
- (instancetype)initWithData:(NSData*)d encoding:(NSUInteger)e;
- (instancetype)initWithBytes:(const void*)b length:(NSUInteger)n encoding:(NSUInteger)e;
@property(readonly) NSString *stringByDeletingPathExtension;
- (BOOL)isEqualToString:(NSString*)s;
- (unsigned short)characterAtIndex:(NSUInteger)index;
- (NSString*)substringFromIndex:(NSUInteger)start;
- (NSString*)substringToIndex:(NSUInteger)end;
- (BOOL)hasPrefix:(NSString*)s;
- (BOOL)containsString:(NSString*)s;
- (NSComparisonResult)compare:(NSString*)s;
- (NSString*)stringByAppendingString:(NSString*)s;
- (NSString*)stringByAppendingPathComponent:(NSString*)s;
- (NSString*)stringByReplacingOccurrencesOfString:(NSString*)from withString:(NSString*)to;
- (NSString*)stringByTrimmingCharactersInSet:(id)set;
- (NSArray*)componentsSeparatedByString:(NSString*)s;
- (NSData*)dataUsingEncoding:(NSUInteger)e;
@end
@interface NSCharacterSet:NSObject
+ (instancetype)whitespaceAndNewlineCharacterSet;
@end
@interface NSNumber:NSObject<NSCopying>
+ (NSNumber*)numberWithInt:(int)i;
+ (NSNumber*)numberWithInteger:(long)i;
+ (NSNumber*)numberWithUnsignedInteger:(unsigned long)i;
+ (NSNumber*)numberWithLongLong:(long long)i;
+ (NSNumber*)numberWithUnsignedLong:(unsigned long)i;
+ (NSNumber*)numberWithLong:(long)i;
+ (NSNumber*)numberWithBool:(BOOL)i;
+ (NSNumber*)numberWithDouble:(double)i;
@property(readonly) BOOL boolValue;
@property(readonly) NSInteger integerValue;
@property(readonly) double doubleValue;
@property(readonly) long long longLongValue;
@property(readonly) NSString *stringValue;
@end
@interface NSArray<__covariant ObjectType>:NSObject<NSFastEnumeration>
+ (instancetype)arrayWithObjects:(const id[])objects count:(NSUInteger)n;
@property(readonly) NSUInteger count;
@property(readonly) ObjectType firstObject,lastObject;
- (ObjectType)objectAtIndexedSubscript:(NSUInteger)i;
- (NSUInteger)indexOfObject:(id)item;
- (BOOL)containsObject:(id)o;
- (NSString*)componentsJoinedByString:(NSString*)s;
- (NSArray*)sortedArrayUsingComparator:(NSComparisonResult (^)(id,id))comparator;
@end
@interface NSMutableArray<ObjectType>:NSArray<ObjectType>
- (void)addObject:(ObjectType)o;
- (void)insertObject:(ObjectType)o atIndex:(NSUInteger)i;
- (void)removeAllObjects;
- (void)removeLastObject;
- (void)removeObject:(ObjectType)o;
- (void)addObjectsFromArray:(NSArray*)a;
- (void)setObject:(ObjectType)o atIndexedSubscript:(NSUInteger)i;
- (void)exchangeObjectAtIndex:(NSUInteger)i withObjectAtIndex:(NSUInteger)j;
@end
@interface NSDictionary<__covariant KeyType,__covariant ObjectType>:NSObject<NSFastEnumeration>
+ (instancetype)dictionaryWithObjects:(const id[])objects forKeys:(const id<NSCopying>[])keys count:(NSUInteger)n;
@property(readonly) NSUInteger count;
@property(readonly) NSArray *allKeys,*allValues;
- (ObjectType)objectForKeyedSubscript:(KeyType)k;
@end
@interface NSMutableDictionary<KeyType,ObjectType>:NSDictionary<KeyType,ObjectType>
- (void)setObject:(ObjectType)o forKeyedSubscript:(KeyType)k;
- (void)removeObjectForKey:(KeyType)k;
- (void)addEntriesFromDictionary:(NSDictionary*)d;
@end
@interface NSSet:NSObject<NSFastEnumeration>
@property(readonly) NSUInteger count;
+ (instancetype)setWithArray:(NSArray*)arr;
- (BOOL)containsObject:(id)o;
- (BOOL)intersectsSet:(NSSet*)s;
@end
@interface NSMutableSet:NSSet
- (void)addObject:(id)o;
- (void)removeObject:(id)o;
- (void)removeAllObjects;
@end
@interface NSData:NSObject
@property(readonly) NSUInteger length;
@property(readonly) const void *bytes;
- (NSString*)base64EncodedStringWithOptions:(NSUInteger)o;
- (instancetype)initWithBase64EncodedString:(NSString*)s options:(NSUInteger)o;
+ (instancetype)dataWithContentsOfFile:(NSString*)path;
- (BOOL)writeToFile:(NSString*)p atomically:(BOOL)a;
@end
@interface NSMutableData:NSData
+ (instancetype)dataWithLength:(NSUInteger)n;
@property NSUInteger length;
@property(readonly) void *mutableBytes;
@end
@interface NSBundle:NSObject
+ (NSBundle*)mainBundle;
- (NSString*)pathForResource:(NSString*)name ofType:(NSString*)ext;
@end
@interface NSJSONSerialization:NSObject
+ (id)JSONObjectWithData:(NSData*)d options:(NSUInteger)o error:(NSError**)e;
+ (NSData*)dataWithJSONObject:(id)o options:(NSUInteger)opts error:(NSError**)e;
@end
@interface NSDate:NSObject
+ (NSDate*)date;
- (double)timeIntervalSince1970;
@end
@interface NSUUID:NSObject
+ (NSUUID*)UUID;
@property(readonly) NSString *UUIDString;
@end
@interface NSOperationQueue:NSObject
+ (instancetype)mainQueue;
- (void)addOperationWithBlock:(void(^)(void))block;
@end
extern NSString * const NSRunLoopCommonModes;
@interface NSRunLoop:NSObject
+ (NSRunLoop*)mainRunLoop;
@end
@interface CADisplayLink:NSObject
+ (instancetype)displayLinkWithTarget:(id)target selector:(SEL)sel;
- (void)addToRunLoop:(NSRunLoop*)loop forMode:(NSString*)mode;
@property CAFrameRateRange preferredFrameRateRange;
@property(readonly) double targetTimestamp,timestamp;
- (void)invalidate;
@end
@interface NSTimer:NSObject
+ (NSTimer*)scheduledTimerWithTimeInterval:(double)ti target:(id)t selector:(SEL)s userInfo:(id)o repeats:(BOOL)b;
@end
@interface NSIndexPath:NSObject
+ (instancetype)indexPathForRow:(NSInteger)r inSection:(NSInteger)s;
@property(readonly) NSInteger row;
@end
@interface NSURL:NSObject
+ (instancetype)URLWithString:(NSString*)s;
@property(readonly) NSString *scheme,*host,*path,*absoluteString,*query,*lastPathComponent;
@end
@interface NSURLRequest:NSObject
+ (instancetype)requestWithURL:(NSURL*)url;
@end
@interface NSMutableURLRequest:NSURLRequest
+ (instancetype)requestWithURL:(NSURL*)url;
@property(copy) NSString *HTTPMethod;
@property(copy) NSData *HTTPBody;
@property NSTimeInterval timeoutInterval;
@property NSUInteger cachePolicy;
- (void)setValue:(NSString*)value forHTTPHeaderField:(NSString*)field;
@end
@interface NSError:NSObject
@property(readonly) NSInteger code;
@end
extern NSArray *NSSearchPathForDirectoriesInDomains(NSUInteger,NSUInteger,BOOL);
extern NSString* NSStringFromClass(Class);
extern int UIApplicationMain(int,char**,NSString*,NSString*);
extern unsigned int arc4random_uniform(unsigned int);
@interface UIColor:NSObject
+ (UIColor*)colorWithRed:(double)r green:(double)g blue:(double)b alpha:(double)a;
+ (UIColor*)clearColor;
- (UIColor*)colorWithAlphaComponent:(CGFloat)a;
@property(readonly) void *CGColor;
@end
@interface UIFont:NSObject
+ (UIFont*)systemFontOfSize:(double)s weight:(double)w;
+ (UIFont*)fontWithName:(NSString*)n size:(double)s;
@end
typedef struct CGContext *CGContextRef;
typedef struct CGImage *CGImageRef;
typedef struct CGColorSpace *CGColorSpaceRef;
#define kCGImageAlphaPremultipliedLast 1u
extern CGColorSpaceRef CGColorSpaceCreateDeviceRGB(void);
extern void CGColorSpaceRelease(CGColorSpaceRef);
extern CGContextRef CGBitmapContextCreate(void*,NSUInteger,NSUInteger,NSUInteger,NSUInteger,CGColorSpaceRef,unsigned int);
extern void *CGBitmapContextGetData(CGContextRef);
extern CGImageRef CGBitmapContextCreateImage(CGContextRef);
extern void CGImageRelease(CGImageRef);
extern void CGContextClearRect(CGContextRef,CGRect);
extern void CGContextTranslateCTM(CGContextRef,CGFloat,CGFloat);
extern void CGContextScaleCTM(CGContextRef,CGFloat,CGFloat);
extern void CGContextFlush(CGContextRef);
extern void CGContextRelease(CGContextRef);
@interface UIImage:NSObject
+ (instancetype)imageWithCGImage:(CGImageRef)image;
+ (instancetype)systemImageNamed:(NSString*)name;
+ (instancetype)imageNamed:(NSString*)name;
@end
@interface CALayer:NSObject
- (void)renderInContext:(CGContextRef)c;
- (void)displayIfNeeded;
@property double cornerRadius,borderWidth,shadowRadius;
@property void *borderColor,*shadowColor;
@property float shadowOpacity;
@property CGSize shadowOffset;
@end
@interface ASWebAuthenticationSession:NSObject
- (instancetype)initWithURL:(NSURL*)url callbackURLScheme:(NSString*)scheme completionHandler:(void(^)(NSURL*,NSError*))cb;
@property(weak) id<ASWebAuthenticationPresentationContextProviding> presentationContextProvider;
@property BOOL prefersEphemeralWebBrowserSession;
- (BOOL)start;
- (void)cancel;
@end
@interface UIView:NSObject
+ (void)performWithoutAnimation:(void(^)(void))actions;
@property CGAffineTransform transform;
- (void)addInteraction:(id)interaction;
+ (void)animateWithDuration:(double)t delay:(double)delay usingSpringWithDamping:(double)damping initialSpringVelocity:(double)velocity options:(NSUInteger)opts animations:(void(^)(void))anim completion:(void(^)(BOOL))done;
@property(readonly) UIWindow *window;
+ (void)animateWithDuration:(double)t delay:(double)delay options:(NSUInteger)opts animations:(void(^)(void))anim completion:(void(^)(BOOL))done;
+ (void)transitionWithView:(UIView*)v duration:(double)t options:(NSUInteger)opts animations:(void(^)(void))anim completion:(void(^)(BOOL))done;
- (void)layoutIfNeeded;
- (void)addGestureRecognizer:(UIGestureRecognizer*)r;
@property unsigned long long accessibilityTraits;
- (instancetype)initWithFrame:(CGRect)f;
@property CGRect frame,bounds;
@property(readonly) UIEdgeInsets safeAreaInsets;
@property(strong) UIColor *backgroundColor,*tintColor;
// Match UIKit's Objective-C selectors, including in builds without SDK headers.
@property(getter=isHidden) BOOL hidden;
@property(getter=isUserInteractionEnabled) BOOL userInteractionEnabled;
@property BOOL clipsToBounds;
@property(getter=isOpaque) BOOL opaque;
@property CGFloat alpha;
@property NSInteger tag;
@property(copy) NSString *accessibilityLabel;
@property BOOL accessibilityElementsHidden;
@property(readonly) CALayer *layer;
@property(readonly) NSArray<UIView*> *subviews;
@property(readonly) UIView *superview;
- (void)addSubview:(UIView*)v;
- (void)removeFromSuperview;
- (void)bringSubviewToFront:(UIView*)v;
- (CGSize)sizeThatFits:(CGSize)s;
- (BOOL)endEditing:(BOOL)force;
- (BOOL)becomeFirstResponder;
- (BOOL)resignFirstResponder;
- (UIView*)viewWithTag:(NSInteger)t;
@end
@interface UIMenu:NSObject
+ (instancetype)menuWithTitle:(NSString*)title image:(UIImage*)image identifier:(NSString*)ident options:(NSUInteger)opts children:(NSArray*)children;
+ (instancetype)menuWithTitle:(NSString*)title children:(NSArray*)children;
@end
@interface UIAction:NSObject
+ (instancetype)actionWithTitle:(NSString*)title image:(UIImage*)image identifier:(NSString*)ident handler:(void(^)(UIAction*))handler;
@property NSInteger state;
+ (instancetype)actionWithHandler:(void(^)(UIAction*))handler;
@property(readonly) id sender;
@end
@interface UIControl:UIView
- (void)sendActionsForControlEvents:(NSUInteger)events;
- (void)addAction:(UIAction*)action forControlEvents:(NSUInteger)event;
- (void)setHighlighted:(BOOL)value;
@property(getter=isEnabled) BOOL enabled;
- (void)addTarget:(id)t action:(SEL)a forControlEvents:(NSUInteger)e;
@end
@interface UISwitch:UIControl
@property(getter=isOn) BOOL on;
@property(strong) UIColor *onTintColor;
@end
@interface UIStepper:UIControl
@property double value, minimumValue, maximumValue, stepValue;
@end
@interface UISegmentedControl:UIControl
- (instancetype)initWithItems:(NSArray*)items;
@property NSInteger selectedSegmentIndex;
- (void)setTitle:(NSString*)title forSegmentAtIndex:(NSUInteger)segment;
@property(strong) UIColor *selectedSegmentTintColor;
- (void)setWidth:(CGFloat)width forSegmentAtIndex:(NSUInteger)i;
@end
@interface UIImageView:UIView
@property(strong) UIImage *image;
- (instancetype)initWithImage:(UIImage*)image;
@property NSInteger contentMode;
@end
@interface UISelectionFeedbackGenerator:NSObject
- (void)selectionChanged;
@end
@interface UILabel:UIView
@property(copy) NSString *text;
@property(strong) UIColor *textColor;
@property(strong) UIFont *font;
@property NSInteger numberOfLines,textAlignment,lineBreakMode;
@property BOOL adjustsFontSizeToFitWidth;
@property double minimumScaleFactor;
@end
@interface UIButton:UIControl
@property(strong) UIMenu *menu;
@property BOOL showsMenuAsPrimaryAction;
@property(readonly) UILabel *titleLabel;
@property UIEdgeInsets contentEdgeInsets;
- (void)setTitle:(NSString*)title forState:(NSUInteger)state;
- (void)setTitleColor:(UIColor*)color forState:(NSUInteger)state;
- (void)setImage:(UIImage*)image forState:(NSUInteger)state;
@end
@interface UITextField:UIControl
@property(copy) NSString *text,*placeholder;
@property(strong) UIFont *font;
@property(strong) UIColor *textColor;
@property NSInteger borderStyle,autocorrectionType,autocapitalizationType,keyboardType,returnKeyType,clearButtonMode;
@property(weak) id<UITextFieldDelegate> delegate;
@end
@interface UIScrollView:UIView
@property(weak) id<UIScrollViewDelegate> delegate;
@property(getter=isPagingEnabled) BOOL pagingEnabled;
@property(getter=isScrollEnabled) BOOL scrollEnabled;
@property(getter=isDirectionalLockEnabled) BOOL directionalLockEnabled;
@property(getter=isDragging,readonly) BOOL dragging;
@property(getter=isDecelerating,readonly) BOOL decelerating;
@property BOOL bounces,delaysContentTouches;
@property UIEdgeInsets contentInset,verticalScrollIndicatorInsets;
@property CGSize contentSize;
@property CGPoint contentOffset;
@property NSInteger contentInsetAdjustmentBehavior,keyboardDismissMode;
@property BOOL showsVerticalScrollIndicator,showsHorizontalScrollIndicator,scrollsToTop;
- (void)setContentOffset:(CGPoint)p animated:(BOOL)a;
@end
@interface UITableView:UIScrollView
- (instancetype)initWithFrame:(CGRect)f style:(NSInteger)s;
@property(weak) id<UITableViewDataSource> dataSource;
@property(weak) id<UITableViewDelegate> delegate;
@property NSInteger separatorStyle;
@property double estimatedRowHeight;
- (void)reloadData;
@property(readonly) NSArray<UITableViewCell*> *visibleCells;
- (void)reloadRowsAtIndexPaths:(NSArray*)paths withRowAnimation:(NSInteger)animation;
- (void)insertRowsAtIndexPaths:(NSArray*)paths withRowAnimation:(NSInteger)animation;
- (void)deleteRowsAtIndexPaths:(NSArray*)paths withRowAnimation:(NSInteger)animation;
- (UITableViewCell*)cellForRowAtIndexPath:(NSIndexPath*)p;
- (UITableViewCell*)dequeueReusableCellWithIdentifier:(NSString*)i;
- (CGRect)rectForRowAtIndexPath:(NSIndexPath*)index;
- (void)scrollToRowAtIndexPath:(NSIndexPath*)p atScrollPosition:(NSInteger)s animated:(BOOL)a;
@property(readonly) NSArray<NSIndexPath*> *indexPathsForVisibleRows;
@end
@interface UITableViewCell:UIView
- (instancetype)initWithStyle:(NSInteger)style reuseIdentifier:(NSString*)i;
@property(readonly) UIView *contentView;
@property NSInteger selectionStyle;
@end
@interface UIGestureRecognizer:NSObject
- (instancetype)initWithTarget:(id)t action:(SEL)selector;
- (CGPoint)locationInView:(UIView*)view;
@property(readonly) NSInteger state;
@property(readonly) UIView *view;
@property(weak) id<UIGestureRecognizerDelegate> delegate;
@property(getter=isEnabled) BOOL enabled;
@end
@interface UIPanGestureRecognizer:UIGestureRecognizer
@property NSUInteger maximumNumberOfTouches;
- (CGPoint)velocityInView:(UIView*)v;
@end
@interface UIDevice:NSObject
+ (instancetype)currentDevice;
@property(readonly) NSInteger userInterfaceIdiom;
@end
#define UIUserInterfaceIdiomPad 1
@interface UIKey:NSObject
@property(readonly) NSInteger keyCode;
@property(readonly) NSUInteger modifierFlags;
@end
@interface UIPress:NSObject
@property(readonly) UIKey *key;
@end
@class UIPressesEvent;
@interface UIViewController:NSObject
@property(readonly) UIViewController *presentedViewController;
- (BOOL)becomeFirstResponder;
- (BOOL)resignFirstResponder;
- (BOOL)isFirstResponder;
- (void)pressesBegan:(NSSet*)set withEvent:(UIPressesEvent*)event;
- (void)addChildViewController:(UIViewController*)vc;
- (void)didMoveToParentViewController:(UIViewController*)vc;
@property(readonly) id<UIViewControllerTransitionCoordinator> transitionCoordinator;
@property(strong) UIView *view;
- (void)viewDidLoad;
- (void)viewDidLayoutSubviews;
- (void)presentViewController:(UIViewController*)vc animated:(BOOL)a completion:(void(^)(void))block;
@end
@interface UTType:NSObject
+ (instancetype)typeWithIdentifier:(NSString*)identifier;
@end
@interface UIDocumentPickerViewController:UIViewController
- (instancetype)initForOpeningContentTypes:(NSArray*)types asCopy:(BOOL)copy;
@property(weak) id<UIDocumentPickerDelegate> delegate;
@end
@interface UINavigationController:UIViewController
- (instancetype)initWithRootViewController:(UIViewController*)vc;
@property(weak) id<UINavigationControllerDelegate> delegate;
@property(readonly) UIGestureRecognizer *interactivePopGestureRecognizer;
@property(readonly) UIViewController *topViewController;
@property(readonly) NSArray<UIViewController*> *viewControllers;
- (void)setNavigationBarHidden:(BOOL)hidden animated:(BOOL)animated;
- (void)pushViewController:(UIViewController*)vc animated:(BOOL)animated;
- (UIViewController*)popViewControllerAnimated:(BOOL)animated;
- (NSArray*)popToRootViewControllerAnimated:(BOOL)animated;
@end
@interface UIWindow:UIView
@property(strong) UIViewController *rootViewController;
- (void)makeKeyAndVisible;
@end
@interface UIScreen:NSObject
@property(readonly) NSInteger maximumFramesPerSecond;
+ (UIScreen*)mainScreen;
@property(readonly) CGRect bounds;
@end
@interface UIApplication:NSObject
@property(readonly) NSInteger applicationState;
@end
@interface UIVisualEffect:NSObject @end
@interface UIBlurEffect:UIVisualEffect
+ (instancetype)effectWithStyle:(NSInteger)style;
@end
@interface UIVisualEffectView:UIView
@property(readonly) UIView *contentView;
- (instancetype)initWithEffect:(UIVisualEffect*)effect;
@end
@interface UIAlertAction:NSObject
+ (instancetype)actionWithTitle:(NSString*)t style:(NSInteger)s handler:(void(^)(UIAlertAction*))handler;
@end
@interface UIAlertController:UIViewController
+ (instancetype)alertControllerWithTitle:(NSString*)t message:(NSString*)m preferredStyle:(NSInteger)s;
- (void)addAction:(UIAlertAction*)action;
@end
@interface UIPasteboard:NSObject
+ (instancetype)generalPasteboard;
@property(copy) NSString *string;
@end
@interface AVSpeechSynthesisVoice:NSObject
+ (instancetype)voiceWithLanguage:(NSString*)s;
@end
@interface AVSpeechUtterance:NSObject
+ (instancetype)speechUtteranceWithString:(NSString*)s;
@property(strong) AVSpeechSynthesisVoice *voice;
@property float rate;
@end
@interface AVSpeechSynthesizer:NSObject
- (void)speakUtterance:(AVSpeechUtterance*)u;
- (BOOL)stopSpeakingAtBoundary:(NSInteger)b;
@end
@interface WKWebViewConfiguration:NSObject @end
@interface WKContentWorld:NSObject
+ (WKContentWorld*)defaultClientWorld;
@end
@interface WKWebView:UIView
- (instancetype)initWithFrame:(CGRect)frame configuration:(WKWebViewConfiguration*)config;
@property(weak) id<WKNavigationDelegate> navigationDelegate;
@property(readonly) NSURL *URL;
- (WKNavigation*)loadRequest:(NSURLRequest*)r;
- (void)evaluateJavaScript:(NSString*)script completionHandler:(void(^)(id,NSError*))completion;
- (void)stopLoading;
@property(readonly) UIScrollView *scrollView;
@end
#endif
