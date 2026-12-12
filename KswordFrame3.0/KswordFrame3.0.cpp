#pragma execution_character_set("utf-8")

#include "KswordGUI/KswordStyle.h"

#include "Fl.H"
#include "Fl_Double_Window.H"

#include <string>
#include <thread>
#include <vector>

#ifdef _DEBUG
#include <crtdbg.h>
#include <cstring>

namespace {
// The bundled FLTK debug library (fltkd.lib) classifies input bytes with the CRT
// ctype functions (isspace/isalnum/...) without first casting the char to
// unsigned char. As soon as a control receives non-ASCII text (e.g. the Chinese
// content placed in a KInput/KTextBox), a signed byte such as 0xE4 reaches the
// CRT as a negative int and the debug ucrt aborts with
//   isctype.cpp: Assertion failed: c >= -1 && c <= 255
// the moment the caret is placed in the field. We cannot rebuild the prebuilt
// library, so this report hook lets that one specific assertion continue instead
// of showing the abort dialog, which matches how the optimized (release) CRT
// already tolerates the same call. Every other assertion keeps its default
// behavior because the hook returns FALSE for anything it does not recognize.
int KswordSuppressFltkCtypeAssert(int reportType, char* message, int* returnValue) {
    if (reportType == _CRT_ASSERT && message && std::strstr(message, "isctype.cpp")) {
        if (returnValue) {
            *returnValue = 0; // continue execution; do not break into the debugger
        }
        return 1; // assertion handled/suppressed
    }
    return 0; // fall back to the default handling for all other reports
}
} // namespace
#endif

void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow);
int AsyncMain(const std::vector<std::string>& args);
int RunLayoutTests();
int RunMemoryTest();
int RunWindowTest(Fl_Window* window);

// main initializes the K theme layer, creates the FLTK window, then enters the event loop.
int main(int argc, char** argv) {
#ifdef _DEBUG
    _CrtSetReportHook2(_CRT_RPTHOOK_INSTALL, KswordSuppressFltkCtypeAssert);
#endif

    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i] ? argv[i] : "");
    }

    if (argc == 2 && args[1] == "--layout-test") {
#ifdef _DEBUG
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
        return RunLayoutTests();
    }
    if (argc == 2 && args[1] == "--memory-test") return RunMemoryTest();
    InitFlatThemeGlobal();

    // A double-buffered top-level window is what makes partial (child-only)
    // repaints and window drags flicker-free: FLTK keeps a full offscreen image
    // and blits the exposed region from it, so areas the custom chrome told
    // Windows not to erase (WM_ERASEBKGND) can never show stale/blank pixels.
    Fl_Window* window = new Fl_Double_Window(1280, 840, "KswordFrame3.0 K GUI Demo");
    SetWindowStyle(window);
    window->begin();

    std::thread(AsyncMain, args).detach();
    GuiInitMain(args, window);

    // Install after GuiInitMain so the helper can shift already-created content
    // below the custom non-client replacement before the native window is shown.
    KInstallTitleBar(window, KTitleBarStyle::Trapezoid, true);
    // Native edge-resize is enabled by the custom chrome. Clamp the smallest
    // restore size to a usable content area plus the custom title-bar height so
    // proportional widget layout never collapses into overlapping controls.
    window->size_range(960, 640 + KTitleBarHeight());

    window->end();
    // Show without argc/argv on purpose: Fl_Window::show(argc, argv) runs FLTK's
    // built-in switch parser (-display/-geometry/-scheme/...), which pops a usage
    // dialog and aborts on any argument it does not recognize. This app owns its
    // own arguments, so it must not hand them to FLTK.
    window->show();
    KApplyWindowIcon(window);

    const int result = argc == 2 && args[1] == "--window-test" ? RunWindowTest(window) : Fl::run();
    KThemeManager::instance().UnregisterWindow(window);
    window->hide();
    delete window;
    return result;
}
