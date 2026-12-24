# MCP Tools SDK

[English](README.en.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md)

Select a small set of relevant tools, keep a reversible mapping to server names and validate arguments before dispatch. This C++17 library exposes a C interface for JSON-RPC message construction, reply decoding and opt-in incremental tool calls.

![Select relevant tools, validate input and restore server bindings](assets/flow.en.svg)

## Select related actions

For optional local intent matching, set `builtin_intents` to true on `select`. It can offer image and video tools together or distinguish a web search from reading a supplied link. The host still validates and authorizes every action. [See the three-language tests](tests/selection/README.md).

## Run a local calculation

```c
#include <stdio.h>
#include <vey/tools.h>

int main(void) {
    char *reply = vey_tools(
        "{\"op\":\"local\",\"name\":\"calculate\","
        "\"arguments\":{\"expression\":\"(32+8)*15%\"}}");
    if (!reply) return 1;
    puts(reply);  /* {"ok":true,"text":"6","value":6.0} */
    vey_tools_free(reply);
    return 0;
}
```

- **Catalog and validation** expose concise schemas to the model. Retain dispatch bindings in the host. The validator flags unsupported constraints for further review.
- **MCP messages** cover discovery, legacy initialization, listing and calling tools, annotated HTTP headers and complete JSON or SSE replies. The host supplies transport and permissions.
- **Incremental release** defaults to off. Explicit provider completion is required before a call can be released early. The host controls execution and deduplication.
- **Local utilities** also search supplied text and extract readable content from fetched HTML. They never fetch URLs or open documents on their own.

Read the [integration contract](docs/integration.md), [verification notes](docs/verification.md) and [maintenance guide](docs/maintenance.md).

## Build and verify

Use a C++17 compiler with exceptions, CMake 3.20 or newer, and [nlohmann/json](https://github.com/nlohmann/json/releases/tag/v3.12.0) 3.11 or newer. An installed CMake package works. For a pinned single-header checkout set `-DVEY_JSON_INCLUDE_DIR=/path/to/include` where the directory contains `nlohmann/json.hpp`. No network fetch occurs during configuration.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Keep the JSON library's MIT notice when distributing a binary or bundled header. The SDK implementation is available under the [MIT license](LICENSE).
