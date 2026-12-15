#pragma once
#include <cwctype>
#include <string>
#include <string_view>

namespace veyra::media {
inline bool datagramMediaInput(std::wstring_view path) {
    return path.size() >= 4 && (_wcsnicmp(path.data(), L"rtp:", 4) == 0 ||
                               _wcsnicmp(path.data(), L"udp:", 4) == 0);
}

inline bool networkMediaInput(std::wstring_view path) {
    const auto colon=path.find(L':');
    if(colon==std::wstring_view::npos||colon>5)return false;
    std::wstring scheme(path.substr(0,colon));
    for(auto& ch:scheme)ch=std::towlower(ch);
    return scheme==L"http"||scheme==L"https"||scheme==L"rtsp"||datagramMediaInput(path);
}
} // namespace veyra::media
