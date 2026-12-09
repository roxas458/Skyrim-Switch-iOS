#pragma once
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>
// Returns the actual GPU readback image only after the pixel checks pass.
UIImage * _Nullable RunMetalFixture(NSString * _Nullable * _Nonnull diagnostic);
