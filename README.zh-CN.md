# MCP Tools SDK

[English](README.en.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md)

为模型选择少量相关工具，保留可还原的服务名称映射，并在执行前检查输入参数。C++17 库通过 C 接口构建 JSON-RPC 消息、解析返回值，并提供可选的增量工具调用。

![筛选工具、校验输入并恢复服务名称映射](assets/flow.zh-CN.svg)

## 按需选择多种工具

在 `select` 请求中加入 `"builtin_intents": true`，可按需同时提供图片和视频工具，也能区分联网搜索与读取指定链接。参数默认关闭，工具调用仍需宿主验证与授权。[查看三语测试](tests/selection/README.md)。

## 运行本地计算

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

通过 `select` 选择工具，宿主保留调用映射。`validate` 会标记尚不支持的约束，便于进一步核验。

- MCP 消息支持发现、旧版初始化、工具列表和调用、HTTP 参数头映射，以及完整的 JSON 或 SSE 响应。网络和权限由宿主管理。
- 增量调用默认关闭。只有收到模型服务明确的结束事件，才可提前放出完整调用。宿主负责执行与去重。
- 本地工具支持检索传入的文档文本、提取 HTML 正文和数值计算。网络读取与文件访问交由宿主。

[集成指南](docs/integration.md) · [验证说明](docs/verification.md) · [维护指南](docs/maintenance.md)

## 构建与验证

需要开启异常支持的 C++17 编译器、CMake 3.20 或更高版本和 [nlohmann/json](https://github.com/nlohmann/json/releases/tag/v3.12.0) 3.11 或更高版本。使用单头文件时，请通过 `-DVEY_JSON_INCLUDE_DIR=/path/to/include` 指定包含 `nlohmann/json.hpp` 的目录。配置过程不会访问网络。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

本 SDK 采用 [MIT 协议](LICENSE)。分发二进制或随附头文件时，请保留 JSON 库的 MIT 许可声明。
