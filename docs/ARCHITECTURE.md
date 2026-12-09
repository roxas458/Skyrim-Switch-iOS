# Architecture and acceptance gates

- Foundation: portable C++17 lifecycle and native UIKit diagnostics.
- Data: validate extracted, user-supplied game data without including proprietary files.
- Modules: parse accessible NSO metadata with bounds checks; no game execution at this stage.
- CPU: research static ARM64 adaptation, relocations and ABI boundaries. Shared ISA alone does not establish compatibility.
- OS: implement required service semantics only after observing legitimate test cases.
- Graphics: translate required graphics semantics to Metal; no assumption of shader or GPU compatibility.
- Boot: require genuine engine initialization on a device before reporting success.
- Gameplay: require rendered playable scenes, controls, audio, saves and repeatable tests.

A successful CI build establishes compilation only, not game compatibility. No downloaded executable code is run by the foundation.
