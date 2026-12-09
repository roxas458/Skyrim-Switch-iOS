# NSO analysis loader (0.3.0)

Reference: https://switchbrew.org/wiki/NSO0

The portable C++17 library parses the 256-byte NSO0 header, classic version 0 flags (bits 0–5), module ID, three segment descriptors, stored sizes and hash metadata. It validates file bounds, segment overlaps, arithmetic and a 512 MiB analysis image limit. The analysis buffer places TEXT, RODATA and DATA at their relative memory offsets, supports raw LZ4 block decoding and zero-initializes BSS.

This is not a Horizon loader. No executable pages, entry calls, relocations, MOD0 parsing, dynamic linking, signature or hash validation, newer compression flags, module authenticity check or iOS code signing bypass. The CLI only inspects headers. The library's image API is tested using original synthetic byte fixtures. Real Skyrim modules have not been tested; no proprietary files are included or needed by CI.
