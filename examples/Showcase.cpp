#pragma execution_character_set("utf-8")

// KswordGUI 中文使用示例。打开 examples/Showcase.vcxproj 按 F5 可运行本文件。
// 在 VS 中按 Ctrl+F 查找函数名，或按 Ctrl+M、Ctrl+O 折叠到定义。
// 表格 CreateComponentTable   输入 CreateInputPage   基础控件 CreateBasicsPage
// 布局 CreateLayoutPage       容器 CreateContainerPage   导航 CreateNavigationPage
// 弹层 CreateOverlayPage      数据 CreateDataPage        图表 CreateVisualPage
// 图像 BuildImagePage         停靠 BuildDockPage         表单与主题 BuildHeader
// 页签 BuildMainTabs          总览 BuildOverviewPage     窗口与事件循环 int main()
#include "KswordGUI.h"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

// 先看这里：创建表格、填入数据、右键操作。复制这个函数即可在任意已打开的分组中使用。
// 例如 CreateComponentTable(20, 40, 760, 300)。页面中的实际调用见 BuildCoreTablePage。
KTable* CreateComponentTable(int x, int y, int w, int h) {
    // 1. 坐标相对于窗口。当前分组负责销毁表格，不需要手动 delete。
    auto* table = KCreateTable(x, y, w, h, nullptr);

    // 2. 把 rows 换成自己的数据。表头独立设置，不占第 0 行。
    const char* rows[][4] = {
        { "核心控件", "完成", "KButton/KInput", "按钮、输入、选择、数值控件" },
        { "文本编辑", "完成", "KTextBox", "多行编辑、追加、清空" },
        { "表格", "完成", "KTable", "右键查看整行或修改状态" },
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
        { "表单", "完成", "KForm", "自动排列输入框和按钮" },
        { "WinAPI 核心", "完成", "ksword", "窗口、图标、自绘标题栏" }
    };

    constexpr int rowCount = static_cast<int>(std::size(rows));
    constexpr int colCount = static_cast<int>(std::size(rows[0]));
    table->set_size(rowCount, colCount);
    const char* headers[] = { "组件族", "状态", "代表类型", "说明" };
    const int widths[] = { 110, 80, 160, 330 };
    for (int col = 0; col < colCount; ++col) {
        table->set_col_header_label(col, headers[col]);
        table->col_width(col, widths[col]);
    }
    for (int row = 0; row < rowCount; ++row) {
        for (int col = 0; col < colCount; ++col) {
            table->set_cell(row, col, rows[row][col]);  // 行、列都从 0 开始，表格会复制文本。
        }
    }

    // 3. 如果只需要右键复制，保留这一行并跳过后面的自定义回调即可。
    table->set_builtin_copy_context_menu_enabled(true);

    // 4. 右键整行。回调收到实际点击的行列，点击行头时 col 为 -1。
    //    context_menu_position 取屏幕坐标，KShowPopupMenu 返回菜单项下标，取消返回 -1。
    auto onRowMenu = [](KTable* t, int row, int col, void*) {
        int mx, my;
        t->context_menu_position(mx, my);
        std::vector<std::string> items = { "查看详情", "复制本行" };
        if (col >= 0) items.push_back("复制单元格");
        switch (KShowPopupMenu(mx, my, items)) {
        case 0: {
            std::string detail = std::string(t->cell(row, 0)) + " · " + t->cell(row, 1)
                + "\n" + t->cell(row, 2) + "\n" + t->cell(row, 3);
            KShowMessage("组件详情", detail.c_str());
            break;
        }
        case 1: t->copy_row_to_clipboard(row); break;
        case 2: t->copy_cell_to_clipboard(row, col); break;
        }
    };

    // 5. 单元格回调优先于整行回调。右键“状态”列，选择菜单项后直接修改该格。
    auto onStatusMenu = [](KTable* t, int row, int col, void*) {
        int mx, my;
        t->context_menu_position(mx, my);
        switch (KShowPopupMenu(mx, my, { "标为完成", "标为待办", "复制单元格", "复制本行" })) {
        case 0: t->set_cell(row, col, "完成"); break;
        case 1: t->set_cell(row, col, "待办"); break;
        case 2: t->copy_cell_to_clipboard(row, col); break;
        case 3: t->copy_row_to_clipboard(row); break;
        }
    };

    // 6. 逐行绑定。只想给第一行或其中一个单元格加菜单时，把 row 换成 0 并去掉循环。
    for (int row = 0; row < rowCount; ++row) {
        table->set_row_context_menu_callback(row, onRowMenu);
        table->set_cell_context_menu_callback(row, 1, onStatusMenu);
    }
    return table;
}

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
    metric(336, "数据编辑", "KTable", "右键查看详情或修改状态", theme.success);
    metric(628, "自动布局", "KGridLayout", "按行列排布控件", theme.warning);
    metric(920, "停靠窗口", "KDockManager", "支持拖出和重新停靠", theme.primary);

    auto* header = KCreateSectionHeader(44, 286, 1146, 58, "从一个小工具开始");
    header->setSubtitle("上方页签按组件分类。单击下方卡片，直接跳转到对应示例。");
    auto* notes = KCreateTextDisplay(44, 368, 420, 254, nullptr);
    notes->set_text("建议阅读顺序\n\n"
        "1. Main.cpp · 只写业务逻辑的简易表单\n\n"
        "2. Showcase.cpp · 在文件开头看表格与右键菜单\n\n"
        "3. 在同一文件中搜索控件名，查看其他示例\n\n"
        "每个示例都在调用旁附有中文注释。");

    auto* map = KCreateCardGrid(488, 368, 702, 254, nullptr);
    map->setColumns(3);
    map->setItems({
        { "基础", "按钮与进度联动", "01", true },
        { "布局", "网格与分隔线", "02", true },
        { "表格", "填数据与右键菜单", "03", true },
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

    KPanel* tablePanel = KCreatePanel(44, 150, 760, 392, "KTable · 右键菜单");
    tablePanel->begin();
    CreateComponentTable(66, 190, 716, 318);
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
    hint->setDescription("右键“状态”列可以标为待办或完成。右键其他列可查看详情、复制单元格或整行。");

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
    KTable* dockTable = CreateComponentTable(0, 0, 680, 240);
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

constexpr int kGap = 14;
constexpr int kSectionHeaderHeight = 52;

// 每页使用传入的窗口坐标，子控件位置要加上 x、y。创建分组后，后续控件自动加入该组。
Fl_Group* CreatePage(int x, int y, int w, int h, const char* label) {
    Fl_Group* page = new Fl_Group(x, y, w, h, label);
    page->box(FL_FLAT_BOX);
    page->color(KThemeManager::instance().theme().panelBg);
    page->begin();
    return page;
}

// end() 结束当前分组，子控件的销毁由父组负责。
Fl_Group* FinishPage(Fl_Group* page) {
    page->end();
    return page;
}

// KSectionHeader 将标题和辅助说明分两行绘制。
KSectionHeader* AddHeader(int x, int y, int w, const char* title, const char* subtitle) {
    KSectionHeader* header = new KSectionHeader(x, y, w, kSectionHeaderHeight, title);
    header->setSubtitle(subtitle);
    return header;
}

// KSection 构造后已关闭分组，添加子控件时要再次 begin()。
KSection* AddSection(int x, int y, int w, int h, const char* title, const char* subtitle) {
    KSection* section = new KSection(x, y, w, h, title);
    section->setSubtitle(subtitle);
    return section;
}

// 基础控件：把回调需要的指针作为第二个参数传入，避免引用离开本函数就失效的局部变量。
Fl_Group* CreateBasicsPage(int x, int y, int w, int h) {
    auto* page = CreatePage(x, y, w, h, "基础");
    AddHeader(x + kGap, y + kGap, w - 2 * kGap, "基础控件", "试着拖动滑块、切换选项，或者从工具栏选择一个菜单项。");
    const int left = x + kGap, right = x + w / 2 + 7, col = (w - 3 * kGap) / 2;

    // KStatusBar 支持左右两段文本。它也是分组，调用 end() 后再创建同级控件。
    auto* status = new KStatusBar(left, y + h - 56, w - 2 * kGap, 40);
    status->setText("等待操作");
    status->setRightText("KStatusBar");
    status->end();

    auto* bar = new KToolbar(left, y + 82, w - 2 * kGap, 52);
    bar->resizable(bar);
    // KMenuButton 的 add() 注册菜单项。text() 返回当前选中的菜单文字。
    auto* menu = new KMenuButton(left + 12, y + 92, 150, 32, "文件菜单");
    menu->add("新建");
    menu->add("另存为");
    menu->callback([](Fl_Widget* sender, void* data) {
        static_cast<KStatusBar*>(data)->setText(static_cast<KMenuButton*>(sender)->text());
    }, status);
    auto* popup = new KButton(left + 176, y + 92, 130, 32, "快捷菜单", KBUTTON_LIGHT);
    popup->callback([](Fl_Widget* sender, void* data) {
        // KShowPopupMenu 使用屏幕坐标，取消时返回 -1。
        int choice = KShowPopupMenu(sender->window()->x_root() + sender->x(),
            sender->window()->y_root() + sender->y() + sender->h(), { "复制", "粘贴" });
        static_cast<KStatusBar*>(data)->setText(choice < 0 ? "已取消" : choice == 0 ? "复制" : "粘贴");
    }, status);
    bar->end();

    // KGroupBox 划分选项区域。将一组单选按钮放在同一个父容器中，显式设为互斥。
    auto* group = new KGroupBox(left, y + 154, col, 206, "选择与开关");
    auto* check = new KCheckBox(left + 16, y + 196, col - 32, 30, "完成后通知我");
    check->value(1);
    auto* first = new KRadioButton(left + 16, y + 242, col / 2 - 20, 30, "标准模式");
    auto* second = new KRadioButton(left + col / 2, y + 242, col / 2 - 16, 30, "精简模式");
    first->type(FL_RADIO_BUTTON);
    second->type(FL_RADIO_BUTTON);
    first->setonly();
    new KSeparator(left + 16, y + 283, col - 32, 2);
    auto* toggle = new KToggleButton(left + 16, y + 302, col / 2 - 28, 34, "固定工具栏");
    auto* light = new KLightButton(left + col / 2, y + 302, col / 2 - 16, 34, "启用指示灯");
    light->value(1);
    group->end();
    // 这些控件都派生自 Fl_Button，可用同一个回调读取开关值。
    auto report = [](Fl_Widget* sender, void* data) {
        auto* button = static_cast<Fl_Button*>(sender);
        std::string text = std::string(button->label()) + (button->value() ? " 已选中" : " 已取消");
        static_cast<KStatusBar*>(data)->setText(text.c_str());
    };
    check->callback(report, status);
    first->callback(report, status);
    second->callback(report, status);
    toggle->callback(report, status);
    light->callback(report, status);

    // KCard 提供标题和副标题，内容控件放在标题区下方。
    auto* card = new KCard(right, y + 154, col, 206, "数值联动");
    card->setSubtitle("滑块 → 进度条");
    auto* slider = new KSlider(right + 18, y + 230, col - 36, 32);
    auto* progress = new KProgressBar(right + 18, y + 290, col - 36, 28);
    slider->bounds(0, 100);
    slider->step(1);
    slider->value(40);
    progress->value(slider->value());
    slider->when(FL_WHEN_CHANGED);
    slider->callback([](Fl_Widget* sender, void* target) {
        static_cast<KProgressBar*>(target)->value(static_cast<KSlider*>(sender)->value());
    }, progress);
    card->end();

    // 三个数值控件共用 Fl_Valuator 接口。step 控制步长，KOutput 只读。
    auto* output = new KOutput(left, y + 392, col, 32, "当前值");
    output->value("10");
    auto* counter = new KCounter(left + 108, y + 446, col - 108, 32, "计数器");
    auto* spinner = new KSpinner(left + 108, y + 500, col - 108, 32, "步进输入");
    auto* number = new KValueInput(left + 108, y + 554, col - 108, 32, "数值输入");
    Fl_Valuator* fields[] = { counter, spinner, number };
    for (auto* field : fields) {
        field->bounds(0, 100);
        field->step(1);
        field->value(10);
        field->callback([](Fl_Widget* sender, void* target) {
            const auto value = static_cast<Fl_Valuator*>(sender)->value();
            static_cast<KOutput*>(target)->value(std::to_string(static_cast<int>(value)).c_str());
        }, output);
    }

    // 独立滚动条按“位置、可见量、起点、总量”设置；滚动区域则能自动管理滚动条。
    auto* scroll = new KScrollBar(right, y + 398, col, 22, FL_HORIZONTAL);
    scroll->value(0, 10, 0, 100);
    scroll->callback([](Fl_Widget* sender, void* target) {
        auto* bar = static_cast<KScrollBar*>(sender);
        static_cast<KOutput*>(target)->value(std::to_string(bar->value()).c_str());
    }, output);
    auto* area = new KScrollArea(right, y + 446, col, 140);
    area->type(Fl_Scroll::VERTICAL);
    for (int i = 0; i < 10; ++i) {
        auto* line = new KText(right + 12, y + 454 + i * 30, col - 48, 26);
        line->setText("滚动区域中的第 " + std::to_string(i + 1) + " 行");
    }
    area->end();
    return FinishPage(page);
}

// 布局：只指定容器的位置。内部控件的初始宽高作为布局提示，实际位置由父容器决定。
Fl_Group* CreateLayoutPage(int x, int y, int w, int h) {
    auto* page = CreatePage(x, y, w, h, "布局");
    AddHeader(x + kGap, y + kGap, w - 2 * kGap, "自动布局", "缩放主窗口、切换堆叠页，或拖动下方两组分隔线。");
    const int left = x + kGap, right = x + w / 2 + 7, col = (w - 3 * kGap) / 2;

    // KHBox 和 KVBox 共用 KBoxLayout。设置内边距、间隔和伸缩权重后可立即 activate()。
    auto* column = new KVBox(left, y + 82, col, 142);
    auto* row = new KHBox(0, 0, col - 16, 50);
    new KText(0, 0, 72, 30, "关键字");
    auto* query = new KInput(0, 0, 160, 30);
    query->value("横向伸展");
    row->setSizePolicy(query, KSizePolicy::Expanding());
    row->setStretch(query, 1);
    row->end();
    auto* next = new KButton(0, 0, 140, 34, "切换右侧堆叠页");
    column->setSpacing(10);
    column->end();
    column->activate();

    // KStack 一次只显示一个直接子控件。下标从 0 开始，隐藏页面依然保留输入内容。
    auto* stack = new KStack(right, y + 82, col, 142);
    new KText(0, 0, 120, 30, "第一页 · 单击左侧按钮切换");
    auto* draft = new KTextBox(0, 0, 160, 84);
    draft->value("第二页 · 输入一些文字，切换后再回来。");
    stack->end();
    stack->setActiveIndex(0);
    next->callback([](Fl_Widget*, void* data) {
        auto* pages = static_cast<KStack*>(data);
        pages->setActiveIndex(1 - pages->activeIndex());
    }, stack);

    // 网格指定两行两列，首行跨两列。addWidget 后面的参数依次为行、列、行跨度、列跨度。
    auto* grid = new KGridLayout(left, y + 242, col, 154);
    grid->setGrid(2, 2);
    grid->addWidget(new KText(0, 0, 120, 26, "跨两列的标题"), 0, 0, 1, 2);
    grid->addWidget(new KText(0, 0, 80, 30, "名称"), 1, 0);
    grid->addWidget(new KInput(0, 0, 140, 30), 1, 1);
    grid->setColumnStretch(1, 1);
    grid->end();
    grid->activate();

    // KExpander 的标题可展开或折叠。KScrollablePanel 依据子控件边界自动显示滚动条。
    auto* fold = new KExpander(right, y + 242, col, 154, "更多选项");
    auto* pane = new KScrollablePanel(0, 0, col - 16, 100);
    for (int i = 0; i < 8; ++i) {
        auto* item = new KCheckBox(8, i * 32, col - 64, 30);
        item->copy_label(("选项 " + std::to_string(i + 1)).c_str());
    }
    pane->end();
    fold->end();
    fold->setExpanded(true);

    // KSplitterPane 通过比例放置两个子控件，KSplitter 则需要给出相邻的初始矩形。
    auto* split = new KSplitterPane(left, y + 416, col, h - 444);
    split->setOrientation(KSplitterPaneOrientation::Horizontal);
    split->setRatio(0.4);
    new KText(0, 0, 100, 40, "左侧 40%");
    (new KTextBox(0, 0, 120, 40))->value("拖动左边界调整宽度");
    split->end();
    split->activate();
    auto* tile = new KSplitter(right, y + 416, col, h - 444);
    (new KTextBox(right, y + 416, col / 2, h - 444))->value("左编辑区");
    (new KTextBox(right + col / 2, y + 416, col - col / 2, h - 444))->value("右编辑区");
    tile->end();
    return FinishPage(page);
}

Fl_Group* CreateNavigationPage(int x, int y, int w, int h) {
    Fl_Group* page = CreatePage(x, y, w, h, "Navigation");
    AddHeader(x + kGap, y + kGap, w - kGap * 2, "导航", "切换导航项、展开树节点，或打开命令面板搜索主题颜色。");

    // KBreadcrumb 的路径按层级排列。setActiveIndex(2) 选中第三段，下标从 0 开始。
    KBreadcrumb* crumbs = new KBreadcrumb(x + kGap, y + 78, w - kGap * 2, 34);
    crumbs->setItems({ "Workspace", "KswordGUI", "Showcase" });
    crumbs->setActiveIndex(2);

    // KTopNav 每项包含标题、徽标和可用状态。最后一项演示禁用效果。
    KTopNav* top = new KTopNav(x + kGap, y + 124, w - kGap * 2, 42);
    top->setItems({ { "Overview", "", true }, { "Components", "24", true }, { "Docs", "", true }, { "Disabled", "", false } });
    top->setActiveIndex(1);

    // KSideNav 与顶部导航共用同一种菜单数据，activeIndex() 可读出用户选择。
    KSideNav* side = new KSideNav(x + kGap, y + 182, 190, h - 196, "Sections");
    side->setItems({ { "Navigation", "5", true }, { "Containers", "4", true }, { "Overlay", "6", true }, { "Data", "4", true }, { "Visual", "8", true } });
    side->setActiveIndex(0);

    // KTreeView 用嵌套的子节点表示层级，依次传入标题、展开状态、可用状态、子节点、图标和徽标。
    KTreeView* tree = new KTreeView(x + 218, y + 182, std::max(220, w / 2 - 120), h - 196, "Tree");
    tree->setItems({
        { "Navigation", true, true, { { "Breadcrumb", true, true, {}, ">", "" }, { "TopNav", true, true, {}, "-", "" }, { "SideNav", true, true, {}, "|", "" } }, "", "3" },
        { "Command", true, true, { { "Palette", true, true, {}, "#", "Ctrl+K" } }, "", "1" }
    });
    tree->setShowRootLines(true);

    // KStepper 每一步依次填写名称、说明、完成状态和可用状态。
    KStepper* steps = new KStepper(x + w - 362, y + 182, 348, 106);
    steps->setSteps({ { "Discover", "scan", true, true }, { "Design", "API", true, true }, { "Integrate", "main", false, true } });
    steps->setActiveIndex(1);

    // 命令面板在触发时创建。runModal 返回原始命令列表中的索引，取消时返回 -1。
    auto* commands = new KButton(x + w - 362, y + 316, 348, 38, "打开命令面板");
    commands->callback([](Fl_Widget*, void*) {
        // 传入 (0, 0) 使用自动定位，命令面板会出现在当前窗口中央。
        KCommandPalette palette(0, 0, 460, 220);
        palette.setPlaceholder("输入 blue 或 green，再按回车");
        palette.setItems({ { "Blue", "蓝色主题", "" }, { "Green", "绿色主题", "" },
                           { "Preview", "不可用的命令", "", false } });
        const int index = palette.runModal();
        if (index == 0) KThemeManager::instance().SetPrimaryColor(0, 100, 251);
        if (index == 1) KThemeManager::instance().SetPrimaryColor(22, 163, 74);
    });
    return FinishPage(page);
}

Fl_Group* CreateContainerPage(int x, int y, int w, int h) {
    Fl_Group* page = CreatePage(x, y, w, h, "Containers");
    AddHeader(x + kGap, y + kGap, w - kGap * 2, "容器", "选择卡片、展开检查器分区，或单击折叠面板的标题。");

    // 设置区块标题和说明后，用 begin/end 把标签与色块放进区块。
    KSection* hero = AddSection(x + kGap, y + 78, w - kGap * 2, 118, "KSection", "下方的标签和色块都由本区块管理。");
    hero->setActionText("示例");
    hero->begin();
    KTag* tag = new KTag(x + kGap + 18, y + 144, 92, 28, "Content");
    tag->setAccentColor(KThemeManager::instance().theme().success);
    KColorSwatch* swatch = new KColorSwatch(x + kGap + 124, y + 144, 136, 28, "Theme primary");
    swatch->setSelected(true);
    hero->end();

    // KCardGrid 按列数自动排布卡片，最后一个字段为 false 的卡片不可选择。
    KCardGrid* cards = new KCardGrid(x + kGap, y + 212, std::max(300, w / 2 - 22), h - 226, "Cards");
    cards->setColumns(2);
    cards->setItems({
        { "Reusable", "Self-painted card shell", "API", true },
        { "Readable", "Consistent spacing and hierarchy", "UI", true },
        { "Selectable", "Hover and active states", "UX", true },
        { "Disabled", "Muted but stable", "state", false }
    });
    cards->setActiveIndex(1);

    const int right_x = x + w / 2 + 8;
    const int right_w = w / 2 - 22;
    const int inspector_h = std::max(136, h - 226 - 118 - kGap);
    // KInspectorPanel 用分区组织字段；外层是分区，内层是字段和值。
    KInspectorPanel* inspector = new KInspectorPanel(right_x, y + 212, right_w, inspector_h, "Inspector");
    inspector->setSections({
        { "Appearance", { { "Theme", "Light", "token", true }, { "Accent", "Primary", "bind", false }, { "Density", "Comfort", "", true } }, true },
        { "Behavior", { { "Callbacks", "FLTK", "event", true }, { "Ownership", "Caller", "ptr", true } }, true }
    });

    // KAccordion 每项的最后两个值分别控制初始展开状态和可用状态。
    KAccordion* accordion = new KAccordion(right_x, y + 212 + inspector_h + kGap, right_w, 118, "Accordion");
    accordion->setSections({ { "显示选项", "单击标题折叠或展开。", true, true }, { "快捷键", "这里可以放第二组说明。", false, true } });
    return FinishPage(page);
}

// 非模态小窗在回调结束后仍需存活。把窗口和定时器交给卡片的回调数据管理。
// 替换预览或销毁页面时撤销定时器，避免回调访问已经销毁的窗口。
struct Preview : Fl_Callback_User_Data {
    std::unique_ptr<Fl_Window> window;
    static void close(void* data) {
        auto* self = static_cast<Preview*>(data);
        Fl::remove_timeout(close, self);
        self->window.reset();
    }
    ~Preview() override { close(this); }
};

Fl_Group* CreateOverlayPage(int x, int y, int w, int h) {
    auto* page = CreatePage(x, y, w, h, "弹层");
    AddHeader(x + kGap, y + kGap, w - 2 * kGap, "弹窗与遮罩", "单击卡片打开示例。前三种预览两秒后关闭，菜单和对话框可按 Esc 取消。");

    // 回调数据的所有权由 callback 的第三个参数 true 交给控件。
    auto* cards = new KCardGrid(x + kGap, y + 86, w - 2 * kGap, 194);
    cards->setColumns(3);
    cards->setItems({
        { "通知", "KToast", "打开", true }, { "提示", "KTooltip", "打开", true },
        { "气泡", "KPopover", "打开", true }, { "抽屉", "KDrawer", "打开", true },
        { "菜单", "KContextMenu", "打开", true }, { "确认框", "KModalDialog", "打开", true }
    });
    cards->callback([](Fl_Widget* sender, void* data) {
        auto* preview = static_cast<Preview*>(data);
        Preview::close(preview);
        // 子控件用窗口内坐标，独立浮窗使用屏幕坐标。
        auto* owner = sender->window();
        const int cx = owner->x_root() + owner->w() / 2;
        const int cy = owner->y_root() + owner->h() / 2;
        switch (static_cast<KCardGrid*>(sender)->activeIndex()) {
        case 0: {
            auto* toast = new KToast(0, 0, 280, 48);
            preview->window.reset(toast);
            toast->setKind(KToastKind::Success);
            toast->showAt(cx - 140, cy, "设置已保存");
            break;
        }
        case 1: {
            auto* tip = new KTooltip(0, 0, 240, 38);
            preview->window.reset(tip);
            tip->setText("可在这里显示快捷键或操作提示");
            tip->showAt(Fl::event_x_root() + 10, Fl::event_y_root() + 16);
            break;
        }
        case 2: {
            auto* bubble = new KPopover(0, 0, 300, 106);
            preview->window.reset(bubble);
            bubble->setTitle("同步详情");
            bubble->setContent("已同步 3 个文件，全部成功。");
            bubble->showAt(Fl::event_x_root() - 150, Fl::event_y_root() + 16);
            break;
        }
        case 3: {
            // 抽屉自行定位在主窗口右侧。局部对象存活到关闭按钮结束这个模态循环。
            KDrawer drawer(owner->x_root() + owner->w() - 320, owner->y_root() + 48,
                304, owner->h() - 72, "显示选项");
            drawer.setSide(KDrawerSide::Right);
            drawer.setContent("在抽屉里放置次要操作。");
            drawer.begin();
            new KCheckBox(16, 112, 260, 32, "显示辅助线");
            auto* close = new KButton(16, 166, 120, 32, "关闭抽屉");
            close->callback([](Fl_Widget*, void* d) { static_cast<KDrawer*>(d)->hideDrawer(); }, &drawer);
            drawer.end();
            drawer.set_modal();
            drawer.showDrawer();
            while (drawer.shown()) Fl::wait();
            return;
        }
        case 4: {
            // 每项依次是文字、快捷键提示、是否可用、是否分隔线、是否勾选。
            KContextMenu menu(0, 0, 210, 120);
            menu.setItems({ { "切换深浅色", "" }, { "禁用项", "", false },
                            { "", "", false, true }, { "启用提示", "", true, false, true } });
            const int index = menu.popup(Fl::event_x_root(), Fl::event_y_root());
            if (index == 0) KThemeManager::instance().ToggleMode();
            if (index == 3) KShowMessage("提示", "操作提示已启用。");
            return;
        }
        case 5: {
            KModalDialog dialog(0, 0, 380, 190, "确认切换");
            dialog.setMessage("现在切换窗口的深浅色主题吗？");
            dialog.setPrimaryText("切换");
            dialog.setSecondaryText("取消");
            // 主按钮返回 1，次按钮返回 0，按 Esc 返回 -1。
            if (dialog.runModal() == 1) KThemeManager::instance().ToggleMode();
            return;
        }
        }
        // showAt 只负责显示。这里由 FLTK 事件循环计时，期间主窗口仍可交互。
        Fl::add_timeout(2.0, Preview::close, preview);
    }, new Preview, true);

    // 遮罩是当前页的子控件；放在内容之后创建，才能画在内容上方。
    const int col = (w - 4 * kGap) / 3;
    const int a = x + kGap, b = a + col + kGap, c = b + col + kGap;
    auto* dim = AddSection(a, y + 302, col, 190, "KOverlayMask", "仅改变视觉效果");
    dim->begin();
    auto* shade = new KOverlayMask(a + 12, y + 370, col - 24, 100);
    shade->setOpacity(0.4);
    shade->setVisible(true);
    dim->end();
    auto* host = AddSection(b, y + 302, col, 190, "KModalMask", "拦截遮罩区域内的鼠标事件");
    host->begin();
    auto* mask = new KModalMask(b + 12, y + 370, col - 24, 100);
    mask->setMessage("操作已锁定");
    mask->setVisible(true);
    host->end();
    auto* box = AddSection(c, y + 302, col, 190, "KLoadingOverlay", "进度使用 0 到 1 的小数");
    box->begin();
    auto* loading = new KLoadingOverlay(c + 12, y + 370, col - 24, 100, "加载资源");
    loading->setLoading(true);
    loading->setProgress(0.64);
    loading->setStep(3);
    box->end();
    auto* toggle = new KButton(b, y + 510, col, 34, "显示或隐藏遮罩", KBUTTON_LIGHT);
    toggle->callback([](Fl_Widget*, void* data) {
        auto* mask = static_cast<KModalMask*>(data);
        mask->setVisible(!mask->visibleMask());
    }, mask);
    auto* slider = new KSlider(c, y + 510, col, 34);
    slider->bounds(0, 1);
    slider->value(0.64);
    slider->when(FL_WHEN_CHANGED);
    slider->callback([](Fl_Widget* w, void* data) {
        static_cast<KLoadingOverlay*>(data)->setProgress(static_cast<KSlider*>(w)->value());
    }, loading);
    return FinishPage(page);
}

Fl_Group* CreateDataPage(int x, int y, int w, int h) {
    Fl_Group* page = CreatePage(x, y, w, h, "Data");
    AddHeader(x + kGap, y + kGap, w - kGap * 2, "数据展示", "列表、属性表、可过滤的树和空状态操作。");

    // KListView 每行可显示标题、说明和右侧信息。false 表示该行禁用。
    KListView* list = new KListView(x + kGap, y + 78, w / 2 - 22, 174, "List");
    list->setItems({ { "Design token", "Primary color changed", "now", true }, { "SVG cache", "Theme-aware icon loaded", "1m", true }, { "Disabled row", "Read-only state", "old", false } });
    list->setActiveIndex(0);

    // KPropertyGrid 用名称和值成对展示属性，先指定名称列的宽度。
    KPropertyGrid* props = new KPropertyGrid(x + w / 2 + 8, y + 78, w / 2 - 22, 174, "Properties");
    props->setNameColumnWidth(128);
    props->setProperties({ { "Component", "KPropertyGrid" }, { "Rows", "Configurable" }, { "Editing", "Host-managed" }, { "Theme", "KThemeManager" } });

    // 过滤仅影响树的可见行，清空过滤词可以恢复整棵树。
    KTreeView* tree = new KTreeView(x + kGap, y + 268, w / 2 - 22, h - 282, "Enhanced tree");
    tree->setItems({ { "Root", true, true, { { "Filtered child", true, true, {}, "*", "match" }, { "Muted child", true, false, {}, "", "off" } }, "", "2" } });
    tree->setFilterText("child");

    // KEmptyState 可以在列表没有结果时提供操作入口。这里用回调清空左边树的过滤条件。
    KEmptyState* empty = new KEmptyState(x + w / 2 + 8, y + 268, w / 2 - 22, h - 282, "没有匹配结果");
    empty->setDescription("单击下方按钮清空左侧树的过滤条件。");
    empty->setActionText("重置过滤");
    empty->callback([](Fl_Widget*, void* data) {
        static_cast<KTreeView*>(data)->setFilterText("");
    }, tree);
    return FinishPage(page);
}

Fl_Group* CreateVisualPage(int x, int y, int w, int h) {
    Fl_Group* page = CreatePage(x, y, w, h, "Visual");
    AddHeader(x + kGap, y + kGap, w - kGap * 2, "可视化", "统计卡片、进度环、迷你图表、时间线、头像与加载占位。");

    // KStatCard 把主值、描述和图标组合成统计卡片。
    KStatCard* stat = new KStatCard(x + kGap, y + 78, 210, 112, "Revenue");
    stat->setValue("$42.8K");
    stat->setCaption("+12.4% this cycle");
    stat->setIconName("business/chart_bar_line");

    // KMetricCard 的趋势标志表示变化是否有利。例如延迟下降是好事。
    KMetricCard* metric = new KMetricCard(x + 238, y + 78, 210, 112, "Latency");
    metric->setValue("128 ms");
    metric->setTrend("-8 ms", true);

    // 进度环使用 0 到 1 的比例，中心文字单独设置。
    KProgressRing* ring = new KProgressRing(x + 462, y + 78, 126, 112, "64%");
    ring->setValue(0.64);

    // KMiniChart 按传入顺序连接采样值，调用 setValues 可整体刷新。
    KMiniChart* chart = new KMiniChart(x + 602, y + 78, std::max(160, w - 616), 112, "Chart");
    chart->setValues({ 12, 18, 15, 24, 22, 30, 28, 34 });

    // 时间线中的第三个字段表示该项是否完成。
    KTimeline* timeline = new KTimeline(x + kGap, y + 206, w / 2 - 22, h - 220, "Timeline");
    timeline->setItems({ { "创建", "填写任务信息", true }, { "审核", "等待确认", false }, { "完成", "归档任务", false } });

    KSection* identity = AddSection(x + w / 2 + 8, y + 206, w / 2 - 22, h - 220, "身份与状态", "头像、徽标、标签、图标按钮和骨架屏。");
    identity->begin();
    // KAvatar 从名字生成头像，setOnline 控制在线标记。KBadge 展示数量，KTag 展示状态。
    KAvatar* avatar = new KAvatar(x + w / 2 + 28, y + 274, 48, 48, "Ada Lovelace");
    avatar->setOnline(true);
    KBadge* badge = new KBadge(x + w / 2 + 92, y + 282, 56, 28, "12");
    KTag* tag = new KTag(x + w / 2 + 164, y + 282, 88, 28, "Stable");
    // KIconButton 优先使用 SVG；setIcon 提供找不到资源时的备用文字。
    KIconButton* icon = new KIconButton(x + w / 2 + 268, y + 278, 130, 36, "SVG icon");
    icon->setIconName("system/settings_6_line");
    icon->setIcon("#");
    // KSkeleton 在内容尚未加载时绘制占位行；数据就绪后可调用 hide()。
    auto* skeleton = new KSkeleton(x + w / 2 + 28, y + 350, w / 2 - 62, 112);
    skeleton->setLineCount(3);
    skeleton->setAvatarVisible(true);
    skeleton->setPhase(18);
    identity->end();
    return FinishPage(page);
}

Fl_Group* CreateInputPage(int x, int y, int w, int h) {
    Fl_Group* page = CreatePage(x, y, w, h, "Input helpers");
    AddHeader(x + kGap, y + kGap, w - kGap * 2, "输入辅助", "输入搜索词、选择分类、切换开关，或单击带图标的按钮。");

    // KSearchBox 的构造文字是占位提示，setText 写入实际搜索词。
    KSearchBox* search = new KSearchBox(x + kGap, y + 86, std::max(260, w / 2 - 22), 36, "搜索组件");
    search->setText("theme");

    // 分段选择器一次选一项，读取 activeIndex() 即可得到当前选项。
    KSegmentedControl* segments = new KSegmentedControl(x + kGap, y + 142, std::max(260, w / 2 - 22), 38);
    segments->setItems({ "全部", "稳定", "新增", "弃用" });
    segments->setActiveIndex(1);

    // 同一行的色块和开关共享可用宽度，窗口缩小时仍留出间隔。
    const int columnWidth = std::max(260, w / 2 - 22);
    const int switchWidth = std::min(180, columnWidth / 3);
    const int swatchWidth = std::min(170, (columnWidth - switchWidth - 2 * kGap) / 2);
    const int primaryX = x + kGap + switchWidth + kGap;
    // KSwitch 使用布尔值表示开关；setTexts 分别指定开启和关闭时的文字。
    KSwitch* sw = new KSwitch(x + kGap, y + 202, switchWidth, 36, "启用");
    sw->setChecked(true);
    sw->setTexts("开", "关");

    // KColorSwatch 分开设置颜色与选中状态，也可直接使用当前主题中的语义色。
    KColorSwatch* primary = new KColorSwatch(primaryX, y + 202, swatchWidth, 36, "Primary");
    primary->setSelected(true);
    KColorSwatch* danger = new KColorSwatch(primaryX + swatchWidth + kGap, y + 202, swatchWidth, 36, "Danger");
    danger->setSwatchColor(KThemeManager::instance().theme().danger);

    KSection* iconApi = AddSection(x + w / 2 + 8, y + 86, w / 2 - 22, 152, "SVG 图标", "从图标库加载资源，缺失时使用备用字符。");
    iconApi->begin();
    KIconButton* settings = new KIconButton(x + w / 2 + 28, y + 154, 164, 38, "设置");
    settings->setIconName("system/settings_6_line");
    settings->setIcon("#");
    KIconButton* warning = new KIconButton(x + w / 2 + 206, y + 154, 164, 38, "警告");
    warning->setIconName("system/warning_line");
    warning->setIconColorRole(KIconColorRole::Warning);
    warning->setIcon("!");
    iconApi->end();

    // 搜索框把最新查询交给回调。setText 会复制字符串，不会引用临时缓冲区。
    auto* result = new KText(x + kGap, y + 264, w / 2 - 22, 32, "试试输入关键字");
    search->callback([](Fl_Widget* sender, void* data) {
        auto* field = static_cast<KSearchBox*>(sender);
        static_cast<KText*>(data)->setText("搜索词：" + field->text());
    }, result);
    // KChip 适合多选过滤器。setSelected 设置默认选中状态，selected() 读取当前值。
    auto* chip = new KChip(x + kGap, y + 316, 156, 34, "只看已启用");
    chip->setSelected(true);
    chip->callback([](Fl_Widget* sender, void* data) {
        bool checked = static_cast<KChip*>(sender)->selected();
        static_cast<KText*>(data)->setText(checked ? "仅显示已启用项" : "显示全部项目");
    }, result);
    // KIcon 解析分类和文件名；找不到文件时，按钮使用 setIcon 指定的备用字符。
    auto* path = new KText(x + w / 2 + 8, y + 264, w / 2 - 22, 32);
    path->setText(KIcon::ResolveSvgPath("system/settings_6_line").empty()
        ? "未找到设置图标，使用备用字符" : "已找到设置图标");
    settings->callback([](Fl_Widget*, void*) { KShowMessage("设置", "可以在此打开设置窗口。"); });
    warning->callback([](Fl_Widget*, void*) { KShowMessage("提示", "图标颜色来自当前主题。"); });
    return FinishPage(page);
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
    addPage("基础", CreateBasicsPage);
    addPage("布局", CreateLayoutPage);
    new DemoPage("表格", [state] { return BuildCoreTablePage(state); });
    addPage("输入", CreateInputPage);
    addPage("导航", CreateNavigationPage);
    addPage("容器", CreateContainerPage);
    addPage("弹层", CreateOverlayPage);
    addPage("数据", CreateDataPage);
    addPage("可视化", CreateVisualPage);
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
