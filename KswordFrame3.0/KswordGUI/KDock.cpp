#include "KDock.h"
#include "KTheme.h"
#include "Fl.H"
#include "fl_draw.H"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>
namespace {
// Dock metrics are intentionally small so the module stays lightweight and native.
const int kTitleHeight = 24;
const int kTabHeight = 24;
const int kButtonSize = 16;
const int kButtonGap = 4;
const int kMargin = 3;
const int kMinClientSize = 24;
const int kDragThreshold = 4;
const int kDropGuideSize = 28;
const int kDropGuideInset = 10;
// Dock palette helpers read the active runtime theme without storing stale colors.
Fl_Color kColorWindow() { return KThemeManager::instance().theme().windowBg; }
Fl_Color kColorPanel() { return KThemeManager::instance().theme().panelBg; }
Fl_Color kColorBorder() { return KThemeManager::instance().theme().border; }
Fl_Color kColorPrimary() { return KThemeManager::instance().theme().primary; }
Fl_Color kColorPrimaryDark() { return KThemeManager::instance().theme().primaryDark; }
Fl_Color kColorText() { return KThemeManager::instance().theme().text; }
Fl_Color kColorMuted() { return KThemeManager::instance().theme().mutedText; }
// Converts an area enum into a stable token used by saveLayout().
const char* PositionToToken(KDockAreaPosition position) {
    switch (position) {
    case KDockAreaPosition::Left:
        return "Left";
    case KDockAreaPosition::Right:
        return "Right";
    case KDockAreaPosition::Top:
        return "Top";
    case KDockAreaPosition::Bottom:
        return "Bottom";
    case KDockAreaPosition::Center:
    default:
        return "Center";
    }
}
// Parses a stable area token used by restoreLayout().
bool TokenToPosition(const std::string& token, KDockAreaPosition& position) {
    if (token == "Left") {
        position = KDockAreaPosition::Left;
        return true;
    }
    if (token == "Right") {
        position = KDockAreaPosition::Right;
        return true;
    }
    if (token == "Top") {
        position = KDockAreaPosition::Top;
        return true;
    }
    if (token == "Bottom") {
        position = KDockAreaPosition::Bottom;
        return true;
    }
    if (token == "Center") {
        position = KDockAreaPosition::Center;
        return true;
    }
    return false;
}
// Converts a drop overlay side into the current fixed KDockManager region.
KDockAreaPosition SideToPosition(KDockDropSide side) {
    switch (side) {
    case KDockDropSide::Left:
        return KDockAreaPosition::Left;
    case KDockDropSide::Right:
        return KDockAreaPosition::Right;
    case KDockDropSide::Top:
        return KDockAreaPosition::Top;
    case KDockDropSide::Bottom:
        return KDockAreaPosition::Bottom;
    case KDockDropSide::None:
    default:
        return KDockAreaPosition::Center;
    }
}
// Picks the nearest side inside a rectangle so the drag always has a side target.
KDockDropSide SideForPointInBox(int local_x, int local_y, int width, int height) {
    int safe_w = std::max(1, width);
    int safe_h = std::max(1, height);
    int left_distance = std::max(0, local_x);
    int right_distance = std::max(0, safe_w - 1 - local_x);
    int top_distance = std::max(0, local_y);
    int bottom_distance = std::max(0, safe_h - 1 - local_y);
    int best = std::min(std::min(left_distance, right_distance), std::min(top_distance, bottom_distance));
    if (best == left_distance) {
        return KDockDropSide::Left;
    }
    if (best == right_distance) {
        return KDockDropSide::Right;
    }
    if (best == top_distance) {
        return KDockDropSide::Top;
    }
    return KDockDropSide::Bottom;
}
// Escapes layout text so titles can contain separators without breaking restore.
std::string EscapeTitle(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (ch == '\\' || ch == '|' || ch == '\n' || ch == '\r') {
            out.push_back('\\');
            if (ch == '\n') {
                out.push_back('n');
            }
            else if (ch == '\r') {
                out.push_back('r');
            }
            else {
                out.push_back(ch);
            }
        }
        else {
            out.push_back(ch);
        }
    }
    return out;
}
// Reverses EscapeTitle() and tolerates simple unknown escape sequences.
std::string UnescapeTitle(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '\\' && i + 1 < value.size()) {
            ++i;
            if (value[i] == 'n') {
                out.push_back('\n');
            }
            else if (value[i] == 'r') {
                out.push_back('\r');
            }
            else {
                out.push_back(value[i]);
            }
        }
        else {
            out.push_back(value[i]);
        }
    }
    return out;
}
// Draws a compact square title-button with one printable glyph.
void DrawTitleButton(int x, int y, const char* glyph, Fl_Color bg) {
    fl_color(bg);
    fl_rectf(x, y, kButtonSize, kButtonSize);
    fl_color(kColorBorder());
    fl_rect(x, y, kButtonSize, kButtonSize);
    fl_color(kColorText());
    fl_font(FL_HELVETICA_BOLD, 11);
    fl_draw(glyph, x, y, kButtonSize, kButtonSize, FL_ALIGN_CENTER);
}
// Draws one square docking guide marker and highlights the active target side.
void DrawDropGuide(int x, int y, const char* label, bool active) {
    Fl_Color fill = active ? kColorPrimary() : kColorPanel();
    Fl_Color text = active ? FL_WHITE : kColorText();
    fl_color(fill);
    fl_rectf(x, y, kDropGuideSize, kDropGuideSize);
    fl_color(active ? kColorPrimaryDark() : kColorBorder());
    fl_rect(x, y, kDropGuideSize, kDropGuideSize);
    fl_color(text);
    fl_font(FL_HELVETICA_BOLD, 12);
    fl_draw(label, x, y, kDropGuideSize, kDropGuideSize, FL_ALIGN_CENTER);
}
// Draws the four side markers around either the manager or a hovered dock widget.
void DrawDropGuideSet(int box_x, int box_y, int box_w, int box_h, KDockDropSide active_side) {
    int safe_w = std::max(kDropGuideSize, box_w);
    int safe_h = std::max(kDropGuideSize, box_h);
    int center_x = box_x + safe_w / 2 - kDropGuideSize / 2;
    int center_y = box_y + safe_h / 2 - kDropGuideSize / 2;
    DrawDropGuide(center_x, box_y + kDropGuideInset, "T", active_side == KDockDropSide::Top);
    DrawDropGuide(center_x, box_y + safe_h - kDropGuideInset - kDropGuideSize, "B", active_side == KDockDropSide::Bottom);
    DrawDropGuide(box_x + kDropGuideInset, center_y, "L", active_side == KDockDropSide::Left);
    DrawDropGuide(box_x + safe_w - kDropGuideInset - kDropGuideSize, center_y, "R", active_side == KDockDropSide::Right);
}
// Draws a lightweight preview rectangle for the currently selected docking side.
void DrawDropPreview(int box_x, int box_y, int box_w, int box_h, KDockDropSide side) {
    int preview_x = box_x;
    int preview_y = box_y;
    int preview_w = std::max(1, box_w);
    int preview_h = std::max(1, box_h);
    int side_w = std::max(kDropGuideSize, preview_w / 4);
    int side_h = std::max(kDropGuideSize, preview_h / 4);
    if (side == KDockDropSide::Left) {
        preview_w = side_w;
    }
    else if (side == KDockDropSide::Right) {
        preview_x = box_x + std::max(0, box_w - side_w);
        preview_w = side_w;
    }
    else if (side == KDockDropSide::Top) {
        preview_h = side_h;
    }
    else if (side == KDockDropSide::Bottom) {
        preview_y = box_y + std::max(0, box_h - side_h);
        preview_h = side_h;
    }
    else {
        return;
    }
    fl_color(kColorPrimaryDark());
    fl_rect(preview_x, preview_y, preview_w, preview_h);
    fl_rect(preview_x + 1, preview_y + 1, std::max(1, preview_w - 2), std::max(1, preview_h - 2));
}
// Moves a widget from any current parent to a new group using normal FLTK ownership APIs.
void ReparentWidget(Fl_Widget* widget, Fl_Group* target) {
    if (!widget || !target) {
        return;
    }
    Fl_Group* old_parent = widget->parent();
    if (old_parent == target) {
        return;
    }
    if (old_parent) {
        old_parent->remove(widget);
    }
    target->add(widget);
}
// Computes root-screen coordinates for a widget by combining window root and widget local offsets.
void WidgetRootBox(const Fl_Widget* widget, int& root_x, int& root_y, int& width, int& height) {
    root_x = 0;
    root_y = 0;
    width = 0;
    height = 0;
    if (!widget) {
        return;
    }
    width = widget->w();
    height = widget->h();
    root_x = widget->x();
    root_y = widget->y();
    Fl_Window* top = widget->top_window();
    if (top) {
        root_x += top->x_root();
        root_y += top->y_root();
    }
}
// Returns a bounded integer so fixed side sizes never consume the whole manager.
int ClampSize(int value, int min_value, int max_value) {
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}
// IsAncestor walks FLTK parent links to detect an accidental containment cycle.
bool IsAncestor(const Fl_Widget* possible_ancestor, const Fl_Widget* widget) {
    for (const Fl_Widget* current = widget; current; current = current->parent()) {
        if (current == possible_ancestor) {
            return true;
        }
    }
    return false;
}
// ScopedLayoutFlag marks a manual layout pass and restores the flag on every exit.
class ScopedLayoutFlag {
public:
    // Stores a reference to the caller-owned flag and sets it for this scope.
    explicit ScopedLayoutFlag(bool& flag)
        : flag_(flag) {
        flag_ = true;
    }

    // Clears the caller-owned flag when the guarded layout pass finishes.
    ~ScopedLayoutFlag() {
        flag_ = false;
    }

private:
    bool& flag_;
};
} // namespace
KDockDropTarget::KDockDropTarget()
    : valid(false),
    scope(KDockDropScope::None),
    side(KDockDropSide::None),
    area(nullptr),
    dock(nullptr),
    position(KDockAreaPosition::Center) {
}

KDockWidget::KDockWidget(int x, int y, int w, int h, const char* title, Fl_Widget* content)
    : Fl_Group(x, y, w, h, title),
    title_(title ? title : "Dock"),
    content_(nullptr),
    manager_(nullptr),
    area_(nullptr),
    floating_window_(nullptr),
    dragging_(false),
    drag_started_(false),
    layouting_content_(false),
    drag_start_root_x_(0),
    drag_start_root_y_(0),
    drag_offset_x_(0),
    drag_offset_y_(0) {
    box(FL_FLAT_BOX);
    color(kColorPanel());
    copy_label(title_.c_str());
    // KDockWidget lays out its single content child explicitly in layoutContent().
    // Disabling Fl_Group's proportional child resizing prevents a second resize
    // policy from feeding content geometry back into this dock during resize().
    resizable(nullptr);
    begin();
    end();
    setContent(content);
}
KDockWidget::~KDockWidget() {
    // The floating window is a temporary host; detach this widget before deleting it.
    if (floating_window_) {
        floating_window_->remove(this);
        Fl_Window* host = floating_window_;
        floating_window_ = nullptr;
        delete host;
    }
}
void KDockWidget::draw() {
    // Draw the panel body first so hidden content never leaks through the title bar.
    fl_color(kColorPanel());
    fl_rectf(x(), y(), w(), h());
    fl_color(kColorBorder());
    fl_rect(x(), y(), w(), h());
    // Title bar carries drag semantics and button hit targets.
    fl_color(kColorWindow());
    fl_rectf(x() + 1, y() + 1, std::max(0, w() - 2), kTitleHeight - 1);
    fl_color(kColorBorder());
    fl_line(x(), y() + kTitleHeight, x() + w() - 1, y() + kTitleHeight);
    // Keep title text clipped away from the close and float buttons.
    int text_right = x() + w() - (kButtonSize * 2 + kButtonGap * 4);
    int text_w = std::max(0, text_right - (x() + 8));
    fl_color(kColorText());
    fl_font(FL_HELVETICA_BOLD, 12);
    fl_draw(title_.c_str(), x() + 8, y(), text_w, kTitleHeight, FL_ALIGN_LEFT | FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
    // Buttons are drawn with ASCII glyphs for portability across configured fonts.
    DrawTitleButton(x() + w() - kButtonSize * 2 - kButtonGap * 2, y() + 4, "^", kColorWindow());
    DrawTitleButton(x() + w() - kButtonSize - kButtonGap, y() + 4, "x", kColorWindow());
    // Draw only the active content child; KDockArea controls show/hide before redraw.
    draw_children();
}
int KDockWidget::handle(int event) {
    int local_x = Fl::event_x() - x();
    int local_y = Fl::event_y() - y();
    if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
        if (inCloseButton(local_x, local_y)) {
            closeDock();
            return 1;
        }
        if (inFloatButton(local_x, local_y)) {
            floatDock();
            return 1;
        }
        if (inTitleBar(local_x, local_y)) {
            dragging_ = true;
            drag_started_ = false;
            drag_start_root_x_ = Fl::event_x_root();
            drag_start_root_y_ = Fl::event_y_root();
            drag_offset_x_ = local_x;
            drag_offset_y_ = local_y;
            take_focus();
            return 1;
        }
    }
    if (event == FL_DRAG && dragging_) {
        int root_x = Fl::event_x_root();
        int root_y = Fl::event_y_root();
        int dx = root_x - drag_start_root_x_;
        int dy = root_y - drag_start_root_y_;
        if (!drag_started_ && (std::abs(dx) > kDragThreshold || std::abs(dy) > kDragThreshold)) {
            drag_started_ = true;
            beginFloatingDrag(root_x, root_y);
        }
        if (drag_started_) {
            moveFloatingWindowForDrag(root_x, root_y);
            if (manager_) {
                manager_->updateDockDrag(this, root_x, root_y);
            }
        }
        return 1;
    }
    if (event == FL_RELEASE && dragging_) {
        bool was_drag = drag_started_;
        dragging_ = false;
        drag_started_ = false;
        if (was_drag && manager_) {
            moveFloatingWindowForDrag(Fl::event_x_root(), Fl::event_y_root());
            manager_->dockWidgetFromDrag(this, Fl::event_x_root(), Fl::event_y_root());
            return 1;
        }
        if (manager_) {
            manager_->clearDockDrag();
        }
        return 1;
    }
    return Fl_Group::handle(event);
}
void KDockWidget::setContent(Fl_Widget* content) {
    if (content == this) {
        return;
    }
    if (content_ == content) {
        layoutContent();
        return;
    }
    // Detach old content but do not delete it; ownership stays with caller/FLTK tree.
    if (content_ && content_->parent() == this) {
        remove(content_);
    }
    content_ = content;
    if (content_) {
        // Some content widgets are Fl_Group subclasses. If such a widget was the
        // current FLTK group while this dock was constructed, FLTK may already
        // have inserted this dock below the future content. Break that accidental
        // ancestor relation before making the content a child of the dock.
        if (IsAncestor(content_, this)) {
            Fl_Group* dock_parent = parent();
            if (dock_parent) {
                dock_parent->remove(this);
            }
        }
        ReparentWidget(content_, this);
        content_->show();
    }
    layoutContent();
}
Fl_Widget* KDockWidget::content() const {
    return content_;
}
void KDockWidget::setTitle(const std::string& title) {
    title_ = title;
    copy_label(title_.c_str());
    redraw();
}
const std::string& KDockWidget::title() const {
    return title_;
}
void KDockWidget::setDockManager(KDockManager* manager) {
    manager_ = manager;
}
KDockManager* KDockWidget::dockManager() const {
    return manager_;
}
void KDockWidget::setDockArea(KDockArea* area) {
    area_ = area;
}
KDockArea* KDockWidget::dockArea() const {
    return area_;
}
void KDockWidget::floatDock() {
    if (floating_window_) {
        floating_window_->show();
        floating_window_->take_focus();
        return;
    }
    int root_x = 0;
    int root_y = 0;
    int old_w = 0;
    int old_h = 0;
    WidgetRootBox(this, root_x, root_y, old_w, old_h);
    int float_w = std::max(260, old_w > 0 ? old_w : 320);
    int float_h = std::max(180, old_h > 0 ? old_h : 240);
    createFloatingWindowAt(root_x + 32, root_y + 32, float_w, float_h);
}
void KDockWidget::closeDock() {
    // Close means hidden and removed from its area, not deleted.
    if (area_) {
        area_->removeDockWidget(this);
    }
    if (floating_window_) {
        floating_window_->hide();
        floating_window_->remove(this);
        Fl_Window* host = floating_window_;
        floating_window_ = nullptr;
        delete host;
    }
    if (parent()) {
        parent()->remove(this);
    }
    area_ = nullptr;
    hide();
}
void KDockWidget::layoutContent() {
    if (!content_ || layouting_content_) {
        return;
    }
    ScopedLayoutFlag guard(layouting_content_);
    // Content uses the full area below the native title bar.
    int client_x = x() + kMargin;
    int client_y = y() + kTitleHeight + kMargin;
    int client_w = std::max(kMinClientSize, w() - kMargin * 2);
    int client_h = std::max(kMinClientSize, h() - kTitleHeight - kMargin * 2);
    // Only issue a real resize when geometry changed. This avoids needless
    // virtual resize callbacks from child Fl_Group widgets during tab changes.
    if (content_->x() != client_x || content_->y() != client_y ||
        content_->w() != client_w || content_->h() != client_h) {
        content_->resize(client_x, client_y, client_w, client_h);
    }
    content_->show();
    redraw();
}
bool KDockWidget::isFloating() const {
    return floating_window_ != nullptr;
}
void KDockWidget::resize(int x, int y, int w, int h) {
    Fl_Group::resize(x, y, w, h);
    layoutContent();
}
void KDockWidget::detachFloatingWindow() {
    if (!floating_window_) {
        return;
    }
    // The dock itself survives; only the temporary host window is destroyed.
    Fl_Window* host = floating_window_;
    floating_window_ = nullptr;
    host->hide();
    if (parent() == host) {
        host->remove(this);
    }
    delete host;
}
void KDockWidget::createFloatingWindowAt(int root_x, int root_y, int width, int height) {
    int float_w = std::max(260, width);
    int float_h = std::max(180, height);
    // Existing floating hosts are reused so drag operations do not churn windows.
    if (floating_window_) {
        floating_window_->resize(root_x, root_y, float_w, float_h);
        resize(0, 0, float_w, float_h);
        show();
        floating_window_->show();
        return;
    }
    // Removing through the area keeps tab bookkeeping consistent before reparenting.
    KDockManager* active_manager = manager_;
    if (area_) {
        area_->removeDockWidget(this);
    }
    else if (parent()) {
        parent()->remove(this);
    }
    area_ = nullptr;
    floating_window_ = new Fl_Window(root_x, root_y, float_w, float_h, title_.c_str());
    floating_window_->begin();
    floating_window_->add(this);
    resize(0, 0, float_w, float_h);
    floating_window_->resizable(this);
    floating_window_->end();
    show();
    floating_window_->show();
    floating_window_->take_focus();
    // The manager must hide now-empty side areas as soon as a dock leaves them.
    if (active_manager) {
        active_manager->layoutAreas();
        active_manager->redraw();
    }
}
void KDockWidget::beginFloatingDrag(int root_x, int root_y) {
    int old_w = std::max(260, w());
    int old_h = std::max(180, h());
    int float_x = root_x - drag_offset_x_;
    int float_y = root_y - drag_offset_y_;
    createFloatingWindowAt(float_x, float_y, old_w, old_h);
}
void KDockWidget::moveFloatingWindowForDrag(int root_x, int root_y) {
    if (!floating_window_) {
        return;
    }
    int float_x = root_x - drag_offset_x_;
    int float_y = root_y - drag_offset_y_;
    // Moving the top-level host gives the user immediate visual separation.
    floating_window_->position(float_x, float_y);
}
bool KDockWidget::inTitleBar(int local_x, int local_y) const {
    return local_x >= 0 && local_x < w() && local_y >= 0 && local_y < kTitleHeight;
}
bool KDockWidget::inCloseButton(int local_x, int local_y) const {
    int bx = w() - kButtonSize - kButtonGap;
    int by = 4;
    return local_x >= bx && local_x < bx + kButtonSize && local_y >= by && local_y < by + kButtonSize;
}
bool KDockWidget::inFloatButton(int local_x, int local_y) const {
    int bx = w() - kButtonSize * 2 - kButtonGap * 2;
    int by = 4;
    return local_x >= bx && local_x < bx + kButtonSize && local_y >= by && local_y < by + kButtonSize;
}
KDockArea::KDockArea(int x, int y, int w, int h, KDockAreaPosition position, const char* label)
    : Fl_Group(x, y, w, h, label),
    position_(position),
    docks_(),
    active_index_(-1),
    layouting_docks_(false) {
    box(FL_FLAT_BOX);
    color(kColorWindow());
    // Dock areas perform tab/content placement in layoutDocks(); FLTK's
    // default group-resize policy would otherwise move docks a second time.
    resizable(nullptr);
    begin();
    end();
}
void KDockArea::draw() {
    fl_color(kColorWindow());
    fl_rectf(x(), y(), w(), h());
    fl_color(kColorBorder());
    fl_rect(x(), y(), w(), h());
    // Draw tabs before children; inactive docks are hidden by layoutDocks().
    int count = dockCount();
    if (count > 0) {
        int tab_w = std::max(40, w() / count);
        for (int i = 0; i < count; ++i) {
            int tx = x() + i * tab_w;
            int tw = (i == count - 1) ? (x() + w() - tx) : tab_w;
            bool selected = (i == active_index_);
            fl_color(selected ? kColorPrimary() : kColorPanel());
            fl_rectf(tx, y(), std::max(0, tw), kTabHeight);
            fl_color(kColorBorder());
            fl_rect(tx, y(), std::max(0, tw), kTabHeight);
            fl_color(selected ? FL_WHITE : kColorMuted());
            fl_font(FL_HELVETICA, 12);
            const char* tab_label = docks_[i] ? docks_[i]->title().c_str() : "";
            fl_draw(tab_label, tx + 6, y(), std::max(0, tw - 12), kTabHeight, FL_ALIGN_LEFT | FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
        }
    }
    draw_children();
}
int KDockArea::handle(int event) {
    if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
        int local_x = Fl::event_x() - x();
        int local_y = Fl::event_y() - y();
        int index = tabIndexAt(local_x, local_y);
        if (index >= 0 && index < dockCount()) {
            active_index_ = index;
            layoutDocks();
            redraw();
            return 1;
        }
    }
    return Fl_Group::handle(event);
}
void KDockArea::addDockWidget(KDockWidget* widget) {
    if (!widget) {
        return;
    }
    // Avoid duplicate tabs while still making the requested dock active.
    auto existing = std::find(docks_.begin(), docks_.end(), widget);
    if (existing == docks_.end()) {
        docks_.push_back(widget);
    }
    active_index_ = static_cast<int>(std::find(docks_.begin(), docks_.end(), widget) - docks_.begin());
    if (widget->isFloating()) {
        widget->detachFloatingWindow();
    }
    ReparentWidget(widget, this);
    widget->setDockArea(this);
    widget->show();
    layoutDocks();
    redraw();
}
void KDockArea::removeDockWidget(KDockWidget* widget) {
    if (!widget) {
        return;
    }
    auto it = std::find(docks_.begin(), docks_.end(), widget);
    if (it == docks_.end()) {
        return;
    }
    int removed_index = static_cast<int>(it - docks_.begin());
    docks_.erase(it);
    if (widget->parent() == this) {
        remove(widget);
    }
    widget->setDockArea(nullptr);
    widget->hide();
    if (docks_.empty()) {
        active_index_ = -1;
    }
    else if (active_index_ >= removed_index) {
        active_index_ = std::max(0, active_index_ - 1);
    }
    if (active_index_ >= dockCount()) {
        active_index_ = dockCount() - 1;
    }
    layoutDocks();
    redraw();
}
void KDockArea::setActiveDockWidget(KDockWidget* widget) {
    auto it = std::find(docks_.begin(), docks_.end(), widget);
    if (it == docks_.end()) {
        return;
    }
    active_index_ = static_cast<int>(it - docks_.begin());
    layoutDocks();
    redraw();
}
KDockWidget* KDockArea::activeDockWidget() const {
    if (active_index_ < 0 || active_index_ >= dockCount()) {
        return nullptr;
    }
    return docks_[active_index_];
}
int KDockArea::dockCount() const {
    return static_cast<int>(docks_.size());
}
KDockWidget* KDockArea::dockAt(int index) const {
    if (index < 0 || index >= dockCount()) {
        return nullptr;
    }
    return docks_[index];
}
KDockAreaPosition KDockArea::position() const {
    return position_;
}
void KDockArea::layoutDocks() {
    if (layouting_docks_) {
        return;
    }
    ScopedLayoutFlag guard(layouting_docks_);
    int content_x = x() + 1;
    int content_y = y() + (dockCount() > 0 ? kTabHeight : 1);
    int content_w = std::max(kMinClientSize, w() - 2);
    int content_h = std::max(kMinClientSize, h() - (dockCount() > 0 ? kTabHeight : 1) - 1);
    for (int i = 0; i < dockCount(); ++i) {
        KDockWidget* dock = docks_[i];
        if (!dock) {
            continue;
        }
        // Geometry checks keep inactive tabs from receiving redundant resize
        // calls and reduce the chance of reentrant FLTK group layout.
        if (dock->x() != content_x || dock->y() != content_y ||
            dock->w() != content_w || dock->h() != content_h) {
            dock->resize(content_x, content_y, content_w, content_h);
        }
        dock->setDockArea(this);
        if (i == active_index_) {
            dock->show();
        }
        else {
            dock->hide();
        }
    }
}
void KDockArea::resize(int x, int y, int w, int h) {
    Fl_Group::resize(x, y, w, h);
    layoutDocks();
}
int KDockArea::tabIndexAt(int local_x, int local_y) const {
    if (local_y < 0 || local_y >= kTabHeight || local_x < 0 || local_x >= w()) {
        return -1;
    }
    int count = dockCount();
    if (count <= 0) {
        return -1;
    }
    int tab_w = std::max(40, w() / count);
    int index = local_x / tab_w;
    if (index >= count) {
        index = count - 1;
    }
    return index;
}
KDockManager::KDockManager(int x, int y, int w, int h, const char* label)
    : Fl_Group(x, y, w, h, label),
    left_(nullptr),
    right_(nullptr),
    top_(nullptr),
    bottom_(nullptr),
    center_(nullptr),
    known_docks_(),
    active_drop_target_(),
    dragging_widget_(nullptr),
    left_width_(220),
    right_width_(220),
    top_height_(150),
    bottom_height_(150),
    layouting_areas_(false) {
    box(FL_FLAT_BOX);
    color(kColorWindow());
    begin();
    left_ = new KDockArea(0, 0, 1, 1, KDockAreaPosition::Left, "Left");
    right_ = new KDockArea(0, 0, 1, 1, KDockAreaPosition::Right, "Right");
    top_ = new KDockArea(0, 0, 1, 1, KDockAreaPosition::Top, "Top");
    bottom_ = new KDockArea(0, 0, 1, 1, KDockAreaPosition::Bottom, "Bottom");
    center_ = new KDockArea(0, 0, 1, 1, KDockAreaPosition::Center, "Center");
    end();
    // The manager owns a five-region layout algorithm, so children are resized
    // only by layoutAreas(). Leaving the default Fl_Group policy active can
    // compete with that algorithm during window resizes.
    resizable(nullptr);
    layoutAreas();
}
void KDockManager::draw() {
    // The manager owns the final overlay pass, so draw children before guides.
    fl_color(kColorWindow());
    fl_rectf(x(), y(), w(), h());
    fl_color(kColorBorder());
    fl_rect(x(), y(), w(), h());
    draw_children();
    drawDropOverlay();
}
void KDockManager::addDockWidget(KDockAreaPosition position, KDockWidget* widget) {
    if (!widget) {
        return;
    }
    rememberDock(widget);
    widget->setDockManager(this);
    removeDockFromAreas(widget);
    KDockArea* target = area(position);
    if (!target) {
        target = center_;
    }
    target->addDockWidget(widget);
    layoutAreas();
    redraw();
}
KDockArea* KDockManager::area(KDockAreaPosition position) const {
    switch (position) {
    case KDockAreaPosition::Left:
        return left_;
    case KDockAreaPosition::Right:
        return right_;
    case KDockAreaPosition::Top:
        return top_;
    case KDockAreaPosition::Bottom:
        return bottom_;
    case KDockAreaPosition::Center:
    default:
        return center_;
    }
}
void KDockManager::dockWidgetFromDrag(KDockWidget* widget, int root_x, int root_y) {
    if (!widget) {
        return;
    }
    KDockDropTarget target = dropTargetForRootPoint(widget, root_x, root_y);
    active_drop_target_ = target;
    // Invalid targets mean the dock remains in its floating host at release.
    if (!target.valid) {
        if (!widget->isFloating()) {
            widget->floatDock();
        }
        clearDockDrag();
        return;
    }
    addDockWidget(positionForDropTarget(target), widget);
    clearDockDrag();
}
void KDockManager::updateDockDrag(KDockWidget* widget, int root_x, int root_y) {
    dragging_widget_ = widget;
    active_drop_target_ = dropTargetForRootPoint(widget, root_x, root_y);
    redraw();
}
void KDockManager::clearDockDrag() {
    active_drop_target_ = KDockDropTarget();
    dragging_widget_ = nullptr;
    redraw();
}
std::string KDockManager::saveLayout() const {
    std::ostringstream out;
    out << "KDockLayout 1\n";
    const KDockArea* areas[] = { left_, right_, top_, bottom_, center_ };
    for (const KDockArea* dock_area : areas) {
        if (!dock_area) {
            continue;
        }
        for (int i = 0; i < dock_area->dockCount(); ++i) {
            KDockWidget* dock = dock_area->dockAt(i);
            if (dock) {
                out << PositionToToken(dock_area->position()) << "|" << EscapeTitle(dock->title()) << "\n";
            }
        }
    }
    return out.str();
}
bool KDockManager::restoreLayout(const std::string& layoutText) {
    std::istringstream in(layoutText);
    std::string line;
    bool restored_any = false;
    if (!std::getline(in, line)) {
        return false;
    }
    if (line != "KDockLayout 1") {
        return false;
    }
    // Clear all current memberships; docks stay registered and are re-added by title.
    std::vector<KDockWidget*> registered = known_docks_;
    for (KDockWidget* dock : registered) {
        removeDockFromAreas(dock);
        if (dock) {
            dock->hide();
        }
    }
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::size_t separator = line.find('|');
        if (separator == std::string::npos) {
            continue;
        }
        KDockAreaPosition position = KDockAreaPosition::Center;
        if (!TokenToPosition(line.substr(0, separator), position)) {
            continue;
        }
        KDockWidget* dock = findDockByTitle(UnescapeTitle(line.substr(separator + 1)));
        if (!dock) {
            continue;
        }
        addDockWidget(position, dock);
        restored_any = true;
    }
    layoutAreas();
    redraw();
    return restored_any;
}
void KDockManager::layoutAreas() {
    if (layouting_areas_) {
        return;
    }
    ScopedLayoutFlag guard(layouting_areas_);
    bool show_left = left_ && left_->dockCount() > 0;
    bool show_right = right_ && right_->dockCount() > 0;
    bool show_top = top_ && top_->dockCount() > 0;
    bool show_bottom = bottom_ && bottom_->dockCount() > 0;
    int side_limit = std::max(80, w() / 3);
    int top_limit = std::max(60, h() / 3);
    int left_w = show_left ? ClampSize(left_width_, 80, side_limit) : 0;
    int right_w = show_right ? ClampSize(right_width_, 80, side_limit) : 0;
    int top_h = show_top ? ClampSize(top_height_, 60, top_limit) : 0;
    int bottom_h = show_bottom ? ClampSize(bottom_height_, 60, top_limit) : 0;
    int middle_x = x() + left_w;
    int middle_y = y() + top_h;
    int middle_w = std::max(kMinClientSize, w() - left_w - right_w);
    int middle_h = std::max(kMinClientSize, h() - top_h - bottom_h);
    if (left_) {
        left_->resize(x(), middle_y, std::max(1, left_w), middle_h);
        show_left ? left_->show() : left_->hide();
    }
    if (right_) {
        right_->resize(x() + w() - right_w, middle_y, std::max(1, right_w), middle_h);
        show_right ? right_->show() : right_->hide();
    }
    if (top_) {
        top_->resize(middle_x, y(), middle_w, std::max(1, top_h));
        show_top ? top_->show() : top_->hide();
    }
    if (bottom_) {
        bottom_->resize(middle_x, y() + h() - bottom_h, middle_w, std::max(1, bottom_h));
        show_bottom ? bottom_->show() : bottom_->hide();
    }
    if (center_) {
        center_->resize(middle_x, middle_y, middle_w, middle_h);
        center_->show();
    }
}
void KDockManager::resize(int x, int y, int w, int h) {
    Fl_Group::resize(x, y, w, h);
    layoutAreas();
}
void KDockManager::rememberDock(KDockWidget* widget) {
    if (!widget) {
        return;
    }
    if (std::find(known_docks_.begin(), known_docks_.end(), widget) == known_docks_.end()) {
        known_docks_.push_back(widget);
    }
}
KDockWidget* KDockManager::findDockByTitle(const std::string& title) const {
    for (KDockWidget* dock : known_docks_) {
        if (dock && dock->title() == title) {
            return dock;
        }
    }
    return nullptr;
}
void KDockManager::removeDockFromAreas(KDockWidget* widget) {
    if (!widget) {
        return;
    }
    KDockArea* areas[] = { left_, right_, top_, bottom_, center_ };
    for (KDockArea* dock_area : areas) {
        if (dock_area) {
            dock_area->removeDockWidget(widget);
        }
    }
}
KDockAreaPosition KDockManager::dropPositionForRootPoint(int root_x, int root_y) const {
    int root_box_x = 0;
    int root_box_y = 0;
    int root_box_w = 0;
    int root_box_h = 0;
    WidgetRootBox(this, root_box_x, root_box_y, root_box_w, root_box_h);
    int local_x = root_x - root_box_x;
    int local_y = root_y - root_box_y;
    return SideToPosition(SideForPointInBox(local_x, local_y, root_box_w, root_box_h));
}
KDockDropTarget KDockManager::dropTargetForRootPoint(KDockWidget* widget, int root_x, int root_y) const {
    KDockDropTarget target;
    int manager_root_x = 0;
    int manager_root_y = 0;
    int manager_w = 0;
    int manager_h = 0;
    WidgetRootBox(this, manager_root_x, manager_root_y, manager_w, manager_h);
    // Outside the manager is intentionally invalid so the dock remains floating.
    if (root_x < manager_root_x || root_x >= manager_root_x + manager_w ||
        root_y < manager_root_y || root_y >= manager_root_y + manager_h) {
        return target;
    }
    KDockArea* areas[] = { center_, left_, right_, top_, bottom_ };
    for (KDockArea* dock_area : areas) {
        if (!dock_area || !dock_area->visible() || dock_area->dockCount() <= 0) {
            continue;
        }
        KDockWidget* dock = dock_area->activeDockWidget();
        if (!dock || dock == widget || !dock->visible() || dock->isFloating()) {
            continue;
        }
        int dock_root_x = 0;
        int dock_root_y = 0;
        int dock_w = 0;
        int dock_h = 0;
        WidgetRootBox(dock, dock_root_x, dock_root_y, dock_w, dock_h);
        if (root_x < dock_root_x || root_x >= dock_root_x + dock_w ||
            root_y < dock_root_y || root_y >= dock_root_y + dock_h) {
            continue;
        }
        target.valid = true;
        target.scope = KDockDropScope::DockWidget;
        target.side = SideForPointInBox(root_x - dock_root_x, root_y - dock_root_y, dock_w, dock_h);
        target.area = dock_area;
        target.dock = dock;
        target.position = dock_area->position();
        return target;
    }
    target.valid = true;
    target.scope = KDockDropScope::MainWindow;
    target.side = SideForPointInBox(root_x - manager_root_x, root_y - manager_root_y, manager_w, manager_h);
    target.position = SideToPosition(target.side);
    target.area = area(target.position);
    return target;
}
KDockAreaPosition KDockManager::positionForDropTarget(const KDockDropTarget& target) const {
    if (!target.valid) {
        return KDockAreaPosition::Center;
    }
    if (target.scope == KDockDropScope::DockWidget) {
        // TODO: Replace this fixed-region mapping with a real nested split tree
        // when KDockArea gains per-dock split nodes. For now, dock-local side
        // drops are calculated and visualized, then mapped into existing regions.
        return SideToPosition(target.side);
    }
    return SideToPosition(target.side);
}
void KDockManager::drawDropOverlay() {
    if (!active_drop_target_.valid) {
        return;
    }
    // Main-window guides are always drawn while the pointer is inside manager.
    KDockDropSide main_side = active_drop_target_.scope == KDockDropScope::MainWindow
        ? active_drop_target_.side
        : KDockDropSide::None;
    DrawDropGuideSet(x(), y(), w(), h(), main_side);
    if (active_drop_target_.scope == KDockDropScope::MainWindow) {
        DrawDropPreview(x(), y(), w(), h(), active_drop_target_.side);
        return;
    }
    if (active_drop_target_.scope != KDockDropScope::DockWidget || !active_drop_target_.dock) {
        return;
    }
    int window_root_x = 0;
    int window_root_y = 0;
    if (top_window()) {
        window_root_x = top_window()->x_root();
        window_root_y = top_window()->y_root();
    }
    int dock_root_x = 0;
    int dock_root_y = 0;
    int dock_w = 0;
    int dock_h = 0;
    WidgetRootBox(active_drop_target_.dock, dock_root_x, dock_root_y, dock_w, dock_h);
    int dock_x = dock_root_x - window_root_x;
    int dock_y = dock_root_y - window_root_y;
    DrawDropPreview(dock_x, dock_y, dock_w, dock_h, active_drop_target_.side);
    DrawDropGuideSet(dock_x, dock_y, dock_w, dock_h, active_drop_target_.side);
}
KDockManager* KCreateDockManager(int x, int y, int w, int h) {
    return new KDockManager(x, y, w, h);
}
KDockWidget* KCreateDockWidget(const char* title, Fl_Widget* content) {
    // Some FLTK group-derived content widgets may still be the current group
    // after construction. Creating the dock while that is true can make the
    // dock a child of its own future content, so remember a safe caller group.
    Fl_Group* previous_current = Fl_Group::current();
    Fl_Group* restore_current = previous_current;
    if (content && IsAncestor(content, previous_current)) {
        restore_current = content->parent();
    }
    Fl_Group::current(restore_current);
    int content_w = content ? std::max(260, content->w() + kMargin * 2) : 320;
    int content_h = content ? std::max(180, content->h() + kTitleHeight + kMargin * 2) : 240;
    KDockWidget* dock = new KDockWidget(0, 0, content_w, content_h, title, content);
    // Restore the caller's construction context after the composite dock closes
    // its own group. Never restore to a group now contained by the new dock.
    if (restore_current == dock || IsAncestor(dock, restore_current)) {
        restore_current = dock->parent();
    }
    Fl_Group::current(restore_current);
    return dock;
}
