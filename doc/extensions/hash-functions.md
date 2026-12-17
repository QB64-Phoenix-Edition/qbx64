# Hash Functions

QBX64 exposes the hash routines that ship with the QBX64 runtime as built-in functions. All hash functions accept a string argument and are available in both runtime and generated programs.

## QB64-PE Baseline

QB64-PE does not provide built-in hash functions. QBX64 adds `_ADLER32`, `_CRC32`, `_MD5$`, `_SHA1$`, and `_SHA256$` as extensions.

## QBX64-Extended Functions

```vb
hash%& = _ADLER32(text$)
hash%& = _CRC32(text$)
digest$ = _MD5$(text$)
digest$ = _SHA1$(text$)
digest$ = _SHA256$(text$)
```

- `_ADLER32` returns a 32-bit Adler-32 checksum as an unsigned `_INTEGER64` value.
- `_CRC32` returns a 32-bit CRC32 checksum as an unsigned `_INTEGER64` value.
- `_MD5$` returns a 32-character upper-case hex string.
- `_SHA1$` returns a 40-character upper-case hex string.
- `_SHA256$` returns a 64-character upper-case hex string.

`_SHA1$` and `_SHA256$` are QBX64-specific extensions backed by `ComputeSHA1` and `ComputeSHA256` from the codec library.

## Examples

```vb
PRINT _MD5$("QB64 Phoenix Edition")
' E512ECA19E9487D7C2F564E848314238

PRINT _SHA1$("QB64 Phoenix Edition")
' 37FB8D5F218454550EAAB91EFC60833A4B2B39FB

PRINT _SHA256$("QB64 Phoenix Edition")
' 25865CC64A40AF844E31A97C3DE7B87A5861B17020E421F830864685BE06D027
```

## Current Boundary

- The argument must be a string expression. Numeric arguments are not implicitly converted.
- Returned hex strings use upper-case letters (`A`–`F`).
- `_SHA1$` and `_SHA256$` are not available in QB64-PE.

## Related Files / Tests

- `src/runtime/codec/qbx_codec.hpp` (`Adler32`)
- `src/runtime/codec/qbx_crc32.cpp`
- `src/runtime/codec/qbx_md5.cpp`
- `src/runtime/codec/qbx_sha1.cpp`
- `src/runtime/codec/qbx_sha256.cpp`
- `src/compiler/keywords.hpp`
- `src/compiler/builtins.hpp`
- `src/compiler/code_generator.hpp`
- `tests/compile_tests/codec/hash_test.bas`
- `tests/compile_tests/codec/hash_test.output`
