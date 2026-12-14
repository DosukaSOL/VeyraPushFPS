#include "veyra/ui/CaptureProbe.h"
#include "veyra/Log.h"
#include <QCoreApplication>
#include <windows.h>
#include <cstring>
#include <iostream>

int main(int argc, char** argv) {
    using namespace veyra::ui;
    if (argc >= 4 && std::strcmp(argv[1], "--capture-query-worker") == 0) {
        if (std::strcmp(argv[3], "crash") == 0) return 23;
        if (std::strcmp(argv[3], "stuck") == 0) Sleep(30000);
        if (std::strcmp(argv[3], "corrupt") == 0) {
            DWORD n=0;
            WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), "bogus", 5, &n, nullptr);
            return 0;
        }
        veyra::Logger::instance().setConsoleEnabled(false);
        // An empty path is rejected before a COM filter can be opened.
        return captureProbeMain(argc, argv);
    }
    QCoreApplication app(argc, argv);
    const auto exe=app.applicationFilePath();
    auto probe=[&](const wchar_t* path) { return runCaptureProbe(exe,probeSeparateAudio,path); };
    if (FAILED(probe(L"").info.code)) return 1;
    if (probe(L"crash").info.stage!=L"Capture probe exit 23") return 2;
    if (probe(L"corrupt").info.stage!=L"Capture probe response") return 3;
    if (probe(L"stuck").info.code!=HRESULT_FROM_WIN32(ERROR_TIMEOUT)) return 4;
    if (FAILED(probe(L"").info.code)) return 5;
    std::cout<<"Capture probe response, child failure, malformed data, timeout and retry passed.\n";
    return 0;
}
