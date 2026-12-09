#import <UIKit/UIKit.h>
#include "port/runtime.hpp"
#include "port/game_data.hpp"
#include "port/native_fixture.hpp"
#include "port/horizon.hpp"
#include "port/graphics.hpp"
#import "metal_backend.hpp"

@interface PortDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation PortDelegate {
    port::Runtime _runtime;
    UILabel *_dataStatus;
    UIButton *_scanButton;
    UILabel *_fixtureStatus;
    UILabel *_horizonStatus;
    UILabel *_graphicsStatus;
    UILabel *_metalStatus;
    UIImageView *_metalPreview;
    UIButton *_metalButton;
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
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[title, status, _fixtureStatus, fixtureButton, _horizonStatus, horizonButton, _graphicsStatus, graphicsButton, _metalStatus, _metalPreview, _metalButton, _dataStatus, _scanButton]];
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
