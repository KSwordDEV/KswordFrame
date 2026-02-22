// KswordFrame3.0.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//
#pragma execution_character_set("utf-8")

#include "KswordGUI/KswordStyle.h"
#include "Fl.H"
#include "Fl_Window.H"
#include <thread>
#include <vector>
#include <string>

void GuiInitMain(const std::vector<std::string>& args, Fl_Window* MainWindow);
int  AsyncMain(const std::vector<std::string>& args);

int main(int argc, char** argv) {
    
    std::vector<std::string> args;
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    Fl_Window* window = new Fl_Window(350, 200, "FLTK测试程序");

    window->color(FL_WHITE);          // 设置窗口自身背景为纯白
    if (window->parent()) {
        window->parent()->color(FL_WHITE); // 设置全局画布背景为纯白（彻底去掉灰色）
    }
    window->begin(); // 开始向窗口添加控件

	std::thread(AsyncMain, args).detach();

    void InitFlatThemeGlobal();
    void SetWindowStyle(Fl_Window * win);
    GuiInitMain(args,window);


    window->end();   // 结束窗口布局
    window->show();  // 显示窗口

    // 启动FLTK的事件循环
    return Fl::run();
}

// 运行程序: Ctrl + F5 或调试 >“开始执行(不调试)”菜单
// 调试程序: F5 或调试 >“开始调试”菜单

// 入门使用技巧: 
//   1. 使用解决方案资源管理器窗口添加/管理文件
//   2. 使用团队资源管理器窗口连接到源代码管理
//   3. 使用输出窗口查看生成输出和其他消息
//   4. 使用错误列表窗口查看错误
//   5. 转到“项目”>“添加新项”以创建新的代码文件，或转到“项目”>“添加现有项”以将现有代码文件添加到项目
//   6. 将来，若要再次打开此项目，请转到“文件”>“打开”>“项目”并选择 .sln 文件
