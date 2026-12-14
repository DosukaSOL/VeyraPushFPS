#include "CaptureDriverWorker.h"
#include <chrono>
#include <future>
#include <iostream>

using namespace std::chrono_literals;
using veyra::engine::CaptureDriverWorker;

int main() {
    auto started = std::make_shared<std::promise<void>>();
    auto ready = started->get_future();
    std::promise<void> unblock;
    auto returnFromDriver = unblock.get_future().share();
    auto returned = std::make_shared<std::promise<void>>();
    auto done = returned->get_future();
    auto worker = std::make_unique<CaptureDriverWorker>();
    const auto ok = [](auto&) { return true; };
    if (!worker->submit(ok) || !worker->waitForResult(5s) ||
        !worker->takeResult().value_or(false)) return 1;
    if (!worker->submit([=](auto&) {
        started->set_value();
        returnFromDriver.wait();
        returned->set_value();
        return true;
    }) || ready.wait_for(5s) != std::future_status::ready) return 2;
    if (worker->submit(ok) || worker->takeResult(10ms)) return 3;
    auto start = std::chrono::steady_clock::now();
    worker->close();
    if (worker->submit(ok) || worker->waitClosed(10ms)) return 4;
    worker.reset(); // the driver is still blocked
    if (std::chrono::steady_clock::now() - start > 1500ms) return 5;
    unblock.set_value();
    if (done.wait_for(2s) != std::future_status::ready) return 6;
    CaptureDriverWorker next;
    if (!next.submit(ok) || !next.takeResult(5s).value_or(false)) return 7;
    next.close();
    if (!next.waitClosed(5s)) return 8;
    std::cout << "Driver result, busy exclusion, bounded stop, late return and retry passed.\n";
    return 0;
}
