#ifndef FLTK_FLAT_THEME_H
#define FLTK_FLAT_THEME_H

// 禁用 FLTK 弃用接口告警，避免在严格编译设置下变为错误
#define FL_NO_DEPRECATED

// 兼容老版本FLTK的头文件格式（无<>、无FL/）
#include "Fl.H"
#include "Fl_Window.H"
#include "Fl_Button.H"
#include "Fl_Input.H"
#include "Fl_Check_Button.H"
#include "Fl_Slider.H"
#include "Fl_Box.H"
#include "Fl_Table.H"
#include "Fl_Group.H"
#include "Fl_Choice.H"
#include "Fl_Output.H"
#include "Fl_Progress.H"
#include "Fl_Multiline_Input.H"
#include "Fl_Round_Button.H"
#include "Fl_Toggle_Button.H"
#include "Fl_Scroll.H"
#include "Fl_Tabs.H"
#include <vector>
#include <string>
#include <algorithm>

// ===================== 全局颜色常量（宏定义，兼容所有版本） =====================
// 规范：
// - COLOR_WINDOW_BG: 窗口/页面背景色（现在与面板背景一致）
// - COLOR_BACKGROUND: 面板/分区背景色
// - COLOR_TEXT: 主文字颜色
// - COLOR_BORDER/COLOR_BORDER_BLUE/COLOR_BORDER_BLACK: 边框色
// - COLOR_PRIMARY 系列：主色与强调色
#define COLOR_PRIMARY        fl_rgb_color(0, 100, 251)   // #0064fb
#define COLOR_PRIMARY_LIGHT  fl_rgb_color(30, 120, 255)  // 悬停色
#define COLOR_PRIMARY_DARK   fl_rgb_color(0, 80, 200)    // 按下色
#define COLOR_BACKGROUND     fl_rgb_color(248, 249, 250) // 面板背景
#define COLOR_WINDOW_BG      COLOR_BACKGROUND            // 窗口背景（统一为面板背景）
#define COLOR_TEXT           fl_rgb_color(33, 33, 33)    // 文本色
#define COLOR_BORDER         fl_rgb_color(220, 220, 220) // 边框色
#define COLOR_BORDER_BLUE    COLOR_PRIMARY               // 蓝色边框（LIGHT按钮）
#define COLOR_BORDER_BLACK   fl_rgb_color(0, 0, 0)       // 黑色边框（SIMPLE按钮）
#define COLOR_PUSHED_DOWN    fl_rgb_color(200, 200, 200) // 按下态背景色

// ===================== 按钮类型枚举 =====================
typedef enum {
    KBUTTON_HEAVY,    // 加重按钮：蓝底白字
    KBUTTON_LIGHT,    // 普通按钮：白底+蓝边框+蓝字
    KBUTTON_SIMPLE    // 简单按钮：白底+黑边框+黑字
} KButtonType;

// ===================== 自定义扁平化按钮类（核心交互） =====================
class FlatButton : public Fl_Button {
private:
    KButtonType btn_type_; // 按钮样式类型
public:
    FlatButton(int x, int y, int w, int h, const char* label = nullptr,KButtonType type=KBUTTON_HEAVY);
    void draw() override; // 重载绘制函数实现扁平化状态
};

class FlatSlider : public Fl_Slider {
public:
    FlatSlider(int x, int y, int w, int h);
};

class FlatTextBox : public Fl_Multiline_Input {
public:
    FlatTextBox(int x, int y, int w, int h, const char* label = nullptr);

    void clear_current_line();
    void clear_previous_line();
    void clear_all();
    void append_text(const char* text);
};

class FlatTabs : public Fl_Tabs {
public:
    FlatTabs(int x, int y, int w, int h, const char* label = nullptr);

protected:
    void draw_tab(int x1, int x2, int W, int H, Fl_Widget* o, int flags, int sel) override;
    void draw() override;
};

class FlatTable : public Fl_Table {
public:
    typedef void (*ContextMenuCallback)(FlatTable* table, int row, int col, void* user_data);

private:
    struct ContextMenuBinding {
        ContextMenuCallback callback;
        void* user_data;
        ContextMenuBinding() : callback(nullptr), user_data(nullptr) {}
    };

    std::vector<std::string> col_labels_;
    std::vector<std::vector<std::string>> cells_;
    std::vector<ContextMenuBinding> row_context_menu_callbacks_;
    std::vector<std::vector<ContextMenuBinding>> cell_context_menu_callbacks_;
    int row_height_;
    int col_width_;
    int context_menu_x_;
    int context_menu_y_;
    void ensure_size(int rows, int cols);
    bool trigger_context_menu_callback(int row, int col);

public:
    FlatTable(int x, int y, int w, int h, const char* label = nullptr);
    void draw() override;
    void draw_cell(TableContext context, int R, int C, int X, int Y, int W, int H) override;
    int handle(int event) override;

    void set_size(int rows, int cols);
    void set_col_header_label(int col, const char* label);
    const char* col_header_label(int col) const;
    void set_cell(int row, int col, const char* text);
    const char* cell(int row, int col) const;
    void set_row_height(int h);
    void set_col_width(int w);
    void set_row_context_menu_callback(int row, ContextMenuCallback callback, void* user_data = nullptr);
    void set_cell_context_menu_callback(int row, int col, ContextMenuCallback callback, void* user_data = nullptr);
    void context_menu_position(int& x, int& y) const;
};

// 表格工厂函数：创建统一样式的扁平表格
FlatTable* KCreateTable(int x, int y, int w, int h, const char* label = nullptr);
// 扁平面板（容器）
Fl_Group* KCreatePanel(int x, int y, int w, int h, const char* label = nullptr);
// 扁平下拉选择
Fl_Choice* KCreateChoice(int x, int y, int w, int h, const char* label = nullptr);
void KChoiceSetItems(Fl_Choice* choice, const std::vector<std::string>& items, int selected = 0);
// 扁平只读文本输出
Fl_Output* KCreateOutput(int x, int y, int w, int h, const char* label = nullptr);
// 扁平进度条
Fl_Progress* KCreateProgress(int x, int y, int w, int h, const char* label = nullptr);
// 美化弹窗
void KShowMessage(const char* title, const char* message);
int KShowPopupMenu(int x, int y, const std::vector<std::string>& items);
// ===================== 全局样式设置函数（主函数调用） =====================
// 1. 创建扁平化按钮（前缀K以避免与其它命名冲突）
FlatButton* KCreateButton(int x, int y, int w, int h, const char* label = nullptr,KButtonType type=KBUTTON_HEAVY);
// 2. 创建扁平化输入框
Fl_Input* KCreateInput(int x, int y, int w, int h, const char* label = nullptr);
// 3. 创建扁平化复选框
Fl_Check_Button* KCreateCheckBox(int x, int y, int w, int h, const char* label = nullptr);
// 4. 创建扁平化滑块
FlatSlider* KCreateSlider(int x, int y, int w, int h);
// 5. 创建扁平化静态文本
Fl_Box* KCreateText(int x, int y, int w, int h, const char* label = nullptr);
// 6. 创建扁平化多行文本框
FlatTextBox* KCreateTextBox(int x, int y, int w, int h, const char* label = nullptr);
// 扁平单选按钮
Fl_Round_Button* KCreateRadioButton(int x, int y, int w, int h, const char* label = nullptr);
// 扁平切换按钮
Fl_Toggle_Button* KCreateToggleButton(int x, int y, int w, int h, const char* label = nullptr);
// 扁平滚动容器
Fl_Scroll* KCreateScroll(int x, int y, int w, int h, const char* label = nullptr);
// 扁平标签页容器
Fl_Tabs* KCreateTabs(int x, int y, int w, int h, const char* label = nullptr);
Fl_Group* KCreateTabPage(int x, int y, int w, int h, const char* label = nullptr);
Fl_Scroll* KCreateScrollArea(int x, int y, int w, int h, const char* label = nullptr);

// 初始化全局背景/字体（替代原静态默认值）
void InitFlatThemeGlobal();
// 给窗口设置扁平化样式
void SetWindowStyle(Fl_Window* win);

#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H
