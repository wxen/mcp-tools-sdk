# MCP Tools SDK

[English](README.en.md) · [简体中文](README.zh-CN.md) · [日本語](README.ja.md)

関連するツールを絞り込み、サーバー上の元の名前との対応を保持し、呼び出し前に引数を検証します。C++17 のライブラリで、JSON-RPC メッセージの組み立て、応答の解析、任意の逐次呼び出しを C API で扱えます。

![ツールの選択、引数の検証、元のサーバー名への復元](assets/flow.ja.svg)

## 複数の操作を選ぶ

`select` に `"builtin_intents": true` を追加すると、画像と動画を同時に候補にしたり、ウェブ検索と指定したリンクの読み取りを区別したりできます。初期設定では無効です。実行時の検証と許可は引き続きホストが担います。[3 言語の検証結果](tests/selection/README.md)。

## 端末上で計算する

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

`select` でツールを選択し、対応表はアプリ内に保持します。`validate` は追加の検証が必要な制約を示します。

- MCP の探索、旧方式の初期化、ツール一覧と呼び出し、HTTP ヘッダーの割り当て、完全な JSON または SSE の応答に対応します。通信と権限の確認はアプリ側で行います。
- 逐次呼び出しは初期状態で無効です。モデル提供元から完了イベントを受け取った場合だけ、応答の終了前に呼び出しを受け取れます。実行と重複防止はアプリ側が担当します。
- 端末上で文書のテキスト検索、取得済み HTML からの本文抽出、数値計算ができます。通信やファイルの読み込みはアプリが行います。

[組み込みガイド](docs/integration.md) · [検証内容](docs/verification.md) · [保守ガイド](docs/maintenance.md)

## ビルドとテスト

例外処理を有効にした C++17 コンパイラー、CMake 3.20 以上、[nlohmann/json](https://github.com/nlohmann/json/releases/tag/v3.12.0) 3.11 以上を用意します。単一ヘッダーを使う場合は、`nlohmann/json.hpp` を含むディレクトリを `-DVEY_JSON_INCLUDE_DIR=/path/to/include` で指定してください。構成時のネットワーク通信はありません。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

SDK は [MIT ライセンス](LICENSE) で公開されています。バイナリやヘッダーを再配布する場合は JSON ライブラリの MIT 表示を保持してください。
