#include "KswordStyle.h"
#include "fl_draw.H"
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
    panel->color(COLOR_BACKGROUND);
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

    FlatButton ok(130, 105, 100, 35, "确定", KBUTTON_HEAVY);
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
    Fl::set_font(FL_HELVETICA, "Microsoft YaHei");
    Fl::set_font(FL_HELVETICA_BOLD, "Microsoft YaHei");
    fl_font(FL_HELVETICA, 12);
    fl_color(COLOR_TEXT);
}

void SetWindowStyle(Fl_Window* win) {

    win->color(FL_WHITE);
    win->labelcolor(COLOR_TEXT);
    // 全局背景兜底（父窗口可能为空）
    if (win->parent()) {
        win->parent()->color(FL_WHITE);
    }
}

FlatTable::FlatTable(int x, int y, int w, int h, const char* label)
    : Fl_Table(x, y, w, h, label), col_labels_(), cells_(), row_height_(24), col_width_(120) {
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

void FlatTable::draw() {
    ensure_size(this->rows(), this->cols());
    Fl_Table::draw();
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