// SPDX-License-Identifier: MIT
// Time the complete C call, including request parsing and result allocation.
#include <vey/tools.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using J = nlohmann::json;
using Clock = std::chrono::steady_clock;

int main() {
    char *memory = vey_tools("{\"op\":\"catalog\"}");
    if (!memory) return 1;
    const J catalog = J::parse(memory).at("tools");
    vey_tools_free(memory);
    const std::string text = "Create a still illustration and a silent video, each with a red boat.";
    for (int shape = 0; shape < 4; ++shape) {
        std::array<std::string,2> bodies;
        for (int mode = 0; mode < 2; ++mode) {
            std::string query = text;
            if (shape == 1) query = "请先查一下开馆时间，再生成一幅雨天的水彩插画。";
            if (shape == 2) query = std::string(4096, 'a');
            if (shape == 3) {
                query.clear();
                for (int i = 0; i < 1024; ++i) query += "句 ";
            }
            J request={{"op","select"},{"query",query},{"limit",10},{"tools",catalog}};
            if (mode) request["builtin_intents"]=true;
            bodies[mode]=request.dump();
        }
        std::array<std::vector<double>,2> samples;
        for (int n = 0; n < 2048; ++n) {
            for (int slot = 0; slot < 2; ++slot) {
                const int mode = (n+slot)%2;
                auto start = Clock::now();
                auto *value = vey_tools(bodies[mode].c_str());
                if (!value || !std::strstr(value, "\"ok\":true")) return 2;
                vey_tools_free(value);
                auto stop = Clock::now();
                if (n >= 48) samples[mode].push_back(std::chrono::duration<double,std::micro>(stop-start).count());
            }
        }
        for (int i=0;i<2;++i) {
            auto &run=samples[i];
            std::sort(run.begin(),run.end());
            std::cout << shape << '\t' << i << '\t' << run.size() << '\t' << run[999] << '\t' << run[1899] << '\n';
        }
    }
}
