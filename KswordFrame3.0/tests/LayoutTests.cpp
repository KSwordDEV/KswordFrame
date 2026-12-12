#include "../KswordGUI/KLayout.h"
#include "../KswordGUI/KDock.h"
#include "../KswordGUI/KNavigation.h"
#include "../KswordGUI/KShowcasePages.h"
#include "../KswordGUI/KWidgets.h"
#include "Fl_Box.H"
#include "fl_draw.H"

#include <cstdio>

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "LayoutTests.cpp:%d failed: %s\n", __LINE__, #condition); ++failures; \
} } while (false)

struct Probe : Fl_Box {
    Probe() : Fl_Box(0, 0, 10, 12) {}
    int calls = 0;
    void resize(int x, int y, int w, int h) override {
        ++calls;
        Fl_Box::resize(x, y, w, h);
    }
};

int Mouse(Fl_Widget& target, int event, int x, int y) {
    Fl::e_keysym = FL_Button + FL_LEFT_MOUSE;
    Fl::e_x = x;
    Fl::e_y = y;
    return target.handle(event);
}

void TestBoxes() {
    KHBox box(10, 20, 103, 40);
    auto* a = new Probe;
    auto* b = new Probe;
    auto* c = new Probe;
    box.end();
    box.setPadding(0);
    box.setSpacing(1);
    CHECK(box.sizeHint().width == 32);
    CHECK(a->x() == 10 && b->x() == a->x() + a->w() + 1 && c->x() + c->w() == 113);
    a->calls = b->calls = c->calls = 0;
    for (int i = 0; i < 1000; ++i) box.layoutChildren();
    CHECK(!box.activate() && a->calls + b->calls + c->calls == 0);
    box.resize(11, 21, 105, 42);
    CHECK(a->calls == 1 && b->calls == 1 && c->calls == 1);
    b->hide();
    CHECK(box.activate());
    box.setStretch(1, 3);
    CHECK(a->w() == 26 && c->w() == 78);
    box.setSizePolicy(a, KSizePolicy::Fixed());
    CHECK(a->w() == 10 && a->h() == 12 && c->w() == 94);
    box.setSizeHints(c, {20, 1}, {40, 6}, {60, 5});
    CHECK(c->w() == 60 && c->h() == 5 && box.minimumSizeHint().width == 31);
    CHECK(box.maximumSizeHint().width == 71 && box.sizeHint().width == 51);
    b->show();
    box.activate();
    CHECK(b->w() == 33 && c->w() == 60);
    box.insert(*a, 3);
    box.activate();
    CHECK(box.child(2) == a && a->w() == 10 && a->x() + a->w() == 116);
    box.insert(*a, 0);
    delete b;
    box.resize(0, 0, 16, 5);
    CHECK(a->w() == 5 && c->w() == 10 && c->x() == 6);
    box.setPadding(30);
    CHECK(a->w() == 0 && c->w() == 0 && c->x() <= 16 && a->h() == 0);
    box.clear();
    CHECK(box.activate() && box.children() == 0);

    KVBox column(0, 0, 80, 103);
    column.end();
    column.setContentsMargins(2, 3, 4, 5);
    column.setGap(5);
    column.addWidget(new Probe, 2);
    column.addWidget(new Probe, 1);
    CHECK(column.child(0)->h() == 60 && column.child(1)->h() == 30);
    CHECK(column.child(1)->y() == 68 && column.child(0)->w() == 74);
    column.setSizeHints(column.child(0), {}, {}, {80, 20});
    CHECK(column.child(1)->h() == 70);
}

void TestStack() {
    KStack pages(1, 2, 100, 75);
    CHECK(pages.activeIndex() == -1);
    auto* first = new Probe;
    auto* last = new Probe;
    pages.end();
    pages.setContentsMargins(1, 2, 3, 4);
    CHECK(first->visible() && !last->visible() && first->w() == 96 && first->h() == 69);
    CHECK(pages.sizeHint().width == 14 && pages.sizeHint().height == 18);
    pages.resize(10, 20, 120, 80);
    CHECK(last->calls == 0);
    pages.setActiveIndex(9);
    CHECK(!first->visible() && last->visible() && last->x() == 11 && last->w() == 116);
    delete last;
    CHECK(pages.activate() && first->visible() && pages.activeIndex() == 0);
}

void TestGrid() {
    KGridLayout grid(10, 20, 107, 64);
    auto* a = new Probe;
    auto* b = new Probe;
    auto* c = new Probe;
    auto* span = new Probe;
    grid.end();
    grid.setPadding(0);
    grid.setSpacing(2);
    grid.setGrid(2, 3);
    grid.addWidget(span, 0, 1, 2, 2);
    CHECK(a->visible() && b->visible() && !c->visible() && span->visible());
    CHECK(a->x() == 10 && b->x() == 10 && b->y() == 53);
    CHECK(span->x() == a->x() + a->w() + 2 && span->x() + span->w() == 117);
    CHECK(span->h() == 64 && grid.sizeHint().height == 26);
    grid.setColumnMinimumWidth(0, 3);
    grid.setColumnStretch(0, 2);
    grid.setRowStretch(1, 2);
    grid.setRowMinimumHeight(0, 2);
    CHECK(a->w() == 53 && a->h() == 22 && b->h() == 40);
    grid.setSizeHints(span, {60, 40}, {70, 50}, {100, 80});
    CHECK(grid.minimumSizeHint().width == 65 && grid.minimumSizeHint().height >= 40);
    CHECK(span->w() >= 60 && span->h() >= 40);
    const int hint = grid.sizeHint().width;
    for (int width = 0; width <= 300; ++width) {
        grid.resize(10, 20, width, 64);
        CHECK(span->x() >= a->x() + a->w() && span->x() + span->w() <= 10 + width);
        CHECK(grid.sizeHint().width == hint);
    }
    span->hide();
    CHECK(grid.sizeHint().width < hint);
    span->show();
    CHECK(grid.sizeHint().width == hint);
    b->hide();
    grid.setGrid(3, 3);
    CHECK(!b->visible() && c->visible() && c->y() > b->y());
    grid.setGrid(1, 1);
    CHECK(!span->visible() && !c->visible());
    grid.setGrid(3, 3);
    CHECK(span->visible() && !b->visible());
    grid.setGap(100);
    grid.resize(10, 20, 3, 2);
    CHECK(span->w() >= 0 && span->h() >= 0 && span->x() + span->w() <= 13 && span->y() + span->h() <= 22);
}

void TestSplitter() {
    KSplitterPane split(10, 20, 120, 105);
    auto* a = new Probe;
    auto* b = new Probe;
    split.end();
    split.setContentsMargins(3, 4, 7, 1);
    split.setSpacing(10);
    split.setStretch(a, 3);
    split.setStretch(1, 1);
    CHECK(split.ratio() == 0.75 && a->w() == 75 && b->x() == 98 && b->w() == 25);
    CHECK(Mouse(split, FL_PUSH, 94, 40));
    CHECK(Mouse(split, FL_DRAG, 69, 40));
    CHECK(a->w() == 50 && b->w() == 50);
    CHECK(Mouse(split, FL_RELEASE, 69, 40));
    split.setRatio(0.75);
    split.setSizeHints(b, {40, 30}, {50, 50}, {200, 200});
    CHECK(a->w() == 60 && b->w() == 40 && split.minimumSizeHint().width == 60);
    split.setOrientation(KSplitterPaneOrientation::Vertical);
    CHECK(a->h() == 60 && b->y() == 94 && b->h() == 30);
    b->hide();
    split.activate();
    CHECK(a->h() == 100 && split.sizeHint().height == 17);
    b->show();
    split.setSizeHints(a, {40, 10}, {40, 10}, {200, 200});
    for (int size = 0; size <= 250; ++size) {
        split.resize(0, 0, size, size);
        CHECK(a->h() >= 0 && b->h() >= 0 && a->y() + a->h() <= b->y());
        CHECK(b->y() + b->h() <= size && b->x() + b->w() <= size);
    }
    split.setRatio(2);
    CHECK(split.ratio() == 0.9);
}

bool Inside(Fl_Widget* child, Fl_Widget* parent) {
    return child->w() >= 0 && child->h() >= 0 && child->x() >= parent->x() && child->y() >= parent->y()
        && child->x() + child->w() <= parent->x() + parent->w()
        && child->y() + child->h() <= parent->y() + parent->h();
}

void TestDock() {
    KDockManager manager(0, 0, 400, 300);
    manager.end();
    auto* a = new Probe;
    auto* b = new Probe;
    auto* first = KCreateDockWidget("First", a);
    auto* last = KCreateDockWidget("Last", b);
    manager.addDockWidget(KDockAreaPosition::Center, first);
    manager.tabifyDockWidget(first, last);
    auto* center = manager.area(KDockAreaPosition::Center);
    CHECK(!first->visible() && last->visible());
    a->calls = b->calls = 0;
    manager.resize(10, 20, 500, 360);
    CHECK(a->calls == 0 && b->calls == 1);
    center->setActiveIndex(0);
    CHECK(a->calls == 1 && first->visible() && !last->visible());
    CHECK(Inside(a, first) && Inside(first, center));
    manager.resize(0, 0, 51, 80);
    CHECK(Mouse(*center, FL_PUSH, 26, 5) && center->activeIndex() == 1);
    Mouse(*center, FL_RELEASE, 26, 5);
    CHECK(Mouse(*center, FL_PUSH, 25, 5) && center->activeIndex() == 0);
    Mouse(*center, FL_RELEASE, 25, 5);
    manager.splitDockWidget(first, last, KDockDropSide::Right);
    CHECK(first->dockArea() != last->dockArea());
    const auto layout = manager.saveLayout();
    CHECK(manager.restoreLayout(layout));
    for (int size : { 0, 1, 8, 30, 49, 77, 500 }) {
        manager.resize(3, 4, size, size);
        for (auto* dock : { first, last }) {
            CHECK(Inside(dock->dockArea(), &manager));
            CHECK(Inside(dock, dock->dockArea()) && Inside(dock->child(0), dock));
        }
        CHECK(first->dockArea()->w() + last->dockArea()->w() == size);
    }
}

void TestContainers() {
    KExpander section(0, 0, 100, 150);
    auto* a = new Probe;
    auto* hidden = new Probe;
    auto* b = new Probe;
    section.end();
    hidden->hide();
    section.layoutChildren();
    CHECK(a->y() + a->h() < b->y() && Inside(b, &section));
    section.setExpanded(false);
    CHECK(!a->visible() && !b->visible());
    section.resize(3, 2, 5, 12);
    section.setExpanded(true);
    CHECK(a->visible() && !hidden->visible() && b->visible());
    CHECK(Inside(a, &section) && Inside(b, &section));

    KCardGrid cards(10, 20, 342, 172);
    cards.setColumns(3);
    cards.setItems({ {"a"}, {"b"}, {"c"}, {"d"}, {"e"}, {"f"} });
    CHECK(Mouse(cards, FL_PUSH, 341, 181) && cards.activeIndex() == 5);
    Mouse(cards, FL_PUSH, 341, 182);
    Mouse(cards, FL_PUSH, 125, 40);
    CHECK(cards.activeIndex() == 5);
    CHECK(Mouse(cards, FL_PUSH, 131, 40) && cards.activeIndex() == 1);
    cards.resize(0, 0, 90, 40);
    CHECK(Mouse(cards, FL_PUSH, 70, 26) && cards.activeIndex() == 5);
}

bool PixelMatches(int x, int y, Fl_Color color) {
    unsigned char rgb[3] = {};
    unsigned char r, g, b;
    Fl::get_color(color, r, g, b);
    return fl_read_image(rgb, x, y, 1, 1) && rgb[0] == r && rgb[1] == g && rgb[2] == b;
}

void TestPainting() {
    const Fl_Offscreen buffer = fl_create_offscreen(360, 200);
    CHECK(buffer);
    if (!buffer) return;
    fl_begin_offscreen(buffer);
    KCardGrid cards(10, 20, 342, 172);
    cards.setItems({ {"a"}, {"b"}, {"c"}, {"d"}, {"e"}, {"f"} });
    cards.setAccentColor(FL_RED);
    cards.setActiveIndex(5);
    cards.draw();
    CHECK(PixelMatches(243, 180, FL_RED));
    CHECK(PixelMatches(243, 183, KThemeManager::instance().theme().panelBg));

    KVBox column(0, 0, 210, 110);
    auto* row = new KHBox(0, 0, 30, 20);
    auto* a = new Probe;
    auto* b = new Probe;
    row->end();
    column.end();
    column.activate();
    a->calls = b->calls = 0;
    for (int i = 0; i < 10; ++i) column.draw();
    CHECK(a->calls == 0 && b->calls == 0);
    column.resize(5, 5, 230, 130);
    CHECK(a->calls == 1 && b->calls == 1);
    fl_end_offscreen();
    fl_delete_offscreen(buffer);
}

void CheckPage(Fl_Group* page) {
    for (int i = 0; i < page->children(); ++i) {
        auto* a = page->child(i);
        CHECK(Inside(a, page));
        for (int j = 0; j < i; ++j) {
            auto* b = page->child(j);
            if (a->x() < b->x() + b->w() && b->x() < a->x() + a->w() &&
                a->y() < b->y() + b->h() && b->y() < a->y() + a->h()) {
                std::fprintf(stderr, "%s (%d x %d): children %d and %d overlap\n",
                    page->label(), page->w(), page->h(), j, i);
                ++failures;
            }
        }
    }
}

void TestShowcase() {
    for (int width : { 920, 1240 }) {
        for (auto* page : KShowcasePages::CreateAllPages(20, 116, width, 704)) {
            CheckPage(page);
            page->resize(15, 88, 930, 536);
            CheckPage(page);
            page->resize(30, 160, 1680, 900);
            CheckPage(page);
            delete page;
        }
    }
}

void TestTableAndCache() {
    struct Table : KTable {
        using KTable::KTable;
        void rightClick(int row, int col) {
            int width = 0, height = 0;
            find_cell(CONTEXT_CELL, row, col, Fl::e_x, Fl::e_y, width, height);
            Fl::e_x += width / 2;
            Fl::e_y += height / 2;
            Fl::e_keysym = FL_Button + FL_RIGHT_MOUSE;
            handle(FL_PUSH);
        }
    };
    Table table(0, 0, 480, 220);
    table.end();
    table.set_builtin_copy_context_menu_enabled(false);
    table.set_size(4, 3);
    table.set_cell(1, 0, "original");
    table.set_cell(1, 2, table.cell(1, 0));
    CHECK(std::string(table.cell(1, 2)) == "original" && !*table.cell(1, 1));
    table.set_cell(1, 2, nullptr);
    CHECK(!*table.cell(1, 2) && !*table.cell(3, 2));
    int row = 0, cell = 0;
    auto count = [](KTable*, int, int, void* data) { ++*static_cast<int*>(data); };
    table.set_row_context_menu_callback(1, count, &row);
    table.set_cell_context_menu_callback(1, 2, count, &cell);
    table.rightClick(1, 2);
    CHECK(cell == 1 && row == 0);
    table.set_size(3, 1);
    table.set_size(4, 3);
    table.rightClick(1, 2);
    CHECK(cell == 1 && row == 1);
    table.set_row_context_menu_callback(1, nullptr);
    table.rightClick(1, 2);
    CHECK(row == 1);

    KImageResource::clearCache();
    auto logo = KImageResource::Load("KswordFrame3.0/Resources/app_logo.png");
    if (!logo.valid()) logo = KImageResource::Load("Resources/app_logo.png");
    if (!logo.valid()) logo = KImageResource::Load("../../KswordFrame3.0/Resources/app_logo.png");
    CHECK(logo.valid() && KImageResource::cached(logo.path()));
    for (int i = 0; i < 130; ++i) KImageResource::Load("missing-test-" + std::to_string(i));
    CHECK(!KImageResource::cached(logo.path()) && logo.valid() && logo.image()->w() > 0);
    CHECK(!KImageResource::cached("missing-test-0") && KImageResource::cached("missing-test-129"));
    KImageResource::clearCache();
}
}

int RunLayoutTests() {
    TestBoxes();
    TestStack();
    TestGrid();
    TestSplitter();
    TestDock();
    TestContainers();
    TestPainting();
    TestShowcase();
    TestTableAndCache();
    std::printf("Layout tests: %d failures\n", failures);
    return failures ? 1 : 0;
}
