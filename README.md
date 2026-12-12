# KswordFrame3.0

KswordFrame3.0 是基于 FLTK 的轻量现代 GUI 封装层，公共控件统一使用 `K*` 命名，例如 `KButton`、`KInput`、`KTable`、`KDockManager`。旧 `Flat*` 名称保留为兼容别名。

## 用一个源文件做表单

在 Windows 上安装 Visual Studio 2022 的 C++ 桌面开发工具（v143 和 Windows SDK），确保 PowerShell 能找到 Git 和 CMake。首次运行会从 [FLTK 官方仓库](https://github.com/fltk/fltk/tree/release-1.4.4) 下载并编译 1.4.4，后续复用本地缓存。已有匹配的 x64 Release 静态库时，默认优先使用 `KswordFrame3.0/fltk/Release/lib`，可离线编译。

在仓库根目录打开 PowerShell，运行 `.\Run-KSword.ps1` 即可编译并启动 [问候助手](examples/Hello.cpp)。完整代码如下。

```cpp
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
```

把示例另存为 UTF-8 编码的 `MyTool.cpp`，运行 `.\Run-KSword.ps1 .\MyTool.cpp`，即可生成 `x64\Release\apps\MyTool.exe`。加上 `-BuildOnly` 可以只编译。原有解决方案的默认启动程序仍是组件演示。

`KForm` 自动初始化主题、安装自绘标题栏、安排控件并管理其生命周期。默认宽度为 420 个逻辑像素，可用 `KForm form("Demo", 520)` 调整。高度由内容决定，放不下时自动垂直滚动。控件按添加顺序从上到下排列，适合输入、选项、按钮和单行结果。需要多列或嵌套布局时可以使用下文的布局类。

- `form.input(label, initial)` 返回输入框，用 `value()` 读取文本。标签和初始值都可省略。
- `form.checkBox(label, checked)` 返回复选框，默认未选中。
- `form.text(value)` 返回单行文本，用 `setText()` 更新。文字过长时会被裁剪。
- `form.button(label, callback)` 接受无参 lambda。控件指针由表单管理，请勿手动释放或在表单销毁后访问。
- `form.run()` 显示窗口并运行事件循环。应用已有 FLTK 事件循环时用 `form.show()`，并保持表单对象存活。可用 `form.close()` 隐藏窗口。

## 启动内存与绘制后端

默认使用 GDI+。以表单为主的工具可以直接运行 `.\Run-KSword.ps1 -LowMemory`，或用 `.\Run-KSword.ps1 .\MyTool.cpp -LowMemory -BuildOnly` 只编译。这个选项将 FLTK 绘制后端切换到 GDI，仍保留双缓冲和系统文字测量。斜线、圆弧等图形会失去 GDI+ 抗锯齿效果。切换模式会重新链接同名程序。

两种模式都在编译时从 `Resources/app.ico` 和 `Resources/app_logo.png` 生成窗口图标与标题栏缩略图。替换原图后重新构建即可。

[构建脚本](tools/Build-FLTK.ps1) 校验 FLTK 提交 `9c70ea95a176933ffd575022d145c284d1fc9ef7`，把源码放在 `x64/fltk-1.4.4/src`。脚本编译的两种后端均应用[字宽缓存补丁](tools/fltk-1.4.4-small-width-cache.patch)，按每页 128 个字符分配缓存，减小中文界面使用少量分散字符时的开销。自备静态库保持原样。补丁遵循 [FLTK 的许可条款](https://github.com/fltk/fltk/blob/release-1.4.4/COPYING)。

在 Visual Studio 开发者 PowerShell 中，可用同一套库测试完整演示。省略 `-LowMemory` 可构建带补丁的 GDI+ 版。Debug 构建需同时给脚本传入 `-Configuration Debug` 并调整 MSBuild 配置和程序路径。

```powershell
$lib = .\tools\Build-FLTK.ps1 -LowMemory
msbuild KswordFrame3.0.sln /m /p:Platform=x64 /p:Configuration=Release "/p:KSwordFltkLibDir=$lib"
.\x64\Release\KswordFrame3.0.exe --layout-test
.\x64\Release\KswordFrame3.0.exe --window-test
```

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

Demo 中的“图像组件”区域会优先查找仓库内 `assets/` 或 `resources/` 下的常见图片文件；没有资源时显示空状态文本，避免硬编码不存在路径。

## 布局与回归测试

- `KHBox` 和 `KVBox` 仅排列可见子控件。布局先预留最小尺寸，剩余空间按拉伸权重分配。控件达到上限后，多出的空间分给其他控件。容器太小时会按比例压缩最小尺寸。
- `KGridLayout` 先预留显式指定的行列及跨度，再按行填充空位。扩容后会恢复因超出网格容量而隐藏的控件。
- `KStack` 和 Dock 在切换到某一页时更新该页尺寸。`KSplitterPane` 的拖动范围会扣除边距和分隔条宽度。
- 批量创建控件可以沿用 FLTK 的 `begin()` 和 `end()`。需要立刻读取几何信息时调用 `activate()`，返回 `false` 表示本次没有重新布局。

使用 Visual Studio 的 v143 工具集和 x64 版 FLTK。项目从 `KswordFrame3.0/fltk/Debug/lib` 或 `KswordFrame3.0/fltk/Release/lib` 链接对应配置的静态库，这两个目录由 Git 忽略。布局基类和成员有变化，已有应用需要重新编译。

在仓库根目录运行以下命令。测试使用离屏绘制，无需打开示例窗口，失败时返回非零退出码。

```powershell
msbuild KswordFrame3.0.sln /m /p:Platform=x64 /p:Configuration=Debug
.\x64\Debug\KswordFrame3.0.exe --layout-test
msbuild KswordFrame3.0.sln /m /p:Platform=x64 /p:Configuration=Release
.\x64\Release\KswordFrame3.0.exe --layout-test
```

另有两项独立检查。`--memory-test` 测量 2 万行、50 列的表格在空表和写入 2,000 个值时增加的进程私有内存。`--window-test` 会短暂显示演示窗口，输出绘制后端及启动私有内存，核对 GDI 字宽、原生边框、缩放热区、标签页按需加载、表单回调和滚动，然后自动退出。

## Dock 系统

FLTK 原生 Dock API：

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

## 示例

`Main.cpp` 展示：

- K* 基础控件、文本/列表/表格、数值控件；
- `KImageView` 图像组件区域，展示资源加载、空状态和 Contain fit 模式；
- 动态主题色和深浅色切换；
- `KDockManager` 实际 Dock 面板；
- 启动参数 `--log-smoke-test` 可触发日志链路验证。
