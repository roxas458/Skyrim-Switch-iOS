# Skyrim-Switch-iOS

Experimental compatibility-layer project targeting the Nintendo Switch edition of Skyrim on iOS. Independent of the PC-edition project.

## 0.1.0 — Project Foundation

This version builds a small native iOS diagnostic shell and portable C++ runtime foundation. It does **not** load or execute Skyrim, implement Horizon OS or NVN, or translate game code. No game binaries, assets, firmware or keys are included. Use only legally obtained game data where permitted.

## Build
Host tests:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

iOS (macOS with Xcode):
```sh
cmake -S . -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO
cmake --build build-ios --config Release
```
The resulting unsigned app is not directly installable. Device signing and testing are separate steps. The first target device is iPhone 13.

## Next milestone
0.2.0 — Switch Game Data Integration: validate a user-supplied, lawfully accessible extracted data directory and build a local manifest. No DRM circumvention or game asset redistribution.
