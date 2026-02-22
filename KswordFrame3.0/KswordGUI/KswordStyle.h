#ifndef FLTK_FLAT_THEME_H
#define FLTK_FLAT_THEME_H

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
#include <vector>
#include <string>
#include <algorithm>

// ===================== 全局颜色常量（宏定义，兼容所有版本） =====================
#define COLOR_PRIMARY        fl_rgb_color(0, 100, 251)   // #0064fb
#define COLOR_PRIMARY_LIGHT  fl_rgb_color(30, 120, 255)  // 悬停色
#define COLOR_PRIMARY_DARK   fl_rgb_color(0, 80, 200)    // 按下色
#define COLOR_BACKGROUND     fl_rgb_color(248, 249, 250) // 全局背景
#define COLOR_WINDOW_BG      FL_WHITE                    // 窗口背景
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


class FlatTable : public Fl_Table {
private:
    std::vector<std::string> col_labels_;
    std::vector<std::vector<std::string>> cells_;
    int row_height_;
    int col_width_;
    void ensure_size(int rows, int cols);
public:
    FlatTable(int x, int y, int w, int h, const char* label = nullptr);
    void draw() override;
    void draw_cell(TableContext context, int R, int C, int X, int Y, int W, int H) override;

    void set_size(int rows, int cols);
    void set_col_header_label(int col, const char* label);
    const char* col_header_label(int col) const;
    void set_cell(int row, int col, const char* text);
    const char* cell(int row, int col) const;
    void set_row_height(int h);
    void set_col_width(int w);
};

// 表格工厂函数：创建统一样式的扁平表格
FlatTable* KCreateTable(int x, int y, int w, int h, const char* label = nullptr);
// 扁平面板（容器）
Fl_Group* KCreatePanel(int x, int y, int w, int h, const char* label = nullptr);
// 扁平下拉选择
Fl_Choice* KCreateChoice(int x, int y, int w, int h, const char* label = nullptr);
// 扁平只读文本输出
Fl_Output* KCreateOutput(int x, int y, int w, int h, const char* label = nullptr);
// 扁平进度条
Fl_Progress* KCreateProgress(int x, int y, int w, int h, const char* label = nullptr);
// 美化弹窗
void KShowMessage(const char* title, const char* message);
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


// 初始化全局背景/字体（替代原静态默认值）
void InitFlatThemeGlobal();
// 给窗口设置扁平化样式
void SetWindowStyle(Fl_Window* win);

#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H#endif // FLTK_FLAT_THEME_H