#include "KswordGUI/KForm.h"

int main() {
    KForm form(u8"问候助手");
    auto name = form.input(u8"姓名");
    auto message = form.text(u8"输入姓名后点击下方按钮");
    form.button(u8"打招呼", [=] {
        std::string who = name->value();
        message->setText(u8"你好，" + (who.empty() ? u8"朋友" : who) + u8"！");
    });
    return form.run();
}
