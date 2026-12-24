// SPDX-License-Identifier: MIT
#pragma once

#include <initializer_list>
#include <string>
#include <string_view>

namespace vey_tools_detail {

// An optional local hint for the host's own catalog. It never validates a
// request, determines permissions or changes an external server's binding.
struct BuiltinIntents {
    bool image = false;
    bool video = false;
    bool web = false;
    bool page = false;

    using Text = std::string_view;
    using Group = std::initializer_list<Text>;

    static bool ascii_word(char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
    }

    // Keep word boundaries for English, and literal phrases for unsegmented
    // Chinese and Japanese. The caller has already bounded and lowercased text.
    static bool any(Text s, Group values) {
        for (auto value : values) {
            for (size_t from = 0; from < s.size();) {
                auto i = s.find(value, from);
                if (i == Text::npos) break;
                auto after = i + value.size();
                if ((!ascii_word(value.front()) || i == 0 || !ascii_word(s[i - 1])) &&
                    (!ascii_word(value.back()) || after == s.size() || !ascii_word(s[after])))
                    return true;
                from = i + 1;
            }
        }
        return false;
    }

    // A URL can contain e.g. /video/make. Never treat its path as an action.
    static bool remove_links(std::string &s) {
        bool found = false;
        size_t from = 0;
        for (;;) {
            auto begin = s.find("https://", from);
            if (begin == Text::npos) return found;
            auto end = begin + 8;
            while (end < s.size()) {
                unsigned char c = static_cast<unsigned char>(s[end]);
                if (c <= 32 || c >= 127 || c == '"' || c == '<' || c == '>') break;
                ++end;
            }
            if (end > begin + 8) found = true;
            for (auto i = begin; i < end; ++i) s[i] = ' ';
            from = end;
        }
    }

    explicit BuiltinIntents(const std::string &query) {
        if (query.empty()) return;
        std::string s = query;
        const bool link = remove_links(s);
        for (char &c : s)
            if (c == '\r' || c == '\n' || c == '\t' || c == '-') c = ' ';
        auto has = [&](Group words) { return any(s, words); };

        // Prefer the requested action over the subject being discussed.
        const bool offline = has({"no web", "no browsing", "without browsing", "offline only",
            "do not search", "don't search", "do not browse", "don't browse", "without searching",
            "不要联网", "不必联网", "不联网", "无需联网", "不要搜索", "不要上网", "不用上网",
            "不要访问", "仅用本地", "オフライン", "検索せず", "検索しない", "検索不要", "ネットは使わ"});
        const bool search_help = has({"how to search", "how do i search", "search tips", "search box", "search button", "search bar",
            "search query", "search terms", "search syntax", "how does search", "explain search", "how can i search", "example search",
            "搜索功能", "如何搜索", "怎么搜索", "怎样搜索", "搜索技巧", "检索式", "搜索词", "搜索框", "搜索栏", "搜索按钮",
            "検索方法", "検索の仕方", "検索するには", "検索キーワード", "検索語", "検索のコツ"});
        const bool local = has({"my notes", "my files", "our documents", "my calendar", "my emails",
            "local files", "saved notes", "this conversation", "our chat", "attached document",
            "我的日历", "我的日程", "我的笔记", "本地文件", "这段对话", "聊天记录", "知识库",
            "予定表", "カレンダー", "自分のメモ", "ローカル", "この会話", "添付文書"});
        const bool online = has({"search the web", "on the web", "look online", "online for", "online sources",
            "find online", "check online", "web search", "search online", "search engine results",
            "look it up", "current information", "look on the internet", "official website", "official site", "official sources", "public sources",
            "联网", "上网", "网上", "网络搜索", "网搜", "官方网站", "官网", "公开资料", "全网",
            "ウェブ", "ネットで", "ネット上", "公式サイト", "公式ページ", "インターネット"});
        const bool lookup = has({"search", "browse", "look up", "check the latest", "news", "sources",
            "current price", "current status", "latest", "up to date", "weather forecast", "weather today", "weather tomorrow", "today's headlines", "today’s headlines", "current opening hours", "available now",
            "as of today", "currently open", "opening hours", "查一下", "查一查", "查下", "帮我查",
            "搜一下", "搜一搜", "帮我搜", "查查", "搜搜", "网查", "搜索", "检索", "最新", "新闻", "实时", "今天的天气", "今日天气", "天气预报", "今天气温", "明天天气", "今天的",
            "现在的", "现行", "近期发布", "开放时间", "营业时间", "汇率", "票价", "調べて", "調べても",
            "調べたい", "検索", "ニュース", "直近の", "最新", "今の", "現在の", "今日の天気", "営業時間"});
        const bool read = has({"read this page", "read the page", "open the link", "this link",
            "the link above", "linked article", "this url", "this website", "read the article",
            "读这个链接", "打开链接", "这个网页", "这个网址", "上面的链接", "读取页面", "链接内容",
            "このリンク", "上のリンク", "リンク先", "このページ", "このサイト", "記事を読", "このurl", "リンクを読"});
        if (!offline && !search_help) {
            page = link || read || has({"page_read"});
            web = has({"web_search"}) || ((!local || online) && (lookup || online));
            // A supplied URL alone needs a reader. Do not turn a recency word in
            // the same question into a second trip to a search provider.
            if (page && !online && !has({"web_search", "search", "other sources", "搜索", "另查",
                                        "搜一下", "検索", "他の情報源"}))
                web = false;
        }

        const bool text_only = has({"text only", "just text", "just the wording", "in words only",
            "prompt only", "only a prompt", "write a prompt", "draft a prompt", "rewrite the prompt",
            "critique", "no images or video", "how do i", "how to", "explain",
            "what is", "what's the difference", "why does", "describe this", "describe the image",
            "image recognition", "draw conclusions", "draw a conclusion", "explain how",
            "image processing", "image size", "video codec", "video compression", "compress a video", "video script", "script for", "caption for",
            "troubleshoot", "debug", "translate", "prompt for", "suggest a prompt", "prompt about",
            "只用文字", "用文字描述", "只要文字", "仅文字", "只写", "只需要文字", "只给文字",
            "提示词", "提示语", "描述这", "写一段", "仅需文本", "提示文", "修改建议", "文案", "脚本", "怎么做", "怎样", "如何", "解释",
            "区别", "点评", "评价一下", "分析这", "识别这", "翻译", "支持生成", "只需描述",
            "文章だけ", "文章にまとめ", "文章で説明", "文字だけ", "テキストのみ", "テキストだけ",
            "書き方", "説明文", "プロンプト", "添削", "台本", "やり方", "方法", "解説", "翻訳",
            "教えて", "違い", "可能ですか", "感想", "アドバイス", "描かなくて"});
        if (text_only) return;

        bool still = has({"image", "images", "picture", "pictures", "illustration", "poster",
            "painting", "watercolor", "watercolour", "portrait", "a still", "one still", "photo", "photograph",
            "sketch", "artwork", "logo", "wallpaper", "icon", "postcard", "drawing", "thumbnail",
            "cover art", "book cover", "graphic", "visual", "banner", "still frame", "flyer", "landscape art", "line art",
            "静态图", "静物画", "静帧", "静止画", "静态插画", "配图", "风景图", "海报", "插画", "风景画",
            "水彩画", "水墨画", "绘画", "插图", "封面", "壁纸", "头像", "图标", "明信片", "图片",
            "照片", "图像", "一张画", "一张图", "一幅", "画像", "イラスト", "静物画", "水彩", "風景画",
            "一枚絵", "絵を", "の絵", "ポスター", "ポストカード", "写真", "アイコン", "表紙"});
        bool motion = has({"video", "videos", "animation", "animated", "animate", "clip", "movie",
            "silent loop", "short loop", "second loop", "looping", "motion graphic", "moving version", "reel",
            "short film", "gif", "视频", "短片", "短视频", "小动画", "动画", "动图", "动态版", "片段",
            "循环播放", "镜头", "動画", "映像", "アニメーション", "短編", "ムービー", "クリップ",
            "ループ", "動く絵"});
        const bool drawing = has({"draw", "paint", "illustrate", "sketch", "绘制", "绘一", "画个",
            "画一", "画张", "画幅", "帮我画", "出图", "作画", "描いて", "描き", "描け"});
        const bool create = drawing || has({"make", "create", "generate", "design", "render", "produce",
            "animate", "i want", "i need", "i would like", "i'd love", "i'd like", "i’d love", "i’d like",
            "i would love", "give me", "could i have", "can i have", "please send",
            "please", "please illustrate", "prepare", "send me", "build", "制作", "生成", "请做", "做一", "做个", "做两", "帮我做", "设计", "画出",
            "来一", "来张", "来个", "出一", "给我", "想要", "我要", "帮忙做", "请画", "创作", "输出", "做成", "作って", "作成", "生成して",
            "制作して", "作れ", "お願い", "ほしい", "欲しい", "ください", "作りたい", "にして"});
        if (drawing && !motion) still = true;
        if (has({"make it move", "animate this", "animate the", "animate my", "animate a",
                 "这张图做成", "把图片变成", "この画像を動画", "写真を動か"}))
            still = false;
        if (!create || (web && !drawing && !has({"create", "generate", "make", "design", "生成",
                "制作", "设计", "做一", "做个", "创作", "作成", "作って", "描いて"}))) {
            still = false;
            motion = false;
        }
        const bool no_still = has({"no still", "no artwork", "no image", "without an image", "no picture", "no poster",
            "no logo", "no photo", "no illustration", "no static", "no drawing", "no separate image",
            "not a still", "not an image", "not a picture", "skip the picture", "skip the image", "only a video", "video only", "clip only", "just a video",
            "不要图", "不用图", "不要静", "不要画", "无需配图", "不要照片", "不做图片", "不用生成图片",
            "不需要图片", "别画", "也别画", "不画", "不要配图", "只要视频", "只做视频", "只要动画", "动画就好", "只做短片", "画像は不要", "画像はいら",
            "静止画は不要", "絵は不要", "絵はいら", "静止画はいら", "画像なし", "動画だけ", "動画のみ"});
        const bool no_motion = has({"no video", "no animation", "no clip", "without video",
            "without animation", "not a video", "not a clip", "skip the animation", "skip the video", "not animated", "still only", "image only",
            "only a still", "just a still", "no motion", "no moving", "no film", "no animated",
            "不要视频", "不需要视频", "无需视频", "别做视频", "不用视频", "不做视频", "不要短片", "不要做视频", "不要做成视频", "别做动画", "别生成视频",
            "不要动画", "不需要动画", "不要动图", "只要图片", "只要静", "不用做成视频", "動画は不要",
            "動画はいら", "動画なし", "映像は不要", "アニメーションは不要", "画像だけ", "静止画のみ",
            "静止画だけ", "動かさない"});
        image = !no_still && (still || (drawing && no_motion) || has({"image_generate"}));
        video = !no_motion && (motion || has({"video_generate"}));
    }

    int score(Text name, int fallback) const {
        bool offer;
        if (name == "image_generate") offer = image;
        else if (name == "video_generate") offer = video;
        else if (name == "web_search") offer = web;
        else if (name == "page_read") offer = page;
        else return fallback;
        return offer ? 64 + (fallback > 8 ? 8 : fallback) : 0;
    }
};

} // namespace vey_tools_detail
