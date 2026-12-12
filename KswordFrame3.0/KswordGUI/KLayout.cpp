#include "KLayout.h"

#include "fl_draw.H"

#include <algorithm>

namespace {
constexpr int kFont = 12;
constexpr int kTitleFont = 14;

// DrawText renders clipped text with the shared K typography; returns no value.
void DrawText(const std::string& text, int x, int y, int w, int h, Fl_Color color, Fl_Align align, int size = kFont) {
    if (text.empty() || w <= 0 || h <= 0) return;
    fl_color(color); fl_font(FL_HELVETICA, size); fl_draw(text.c_str(), x, y, w, h, align | FL_ALIGN_INSIDE);
}

// DrawBorder renders the one-pixel square frame used by layout containers.
void DrawBorder(int x, int y, int w, int h, Fl_Color color) { fl_color(color); fl_rect(x, y, w, h); }

// ClampRatio keeps splitter panes usable even with extreme input.
double ClampRatio(double ratio) { return std::max(0.1, std::min(0.9, ratio)); }

// HasOnlyChildDamage prevents container backgrounds from being repainted during
// child-only updates such as text caret blinking, input focus, or table cell
// selection. Inputs are live widgets; output is true when only child damage is set.
bool HasOnlyChildDamage(const Fl_Widget* widget) {
    if (!widget) {
        return false;
    }
    const unsigned int damage = widget->damage();
    return (damage & FL_DAMAGE_CHILD) != 0 &&
        (damage & (FL_DAMAGE_ALL | FL_DAMAGE_EXPOSE)) == 0;
}
}

KSize::KSize(int width_value, int height_value)
    : width(width_value),
    height(height_value) {
    // Value type constructor stores caller-provided dimensions directly.  The
    // layout algorithms clamp when consuming hints, so this constructor returns
    // no value and performs no hidden policy decisions.
}

KMargins::KMargins(int left_value, int top_value, int right_value, int bottom_value)
    : left(left_value),
    top(top_value),
    right(right_value),
    bottom(bottom_value) {
    // Margins are stored in Qt-compatible left/top/right/bottom order and are
    // later subtracted from the available layout rectangle.
}

KSizePolicy::KSizePolicy(KSizePolicyType horizontal, KSizePolicyType vertical, int horizontal_stretch, int vertical_stretch)
    : horizontal_policy_(horizontal),
    vertical_policy_(vertical),
    horizontal_stretch_(std::max(0, horizontal_stretch)),
    vertical_stretch_(std::max(0, vertical_stretch)) {
    // The policy object only stores metadata; layouts decide how each policy
    // affects geometry during activate()/layoutChildren().
}

KSizePolicy KSizePolicy::Fixed() { return KSizePolicy(KSizePolicyType::Fixed, KSizePolicyType::Fixed, 0, 0); }
KSizePolicy KSizePolicy::Minimum() { return KSizePolicy(KSizePolicyType::Minimum, KSizePolicyType::Minimum, 0, 0); }
KSizePolicy KSizePolicy::Expanding(int horizontal_stretch, int vertical_stretch) { return KSizePolicy(KSizePolicyType::Expanding, KSizePolicyType::Expanding, horizontal_stretch, vertical_stretch); }
KSizePolicy KSizePolicy::Fill(int horizontal_stretch, int vertical_stretch) { return KSizePolicy(KSizePolicyType::Fill, KSizePolicyType::Fill, horizontal_stretch, vertical_stretch); }
KSizePolicyType KSizePolicy::horizontalPolicy() const { return horizontal_policy_; }
KSizePolicyType KSizePolicy::verticalPolicy() const { return vertical_policy_; }
void KSizePolicy::setHorizontalPolicy(KSizePolicyType policy) { horizontal_policy_ = policy; }
void KSizePolicy::setVerticalPolicy(KSizePolicyType policy) { vertical_policy_ = policy; }
int KSizePolicy::horizontalStretch() const { return horizontal_stretch_; }
int KSizePolicy::verticalStretch() const { return vertical_stretch_; }
void KSizePolicy::setHorizontalStretch(int stretch) { horizontal_stretch_ = std::max(0, stretch); }
void KSizePolicy::setVerticalStretch(int stretch) { vertical_stretch_ = std::max(0, stretch); }

KLayoutItem::KLayoutItem()
    : widget(nullptr),
    size_policy(KSizePolicy::Fill()),
    minimum_size(0, 0),
    preferred_size(0, 0),
    maximum_size(kKLayoutMaximumSize, kKLayoutMaximumSize),
    stretch(0),
    row(0),
    column(0),
    row_span(1),
    column_span(1),
    has_minimum_size(false),
    has_preferred_size(false),
    has_maximum_size(false),
    has_grid_position(false) {
    // Empty metadata is safe for vector storage and ignored until a widget is set.
}

KLayoutItem::KLayoutItem(Fl_Widget* widget_value)
    : KLayoutItem() {
    // Capture construction geometry as the initial preferred size.  Callers can
    // later override these hints with setSizeHints().
    widget = widget_value;
    if (widget) {
        preferred_size = KSize(widget->w(), widget->h());
        has_preferred_size = true;
    }
}

namespace {
int Limit(long long value) {
    return static_cast<int>(std::max(0LL, std::min<long long>(kKLayoutMaximumSize, value)));
}

struct Axis {
    int minimum = 0;
    int preferred = 0;
    int maximum = kKLayoutMaximumSize;
    int weight = 1;
    int size = 0;
    int position = 0;
};

int HintValue(const Axis& axis, KLayoutGroup::Hint hint) {
    if (hint == KLayoutGroup::Hint::Minimum) return axis.minimum;
    if (hint == KLayoutGroup::Hint::Maximum) return axis.maximum;
    return axis.preferred;
}

Axis Constraint(const KLayoutItem& item, bool horizontal) {
    const auto& policy = item.size_policy;
    const auto type = horizontal ? policy.horizontalPolicy() : policy.verticalPolicy();
    Axis axis;
    axis.minimum = Limit(horizontal ? item.minimum_size.width : item.minimum_size.height);
    axis.maximum = std::max(axis.minimum, Limit(horizontal ? item.maximum_size.width : item.maximum_size.height));
    const int preferred = horizontal ? item.preferred_size.width : item.preferred_size.height;
    axis.preferred = std::max(axis.minimum, std::min(axis.maximum, preferred));
    if (type == KSizePolicyType::Fixed || type == KSizePolicyType::Minimum) axis.minimum = axis.preferred;
    if (type == KSizePolicyType::Fixed) axis.maximum = axis.preferred;
    axis.weight = item.stretch > 0 ? item.stretch :
        (horizontal ? policy.horizontalStretch() : policy.verticalStretch());
    return axis;
}

void Place(Fl_Widget* child, int x, int y, int w, int h) {
    if (child->x() != x || child->y() != y || child->w() != w || child->h() != h)
        child->resize(x, y, w, h);
}

int FitGap(int length, int count, int gap) {
    return count > 1 ? std::min(gap, length / (count - 1)) : 0;
}

// Reserve minima, then share the remaining pixels by weight. Keep division
// remainders in the next share, and redistribute any space released by caps.
void Distribute(std::vector<Axis>& axes, int length, int gap) {
    const int count = static_cast<int>(axes.size());
    if (count == 0) return;
    gap = FitGap(length, count, gap);
    int remaining = length - gap * (count - 1);
    long long minimum = 0;
    for (const auto& axis : axes) minimum += axis.minimum;
    const bool compressed = minimum > remaining;
    for (auto& axis : axes) {
        axis.size = compressed && minimum > 0
            ? static_cast<int>(1LL * remaining * axis.minimum / minimum) : axis.minimum;
        remaining -= axis.size;
        minimum -= axis.minimum;
    }

    while (remaining > 0) {
        long long weights = 0;
        int available = 0;
        for (const auto& axis : axes) {
            if (axis.size < axis.maximum) {
                weights += axis.weight;
                ++available;
            }
        }
        if (!available) break;
        const bool equal = weights == 0;
        if (equal) weights = available;
        int budget = remaining;
        for (auto& axis : axes) {
            if (axis.size == axis.maximum) continue;
            const int weight = equal ? 1 : axis.weight;
            if (!weight) continue;
            const int share = static_cast<int>(1LL * budget * weight / weights);
            const int added = std::min(share, axis.maximum - axis.size);
            axis.size += added;
            remaining -= added;
            budget -= share;
            weights -= weight;
        }
    }
    int offset = 0;
    for (auto& axis : axes) {
        axis.position = offset;
        offset += axis.size + gap;
    }
}
}

KLayoutGroup::Item::Item(Fl_Widget* child) : KLayoutItem(child) {}

KLayoutGroup::KLayoutGroup(int x, int y, int w, int h, const char* label, int padding, int spacing)
    : Fl_Group(x, y, w, h, label), spacing_(spacing), margins_(padding, padding, padding, padding) {
    box(FL_FLAT_BOX);
    clip_children(1);
}

// FLTK also calls these hooks for begin/end construction and reparenting.
int KLayoutGroup::on_insert(Fl_Widget* widget, int index) {
    items_.emplace(items_.begin() + index, widget);
    dirty_ = true;
    return index;
}

int KLayoutGroup::on_move(int from, int to) {
    auto item = items_[from];
    items_.erase(items_.begin() + from);
    // FLTK passes the insertion slot before removing the old child.
    items_.insert(items_.begin() + (to > from ? to - 1 : to), item);
    dirty_ = true;
    return to;
}

void KLayoutGroup::on_remove(int index) {
    items_.erase(items_.begin() + index);
    dirty_ = true;
}

KLayoutGroup::Item* KLayoutGroup::ensureItem(Fl_Widget* widget) {
    if (!widget || widget->contains(this)) return nullptr;
    if (widget->parent() != this) add(widget);
    if (!items_.empty() && items_.back().widget == widget) return &items_.back();
    const int index = find(widget);
    return index < children() ? &items_[index] : nullptr;
}

void KLayoutGroup::addWidget(Fl_Widget* widget, int stretch) {
    if (auto* item = ensureItem(widget)) {
        item->stretch = std::max(0, stretch);
        stretchChanged();
        relayout();
    }
}

void KLayoutGroup::setContentsMargins(int left, int top, int right, int bottom) {
    margins_ = KMargins(Limit(left), Limit(top), Limit(right), Limit(bottom));
    relayout();
}

void KLayoutGroup::setSizePolicy(Fl_Widget* widget, const KSizePolicy& policy) {
    if (auto* item = ensureItem(widget)) {
        item->size_policy = policy;
        relayout();
    }
}

void KLayoutGroup::setSizeHints(Fl_Widget* widget, const KSize& minimum, const KSize& preferred, const KSize& maximum) {
    if (auto* item = ensureItem(widget)) {
        item->minimum_size = minimum;
        item->preferred_size = preferred;
        item->maximum_size = maximum;
        item->has_minimum_size = item->has_preferred_size = item->has_maximum_size = true;
        relayout();
    }
}

void KLayoutGroup::changeSpacing(int spacing) {
    spacing_ = Limit(spacing);
    relayout();
}

void KLayoutGroup::changeStretch(Fl_Widget* widget, int stretch) {
    if (!widget || widget->parent() != this) return;
    items_[find(widget)].stretch = std::max(0, stretch);
    stretchChanged();
    relayout();
}

void KLayoutGroup::invalidate() {
    dirty_ = true;
    redraw();
}

void KLayoutGroup::relayout() {
    invalidate();
    activate();
}

bool KLayoutGroup::activate() {
    if (arranging_) return false;
    if (!dirty_) {
        // FLTK permits direct hide/show and manual child resize without a
        // notification to the layout. Check these before reusing geometry.
        for (const auto& item : items_) {
            const auto* child = item.widget;
            if (item.visible != !!child->visible() || child->x() != item.x || child->y() != item.y ||
                child->w() != item.width || child->h() != item.height) {
                dirty_ = true;
                break;
            }
        }
    }
    if (!dirty_) return false;
    arranging_ = true;
    dirty_ = false;
    const int width = std::max(0, w()), height = std::max(0, h());
    arrange(x() + std::min(width, margins_.left), y() + std::min(height, margins_.top),
        std::max(0, width - margins_.left - margins_.right),
        std::max(0, height - margins_.top - margins_.bottom));
    for (auto& item : items_) {
        const auto* child = item.widget;
        item.visible = !!child->visible();
        item.x = child->x();
        item.y = child->y();
        item.width = child->w();
        item.height = child->h();
    }
    arranging_ = false;
    return true;
}

void KLayoutGroup::layoutChildren() { activate(); }

KSize KLayoutGroup::withMargins(Hint hint) const {
    const KSize size = measure(hint);
    return KSize(Limit(size.width + margins_.left + margins_.right),
        Limit(size.height + margins_.top + margins_.bottom));
}

KSize KLayoutGroup::minimumSizeHint() const { return withMargins(Hint::Minimum); }
KSize KLayoutGroup::preferredSizeHint() const { return withMargins(Hint::Preferred); }
KSize KLayoutGroup::maximumSizeHint() const { return withMargins(Hint::Maximum); }
KSize KLayoutGroup::sizeHint() const { return preferredSizeHint(); }

void KLayoutGroup::drawFrame() {
    DrawBorder(x(), y(), w(), h(), KThemeManager::instance().theme().border);
}

void KLayoutGroup::draw() {
    const bool changed = activate();
    if (HasOnlyChildDamage(this)) {
        if (!changed) {
            draw_children();
            return;
        }
        // A newly shown child can change every sibling's bounds.
        damage(FL_DAMAGE_ALL);
    }
    fl_color(KThemeManager::instance().theme().panelBg);
    fl_rectf(x(), y(), w(), h());
    drawFrame();
    draw_children();
}

void KLayoutGroup::resize(int x, int y, int w, int h) {
    // Managed children must only see the final geometry, never Fl_Group's
    // intermediate proportional resize (especially expensive for nested groups).
    if (x != this->x() || y != this->y() || w != this->w() || h != this->h()) {
        Fl_Widget::resize(x, y, w, h);
        dirty_ = true;
    }
    activate();
}

KStack::KStack(int x, int y, int w, int h, const char* label)
    : KLayoutGroup(x, y, w, h, label, 1, 0) {}

void KStack::setActiveIndex(int index) {
    active_index_ = std::max(0, std::min(index, children() - 1));
    relayout();
}

int KStack::activeIndex() const { return std::min(active_index_, children() - 1); }

KSize KStack::measure(Hint hint) const {
    KSize result;
    for (const auto& item : items_) {
        const Axis horizontal = Constraint(item, true), vertical = Constraint(item, false);
        result.width = std::max(result.width, HintValue(horizontal, hint));
        result.height = std::max(result.height, HintValue(vertical, hint));
    }
    return result;
}

void KStack::arrange(int x, int y, int w, int h) {
    active_index_ = std::max(0, activeIndex());
    for (int i = 0; i < children(); ++i) {
        auto& item = items_[i];
        if (i != active_index_) {
            if (item.widget->visible()) item.widget->hide();
            continue;
        }
        Place(item.widget, x, y, std::min(w, Constraint(item, true).maximum),
            std::min(h, Constraint(item, false).maximum));
        if (!item.widget->visible()) item.widget->show();
    }
}

KBoxLayout::KBoxLayout(int x, int y, int w, int h, const char* label, bool horizontal)
    : KLayoutGroup(x, y, w, h, label, 8, 8), horizontal_(horizontal) {}

KHBox::KHBox(int x, int y, int w, int h, const char* label) : KBoxLayout(x, y, w, h, label, true) {}
KVBox::KVBox(int x, int y, int w, int h, const char* label) : KBoxLayout(x, y, w, h, label, false) {}

void KBoxLayout::setSpacing(int spacing) { changeSpacing(spacing); }
void KBoxLayout::setGap(int gap) { setSpacing(gap); }
void KBoxLayout::setPadding(int padding) { setContentsMargins(padding, padding, padding, padding); }

void KBoxLayout::setStretch(int index, int stretch) {
    for (const auto& item : items_) {
        if (item.widget->visible() && index-- == 0) {
            changeStretch(item.widget, stretch);
            return;
        }
    }
}

void KBoxLayout::setStretch(Fl_Widget* widget, int stretch) { changeStretch(widget, stretch); }

KSize KBoxLayout::measure(Hint hint) const {
    int main = 0, cross = 0, count = 0;
    for (const auto& item : items_) {
        if (!item.widget->visible()) continue;
        main = Limit(main + (count++ ? spacing_ : 0) + HintValue(Constraint(item, horizontal_), hint));
        cross = std::max(cross, HintValue(Constraint(item, !horizontal_), hint));
    }
    return horizontal_ ? KSize(main, cross) : KSize(cross, main);
}

void KBoxLayout::arrange(int x, int y, int w, int h) {
    std::vector<Axis> axes;
    axes.reserve(items_.size());
    for (const auto& item : items_) {
        if (item.widget->visible()) axes.push_back(Constraint(item, horizontal_));
    }
    Distribute(axes, horizontal_ ? w : h, spacing_);
    size_t index = 0;
    for (const auto& item : items_) {
        if (!item.widget->visible()) continue;
        const auto& axis = axes[index++];
        const int cap = Constraint(item, !horizontal_).maximum;
        if (horizontal_) Place(item.widget, x + axis.position, y, axis.size, std::min(h, cap));
        else Place(item.widget, x, y + axis.position, std::min(w, cap), axis.size);
    }
}

KGridLayout::KGridLayout(int x, int y, int w, int h, const char* label) : Fl_Group(x, y, w, h, label), rows_(1), columns_(1), spacing_(8), margins_(8, 8, 8, 8), dirty_(true) {
    // Grid metadata is simple and deterministic so child ordering matches FLTK child order.
    box(FL_FLAT_BOX); resizable(this);
}

void KGridLayout::setGrid(int rows, int columns) { rows_ = std::max(1, rows); columns_ = std::max(1, columns); layoutChildren(); redraw(); }
void KGridLayout::setSpacing(int spacing) { spacing_ = std::max(0, spacing); dirty_ = true; layoutChildren(); redraw(); }
void KGridLayout::setGap(int gap) { setSpacing(gap); }
void KGridLayout::setContentsMargins(int left, int top, int right, int bottom) { margins_ = KMargins(std::max(0, left), std::max(0, top), std::max(0, right), std::max(0, bottom)); dirty_ = true; layoutChildren(); redraw(); }
void KGridLayout::setPadding(int padding) { const int safe = std::max(0, padding); setContentsMargins(safe, safe, safe, safe); }

void KGridLayout::layoutChildren() {
    // Children beyond rows*columns are left at their current geometry but hidden to avoid overlap.
    const int content_w = w() - margins_.left - margins_.right - spacing_ * (columns_ - 1);
    const int content_h = h() - margins_.top - margins_.bottom - spacing_ * (rows_ - 1);
    const int cell_w = std::max(1, content_w / columns_);
    const int cell_h = std::max(1, content_h / rows_);
    for (int i = 0; i < children(); ++i) {
        if (i >= rows_ * columns_) { child(i)->hide(); continue; }
        const int row = i / columns_, col = i % columns_; child(i)->show();
        child(i)->resize(x() + margins_.left + col * (cell_w + spacing_), y() + margins_.top + row * (cell_h + spacing_), cell_w, cell_h);
    }
}

void KGridLayout::draw() {
    if (HasOnlyChildDamage(this)) {
        // Grid geometry is unchanged during child-only updates; avoid clearing
        // the layout surface underneath focused inputs or tables.
        draw_children();
        return;
    }
    const KTheme& t = KThemeManager::instance().theme();
    layoutChildren();
    fl_color(t.panelBg);
    fl_rectf(x(), y(), w(), h());
    DrawBorder(x(), y(), w(), h(), t.border);
    draw_children();
}
void KGridLayout::resize(int x, int y, int w, int h) { Fl_Group::resize(x, y, w, h); layoutChildren(); }

KSplitterPane::KSplitterPane(int x, int y, int w, int h, const char* label)
    : Fl_Group(x, y, w, h, label), orientation_(KSplitterPaneOrientation::Horizontal), ratio_(0.5), dragging_(false) {
    // Splitter arranges only the first two children; extra children retain caller geometry.
    box(FL_FLAT_BOX); resizable(this);
}

void KSplitterPane::setOrientation(KSplitterPaneOrientation orientation) { orientation_ = orientation; layoutChildren(); redraw(); }
void KSplitterPane::setRatio(double ratio) { ratio_ = ClampRatio(ratio); layoutChildren(); redraw(); }
double KSplitterPane::ratio() const { return ratio_; }

void KSplitterPane::layoutChildren() {
    if (children() < 2) return; const int divider = 6;
    if (orientation_ == KSplitterPaneOrientation::Horizontal) {
        const int first_w = static_cast<int>((w() - divider) * ratio_); child(0)->resize(x(), y(), first_w, h()); child(1)->resize(x() + first_w + divider, y(), w() - first_w - divider, h());
    } else {
        const int first_h = static_cast<int>((h() - divider) * ratio_); child(0)->resize(x(), y(), w(), first_h); child(1)->resize(x(), y() + first_h + divider, w(), h() - first_h - divider);
    }
}

void KSplitterPane::draw() {
    if (HasOnlyChildDamage(this) && !dragging_) {
        // While not dragging, child-only updates belong entirely to pane
        // contents; do not repaint the split surface or divider.
        draw_children();
        return;
    }
    const KTheme& t = KThemeManager::instance().theme();
    layoutChildren();
    fl_color(t.panelBg);
    fl_rectf(x(), y(), w(), h());
    draw_children();
    if (children() >= 2) {
        fl_color(dragging_ ? t.primary : t.border);
        if (orientation_ == KSplitterPaneOrientation::Horizontal) {
            const int dx = child(0)->x() + child(0)->w();
            fl_rectf(dx, y(), 6, h());
        }
        else {
            const int dy = child(0)->y() + child(0)->h();
            fl_rectf(x(), dy, w(), 6);
        }
    }
}

int KSplitterPane::handle(int event) {
    if (children() < 2) return Fl_Group::handle(event); const int divider = 6; const int dx = child(0)->x() + child(0)->w(); const int dy = child(0)->y() + child(0)->h();
    const bool hit = orientation_ == KSplitterPaneOrientation::Horizontal ? (Fl::event_x() >= dx && Fl::event_x() <= dx + divider) : (Fl::event_y() >= dy && Fl::event_y() <= dy + divider);
    if (event == FL_PUSH && hit) { dragging_ = true; return 1; }
    if (event == FL_RELEASE && dragging_) { dragging_ = false; redraw(); return 1; }
    if (event == FL_DRAG && dragging_) { setRatio(orientation_ == KSplitterPaneOrientation::Horizontal ? static_cast<double>(Fl::event_x() - x()) / std::max(1, w()) : static_cast<double>(Fl::event_y() - y()) / std::max(1, h())); return 1; }
    return Fl_Group::handle(event);
}

void KSplitterPane::resize(int x, int y, int w, int h) { Fl_Group::resize(x, y, w, h); layoutChildren(); }

KAccordion::KAccordion(int x, int y, int w, int h, const char* label)
    : Fl_Group(x, y, w, h, label), sections_(), active_index_(-1), header_height_(30) {
    // Accordion owns text sections only and is not a child container.
    box(FL_FLAT_BOX); end();
}

void KAccordion::setSections(const std::vector<KAccordionSection>& sections) { sections_ = sections; active_index_ = sections_.empty() ? -1 : std::max(0, std::min(active_index_, static_cast<int>(sections_.size()) - 1)); redraw(); }
void KAccordion::toggleSection(int index) { if (index >= 0 && index < static_cast<int>(sections_.size()) && sections_[index].enabled) { sections_[index].expanded = !sections_[index].expanded; active_index_ = index; redraw(); } }
void KAccordion::setActiveIndex(int index) { active_index_ = (index >= 0 && index < static_cast<int>(sections_.size())) ? index : -1; redraw(); }
int KAccordion::activeIndex() const { return active_index_; }

void KAccordion::draw() {
    const KTheme& t = KThemeManager::instance().theme(); int cy = y(); fl_push_clip(x(), y(), w(), h()); fl_color(t.panelBg); fl_rectf(x(), y(), w(), h()); DrawBorder(x(), y(), w(), h(), t.border);
    for (int i = 0; i < static_cast<int>(sections_.size()) && cy < y() + h(); ++i) {
        const auto& s = sections_[i]; fl_color(i == active_index_ ? t.selection : t.controlBg); fl_rectf(x() + 1, cy + 1, w() - 2, header_height_ - 1);
        DrawText(s.expanded ? "-" : "+", x() + 10, cy, 16, header_height_, t.primary, FL_ALIGN_CENTER); DrawText(s.title, x() + 32, cy, w() - 42, header_height_, s.enabled ? t.text : t.mutedText, FL_ALIGN_LEFT, kTitleFont); cy += header_height_;
        if (s.expanded) { DrawText(s.content, x() + 14, cy + 4, w() - 28, 48, t.mutedText, FL_ALIGN_LEFT | FL_ALIGN_TOP); cy += 56; }
    }
    fl_pop_clip();
}

int KAccordion::handle(int event) {
    if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) { int cy = y(); for (int i = 0; i < static_cast<int>(sections_.size()); ++i) { if (Fl::event_y() >= cy && Fl::event_y() < cy + header_height_) { toggleSection(i); do_callback(); return 1; } cy += header_height_ + (sections_[i].expanded ? 56 : 0); } }
    return Fl_Group::handle(event);
}

KExpander::KExpander(int x, int y, int w, int h, const char* label)
    : Fl_Group(x, y, w, h, label), text_(label ? label : ""), expanded_(true), header_height_(28) {
    // Expander is a real container; child visibility follows expanded_.
    box(FL_FLAT_BOX); resizable(this);
}

void KExpander::setText(const char* text) { text_ = text ? text : ""; redraw(); }
void KExpander::setExpanded(bool expanded) { expanded_ = expanded; layoutChildren(); redraw(); }
bool KExpander::expanded() const { return expanded_; }

void KExpander::layoutChildren() {
    for (int i = 0; i < children(); ++i) { expanded_ ? child(i)->show() : child(i)->hide(); if (expanded_) child(i)->resize(x() + 8, y() + header_height_ + 6, std::max(1, w() - 16), std::max(1, h() - header_height_ - 14)); }
}

void KExpander::draw() {
    if (HasOnlyChildDamage(this)) {
        // The header did not change; repaint only expanded children.
        if (expanded_) {
            draw_children();
        }
        return;
    }
    const KTheme& t = KThemeManager::instance().theme();
    layoutChildren();
    fl_color(t.panelBg);
    fl_rectf(x(), y(), w(), h());
    DrawBorder(x(), y(), w(), h(), t.border);
    fl_color(t.controlBg);
    fl_rectf(x() + 1, y() + 1, w() - 2, header_height_);
    DrawText(expanded_ ? "-" : "+", x() + 8, y(), 18, header_height_, t.primary, FL_ALIGN_CENTER);
    DrawText(text_, x() + 30, y(), w() - 38, header_height_, t.text, FL_ALIGN_LEFT, kTitleFont);
    if (expanded_) {
        draw_children();
    }
}

int KExpander::handle(int event) { if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE && Fl::event_y() >= y() && Fl::event_y() < y() + header_height_) { setExpanded(!expanded_); do_callback(); return 1; } return Fl_Group::handle(event); }

KGroupBox::KGroupBox(int x, int y, int w, int h, const char* label) : Fl_Group(x, y, w, h, label), title_(label ? label : "") {
    // GroupBox is a normal child container with a title row.
    box(FL_FLAT_BOX); resizable(this);
}

void KGroupBox::setTitle(const char* title) { title_ = title ? title : ""; label(title_.c_str()); redraw(); }
const std::string& KGroupBox::title() const { return title_; }

void KGroupBox::draw() {
    if (HasOnlyChildDamage(this)) {
        // Keep titled frame pixels stable during child-only redraws.
        draw_children();
        return;
    }
    const KTheme& t = KThemeManager::instance().theme();
    fl_color(t.panelBg);
    fl_rectf(x(), y(), w(), h());
    DrawBorder(x(), y(), w(), h(), t.border);
    fl_color(t.controlBg);
    fl_rectf(x() + 1, y() + 1, w() - 2, 26);
    DrawText(title_, x() + 10, y() + 1, w() - 20, 26, t.text, FL_ALIGN_LEFT, kTitleFont);
    draw_children();
}

KScrollablePanel::KScrollablePanel(int x, int y, int w, int h, const char* label)
    : Fl_Scroll(x, y, w, h, label), padding_(8), background_color_(FL_BACKGROUND_COLOR) {
    // Scroll panel uses FLTK scrolling while painting its background from KThemeManager.
    box(FL_FLAT_BOX); resizable(this);
}

void KScrollablePanel::setContentPadding(int padding) { padding_ = std::max(0, padding); redraw(); }
void KScrollablePanel::setBackgroundColor(Fl_Color color) { background_color_ = color; redraw(); }

void KScrollablePanel::draw() {
    if (HasOnlyChildDamage(this)) {
        // Scroll children repaint themselves; avoid filling the viewport over
        // partially redrawn editors or table cells.
        draw_children();
        return;
    }
    const KTheme& t = KThemeManager::instance().theme();
    (void)padding_;
    fl_color(background_color_ == FL_BACKGROUND_COLOR ? t.panelBg : background_color_);
    fl_rectf(x(), y(), w(), h());
    DrawBorder(x(), y(), w(), h(), t.border);
    Fl_Scroll::draw();
}
