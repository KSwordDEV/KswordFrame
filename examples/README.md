# KswordGUI 中文组件示例

在 Visual Studio 中打开 [Showcase.vcxproj](Showcase.vcxproj)，按 **F5**。从总览页点击卡片进入示例，或用上方 12 个页签切换。要在自己的小工具里使用某个控件，先引入 `#include "KswordGUI.h"`，再参照下表找到相应函数。

第一次写界面，建议先读 [Main.cpp](../KswordFrame3.0/Main.cpp)。它用 `KForm` 自动排列输入框、文字和按钮。完整演示右上方的“简易表单”展示了如何从已有窗口打开另一张表单。

## 按功能查找源码

| 入口 | 可以尝试的操作 | 对应类型 |
| --- | --- | --- |
| [主窗口](Showcase.cpp#L470) | 拖动标题栏，缩放或最大化窗口 | `KTitleBar`、`KThemeManager` |
| [顶部工具区](Showcase.cpp#L176) | 打开子表单、切换主题、显示消息 | `KForm`、`KPanel`、`KButton`、`KText`、`KBreadcrumb` |
| [总览](Showcase.cpp#L223) · [页签初始化](Showcase.cpp#L446) | 单击卡片跳转，切回页面保留输入 | `KTabs`、`KMetricCard`、`KSectionHeader`、`KCardGrid`、`KTextDisplay` |
| [基础](KShowcasePages.cpp#L45) | 打开菜单，切换单选、复选和指示灯，观察底部文字 | `KToolbar`、`KMenuButton`、`KStatusBar`、`KGroupBox`、`KCheckBox`、`KRadioButton`、`KToggleButton`、`KLightButton`、`KSeparator` |
| [数值与滚动](KShowcasePages.cpp#L100) | 拖动滑块更新进度，修改数值查看只读输出 | `KCard`、`KSlider`、`KProgressBar`、`KCounter`、`KSpinner`、`KValueInput`、`KOutput`、`KScrollBar`、`KScrollArea` |
| [布局](KShowcasePages.cpp#L150) | 切换堆叠页，拖动两个分隔条，滚动折叠区 | `KHBox`、`KVBox`、`KSizePolicy`、`KStack`、`KGridLayout`、`KExpander`、`KScrollablePanel`、`KSplitterPane`、`KSplitter` |
| [表格](Showcase.cpp#L276) · [填充数据](Showcase.cpp#L112) | 右键复制，选择分类，追加或清空文字 | `KTable`、`KInput`、`KChoice`、`KTextBox`、`KAlert` |
| [输入](KShowcasePages.cpp#L512) | 输入搜索词，切换筛选条件，单击图标按钮 | `KSearchBox`、`KSegmentedControl`、`KSwitch`、`KChip`、`KColorSwatch`、`KIcon`、`KIconButton` |
| [导航](KShowcasePages.cpp#L217) | 展开树，打开命令面板，搜索 Green 并回车 | `KBreadcrumb`、`KTopNav`、`KSideNav`、`KTreeView`、`KStepper`、`KCommandPalette` |
| [容器](KShowcasePages.cpp#L264) | 选择卡片、展开分区和折叠面板 | `KSection`、`KCardGrid`、`KInspectorPanel`、`KAccordion` |
| [弹层](KShowcasePages.cpp#L307) | 打开六种浮窗，切换遮罩，调整加载进度 | `KToast`、`KTooltip`、`KPopover`、`KDrawer`、`KContextMenu`、`KModalDialog`、`KOverlayMask`、`KModalMask`、`KLoadingOverlay` |
| [数据](KShowcasePages.cpp#L436) | 选择列表行，单击空状态按钮清除树过滤条件 | `KListView`、`KPropertyGrid`、`KTreeView`、`KEmptyState` |
| [可视化](KShowcasePages.cpp#L465) | 查看指标、趋势、时间线和加载占位 | `KStatCard`、`KMetricCard`、`KProgressRing`、`KMiniChart`、`KTimeline`、`KAvatar`、`KBadge`、`KTag`、`KSkeleton` |
| [图像](Showcase.cpp#L366) | 加载本地图片并等比显示 | `KImageResource`、`KImageView`、`KKeyValueTable` |
| [Dock](Showcase.cpp#L313) | 拖出标签创建浮窗，拖回中心或边缘停靠 | `KDockManager`、`KDockWidget`、`KDockArea`、`KBrowser` |

## 复制代码时注意

- 在普通分组中创建的控件由父分组管理。每次 `begin()` 后都要用 `end()` 结束分组，否则下一个控件可能被放入错误的容器。
- `KLayoutGroup` 是布局公共基类，`KBoxLayout` 提供间距和伸缩设置。使用 `KHBox` 和 `KVBox` 创建横排与竖排布局。需要马上读取控件的实际尺寸时，调用 `activate()`。
- 独立程序调用一次 `form.run()`。在已有回调中打开子表单时，用 `form.show()` 并保留表单对象。临时弹窗的生命周期可参考 [Preview](KShowcasePages.cpp#L307)。
- 对话框的 `runModal()` 会等待用户决定。通知和提示使用 `showAt()` 后立即返回，示例用 `Fl::add_timeout` 延时关闭，不占用界面线程等待。
