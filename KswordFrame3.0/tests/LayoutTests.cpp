#include "../KswordGUI/KLayout.h"
#include "Fl_Box.H"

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
}

int RunLayoutTests() {
    TestBoxes();
    TestStack();
    std::printf("Layout tests: %d failures\n", failures);
    return failures ? 1 : 0;
}
