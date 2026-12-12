#pragma once

#include <KswordGUI.h>
#include <vector>

// 调用前先打开目标分组。每个函数创建一页，返回的指针由父分组管理。
namespace KShowcasePages {
Fl_Group* CreateBasicsPage(int x, int y, int w, int h);
Fl_Group* CreateLayoutPage(int x, int y, int w, int h);
Fl_Group* CreateNavigationPage(int x, int y, int w, int h);
Fl_Group* CreateContainerPage(int x, int y, int w, int h);
Fl_Group* CreateOverlayPage(int x, int y, int w, int h);
Fl_Group* CreateDataPage(int x, int y, int w, int h);
Fl_Group* CreateVisualPage(int x, int y, int w, int h);
Fl_Group* CreateInputPage(int x, int y, int w, int h);
std::vector<Fl_Group*> CreateAllPages(int x, int y, int w, int h);
}
