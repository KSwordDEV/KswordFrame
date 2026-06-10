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

    Fl_Window* window = new Fl_Window(1060, 760, "KswordFrame3.0 K GUI Demo");
    SetWindowStyle(window);
    window->begin();

    std::thread(AsyncMain, args).detach();
    GuiInitMain(args, window);

    window->end();
    window->show(argc, argv);
    return Fl::run();
}
