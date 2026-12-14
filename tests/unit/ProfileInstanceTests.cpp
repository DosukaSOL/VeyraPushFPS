// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../apps/veyra-qml/ProfileInstance.h"
#include <QCoreApplication>
#include <QDir>
#include <QTemporaryDir>
#include <iostream>

int main(int argc, char** argv) {
    using namespace veyra::ui;
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    if (!tmp.isValid()) return 1;
    const QString profile = tmp.path();
    const QString file = QStringLiteral("带 空格/My clip.mp4");
    const auto launch = mediaLaunch({file}, profile);
    if (launch.kind != MediaLaunch::Normal || launch.target != QDir::current().absoluteFilePath(file)) return 2;
    if (mediaLaunch({"--data-dir"}, profile).kind != MediaLaunch::Invalid ||
        mediaLaunch({"--safe-mode"}, profile).kind != MediaLaunch::Special ||
        mediaLaunch({"frameinput:test"}, profile).kind != MediaLaunch::Special ||
        mediaLaunch({"--capture-query-worker", "0"}, profile).kind != MediaLaunch::Special) return 3;
    const auto protocol = mediaLaunch({"veyra://play?url=https%3A%2F%2Fexample.invalid%2Fclip"}, profile);
    if (protocol.target != "https://example.invalid/clip") return 4;
    ProfileInstance owner, peer, second, waiting;
    const auto same = mediaLaunch({"--data-dir", profile.toUpper() + "/./", file}, QString{});
    if (owner.acquire(launch) != ProfileInstance::Owner ||
        waiting.acquire(same, 1) != ProfileInstance::Busy) return 5;
    if (second.acquire(mediaLaunch({}, profile + "/other")) != ProfileInstance::Owner) return 6;
    QString received;
    bool busy = false;
    if (!owner.listen([&](const QString& path) { if (busy) return false; received = path; return true; })) return 7;
    if (peer.acquire(same) != ProfileInstance::Forwarded || received != launch.target) return 8;
    if (peer.acquire(protocol) != ProfileInstance::Forwarded || received != protocol.target) return 9;
    busy = true;
    if (peer.acquire(same) != ProfileInstance::Busy || received != protocol.target) return 10;
    std::cout << "PASS profile identity, isolated launches, CLI validation, Unicode handoff, protocol and busy owner\n";
}
