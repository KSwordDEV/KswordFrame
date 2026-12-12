#pragma execution_character_set("utf-8")

#include "KswordWinAPICore/ksword.h"
#include "KswordGUI/KswordStyle.h"
#include "KswordGUI/KShowcasePages.h"

#include "Fl.H"
#include "Fl_Window.H"

#include <algorithm>
#include <fstream>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr int kDemoWidth = 1280;
constexpr int kDemoHeight = 840;
constexpr int kOuter = 20;
constexpr int kHeaderY = 16;
constexpr int kHeaderH = 54;
constexpr int kTabsY = 86;
constexpr int kTabsH = 734;
constexpr int kTabBodyY = 116;
constexpr int kTabBodyH = 704;
constexpr int kContentW = kDemoWidth - kOuter * 2;

// DemoState stores callback targets owned by FLTK parent widgets. Inputs are
// assigned while tab pages are built; callbacks observe them only, and no value
// is returned from this state object.
struct DemoState {
    KText* statusText = nullptr;
    KTextBox* noteEditor = nullptr;
    KTable* componentTable = nullptr;
};

// DemoWorkspace is the single resizable child of the top-level window. Inputs
// are FLTK geometry values; processing delegates proportional resize to
// Fl_Group, clamps tiny dimensions, and returns no custom value.
class DemoWorkspace : public Fl_Group {
public:
    // Creates the root workspace. Callers add all child widgets through normal
    // FLTK begin()/end(); ownership remains with the parent window tree.
    DemoWorkspace(int x, int y, int w, int h)
        : Fl_Group(x, y, w, h) {
        box(FL_NO_BOX);
        resizable(this);
    }

    // Resizes the root and requests repaint when geometry changes. Inputs are
    // absolute FLTK geometry values, processing is proportional child resize,
    // and there is no return value.
    void resize(int x, int y, int w, int h) override {
        const bool changed = x != this->x() || y != this->y() || w != this->w() || h != this->h();
        Fl_Group::resize(x, y, std::max(1, w), std::max(1, h));
        if (changed) {
            redraw();
        }
    }
};

// OnThemeToggle switches light/dark mode for all registered themed windows.
void OnThemeToggle(Fl_Widget*, void*) {
    KThemeManager::instance().ToggleMode();
}

// OnBlueTheme applies the default blue accent color and returns no value.
void OnBlueTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(0, 100, 251);
}

// OnGreenTheme applies a green accent color and returns no value.
void OnGreenTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(22, 163, 74);
}

// OnPurpleTheme applies a purple accent color and returns no value.
void OnPurpleTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(124, 58, 237);
}

// OnDialogDemo opens the framework modal message path. Inputs are ignored and
// the function returns no value.
void OnDialogDemo(Fl_Widget*, void*) {
    KShowMessage("Tabbed Showcase", "这是一个真正由 KTabs/Fl_Tabs 承载的示例程序。\n每个组件族都在独立 Tab 页里。");
}

// OnAppendNote appends text into the editor page demo. Input data is DemoState;
// processing mutates the text box and returns no value.
void OnAppendNote(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->noteEditor) {
        state->noteEditor->append_text("追加一行内容；切换 Tab 后回来仍保留。\n");
    }
}

// OnClearNote clears the editor page demo. Input data is DemoState and there is
// no return value.
void OnClearNote(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->noteEditor) {
        state->noteEditor->clear_all();
    }
}

// OnTopTabChanged receives the real KTabs widget and updates the header status
// with the active child label. It returns no value.
void OnTopTabChanged(Fl_Widget* widget, void* data) {
    KTabs* tabs = dynamic_cast<KTabs*>(widget);
    DemoState* state = static_cast<DemoState*>(data);
    if (!tabs || !state || !state->statusText || !tabs->value()) {
        return;
    }

    std::string text = "当前 Tab: ";
    text += tabs->value()->label() ? tabs->value()->label() : "";
    state->statusText->copy_label(text.c_str());
    state->statusText->redraw();
}

// PopulateComponentTable fills the component table with stable demo data. Input
// is an existing KTable and the function returns no value.
void PopulateComponentTable(KTable* table) {
    if (!table) {
        return;
    }

    table->set_size(16, 4);
    table->col_width(0, 170);
    table->col_width(1, 110);
    table->col_width(2, 170);
    table->col_width(3, 300);
    table->set_col_header_label(0, "组件族");
    table->set_col_header_label(1, "状态");
    table->set_col_header_label(2, "代表类型");
    table->set_col_header_label(3, "说明");

    const char* rows[][4] = {
        { "核心控件", "完成", "KButton/KInput", "按钮、输入、选择、数值控件" },
        { "文本编辑", "完成", "KTextBox", "多行编辑、追加、清空" },
        { "表格", "完成", "KTable", "框架内置复制单元格/复制本行" },
        { "真正 Tab", "重写", "KTabs", "顶层页面由 Fl_Tabs 管理" },
        { "导航", "完成", "KSideNav", "面包屑、顶部/侧边导航、树" },
        { "容器", "完成", "KSection", "分组、卡片、检查器、折叠区" },
        { "布局", "完成", "KSplitterPane", "网格、盒式、分割布局" },
        { "覆盖", "完成", "KLoadingOverlay", "遮罩、弹窗、抽屉、菜单" },
        { "数据视图", "完成", "KListView", "列表、属性、键值、图表" },
        { "可视化", "完成", "KMetricCard", "卡片、头像、标签、图标按钮" },
        { "SVG 图标", "完成", "KIcon", "主题色 SVG 加载和缓存" },
        { "Dock", "增强", "KDockManager", "tabify、split、浮动窗口" },
        { "主题", "完成", "KThemeManager", "深浅色和主色动态切换" },
        { "图像", "完成", "KImageView", "资源加载、空状态、fit 模式" },
        { "日志", "完成", "KLog", "--log-smoke-test 触发" },
        { "WinAPI 核心", "完成", "ksword", "窗口、图标、自绘标题栏" }
    };

    for (int row = 0; row < 16; ++row) {
        for (int col = 0; col < 4; ++col) {
            table->set_cell(row, col, rows[row][col]);
        }
    }
}

// FileExists receives a repository-relative path, checks basic readability, and
// returns true only when an image resource can be opened.
bool FileExists(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return file.good();
}

// FindDemoImagePath searches stable resource locations for an image demo file
// and returns an existing path or an empty string when the checkout has no image.
std::string FindDemoImagePath() {
    const char* candidates[] = {
        "KswordFrame3.0\\Resources\\app_logo.png",
        "KswordFrame3.0\\Resources\\app.ico",
        "Resources\\app_logo.png",
        "Resources\\app.ico"
    };
    for (const char* path : candidates) {
        if (FileExists(path)) {
            return path;
        }
    }
    return "";
}

// BuildHeader creates the fixed title and theme controls above the tab strip.
// Input is DemoState for status output; the function returns no value.
void BuildHeader(DemoState* state) {
    KPanel* header = KCreatePanel(kOuter, kHeaderY, kContentW, kHeaderH, nullptr);
    header->begin();

    KText* title = KCreateText(36, 24, 330, 24, "KswordFrame3.0 - True Tab Showcase");
    title->labelfont(FL_HELVETICA_BOLD);
    title->labelsize(16);

    KBreadcrumb* breadcrumb = KCreateBreadcrumb(388, 24, 300, 28, nullptr);
    breadcrumb->setItems({ "Ksword", "GUI", "KTabs" });
    breadcrumb->setActiveIndex(2);

    KButton* darkButton = KCreateButton(802, 24, 84, 28, "深/浅", KBUTTON_LIGHT);
    darkButton->callback(OnThemeToggle);
    KButton* blueButton = KCreateButton(894, 24, 42, 28, "蓝", KBUTTON_HEAVY);
    blueButton->callback(OnBlueTheme);
    KButton* greenButton = KCreateButton(944, 24, 42, 28, "绿", KBUTTON_LIGHT);
    greenButton->callback(OnGreenTheme);
    KButton* purpleButton = KCreateButton(994, 24, 42, 28, "紫", KBUTTON_LIGHT);
    purpleButton->callback(OnPurpleTheme);
    KButton* dialogButton = KCreateButton(1048, 24, 66, 28, "弹窗", KBUTTON_SIMPLE);
    dialogButton->callback(OnDialogDemo);

    state->statusText = KCreateText(1130, 25, 116, 24, "当前 Tab: 总览");
    state->statusText->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    state->statusText->labelcolor(KThemeManager::instance().theme().mutedText);

    header->end();
}

// BuildOverviewPage creates the first tab page and returns the created page.
Fl_Group* BuildOverviewPage() {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "总览");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KMetricCard* tabs = KCreateMetricCard(44, 150, 270, 106, "True tabs");
    tabs->setValue("KTabs");
    tabs->setTrend("top-level Fl_Tabs child pages", true);
    KMetricCard* components = KCreateMetricCard(336, 150, 270, 106, "Components");
    components->setValue("40+");
    components->setTrend("grouped by tab", true);
    components->setAccentColor(KThemeManager::instance().theme().success);
    KMetricCard* dock = KCreateMetricCard(628, 150, 270, 106, "Dock");
    dock->setValue("Live");
    dock->setTrend("own tab with drag/drop", true);
    dock->setAccentColor(KThemeManager::instance().theme().warning);
    KMetricCard* theme = KCreateMetricCard(920, 150, 270, 106, "Theme");
    theme->setValue("Live");
    theme->setTrend("dark/light + accent", true);

    KSectionHeader* header = KCreateSectionHeader(44, 290, 1146, 58, "示例程序已改成真正的 Tab 结构");
    header->setSubtitle("上方页签是 KTabs/Fl_Tabs；每个组件族是一个独立 child page，不再使用侧边导航伪装页面。");
    header->setActionText("True Tab");

    KTextDisplay* notes = KCreateTextDisplay(44, 374, 540, 226, nullptr);
    notes->set_text("现在的页面结构:\n"
        "- 总览: 展示整体结构和入口。\n"
        "- 表格: 核心表格、文本、输入控件。\n"
        "- 导航/容器/覆盖/数据/可视化/输入: 来自 KShowcasePages 的独立页。\n"
        "- Dock: DockManager 独占一页，方便测试 tab 拖出、回停靠、split。\n\n"
        "这是真正意义上的 Tab: FLTK 根据当前选中的 child page 控制显示与隐藏。");

    KCardGrid* map = KCreateCardGrid(614, 374, 576, 226, "Page map");
    map->setColumns(3);
    map->setItems({
        { "表格", "KTable + editor + right-click copy", "Core", true },
        { "导航", "Breadcrumb / side / top / tree", "Nav", true },
        { "容器", "Section / card / inspector", "Layout", true },
        { "覆盖", "Toast / mask / loading", "Popup", true },
        { "数据", "List / property / chart", "Data", true },
        { "Dock", "Dock tabify and split", "Dock", true }
    });
    map->setActiveIndex(0);

    page->end();
    return page;
}

// BuildCoreTablePage creates the core controls and KTable tab. Input is
// DemoState for editor callbacks; the returned page is owned by KTabs.
Fl_Group* BuildCoreTablePage(DemoState* state) {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "表格核心");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KPanel* tablePanel = KCreatePanel(44, 150, 760, 392, "KTable - 框架内置右键复制");
    tablePanel->begin();
    state->componentTable = KCreateTable(66, 190, 716, 318, "KTable");
    PopulateComponentTable(state->componentTable);
    tablePanel->end();

    KPanel* editorPanel = KCreatePanel(830, 150, 360, 392, "输入与文本");
    editorPanel->begin();
    KInput* input = KCreateInput(854, 196, 220, 28, "Input:");
    input->value("KInput in a real tab");
    KChoice* choice = KCreateChoice(854, 240, 178, 28, "Choice:");
    KChoiceSetItems(choice, { "Alpha", "Beta", "Gamma" }, 1);
    KButton* append = KCreateButton(1050, 240, 88, 28, "追加", KBUTTON_LIGHT);
    append->callback(OnAppendNote, state);
    KButton* clear = KCreateButton(1050, 276, 88, 28, "清空", KBUTTON_SIMPLE);
    clear->callback(OnClearNote, state);
    state->noteEditor = KCreateTextBox(854, 320, 284, 150, "TextBox:");
    state->noteEditor->append_text("这里是多行文本。\n切换 Tab 后再回来，内容仍在。\n");
    editorPanel->end();

    KAlert* hint = KCreateAlert(44, 570, 1146, 70, "表格页用于验证输入、文本、表格在真实 Tab 内的重绘行为");
    hint->setKind(KAlertKind::Info);
    hint->setDescription("右键任意单元格显示“复制单元格/复制本行”；右键行头显示“复制本行”。");

    page->end();
    return page;
}

// BuildDockPage creates the DockManager tab. Input is none; the returned page is
// owned by KTabs and all dock contents are FLTK-owned children.
Fl_Group* BuildDockPage() {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "Dock");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KSectionHeader* header = KCreateSectionHeader(44, 144, 1146, 58, "Dock 工作台");
    header->setSubtitle("Dock 独占一个真正 Tab。拖区域 tab 可浮动，再拖回中心/边缘进行 tabify 或 split。");
    header->setActionText("Drag");

    KDockManager* dockManager = KCreateDockManager(44, 224, 1146, 450);
    KTable* dockTable = KCreateTable(0, 0, 680, 240, "Dock table");
    PopulateComponentTable(dockTable);
    KDockWidget* tableDock = KCreateDockWidget("拖我: 表格", dockTable);
    tableDock->setIconName("T");

    KTextDisplay* centerText = KCreateTextDisplay(0, 0, 320, 120, nullptr);
    centerText->set_text("Center Dock\n拖上方区域 tab 即可浮动。\n拖回中心可合并成 tab。");
    KDockWidget* centerDock = KCreateDockWidget("拖我: 中心说明", centerText);
    centerDock->setIconName("C");

    KBrowser* leftList = KCreateBrowser(0, 0, 220, 120, "Dock List");
    leftList->add("Left item 1");
    leftList->add("Left item 2");
    leftList->add("Left item 3");
    KDockWidget* leftDock = KCreateDockWidget("拖我: 左侧列表", leftList);
    leftDock->setIconName("L");

    KTextBox* notes = KCreateTextBox(0, 0, 260, 120, "Notes");
    notes->append_text("Bottom dock notes\n这里也是输入框重绘回归点。\n");
    KDockWidget* bottomDock = KCreateDockWidget("拖我: 底部笔记", notes);
    bottomDock->setIconName("B");

    KPropertyGrid* props = KCreatePropertyGrid(0, 0, 220, 120, nullptr);
    props->setProperties({ { "DragOut", "Ready" }, { "Redock", "Center/Side" }, { "Split", "Enabled" }, { "API", "tabify/split" } });
    KDockWidget* rightDock = KCreateDockWidget("拖我: 属性检查", props);
    rightDock->setIconName("P");

    dockManager->addDockWidget(KDockAreaPosition::Center, tableDock);
    dockManager->tabifyDockWidget(tableDock, centerDock);
    dockManager->addDockWidget(KDockAreaPosition::Left, leftDock);
    dockManager->addDockWidget(KDockAreaPosition::Bottom, bottomDock);
    dockManager->addDockWidget(KDockAreaPosition::Right, rightDock);

    page->end();
    return page;
}

// BuildImagePage creates the image-resource tab. Input is none; the returned
// page contains KImageView, KImageResource status, and explanatory text.
Fl_Group* BuildImagePage() {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "图像");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KSectionHeader* header = KCreateSectionHeader(44, 144, 1146, 58, "图像资源组件");
    header->setSubtitle("图像组件从旧示例中独立出来，避免和覆盖层、表格、Dock 混在同一屏。");
    header->setActionText("Image");

    const std::string imagePath = FindDemoImagePath();
    KPanel* preview = KCreatePanel(44, 226, 420, 380, "KImageView");
    preview->begin();
    KImageView* imageView = KCreateImageView(70, 274, 360, 250, "Preview");
    imageView->set_fit_mode(KImageFitMode::Contain);
    if (!imagePath.empty()) {
        KImageResource resource = KImageResource::Load(imagePath);
        if (resource.valid()) {
            imageView->setImagePath(imagePath.c_str());
        }
        else {
            imageView->setLoadFailedText(resource.error().empty() ? "图片加载失败" : resource.error().c_str());
            imageView->setImagePath(imagePath.c_str());
        }
    }
    else {
        imageView->set_empty_text("未找到 Resources/app_logo.png");
    }
    preview->end();

    KPanel* details = KCreatePanel(492, 226, 698, 380, "KImageResource 状态");
    details->begin();
    KKeyValueTable* kv = KCreateKeyValueTable(518, 274, 300, 190, "Resource");
    kv->setHeaders("字段", "值");
    kv->setRows({
        { "Path", imagePath.empty() ? "missing" : imagePath },
        { "Fit", "Contain" },
        { "Cache", "KImageResource::Load" },
        { "Owner", "FLTK parent tree" }
    });
    KTextDisplay* text = KCreateTextDisplay(846, 274, 310, 190, nullptr);
    text->set_text("KImageView 负责绘制图片和空状态。\nKImageResource 负责资源加载与缓存状态。\n该页是真正的独立 Tab，可单独验证图像组件。");
    KAlert* alert = KCreateAlert(518, 494, 638, 64, "图像页已从旧混排示例中拆出");
    alert->setKind(KAlertKind::Success);
    alert->setDescription("如果资源不存在，KImageView 会展示明确的空状态文本。");
    details->end();

    page->end();
    return page;
}

// Keep inactive pages lightweight until first selection. Once built, the
// page stays alive so navigating away preserves input, selection and docks.
class DemoPage : public Fl_Group {
public:
    DemoPage(const char* label, std::function<Fl_Group*()> build)
        : Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, label), build_(std::move(build)) {
        end();
        hide();
    }

    void show() override {
        if (build_) {
            auto* previous = Fl_Group::current();
            begin();
            auto* content = build_();
            Fl_Group::current(previous);
            build_ = {};
            content->label(nullptr);
            content->resize(x(), y(), w(), h());
            KThemeManager::instance().ApplyTo(content);
            init_sizes();
        }
        Fl_Group::show();
    }
private:
    std::function<Fl_Group*()> build_;
};

// BuildMainTabs creates the top-level true tab widget. Input is DemoState for
// callbacks; processing adds each page as a KTabs child and returns no value.
void BuildMainTabs(DemoState* state) {
    KTabs* tabs = KCreateTabs(kOuter, kTabsY, kContentW, kTabsH, nullptr);
    tabs->callback(OnTopTabChanged, state);
    tabs->begin();
    BuildOverviewPage();
    new DemoPage("表格核心", [state] { return BuildCoreTablePage(state); });
    const auto addPage = [](const char* title, Fl_Group* (*build)(int, int, int, int)) {
        new DemoPage(title, [build] { return build(kOuter, kTabBodyY, kContentW, kTabBodyH); });
    };
    addPage("Input helpers", KShowcasePages::CreateInputPage);
    addPage("Navigation", KShowcasePages::CreateNavigationPage);
    addPage("Containers", KShowcasePages::CreateContainerPage);
    addPage("Overlay", KShowcasePages::CreateOverlayPage);
    addPage("Data", KShowcasePages::CreateDataPage);
    addPage("Visual", KShowcasePages::CreateVisualPage);
    new DemoPage("图像", BuildImagePage);
    new DemoPage("Dock", BuildDockPage);
    tabs->end();
}

// RunLogSmokeTest emits every log level when requested by command line. It has
// no GUI output and returns no value.
void RunLogSmokeTest() {
    kLogEvent startupEvent;
    dbg << startupEvent << "[GuiDemo] debug smoke" << eol;
    info << startupEvent << "[GuiDemo] info smoke" << eol;
    warn << "[GuiDemo] warn smoke" << eol;
    err << "[GuiDemo] error smoke" << eol;
    fatal << "[GuiDemo] fatal smoke" << eol;
}
} // namespace

// GuiInitMain builds the rewritten tabbed demo. Inputs are command-line args
// and the main window; processing installs style, creates a header plus one
// top-level KTabs widget, and returns no value.
void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow) {
    (void)args;
    static DemoState state;
    state = DemoState();

    SetWindowStyle(MainWindow);
    MainWindow->size(kDemoWidth, kDemoHeight);

    DemoWorkspace* workspace = new DemoWorkspace(0, 0, kDemoWidth, kDemoHeight);
    MainWindow->resizable(workspace);
    workspace->begin();
    BuildHeader(&state);
    BuildMainTabs(&state);
    workspace->end();

    MainWindow->init_sizes();
    KThemeManager::instance().RefreshAll();
}

// AsyncMain handles non-GUI startup flags. Input is the command-line argument
// list; output is process status code zero for normal demo startup.
int AsyncMain(const std::vector<std::string>& args) {
    if (std::find(args.begin(), args.end(), "--log-smoke-test") != args.end()) {
        RunLogSmokeTest();
    }
    return 0;
}
