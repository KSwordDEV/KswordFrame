#pragma execution_character_set("utf-8")
#include <vector>
#include <string>

#include <iostream>

#include "Fl.H"
#include "Fl_Window.H"
#include "Fl_Button.H"
#include "fl_message.H"
#include "kswordGUI/KswordStyle.h"


#include "Fl_Table.H"
#include "fl_draw.H"

// 按钮点击回调函数（测试交互）
void OnTestButtonClick(Fl_Widget* widget, void* data) {
    Fl_Input* input = (Fl_Input*)data; // 接收传入的输入框指针
    const char* inputText = input->value();
    if (inputText && strlen(inputText) > 0) {
        KShowMessage("交互测试", ("你输入的内容：" + std::string(inputText)).c_str());
    }
    else {
        KShowMessage("交互测试", "请先在输入框中输入内容！");
    }
}

// 滑块值变化回调
void OnSliderChange(Fl_Widget* widget, void* data) {
    Fl_Slider* slider = (Fl_Slider*)widget;
    Fl_Box* textBox = (Fl_Box*)data;
    textBox->label(("滑块当前值：" + std::to_string((int)slider->value())).c_str());
    textBox->redraw(); // 刷新文本显示
}


// 复选框状态变化回调
void OnCheckBoxToggle(Fl_Widget* widget, void* data) {
    Fl_Check_Button* cb = (Fl_Check_Button*)widget;
    KShowMessage("复选框状态", cb->value() ? "复选框已勾选" : "复选框已取消勾选");
    std::cout << "=================" << std::endl;
}

// 文本框操作按钮回调
void OnTextClearLine(Fl_Widget* widget, void* data) {
    FlatTextBox* box = static_cast<FlatTextBox*>(data);
    if (box) {
        box->clear_current_line();
    }
}

void OnTextClearPrevLine(Fl_Widget* widget, void* data) {
    FlatTextBox* box = static_cast<FlatTextBox*>(data);
    if (box) {
        box->clear_previous_line();
    }
}

void OnTextClearAll(Fl_Widget* widget, void* data) {
    FlatTextBox* box = static_cast<FlatTextBox*>(data);
    if (box) {
        box->clear_all();
    }
}

void OnTextAppend(Fl_Widget* widget, void* data) {
    FlatTextBox* box = static_cast<FlatTextBox*>(data);
    if (box) {
        box->append_text("追加内容\n");
    }
}

static std::string BuildRowText(FlatTable* table, int row) {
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

void OnTableRowContextMenu(FlatTable* table, int row, int col, void* data) {
    (void)col;
    const char* tag = data ? static_cast<const char*>(data) : "Row menu";
    int menu_x = 0;
    int menu_y = 0;
    if (table) {
        table->context_menu_position(menu_x, menu_y);
    }

    int picked = KShowPopupMenu(menu_x, menu_y, { "查看行信息", "复制该行" });
    if (picked < 0) {
        return;
    }

    std::string row_text = BuildRowText(table, row);
    if (picked == 0) {
        std::string msg = std::string(tag) + " @ row " + std::to_string(row);
        if (!row_text.empty()) {
            msg += "\n" + row_text;
        }
        KShowMessage("Table Context Menu", msg.c_str());
        return;
    }

    if (picked == 1 && !row_text.empty()) {
        Fl::copy(row_text.c_str(), static_cast<int>(row_text.size()), 1);
    }
}

void OnTableCellContextMenu(FlatTable* table, int row, int col, void* data) {
    const char* tag = data ? static_cast<const char*>(data) : "Cell menu";
    std::string text = table ? table->cell(row, col) : "";
    int menu_x = 0;
    int menu_y = 0;
    if (table) {
        table->context_menu_position(menu_x, menu_y);
    }

    int picked = KShowPopupMenu(menu_x, menu_y, { "查看单元格", "复制单元格" });
    if (picked < 0) {
        return;
    }

    if (picked == 0) {
        std::string msg = std::string(tag) + " @ (" + std::to_string(row) + ", " + std::to_string(col) + ")";
        if (!text.empty()) {
            msg += "\nvalue: " + text;
        }
        KShowMessage("Table Context Menu", msg.c_str());
        return;
    }

    if (picked == 1 && !text.empty()) {
        Fl::copy(text.c_str(), static_cast<int>(text.size()), 1);
    }
}

// GUI初始化函数（所有组件都在这里创建）
void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow) {
    // ========== 1. 静态文本（标题） ==========
    Fl_Box* titleText = KCreateText(20, 10, 300, 25, "FLTK 组件测试程序 - 自定义扁平样式");
    titleText->labelsize(14); // 单独调整标题字号（不影响全局样式）
    titleText->labelfont(FL_HELVETICA_BOLD);

    // ========== 2. 输入框 ==========
    Fl_Input* inputBox = KCreateInput(20, 50, 300, 30, "输入框测试：");

    // ========== 3. 复选框 ==========
    Fl_Check_Button* checkBox = KCreateCheckBox(20, 90, 300, 25, "复选框测试（勾选/取消勾选）");
    checkBox->callback(OnCheckBoxToggle); // 绑定状态变化回调

    // ========== 4. 滑块 + 滑块值显示文本 ==========
    Fl_Slider* slider = KCreateSlider(20, 125, 300, 30);
    slider->range(0, 100); // 设置滑块范围
    slider->value(50);     // 默认值
    Fl_Box* sliderText = KCreateText(20, 160, 300, 25, "滑块当前值：50");
    slider->callback(OnSliderChange, sliderText); // 绑定回调并传入文本框指针

    // ========== 5. 自定义扁平按钮（测试交互） ==========
    FlatButton* testBtn = KCreateButton(20, 195, 150, 35, "测试按钮（点击我）",KBUTTON_LIGHT);
    testBtn->callback(OnTestButtonClick, inputBox); // 绑定回调并传入输入框指针

    // ========== 6. 第二个按钮（测试样式） ==========
    FlatButton* btn2 = KCreateButton(180, 195, 140, 35, "仅样式测试");

    // ========== 7. 扁平面板（容器） ==========
    Fl_Group* panel = KCreatePanel(20, 240, 340, 120, "面板");
    panel->begin();
    Fl_Choice* choice = KCreateChoice(30, 270, 200, 28, "下拉框：");
    KChoiceSetItems(choice, { "选项 A", "选项 B", "选项 C", "选项 D" }, 0);

    Fl_Output* output = KCreateOutput(30, 310, 200, 28, "只读输出：");
    output->value("只读文本");

    Fl_Progress* progress = KCreateProgress(30, 345, 300, 18, "进度");
    progress->value(65);
    panel->end();

    FlatTextBox* textBox = KCreateTextBox(380, 240, 400, 140, "多行文本：");
    textBox->append_text("第一行示例\n第二行示例\n");

    FlatButton* clearLineBtn = KCreateButton(380, 390, 90, 30, "清理本行", KBUTTON_LIGHT);
    clearLineBtn->callback(OnTextClearLine, textBox);

    FlatButton* clearPrevBtn = KCreateButton(480, 390, 90, 30, "清理上一行", KBUTTON_LIGHT);
    clearPrevBtn->callback(OnTextClearPrevLine, textBox);

    FlatButton* clearAllBtn = KCreateButton(580, 390, 90, 30, "清空全文", KBUTTON_LIGHT);
    clearAllBtn->callback(OnTextClearAll, textBox);

    FlatButton* appendBtn = KCreateButton(680, 390, 90, 30, "追加", KBUTTON_LIGHT);
    appendBtn->callback(OnTextAppend, textBox);

    Fl_Group* radioGroup = KCreatePanel(20, 370, 340, 55, "单选按钮组");
    radioGroup->begin();
    Fl_Round_Button* radioA = KCreateRadioButton(30, 392, 80, 25, "方案A");
    Fl_Round_Button* radioB = KCreateRadioButton(120, 392, 80, 25, "方案B");
    Fl_Round_Button* radioC = KCreateRadioButton(210, 392, 80, 25, "方案C");
    radioA->type(FL_RADIO_BUTTON);
    radioB->type(FL_RADIO_BUTTON);
    radioC->type(FL_RADIO_BUTTON);
    radioA->setonly();
    radioGroup->end();

    Fl_Toggle_Button* toggle = KCreateToggleButton(380, 430, 140, 28, "切换按钮");

    Fl_Tabs* tabs = KCreateTabs(20, 430, 760, 140, "标签页");
    tabs->begin();
    Fl_Group* tab1 = KCreateTabPage(20, 455, 760, 115, "Tab 1");
    tab1->begin();
    Fl_Box* tab1Text = KCreateText(30, 475, 300, 25, "标签页一：常用控件展示");
    (void)tab1Text;
    Fl_Choice* tabChoice = KCreateChoice(30, 505, 200, 28, "选项：");
    KChoiceSetItems(tabChoice, { "Alpha", "Beta", "Gamma" }, 1);
    tab1->end();

    Fl_Group* tab2 = KCreateTabPage(20, 455, 760, 115, "Tab 2");
    tab2->begin();
    Fl_Scroll* tabScroll = KCreateScrollArea(30, 475, 300, 80, nullptr);
    tabScroll->begin();
    Fl_Box* scrollText = KCreateText(35, 480, 260, 25, "滚动区域内容示例");
    FlatButton* scrollBtn = KCreateButton(35, 515, 120, 30, "滚动按钮", KBUTTON_LIGHT);
    (void)scrollText;
    (void)scrollBtn;
    tabScroll->end();
    tab2->end();
    tabs->end();

    FlatTable* table = KCreateTable(20, 580, 760, 320);
    table->set_size(50, 3);
    table->col_width(0, 200);
    table->col_width(1, 200);
    table->col_width(2, 160);
    table->set_col_header_label(0, "姓名");
    table->set_col_header_label(1, "年龄");
    table->set_col_header_label(2, "备注");

    table->set_cell(0, 0, "张三");
    table->set_cell(0, 1, "28");
    table->set_cell(0, 2, "设计");
    table->set_cell(1, 0, "李四");
    table->set_cell(1, 1, "34");
    table->set_cell(1, 2, "开发");
    table->set_cell(2, 0, "王五");
    table->set_cell(2, 1, "22");
    table->set_cell(2, 2, "测试");
    table->set_cell(3, 0, "赵六");
    table->set_cell(3, 1, "41");
    table->set_cell(3, 2, "运营");
    table->set_cell(4, 0, "孙七");
    table->set_cell(4, 1, "29");
    table->set_cell(4, 2, "市场");

    // 右键注册示例：第1行有行回调，第(1,2)单元格有单元格回调，单元格优先触发。
    table->set_row_context_menu_callback(0, OnTableRowContextMenu, (void*)"Row callback");
    table->set_cell_context_menu_callback(0, 2, OnTableCellContextMenu, (void*)"Cell callback");

    // 调整窗口大小以适配所有组件（避免内容被截断）
    MainWindow->size(820, 940);
    MainWindow->redraw();
}
int AsyncMain(const std::vector<std::string>& args)
{

	return 0;
}
