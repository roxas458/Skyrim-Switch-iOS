# Architecture and acceptance gates

- Foundation: portable C++17 lifecycle and native UIKit diagnostics.
- Data: implemented bounded local directory scanning, candidate resource detection and JSON inventory. File names and sizes are not format/integrity validation or runtime mounting. Actual Switch resource fixtures and device import testing remain pending.
- Modules: implemented NSO0 header/segment checks, bounded analysis-only buffer construction, raw LZ4 decoding and zero-filled BSS. Hash validation, relocations, dynamic linking and actual game module testing remain pending. No executable mapping.
- CPU: experimental A64 decoder, basic-block leaders and C++ source emission for a bounded integer/control-flow subset. Host build compiles a generated synthetic test; iOS build uses the same host-generated C++ in a native static library. Device validation is pending. Real game translation, memory, relocations and ABI boundaries remain pending.
- OS: initial standalone heap/page permissions, event handle table and SVC-style dispatch model with synthetic tests. Real ABI, translated-code integration, threading, synchronization scheduling and IPC remain pending.
- Graphics: portable CPU-backed resources and checked render-pass commands feed a limited iOS Metal backend for a synthetic RGBA8 triangle. Actual GPU results require device testing. Real NVN ABI, shader translation and game graphics remain pending.
- Audio/media: bounded PCM/WAV fixture, AVAudioPlayer controls and local video first-frame decode/playback. Actual device and game media format validation remain pending.
- Input: portable touch/controller state with normalized axes, dead zones, per-source action masks and edge consumption; iOS diagnostic screen and extended gamepad polling. No game HID ABI or engine integration yet.
- Integration: NSO synthetic module -> bounded interpreter -> prototype SVC dispatcher and guest heap load/store. Independent graphics/PCM/input model checks in one report. No original engine linkage or execution.
- Boot: static NSO directory inventory, MOD0 and bounded dynamic metadata inspection with explicit blockers. Analysis-only RELATIVE and defined local-symbol relocations, bounded SysV symbol metadata and dependency name matching. Two-pass analysis planner assigns nonoverlapping synthetic bases and resolves ordinary undefined globals against unique direct dependencies. Startup metadata and dependency-order planning validate constructor addresses and model synthetic stack/TLS/register state; unresolved linkage blocks planning. Synthetic constructor/RTLD entry interpreter consumes linked fixture images and stack/TLS placeholder with bounded memory, nested direct/indirect calls, cross-module TEXT fetch, stack/callee-saved-register checks, NZCV arithmetic, conditional branches, shifted-register logic and paired stack operations, PC-relative addressing, bounded byte/halfword/word memory operations and instruction tracing. Full symbol semantics, real TLS/startup ABI, actual game entry execution and game boot remain pending. Require genuine engine initialization on a device before reporting success.
- Gameplay: require rendered playable scenes, controls, audio, saves and repeatable tests.

A successful CI build establishes compilation only, not game compatibility. No downloaded executable code is run by the foundation.

- Integer execution: shifted register ADD/SUB and flag-setting forms, MADD/MSUB, UDIV/SDIV, variable shifts, UBFM/SBFM/BFM and CSEL in the linked synthetic interpreter. No complete CPU or engine compatibility.

- Logical immediate and extended registers: bounded ARM64 bitmask decoding, extended-register ADD/SUB with flags, TBZ/TBNZ and CSEL/CSINC/CSINV/CSNEG in the linked synthetic interpreter.

- Compatibility audit: local bounded TEXT word inventory and candidate SVC IDs combined with linker/startup metadata. No runtime execution, authenticity check or game compatibility percentage.

- Host execution diagnostics: the shared linked guest interpreter now accepts explicitly supplied local NSO module sets through a bounded host CLI, with real failure location reporting. No real ABI emulation for those files; stop on first SVC. iOS remains a diagnostic app. Original game execution remains untested.
