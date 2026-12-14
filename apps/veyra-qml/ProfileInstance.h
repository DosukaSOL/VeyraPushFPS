#pragma once
// Adapted from Veyra's LauncherInstance / ProfileInstance (GPL-3.0).
#include <QStringList>
#include <windows.h>
#include <functional>

namespace veyra::ui {
struct MediaLaunch {
    enum Kind { Normal, Special, Invalid } kind = Normal;
    QString profile;
    QString target;
};
MediaLaunch mediaLaunch(const QStringList& arguments, const QString& defaultProfile);

// Only normal launches participate. A private Win32 message window survives changes
// to the Qt window's HWND and carries one media target, never arbitrary command lines.
class ProfileInstance {
public:
    enum Result { Owner, Forwarded, Busy, Unavailable };
    ProfileInstance() = default;
    ProfileInstance(const ProfileInstance&) = delete;
    ProfileInstance& operator=(const ProfileInstance&) = delete;
    ~ProfileInstance();
    Result acquire(const MediaLaunch& request, DWORD waitMs = 5000);
    bool listen(std::function<bool(const QString&)> onLaunch);
    void stopListening();
private:
    static LRESULT CALLBACK receive(HWND, UINT, WPARAM, LPARAM);
    HANDLE mutex_ = nullptr;
    HWND window_ = nullptr;
    std::wstring key_;
    std::function<bool(const QString&)> onLaunch_;
};
} // namespace veyra::ui
