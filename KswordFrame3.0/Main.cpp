#include "KswordGUI.h"

int main() {
    KForm form("问候助手");
    auto name = form.input("姓名");
    auto message = form.text("输入姓名后点击下方按钮");
    form.button("打招呼", [=] {
        std::string who = name->value();
        message->setText("你好，" + (who.empty() ? "朋友" : who) + "！");
    });
    return form.run();
}
