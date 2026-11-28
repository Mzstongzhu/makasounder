#pragma once

#include <string>
#include <vector>

namespace mk {

struct LyricVersion {
    std::wstring id;
    std::wstring track;
    std::wstring author;
    int likes = 0;
    long long created = 0;
};

}  // namespace mk
