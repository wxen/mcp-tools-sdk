# Verification record

The [1.1.0 selection checks](../tests/selection/README.md) record the four paired panels, exact failures and indexed path measurements. The earlier measurements below describe the original local tools.

On 2026-12-24 the C++17 library built with Apple Clang 21 and nlohmann/json 3.12.0 on arm64 macOS. A plain C application linked both public headers. Device and simulator arm64 object builds targeted iOS 17. Cross-compilation is separate from execution on a physical device.

## Contracts

The [contract tests](../tests/test.cpp) exercise stable bindings, name collisions, disabled tools, malformed schemas, required fields, bounded arrays, UTF-8 lengths, MCP discovery, initialization, custom parameter headers, malformed header rejection, cursor handling, JSON and SSE replies, interleaved calls, cancellation and duplicate release. They also cover the numeric parser, HTML decoding and local retrieval. The sanitizer run passed 3,759 assertions, including repeated concurrent iterations. A separate deterministic malformed-input probe sent 2,200 requests through the sanitized CLI with no process failure or sanitizer output.

With a paired agent runtime and provider adapter, three real text models completed an end-to-end synthetic task. They obtained a hidden stock count from a local document, used the calculator and returned the target integer. Each model took three HTTP turns. One model issued the document search twice. No remote MCP side effects were exercised. The protocol tests use fixtures, not a public server certification.

## Local timings

One release CLI process per workload received warm-up messages before measurement. Times include JSON parsing, local pipes and serialization. The test machine was running other builds. Figures characterize these fixtures only.

| Input | Repetitions | Median | 95th percentile |
| --- | ---: | ---: | ---: |
| Select from 20 schemas | 50 | 0.47 ms | 0.57 ms |
| Select from 200 schemas | 50 | 1.81 ms | 2.33 ms |
| Select from 1,000 schemas | 50 | 9.99 ms | 10.67 ms |
| Search 528 kB of text | 20 | 29.83 ms | 31.74 ms |
| Extract up to 16 KiB from 512 kB HTML | 20 | 25.44 ms | 26.32 ms |

Run large catalogs and document extraction off the UI thread. The SDK implements a schema subset and complete-body MCP reply decoding. It does not provide a general JSON Schema engine, an HTTP client, a sandbox or an HTML sanitizer. The host must validate unsupported constraints before execution.
