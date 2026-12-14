#include "veyra/ui/PlaylistModel.h"
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QDragMoveEvent>
#include <QFile>
#include <QFileInfo>
#include <QApplication>
#include <QWindow>
#include <filesystem>
#include "veyra/ui/QmlPlayerBridge.h"
#include "veyra/engine/EngineController.h"
#include <QMimeData>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <QUrl>
#include <cstdio>
#include <memory>

namespace {
int assertions = 0, failures = 0;
QStringList warnings;
void messages(QtMsgType type, const QMessageLogContext&, const QString& message) {
    // The headless platform cannot raise native windows. Keep reporting that
    // platform diagnostic without classifying it as a QML binding failure.
    const bool offscreenRaise = type == QtWarningMsg && QGuiApplication::platformName() == QStringLiteral("offscreen")
        && message == QStringLiteral("This plugin does not support raise()");
    if (!offscreenRaise && (type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg)) warnings << message;
    std::fprintf(stderr, "%s\n", message.toUtf8().constData());
}
void check(bool condition, const char* message) {
    ++assertions; std::printf("%s %s\n", condition ? "PASS" : "FAIL", message);
    if (!condition) ++failures;
}
QQuickItem* find(QQuickItem* item, const QString& name) {
    if (item->objectName() == name) return item;
    for (auto* child : item->childItems()) if (auto* found = find(child, name)) return found;
    return nullptr;
}
QPoint point(QQuickItem* item) { return item->mapToScene(QPointF(item->width()/2, item->height()/2)).toPoint(); }
bool click(QQuickWindow* win, const char* name, bool twice = false) {
    auto* item = find(win->contentItem(), QString::fromUtf8(name));
    if (!item) { check(false, name); return false; }
    if (twice) QTest::mouseDClick(win, Qt::LeftButton, Qt::NoModifier, point(item));
    else QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, point(item));
    QTest::qWait(80); return true;
}
void dropUrls(QQuickWindow* win, const QList<QUrl>& urls) {
    QMimeData mime; mime.setUrls(urls);
    QDragEnterEvent enter(QPoint(180, 240), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(win, &enter);
    check(enter.isAccepted(), "native URL drag accepted");
    QDragMoveEvent move(QPoint(180, 240), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(win, &move);
    QDropEvent event(QPointF(180, 240), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(win, &event);
    check(event.isAccepted(), "native URL drop accepted");
}
void drop(QQuickWindow* win, const QString& path) { dropUrls(win, {QUrl::fromLocalFile(path)}); }

int runM3uE2e(const QString& profile, const QString& iptvUrl, const QString& hlsUrl) {
    if (!QDir::isAbsolutePath(profile)) return 2;
    QDir().mkpath(profile);
    QWindow video;
    video.resize(320, 180);
    video.show();
    check(QTest::qWaitForWindowExposed(&video), "m3u e2e video surface exposed");
    veyra::engine::EngineController engine;
    veyra::ui::QmlPlayerBridge bridge(engine, std::filesystem::path(profile.toStdWString()));
    bridge.attachVideoWindow(video.winId());
    bridge.setMuted(true);
    bridge.setPreference("decode", "software");
    auto* playlist = qobject_cast<veyra::ui::PlaylistModel*>(bridge.playlist());
    check(playlist != nullptr, "bridge exposes PlaylistModel");
    if (!playlist) return 1;

    const auto waitPresented = [&](uint64_t prevSession) {
        return QTest::qWaitFor([&] {
            const auto snap = engine.snapshot();
            return snap.sessionId != prevSession && snap.metrics.flow.counters.realPresented >= 10 && !snap.failed;
        }, 15000);
    };

    // 1. Open remote IPTV M3U8 via openNetworkAddress -> auto-detects ChannelPlaylist,
    //    imports 2 channels with groups + custom headers, auto-plays channel 1 (which requires headers!).
    auto prev = engine.snapshot().sessionId;
    check(bridge.openNetworkAddress(iptvUrl), "openNetworkAddress accepts IPTV M3U8 URL");
    check(QTest::qWaitFor([&] { return !bridge.m3uBusy() && playlist->count() == 2; }, 10000),
          "IPTV M3U8 downloads and imports 2 channels");
    check(playlist->groups().contains(QString::fromUtf8("4K 超清")), "IPTV group-title imported");
    check(playlist->m3uSourceCount() == 1, "IPTV remote source registered");
    check(waitPresented(prev), "channel 1 with required User-Agent/Referer headers plays and presents >= 10 frames");
    check(bridge.sourceName().contains(QStringLiteral("CCTV-4K")), "sourceName shows IPTV channel title");
    check(bridge.sourceKind() == QLatin1String("url"), "sourceKind is url during IPTV playback");

    // 2. Zap to channel 2 via playlist->next().
    prev = engine.snapshot().sessionId;
    check(playlist->next(), "playlist->next() zaps to next IPTV channel");
    check(waitPresented(prev), "channel 2 plays and presents >= 10 frames");
    check(bridge.sourceName().contains(QStringLiteral("Sports-HD")), "sourceName updates to channel 2 title");

    // 3. Open HLS media playlist (.m3u8 with #EXT-X-TARGETDURATION) -> must NOT import into IPTV channels,
    //    and must play directly via FFmpeg without leaking channel 1's custom headers!
    const int countBeforeHls = playlist->count();
    prev = engine.snapshot().sessionId;
    check(bridge.openNetworkAddress(hlsUrl), "openNetworkAddress accepts HLS .m3u8 stream URL");
    check(waitPresented(prev), "HLS .m3u8 media stream plays directly and presents >= 10 frames");
    check(playlist->m3uSourceCount() == 1, "HLS media stream is not registered as an IPTV M3U source");
    check(playlist->count() <= countBeforeHls + 1, "HLS stream does not explode segments into playlist rows");

    bridge.stopPlayback();
    std::printf("%s m3u e2e checks=%d failures=%d\n", failures ? "FAIL" : "PASS", assertions, failures);
    return failures ? 1 : 0;
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    qInstallMessageHandler(messages);
    const bool m3uE2e = argc == 5 && QByteArray(argv[2]) == "--m3u-e2e";
    if (argc != 2 && !m3uE2e) return 2;
    const auto path = QString::fromLocal8Bit(argv[1]);
    if (!QDir::isAbsolutePath(path) || QFileInfo::exists(path)) return 2;
    QDir().mkpath(path);
    if (m3uE2e) return runM3uE2e(path, QString::fromLocal8Bit(argv[3]), QString::fromLocal8Bit(argv[4]));
    for (int i = 1; i <= 12; ++i) { QFile f(path + QString("/file%1.mp4").arg(i)); f.open(QIODevice::WriteOnly); f.write("metadata fixture"); }
    veyra::ui::PlaylistModel model;
    model.addPaths({path});
    for (int i = 0; i < 200 && model.busy(); ++i) QTest::qWait(10);
    check(model.count() == 12 && !model.busy(), "production model ready");
    const QString playing = model.pathAt(0);
    model.setPlayback(playing, "playing");
    QString requested;
    QObject::connect(&model, &veyra::ui::PlaylistModel::playRequested, [&](const auto& selected) { requested = selected; });
    QQmlEngine engine;
    engine.addImportPath(QString::fromUtf8(VEYRA_QML_DIR));
    engine.rootContext()->setContextProperty("testPlaylist", &model);
    QQmlComponent component(&engine);
    component.setData("import QtQuick\nimport Veyra\nWindow { id: owner; x: 40; y: 40; width: 800; height: 500; visible: true; PlaylistWindow { owner: owner; playlist: testPlaylist } }", QUrl());
    std::unique_ptr<QObject> object(component.create());
    if (!object) { std::fprintf(stderr, "%s\n", component.errorString().toUtf8().constData()); return 1; }
    auto* owner = qobject_cast<QQuickWindow*>(object.get());
    auto* win = object->findChild<QQuickWindow*>("playlistWindow");
    check(win && owner && win->transientParent() == owner, "independent window belongs to player");
    if (!win) return 1;
    QMetaObject::invokeMethod(win, "open");
    check(QTest::qWaitForWindowExposed(win), "playlist window opens");
    QTest::qWait(250);
    auto* badge = find(win->contentItem(), "playlist-state-0");
    check(badge && badge->property("text").toString() == QString::fromUtf8("正在播放"), "real model state shown in row");
    auto* grip = find(win->contentItem(), "playlist-grip-0");
    auto* row2 = find(win->contentItem(), "playlist-row-2");
    if (grip && row2) {
        const auto first = point(grip), destination = QPoint(first.x(), point(row2).y());
        QTest::mousePress(win, Qt::LeftButton, Qt::NoModifier, first);
        QTest::mouseMove(win, destination, 100);
        QTest::mouseRelease(win, Qt::LeftButton, Qt::NoModifier, destination);
        QTest::qWait(100);
        check(model.currentIndex() == 2 && model.pathAt(2) == playing, "mouse drag reorders while current file follows");
    } else check(false, "visible drag handles");
    model.setPlayback(playing, "paused"); QTest::qWait(50);
    badge = find(win->contentItem(), "playlist-state-2");
    check(badge && badge->property("text").toString() == QString::fromUtf8("已暂停"), "paused badge changes without replacing playlist");
    click(win, "playlist-select-1", true);
    check(veyra::ui::PlaylistModel::normalizedPath(requested) == model.pathAt(1), "double click emits playback request");
    const auto removed = model.pathAt(1); click(win, "playlist-remove-1");
    check(model.count() == 11 && QFileInfo::exists(removed), "remove button only removes list item");
    requested.clear();
    QDir().mkpath(path + "/追加"); QFile extra(path + "/追加/added.mkv"); extra.open(QIODevice::WriteOnly); extra.write("new"); extra.close();
    drop(win, path + "/追加");
    QTest::qWait(20);
    for (int i = 0; i < 200 && model.busy(); ++i) QTest::qWait(10);
    std::printf("DROP count=%d current=%d requested=%s status=%s\n", model.count(), model.currentIndex(), requested.toUtf8().constData(), model.status().toUtf8().constData());
    check(model.count() == 12 && requested.isEmpty() && model.pathAt(model.currentIndex()) == playing, "folder drop appends while playback selection stays");
    QDir().mkpath(path + "/outside");
    for (const auto& name : {"one.mp4", "two.mkv", "three.mp4"}) {
        QFile file(path + "/outside/" + name); file.open(QIODevice::WriteOnly); file.write("file drop fixture");
    }
    dropUrls(win, {QUrl::fromLocalFile(path + "/outside/one.mp4"), QUrl::fromLocalFile(path + "/outside/two.mkv")});
    QTest::qWait(20); for (int i = 0; i < 200 && model.busy(); ++i) QTest::qWait(10);
    check(model.count() == 14 && requested.isEmpty(), "multiple files from another folder append without playback");
    drop(win, path + "/outside/three.mp4");
    QTest::qWait(20); for (int i = 0; i < 200 && model.busy(); ++i) QTest::qWait(10);
    check(model.count() == 15 && requested.isEmpty(), "single file drop in playlist appends instead of switching video");
    // Drop a real local .m3u8 IPTV playlist onto PlaylistWindow and verify groups + channels appear cleanly.
    {
        QFile m3u(path + "/channels.m3u8");
        check(m3u.open(QIODevice::WriteOnly), "create local m3u8 drop fixture");
        m3u.write("#EXTM3U\n"
                  "#EXTINF:-1 group-title=\"4K\",CCTV-4K\n"
                  "http://iptv.example.invalid/cctv4k.ts\n"
                  "#EXTINF:-1 group-title=\"新闻\",CCTV-13\n"
                  "http://iptv.example.invalid/cctv13.ts\n");
        m3u.close();
        drop(win, path + "/channels.m3u8");
        QTest::qWait(20); for (int i = 0; i < 200 && model.busy(); ++i) QTest::qWait(10);
        check(model.count() == 17 && model.groups().size() == 2 && model.m3uSourceCount() == 1 && requested.isEmpty(),
              "dropping a local .m3u8 appends channels and groups without interrupting playback");
        auto* groupBar = find(win->contentItem(), "playlist-group-bar");
        check(groupBar && groupBar->isVisible(), "group filter bar becomes visible after M3U8 drop");
        model.removeM3uSource(veyra::ui::PlaylistModel::m3uSourceIdFor(path + "/channels.m3u8", false));
        QTest::qWait(30);
        check(model.count() == 15 && model.groups().isEmpty(), "removing M3U source restores previous playlist rows");
    }
    // A spacing gap is not the beginning/end of the playlist. Drag a lower
    // row into a gap in the middle, where indexAt alone returns -1.
    auto* movedGrip = find(win->contentItem(), "playlist-grip-3");
    auto* firstRow = find(win->contentItem(), "playlist-row-1");
    if (movedGrip && firstRow) {
        const auto source = model.pathAt(3);
        const auto first = point(movedGrip);
        const auto gap = firstRow->mapToScene(QPointF(firstRow->width()/2, firstRow->height()+2)).toPoint();
        QTest::mousePress(win, Qt::LeftButton, Qt::NoModifier, first);
        QTest::mouseMove(win, QPoint(first.x(), gap.y()), 100);
        QTest::mouseRelease(win, Qt::LeftButton, Qt::NoModifier, QPoint(first.x(), gap.y()));
        QTest::qWait(80);
        check(model.pathAt(1) == source && model.pathAt(model.currentIndex()) == playing, "drop in row spacing stays near the drop instead of jumping to an end");
    } else check(false, "visible handles for gap reorder");
    auto* list = find(win->contentItem(), "playlist-list");
    win->resize(620, 480); win->setPosition(win->x() + 25, win->y() + 30); QTest::qWait(100);
    check(win->width() == 620 && win->height() == 480 && list && list->width() > 560, "resized layout adapts without clipping controls");
    check(find(win->contentItem(), "playlist-title-drag") && find(win->contentItem(), "playlist-resize-10"), "system move and corner resize input handles exist");
    click(win, "playlist-close");
    check(!win->isVisible() && owner->isVisible(), "close hides playlist without closing player");
    QMetaObject::invokeMethod(win, "open"); QTest::qWait(100);
    check(win->isVisible() && win->width() == 620 && win->height() == 480, "reopen preserves window size");
    check(warnings.isEmpty(), "no QML binding/import/runtime warnings");
    win->grabWindow().save(path + "/playlist.png");
    owner->close(); QTest::qWait(100);
    check(!win->isVisible(), "closing owner also hides playlist");
    std::printf("%s playlist window assertions=%d\n", failures ? "FAIL" : "PASS", assertions);
    return failures ? 1 : 0;
}
