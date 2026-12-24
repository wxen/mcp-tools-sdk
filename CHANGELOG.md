# Changelog

## 1.0.0 · 2026-12-24 UTC

- Added a transport-independent C++17 SDK with a UTF-8 JSON C interface.
- Added local tool ranking, reversible bindings, structural argument validation and explicit partial-validation reporting.
- Implemented 2026-07-28 request metadata, legacy initialization, custom header validation, paged listings and complete JSON or SSE decoding.
- Implemented a bounded per-response stream accumulator with cancellation and opt-in per-call release.
- Added an arithmetic parser, local passage retrieval and HTML text extraction.
- Verified release and sanitizer builds, plain C linkage, arm64 Apple target compilation and a three-model tool loop. See [verification notes](docs/verification.md).
