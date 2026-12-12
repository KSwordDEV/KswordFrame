#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#undef COLOR_BACKGROUND

#include "../KswordGUI/KWidgets.h"
#include <cstdio>
#include <cstring>

extern HWND fl_win32_xid(const Fl_Window* window);

namespace {
long long PrivateKiB() {
    PROCESS_MEMORY_COUNTERS_EX counters = {};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
        sizeof(counters))) return -1;
    return static_cast<long long>(counters.PrivateUsage / 1024);
}

bool CheckFrame(HWND hwnd, const char* stage) {
    Fl::check();
    Fl::flush();
    RECT frame = {}, client = {};
    if (!GetWindowRect(hwnd, &frame) || !GetClientRect(hwnd, &client)) return false;
    MapWindowPoints(hwnd, nullptr, reinterpret_cast<POINT*>(&client), 2);
    RECT probe = frame;
    SendMessageW(hwnd, WM_NCCALCSIZE, FALSE, reinterpret_cast<LPARAM>(&probe));
    HDC dc = GetWindowDC(hwnd);
    const COLORREF edge = GetPixel(dc, 5, 20);
    const COLORREF accent = GetPixel(dc, 12, 20);
    ReleaseDC(hwnd, dc);
    std::printf("left edge %06lx, caption %06lx\n", edge, accent);
    std::printf("%s: frame %ld x %ld, insets %ld %ld %ld %ld, calculated inset %ld\n",
        stage, frame.right - frame.left, frame.bottom - frame.top,
        client.left - frame.left, client.top - frame.top, frame.right - client.right,
        frame.bottom - client.bottom, probe.left - frame.left);
    return EqualRect(&frame, &client) && EqualRect(&frame, &probe) &&
        edge != CLR_INVALID && edge == accent && GetBValue(edge) > GetRValue(edge);
}
}

int RunMemoryTest() {
    KTable table(0, 0, 640, 400);
    table.end();
    const auto before = PrivateKiB();
    table.set_size(20000, 50);
    const auto empty = PrivateKiB();
    for (int i = 0; i < 20000; i += 10) table.set_cell(i, i % 50, "data");
    const auto sparse = PrivateKiB();
    std::printf("20000 x 50 table private KiB delta: empty=%lld, 2000 cells=%lld\n",
        empty - before, sparse - before);
    if (before < 0 || empty < 0 || sparse < 0 || std::strcmp(table.cell(19990, 40), "data")) return 1;
    table.set_size(100, 8);
    table.set_size(20000, 50);
    return std::strcmp(table.cell(0, 0), "data") || *table.cell(19990, 40) || *table.cell(40, 40);
}

int RunWindowTest(Fl_Window* window) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("Checking window geometry and pixels\n");
    HWND hwnd = fl_win32_xid(window);
    if (!hwnd) {
        std::printf("No HWND for shown window\n");
        return 1;
    }
    bool ok = CheckFrame(hwnd, "startup");
    std::printf("startup private KiB: %lld\n", PrivateKiB());
    ShowWindow(hwnd, SW_MAXIMIZE);
    ok &= CheckFrame(hwnd, "maximized") && IsZoomed(hwnd);
    ShowWindow(hwnd, SW_RESTORE);
    ok &= CheckFrame(hwnd, "restored") && !IsZoomed(hwnd);
    RECT frame = {};
    GetWindowRect(hwnd, &frame);
    const auto hit = [hwnd, frame](int x, int y) {
        return SendMessageW(hwnd, WM_NCHITTEST, 0, MAKELPARAM(frame.left + x, frame.top + y));
    };
    ok &= hit(1, 100) == HTLEFT && hit(200, 20) == HTCAPTION;
    ok &= hit(frame.right - frame.left - 18, 20) == HTCLIENT;
    std::printf("Window test: %s\n", ok ? "passed" : "failed");
    return ok ? 0 : 1;
}
