#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#undef COLOR_BACKGROUND

#include "../KswordGUI/KWidgets.h"
#include "../KswordGUI/KForm.h"
#include "../KswordGUI/KTitleBar.h"
#include "fl_draw.H"
#include "fl_utf8.h"
#include <cstdio>
#include <cstring>
#include <typeinfo>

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

bool CheckGlyphWidths(Fl_Window* window) {
    window->make_current();
    auto* dc = static_cast<HDC>(fl_graphics_driver->gc());
    if (!dc) return false;
    // Exercise adjacent pages, identical offsets in different pages, the
    // last BMP page and the uncached UTF-16 surrogate-pair path.
    const unsigned glyphs[] = { 'i', 'W', 0x7f, 0x80, 0x3ff, 0x400, 0x4e69, 0x6587, 0xff57, 0xffff, 0x1f600 };
    for (int size : { 17, 23 }) {
        fl_font(FL_HELVETICA, size);
        for (int pass = 0; pass < 2; ++pass) {
            for (unsigned cp : glyphs) {
                const double width = fl_width(cp);
                unsigned short text[4] = {};
                const int length = fl_ucs_to_Utf16(cp, text, 4);
                SIZE extent = {};
                if (!GetTextExtentPoint32W(dc, reinterpret_cast<LPCWSTR>(text), length, &extent) ||
                    width != static_cast<double>(extent.cx) / fl_graphics_driver->scale()) {
                    std::printf("Glyph width mismatch for U+%04X at size %d\n", cp, size);
                    return false;
                }
            }
        }
    }
    return true;
}

bool CheckPages(Fl_Window* window) {
    auto* root = window->child(0)->as_group();
    if (!root) return false;
    KTabs* tabs = nullptr;
    for (int i = 0; i < root->children() && !tabs; ++i)
        tabs = dynamic_cast<KTabs*>(root->child(i));
    if (!tabs || tabs->children() != 10) return false;
    bool ok = true;
    for (int i = 1; i < tabs->children(); ++i) {
        auto* page = tabs->child(i)->as_group();
        if (!page || page->children()) return false;
        tabs->value(page);
        Fl::check();
        auto* content = page->child(0);
        if (!content) return false;
        ok &= content->w() == page->w() && content->h() == page->h();
        tabs->value(tabs->child(0));
        tabs->value(page);
        ok &= page->children() == 1 && page->child(0) == content;
    }
    tabs->value(tabs->child(0));
    std::printf("On-demand tab creation and reuse: %s\n", ok ? "passed" : "failed");
    return ok;
}

bool CheckForm() {
    Fl_Group* previous = Fl_Group::current();
    KForm form("Quick start");
    auto* input = form.input("Name", "Ada");
    auto* output = form.text();
    auto* check = form.checkBox("Greet", true);
    auto* action = form.button("Send", [=] {
        if (check->value()) output->setText(std::string("Hello ") + input->value());
    });
    form.show();
    Fl::check();
    auto* window = input->window();
    if (!window || !window->shown() || Fl_Group::current() != previous) return false;
    action->do_callback();
    bool ok = output->label() && !std::strcmp(output->label(), "Hello Ada");
    ok &= input->y() > KTitleBarHeight() && input->h() == 34 && input->w() == window->w() - 36;
    ok &= output->y() > input->y() + input->h() && action->y() + action->h() <= window->h();
    auto* panel = dynamic_cast<Fl_Scroll*>(input->parent()->parent());
    if (!panel) return false;
    for (int i = 0; i < 20; ++i) form.input("More");
    Fl::check();
    ok &= panel->scrollbar.visible() && input->w() + 36 + Fl::scrollbar_size() == window->w();
    panel->scroll_to(0, 100);
    Fl::check();
    ok &= input->y() < KTitleBarHeight();
    form.close();
    form.show();
    Fl::check();
    ok &= window->shown() && input->h() == 34;
    form.close();
    std::printf("Form callbacks, layout and scrolling: %s\n", ok ? "passed" : "failed");
    return ok;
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
    std::printf("FLTK driver: %s\n", typeid(*fl_graphics_driver).name());
    std::printf("startup private KiB: %lld\n", PrivateKiB());
    ok &= CheckGlyphWidths(window);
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
    ok &= CheckPages(window);
    ok &= CheckForm();
    std::printf("Window test: %s\n", ok ? "passed" : "failed");
    return ok ? 0 : 1;
}
