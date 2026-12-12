#include "KswordGUI.h"

int main() {
    KForm form("活动报名");

    // 按创建顺序自动排版，不用写坐标。
    auto name = form.input("姓名", "小林");
    auto group = form.choice("场次", { "上午", "下午" });
    auto lunch = form.checkBox("需要午餐");

    // 表头决定列数，每次 add_row 添加一行。
    auto list = form.table({ "姓名", "场次", "午餐" });
    list->add_row({ "小王", "上午", "是" });
    list->add_row({ "小李", "下午", "否" });

    // 右键任意一行就能查看姓名。第 0 列是姓名，新行也有这个菜单。
    list->add_menu_item("查看姓名", [=](int row, int) {
        KShowMessage("报名人", list->cell(row, 0));
    });

    form.text("共 10 个名额，右键表格可查看姓名");
    auto progress = form.progress(10);
    progress->value(list->rows());

    // 点击按钮时，读取上面三个控件的值，更新表格和进度条。
    form.button("报名", [=] {
        if (!name->size()) return KShowMessage("提示", "请填写姓名");
        if (list->rows() >= 10) return KShowMessage("提示", "名额已满");
        list->add_row({ name->value(), group->text(), lunch->value() ? "是" : "否" });
        progress->value(list->rows());
        name->value("");
    });
    return form.run();
}
