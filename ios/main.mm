#import <UIKit/UIKit.h>
#include "port/runtime.hpp"
#include "port/game_data.hpp"

@interface PortDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) UIWindow *window;
@end
@implementation PortDelegate {
    port::Runtime _runtime;
    UILabel *_dataStatus;
    UIButton *_scanButton;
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
    UIStackView *stack = [[UIStackView alloc] initWithArrangedSubviews:@[title, status, _dataStatus, _scanButton]];
    stack.axis = UILayoutConstraintAxisVertical;
    stack.spacing = 20;
    stack.translatesAutoresizingMaskIntoConstraints = NO;
    [controller.view addSubview:stack];
    UILayoutGuide *safe = controller.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [stack.centerXAnchor constraintEqualToAnchor:safe.centerXAnchor],
        [stack.centerYAnchor constraintEqualToAnchor:safe.centerYAnchor],
        [stack.leadingAnchor constraintGreaterThanOrEqualToAnchor:safe.leadingAnchor constant:20],
        [stack.trailingAnchor constraintLessThanOrEqualToAnchor:safe.trailingAnchor constant:-20]
    ]];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
    [self scanData];
    return YES;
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
