#include "KShowcasePages.h"

#include <KswordGUI.h>

#include <algorithm>
#include <memory>

namespace {
constexpr int kGap = 14;
constexpr int kHeaderH = 52;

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
    KSectionHeader* header = new KSectionHeader(x, y, w, kHeaderH, title);
    header->setSubtitle(subtitle);
    return header;
}

// KSection 构造后已关闭分组，添加子控件时要再次 begin()。
KSection* AddSection(int x, int y, int w, int h, const char* title, const char* subtitle) {
    KSection* section = new KSection(x, y, w, h, title);
    section->setSubtitle(subtitle);
    return section;
}
}

namespace KShowcasePages {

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

std::vector<Fl_Group*> CreateAllPages(int x, int y, int w, int h) {
    std::vector<Fl_Group*> pages;
    // 批量创建所有内容页。主窗口按需构建单页，可避免启动时一次创建全部控件。
    pages.push_back(CreateBasicsPage(x, y, w, h));
    pages.push_back(CreateLayoutPage(x, y, w, h));
    pages.push_back(CreateNavigationPage(x, y, w, h));
    pages.push_back(CreateContainerPage(x, y, w, h));
    pages.push_back(CreateOverlayPage(x, y, w, h));
    pages.push_back(CreateDataPage(x, y, w, h));
    pages.push_back(CreateVisualPage(x, y, w, h));
    pages.push_back(CreateInputPage(x, y, w, h));
    return pages;
}

} // namespace KShowcasePages
