#pragma execution_character_set("utf-8")

#include <KswordGUI.h>
#include "KShowcasePages.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <memory>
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

// 页面控件由 FLTK 管理；独立的 KForm 由主程序持有，避免回调结束时窗口被销毁。
struct DemoState {
    std::unique_ptr<KForm> form;
    KInput* input = nullptr;
    KChoice* choice = nullptr;
    KText* statusText = nullptr;
    KTextBox* noteEditor = nullptr;
    KTable* componentTable = nullptr;
};

// 主窗口只指定一个可伸缩子容器，页签和工具栏跟随容器缩放。
class DemoWorkspace : public Fl_Group {
public:
    // 分组构造后会成为当前父容器，用 end() 结束子控件的添加。
    DemoWorkspace(int x, int y, int w, int h)
        : Fl_Group(x, y, w, h) {
        box(FL_NO_BOX);
        resizable(this);
    }

    // 只有位置或尺寸真的改变时才需要重绘。
    void resize(int x, int y, int w, int h) override {
        const bool changed = x != this->x() || y != this->y() || w != this->w() || h != this->h();
        Fl_Group::resize(x, y, std::max(1, w), std::max(1, h));
        if (changed) {
            redraw();
        }
    }
};

// KThemeManager 管理已注册的窗口。一次调用即可切换全局深浅色。
void OnThemeToggle(Fl_Widget*, void*) {
    KThemeManager::instance().ToggleMode();
}

// 主题色使用 RGB 分量，取值为 0 到 255。
void OnBlueTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(0, 100, 251);
}

void OnGreenTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(22, 163, 74);
}

void OnPurpleTheme(Fl_Widget*, void*) {
    KThemeManager::instance().SetPrimaryColor(124, 58, 237);
}

// 仅需告知结果时，可直接调用 KShowMessage，窗口会在所属窗口中央出现。
void OnDialogDemo(Fl_Widget*, void*) {
    KShowMessage("提示", "使用 KShowMessage 显示一条消息。\n需要用户确认时，请看“弹层”页。");
}

// 回调的第二个参数就是注册时传入的 state，借此读取同页其他控件。
void OnAppendNote(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->noteEditor) {
        const char* selected = state->choice->text();
        std::string line = std::string(selected ? selected : "") + " · " + state->input->value() + "\n";
        state->noteEditor->append_text(line.c_str());
    }
}

// clear_all 清空多行编辑器，保留控件本身。
void OnClearNote(Fl_Widget*, void* data) {
    DemoState* state = static_cast<DemoState*>(data);
    if (state && state->noteEditor) {
        state->noteEditor->clear_all();
    }
}

// KTabs::value() 返回当前页。copy_label 会复制文本，局部字符串销毁后依然有效。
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

// 先设置行列数，再按从 0 开始的行号和列号写入表头和单元格。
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
        { "标签页", "完成", "KTabs", "首次选中时创建页面，切换后保留状态" },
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
        { "日志", "完成", "KLog", "可按事件查询日志" },
        { "WinAPI 核心", "完成", "ksword", "窗口、图标、自绘标题栏" }
    };

    for (int row = 0; row < 16; ++row) {
        for (int col = 0; col < 4; ++col) {
            table->set_cell(row, col, rows[row][col]);
        }
    }
}

// 检查示例图片是否可读。
bool FileExists(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    return file.good();
}

// 从仓库根目录或项目目录启动时都能找到示例图片。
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

// KPanel 用于分组。按钮通过 callback 绑定普通函数，也可以使用无捕获的 lambda。
void BuildHeader(DemoState* state) {
    KPanel* header = KCreatePanel(kOuter, kHeaderY, kContentW, kHeaderH, nullptr);
    header->begin();

    KText* title = KCreateText(36, 24, 330, 24, "KswordFrame 组件示例");
    title->labelfont(FL_HELVETICA_BOLD);
    title->labelsize(16);

    KBreadcrumb* breadcrumb = KCreateBreadcrumb(388, 24, 300, 28, nullptr);
    breadcrumb->setItems({ "Ksword", "GUI", "KTabs" });
    breadcrumb->setActiveIndex(2);

    // 新开一张自动布局的表单。主窗口已经在运行事件循环，子表单只调用 show()。
    auto* formButton = KCreateButton(694, 24, 96, 28, "简易表单", KBUTTON_LIGHT);
    formButton->callback([](Fl_Widget*, void* data) {
        auto& form = static_cast<DemoState*>(data)->form;
        if (!form) {
            form = std::make_unique<KForm>("简易表单");
            auto* name = form->input("称呼", "朋友");
            auto* greet = form->checkBox("添加问候语", true);
            auto* output = form->text("单击下方按钮查看结果");
            form->button("生成", [=] {
                output->setText(std::string(greet->value() ? "你好，" : "") + name->value());
            });
        }
        form->show();
    }, state);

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

// 第一页立即创建。后面的页签第一次被选中时才分配控件。
Fl_Group* BuildOverviewPage(KTabs* owner) {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "总览");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    // 指标卡由标题、主值和辅助信息组成。四张卡同时展示不同的强调色。
    auto metric = [](int x, const char* title, const char* value, const char* note, Fl_Color color) {
        auto* card = KCreateMetricCard(x, 150, 270, 108, title);
        card->setValue(value);
        card->setTrend(note, true);
        card->setAccentColor(color);
    };
    const auto& theme = KThemeManager::instance().theme();
    metric(44, "快速入门", "KForm", "点击上方简易表单", theme.primary);
    metric(336, "数据编辑", "KTable", "右键复制单元格或整行", theme.success);
    metric(628, "自动布局", "KGridLayout", "按行列排布控件", theme.warning);
    metric(920, "停靠窗口", "KDockManager", "支持拖出和重新停靠", theme.primary);

    auto* header = KCreateSectionHeader(44, 286, 1146, 58, "从一个小工具开始");
    header->setSubtitle("上方页签按组件分类。单击下方卡片，直接跳转到对应示例。");
    auto* notes = KCreateTextDisplay(44, 368, 420, 254, nullptr);
    notes->set_text("建议阅读顺序\n\n"
        "1. Main.cpp · 只写业务逻辑的简易表单\n\n"
        "2. Showcase.cpp · 窗口、主题、表格、图片与停靠\n\n"
        "3. KShowcasePages.cpp · 基础控件与布局\n\n"
        "每个示例都在调用旁附有中文注释。");

    auto* map = KCreateCardGrid(488, 368, 702, 254, nullptr);
    map->setColumns(3);
    map->setItems({
        { "基础", "按钮与进度联动", "01", true },
        { "布局", "网格与分隔线", "02", true },
        { "表格", "输入与追加文本", "03", true },
        { "输入", "搜索与开关", "04", true },
        { "导航", "树与命令面板", "05", true },
        { "容器", "卡片与折叠区", "06", true }
    });
    // 总览占第 0 页，六张卡片依次对应第 1 到第 6 页。程序切页后手动触发状态更新。
    map->callback([](Fl_Widget* sender, void* data) {
        auto* tabs = static_cast<KTabs*>(data);
        int index = static_cast<KCardGrid*>(sender)->activeIndex() + 1;
        if (index > 0 && index < tabs->children()) {
            tabs->value(tabs->child(index));
            tabs->do_callback();
        }
    }, owner);

    page->end();
    return page;
}

// 表格与文本编辑器放在两个面板内。用户输入和表格数据会保留到窗口关闭。
Fl_Group* BuildCoreTablePage(DemoState* state) {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "表格核心");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KPanel* tablePanel = KCreatePanel(44, 150, 760, 392, "KTable - 框架内置右键复制");
    tablePanel->begin();
    state->componentTable = KCreateTable(66, 190, 716, 318, "KTable");
    PopulateComponentTable(state->componentTable);
    state->componentTable->set_builtin_copy_context_menu_enabled(true);
    tablePanel->end();

    KPanel* editorPanel = KCreatePanel(830, 150, 360, 392, "输入与文本");
    editorPanel->begin();
    state->input = KCreateInput(854, 196, 284, 28, "内容");
    state->input->value("写入编辑器");
    // 下拉框的最后一个参数是默认选择项的下标，1 表示第二项。
    state->choice = KCreateChoice(854, 240, 178, 28, "分类");
    KChoiceSetItems(state->choice, { "任务", "笔记", "提醒" }, 1);
    KButton* append = KCreateButton(1050, 240, 88, 28, "追加", KBUTTON_LIGHT);
    append->callback(OnAppendNote, state);
    KButton* clear = KCreateButton(1050, 276, 88, 28, "清空", KBUTTON_SIMPLE);
    clear->callback(OnClearNote, state);
    state->noteEditor = KCreateTextBox(854, 320, 284, 150, "记录");
    state->noteEditor->append_text("这里是多行文本。\n切换 Tab 后再回来，内容仍在。\n");
    editorPanel->end();

    KAlert* hint = KCreateAlert(44, 570, 1146, 70, "修改右侧内容与分类，然后单击“追加”");
    hint->setKind(KAlertKind::Info);
    hint->setDescription("右键任意单元格显示“复制单元格/复制本行”；右键行头显示“复制本行”。");

    page->end();
    return page;
}

// 先创建内容控件，再用 KDockWidget 包装，最后由 KDockManager 安排停靠关系。
Fl_Group* BuildDockPage() {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "Dock");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KSectionHeader* header = KCreateSectionHeader(44, 144, 1146, 58, "Dock 工作台");
    header->setSubtitle("拖出标签可以浮动，拖回中心可以合并，拖到边缘可以拆分。");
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
    notes->append_text("底部笔记\n在这里输入内容，再试试拖动标签。\n");
    KDockWidget* bottomDock = KCreateDockWidget("拖我: 底部笔记", notes);
    bottomDock->setIconName("B");

    KPropertyGrid* props = KCreatePropertyGrid(0, 0, 220, 120, nullptr);
    props->setProperties({ { "DragOut", "Ready" }, { "Redock", "Center/Side" }, { "Split", "Enabled" }, { "API", "tabify/split" } });
    KDockWidget* rightDock = KCreateDockWidget("拖我: 属性检查", props);
    rightDock->setIconName("P");

    dockManager->addDockWidget(KDockAreaPosition::Center, tableDock);
    // tabifyDockWidget 把两个内容窗口合并到同一标签区。用 KDockArea 选中默认标签。
    dockManager->tabifyDockWidget(tableDock, centerDock);
    if (KDockArea* center = dockManager->area(KDockAreaPosition::Center)) {
        center->setActiveDockWidget(tableDock);
    }
    dockManager->addDockWidget(KDockAreaPosition::Left, leftDock);
    dockManager->addDockWidget(KDockAreaPosition::Bottom, bottomDock);
    dockManager->addDockWidget(KDockAreaPosition::Right, rightDock);

    page->end();
    return page;
}

// KImageResource 负责加载与缓存，KImageView 负责绘制和展示错误状态。
Fl_Group* BuildImagePage() {
    Fl_Group* page = new Fl_Group(kOuter, kTabBodyY, kContentW, kTabBodyH, "图像");
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();

    KSectionHeader* header = KCreateSectionHeader(44, 144, 1146, 58, "图像资源组件");
    header->setSubtitle("用 KImageResource 加载图片，再交给 KImageView 等比显示。");
    header->setActionText("Image");

    const std::string imagePath = FindDemoImagePath();
    KPanel* preview = KCreatePanel(44, 226, 420, 380, "KImageView");
    preview->begin();
    KImageView* imageView = KCreateImageView(70, 274, 360, 250, "Preview");
    imageView->set_fit_mode(KImageFitMode::Contain);
    if (!imagePath.empty()) {
        KImageResource resource = KImageResource::Load(imagePath);
        if (resource.valid()) {
            // setResource 保留资源引用，函数返回后图像依然有效。
            imageView->setResource(resource);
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
    text->set_text("KImageView 负责绘制图片和空状态。\nKImageResource 负责资源加载与缓存状态。\nContain 会保持图片比例，完整展示原图。");
    KAlert* alert = KCreateAlert(518, 494, 638, 64, "图片显示策略");
    alert->setKind(KAlertKind::Success);
    alert->setDescription("如果资源不存在，KImageView 会展示明确的空状态文本。");
    details->end();

    page->end();
    return page;
}

// 用工厂函数延迟创建页面。首次显示时恢复父分组并校正尺寸，之后重复使用同一个页面。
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

// KTabs 的直接子分组就是页签。每个分组的 label 为标题，end() 后才可添加下一页。
void BuildMainTabs(DemoState* state) {
    KTabs* tabs = KCreateTabs(kOuter, kTabsY, kContentW, kTabsH, nullptr);
    tabs->callback(OnTopTabChanged, state);
    tabs->begin();
    BuildOverviewPage(tabs);
    const auto addPage = [](const char* title, Fl_Group* (*build)(int, int, int, int)) {
        new DemoPage(title, [build] { return build(kOuter, kTabBodyY, kContentW, kTabBodyH); });
    };
    addPage("基础", KShowcasePages::CreateBasicsPage);
    addPage("布局", KShowcasePages::CreateLayoutPage);
    new DemoPage("表格", [state] { return BuildCoreTablePage(state); });
    addPage("输入", KShowcasePages::CreateInputPage);
    addPage("导航", KShowcasePages::CreateNavigationPage);
    addPage("容器", KShowcasePages::CreateContainerPage);
    addPage("弹层", KShowcasePages::CreateOverlayPage);
    addPage("数据", KShowcasePages::CreateDataPage);
    addPage("可视化", KShowcasePages::CreateVisualPage);
    new DemoPage("图像", BuildImagePage);
    new DemoPage("Dock", BuildDockPage);
    tabs->end();
}

} // namespace

int main() {
    InitFlatThemeGlobal();
    // state 比主窗口活得更久，因此所有按钮回调都可以安全地访问它。
    DemoState state;
    Fl_Double_Window window(kDemoWidth, kDemoHeight, "KswordFrame 组件示例");
    SetWindowStyle(&window);
    window.callback([](Fl_Widget* w, void* data) {
        auto* state = static_cast<DemoState*>(data);
        if (state->form) state->form->close();
        w->hide();
    }, &state);
    auto* workspace = new DemoWorkspace(0, 0, kDemoWidth, kDemoHeight);
    window.resizable(workspace);
    workspace->begin();
    BuildHeader(&state);
    BuildMainTabs(&state);
    workspace->end();
    window.init_sizes();
    KThemeManager::instance().RefreshAll();
    // KInstallTitleBar 创建 KTitleBar。标题栏会增加窗口高度，最终定位要使用新尺寸。
    KInstallTitleBar(&window, KTitleBarStyle::Trapezoid, true);
    int x, y, w, h;
    Fl::screen_work_area(x, y, w, h);
    window.size(std::min(window.w(), w - 48), std::min(window.h(), h - 48));
    window.size_range(std::min(960, window.w()), std::min(640 + KTitleBarHeight(), window.h()));
    KCenterWindow(window);
    window.end();
    window.show();
    KApplyWindowIcon(&window);
    // 主程序只进入一次事件循环。退出后注销窗口，避免主题管理器继续持有它。
    const int result = Fl::run();
    KThemeManager::instance().UnregisterWindow(&window);
    return result;
}
