#include "KswordStyle.h"
#include "fl_draw.H"
#include <cstdint>
#include "Fl_Input.H"
#include "Fl_Check_Button.H"
#include "Fl_Slider.H"
#include "Fl_Box.H"
#include "Fl_Group.H"
#include "Fl_Choice.H"
#include "Fl_Output.H"
#include "Fl_Progress.H"
#include "Fl_Window.H"
#include "fl_message.H"
#include "Fl_Multiline_Input.H"
#include "Fl_Round_Button.H"
#include "Fl_Toggle_Button.H"
#include "Fl_Scroll.H"
#include "Fl_Tabs.H"

// ===================== 自定义FlatButton基础实现 =====================
FlatButton::FlatButton(int x, int y, int w, int h, const char* label,KButtonType type)
    : Fl_Button(x, y, w, h, label),btn_type_(type)
{
}

void FlatButton::draw() {
    // Determine hover by current mouse position (more reliable across events)
    int mx = Fl::event_x();
    int my = Fl::event_y();
    bool is_hover = (mx >= this->x() && mx < this->x() + this->w() && my >= this->y() && my < this->y() + this->h());
    bool is_pressed = this->value() != 0;

    Fl_Color bg, text_color, border_color;

    // 根据按钮类型设置基础配色
    switch (btn_type_) {
    case KBUTTON_HEAVY: // 加重按钮：蓝底白字
        bg = COLOR_PRIMARY;
        text_color = FL_WHITE;
        border_color = COLOR_BORDER;
        // 按下/悬停态调整
        if (this->active()) {
            if (is_pressed) bg = COLOR_PRIMARY_DARK;
            else if (is_hover) bg = COLOR_PRIMARY_LIGHT;
        }
        else {
            bg = fl_rgb_color(150, 180, 255); // 禁用态
        }
        break;
            
    case KBUTTON_LIGHT: // 普通按钮：白底+蓝边框+蓝字
        bg = FL_WHITE;
        text_color = COLOR_PRIMARY;
        border_color = COLOR_BORDER_BLUE;
        // 按下/悬停态：背景浅蓝
        if (this->active() && (is_pressed || is_hover)) {
            bg = COLOR_PUSHED_DOWN;
            text_color = FL_BLACK;
        }
        break;

    case KBUTTON_SIMPLE: // 简单按钮：白底+黑边框+黑字
        bg = FL_WHITE;
        text_color = COLOR_TEXT;
        border_color = COLOR_BORDER_BLACK;
        // 按下/悬停态：背景浅灰
        if (this->active() && (is_pressed || is_hover)) {
            bg = COLOR_PUSHED_DOWN;
        }
        break;

    default: // 默认加重按钮
        bg = COLOR_PRIMARY;
        text_color = FL_WHITE;
        border_color = COLOR_BORDER;
        break;
    }

    // 应用样式
    this->color(bg);
    this->box(FL_FLAT_BOX);
    this->labelcolor(text_color);
    this->labelfont(FL_HELVETICA);
    this->labelsize(12);

    // 绘制按钮主体
    Fl_Button::draw();

    // 绘制边框（不同样式对应不同边框色）
    fl_color(border_color);
    fl_rect(this->x(), this->y(), this->w(), this->h());
}

// ===================== 【核心】样式工厂函数实现（统一设置样式） =====================
// 1. 按钮工厂：所有按钮的样式都在这里改
FlatButton* KCreateButton(int x, int y, int w, int h, const char* label, KButtonType type /*= KBUTTON_HEAVY*/) {
    FlatButton* btn = new FlatButton(x, y, w, h, label,type);
    // 统一样式：改这里 → 所有按钮自动生效
    btn->box(FL_FLAT_BOX);
    btn->color(COLOR_PRIMARY);
    btn->labelcolor(FL_WHITE);
    btn->labelfont(FL_HELVETICA);
    btn->labelsize(12);
    // make button respond visually to keyboard focus
    btn->when(FL_WHEN_RELEASE);
    return btn;
}

// 2. 输入框工厂：所有输入框的样式都在这里改
Fl_Input* KCreateInput(int x, int y, int w, int h, const char* label) {
    Fl_Input* input = new Fl_Input(x, y, w, h, label);
    // 统一样式：改这里 → 所有输入框自动生效
    input->box(FL_BORDER_BOX);
    input->color(FL_WHITE);
    input->textcolor(COLOR_TEXT);
    input->selection_color(COLOR_PRIMARY_LIGHT);
    input->labelfont(FL_HELVETICA);
    input->labelsize(12);
    input->textfont(FL_HELVETICA);
    input->textsize(12);
    return input;
}

// 3. 复选框工厂：所有复选框的样式都在这里改
Fl_Check_Button* KCreateCheckBox(int x, int y, int w, int h, const char* label) {
    Fl_Check_Button* cb = new Fl_Check_Button(x, y, w, h, label);
    // 统一样式：改这里 → 所有复选框自动生效
    cb->box(FL_FLAT_BOX);
    cb->color(COLOR_WINDOW_BG);
    cb->labelcolor(COLOR_TEXT);
    cb->labelfont(FL_HELVETICA);
    cb->labelsize(12);
    // ensure checkbox toggles on click release
    cb->when(FL_WHEN_CHANGED | FL_WHEN_RELEASE);
    return cb;
}

// 4. 滑块工厂：所有滑块的样式都在这里改
FlatSlider::FlatSlider(int x, int y, int w, int h)
    : Fl_Slider(x, y, w, h) {
    this->box(FL_BORDER_BOX);
    this->color(FL_WHITE);
    this->labelcolor(COLOR_PRIMARY);
    this->slider(FL_FLAT_BOX);
    this->selection_color(COLOR_PRIMARY);
    this->labelfont(FL_HELVETICA);
    this->labelsize(12);
    this->type(FL_HORIZONTAL);
}

// ===================== 修改后的滑块创建函数 =====================
FlatSlider* KCreateSlider(int x, int y, int w, int h) {
    FlatSlider* slider = new FlatSlider(x, y, w, h);
    return slider;
}
// 5. 静态文本工厂：所有文本的样式都在这里改
Fl_Box* KCreateText(int x, int y, int w, int h, const char* label) {
    Fl_Box* text = new Fl_Box(x, y, w, h, label);
    // 统一样式：改这里 → 所有静态文本自动生效
    text->box(FL_FLAT_BOX);
    text->color(COLOR_WINDOW_BG);
    text->labelcolor(COLOR_TEXT);
    text->labelfont(FL_HELVETICA);
    text->labelsize(12);
    return text;
}

Fl_Group* KCreatePanel(int x, int y, int w, int h, const char* label) {
    Fl_Group* panel = new Fl_Group(x, y, w, h, label);
    panel->box(FL_FLAT_BOX);
    panel->color(COLOR_BACKGROUND); // 面板统一背景色
    panel->labelcolor(COLOR_TEXT);
    panel->labelfont(FL_HELVETICA);
    panel->labelsize(12);
    return panel;
}

Fl_Choice* KCreateChoice(int x, int y, int w, int h, const char* label) {
    Fl_Choice* choice = new Fl_Choice(x, y, w, h, label);
    choice->box(FL_BORDER_BOX);
    choice->color(FL_WHITE);
    choice->textcolor(COLOR_TEXT);
    choice->selection_color(COLOR_PRIMARY_LIGHT);
    choice->labelfont(FL_HELVETICA);
    choice->labelsize(12);
    choice->textfont(FL_HELVETICA);
    choice->textsize(12);
    return choice;
}

void KChoiceSetItems(Fl_Choice* choice, const std::vector<std::string>& items, int selected) {
    if (!choice) {
        return;
    }
    choice->clear();
    for (const auto& item : items) {
        choice->add(item.c_str());
    }
    if (!items.empty()) {
        if (selected < 0) {
            selected = 0;
        }
        if (selected >= (int)items.size()) {
            selected = (int)items.size() - 1;
        }
        choice->value(selected);
    }
}

Fl_Output* KCreateOutput(int x, int y, int w, int h, const char* label) {
    Fl_Output* output = new Fl_Output(x, y, w, h, label);
    output->box(FL_BORDER_BOX);
    output->color(FL_WHITE);
    output->textcolor(COLOR_TEXT);
    output->labelfont(FL_HELVETICA);
    output->labelsize(12);
    output->textfont(FL_HELVETICA);
    output->textsize(12);
    return output;
}

Fl_Progress* KCreateProgress(int x, int y, int w, int h, const char* label) {
    // 进度条统一样式
    Fl_Progress* progress = new Fl_Progress(x, y, w, h, label);
    progress->box(FL_BORDER_BOX);
    progress->color(FL_WHITE);
    progress->selection_color(COLOR_PRIMARY);
    progress->labelfont(FL_HELVETICA);
    progress->labelsize(12);
    progress->minimum(0);
    progress->maximum(100);
    return progress;
}

// 单选按钮工厂
Fl_Round_Button* KCreateRadioButton(int x, int y, int w, int h, const char* label) {
    Fl_Round_Button* radio = new Fl_Round_Button(x, y, w, h, label);
    radio->box(FL_FLAT_BOX);
    radio->color(COLOR_WINDOW_BG);
    radio->labelcolor(COLOR_TEXT);
    radio->labelfont(FL_HELVETICA);
    radio->labelsize(12);
    return radio;
}

// 切换按钮工厂
Fl_Toggle_Button* KCreateToggleButton(int x, int y, int w, int h, const char* label) {
    Fl_Toggle_Button* toggle = new Fl_Toggle_Button(x, y, w, h, label);
    toggle->box(FL_BORDER_BOX);
    toggle->color(FL_WHITE);
    toggle->selection_color(COLOR_PRIMARY_LIGHT);
    toggle->labelcolor(COLOR_TEXT);
    toggle->labelfont(FL_HELVETICA);
    toggle->labelsize(12);
    toggle->when(FL_WHEN_CHANGED | FL_WHEN_RELEASE);
    return toggle;
}

// 滚动容器工厂
Fl_Scroll* KCreateScroll(int x, int y, int w, int h, const char* label) {
    return KCreateScrollArea(x, y, w, h, label);
}

// 标签页容器工厂
Fl_Tabs* KCreateTabs(int x, int y, int w, int h, const char* label) {
    Fl_Tabs* tabs = new FlatTabs(x, y, w, h, label);
    tabs->box(FL_FLAT_BOX);
    tabs->color(COLOR_WINDOW_BG);
    tabs->labelcolor(COLOR_TEXT);
    tabs->labelfont(FL_HELVETICA);
    tabs->labelsize(12);
    return tabs;
}

FlatTabs::FlatTabs(int x, int y, int w, int h, const char* label)
    : Fl_Tabs(x, y, w, h, label) {
    tab_align(FL_ALIGN_CENTER);
}

void FlatTabs::draw_tab(int x1, int x2, int W, int H, Fl_Widget* o, int flags, int sel) {
    (void)flags;
    if (!o || x2 <= x1) {
        return;
    }

    int tab_w = x2 - x1;
    int tab_y = y();
    bool is_selected = (o == value());
    Fl_Color bg = is_selected ? COLOR_PRIMARY : COLOR_BACKGROUND;
    Fl_Color text_color = is_selected ? FL_WHITE : COLOR_TEXT;

    fl_push_clip(x1, tab_y, tab_w, H);
    fl_color(bg);
    fl_rectf(x1, tab_y, tab_w, H);

    fl_color(COLOR_BORDER);
    fl_rect(x1, tab_y, tab_w, H);

    fl_color(text_color);
    fl_font(o->labelfont(), o->labelsize());
    fl_draw(o->label(), x1 + 8, tab_y, tab_w - 16, H, FL_ALIGN_CENTER);
    fl_pop_clip();
}

void FlatTabs::draw() {
    Fl_Tabs::draw();
    int tab_h = tab_height();
    if (tab_h > 0) {
        int line_y = y() + tab_h - 1;
        fl_color(COLOR_WINDOW_BG);
        fl_rectf(x(), line_y, w(), 2);
    }
}

Fl_Group* KCreateTabPage(int x, int y, int w, int h, const char* label) {
    Fl_Group* tab = new Fl_Group(x, y, w, h, label);
    tab->box(FL_FLAT_BOX);
    tab->color(COLOR_WINDOW_BG);
    tab->labelcolor(COLOR_TEXT);
    tab->labelfont(FL_HELVETICA);
    tab->labelsize(12);
    return tab;
}

Fl_Scroll* KCreateScrollArea(int x, int y, int w, int h, const char* label) {
    Fl_Scroll* scroll = new Fl_Scroll(x, y, w, h, label);
    scroll->box(FL_BORDER_BOX);
    scroll->color(COLOR_WINDOW_BG);
    scroll->labelcolor(COLOR_TEXT);
    scroll->labelfont(FL_HELVETICA);
    scroll->labelsize(12);
    return scroll;
}

static void CloseMessageCallback(Fl_Widget* widget, void* data) {
    Fl_Window* win = static_cast<Fl_Window*>(data);
    if (win) {
        win->hide();
    }
}

void KShowMessage(const char* title, const char* message) {
    Fl_Window dialog(360, 160, title ? title : "消息");
    dialog.set_modal();
    SetWindowStyle(&dialog);

    Fl_Box msg(20, 20, 320, 70, message ? message : "");
    msg.box(FL_FLAT_BOX);
    msg.labelcolor(COLOR_TEXT);
    msg.labelfont(FL_HELVETICA);
    msg.labelsize(12);
    msg.align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE);

    FlatButton ok(130, 105, 100, 35, u8"确定", KBUTTON_HEAVY);
    ok.callback(CloseMessageCallback, &dialog);

    dialog.end();
    dialog.show();
    while (dialog.shown()) {
        Fl::wait();
    }
}

// ===================== 全局样式初始化 =====================
void InitFlatThemeGlobal() {
    // 全局字体与基本颜色
    // 注意：颜色统一从 KswordStyle.h 的颜色常量读取
    Fl::set_font(FL_HELVETICA, "Microsoft YaHei");
    Fl::set_font(FL_HELVETICA_BOLD, "Microsoft YaHei");
    fl_font(FL_HELVETICA, 12);
    fl_color(COLOR_TEXT);
}

void SetWindowStyle(Fl_Window* win) {
    // 窗口背景统一为面板背景色，避免纯白刺眼
    win->color(COLOR_WINDOW_BG);
    win->labelcolor(COLOR_TEXT);
    // 全局背景兜底（父窗口可能为空）
    if (win->parent()) {
        win->parent()->color(COLOR_WINDOW_BG);
    }
}

FlatTable::FlatTable(int x, int y, int w, int h, const char* label)
    : Fl_Table(x, y, w, h, label),
    col_labels_(),
    cells_(),
    row_context_menu_callbacks_(),
    cell_context_menu_callbacks_(),
    row_height_(24),
    col_width_(120),
    context_menu_x_(0),
    context_menu_y_(0) {
    this->cols(0);
    this->rows(0);
    this->col_header(1);
    this->row_header(0);
    this->col_resize(1);
    this->row_resize(0);
    this->col_header_height(26);
    this->row_height_all(row_height_);
    this->col_width_all(col_width_);
    this->selection_color(COLOR_PRIMARY_LIGHT);
    this->box(FL_NO_BOX);
}

void FlatTable::ensure_size(int rows, int cols) {
    if (rows < 0 || cols < 0) {
        return;
    }
    if (this->rows() != rows) {
        this->rows(rows);
    }
    if (this->cols() != cols) {
        this->cols(cols);
    }
    if ((int)col_labels_.size() != cols) {
        col_labels_.resize(cols);
    }
    if ((int)cells_.size() != rows) {
        cells_.resize(rows);
    }
    for (auto& row : cells_) {
        if ((int)row.size() != cols) {
            row.resize(cols);
        }
    }
    if ((int)row_context_menu_callbacks_.size() != rows) {
        row_context_menu_callbacks_.resize(rows);
    }
    if ((int)cell_context_menu_callbacks_.size() != rows) {
        cell_context_menu_callbacks_.resize(rows);
    }
    for (auto& row_callbacks : cell_context_menu_callbacks_) {
        if ((int)row_callbacks.size() != cols) {
            row_callbacks.resize(cols);
        }
    }
}

void FlatTable::set_size(int rows, int cols) {
    ensure_size(rows, cols);
    this->row_height_all(row_height_);
    this->col_width_all(col_width_);
    redraw();
}

void FlatTable::set_col_header_label(int col, const char* label) {
    if (col < 0) {
        return;
    }
    int target_cols = std::max(this->cols(), col + 1);
    ensure_size(this->rows(), target_cols);
    col_labels_[col] = label ? label : "";
    redraw();
}

const char* FlatTable::col_header_label(int col) const {
    if (col >= 0 && col < (int)col_labels_.size()) {
        return col_labels_[col].c_str();
    }
    return "";
}

void FlatTable::set_cell(int row, int col, const char* text) {
    if (row < 0 || col < 0) {
        return;
    }
    int target_rows = std::max(this->rows(), row + 1);
    int target_cols = std::max(this->cols(), col + 1);
    ensure_size(target_rows, target_cols);
    cells_[row][col] = text ? text : "";
    redraw();
}

const char* FlatTable::cell(int row, int col) const {
    if (row >= 0 && row < (int)cells_.size() && col >= 0 && col < (int)cells_[row].size()) {
        return cells_[row][col].c_str();
    }
    return "";
}

void FlatTable::set_row_height(int h) {
    if (h <= 0) {
        return;
    }
    row_height_ = h;
    this->row_height_all(row_height_);
    redraw();
}

void FlatTable::set_col_width(int w) {
    if (w <= 0) {
        return;
    }
    col_width_ = w;
    this->col_width_all(col_width_);
    redraw();
}

void FlatTable::set_row_context_menu_callback(int row, ContextMenuCallback callback, void* user_data) {
    if (row < 0) {
        return;
    }
    int target_rows = std::max(this->rows(), row + 1);
    ensure_size(target_rows, this->cols());
    row_context_menu_callbacks_[row].callback = callback;
    row_context_menu_callbacks_[row].user_data = user_data;
}

void FlatTable::set_cell_context_menu_callback(int row, int col, ContextMenuCallback callback, void* user_data) {
    if (row < 0 || col < 0) {
        return;
    }
    int target_rows = std::max(this->rows(), row + 1);
    int target_cols = std::max(this->cols(), col + 1);
    ensure_size(target_rows, target_cols);
    cell_context_menu_callbacks_[row][col].callback = callback;
    cell_context_menu_callbacks_[row][col].user_data = user_data;
}

void FlatTable::context_menu_position(int& x, int& y) const {
    x = context_menu_x_;
    y = context_menu_y_;
}

bool FlatTable::trigger_context_menu_callback(int row, int col) {
    if (row < 0 || row >= this->rows()) {
        return false;
    }

    ensure_size(this->rows(), this->cols());

    if (col >= 0 && col < this->cols()) {
        ContextMenuBinding& cell_binding = cell_context_menu_callbacks_[row][col];
        if (cell_binding.callback) {
            cell_binding.callback(this, row, col, cell_binding.user_data);
            return true;
        }
    }

    ContextMenuBinding& row_binding = row_context_menu_callbacks_[row];
    if (row_binding.callback) {
        row_binding.callback(this, row, col, row_binding.user_data);
        return true;
    }
    return false;
}

void FlatTable::draw() {
    ensure_size(this->rows(), this->cols());
    Fl_Table::draw();
}

int FlatTable::handle(int event) {
    if (event == FL_PUSH && Fl::event_button() == FL_RIGHT_MOUSE) {
        context_menu_x_ = Fl::event_x_root();
        context_menu_y_ = Fl::event_y_root();
        int row = -1;
        int col = -1;
        ResizeFlag resize_flag = RESIZE_NONE;
        TableContext context = cursor2rowcol(row, col, resize_flag);

        if (context == CONTEXT_CELL) {
            if (trigger_context_menu_callback(row, col)) {
                return 1;
            }
        }
        else if (context == CONTEXT_ROW_HEADER) {
            if (trigger_context_menu_callback(row, -1)) {
                return 1;
            }
        }
    }
    return Fl_Table::handle(event);
}

namespace {
struct PopupMenuState {
    int selected = -1;
    Fl_Window* window = nullptr;
};

class PopupMenuWindow : public Fl_Window {
public:
    explicit PopupMenuWindow(int x, int y, int w, int h)
        : Fl_Window(x, y, w, h) {
    }

    int handle(int event) override {
        if (event == FL_PUSH) {
            int ex = Fl::event_x_root();
            int ey = Fl::event_y_root();
            if (ex < x() || ex >= x() + w() || ey < y() || ey >= y() + h()) {
                hide();
                return 1;
            }
        }
        return Fl_Window::handle(event);
    }
};

static void PopupMenuItemCallback(Fl_Widget* widget, void* data) {
    PopupMenuState* state = static_cast<PopupMenuState*>(data);
    if (!state || !state->window) {
        return;
    }
    state->selected = static_cast<int>(reinterpret_cast<intptr_t>(widget->user_data()));
    state->window->hide();
}
}

int KShowPopupMenu(int x, int y, const std::vector<std::string>& items) {
    if (items.empty()) {
        return -1;
    }

    const int item_height = 28;
    const int padding_x = 12;
    const int padding_y = 0;
    fl_font(FL_HELVETICA, 12);

    int max_label_width = 0;
    for (const auto& item : items) {
        int width = static_cast<int>(fl_width(item.c_str()));
        if (width > max_label_width) {
            max_label_width = width;
        }
    }

    int menu_width = max_label_width + padding_x * 2 + 16;
    int menu_height = static_cast<int>(items.size()) * item_height + padding_y * 2;

    int screen_x = 0;
    int screen_y = 0;
    int screen_w = 0;
    int screen_h = 0;
    Fl::screen_xywh(screen_x, screen_y, screen_w, screen_h, x, y);
    if (x + menu_width > screen_x + screen_w) {
        x = screen_x + screen_w - menu_width;
    }
    if (y + menu_height > screen_y + screen_h) {
        y = screen_y + screen_h - menu_height;
    }
    if (x < screen_x) {
        x = screen_x;
    }
    if (y < screen_y) {
        y = screen_y;
    }

    PopupMenuWindow menu_window(x, y, menu_width, menu_height);
    menu_window.border(0);
    menu_window.box(FL_BORDER_BOX);
    menu_window.color(FL_WHITE);
    menu_window.set_modal();

    PopupMenuState state;
    state.window = &menu_window;

    menu_window.begin();
    int top = padding_y;
    for (size_t i = 0; i < items.size(); ++i) {
        FlatButton* btn = new FlatButton(0, top, menu_width, item_height, items[i].c_str(), KBUTTON_LIGHT);
        btn->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        btn->when(FL_WHEN_RELEASE);
        btn->user_data(reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        btn->callback(PopupMenuItemCallback, &state);
        top += item_height;
    }
    menu_window.end();

    menu_window.show();
    Fl::grab(&menu_window);
    while (menu_window.shown()) {
        Fl::wait();
    }
    Fl::grab(nullptr);

    return state.selected;
}

void FlatTable::draw_cell(TableContext context, int R, int C, int X, int Y, int W, int H) {
    switch (context) {
    case CONTEXT_STARTPAGE: {
        fl_font(FL_HELVETICA, 12);
        return;
    }
    case CONTEXT_COL_HEADER: {
        fl_push_clip(X, Y, W, H);
        fl_color(COLOR_PRIMARY);
        fl_rectf(X, Y, W, H);

        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA, 12);
        fl_draw(col_header_label(C), X + 6, Y, W - 12, H, FL_ALIGN_LEFT | FL_ALIGN_CENTER);

        fl_color(COLOR_BORDER);
        fl_line(X + W - 1, Y, X + W - 1, Y + H);
        fl_line(X, Y + H - 1, X + W, Y + H - 1);
        fl_pop_clip();
        return;
    }
    case CONTEXT_CELL: {
        fl_push_clip(X, Y, W, H);
        bool is_cell_selected = this->is_selected(R, C);
        if (is_cell_selected) {
            fl_color(this->selection_color());
        }
        else {
            fl_color(R % 2 == 0 ? FL_WHITE : COLOR_BACKGROUND);
        }
        fl_rectf(X, Y, W, H);

        fl_color(COLOR_TEXT);
        fl_font(FL_HELVETICA, 12);
        const char* text = cell(R, C);
        if (text && text[0] != '\0') {
            fl_draw(text, X + 6, Y, W - 12, H, FL_ALIGN_LEFT | FL_ALIGN_CENTER);
        }

        fl_color(COLOR_BORDER);
        fl_line(X + W - 1, Y, X + W - 1, Y + H);
        fl_line(X, Y + H - 1, X + W, Y + H - 1);
        fl_pop_clip();
        return;
    }
    default:
        break;
    }
    Fl_Table::draw_cell(context, R, C, X, Y, W, H);
}
// 表格工厂函数（修正后）
FlatTable* KCreateTable(int x, int y, int w, int h, const char* label) {
    FlatTable* table = new FlatTable(x, y, w, h, label);
    table->box(FL_NO_BOX);
    table->color(COLOR_WINDOW_BG);
    table->labelcolor(COLOR_TEXT);
    table->labelfont(FL_HELVETICA);
    table->labelsize(12);
    return table;
}

FlatTextBox::FlatTextBox(int x, int y, int w, int h, const char* label)
    : Fl_Multiline_Input(x, y, w, h, label) {
    this->box(FL_BORDER_BOX);
    this->color(FL_WHITE);
    this->textcolor(COLOR_TEXT);
    this->selection_color(COLOR_PRIMARY_LIGHT);
    this->labelfont(FL_HELVETICA);
    this->labelsize(12);
    this->textfont(FL_HELVETICA);
    this->textsize(12);
}

void FlatTextBox::clear_current_line() {
    const char* raw = this->value();
    if (!raw) {
        return;
    }
    std::string text = raw;
    int pos = this->insert_position();
    if (pos < 0) {
        pos = 0;
    }
    if (pos > (int)text.size()) {
        pos = (int)text.size();
    }
    int line_start = text.rfind('\n', pos > 0 ? pos - 1 : 0);
    if (line_start == (int)std::string::npos) {
        line_start = 0;
    }
    else {
        line_start += 1;
    }
    int line_end = text.find('\n', pos);
    if (line_end == (int)std::string::npos) {
        line_end = (int)text.size();
    }
    if (line_end > line_start) {
        text.erase(line_start, line_end - line_start);
        this->value(text.c_str());
        this->insert_position(line_start);
    }
}

void FlatTextBox::clear_previous_line() {
    const char* raw = this->value();
    if (!raw) {
        return;
    }
    std::string text = raw;
    int pos = this->insert_position();
    if (pos < 0) {
        pos = 0;
    }
    if (pos > (int)text.size()) {
        pos = (int)text.size();
    }
    int current_start = text.rfind('\n', pos > 0 ? pos - 1 : 0);
    if (current_start == (int)std::string::npos) {
        return;
    }
    int prev_end = current_start;
    if (prev_end <= 0) {
        return;
    }
    int prev_start = text.rfind('\n', prev_end - 1);
    if (prev_start == (int)std::string::npos) {
        prev_start = 0;
    }
    else {
        prev_start += 1;
    }
    if (prev_end > prev_start) {
        text.erase(prev_start, prev_end - prev_start);
        this->value(text.c_str());
        this->insert_position(prev_start);
    }
}

void FlatTextBox::clear_all() {
    this->value("");
    this->insert_position(0);
}

void FlatTextBox::append_text(const char* text) {
    if (!text) {
        return;
    }
    const char* raw = this->value();
    std::string content = raw ? raw : "";
    content += text;
    this->value(content.c_str());
    this->insert_position((int)content.size());
}

FlatTextBox* KCreateTextBox(int x, int y, int w, int h, const char* label) {
    FlatTextBox* box = new FlatTextBox(x, y, w, h, label);
    return box;
}
