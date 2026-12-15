// SPDX-License-Identifier: GPL-3.0-or-later
// Profile key, launch target and WM_COPYDATA adapted from Likely7/Veyra-NRVideo.
#include "ProfileInstance.h"
#include <QCryptographicHash>
#include <QDir>
#include <QUrl>
#include <QUrlQuery>
#include <filesystem>
#include <utility>

namespace veyra::ui {
namespace {
constexpr wchar_t windowClass[] = L"VeyraPushFPS.MediaLaunch.1";
constexpr ULONG_PTR launchMessage = 0x50464D31;
constexpr qsizetype maxChars = 32767;

std::wstring profileKey(const QString& profile) {
    std::error_code ec;
    auto absolute = std::filesystem::absolute(profile.toStdWString(), ec);
    if (ec) return {};
    auto canonical = std::filesystem::weakly_canonical(absolute, ec);
    auto normalized = (ec ? absolute.lexically_normal() : canonical).make_preferred();
    if (normalized.filename().empty() && normalized != normalized.root_path()) normalized = normalized.parent_path();
    const auto bytes = QString::fromStdWString(normalized.wstring()).toCaseFolded().toUtf8();
    const auto hash = QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
    return L"Local\\VeyraPushFPS.Profile." + QString::fromLatin1(hash).toStdWString();
}
bool validTarget(const QString& target) {
    if (target.size() > maxChars || target.contains(QChar(u'\0'))) return false;
    if (target.isEmpty() || QDir::isAbsolutePath(target)) return true;
    const QUrl url(target);
    return url.isValid() && !url.host().isEmpty() &&
           (url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https"));
}
}

MediaLaunch mediaLaunch(const QStringList& arguments, const QString& defaultProfile) {
    MediaLaunch request{MediaLaunch::Normal, defaultProfile, {}};
    bool selected = false;
    for (qsizetype i = 0; i < arguments.size(); ++i) {
        const auto& value = arguments.at(i);
        if (value == QStringLiteral("--data-dir")) {
            if (selected || ++i >= arguments.size() || arguments.at(i).trimmed().isEmpty() || arguments.at(i).startsWith('-'))
                return {MediaLaunch::Invalid};
            selected = true;
            request.profile = arguments.at(i);
        } else if (value.startsWith('-') || value.startsWith(QStringLiteral("frameinput:"))) {
            // Leave diagnostics, safe mode, export helpers and frame input to the existing launcher.
            return {MediaLaunch::Special};
        } else {
            if (!request.target.isEmpty() || value.trimmed().isEmpty()) return {MediaLaunch::Invalid};
            QString target = value;
            if (target.startsWith(QStringLiteral("veyra://"), Qt::CaseInsensitive)) {
                target = QUrlQuery(QUrl(target).query()).queryItemValue(QStringLiteral("url"), QUrl::FullyDecoded);
                if (target.isEmpty() || QDir::isAbsolutePath(target)) return {MediaLaunch::Invalid};
            } else if (QUrl(target).isLocalFile()) {
                target = QUrl(target).toLocalFile();
            } else if (target.indexOf(':') < 2) {
                target = QDir::cleanPath(QDir::current().absoluteFilePath(target));
            } else if (!validTarget(target)) {
                return {MediaLaunch::Special};
            }
            if (!validTarget(target) || target.isEmpty()) return {MediaLaunch::Invalid};
            request.target = target;
        }
    }
    return request;
}

ProfileInstance::~ProfileInstance() {
    stopListening();
    if (mutex_) CloseHandle(mutex_);
}

ProfileInstance::Result ProfileInstance::acquire(const MediaLaunch& request, DWORD waitMs) {
    key_ = profileKey(request.profile);
    if (key_.empty() || request.kind != MediaLaunch::Normal || !validTarget(request.target)) return Unavailable;
    const auto deadline = GetTickCount64() + waitMs;
    for (;;) {
        // The handle lifetime is the ownership lease. Drop duplicate handles during
        // a pending handoff so the object can disappear if the first launcher exits.
        HANDLE handle = CreateMutexW(nullptr, FALSE, key_.c_str());
        if (!handle) return Unavailable;
        if (GetLastError() != ERROR_ALREADY_EXISTS) { mutex_ = handle; return Owner; }
        CloseHandle(handle);
        if (const HWND owner = FindWindowExW(HWND_MESSAGE, nullptr, windowClass, key_.c_str())) {
            DWORD pid = 0;
            GetWindowThreadProcessId(owner, &pid);
            if (pid) AllowSetForegroundWindow(pid);
            auto target = request.target.toStdWString();
            COPYDATASTRUCT data{launchMessage, DWORD(target.size() * sizeof(wchar_t)), target.data()};
            DWORD_PTR reply = 0;
            if (SendMessageTimeoutW(owner, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&data),
                                    SMTO_BLOCK | SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT, 3000, &reply)
                && reply == launchMessage) return Forwarded;
            return Busy;
        }
        if (GetTickCount64() >= deadline) return Busy;
        Sleep(40);
    }
}

bool ProfileInstance::listen(std::function<bool(const QString&)> onLaunch) {
    if (!mutex_ || window_ || !onLaunch) return false;
    WNDCLASSW wc{};
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = windowClass;
    wc.lpfnWndProc = &ProfileInstance::receive;
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    onLaunch_ = std::move(onLaunch);
    window_ = CreateWindowExW(0, windowClass, key_.c_str(), 0, 0, 0, 0, 0,
                              HWND_MESSAGE, nullptr, wc.hInstance, this);
    return window_ != nullptr;
}

void ProfileInstance::stopListening() {
    if (window_) DestroyWindow(std::exchange(window_, nullptr));
    onLaunch_ = {};
}

LRESULT CALLBACK ProfileInstance::receive(HWND hwnd, UINT message, WPARAM sender, LPARAM argument) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(argument);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    if (message != WM_COPYDATA) return DefWindowProcW(hwnd, message, sender, argument);
    const auto* self = reinterpret_cast<const ProfileInstance*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    const auto* data = reinterpret_cast<const COPYDATASTRUCT*>(argument);
    if (!self || !self->onLaunch_ || !data || data->dwData != launchMessage ||
        data->cbData > maxChars * sizeof(wchar_t) || data->cbData % sizeof(wchar_t) ||
        (data->cbData && !data->lpData)) return 0;
    const auto target = data->cbData
        ? QString::fromWCharArray(static_cast<const wchar_t*>(data->lpData), data->cbData / sizeof(wchar_t))
        : QString{};
    return validTarget(target) && self->onLaunch_(target) ? launchMessage : 0;
}
} // namespace veyra::ui
