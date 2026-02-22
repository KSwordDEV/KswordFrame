# KswordFrame3.0

本项目提供一组 `KCreate*` 工厂函数，用于统一生成扁平化风格控件。所有控件默认使用微软雅黑字体与统一配色（详见 `KswordStyle.h` 中颜色常量说明）。

## 快速使用

在初始化时调用全局样式函数：

- `InitFlatThemeGlobal()`：设置字体为微软雅黑并初始化全局字体颜色。
- `SetWindowStyle(Fl_Window* win)`：设置窗口背景与文字颜色（使用统一背景色）。

## 组件工厂函数

### 按钮

- `FlatButton* KCreateButton(int x, int y, int w, int h, const char* label, KButtonType type)`
- `type`：`KBUTTON_HEAVY` / `KBUTTON_LIGHT` / `KBUTTON_SIMPLE`

### 输入框

- `Fl_Input* KCreateInput(int x, int y, int w, int h, const char* label)`

### 复选框

- `Fl_Check_Button* KCreateCheckBox(int x, int y, int w, int h, const char* label)`

### 滑块

- `FlatSlider* KCreateSlider(int x, int y, int w, int h)`

### 单选按钮

- `Fl_Round_Button* KCreateRadioButton(int x, int y, int w, int h, const char* label)`

### 切换按钮

- `Fl_Toggle_Button* KCreateToggleButton(int x, int y, int w, int h, const char* label)`

### 滚动容器

- `Fl_Scroll* KCreateScroll(int x, int y, int w, int h, const char* label)`

### 标签页容器

- `Fl_Tabs* KCreateTabs(int x, int y, int w, int h, const char* label)`

### 文本

- `Fl_Box* KCreateText(int x, int y, int w, int h, const char* label)`

### 面板（容器）

- `Fl_Group* KCreatePanel(int x, int y, int w, int h, const char* label)`

### 下拉选择

- `Fl_Choice* KCreateChoice(int x, int y, int w, int h, const char* label)`
- `void KChoiceSetItems(Fl_Choice* choice, const std::vector<std::string>& items, int selected)`

### 只读输出

- `Fl_Output* KCreateOutput(int x, int y, int w, int h, const char* label)`

### 进度条

- `Fl_Progress* KCreateProgress(int x, int y, int w, int h, const char* label)`

### 表格

- `FlatTable* KCreateTable(int x, int y, int w, int h, const char* label)`
- 常用接口：
  - `set_size(rows, cols)`
  - `set_col_header_label(col, text)`
  - `set_cell(row, col, text)`

### 多行文本框（可编辑）

- `FlatTextBox* KCreateTextBox(int x, int y, int w, int h, const char* label)`
- 额外接口：
  - `clear_current_line()`：清理当前行
  - `clear_previous_line()`：清理上一行
  - `clear_all()`：清空全文本框
  - `append_text(const char* text)`：追加字符串

## 美化弹窗

- `void KShowMessage(const char* title, const char* message)`

用于替代 `fl_message`，提供统一扁平风格弹窗。

## 示例

示例见 `Main.cpp` 中 `GuiInitMain`：
- 面板、下拉框、只读输出、进度条
- 多行文本框 + 清理/追加按钮
- 表格与基础控件