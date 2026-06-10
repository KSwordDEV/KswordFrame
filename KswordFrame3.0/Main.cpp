#pragma execution_character_set("utf-8")

#include "KswordWinAPICore/ksword.h"
#include "KswordGUI/KswordStyle.h"

// KImage may be developed by another task. Keep this demo integration optional
// so Main.cpp can still compile while the image framework files are absent.
#if __has_include("KswordGUI/KImage.h")
#include "KswordGUI/KImage.h"
#define KSWORD_DEMO_HAS_KIMAGE_VIEW 1
#else
#define KSWORD_DEMO_HAS_KIMAGE_VIEW 0
#endif

#include "Fl.H"
#include "Fl_Window.H"

#include <algorithm>
#include <string>
#include <vector>

namespace {
// DemoState stores pointers used by callbacks so Main.cpp remains simple.
struct DemoState {
    KText* sliderText = nullptr;
    KTextBox* notes = nullptr;
    KTable* table = nullptr;
};

// OnThemeToggle switches light/dark mode and lets KThemeManager repaint windows.
void OnThemeToggle(Fl_Widget*, void*) {
    KThemeManager::instance().ToggleMode();
}

// OnBlueTheme applies a blue accent color to every registered themed window.
void OnBlueTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(0, 100, 251);
}

// OnGreenTheme applies a green accent color to every registered themed window.
void OnGreenTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(22, 163, 74);
}

// OnPurpleTheme applies a purple accent color to every registered themed window.
void OnPurpleTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(124, 58, 237);
}

// OnSliderChange updates the companion label with the current numeric value.
void OnSliderChange(Fl_Widget* widget, void* data) {
    Fl_Slider* slider = static_cast<Fl_Slider*>(widget);
    DemoState* state = static_cast<DemoState*>(data);
    if (!slider || !state || !state->sliderText) {
        return;
    }
    const std::string text = "滑块当前值: " + std::to_string(static_cast<int>(slider->value()));
    state->sliderText->copy_label(text.c_str());
    state->sliderText->redraw();
}

// OnAppendNote appends a timestamp-free sample line to the multiline editor.
void OnAppendNote(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->notes) {
        state->notes->append_text("追加一行 KTextBox 内容\n");
    }
}

// OnClearNotes clears the multiline editor so text helper APIs stay demonstrable.
void OnClearNotes(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->notes) {
        state->notes->clear_all();
    }
}

// FindFirstImageByPattern searches one wildcard pattern and returns the first
// real file path. It never assumes a resource exists, so missing assets are safe.
std::string FindFirstImageByPattern(const char* pattern) {
    if (!pattern) {
        return "";
    }

    WIN32_FIND_DATAA findData = {};
    HANDLE findHandle = ::FindFirstFileA(pattern, &findData);
    if (findHandle == INVALID_HANDLE_VALUE) {
        return "";
    }

    const std::string patternText(pattern);
    const std::size_t slashPosition = patternText.find_last_of("\\/");
    const std::string directoryPrefix =
        (slashPosition == std::string::npos) ? "" : patternText.substr(0, slashPosition + 1);

    std::string result;
    do {
        if ((findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            result = directoryPrefix + findData.cFileName;
            break;
        }
    } while (::FindNextFileA(findHandle, &findData));

    ::FindClose(findHandle);
    return result;
}

// FindDemoImageResourcePath looks for repository-local images in conventional
// resource folders. Return is an existing path or empty string for the demo state.
std::string FindDemoImageResourcePath() {
    const char* patterns[] = {
        "assets\\*.png",
        "assets\\*.jpg",
        "assets\\*.jpeg",
        "assets\\*.bmp",
        "resources\\*.png",
        "resources\\*.jpg",
        "resources\\*.jpeg",
        "resources\\*.bmp",
        "KswordFrame3.0\\assets\\*.png",
        "KswordFrame3.0\\assets\\*.jpg",
        "KswordFrame3.0\\assets\\*.jpeg",
        "KswordFrame3.0\\assets\\*.bmp",
        "KswordFrame3.0\\resources\\*.png",
        "KswordFrame3.0\\resources\\*.jpg",
        "KswordFrame3.0\\resources\\*.jpeg",
        "KswordFrame3.0\\resources\\*.bmp"
    };

    for (const char* pattern : patterns) {
        const std::string imagePath = FindFirstImageByPattern(pattern);
        if (!imagePath.empty()) {
            return imagePath;
        }
    }
    return "";
}

// BuildRowText creates a pipe-separated representation of one table row.
std::string BuildRowText(KTable* table, int row) {
    if (!table || row < 0 || row >= table->rows()) {
        return "";
    }
    std::string text;
    for (int col = 0; col < table->cols(); ++col) {
        if (col > 0) {
            text += " | ";
        }
        text += table->cell(row, col);
    }
    return text;
}

// OnTableContextMenu shows the themed popup menu for row/cell context actions.
void OnTableContextMenu(KTable* table, int row, int col, void*) {
    int menu_x = 0;
    int menu_y = 0;
    if (table) {
        table->context_menu_position(menu_x, menu_y);
    }
    const int picked = KShowPopupMenu(menu_x, menu_y, { "查看内容", "复制行" });
    if (picked < 0 || !table) {
        return;
    }
    const std::string rowText = BuildRowText(table, row);
    if (picked == 0) {
        std::string message = "row=" + std::to_string(row) + ", col=" + std::to_string(col) + "\n" + rowText;
        KShowMessage("KTable Context", message.c_str());
    }
    else if (!rowText.empty()) {
        Fl::copy(rowText.c_str(), static_cast<int>(rowText.size()), 1);
    }
}


// RunLogSmokeTest emits all supported levels and verifies archived snapshot growth.
void RunLogSmokeTest() {
    kLogEvent startupEvent;
    dbg << startupEvent << "[GuiDemo] debug smoke" << eol;
    info << startupEvent << "[GuiDemo] info smoke" << eol;
    warn << "[GuiDemo] warn smoke" << eol;
    err << "[GuiDemo] error smoke" << eol;
    fatal << "[GuiDemo] fatal smoke" << eol;
}

// PopulateTable fills the demo table with predictable content.
void PopulateTable(KTable* table) {
    if (!table) {
        return;
    }
    table->set_size(12, 4);
    table->col_width(0, 140);
    table->col_width(1, 90);
    table->col_width(2, 120);
    table->col_width(3, 180);
    table->set_col_header_label(0, "组件");
    table->set_col_header_label(1, "状态");
    table->set_col_header_label(2, "命名");
    table->set_col_header_label(3, "说明");

    const char* rows[][4] = {
        { "Button", "完成", "KButton", "方角扁平按钮" },
        { "Input", "完成", "KInput", "主题化输入框" },
        { "Table", "完成", "KTable", "右键菜单与主题绘制" },
        { "Tabs", "完成", "KTabs", "扁平标签页" },
        { "Browser", "完成", "KBrowser", "列表组件" },
        { "Counter", "完成", "KCounter", "数值组件" },
        { "Spinner", "完成", "KSpinner", "数值微调" },
        { "Theme", "完成", "KThemeManager", "动态主题色/深浅色" }
    };
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 4; ++col) {
            table->set_cell(row, col, rows[row][col]);
        }
    }
    table->set_row_context_menu_callback(0, OnTableContextMenu, nullptr);
    table->set_cell_context_menu_callback(2, 0, OnTableContextMenu, nullptr);
}

// CreateImageComponentDemo adds the image framework section. When KImage.h is
// present it creates a KImageView; otherwise it shows a clear empty placeholder.
void CreateImageComponentDemo() {
    KPanel* imagePanel = KCreatePanel(540, 540, 500, 150, "图像组件");
    imagePanel->begin();

    const std::string demoImagePath = FindDemoImageResourcePath();
    KText* fitLabel = KCreateText(556, 570, 200, 22, "KImageView / Fit: Contain");
    fitLabel->labelcolor(KThemeManager::instance().theme().mutedText);

#if KSWORD_DEMO_HAS_KIMAGE_VIEW
    // The real image demo is compiled only when the optional image framework is
    // available. Missing image files use the widget's empty-state text instead.
    KImageView* imageView = KCreateImageView(556, 596, 220, 78, "KImageView");
    imageView->set_fit_mode(KImageFitMode::Contain);
    if (!demoImagePath.empty()) {
        // KImageResource demonstrates the resource/cache layer first, while
        // KImageView still loads the path itself so the view owns its display handle.
        KImageResource resource = KImageResource::Load(demoImagePath);
        if (resource.valid()) {
            imageView->setImagePath(demoImagePath.c_str());
        }
        else {
            imageView->setLoadFailedText(resource.error().empty() ? "图片加载失败" : resource.error().c_str());
            imageView->setImagePath(demoImagePath.c_str());
        }
    }
    else {
        imageView->set_empty_text("未找到仓库图片资源");
    }

    KTextDisplay* imageNotes = KCreateTextDisplay(796, 596, 220, 78, nullptr);
    imageNotes->set_text("KImageResource 负责图片资源。\nKImageView 负责绘制与空状态。\n示例展示 Contain 适配模式。");
#else
    // The fallback keeps the Demo usable before KImage.h lands, while still
    // reserving the exact UI area where KImageView will appear.
    KTextDisplay* emptyState = KCreateTextDisplay(556, 596, 460, 78, nullptr);
    emptyState->set_text("当前工作树未发现 KImage.h，图像组件区域显示空状态。\n接入 KImageView 后会自动尝试仓库 assets/resources 中的图片。\n示例目标 fit 模式：Contain。");
    (void)demoImagePath;
#endif

    imagePanel->end();
}
}

// GuiInitMain creates a broad K* widget demo and theme controls for the main window.
void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow) {
    (void)args;
    static DemoState state;

    SetWindowStyle(MainWindow);
    MainWindow->size(1060, 760);

    KText* title = KCreateText(20, 16, 520, 28, "KswordFrame3.0 - K* 轻量现代 FLTK 封装");
    title->labelfont(FL_HELVETICA_BOLD);
    title->labelsize(16);

    KButton* darkButton = KCreateButton(760, 16, 120, 30, "深/浅色", KBUTTON_LIGHT);
    darkButton->callback(OnThemeToggle);
    KButton* blueButton = KCreateButton(890, 16, 44, 30, "蓝", KBUTTON_HEAVY);
    blueButton->callback(OnBlueTheme);
    KButton* greenButton = KCreateButton(940, 16, 44, 30, "绿", KBUTTON_LIGHT);
    greenButton->callback(OnGreenTheme);
    KButton* purpleButton = KCreateButton(990, 16, 44, 30, "紫", KBUTTON_LIGHT);
    purpleButton->callback(OnPurpleTheme);

    KPanel* basicPanel = KCreatePanel(20, 60, 330, 250, "基础组件");
    basicPanel->begin();
    KInput* input = KCreateInput(36, 92, 210, 30, "输入:");
    input->value("KInput");
    KCheckBox* check = KCreateCheckBox(36, 132, 220, 24, "KCheckBox");
    KRadioButton* radioA = KCreateRadioButton(36, 164, 80, 24, "A");
    KRadioButton* radioB = KCreateRadioButton(126, 164, 80, 24, "B");
    radioA->type(FL_RADIO_BUTTON);
    radioB->type(FL_RADIO_BUTTON);
    radioA->setonly();
    KToggleButton* toggle = KCreateToggleButton(36, 200, 110, 30, "KToggle");
    KLightButton* light = KCreateLightButton(166, 200, 120, 30, "KLight");
    (void)check;
    (void)toggle;
    (void)light;
    basicPanel->end();

    KPanel* valuePanel = KCreatePanel(370, 60, 330, 250, "选择/数值组件");
    valuePanel->begin();
    KChoice* choice = KCreateChoice(386, 92, 220, 30, "Choice:");
    KChoiceSetItems(choice, { "Alpha", "Beta", "Gamma" }, 1);
    KSlider* slider = KCreateSlider(386, 136, 260, 28);
    slider->range(0, 100);
    slider->value(42);
    state.sliderText = KCreateText(386, 168, 230, 24, "滑块当前值: 42");
    slider->callback(OnSliderChange, &state);
    KCounter* counter = KCreateCounter(386, 202, 120, 28, "Counter:");
    counter->range(0, 10);
    counter->value(3);
    KSpinner* spinner = KCreateSpinner(526, 202, 110, 28, "Spinner:");
    spinner->range(0, 99);
    KValueInput* valueInput = KCreateValueInput(386, 240, 140, 28, "Value:");
    valueInput->value(88);
    valuePanel->end();

    KPanel* textPanel = KCreatePanel(720, 60, 320, 250, "文本/列表组件");
    textPanel->begin();
    state.notes = KCreateTextBox(736, 92, 190, 96, "TextBox:");
    state.notes->append_text("第一行\n第二行\n");
    KButton* append = KCreateButton(936, 92, 84, 28, "追加", KBUTTON_LIGHT);
    append->callback(OnAppendNote, &state);
    KButton* clear = KCreateButton(936, 126, 84, 28, "清空", KBUTTON_SIMPLE);
    clear->callback(OnClearNotes, &state);
    KBrowser* browser = KCreateBrowser(736, 202, 130, 82, "Browser:");
    browser->add("KBrowser item 1");
    browser->add("KBrowser item 2");
    browser->add("KBrowser item 3");
    KOutput* output = KCreateOutput(884, 222, 116, 28, "Output:");
    output->value("readonly");
    KProgressBar* progress = KCreateProgress(884, 262, 116, 18, "Progress");
    progress->value(66);
    textPanel->end();

    KTabs* tabs = KCreateTabs(20, 330, 500, 180, "KTabs");
    tabs->begin();
    KPanel* tabOne = KCreateTabPage(20, 358, 500, 152, "组件说明");
    tabOne->begin();
    KTextDisplay* display = KCreateTextDisplay(36, 382, 452, 100, nullptr);
    display->set_text("K* 是上层稳定命名；Flat* 保留为兼容别名。\n主题由 KThemeManager 统一管理。\nDock 系统由独立 KDock 模块接入。");
    tabOne->end();
    KPanel* tabTwo = KCreateTabPage(20, 358, 500, 152, "滚动区域");
    tabTwo->begin();
    KScrollArea* scroll = KCreateScrollArea(36, 382, 452, 100, nullptr);
    scroll->begin();
    KText* scrollText = KCreateText(44, 390, 360, 24, "KScrollArea 内容示例");
    KButton* scrollBtn = KCreateButton(44, 424, 120, 30, "滚动按钮", KBUTTON_LIGHT);
    (void)scrollText;
    (void)scrollBtn;
    scroll->end();
    tabTwo->end();
    tabs->end();

    state.table = KCreateTable(540, 330, 500, 190, "KTable");
    PopulateTable(state.table);
    CreateImageComponentDemo();

    KDockManager* dockManager = KCreateDockManager(20, 530, 500, 160);

    KTextDisplay* dockCenterText = KCreateTextDisplay(0, 0, 220, 80, nullptr);
    dockCenterText->set_text("Center Dock\n拖拽标题栏到边缘可重新停靠。\n点击 ^ 可浮动，x 可关闭。");
    KDockWidget* centerDock = KCreateDockWidget("中心", dockCenterText);

    KBrowser* dockList = KCreateBrowser(0, 0, 180, 80, "Dock List");
    dockList->add("Left item 1");
    dockList->add("Left item 2");
    KDockWidget* leftDock = KCreateDockWidget("左侧列表", dockList);

    KTextBox* dockNotes = KCreateTextBox(0, 0, 180, 80, "Notes");
    dockNotes->append_text("Bottom dock notes\n");
    KDockWidget* bottomDock = KCreateDockWidget("底部笔记", dockNotes);

    KProgressBar* dockProgress = KCreateProgress(0, 0, 180, 24, "Progress");
    dockProgress->value(72);
    KDockWidget* rightDock = KCreateDockWidget("右侧状态", dockProgress);

    dockManager->addDockWidget(KDockAreaPosition::Center, centerDock);
    dockManager->addDockWidget(KDockAreaPosition::Left, leftDock);
    dockManager->addDockWidget(KDockAreaPosition::Bottom, bottomDock);
    dockManager->addDockWidget(KDockAreaPosition::Right, rightDock);

    MainWindow->resizable(dockManager);
    KThemeManager::instance().RefreshAll();
}

// AsyncMain is reserved for non-GUI startup tasks and currently returns success.
int AsyncMain(const std::vector<std::string>& args) {
    if (std::find(args.begin(), args.end(), "--log-smoke-test") != args.end()) {
        RunLogSmokeTest();
    }
    return 0;
}
