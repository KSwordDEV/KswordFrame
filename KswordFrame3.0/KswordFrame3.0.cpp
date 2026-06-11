#pragma execution_character_set("utf-8")

#include "KswordGUI/KswordStyle.h"

#include "Fl.H"
#include "Fl_Window.H"

#include <string>
#include <thread>
#include <vector>

void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow);
int AsyncMain(const std::vector<std::string>& args);

// main initializes the K theme layer, creates the FLTK window, then enters the event loop.
int main(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i] ? argv[i] : "");
    }

    InitFlatThemeGlobal();

    Fl_Window* window = new Fl_Window(1280, 840, "KswordFrame3.0 K GUI Demo");
    SetWindowStyle(window);
    window->begin();

    std::thread(AsyncMain, args).detach();
    GuiInitMain(args, window);

    // Install after GuiInitMain so the helper can shift already-created content
    // below the custom non-client replacement before the native window is shown.
    KInstallTitleBar(window, KTitleBarStyle::Trapezoid, true);

    window->end();
    window->show(argc, argv);
    KApplyWindowIcon(window);
    return Fl::run();
}
