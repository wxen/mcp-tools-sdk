# Changelog

## 1.1.0 · 2026-12-24 UTC

- Add opt-in local selection for the image, video, web search and link reader built-ins in English, Simplified Chinese and Japanese. Existing callers keep the previous selector and schema shapes.
- Keep server bindings, disabled entries, explicit pins, caller limits, validation and dispatch authority independent of selection. The MCP client version string now reports 1.1.0.
- Index longer queries once per selection. Include four frozen test stages, paired outcomes and an executable comparison of the original, linear and indexed paths.

## 1.0.1 · 2026-12-24 UTC

- Return validated per-page freshness hints for MCP tool lists. Missing or invalid hints yield an immediately stale private result. The client can opt into a shorter lifetime.
- Add read-only Linux, macOS and Windows CMake, CTest and C consumer checks with pinned dependencies.

## 1.0.0 · 2026-12-24 UTC

- Added a transport-independent C++17 SDK with a UTF-8 JSON C interface.
- Added local tool ranking, reversible bindings, structural argument validation and explicit partial-validation reporting.
- Implemented 2026-07-28 request metadata, legacy initialization, custom header validation, paged listings and complete JSON or SSE decoding.
- Implemented a bounded per-response stream accumulator with cancellation and opt-in per-call release.
- Added an arithmetic parser, local passage retrieval and HTML text extraction.
- Verified release and sanitizer builds, plain C linkage, arm64 Apple target compilation and a three-model tool loop. See [verification notes](docs/verification.md).
