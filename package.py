"""Build iOS arm64 with Apple frameworks on macOS or public ABI declarations on Linux."""
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from PIL import Image
import os,sys,zipfile,plistlib,shutil
base=Path(__file__).resolve().parent
os.chdir(base)
name='Vocab'
z=os.environ.get('ZIG','zig')
ld=os.environ.get('LD64','ld64.lld')
libs={
'System':('/usr/lib/libSystem.B.dylib','dyld_stub_binder ___stack_chk_guard ___stack_chk_fail _arc4random_uniform _memcpy _memmove _memset _bzero __Block_object_assign __Block_object_dispose __NSConcreteGlobalBlock __NSConcreteStackBlock _fmax _fmin _ceil _exp'),
'objc':('/usr/lib/libobjc.A.dylib','__objc_empty_cache _objc_alloc _objc_alloc_init _objc_autoreleasePoolPop _objc_autoreleasePoolPush _objc_autoreleaseReturnValue _objc_enumerationMutation _objc_msgSend _objc_msgSendSuper2 _objc_release _objc_retain _objc_retainAutoreleaseReturnValue _objc_retainAutoreleasedReturnValue _objc_retainBlock _objc_setProperty_nonatomic_copy _objc_storeStrong _objc_unsafeClaimAutoreleasedReturnValue _objc_retainAutorelease _objc_opt_class'),
'Security':(None,'_SecItemAdd _SecItemUpdate _SecItemCopyMatching _SecItemDelete _kSecClass _kSecClassGenericPassword _kSecAttrService _kSecAttrAccount _kSecAttrAccessible _kSecAttrAccessibleWhenUnlockedThisDeviceOnly _kSecValueData _kSecReturnData'),
'CoreGraphics':(None,'_CGColorSpaceCreateDeviceRGB _CGColorSpaceRelease _CGBitmapContextCreate _CGBitmapContextGetData _CGBitmapContextCreateImage _CGImageRelease _CGContextClearRect _CGContextTranslateCTM _CGContextScaleCTM _CGContextFlush _CGContextRelease'),
'CoreFoundation':(None,'___CFConstantStringClassReference'),
'QuartzCore':(None,''),
'Foundation':(None,'_NSRunLoopCommonModes _NSClassFromString _NSSearchPathForDirectoriesInDomains _NSStringFromClass _OBJC_METACLASS_$_NSObject'),
'UIKit':(None,'_UIApplicationMain _UIAccessibilityTraitSelected _UIAccessibilityTraitButton _UIAccessibilityIsReduceMotionEnabled _UIAccessibilityIsReduceTransparencyEnabled _OBJC_METACLASS_$_UIButton _OBJC_METACLASS_$_UIView _OBJC_METACLASS_$_UIViewController'),
'AVFoundation':(None,''),
'WebKit':(None,''),
'UniformTypeIdentifiers':(None,''),
'AuthenticationServices':(None,''),
'z':('/usr/lib/libz.1.dylib','_compress2 _uncompress _compressBound')
}
classes={'Security':'','CoreGraphics':'','QuartzCore':'CADisplayLink','UniformTypeIdentifiers':'UTType','UIKit':'UIDevice UIDocumentPickerViewController UIMenu UIPanGestureRecognizer UINavigationController UISelectionFeedbackGenerator UIAction UISwitch UIStepper UISegmentedControl UIImageView UIAlertAction UIAlertController UIBlurEffect UIButton UIColor UIFont UIImage UILabel UIPasteboard UIScreen UIScrollView UITableView UITableViewCell UITextField UIView UIViewController UIVisualEffectView UIWindow',
'AuthenticationServices':'ASWebAuthenticationSession',
'Foundation':'NSURLSession NSURLSessionConfiguration NSRunLoop NSMutableData NSOperationQueue NSArray NSBundle NSCharacterSet NSData NSDate NSDictionary NSIndexPath NSJSONSerialization NSMutableArray NSMutableDictionary NSMutableSet NSNumber NSObject NSSet NSString NSTimer NSURL NSURLRequest NSMutableURLRequest NSUUID',
'WebKit':'WKWebView WKWebViewConfiguration',
'AVFoundation':'AVSpeechSynthesisVoice AVSpeechSynthesizer AVSpeechUtterance'}
def build(out,tmp):
    if sys.platform=='darwin':
        run(['xcrun','--sdk','iphoneos','clang','-arch','arm64','-miphoneos-version-min=16.0','-DUSE_SDK','-fobjc-arc','-fblocks','-O2','main.m','-lz']+[v for f in classes for v in ['-framework',f]]+['-Wl,-headerpad,0x1000','-Wl,-adhoc_codesign','-o',out],check=True)
        return
    for lib,(link,syms) in libs.items():
        link=link or f'/System/Library/Frameworks/{lib}.framework/{lib}'
        symbols=syms.split()+['_OBJC_CLASS_$_'+s for s in classes.get(lib,'').split()]
        (tmp/f'lib{lib}.tbd').write_text(f"""--- !tapi-tbd
tbd-version: 4
targets: [ arm64-ios ]
install-name: '{link}'
current-version: 1.0.0
exports:
  - targets: [ arm64-ios ]
    symbols: [ {', '.join(symbols)} ]
...
""")
    run([z,'cc','-target','aarch64-ios.16.0','-O2','-g0','-fobjc-arc','-fblocks','-Werror=objc-method-access','-fno-stack-protector','-c','main.m','-o',tmp/'main.o'],check=True)
    run([ld,'-arch','arm64','-platform_version','ios','16.0','16.0','-adhoc_codesign','-headerpad','0x1000','-L'+str(tmp),tmp/'main.o']+['-l'+k for k in libs]+['-o',out],check=True)
if __name__=='__main__':
    run([sys.executable,'prepare.py'],check=True)
    with TemporaryDirectory() as t:
        tmp=Path(t)
        app=tmp/'Payload'/'Vocab.app'
        app.mkdir(parents=True)
        build(app/name,tmp)
        (app/name).chmod(0o755)
        shutil.copyfile('catalog.json',app/'catalog.json')
        if os.getenv('VOCAB_QUIZLET_ZIP'):
            import json
            from migration import compile_library
            packed=compile_library(os.environ['VOCAB_QUIZLET_ZIP'],json.loads(Path('catalog.json').read_bytes()))
            (app/'QuizletCards.json').write_bytes(packed)
        # Old recovery data stays separate from per-card stars.
        if os.getenv('VOCAB_RESTORE'):
            import json
            indexes=json.loads(Path(os.environ['VOCAB_RESTORE']).read_text())
            words=list(json.loads(Path('catalog.json').read_text())['words'])
            assert len(indexes)==len(set(indexes)) and all(type(i)==int and 0<=i<len(words) for i in indexes)
            (app/'restore.json').write_text(json.dumps(indexes))
        for filename in ('PretendardVariable.ttf','Pretendard-Bold.otf','Pretendard-LICENSE.txt'):
            shutil.copyfile(base/'Assets'/filename,app/filename)
        icon=Image.open('Assets/Icon.png').convert('RGB')
        for key,sz in [('Icon',180),('AppIcon60x60@2x',120),('AppIcon60x60@3x',180),('AppIcon76x76@2x~ipad',152),('AppIcon83.5x83.5@2x~ipad',167)]:
            icon.resize((sz,sz),Image.Resampling.LANCZOS).save(app/(key+'.png'))
        info=dict(CFBundleIdentifier='app.vocab.transfer.native',CFBundleDisplayName='Vocab',CFBundleExecutable=name,CFBundleName=name,CFBundlePackageType='APPL',CFBundleDevelopmentRegion='ko',CFBundleVersion='20',CFBundleShortVersionString='1.5.0',CFBundleInfoDictionaryVersion='6.0',CFBundleSupportedPlatforms=['iPhoneOS'],MinimumOSVersion='16.0',UIDeviceFamily=[1,2],UIRequiredDeviceCapabilities=['arm64'],LSRequiresIPhoneOS=True,UILaunchScreen={},UIUserInterfaceStyle='Dark',UIStatusBarStyle='UIStatusBarStyleLightContent',UIAppFonts=['PretendardVariable.ttf','Pretendard-Bold.otf'],CADisableMinimumFrameDurationOnPhone=True,UISupportedInterfaceOrientations=['UIInterfaceOrientationPortrait'],CFBundleIconFiles=['Icon.png','AppIcon60x60'],CFBundleIcons={'CFBundlePrimaryIcon':{'CFBundleIconFiles':['Icon','AppIcon60x60']}})
        info['CFBundleIcons~ipad']={'CFBundlePrimaryIcon':{'CFBundleIconFiles':['Icon','AppIcon76x76','AppIcon83.5x83.5']}}
        info['UISupportedInterfaceOrientations~ipad']=['UIInterfaceOrientation'+x for x in ['Portrait','LandscapeLeft','LandscapeRight','PortraitUpsideDown']]
        (app/'Info.plist').write_bytes(plistlib.dumps(info))
        (base/'dist').mkdir(exist_ok=True)
        with zipfile.ZipFile(base/'dist'/'Vocab-LC-1.5.0.ipa','w',zipfile.ZIP_DEFLATED) as f:
            for x in sorted(app.iterdir()):f.write(x,x.relative_to(tmp))
