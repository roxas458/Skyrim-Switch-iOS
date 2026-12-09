# Skyrim-Switch-iOS

Experimental compatibility-layer project targeting the Nintendo Switch edition of Skyrim on iOS. Independent of the PC-edition project.

## 0.13.0 — Integrated Guest Process Diagnostics

This version builds a native iOS diagnostic shell, portable C++ runtime foundation, local game resource scanner and an NSO structural parser with analysis-only segment loading. It does **not** load or execute Skyrim or implement full Horizon OS or NVN. It includes synthetic kernel and backend-neutral graphics models. A limited A64-to-C++ translator handles synthetic instruction regions. No game binaries, assets, firmware or keys are included. Use only legally obtained game data where permitted.

## Build
Host tests:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

iOS (macOS with Xcode):
```sh
cmake -S . -B build-host -DCMAKE_BUILD_TYPE=Release
cmake --build build-host --target a64_translate --config Release
mkdir -p generated
./build-host/a64_translate --fixture "$PWD/generated/generated_a64.hpp"
cmake -S . -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO -DPORT_GENERATED_HEADER="$PWD/generated/generated_a64.hpp"
cmake --build build-ios --config Release
```
CI packages the resulting unsigned app as an IPA. It is not directly installable without valid signing. Device signing and testing are separate steps. The first target device is iPhone 13.

## Resource integration
Use already accessible, lawfully obtained extracted resources only. On a signed device, open Files > On My iPhone > Skyrim Switch iOS > GameData, copy your resource directory (including nested RomFS/Data folders if present), then tap Scan GameData. The app scans locally and saves game-data-manifest.json in its Documents folder. No files are uploaded. On a host, after building, run:
```sh
./build/game_data_scan /path/to/extracted/resources > game-data-manifest.json
```
Windows multi-config builds may place the executable in build/Release. Exit code 0 indicates a candidate resource layout, 1 means missing/incomplete data, 2 means invocation or unexpected error. The scanner records relative paths and sizes, skips links and protected container/key/executable formats, and bounds traversal. Candidate detection uses nonempty Skyrim.esm and at least one BSA file, independent of nesting and ASCII filename case. These are preliminary heuristics, not proof of Switch edition, authenticity, archive integrity or compatibility. Actual Switch resource layout still needs validation. No extraction, decryption, content loading or executable launch is implemented.

## NSO module inspection
After a host build, run `./build/nso_inspect /path/to/accessible/module` (Windows: build/Release/nso_inspect.exe for multi-config builds). The tool reads the header and validates segment ranges without executing or extracting any protected content. Extensionless modules are accepted if structurally valid. The C++ API can construct a non-executable byte image from a supplied NSO byte buffer, including raw LZ4 segments and zero-filled BSS. See docs/NSO.md for limitations. The iOS runtime links the library; module inspection UI is not implemented yet.

## A64 static translation prototype
The host tool `a64_translate d2800060 d65f03c0` emits C++ for a small instruction region. It rejects unsupported words and out-of-region direct branches. Host CI compiles and runs a generated synthetic program. No real Skyrim code has been translated; the static translator remains separate from the new synthetic interpreter's memory/SVC bridge; no complete ABI, dynamic linking or JIT. See docs/A64.md.

## Native runtime self-test
The host translator generates C++ during the build. The generated synthetic loop is compiled into both the host test and the iOS app; no code is generated or loaded at runtime. The app runs the test on startup and exposes Run ARM64 self-test. Expected X0=0, X1=42 and PASS. A JSON report is saved as native-runtime-report.json in Documents. A successful CI build does not prove execution on an actual iPhone; obtain the report from a signed test installation before claiming device validation. The synthetic fixture is not Skyrim code.

## Horizon model
The portable C++ model provides a bounded guest heap, per-page read/write permissions, region queries, event handles and a limited SVC-style dispatcher. The iOS app runs a synthetic self-test at startup and on demand. See docs/HORIZON.md. Internal result codes and register conventions are not the real Horizon ABI. No actual game calls have been handled.

## Graphics compatibility foundation
A portable resource manager provides bounded CPU-backed buffers and RGBA8 textures, checked uploads, resource lifetime management, render-pass command recording and validation of triangle draws. The iOS app runs a synthetic graphics model test. No proprietary NVN ABI, GPU command decoding or game shader conversion is implemented. A limited Metal renderer now consumes synthetic commands. See docs/GRAPHICS.md.

## Metal test
On a signed iOS device, Run Metal GPU test creates Metal resources and an original MSL shader, executes the validated synthetic render pass, reads back a 64x64 image, checks red triangle and blue background pixels, and shows the actual readback image. The test saves metal-report.json in Documents. A successful CI compile does not prove GPU execution. See docs/METAL.md.

## Audio and video
Play audio test generates a quiet original 250 ms PCM tone, wraps it as WAV and plays it through AVAudioPlayer. The volume slider and stop button control the test. Host tests validate WAV headers, sample bounds and stereo encoding. For video, put your own accessible test.mp4 or test.mov in Files > On My iPhone > Skyrim Switch iOS > Media. Check and play local video verifies first-frame decode with AVAssetReader and opens AVPlayerViewController. No video is bundled. Supported formats depend on iOS; this is not Bink, Switch audio or game cinematic compatibility. Actual playback needs a device test.

This update also fixes the 0.8.0 iOS compilation failure caused by the Apple SDK Handle name collision.

## Mobile input test
Open mobile input test to use independent touch movement and camera pads, action buttons, adjustable persistent swipe sensitivity, and an extended-profile controller via Apple's GameController framework. The diagnostic display shows normalized movement, synthetic camera angles, held and edge masks and controller name. Host tests validate dead zones, source arbitration, edge tracking and reset behavior. This is not a game control overlay yet; physical multitouch and controller behavior require device testing.

## Integrated runtime diagnostics
Run integration test in the app or run ./build/engine_probe on the host. An original six-instruction NSO fixture is decoded and interpreted through the prototype Horizon heap syscall and guest load/store functions. It verifies X3=42, one SVC and a return. Graphics, PCM and input models are checked independently in the same report. Device Metal/audio/input tests are separate. The static translator does not yet support the new SVC/LDR/STR instructions. The optional CLI argument is a locally accessible NSO file for bounded static inspection only, not execution. See docs/INTEGRATION.md.

## Boot preparation
Run ./build/boot_probe for original synthetic linked modules and startup planning, or ./build/boot_probe /path/to/accessible/modules for local static inspection. On iOS, place legally accessible modules directly in Documents/Modules, then tap Inspect boot modules. The app writes boot-report.json. Reports cover NSO headers, candidate entry branch, MOD0, bounded dynamic metadata, dependency names and RELA counts. Supported RELA entries are applied only to a disposable non-executable analysis buffer using planned synthetic guest bases. SysV DT_HASH bounds the dynamic symbol table; only defined local symbols are resolved. Unresolved imports, unsupported relocation forms and missing dependency name matches are reported. The two-pass planner resolves a restricted subset of undefined global symbols from unambiguous direct dependencies. No executable mapping or game execution. See docs/BOOT.md.

## Startup plan
The report now checks DT_INIT and relocated DT_INIT_ARRAY addresses against module TEXT, detects unsupported preinit arrays, orders constructors dependency-first, and rejects incomplete or unresolved plans. A successful synthetic plan models a zero-filled stack, TLS placeholder and register state, preferring the RTLD entry candidate when present. No constructors or entry points are executed; real Horizon TLS and startup ABI are not implemented.

## Synthetic startup execution
Run ./build/rtld_probe or tap Run synthetic RTLD test in the iOS app. Project-owned main/sdk/rtld fixtures are linked into bounded non-executable byte images; the runner uses the startup plan, checked guest memory and shared A64 decoder to interpret four constructor calls and a test RTLD entry. Expected X0=42, stack value=41. The default fixture now makes two nested calls across rtld/sdk via a relocated DATA slot, with a register-indirect branch; expected 54 instructions, depth two and two module transitions. The default fixture now validates logical immediate masks, extended-register arithmetic, conditional select variants and bit-test branches. The prior integer fixture remains a regression test. The previous addressing fixture remains a regression test. The 53-instruction NZCV scenario remains a regression test. The 40-instruction fixture remains a regression test. The prior 19-instruction fixture remains a regression test. The JSON report records instruction trace, failures and game_booted=false. Imported modules are static-analysis only in the iOS app; the separate host process_probe provides an explicitly invoked bounded interpretation experiment. Real RTLD, TLS, ABI and Creation Engine are not implemented.

## Next milestone
0.14.0 — First original module startup milestone (blocked on actual local module reports, real ABI and renderer integration). No original modules have been audited or executed yet. Actual game metadata is still needed. Gameplay milestones remain gated on genuine boot.

## Local compatibility audit
Use only already accessible, lawfully obtained NSO files. On Windows download the Windows-Audit artifact from a successful Actions run, extract module_audit.exe, then run in Command Prompt:
```bat
module_audit.exe "C:\path\to\modules" compatibility-audit.json
```
On iOS, put accessible NSO modules in Documents/Modules, tap Audit local modules, and retrieve compatibility-audit.json and boot-report.json through Files. Reports remain local unless you choose to share them. No original files are included or uploaded. Without arguments the CLI audits synthetic fixtures. A nonzero exit may still produce a useful partial report. The audit summarizes decoder recognition, unrecognized major opcode groups, candidate SVC IDs, and existing module/import/relocation/startup diagnostics. Decoder recognition is not execution coverage or percent playable; static SVC words are not observed service calls. File identity is not verified. Limits are 128 MiB per file/image, 8 million words per module and 16 million overall. Only the prefix of TEXT is scanned if truncated. See docs/AUDIT.md.

## Experimental process probe (host only)
The Windows-Audit artifact also contains process_probe.exe. With already accessible local NSOs, run `process_probe.exe Modules process-report.json`. This uses the shared linked interpreter rather than merely counting words. It refuses incomplete linkage and missing/invalid initialization metadata, starts at the selected module TEXT start using the synthetic address space, and stops on the first unsupported instruction, SVC, memory/return error or 100000-instruction budget. No constructors are called separately. It never uses the synthetic SVC dispatcher for local code or calls native guest addresses. Retained analysis images are capped at 256 MiB; original file bytes also capped at 256 MiB total, individual files/images 128 MiB. Output includes last module, PC, word, SP, fault address if available, SVC candidate actually reached, and blockers. It is not a complete Horizon process and cannot demonstrate game boot. Review the report before sharing. Do not upload proprietary modules. For acceleration, nxnative (MIT, upstream claims Skyrim opening tested) is a candidate for reviewing reusable AOT/HLE/Metal components, but its documented A17 Pro/iOS 26 target excludes A15 iPhone 13. No third-party code integrated or compatibility assumed in this change. See docs/PROCESS_PROBE.md.
