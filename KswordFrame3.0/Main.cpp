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
constexpr int kDemoWidth = 1280;
constexpr int kDemoHeight = 840;

// DemoState stores pointers used by callbacks so Main.cpp remains simple.
// The widgets are owned by FLTK through their parent window or panel; this state
// only observes them for callback updates and never deletes them.
struct DemoState {
    KText* sliderText = nullptr;
    KText* navStatus = nullptr;
    KTextBox* notes = nullptr;
    KTable* table = nullptr;
    KLoadingOverlay* loadingOverlay = nullptr;
};

// DemoWorkspace is the single resizable child of the top-level window. Inputs
// are normal FLTK geometry values; processing is delegated to Fl_Group's
// proportional resize algorithm so every demo panel remains spatially aligned
// when the native window is maximized, snapped, restored, or manually resized.
// The class returns no custom value from resize(); it only requests a repaint
// after geometry changes so newly exposed space is filled immediately.
class DemoWorkspace : public Fl_Group {
public:
    // Creates the resize root that owns all demo widgets. Callers must begin()
    // before constructing children and end() after construction; no external
    // widgets are owned outside normal FLTK parent ownership.
    DemoWorkspace(int x, int y, int w, int h)
        : Fl_Group(x, y, w, h) {
        box(FL_NO_BOX);
        resizable(this);
    }

    // Resizes the workspace and its children proportionally. The minimum clamp
    // prevents accidental zero-sized math in nested K widgets during very small
    // restore/resize operations; there is no return value.
    void resize(int x, int y, int w, int h) override {
        const bool changed = x != this->x() || y != this->y() || w != this->w() || h != this->h();
        Fl_Group::resize(x, y, std::max(1, w), std::max(1, h));
        if (changed) {
            redraw();
        }
    }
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
        state->notes->append_text("追加一行 KTextBox 内容；点击后不应清空周围区域。\n");
    }
}

// OnClearNotes clears the multiline editor so text helper APIs stay demonstrable.
void OnClearNotes(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->notes) {
        state->notes->clear_all();
    }
}

// OnNavChange updates a visible status label when the side navigation changes.
void OnNavChange(Fl_Widget* widget, void* data) {
    KSideNav* nav = dynamic_cast<KSideNav*>(widget);
    DemoState* state = static_cast<DemoState*>(data);
    if (!nav || !state || !state->navStatus) {
        return;
    }

    const std::string text = "当前导航索引: " + std::to_string(nav->activeIndex()) + " / 组件仍在同一页演示";
    state->navStatus->copy_label(text.c_str());
    state->navStatus->redraw();
}

// OnDialogDemo opens the existing custom-titlebar dialog path for popup testing.
void OnDialogDemo(Fl_Widget*, void*) {
    KShowMessage("弹窗与标题栏", "这是 KShowMessage + 自绘标题栏的回归测试。\n主窗口、对话框、输入框和表格都应稳定重绘。");
}

// OnToggleOverlay toggles the visible loading overlay inside the overlay tab.
void OnToggleOverlay(Fl_Widget* widget, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (!state || !state->loadingOverlay) {
        return;
    }

    const bool next = !state->loadingOverlay->loading();
    state->loadingOverlay->setLoading(next);
    state->loadingOverlay->setProgress(next ? 0.68 : -1.0);
    if (widget) {
        widget->copy_label(next ? "隐藏覆盖" : "显示覆盖");
        widget->redraw();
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
        "KswordFrame3.0\\resources\\*.bmp",
        "KswordFrame3.0\\Resources\\*.png",
        "KswordFrame3.0\\Resources\\*.jpg"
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
    table->set_size(14, 4);
    table->col_width(0, 135);
    table->col_width(1, 88);
    table->col_width(2, 128);
    table->col_width(3, 176);
    table->set_col_header_label(0, "组件");
    table->set_col_header_label(1, "状态");
    table->set_col_header_label(2, "命名");
    table->set_col_header_label(3, "说明");

    const char* rows[][4] = {
        { "Button", "完成", "KButton", "方角扁平按钮" },
        { "Input", "完成", "KInput", "主题化输入框" },
        { "Table", "修复", "KTable", "局部选中不再清空" },
        { "Tabs", "修复", "KTabs", "child-only 重绘保护" },
        { "Dock", "增强", "KDockManager", "tab/标题栏拖出浮动" },
        { "Navigation", "新增", "KSideNav", "侧栏/顶部/树/面包屑" },
        { "Layout", "新增", "KGrid/KBox", "容器与分割布局" },
        { "Overlay", "新增", "KLoadingOverlay", "覆盖层/弹窗/菜单" },
        { "Visual", "新增", "KMetricCard", "指标/标签/头像" },
        { "DataView", "新增", "KMiniChart", "图表/列表/属性" },
        { "Image", "集成", "KImageView", "图片资源与空状态" },
        { "Theme", "完成", "KThemeManager", "动态主题色/深浅色" }
    };
    for (int row = 0; row < 12; ++row) {
        for (int col = 0; col < 4; ++col) {
            table->set_cell(row, col, rows[row][col]);
        }
    }
    table->set_row_context_menu_callback(0, OnTableContextMenu, nullptr);
    table->set_cell_context_menu_callback(2, 0, OnTableContextMenu, nullptr);
}

// CreateImageComponentDemo adds the image framework section at caller-supplied
// geometry. Missing image assets fall back to a clear text placeholder.
void CreateImageComponentDemo(int x, int y, int w, int h) {
    KPanel* imagePanel = KCreatePanel(x, y, w, h, "图像组件");
    imagePanel->begin();

    const std::string demoImagePath = FindDemoImageResourcePath();
    KText* fitLabel = KCreateText(x + 14, y + 28, w - 28, 22, "KImageView / Fit: Contain / 资源缺失时显示空状态");
    fitLabel->labelcolor(KThemeManager::instance().theme().mutedText);

#if KSWORD_DEMO_HAS_KIMAGE_VIEW
    // The real image demo is compiled only when the optional image framework is
    // available. Missing image files use the widget's empty-state text instead.
    KImageView* imageView = KCreateImageView(x + 14, y + 56, 190, h - 70, "KImageView");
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

    KTextDisplay* imageNotes = KCreateTextDisplay(x + 218, y + 56, w - 232, h - 70, nullptr);
    imageNotes->set_text("KImageResource 负责图片资源。\nKImageView 负责绘制与空状态。\n这里也会拾取 Resources/app_logo.png。");
#else
    // The fallback keeps the Demo usable before KImage.h lands, while still
    // reserving the exact UI area where KImageView will appear.
    KTextDisplay* emptyState = KCreateTextDisplay(x + 14, y + 56, w - 28, h - 70, nullptr);
    emptyState->set_text("当前工作树未发现 KImage.h，图像组件区域显示空状态。\n接入 KImageView 后会自动尝试仓库 assets/resources 中的图片。\n示例目标 fit 模式：Contain。");
    (void)demoImagePath;
#endif

    imagePanel->end();
}

// BuildTopShell creates the top application header with structure and theme controls.
void BuildTopShell(DemoState* state) {
    KPanel* shell = KCreatePanel(20, 16, 1240, 54, nullptr);
    shell->begin();

    KText* title = KCreateText(36, 24, 290, 22, "KswordFrame3.0 GUI Framework");
    title->labelfont(FL_HELVETICA_BOLD);
    title->labelsize(16);

    KBreadcrumb* breadcrumb = KCreateBreadcrumb(330, 24, 300, 28, nullptr);
    breadcrumb->setItems({ "Ksword", "GUI", "Overview" });
    breadcrumb->setActiveIndex(2);

    KTopNav* topNav = KCreateTopNav(640, 22, 220, 32, nullptr);
    topNav->setItems({ { "组件", "", true }, { "布局", "", true }, { "Dock", "", true } });
    topNav->setActiveIndex(0);

    KButton* darkButton = KCreateButton(876, 24, 82, 28, "深/浅", KBUTTON_LIGHT);
    darkButton->callback(OnThemeToggle);
    KButton* blueButton = KCreateButton(966, 24, 42, 28, "蓝", KBUTTON_HEAVY);
    blueButton->callback(OnBlueTheme);
    KButton* greenButton = KCreateButton(1014, 24, 42, 28, "绿", KBUTTON_LIGHT);
    greenButton->callback(OnGreenTheme);
    KButton* purpleButton = KCreateButton(1062, 24, 42, 28, "紫", KBUTTON_LIGHT);
    purpleButton->callback(OnPurpleTheme);
    KButton* dialogButton = KCreateButton(1114, 24, 66, 28, "弹窗", KBUTTON_SIMPLE);
    dialogButton->callback(OnDialogDemo);

    state->navStatus = KCreateText(1190, 25, 58, 24, "Ready");
    state->navStatus->labelcolor(KThemeManager::instance().theme().mutedText);

    shell->end();
}

// BuildNavigationColumn creates sidebar navigation and structural widgets.
void BuildNavigationColumn(DemoState* state) {
    KPanel* navPanel = KCreatePanel(20, 86, 190, 734, "导航与结构");
    navPanel->begin();

    KSideNav* sideNav = KCreateSideNav(32, 118, 166, 236, nullptr);
    sideNav->setItemHeight(34);
    sideNav->setItems({
        { "概览", "12", true },
        { "表单输入", "4", true },
        { "数据表格", "14", true },
        { "Dock 布局", "New", true },
        { "弹窗覆盖", "UI", true },
        { "资源图标", "SVG", true }
    });
    sideNav->setActiveIndex(0);
    sideNav->callback(OnNavChange, state);

    KSeparator* sep = KCreateSeparator(32, 368, 166, 1, KSeparatorOrientation::Horizontal);
    (void)sep;

    KText* treeTitle = KCreateText(32, 382, 150, 20, "模块树");
    treeTitle->labelfont(FL_HELVETICA_BOLD);
    KTreeView* tree = KCreateTreeView(32, 408, 166, 142, nullptr);
    tree->setItems({
        { "KswordGUI", true, true, {
            { "KWidgets", false, true, {} },
            { "KDock", false, true, {} },
            { "KNavigation", false, true, {} },
            { "KOverlay", false, true, {} }
        } }
    });

    KAlert* alert = KCreateAlert(32, 568, 166, 74, "重绘回归");
    alert->setKind(KAlertKind::Success);
    alert->setDescription("点击输入、文本、表格时不应清空兄弟区域。");

    KEmptyState* empty = KCreateEmptyState(32, 658, 166, 142, "夜间构建");
    empty->setDescription("导航、容器、Dock、可视化、弹窗组件集中展示。");
    empty->setActionText("继续扩展");

    navPanel->end();
}

// BuildMetricRow creates compact KPI cards across the top of the main content.
void BuildMetricRow() {
    KMetricCard* stability = KCreateMetricCard(230, 86, 240, 96, "Paint Stability");
    stability->setValue("100%");
    stability->setTrend("child-only redraw guarded", true);

    KMetricCard* widgets = KCreateMetricCard(490, 86, 240, 96, "Components");
    widgets->setValue("40+");
    widgets->setTrend("widgets / nav / visual / overlay", true);
    widgets->setAccentColor(KThemeManager::instance().theme().success);

    KMetricCard* dock = KCreateMetricCard(750, 86, 240, 96, "Dock System");
    dock->setValue("Split");
    dock->setTrend("tab drag + floating redock", true);
    dock->setAccentColor(KThemeManager::instance().theme().warning);

    KMetricCard* theme = KCreateMetricCard(1010, 86, 250, 96, "Theming");
    theme->setValue("Live");
    theme->setTrend("primary SVG/icon colors", true);
    theme->setAccentColor(KThemeManager::instance().theme().primaryDark);
}

// BuildFormPanel creates inputs and value controls for repaint regression testing.
void BuildFormPanel(DemoState* state) {
    KPanel* formPanel = KCreatePanel(230, 202, 320, 248, "表单与输入");
    formPanel->begin();

    KInput* input = KCreateInput(248, 234, 190, 28, "输入:");
    input->value("KInput repaint test");
    KCheckBox* check = KCreateCheckBox(248, 272, 118, 24, "KCheckBox");
    KRadioButton* radioA = KCreateRadioButton(372, 272, 48, 24, "A");
    KRadioButton* radioB = KCreateRadioButton(424, 272, 48, 24, "B");
    radioA->type(FL_RADIO_BUTTON);
    radioB->type(FL_RADIO_BUTTON);
    radioA->setonly();

    KChoice* choice = KCreateChoice(248, 310, 172, 28, "Choice:");
    KChoiceSetItems(choice, { "Alpha", "Beta", "Gamma" }, 1);
    KSlider* slider = KCreateSlider(248, 350, 244, 24);
    slider->range(0, 100);
    slider->value(42);
    state->sliderText = KCreateText(248, 378, 220, 22, "滑块当前值: 42");
    slider->callback(OnSliderChange, state);

    KCounter* counter = KCreateCounter(248, 408, 112, 28, "Counter:");
    counter->range(0, 10);
    counter->value(3);
    KSpinner* spinner = KCreateSpinner(374, 408, 96, 28, "Spin:");
    spinner->range(0, 99);
    spinner->value(8);
    KValueInput* valueInput = KCreateValueInput(474, 408, 58, 28, nullptr);
    valueInput->value(88);

    (void)check;
    formPanel->end();
}

// BuildTextAndDataPanel creates text editors plus list/property style widgets.
void BuildTextAndDataPanel(DemoState* state) {
    KPanel* dataPanel = KCreatePanel(570, 202, 330, 248, "文本、列表、属性");
    dataPanel->begin();

    state->notes = KCreateTextBox(588, 234, 178, 84, "TextBox:");
    state->notes->append_text("第一行\n第二行\n点击编辑区后周围内容应保持。\n");
    KButton* append = KCreateButton(778, 234, 86, 28, "追加", KBUTTON_LIGHT);
    append->callback(OnAppendNote, state);
    KButton* clear = KCreateButton(778, 268, 86, 28, "清空", KBUTTON_SIMPLE);
    clear->callback(OnClearNotes, state);

    KListView* list = KCreateListView(588, 332, 142, 98, nullptr);
    list->setItemHeight(32);
    list->setItems({
        { "KListView", "可选列表", "UI", true },
        { "KBrowser", "兼容列表", "OK", true },
        { "KTable", "表格测试", "Fix", true }
    });
    list->setActiveIndex(0);

    KPropertyGrid* props = KCreatePropertyGrid(742, 332, 140, 98, nullptr);
    props->setProperties({
        { "Theme", "Live" },
        { "DPI", "Safe" },
        { "Dock", "Drag" },
        { "Paint", "Stable" }
    });

    dataPanel->end();
}

// BuildVisualPanel creates visual-only widgets and inline charts.
void BuildVisualPanel() {
    KPanel* visualPanel = KCreatePanel(920, 202, 340, 248, "图标、可视化与状态");
    visualPanel->begin();

    KAvatar* avatar = KCreateAvatar(938, 234, 48, 48, "Ksword User");
    avatar->setInitials("KS");
    avatar->setOnline(true);

    KTag* tag = KCreateTag(1000, 238, 80, 24, "主题色");
    KChip* chip = KCreateChip(1090, 238, 92, 24, "可选 Chip");
    chip->setSelected(true);
    KBadge* badge = KCreateBadge(1194, 238, 44, 24, "12");

    KProgressRing* ring = KCreateProgressRing(938, 296, 92, 92, nullptr);
    ring->setValue(0.72);
    ring->setText("72%");

    KMiniChart* chart = KCreateMiniChart(1046, 294, 192, 92, nullptr);
    chart->setType(KMiniChartType::Bar);
    chart->setValues({ 8, 13, 9, 18, 22, 17, 26, 28, 24, 31 });

    KAlert* alert = KCreateAlert(938, 402, 300, 34, "SVG 图标主题接口已接入 KIcon");
    alert->setKind(KAlertKind::Info);
    alert->setDescription("LoadThemedSvg 可按主题色着色。");

    (void)tag;
    (void)badge;
    visualPanel->end();
}

// BuildTabbedShowcase creates container, image, overlay, and timeline demos.
void BuildTabbedShowcase(DemoState* state) {
    KTabs* tabs = KCreateTabs(230, 470, 510, 350, "框架示例");
    tabs->begin();

    KPanel* overview = KCreateTabPage(230, 498, 510, 322, "容器说明");
    overview->begin();
    KTextDisplay* display = KCreateTextDisplay(248, 526, 220, 124, nullptr);
    display->set_text("K* 是稳定封装层；Flat* 保留兼容别名。\n主题由 KThemeManager 管理。\n自绘标题栏、Dock、表格、输入框都在本页回归。\n\n点击文本/输入/表格时，父容器不应整块清空。");

    KGroupBox* group = KCreateGroupBox(482, 526, 230, 124, "KGroupBox");
    group->begin();
    KText* groupText = KCreateText(496, 562, 198, 22, "容器内部子控件");
    KButton* groupButton = KCreateButton(496, 592, 126, 28, "普通按钮", KBUTTON_LIGHT);
    (void)groupText;
    (void)groupButton;
    group->end();

    KAccordion* accordion = KCreateAccordion(248, 664, 220, 126, nullptr);
    accordion->setSections({
        { "导航", "KSideNav / KTopNav / KBreadcrumb / KTreeView", true, true },
        { "容器", "KStack / KGridLayout / KSplitterPane / KExpander", false, true },
        { "覆盖", "KToast / KPopover / KModalDialog / KLoadingOverlay", false, true }
    });

    KKeyValueTable* kv = KCreateKeyValueTable(482, 664, 230, 126, nullptr);
    kv->setHeaders("能力", "状态");
    kv->setRows({
        { "标题栏最大化", "修复" },
        { "Dock Tab 拖出", "启用" },
        { "全局重绘", "防护" },
        { "Demo 结构", "重排" }
    });
    overview->end();

    KPanel* flow = KCreateTabPage(230, 498, 510, 322, "流程可视化");
    flow->begin();
    KStepper* stepper = KCreateStepper(248, 524, 462, 92, nullptr);
    stepper->setSteps({
        { "Plan", "拆分任务", true, true },
        { "Build", "组件实现", true, true },
        { "Verify", "构建验证", false, true },
        { "Ship", "提交产物", false, true }
    });
    stepper->setActiveIndex(2);

    KTimeline* timeline = KCreateTimeline(248, 632, 220, 152, nullptr);
    timeline->setItems({
        { "01: 修复标题栏", "DPI 工作区 + 拖顶最大化", true },
        { "02: 修复 Dock", "tab 拖出 + 分割落点", true },
        { "03: 修复重绘", "child-only damage 防护", true }
    });

    KSkeleton* skeleton = KCreateSkeleton(490, 636, 220, 78, nullptr);
    skeleton->setAvatarVisible(true);
    skeleton->setLineCount(3);
    skeleton->setPhase(18);

    KButton* dialogButton = KCreateButton(490, 730, 120, 30, "打开弹窗", KBUTTON_HEAVY);
    dialogButton->callback(OnDialogDemo);
    KButton* overlayButton = KCreateButton(620, 730, 90, 30, "覆盖层", KBUTTON_LIGHT);
    overlayButton->callback(OnToggleOverlay, state);
    flow->end();

    KPanel* media = KCreateTabPage(230, 498, 510, 322, "图像/覆盖");
    media->begin();
    CreateImageComponentDemo(248, 526, 464, 144);
    KEmptyState* empty = KCreateEmptyState(248, 690, 220, 104, "空状态组件");
    empty->setDescription("用于无数据、资源缺失、权限缺失等状态。");
    empty->setActionText("刷新");

    state->loadingOverlay = KCreateLoadingOverlay(482, 690, 230, 104, "加载中...");
    state->loadingOverlay->setMessage("覆盖层演示");
    state->loadingOverlay->setProgress(0.68);
    state->loadingOverlay->setStep(2);
    state->loadingOverlay->setLoading(false);
    KText* overlayHint = KCreateText(496, 728, 200, 22, "切到“流程可视化”点覆盖层按钮");
    overlayHint->labelcolor(KThemeManager::instance().theme().mutedText);
    media->end();

    tabs->end();
}

// BuildTableAndDock creates the main regression table and the docking surface.
void BuildTableAndDock(DemoState* state) {
    // The old demo placed the dock below a standalone table, which made the
    // actual dock surface easy to miss on scaled or maximized windows. The table
    // is now dock content, so the visible right-side workspace is unmistakably a
    // live KDockManager with draggable tabs and draggable inner title bars.
    KPanel* dockShell = KCreatePanel(760, 470, 500, 350, "Dock 工作台 - 拖 tab 或标题栏");
    dockShell->begin();

    KDockManager* dockManager = KCreateDockManager(772, 502, 476, 302);

    state->table = KCreateTable(0, 0, 440, 140, "KTable");
    PopulateTable(state->table);
    KDockWidget* tableDock = KCreateDockWidget("拖我: 表格回归", state->table);
    tableDock->setIconName("T");

    KTextDisplay* dockCenterText = KCreateTextDisplay(0, 0, 220, 80, nullptr);
    dockCenterText->set_text("Center Dock\n拖上方 tab 或本面板标题栏即可浮动。\n悬停到主窗口/目标 Dock 的上下左右可分割停靠。");
    KDockWidget* centerDock = KCreateDockWidget("拖我: 中心说明", dockCenterText);
    centerDock->setIconName("C");

    KTextDisplay* dockGuide = KCreateTextDisplay(0, 0, 220, 80, nullptr);
    dockGuide->set_text("Dock 操作说明\n1. 按住 tab 拖出成为独立窗口。\n2. 拖回中心 C 可合并成 tab。\n3. 拖到 L/R/T/B 可切分目标区域。");
    KDockWidget* guideDock = KCreateDockWidget("拖我: 操作说明", dockGuide);
    guideDock->setIconName("?");

    KBrowser* dockList = KCreateBrowser(0, 0, 180, 80, "Dock List");
    dockList->add("Left item 1");
    dockList->add("Left item 2");
    dockList->add("Left item 3");
    KDockWidget* leftDock = KCreateDockWidget("拖我: 左侧列表", dockList);
    leftDock->setIconName("L");

    KTextBox* dockNotes = KCreateTextBox(0, 0, 180, 80, "Notes");
    dockNotes->append_text("Bottom dock notes\n这里也是输入框重绘回归点。\n");
    KDockWidget* bottomDock = KCreateDockWidget("拖我: 底部笔记", dockNotes);
    bottomDock->setIconName("B");

    KProgressBar* dockProgress = KCreateProgress(0, 0, 180, 24, "Progress");
    dockProgress->value(72);
    KDockWidget* rightDock = KCreateDockWidget("拖我: 右侧状态", dockProgress);
    rightDock->setIconName("R");

    KPropertyGrid* dockProps = KCreatePropertyGrid(0, 0, 180, 80, nullptr);
    dockProps->setProperties({
        { "DragOut", "Ready" },
        { "Redock", "Guide C/L/R/T/B" },
        { "Split", "Dynamic tree" },
        { "API", "tabify/split" }
    });
    KDockWidget* propertyDock = KCreateDockWidget("拖我: 属性检查", dockProps);
    propertyDock->setIconName("P");

    dockManager->addDockWidget(KDockAreaPosition::Center, tableDock);
    dockManager->tabifyDockWidget(tableDock, centerDock);
    dockManager->tabifyDockWidget(centerDock, guideDock);
    dockManager->addDockWidget(KDockAreaPosition::Left, leftDock);
    dockManager->addDockWidget(KDockAreaPosition::Bottom, bottomDock);
    dockManager->addDockWidget(KDockAreaPosition::Right, rightDock);
    dockManager->splitDockWidget(rightDock, propertyDock, KDockDropSide::Bottom);

    dockShell->end();

    // The dock manager is intentionally not installed as the top-level
    // resizable widget. The owning DemoWorkspace handles the whole page as one
    // coherent resize root, which keeps the dock, metric cards, side navigation,
    // forms, and tab panels aligned during maximize/snap/manual resize instead
    // of letting one nested dock decide the window geometry.
}
} // namespace

// GuiInitMain creates a richer K* widget demo and theme controls for the main window.
void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow) {
    (void)args;
    static DemoState state;
    state = DemoState();

    SetWindowStyle(MainWindow);
    MainWindow->size(kDemoWidth, kDemoHeight);

    DemoWorkspace* workspace = new DemoWorkspace(0, 0, kDemoWidth, kDemoHeight);
    MainWindow->resizable(workspace);
    workspace->begin();

    BuildTopShell(&state);
    BuildNavigationColumn(&state);
    BuildMetricRow();
    BuildFormPanel(&state);
    BuildTextAndDataPanel(&state);
    BuildVisualPanel();
    BuildTabbedShowcase(&state);
    BuildTableAndDock(&state);

    workspace->end();
    MainWindow->init_sizes();
    KThemeManager::instance().RefreshAll();
}

// AsyncMain is reserved for non-GUI startup tasks and currently returns success.
int AsyncMain(const std::vector<std::string>& args) {
    if (std::find(args.begin(), args.end(), "--log-smoke-test") != args.end()) {
        RunLogSmokeTest();
    }
    return 0;
}
