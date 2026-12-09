#import <UIKit/UIKit.h>
#include "port/runtime.hpp"
#include "port/game_data.hpp"
#include "port/native_fixture.hpp"
#include "port/horizon.hpp"
#include "port/graphics.hpp"
#import "metal_backend.hpp"
#import <AVFoundation/AVFoundation.h>
#import <AVKit/AVKit.h>
#import <CoreVideo/CoreVideo.h>
#import <CoreMedia/CoreMedia.h>
#include "port/audio.hpp"
#import "input_screen.hpp"
#include "port/integration.hpp"
#include "port/boot.hpp"
#include "port/audit.hpp"
#include "port/startup_execution.hpp"

@interface PortDelegate : UIResponder <UIApplicationDelegate, AVAudioPlayerDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation PortDelegate {
    port::Runtime _runtime;
    UILabel *_dataStatus;
    UILabel *_engineStatus;
    UIButton *_engineButton;
    UILabel *_bootStatus;
    UIButton *_bootButton;
    UILabel *_rtldStatus;
    UIButton *_rtldButton;
    UIButton *_scanButton;
    UILabel *_fixtureStatus;
    UILabel *_horizonStatus;
    UILabel *_graphicsStatus;
    UILabel *_metalStatus;
    UIImageView *_metalPreview;
    UIButton *_metalButton;
    UILabel *_audioStatus;
    UILabel *_mediaStatus;
    UIButton *_mediaButton;
    UISlider *_volume;
    AVAudioPlayer *_audioPlayer;
}
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options {
    (void)application; (void)options;
    _runtime.initialize();
    self.window = [[UIWindow alloc] initWithFrame:UIScreen.mainScreen.bounds];
    UIViewController *controller = [UIViewController new];
    controller.view.backgroundColor = UIColor.systemBackgroundColor;
    UILabel *title = [UILabel new];
    title.text = @"Skyrim Switch iOS";
    title.font = [UIFont boldSystemFontOfSize:28];
    title.textAlignment = NSTextAlignmentCenter;
    title.numberOfLines = 0;
    UILabel *status = [UILabel new];
    status.text = [NSString stringWithUTF8String:port::diagnostics(_runtime).c_str()];
    status.font = [UIFont monospacedSystemFontOfSize:14 weight:UIFontWeightRegular];
    status.numberOfLines = 0;
    status.textAlignment = NSTextAlignmentCenter;
    status.textColor = UIColor.secondaryLabelColor;
    _dataStatus = [UILabel new];
    _dataStatus.numberOfLines = 0;
    _dataStatus.textAlignment = NSTextAlignmentCenter;
    _dataStatus.text = @"Place extracted resources in Files → Skyrim Switch iOS → GameData.";
    _scanButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [_scanButton setTitle:@"Scan GameData" forState:UIControlStateNormal];
    [_scanButton addTarget:self action:@selector(scanData) forControlEvents:UIControlEventTouchUpInside];
    _fixtureStatus = [UILabel new];
    _fixtureStatus.numberOfLines = 0;
    _fixtureStatus.textAlignment = NSTextAlignmentCenter;
    _fixtureStatus.font = [UIFont monospacedSystemFontOfSize:14 weight:UIFontWeightRegular];
    UIButton *fixtureButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [fixtureButton setTitle:@"Run ARM64 self-test" forState:UIControlStateNormal];
    [fixtureButton addTarget:self action:@selector(runFixture) forControlEvents:UIControlEventTouchUpInside];
    _horizonStatus = [UILabel new];
    _horizonStatus.numberOfLines = 0;
    _horizonStatus.textAlignment = NSTextAlignmentCenter;
    UIButton *horizonButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [horizonButton setTitle:@"Run Horizon model test" forState:UIControlStateNormal];
    [horizonButton addTarget:self action:@selector(runHorizon) forControlEvents:UIControlEventTouchUpInside];
    _graphicsStatus = [UILabel new];
    _graphicsStatus.numberOfLines = 0;
    _graphicsStatus.textAlignment = NSTextAlignmentCenter;
    UIButton *graphicsButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [graphicsButton setTitle:@"Run graphics model test" forState:UIControlStateNormal];
    [graphicsButton addTarget:self action:@selector(runGraphics) forControlEvents:UIControlEventTouchUpInside];
    _metalStatus = [UILabel new];
    _metalStatus.numberOfLines = 0;
    _metalStatus.textAlignment = NSTextAlignmentCenter;
    _metalPreview = [UIImageView new];
    _metalPreview.contentMode = UIViewContentModeScaleAspectFit;
    [_metalPreview.heightAnchor constraintEqualToConstant:160].active = YES;
    _metalButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [_metalButton setTitle:@"Run Metal GPU test" forState:UIControlStateNormal];
    [_metalButton addTarget:self action:@selector(runMetal) forControlEvents:UIControlEventTouchUpInside];
    _audioStatus = [UILabel new];
    _audioStatus.numberOfLines = 0;
    _audioStatus.textAlignment = NSTextAlignmentCenter;
    _audioStatus.text = @"Audio: tap to play a quiet test tone";
    UIButton *audioButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [audioButton setTitle:@"Play audio test" forState:UIControlStateNormal];
    [audioButton addTarget:self action:@selector(playAudio) forControlEvents:UIControlEventTouchUpInside];
    UIButton *stopButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [stopButton setTitle:@"Stop audio" forState:UIControlStateNormal];
    [stopButton addTarget:self action:@selector(stopAudio) forControlEvents:UIControlEventTouchUpInside];
    _volume = [UISlider new];
    _volume.minimumValue = 0; _volume.maximumValue = 1; _volume.value = 0.25;
    _volume.accessibilityLabel = @"Audio test volume";
    [_volume addTarget:self action:@selector(updateVolume) forControlEvents:UIControlEventValueChanged];
    _mediaStatus = [UILabel new];
    _mediaStatus.numberOfLines = 0;
    _mediaStatus.textAlignment = NSTextAlignmentCenter;
    _mediaStatus.text = @"Place a local test.mp4 or test.mov in Files → Skyrim Switch iOS → Media.";
    _mediaButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [_mediaButton setTitle:@"Check and play local video" forState:UIControlStateNormal];
    [_mediaButton addTarget:self action:@selector(playVideo) forControlEvents:UIControlEventTouchUpInside];
    NSURL *mediaDocs = [[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *mediaDir = [mediaDocs URLByAppendingPathComponent:@"Media" isDirectory:YES];
    if(mediaDir) [[NSFileManager defaultManager] createDirectoryAtURL:mediaDir withIntermediateDirectories:YES attributes:nil error:nil];
    UIButton *inputButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [inputButton setTitle:@"Open mobile input test" forState:UIControlStateNormal];
    [inputButton addTarget:self action:@selector(openInput) forControlEvents:UIControlEventTouchUpInside];
    _engineStatus=[UILabel new];_engineStatus.numberOfLines=0;_engineStatus.textAlignment=NSTextAlignmentCenter;
    _engineStatus.text=@"Engine integration: synthetic tests only";
    _engineButton=[UIButton buttonWithType:UIButtonTypeSystem];
    [_engineButton setTitle:@"Run integration test" forState:UIControlStateNormal];
    [_engineButton addTarget:self action:@selector(runIntegration) forControlEvents:UIControlEventTouchUpInside];
    _bootStatus=[UILabel new];_bootStatus.numberOfLines=0;_bootStatus.textAlignment=NSTextAlignmentCenter;
    _bootStatus.text=@"Boot blocked. Place accessible NSO modules in Files → Skyrim Switch iOS → Modules.";
    _bootButton=[UIButton buttonWithType:UIButtonTypeSystem];
    [_bootButton setTitle:@"Audit local modules" forState:UIControlStateNormal];
    [_bootButton addTarget:self action:@selector(inspectBoot) forControlEvents:UIControlEventTouchUpInside];
    NSURL *bootDocs=[[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
    if(bootDocs)[[NSFileManager defaultManager] createDirectoryAtURL:[bootDocs URLByAppendingPathComponent:@"Modules" isDirectory:YES] withIntermediateDirectories:YES attributes:nil error:nil];
    _rtldStatus=[UILabel new];_rtldStatus.numberOfLines=0;_rtldStatus.textAlignment=NSTextAlignmentCenter;
    _rtldStatus.text=@"Synthetic RTLD execution: not tested";
    _rtldButton=[UIButton buttonWithType:UIButtonTypeSystem];
    [_rtldButton setTitle:@"Run synthetic RTLD test" forState:UIControlStateNormal];
    [_rtldButton addTarget:self action:@selector(runRTLD) forControlEvents:UIControlEventTouchUpInside];
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[title, status, _rtldStatus, _rtldButton, _bootStatus, _bootButton, _engineStatus, _engineButton, inputButton, _fixtureStatus, fixtureButton, _horizonStatus, horizonButton, _graphicsStatus, graphicsButton, _metalStatus, _metalPreview, _metalButton, _audioStatus, audioButton, _volume, stopButton, _mediaStatus, _mediaButton, _dataStatus, _scanButton]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 20;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    UIScrollView *scroll = [UIScrollView new];
    scroll.translatesAutoresizingMaskIntoConstraints = NO;
    [controller.view addSubview:scroll];
    [scroll addSubview:stack];
    UILayoutGuide *safe = controller.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [scroll.topAnchor constraintEqualToAnchor:safe.topAnchor],
        [scroll.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor],
        [scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [stack.topAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.topAnchor constant:24],
        [stack.bottomAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.bottomAnchor constant:-24],
        [stack.leadingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.leadingAnchor constant:20],
        [stack.trailingAnchor constraintEqualToAnchor:scroll.contentLayoutGuide.trailingAnchor constant:-20],
        [stack.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-40]
    ]];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
    [self runFixture];
    [self runHorizon];
    [self runGraphics];
    [self runMetal];
    [self scanData];
    return YES;
}
- (void)runRTLD {
    _rtldButton.enabled=NO;
    _rtldStatus.text=@"Running synthetic startup…";
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
        @autoreleasepool {
            NSString *message=@"Synthetic RTLD test failed";BOOL passed=NO;
            try {
                auto result=port::startup_execution::run();
                auto report=port::startup_execution::json(result);
                NSURL *docs=[[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
                NSData *bytes=[NSData dataWithBytes:report.data() length:report.size()];
                BOOL saved=docs&&[bytes writeToURL:[docs URLByAppendingPathComponent:@"rtld-report.json"] atomically:YES];
                passed=result.passed();
                message=[NSString stringWithFormat:@"Synthetic RTLD: %@\nConstructors: %lu · X0=%llu\nNo game boot\n%@",passed?@"PASS":@"FAIL",(unsigned long)result.constructorsReturned,(unsigned long long)result.x0,saved?@"Report saved":@"Report not saved"];
            }catch(...){}
            dispatch_async(dispatch_get_main_queue(), ^{self->_rtldStatus.text=message;self->_rtldStatus.textColor=passed?UIColor.systemGreenColor:UIColor.systemRedColor;self->_rtldButton.enabled=YES;});
        }
    });
}
- (void)inspectBoot {
    _bootButton.enabled=NO;_bootStatus.text=@"Inspecting module metadata…";
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
        @autoreleasepool {
            NSString *message=@"Boot blocked: inspection failed";
            try {
                NSURL *docs=[[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
                NSURL *root=[docs URLByAppendingPathComponent:@"Modules" isDirectory:YES];
                if(root) {
                    auto audit=port::audit::scan(std::filesystem::path(root.fileSystemRepresentation));
                    auto& result=audit.boot;
                    auto json=port::boot::json(result);
                    auto auditJson=port::audit::json(audit);
                    NSData *auditBytes=[NSData dataWithBytes:auditJson.data() length:auditJson.size()];
                    BOOL auditSaved=[auditBytes writeToURL:[docs URLByAppendingPathComponent:@"compatibility-audit.json"] atomically:YES];
                    NSData *bytes=[NSData dataWithBytes:json.data() length:json.size()];
                    BOOL saved=[bytes writeToURL:[docs URLByAppendingPathComponent:@"boot-report.json"] atomically:YES];
                    message=[NSString stringWithFormat:@"Boot blocked — %lu modules\nTEXT words: %llu · Unknown: %llu\nScan: %@\n%@ · %@",(unsigned long)result.modules.size(),(unsigned long long)audit.words,(unsigned long long)audit.unknown,audit.complete?@"complete":@"partial or empty",saved?@"Boot report saved":@"Boot report not saved",auditSaved?@"Audit saved":@"Audit not saved"];
                }
            }catch(...){}
            dispatch_async(dispatch_get_main_queue(), ^{self->_bootStatus.text=message;self->_bootButton.enabled=YES;});
        }
    });
}
- (void)runIntegration {
    _engineButton.enabled=NO;
    _engineStatus.text=@"Running synthetic integration…";
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
        @autoreleasepool {
            NSString *message=@"Integration test failed";BOOL passed=NO;
            try {
                auto result=port::integration::selfTest();
                auto json=port::integration::reportJson(result);
                NSURL *docs=[[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
                NSURL *path=[docs URLByAppendingPathComponent:@"engine-integration-report.json"];
                NSData *data=[NSData dataWithBytes:json.data() length:json.size()];
                BOOL saved=path && [data writeToURL:path atomically:YES];
                passed=result.passed();
                message=[NSString stringWithFormat:@"Synthetic integration: %@\nX3=%llu · SVC=%u\nGame not booted\n%@",passed?@"PASS":@"FAIL",(unsigned long long)result.execution.x3,result.execution.syscalls,saved?@"Report saved":@"Report not saved"];
            }catch(...){}
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_engineStatus.text=message;self->_engineStatus.textColor=passed?UIColor.systemGreenColor:UIColor.systemRedColor;
                self->_engineButton.enabled=YES;
            });
        }
    });
}
- (void)openInput {
    if(!self.window.rootViewController.presentedViewController)
        [self.window.rootViewController presentViewController:MakeInputScreen() animated:YES completion:nil];
}
- (void)updateVolume { _audioPlayer.volume = _volume.value; }
- (void)stopAudio {
    [_audioPlayer stop];
    _audioPlayer = nil;
    _audioStatus.text = @"Audio: stopped";
}
- (void)playAudio {
    [self stopAudio];
    try {
        auto bytes = port::audio::wav(port::audio::testTone());
        NSData *data = [NSData dataWithBytes:bytes.data() length:bytes.size()];
        NSError *error = nil;
        AVAudioSession *session = AVAudioSession.sharedInstance;
        if(![session setCategory:AVAudioSessionCategoryAmbient error:&error] || ![session setActive:YES error:&error]) {
            _audioStatus.text = error.localizedDescription ?: @"Audio session failed"; return;
        }
        _audioPlayer = [[AVAudioPlayer alloc] initWithData:data error:&error];
        _audioPlayer.delegate = self;
        _audioPlayer.volume = _volume.value;
        if(!_audioPlayer || ![_audioPlayer prepareToPlay] || ![_audioPlayer play]) {
            _audioStatus.text = error.localizedDescription ?: @"Audio playback failed"; _audioPlayer=nil; return;
        }
        _audioStatus.text = @"Audio: playing PCM test";
    } catch(...) { _audioStatus.text = @"Audio fixture failed"; }
}
- (void)audioPlayerDidFinishPlaying:(AVAudioPlayer *)player successfully:(BOOL)flag {
    if(player != _audioPlayer) return;
    _audioStatus.text = flag ? @"Audio playback completed" : @"Audio playback failed";
    _audioPlayer=nil;
}
- (void)audioPlayerDecodeErrorDidOccur:(AVAudioPlayer *)player error:(NSError *)error {
    if(player != _audioPlayer) return;
    _audioStatus.text = error.localizedDescription ?: @"Audio decode failed";
    _audioPlayer=nil;
}
- (void)playVideo {
    [self stopAudio];
    _mediaButton.enabled=NO;
    _mediaStatus.text=@"Checking local video…";
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY,0), ^{
        @autoreleasepool {
            NSURL *docs = [[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
            NSURL *dir = [docs URLByAppendingPathComponent:@"Media" isDirectory:YES];
            NSURL *url = [dir URLByAppendingPathComponent:@"test.mp4"];
            NSFileManager *fm=NSFileManager.defaultManager;
            if(![fm fileExistsAtPath:url.path]) url=[dir URLByAppendingPathComponent:@"test.mov"];
            NSString *detail=nil;
            BOOL decoded=NO;
            NSNumber *regular=nil, *link=nil, *size=nil;
            [url getResourceValue:&regular forKey:NSURLIsRegularFileKey error:nil];
            [url getResourceValue:&link forKey:NSURLIsSymbolicLinkKey error:nil];
            [url getResourceValue:&size forKey:NSURLFileSizeKey error:nil];
            if(!regular.boolValue || link.boolValue || size.unsignedLongLongValue==0 || size.unsignedLongLongValue>256ULL*1024*1024) {
                detail=@"Add a regular test.mp4 or test.mov (up to 256 MiB) in Media.";
            } else {
                AVURLAsset *asset=[AVURLAsset URLAssetWithURL:url options:nil];
                AVAssetTrack *track=[asset tracksWithMediaType:AVMediaTypeVideo].firstObject;
                CGSize dimensions=track.naturalSize;
                if(!track || dimensions.width<=0 || dimensions.height<=0 || dimensions.width>4096 || dimensions.height>4096) {
                    detail=@"No supported video track (maximum 4096 pixels per dimension).";
                } else {
                    NSError *error=nil;
                    AVAssetReader *reader=[[AVAssetReader alloc] initWithAsset:asset error:&error];
                    AVAssetReaderTrackOutput *output=[[AVAssetReaderTrackOutput alloc] initWithTrack:track outputSettings:@{(id)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA)}];
                    if(reader && [reader canAddOutput:output]) {
                        [reader addOutput:output];
                        if([reader startReading]) {
                            CMSampleBufferRef sample=[output copyNextSampleBuffer];
                            if(sample) { decoded=CMSampleBufferGetImageBuffer(sample)!=nullptr; CFRelease(sample); }
                            [reader cancelReading];
                        }
                    }
                    detail=decoded?@"First video frame decoded. Opening player.":(reader.error.localizedDescription ?: error.localizedDescription ?: @"Video decode failed");
                }
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_mediaButton.enabled=YES;
                self->_mediaStatus.text=detail;
                if(decoded && UIApplication.sharedApplication.applicationState==UIApplicationStateActive &&
                   !self.window.rootViewController.presentedViewController) {
                    AVPlayerViewController *vc=[AVPlayerViewController new];
                    vc.player=[AVPlayer playerWithURL:url];
                    [self.window.rootViewController presentViewController:vc animated:YES completion:^{[vc.player play];}];
                }
            });
        }
    });
}
- (void)applicationDidEnterBackground:(UIApplication *)application {
    (void)application; [self stopAudio];
}
- (void)runMetal {
    _metalButton.enabled = NO;
    _metalPreview.image = nil;
    _metalStatus.text = @"Running Metal GPU test…";
    _metalStatus.textColor = UIColor.secondaryLabelColor;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        @autoreleasepool {
            NSString *diagnostic = nil;
            UIImage *image = RunMetalFixture(&diagnostic);
            NSURL *docs = [[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
            NSURL *report = [docs URLByAppendingPathComponent:@"metal-report.json"];
            NSDictionary *details = @{@"passed": @(image != nil), @"fixture": @"synthetic_triangle", @"detail": diagnostic ?: @"Unknown", @"game_rendering": @NO};
            NSData *json = [NSJSONSerialization dataWithJSONObject:details options:NSJSONWritingPrettyPrinted error:nil];
            if(report && json)[json writeToURL:report atomically:YES];
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_metalPreview.image = image;
                self->_metalStatus.text = diagnostic;
                self->_metalStatus.textColor = image ? UIColor.systemGreenColor : UIColor.systemRedColor;
                self->_metalButton.enabled = YES;
            });
        }
    });
}
- (void)runGraphics {
    bool passed = false;
    try { passed = port::graphics::selfTest(); } catch (...) {}
    _graphicsStatus.text = passed ? @"Graphics model: PASS (no GPU rendering)" : @"Graphics model: FAIL";
    _graphicsStatus.textColor = passed ? UIColor.systemGreenColor : UIColor.systemRedColor;
}
- (void)runHorizon {
    bool passed = false;
    try { passed = port::horizon::selfTest(); } catch (...) {}
    _horizonStatus.text = passed ? @"Horizon synthetic model: PASS" : @"Horizon synthetic model: FAIL";
    _horizonStatus.textColor = passed ? UIColor.systemGreenColor : UIColor.systemRedColor;
}
- (void)runFixture {
    try {
        auto result = port::runNativeFixture();
        auto json = port::nativeFixtureJson(result);
        NSURL *docs = [[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
        NSURL *output = [docs URLByAppendingPathComponent:@"native-runtime-report.json"];
        NSData *bytes = [NSData dataWithBytes:json.data() length:json.size()];
        BOOL saved = output && [bytes writeToURL:output options:NSDataWritingAtomic error:nil];
        _fixtureStatus.textColor = result.passed() ? UIColor.systemGreenColor : UIColor.systemRedColor;
        _fixtureStatus.text = [NSString stringWithFormat:@"ARM64 synthetic test: %@\nX0=%llu  X1=%llu\n%@",
            result.passed() ? @"PASS" : @"FAIL", (unsigned long long)result.x0, (unsigned long long)result.x1,
            saved ? @"Report saved in Files" : @"Report not saved"];
    } catch (...) {
        _fixtureStatus.text = @"ARM64 self-test failed";
        _fixtureStatus.textColor = UIColor.systemRedColor;
    }
}
- (void)scanData {
    _scanButton.enabled = NO;
    _dataStatus.text = @"Scanning local resources…";
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        @autoreleasepool {
            NSString *message;
            NSURL *docs = [[NSFileManager defaultManager] URLsForDirectory:NSDocumentDirectory inDomains:NSUserDomainMask].firstObject;
            NSURL *root = [docs URLByAppendingPathComponent:@"GameData" isDirectory:YES];
            NSError *error = nil;
            if (!root || ![[NSFileManager defaultManager] createDirectoryAtURL:root withIntermediateDirectories:YES attributes:nil error:&error]) {
                message = @"Could not open GameData directory.";
            } else {
                try {
                    auto manifest = port::scanGameData(std::filesystem::path(root.fileSystemRepresentation));
                    auto json = port::manifestJson(manifest);
                    NSData *bytes = [NSData dataWithBytes:json.data() length:json.size()];
                    NSURL *output = [docs URLByAppendingPathComponent:@"game-data-manifest.json"];
                    BOOL saved = [bytes writeToURL:output options:NSDataWritingAtomic error:&error];
                    message = [NSString stringWithFormat:@"%@\n%lu files · %llu bytes\n%@",
                        manifest.candidate() ? @"Candidate resources found (not game-ready)" : @"Missing or incomplete resources",
                        (unsigned long)manifest.files.size(), (unsigned long long)manifest.totalBytes,
                        saved ? @"Manifest saved in Files" : @"Manifest write failed"];
                } catch (...) { message = @"Resource scan failed."; }
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_dataStatus.text = message;
                self->_scanButton.enabled = YES;
            });
        }
    });
}
@end
int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(PortDelegate.class));
    }
}
