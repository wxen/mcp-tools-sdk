# Maintaining MCP interoperability

The SDK owns message construction, projection, validation and deterministic offline helpers. The client owns HTTP, stdio framing, authentication, capability checks, user approval and execution. Signed-in accounts must not share tool or response caches.

## Primary references checked on 2026-12-24

- [Versioning](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning) and [legacy lifecycle](https://modelcontextprotocol.io/specification/2025-11-25/basic/lifecycle) describe incompatible session setup. Test discovery and handshake paths independently.
- [Streamable HTTP](https://modelcontextprotocol.io/specification/2026-07-28/basic/transports/streamable-http) specifies paired header/body metadata and header encoding. [MCP tools](https://modelcontextprotocol.io/specification/2026-07-28/server/tools) defines discovery, annotations and tool execution results.
- [OpenAI function calling](https://developers.openai.com/api/docs/guides/function-calling) describes complete argument events and correlation IDs. [Claude tool search](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-search-tool) describes deferred tool loading. The SDK uses a local ranker that works independently of provider support.

## Failure handling

If discovery fails, inspect the status and protocol code before trying a legacy handshake. A header mismatch can mean a stale schema. Refresh the authorized catalog and invalidate the corresponding bindings. Avoid retries after uncertain or partial execution. If a provider changes its streaming format, turn off incremental release until an explicit completion signal is covered by a regression fixture. Exclude malformed definitions individually and retain diagnostic counts without logging raw server descriptions, parameters or headers.

## Maintenance workflow

1. Record the date, affected upstream contract, consumer version and a minimal synthetic reproducer. Separate provider outages, network timeouts, protocol changes and local bugs. Never store secrets, prompts from real accounts or raw model traces.
2. Confirm behavior against current primary documentation and one pinned consumer. Add a failing contract test before changing behavior. Bound memory, retries and work per request.
3. Build in release and sanitizer configurations. Link from a plain C caller. Recheck the target platforms used by the consuming app. Compare baseline and candidate with the same fixtures. Record regressions and known gaps alongside improvements.
4. Use semantic versioning. Preserve existing operation names and JSON types for compatible releases. Announce changes to defaults, add a migration note for a breaking contract and retain the last known compatible revision for rollback.
5. Maintain the English changelog and docs. Update `README.en.md`, `README.zh-CN.md`, `README.ja.md` and all three diagrams together. GitHub uses the English README at the root. The Gitee mirror uses the Chinese README there. Compare trees while allowing only that root file to differ.
6. Review the staged file list and diff for credentials, device paths, private transcripts, binary caches and copied upstream code. Publish the reviewed revision to both mirrors and record the exact dependency revision in each consumer. If deployment fails, restore the previous consumer pin and keep the regression fixture.

## Reproduce diagnostics

From a clean source tree with the JSON dependency installed, run the normal README build. On Apple Clang or Clang, configure a second build for sanitizer checks.

```sh
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

A consumer with a vendored JSON header can add `-DVEY_JSON_INCLUDE_DIR=/path/to/include`. Use the same dependency version in the SDK and application. The tested header was nlohmann/json 3.12.0.
Run `python3 tests/stress.py build-san/vey_tools_cli` to exercise 2,200 additional bounded malformed-input cases.
