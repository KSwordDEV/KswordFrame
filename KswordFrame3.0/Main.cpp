#pragma execution_character_set("utf-8")

#include "KswordGUI/KswordStyle.h"

#include "Fl.H"
#include "Fl_Window.H"

#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

namespace {
constexpr int kWindowWidth = 580;
constexpr int kWindowHeight = 720;
constexpr int kImagePanelWidth = 400;
constexpr int kImageDrawHeight = 720;
constexpr int kContentPadding = 34;
constexpr const char* kCharacterImageAbsolutePath =
    "D:\\Projects\\KswordFrame3.0\\KswordFrame3.0\\F27364739B6A229C3EA888E3C9DE85F9.png";

KLayeredImageWindow g_characterWindow;

// FileExists checks one candidate path without throwing. Input is a filesystem
// path string, processing opens it read-only, and output is true when readable.
bool FileExists(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return file.good();
}

// ResolveCharacterImagePath supports Visual Studio's common working directories.
// Input is none; output is the first readable PNG path for the layered image API.
std::string ResolveCharacterImagePath() {
    const char* candidates[] = {
        kCharacterImageAbsolutePath,
        "F27364739B6A229C3EA888E3C9DE85F9.png",
        "KswordFrame3.0\\F27364739B6A229C3EA888E3C9DE85F9.png",
        "..\\KswordFrame3.0\\F27364739B6A229C3EA888E3C9DE85F9.png",
        "..\\..\\KswordFrame3.0\\F27364739B6A229C3EA888E3C9DE85F9.png",
        "..\\..\\..\\KswordFrame3.0\\F27364739B6A229C3EA888E3C9DE85F9.png"
    };
    for (const char* candidate : candidates) {
        if (FileExists(candidate)) {
            return candidate;
        }
    }
    return kCharacterImageAbsolutePath;
}

// CharacterDrawWidth returns the width used when scaling the source 1079x1920
// PNG to the temporary window height. Input is none; output matches the demo art.
int CharacterDrawWidth() {
    return 405;
}

// ConfigureRightContent builds a normal rectangular FLTK window on the right.
// Input is the owner window; processing adds standard K widgets and returns no value.
void ConfigureRightContent(Fl_Window* window) {
    if (!window) {
        return;
    }

    const KTheme& theme = KThemeManager::instance().theme();
    const int cardX = kContentPadding;
    const int cardY = 34;
    const int cardW = kWindowWidth - kContentPadding * 2;
    const int cardH = kWindowHeight - cardY - 34;

    KCard* card = KCreateCard(cardX, cardY, cardW, cardH, "右侧正常 FLTK 窗口");
    card->setSubtitle("左侧角色图由 KLayeredImageWindow 原生透明窗口绘制。");
    card->begin();

    KText* title = KCreateText(cardX + 28, cardY + 76, cardW - 56, 30, "KswordFrame3.0 Layered PNG 测试");
    title->labelsize(18);
    title->labelcolor(theme.text);

    KTextDisplay* description = KCreateTextDisplay(cardX + 28, cardY + 122, cardW - 56, 154, nullptr);
    description->set_text(
        "框架级修正：\n"
        "1. 新增 KLayeredImageWindow 封装。\n"
        "2. 左侧 PNG 使用 WS_EX_LAYERED + UpdateLayeredWindow。\n"
        "3. PNG 由 GDI+ 缩放为 premultiplied BGRA。\n"
        "4. 不再依赖 Fl_Window::shape()，因此不会有二值裁剪或白色毛边。\n\n"
        "右侧仍是普通 FLTK/K 控件窗口。");

    KInput* input = KCreateInput(cardX + 28, cardY + 306, cardW - 56, 34, "输入框");
    input->value("右侧控件可正常输入");

    KProgressBar* progress = KCreateProgress(cardX + 28, cardY + 364, cardW - 56, 24, "进度");
    progress->value(82);

    KButton* closeButton = KCreateButton(cardX + cardW - 156, cardY + cardH - 58, 128, 34, "关闭测试", KBUTTON_HEAVY);
    closeButton->callback([](Fl_Widget*, void* data) {
        g_characterWindow.destroy();
        Fl_Window* owner = static_cast<Fl_Window*>(data);
        if (owner) {
            owner->hide();
        }
    }, window);

    card->end();
}
} // namespace

// GuiInitMain temporarily builds the right-side FLTK content. The left-side
// native layered image is created after show() by GuiAfterShowMain.
void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow) {
    (void)args;
    if (!MainWindow) {
        return;
    }

    MainWindow->label("Layered PNG transparent test");
    MainWindow->size(kWindowWidth, kWindowHeight);
    MainWindow->border(0);
    SetWindowStyle(MainWindow);
    ConfigureRightContent(MainWindow);
    KThemeManager::instance().RefreshAll();
}

// GuiAfterShowMain creates the native transparent PNG surface once the FLTK
// window has a native HWND. Input is the visible owner window; no value returns.
void GuiAfterShowMain(Fl_Window* MainWindow) {
    if (!MainWindow) {
        return;
    }

    const std::string characterPath = ResolveCharacterImagePath();
    const int imageWidth = CharacterDrawWidth();
    const int imageX = MainWindow->x() - imageWidth + 6;
    const int imageY = MainWindow->y();
    g_characterWindow.setClickThrough(true);
    g_characterWindow.showPngForWindow(MainWindow, characterPath, imageX - MainWindow->x(), imageY - MainWindow->y(), imageWidth, kImageDrawHeight);
}

// AsyncMain remains present for the existing application entry point contract.
// Input args are unused in this temporary visual test and zero indicates success.
int AsyncMain(const std::vector<std::string>& args) {
    (void)args;
    return 0;
}
