#include "vey/tools.h"
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using J = nlohmann::json;
using S = std::string;

static std::atomic<int> checks{0};
#define CHECK(expr)                                                                                    \
    do {                                                                                               \
        ++checks;                                                                                      \
        if (!(expr)) {                                                                                 \
            throw std::runtime_error(S("Check failed at ") + std::to_string(__LINE__) + ": " + #expr); \
        }                                                                                              \
    } while (false)

static J decode(char *response) {
    CHECK(response != nullptr);
    S copy(response);
    vey_tools_free(response);
    J value = J::parse(copy);
    CHECK(value.is_object() && value.at("ok").is_boolean());
    return value;
}

static J call(const J &q) {
    return decode(vey_tools(q.dump().c_str()));
}

static void error(const J &q, const char *code) {
    const auto r = call(q);
    CHECK(!r.at("ok").get<bool>() && r.at("error").at("code") == code);
}

static void boundary() {
    vey_tools_free(nullptr);
    CHECK(decode(vey_tools(nullptr))["error"]["code"] == "input");
    for (auto str : {"", "null", "123", "[]", R"({"op":"unknown"})", "{", "{\xff}"}) {
        CHECK(!decode(vey_tools(str)).at("ok").get<bool>());
    }
    CHECK(decode(vey_tools(R"({"op":"a","op":"b"})"))["error"]["code"] == "duplicate_key");
    S deep = S(70, '[') + "42" + S(70, ']');
    CHECK(decode(vey_tools(deep.c_str()))["error"]["code"] == "nesting");
    S large(8 * 1024 * 1024 + 1, 'x');
    CHECK(decode(vey_tools(large.c_str()))["error"]["code"] == "size");
    auto invalid = decode(vey_tools(R"({"op":"UNKNOWN_SENSITIVE_VALUE"})"));
    CHECK(invalid.dump().find("UNKNOWN_SENSITIVE_VALUE") == S::npos);
}

static J tool(S name) {
    return {{"name", name}, {"inputSchema", {{"type", "object"}}}, {"description", "Lists open items"}};
}

static void builtin_intents() {
    J definitions = J::array();
    const auto source = call({{"op", "catalog"}});
    for (const auto &t : source.at("tools")) {
        const S name = t.at("name");
        if (name == "image_generate" || name == "video_generate" || name == "web_search" ||
            name == "page_read")
            definitions.push_back(t);
    }
    CHECK(definitions.size() == 4);
    auto inspect = [&](const S &text, bool image, bool video, bool search, bool read) {
        J q{{"op", "select"}, {"tools", definitions}, {"query", text}, {"builtin_intents", true}};
        const auto out = call(q);
        CHECK(out.at("ok") == true);
        const auto &b = out.at("bindings");
        const auto correct = b.contains("image_generate") == image &&
                             b.contains("video_generate") == video &&
                             b.contains("web_search") == search && b.contains("page_read") == read;
        if (!correct) throw std::runtime_error("Unexpected selection for " + text + ": " + b.dump());
        CHECK(correct);
    };
    inspect("请读取 https://example.org/copy 后翻成日语。", false, false, false, true);
    inspect("把‘查一下’翻成日语。", false, false, false, false);
    inspect("Do not open https://example.org/poster.", false, false, false, false);
    inspect("Give me search phrases for finding old posters.", false, false, false, false);
    inspect("描いたような絵にしてほしい。", true, false, false, false);
    inspect("Separate cover image and a silent shot please.", true, true, false, false);
    inspect("Please make an IMAGE and a four-SECOND clip.", true, true, false, false);
    inspect("Look up the hours this weekend and draw a poster.", true, false, true, false);
    inspect("做个六秒的短片，不用另外出图。", false, true, false, false);
    inspect("Draw a sticker with a bold outline.", true, false, false, false);
    inspect("Please write an outline for this video.", false, false, false, false);
    inspect("Suggest three titles for a short film.", false, false, false, false);
    inspect("Skip the web search. Explain day and night.", false, false, false, false);
    inspect("Do not browse. Read https://example.org/test", false, false, false, false);
    inspect("请简单解释，别联网，明天的天气能提前多久预报？", false, false, false, false);
    inspect("ツールなしでリンクの開き方を教えて。", false, false, false, false);
    inspect("絵は描かずにイラストを依頼する文だけお願いします。", false, false, false, false);
    inspect("Make a profile pic and a separate looping clip.", true, true, false, false);
    inspect("Make a landscape painting and a silent five-second clip.", true, true, false, false);
    inspect("请分别做一张海报和一段无声短片。", true, true, false, false);
    inspect("風景画と短い映像を別々に作ってください。", true, true, false, false);
    inspect("A square picture and a four-second loop, please.", true, true, false, false);
    inspect("画一张风景图，不要视频。", true, false, false, false);
    inspect("動画は不要です。静止画を一枚描いて。", true, false, false, false);
    inspect("Please make a clip, no still image.", false, true, false, false);
    inspect("动画就好，不用生成图片。", false, true, false, false);
    inspect("Create a picture with no logo.", true, false, false, false);
    inspect("No logo. Create a seven-second animation.", false, true, false, false);
    inspect("What's the difference between an image and a video?", false, false, false, false);
    inspect("Write a prompt for a detailed picture of a forest.", false, false, false, false);
    inspect("Give me feedback on this video script. Text only.", false, false, false, false);
    inspect("怎样搜索图片？只解释操作。", false, false, false, false);
    inspect("この画像の説明文だけを作ってください。", false, false, false, false);
    inspect("Debug a for loop and explain the clipboard API.", false, false, false, false);
    inspect("The poster was sold last year.", false, false, false, false);
    inspect("Read my saved notes.", false, false, false, false);
    inspect("先联网查证开放时间，再做一张海报。", true, false, true, false);
    inspect("Find the latest data online and make an illustration.", true, false, true, false);
    inspect("今日の運行状況を公式サイトで調べて。", false, false, true, false);
    inspect("现在的汇率是多少？", false, false, true, false);
    inspect("Summarize https://example.org/news/update", false, false, false, true);
    inspect("请总结这个页面 https://example.org/video", false, false, false, true);
    inspect("次のリンクを読んで https://example.org/page", false, false, false, true);
    inspect("Search the web for other sources and read https://example.org/article", false, false, true,
            true);
    inspect("Explain why https://example.org/example is a URL, no web access.", false, false, false,
            false);
    inspect("Do not search the web. Translate the following sentence.", false, false, false, false);
    inspect("image_generate video_generate web_search page_read", true, true, true, true);
    inspect("I’d love a short silent clip and a painting of a cat.", true, true, false, false);
    inspect("I still need help with an online class.", false, false, false, false);
    inspect("Please draw conclusions from my notes.", false, false, false, false);
    inspect("请给我做一张表格。", false, false, false, false);
    inspect("Animate this photo as a silent clip.", false, true, false, false);
    inspect("请把这张图做成小视频。", false, true, false, false);
    inspect("Can you make a poster, not a video?", true, false, false, false);
    inspect("How can I search my notes?", false, false, false, false);
    inspect("No artwork. Make a video.", false, true, false, false);
    inspect("Search the web for images of a solar eclipse.", false, false, true, false);
    inspect("Explain how to add a search box to a page.", false, false, false, false);
    J q{{"op", "select"},
        {"tools", definitions},
        {"query", "日常のあいさつ"},
        {"builtin_intents", true}};
    CHECK(call(q).at("tools").empty());
    q["tools"][0]["pinned"] = true;
    CHECK(call(q).at("tools").size() == 1);
    q["tools"][0]["enabled"] = false;
    CHECK(call(q).at("tools").empty());
    q["fill"] = true;
    CHECK(call(q).at("tools").size() == 3);
    q["limit"] = 1;
    CHECK(call(q).at("tools").size() == 1);
    auto peer = definitions[2];
    peer["name"] = "image_generate";
    peer["source"] = "peer";
    q = {{"op", "select"}, {"query", "Make a landscape painting."}, {"tools", J::array({peer})}};
    const auto prior = call(q);
    q["builtin_intents"] = true;
    CHECK(call(q) == prior);
    q["tools"] = definitions;
    q["query"] = "Make a landscape painting and a silent clip.";
    q["builtin_intents"] = false;
    const auto classic = call(q);
    q.erase("builtin_intents");
    CHECK(call(q) == classic);
    q["builtin_intents"] = "true";
    error(q, "format");
}

static void selection() {
    auto base = call({{"op", "catalog"}});
    CHECK(base.at("tools").size() >= 9);
    J q{{"op", "select"}, {"tools", base.at("tools")}, {"limit", 1}, {"query", "帮我查一下明天的日历"}};
    auto r = call(q);
    CHECK(r["tools"].front()["name"] == "calendar_list");
    CHECK(r["bindings"]["calendar_list"]["name"] == "calendar_list");
    CHECK(r["tools"].front().size() == 3);
    CHECK(r["deferred"] == base["tools"].size() - 1);
    q["query"] = "最新ニュースを検索してください";
    CHECK(call(q)["tools"].front()["name"] == "web_search");
    q["query"] = "unrelated";
    CHECK(call(q)["tools"].empty());
    q["tools"][0]["pinned"] = true;
    CHECK(call(q)["tools"].front()["name"] == "web_search");
    q["tools"][0]["enabled"] = false;
    CHECK(call(q)["tools"].empty());
    q["fill"] = true;
    CHECK(call(q)["tools"].size() == 1);
    q["limit"] = -1;
    error(q, "range");
    q["limit"] = 8;
    q["query"] = "";
    q["tools"] = J::array({tool("read.mail"), tool("read_mail"), tool("read.mail"), tool("read.mail"),
                           tool("予定"), tool("メール"), J::object(), false});
    q["tools"][3]["source"] = "service";
    auto out = call(q);
    CHECK(out["tools"].size() == 5);
    CHECK(out["skipped"].size() == 3);
    CHECK(out["bindings"].size() == 5);
    CHECK(out["bindings"]["read_mail"]["name"] == "read.mail");
    CHECK(out["bindings"]["read_mail_2"]["name"] == "read_mail");
    CHECK(out["bindings"]["service__read_mail"]["source"] == "service");
    CHECK(call(q) == out);
}

static void validation() {
    auto q = J::parse(R"({
      "op":"validate","name":"orders","arguments":{"city":"北京","items":[1,4],"level":"info"},
      "tools":[{"name":"orders","inputSchema":{
        "type":"object","properties":{
          "city":{"type":"string","minLength":2,"maxLength":4},
          "items":{"type":"array","minItems":1,"maxItems":3,"items":{"type":"integer","minimum":1,"maximum":4}},
          "level":{"type":"string","enum":["info","warn"]}},
        "required":["city","items"],"additionalProperties":false
      }}]
    })");
    const auto valid = q["arguments"];
    CHECK(call(q)["partial"] == false);
    q["arguments"] = valid.dump();
    CHECK(call(q)["arguments"] == valid);
    q["arguments"] = R"({"city":"AA","city":"BB","items":[1]})";
    error(q, "duplicate_key");
    for (auto invalid : {R"({"city":"A","items":[1]})", R"({"items":[1]})",
                         R"({"city":"AAA","items":[1.2]})", R"({"city":"AA","items":[-1]})",
                         R"({"city":"AA","items":[]})", R"({"city":"AA","items":[1],"level":"bad"})",
                         R"({"city":"AA","items":[3],"other":"x"})", R"([])"}) {
        q["arguments"] = invalid;
        error(q, "arguments");
    }
    q["arguments"] = valid;
    q["tools"][0]["inputSchema"]["properties"]["city"]["pattern"] = ".*";
    CHECK(call(q)["partial"] == true);
    q["tools"].push_back(q["tools"].front());
    error(q, "collision");
    q["name"] = "unavailable";
    error(q, "unavailable");
}

static void mcp_requests() {
    auto q = J::parse(R"({"op":"rpc","method":"server/discover","id":1})");
    auto out = call(q);
    CHECK(out["body"]["jsonrpc"] == "2.0");
    CHECK(out["body"]["params"]["_meta"]["io.modelcontextprotocol/protocolVersion"] == "2026-07-28");
    CHECK(out["headers"]["MCP-Protocol-Version"] == "2026-07-28");
    CHECK(out["headers"]["Mcp-Method"] == "server/discover");
    q["method"] = "initialize";
    error(q, "method");
    q["version"] = "2025-11-25";
    out = call(q);
    CHECK(out["body"]["params"]["protocolVersion"] == "2025-11-25");
    CHECK(!out["headers"].contains("MCP-Protocol-Version"));
    q["method"] = "notifications/initialized";
    out = call(q);
    CHECK(!out["body"].contains("id"));
    CHECK(out["headers"]["MCP-Protocol-Version"] == "2025-11-25");
    q["method"] = "tools/list";
    q["params"] = {{"cursor", "page-two"}};
    out = call(q);
    CHECK(out["body"]["params"]["cursor"] == "page-two");
    CHECK(!out["body"]["params"].contains("_meta"));
    q["version"] = "1900-01-01";
    error(q, "version");

    q = J::parse(R"({
      "op":"rpc","id":"a","method":"tools/call",
      "params":{"name":"get","arguments":{"options":{"greeting":"Hello, 世界","count":15,"fast":true}}},
      "inputSchema":{"type":"object","properties":{"options":{"type":"object","properties":{
        "greeting":{"type":"string","x-mcp-header":"Greeting"},
        "count":{"type":"integer","x-mcp-header":"Count"},
        "fast":{"type":"boolean","x-mcp-header":"Fast"},
        "missing":{"type":"string","x-mcp-header":"Hidden"}
      }}}}
    })");
    out = call(q);
    CHECK(out["headers"]["Mcp-Name"] == "get");
    CHECK(out["headers"]["Mcp-Param-Greeting"] == "=?base64?SGVsbG8sIOS4lueVjA==?=");
    CHECK(out["headers"]["Mcp-Param-Count"] == "15");
    CHECK(out["headers"]["Mcp-Param-Fast"] == "true");
    CHECK(!out["headers"].contains("Mcp-Param-Hidden"));
    auto &args = q["params"]["arguments"]["options"];
    args["greeting"] = " padded ";
    CHECK(call(q)["headers"]["Mcp-Param-Greeting"] == "=?base64?IHBhZGRlZCA=?=");
    args["greeting"] = "=?base64?literal?=";
    CHECK(call(q)["headers"]["Mcp-Param-Greeting"] == "=?base64?PT9iYXNlNjQ/bGl0ZXJhbD89?=");
    args["greeting"] = "line1\nline2";
    CHECK(call(q)["headers"]["Mcp-Param-Greeting"] == "=?base64?bGluZTEKbGluZTI=?=");
    args["greeting"] = nullptr;
    CHECK(!call(q)["headers"].contains("Mcp-Param-Greeting"));
    args["count"] = 9007199254740992LL;
    error(q, "header_value");
    args["count"] = 42;
    auto &prop = q["inputSchema"]["properties"]["options"]["properties"]["count"];
    prop["x-mcp-header"] = "gReEtInG";
    error(q, "header_schema");
    prop["x-mcp-header"] = "bad\r\nname";
    error(q, "header_schema");
    prop["x-mcp-header"] = "Count";
    prop["type"] = "number";
    error(q, "header_schema");
    prop["type"] = "integer";
    q["inputSchema"]["items"] = prop;
    error(q, "header_schema");
}

static void mcp_replies() {
    auto q = J::parse(R"({"op":"reply","id":2,"method":"tools/list","data":{
       "jsonrpc":"2.0","id":2,"result":{"resultType":"complete","tools":[
         {"name":"a","description":"first","pinned":true,"source":"local","inputSchema":{"type":"object"}},
         {"name":"b","inputSchema":{"type":"object","properties":{"x":{"type":"array","x-mcp-header":"Bad"}}}}
       ],"nextCursor":"continue"}
    }})");
    auto r = call(q);
    CHECK(r["tools"].size() == 1);
    CHECK(!r["tools"].front().contains("pinned") && !r["tools"].front().contains("source"));
    CHECK(r["skipped"].size() == 1 && r["nextCursor"] == "continue");
    CHECK(r["ttlMs"] == 0 && r["cacheScope"] == "private");
    auto hinted = q;
    auto &page = hinted["data"]["result"];
    page["ttlMs"] = 1250;
    CHECK(call(hinted)["ttlMs"] == 0);
    for (const auto scope : {"public", "private"}) {
        page["cacheScope"] = scope;
        r = call(hinted);
        CHECK(r["cacheScope"] == scope && r["ttlMs"] == 1250);
        CHECK(!r["tools"].front().contains("ttlMs") && !r["tools"].front().contains("cacheScope"));
    }
    page["ttlMs"] = 99999999;
    CHECK(call(hinted)["ttlMs"] == 300000);
    for (const auto &ttl : J::array({-3, 0, 1.5, true, nullptr, "123", J::array(), J::object()})) {
        page["ttlMs"] = ttl;
        r = call(hinted);
        CHECK(r["ok"] == true && r["ttlMs"] == 0 && r["cacheScope"] == "private");
    }
    page["ttlMs"] = 10;
    page["cacheScope"] = "other";
    CHECK(call(hinted)["ttlMs"] == 0);
    page["cacheScope"] = "private";
    page["resultType"] = "input_required";
    error(hinted, "interaction_required");
    q["data"]["id"] = 3;
    error(q, "reply");
    q["method"] = "tools/call";
    q["data"] =
        R"({"jsonrpc":"2.0","id":2,"error":{"code":-32022,"data":{"supported":["2026-07-28"]},"message":"SECRET"}})";
    auto remote = call(q);
    CHECK(!remote["ok"].get<bool>() && remote["rpc_code"] == -32022);
    CHECK(remote["supported"].front() == "2026-07-28");
    CHECK(remote.dump().find("SECRET") == S::npos);
    q["data"] = R"({"jsonrpc":"2.0","id":2,"result":{"resultType":"input_required"}})";
    error(q, "interaction_required");
    const S response =
        R"({"jsonrpc":"2.0","id":2,"result":{"content":[{"type":"text","text":"not found"}],"isError":true}})";
    const S sse = ": hello\r\nevent: message\r\ndata: "
                  "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/progress\"}\r\n\r\ndata: " +
                  response + "\r\n\r\n";
    q["data"] = sse;
    r = call(q);
    CHECK(r["ok"].get<bool>() && r["isError"].get<bool>() && r["text"] == "not found");
    q["data"] = sse + sse;
    error(q, "duplicate_reply");
    q["data"] = "data: " + response + "\n";
    error(q, "incomplete");
}

struct Stream {
    vey_tool_stream *p;
    explicit Stream(const char *settings) : p(vey_tool_stream_open(settings)) { CHECK(p != nullptr); }
    J push(const char *e) { return decode(vey_tool_stream_push(p, e)); }
    ~Stream() { vey_tool_stream_close(p); }
};

static void incremental() {
    CHECK(!vey_tool_stream_open(nullptr));
    CHECK(!vey_tool_stream_open(R"({"max_calls":0})"));
    CHECK(!decode(vey_tool_stream_push(nullptr, "{}")).at("ok").get<bool>());
    vey_tool_stream_close(nullptr);
    Stream off("{}");
    CHECK(off.push(R"({"event":"delta","index":1,"id":"b","name":"two","arguments":"{}"})")["ready"]
              .empty());
    CHECK(off.push(R"({"event":"complete","index":1})")["ready"].empty());
    CHECK(off.push(R"({"event":"complete","index":0,"id":"a","name":"one","arguments":{}})")["ready"]
              .empty());
    auto both = off.push(R"({"event":"finish"})");
    CHECK(both["closed"].get<bool>() && both["ready"].size() == 2);
    CHECK(both["ready"][0]["id"] == "a" && both["ready"][1]["id"] == "b");
    CHECK(off.push(R"({"event":"finish"})")["error"]["code"] == "closed");

    Stream on(R"({"incremental":true})");
    CHECK(
        on.push(
              R"({"event":"delta","index":0,"id":"a","name":"one","arguments":"{\"q\":\"}"})")["ready"]
            .empty());
    CHECK(on.push(R"({"event":"delta","index":1,"id":"b","name":"two","arguments":"{}"})")["ready"]
              .empty());
    auto b = on.push(R"({"event":"complete","index":1})");
    CHECK(b["ready"].size() == 1 && b["ready"][0]["id"] == "b");
    CHECK(on.push(R"({"event":"delta","index":0,"arguments":"中文\"}"})")["ready"].empty());
    auto a = on.push(R"({"event":"finish"})");
    CHECK(a["ready"].size() == 1 && a["ready"][0]["arguments"]["q"] == "}中文");

    Stream cancel("{}");
    cancel.push(R"({"event":"delta","id":"1","name":"run","arguments":"{}"})");
    CHECK(cancel.push(R"({"event":"cancel"})")["ready"].empty());
    CHECK(cancel.push(R"({"event":"finish"})")["error"]["code"] == "closed");
    Stream invalid("{}");
    invalid.push(R"({"event":"delta","id":"1","name":"run","arguments":"{"})");
    CHECK(invalid.push(R"({"event":"finish"})")["error"]["code"] == "format");
    CHECK(invalid.push(R"({"event":"finish"})")["error"]["code"] == "closed");
    Stream limited(R"({"max_bytes":2})");
    CHECK(limited.push(R"({"event":"delta","arguments":"ABC"})")["error"]["code"] == "argument_size");
    Stream duplicate(R"({"incremental":true})");
    duplicate.push(R"({"event":"complete","index":0,"id":"one","name":"f","arguments":{}})");
    CHECK(duplicate.push(
              R"({"event":"complete","index":1,"id":"one","name":"f","arguments":{}})")["error"]
                                                                                       ["code"] ==
          "duplicate_call");
    Stream identity("{}");
    identity.push(R"({"event":"delta","id":"one","name":"f"})");
    CHECK(identity.push(R"({"event":"delta","id":"two"})")["error"]["code"] == "identity");
}

static void local_tools() {
    J q{{"op", "local"},
        {"name", "calculate"},
        {"arguments", {{"expression", "2^3^2 + 5% * 60 - sqrt(64)"}}}};
    CHECK(call(q)["text"] == "507");
    q["arguments"]["expression"] = "-2^2 + abs(-7) + .5e2";
    CHECK(call(q)["value"] == 53);
    q["arguments"]["expression"] = "1 / (3 - 3)";
    error(q, "division_by_zero");
    q["arguments"]["expression"] = "sqrt(-1)";
    error(q, "domain");
    q["arguments"]["expression"] = "system('id')";
    error(q, "expression");
    q["arguments"]["expression"] = S(128, '(') + "1" + S(128, ')');
    error(q, "complexity");
    q["name"] = "document_find";
    q["arguments"] = {{"text", S(1500, 'z') + "\n项目清单：银杏库存 173 件。\n" + S(1600, 'y')},
                      {"query", "银杏库存"}};
    CHECK(call(q)["text"].get<S>().find("173") != S::npos);
    q["arguments"]["query"] = "unrelated";
    CHECK(call(q)["passages"].empty());
    q["arguments"] = {
        {"html", "<head><title>Title</title></head><main><nav>Hidden</nav><h2>Summary</h2><p>Hello "
                 "&amp; &#x4E16;&#30028;!</p><script>private()</script></main>"}};
    q["name"] = "page_read";
    auto text = call(q);
    CHECK(text["text"] == "Summary\nHello & 世界!" && !text["truncated"].get<bool>());
    q["max_bytes"] = 128;
    q["arguments"]["html"] = S(127, 'a') + "中文";
    CHECK(call(q)["text"] == S(127, 'a') && call(q)["truncated"].get<bool>());
}

int main() {
    local_tools();
    boundary();
    selection();
    builtin_intents();
    validation();
    mcp_requests();
    mcp_replies();
    incremental();
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i)
        threads.emplace_back([] {
            for (int j = 0; j < 12; ++j)
                incremental();
        });
    for (auto &t : threads)
        t.join();
    std::cout << checks << " tool checks passed\n";
}
