#include "vey/tools.h"
#include <iostream>
#include <string>

int main() {
    std::string line;
    while (std::getline(std::cin, line)) {
        char *reply = vey_tools(line.c_str());
        if (!reply) return 1;
        std::cout << reply << std::endl;
        vey_tools_free(reply);
    }
}
