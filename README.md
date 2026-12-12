# KswordFrame3.0

这是一个可以直接改写的 Windows 小工具工程。用 Visual Studio 2022 打开 [KswordFrame3.0.sln](KswordFrame3.0.sln)，编辑 [Main.cpp](KswordFrame3.0/Main.cpp)，按 **F5** 运行。

第一次使用时，在 Visual Studio 安装器中选择“使用 C++ 的桌面开发”，保留 MSVC v143、Windows SDK 和“用于 Windows 的 C++ CMake 工具”。首次构建会从仓库内的源码编译 FLTK，之后自动复用。无需下载静态库、配置环境变量或运行脚本。

**本产品基于 KSword 修改，并非 KSword 官方版本。** [Win32 源码来源与修改记录](#源码来源与修改记录) · [原许可](KswordFrame3.0/KswordWinAPICore/LICENSE.KSword)

## 写一个窗口

```cpp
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
```

在解决方案资源管理器中展开 **使用示例**，先看 [Basic.cpp](examples/Basic.cpp)。它用一个 `main()` 演示填写姓名、选择场次、勾选午餐、点击报名、更新进度和表格、右键查看姓名。打开 [Basic.vcxproj](examples/Basic.vcxproj) 按 **F5** 即可运行。

需要更多控件时，查看 [Showcase.cpp](examples/Showcase.cpp) 或按[中文组件索引](examples/README.md)查找。打开 [Showcase.vcxproj](examples/Showcase.vcxproj) 按 **F5** 运行完整示例。

主窗口默认在鼠标所在显示器的工作区居中，子表单和对话框默认在当前窗口中央打开。使用自绘标题栏时，在窗口尺寸确定后、首次 `show()` 前可调用 `KCenterWindow(window)` 重新居中。弹层的 `(0, 0)` 表示自动定位，其他屏幕坐标会在越界时移回工作区。

`KForm` 自动初始化主题、安装自绘标题栏、安排控件并管理其生命周期。默认宽度为 420 个逻辑像素，可用 `KForm form("Demo", 520)` 调整。高度由内容决定，放不下时自动垂直滚动。控件按添加顺序从上到下排列，适合输入、选项、按钮和单行结果。需要多列或嵌套布局时可以使用下文的布局类。

- `form.input(label, initial)` 返回输入框，用 `value()` 读取文本。标签和初始值都可省略。
- `form.choice("场次", { "上午", "下午" })` 创建下拉框，默认选中第一项，调用 `text()` 读取选项文字。
- `form.checkBox(label, checked)` 返回复选框，默认未选中。
- `form.progress(10)` 创建最大值为 10 的进度条，用 `value(3)` 设置到 30%。省略参数时最大值为 100。
- `form.table({ "姓名", "场次" })` 创建表格。用 `add_row({ "小王", "上午" })` 追加一行，用 `add_menu_item` 给所有行添加右键操作。
- `form.text(value)` 返回单行文本，用 `setText()` 更新。文字过长时会被裁剪。
- `form.button(label, callback)` 接受无参 lambda。控件指针由表单管理，请勿手动释放或在表单销毁后访问。
- `form.run()` 显示窗口并运行事件循环。应用已有 FLTK 事件循环时用 `form.show()`，并保持表单对象存活。可用 `form.close()` 隐藏窗口。

## 工程结构

- [KswordGUI.h](KswordFrame3.0/KswordGUI.h) 是界面库的统一入口。控件、布局、主题和图像共用 [KFLTK.h](KswordFrame3.0/KswordGUI/KFLTK.h) 中的 FLTK 头文件。
- 主工程和示例的源码、头文件与资源在各自的 `.vcxproj` 中直接列出。要用 JSON、设置、信号等辅助类，引入 `KswordHelper/KswordHelper.h`。辅助库的几何尺寸使用 `KGeometrySize`，GUI 布局保留 `KSize`。
- [KswordGUI.props](KswordFrame3.0/KswordGUI.props) 提供共享构建设置。另建工程时，导入属性表后还需参照 [示例工程](examples/Showcase.vcxproj) 添加框架源码和资源。直接使用本解决方案无需额外配置。
- MSBuild 编译应用和框架，仅 [FLTK 1.4.4](third_party/fltk/README.md) 及其图像依赖由 CMake 构建和静态链接。生成文件集中在 `build` 下，默认 x64 版本输出在 `build/x64/Debug` 或 `build/x64/Release`。
- 默认使用 GDI+。想减少启动内存，可在属性表里把 `KSwordGdiPlus` 的默认值从 `ON` 改为 `OFF` 并重新生成。GDI 模式保留双缓冲，斜线和圆弧会失去 GDI+ 抗锯齿效果。
- [Resources](KswordFrame3.0/Resources) 中的 `app.ico` 用于系统图标。标题栏直接读取 24×24 的 `KSwordCaption.rgba` 和高度为 26 的 `KSwordLogo.rgba`。更换品牌图案时同步替换对应的 RGBA 像素文件。
- [KswordWinAPICore](KswordFrame3.0/KswordWinAPICore) 由本项目独立维护，MSBuild 直接编译目录内的源码。提供句柄管理、系统错误文本、模块路径和管理员状态。路径、用户名和计算机名的窄字符串接口返回 UTF-8。

## 主题系统

- `KThemeManager::instance().SetMode(KThemeMode::Light / KThemeMode::Dark)`
- `KThemeManager::instance().ToggleMode()`
- `KThemeManager::instance().SetPrimaryColor(r, g, b)`
- `KThemeManager::instance().ApplyTo(widget)`
- `KThemeManager::instance().RegisterWindow(window)`

主题支持运行时切换深浅色和主题色，已注册窗口会自动刷新。

## 组件封装

常用类和工厂：

- `KButton* KCreateButton(...)`
- `KInput* KCreateInput(...)`
- `KCheckBox* KCreateCheckBox(...)`
- `KRadioButton* KCreateRadioButton(...)`
- `KToggleButton* KCreateToggleButton(...)`
- `KSlider* KCreateSlider(...)`
- `KText* KCreateText(...)`
- `KPanel* KCreatePanel(...)`
- `KChoice* KCreateChoice(...)`
- `KOutput* KCreateOutput(...)`
- `KProgressBar* KCreateProgress(...)`
- `KTextBox* KCreateTextBox(...)`
- `KTextDisplay* KCreateTextDisplay(...)`
- `KTable* KCreateTable(...)`
- `KBrowser* KCreateBrowser(...)`
- `KMenuButton* KCreateMenuButton(...)`
- `KCounter* KCreateCounter(...)`
- `KSpinner* KCreateSpinner(...)`
- `KValueInput* KCreateValueInput(...)`
- `KSplitter* KCreateSplitter(...)`

`KTextBox` 额外提供：`clear_current_line()`、`clear_previous_line()`、`clear_all()`、`append_text()`。

## 图像控件

图片缓存按最近访问顺序保留至多 128 条路径记录，估算的像素数据上限为 32 MiB。超过预算的单张图片仍可使用，但不会驻留在该缓存中。使用 `image()` 或 `sharedImage()` 返回的借用指针时，请保留对应的 `KImageResource` 对象。缓存淘汰不会使正在持有的资源失效。

图像框架用于把图片资源和显示控件解耦：

- `KImageResource`：保存或加载图片资源，便于多个视图复用同一份图片数据。
- `KImageView`：负责在 GUI 中显示图片，同时支持空状态文本和主题化背景/边框/文字色。
- `KCreateImageView(...)`：工厂函数，按 K* 控件风格创建一个主题化图像视图。

最小示例：

```cpp
KImageView* view = KCreateImageView(20, 20, 240, 140, "Preview");
view->set_fit_mode(KImageFitMode::Contain);

KImageResource resource = KImageResource::Load("assets/preview.png");
if (resource.valid()) {
    view->setImagePath(resource.path().c_str());
}
else {
    view->set_empty_text("暂无图片");
}
```

## 布局

- `KHBox` 和 `KVBox` 仅排列可见子控件。布局先预留最小尺寸，剩余空间按拉伸权重分配。控件达到上限后，多出的空间分给其他控件。容器太小时会按比例压缩最小尺寸。
- `KGridLayout` 先预留显式指定的行列及跨度，再按行填充空位。扩容后会恢复因超出网格容量而隐藏的控件。
- `KStack` 和 Dock 在切换到某一页时更新该页尺寸。`KSplitterPane` 的拖动范围会扣除边距和分隔条宽度。
- 批量创建控件可以沿用 FLTK 的 `begin()` 和 `end()`。需要立刻读取几何信息时调用 `activate()`，返回 `false` 表示本次没有重新布局。

## Dock 系统

使用 `KDockManager` 管理停靠区域。

```cpp
KDockManager* manager = KCreateDockManager(20, 20, 800, 500);
KDockWidget* dock = KCreateDockWidget("标题", contentWidget);
manager->addDockWidget(KDockAreaPosition::Center, dock);
std::string layout = manager->saveLayout();
manager->restoreLayout(layout);
```

支持左/右/上/下/中心区域、标签化、标题栏拖拽停靠、浮动窗口、关闭隐藏、布局保存/恢复。

## 日志系统

`KswordWinAPICore/ksword.h` 聚合日志 API：

```cpp
kLogEvent ev;
dbg << ev << "debug" << eol;
info << "info" << eol;
warn << "warn" << eol;
err << "error" << eol;
fatal << "fatal" << eol;
```

全局对象：`dbg`、`info`、`warn`、`err`、`fatal`。日志会输出到控制台并归档到 `KswordARKEventEntry`，可用 `Snapshot()`、`Track(GUID)`、`Save(path)` 查询或导出。

## 源码来源与修改记录

2026-12-12，KSwordDEV/KswordFrame 在 KswordFrame3.0 中从 [KSword](https://github.com/KSwordDEV/KSword) 5.1 复制了 Win32 基础定义、句柄、错误文本、模块路径和管理员状态的源码。移植时调整了头文件路径、句柄重置、长路径处理和 UTF-8 接口。源码均在本仓库内，无需安装、检出或同步其他工程。

版权所有 © 2026 KSword 贡献者及各相关著作权人。上述移植代码保留 [KSword Community Source License v1.6](KswordFrame3.0/KswordWinAPICore/LICENSE.KSword)。[本项目完整源码](https://github.com/KSwordDEV/KswordFrame) 包含构建所需的 [FLTK 及其许可](third_party/fltk/README.md)。
