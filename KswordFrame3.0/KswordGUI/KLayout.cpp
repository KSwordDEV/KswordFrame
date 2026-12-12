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
    dirty_ = constraints_dirty_ = true;
    return index;
}

int KLayoutGroup::on_move(int from, int to) {
    auto item = items_[from];
    items_.erase(items_.begin() + from);
    // FLTK passes the insertion slot before removing the old child.
    items_.insert(items_.begin() + (to > from ? to - 1 : to), item);
    dirty_ = constraints_dirty_ = true;
    return to;
}

void KLayoutGroup::on_remove(int index) {
    items_.erase(items_.begin() + index);
    dirty_ = constraints_dirty_ = true;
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
    dirty_ = constraints_dirty_ = true;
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

KGridLayout::KGridLayout(int x, int y, int w, int h, const char* label)
    : KLayoutGroup(x, y, w, h, label, 8, 8) {}

void KGridLayout::setGrid(int rows, int columns) {
    rows_ = std::max(1, Limit(rows));
    columns_ = std::max(1, Limit(columns));
    relayout();
}

void KGridLayout::setSpacing(int spacing) { changeSpacing(spacing); }
void KGridLayout::setGap(int gap) { setSpacing(gap); }
void KGridLayout::setPadding(int padding) { setContentsMargins(padding, padding, padding, padding); }

void KGridLayout::addWidget(Fl_Widget* widget, int stretch) {
    if (auto* item = ensureItem(widget)) {
        item->has_grid_position = false;
        item->row_span = item->column_span = 1;
        item->stretch = std::max(0, stretch);
        relayout();
    }
}

void KGridLayout::addWidget(Fl_Widget* widget, int row, int column, int row_span, int column_span, int stretch) {
    if (row < 0 || column < 0 || row >= kKLayoutMaximumSize || column >= kKLayoutMaximumSize) return;
    if (auto* item = ensureItem(widget)) {
        item->row = row;
        item->column = column;
        item->row_span = std::max(1, std::min(row_span, kKLayoutMaximumSize - row));
        item->column_span = std::max(1, std::min(column_span, kKLayoutMaximumSize - column));
        item->has_grid_position = true;
        item->stretch = std::max(0, stretch);
        setGrid(std::max(rows_, row + item->row_span), std::max(columns_, column + item->column_span));
    }
}

void KGridLayout::setStretch(int index, int stretch) { changeStretch(child(index), stretch); }
void KGridLayout::setStretch(Fl_Widget* widget, int stretch) { changeStretch(widget, stretch); }

void KGridLayout::setTrack(std::vector<int>& values, int index, int value) {
    if (index < 0 || index >= kKLayoutMaximumSize) return;
    if (index >= static_cast<int>(values.size())) values.resize(index + 1, -1);
    values[index] = std::max(0, value);
    relayout();
}

void KGridLayout::setRowStretch(int row, int stretch) { setTrack(row_stretches_, row, stretch); }
void KGridLayout::setColumnStretch(int column, int stretch) { setTrack(column_stretches_, column, stretch); }
void KGridLayout::setRowMinimumHeight(int row, int height) { setTrack(row_minimum_heights_, row, height); }
void KGridLayout::setColumnMinimumWidth(int column, int width) { setTrack(column_minimum_widths_, column, width); }

struct KGridLayout::Grid {
    struct Cell { int row = -1, column = -1; };
    std::vector<Cell> cells;
    std::vector<char> participating;
    std::vector<Axis> rows, columns;
};

KGridLayout::~KGridLayout() = default;

namespace {
void InitTracks(std::vector<Axis>& tracks, int count, const std::vector<int>& minima) {
    tracks.resize(count);
    for (int i = 0; i < count; ++i) {
        Axis& track = tracks[i];
        track.weight = 0;
        track.maximum = 0;
        if (i < static_cast<int>(minima.size())) track.minimum = Limit(minima[i]);
        track.preferred = track.minimum;
    }
}

// Only add the deficit of a spanning item, accounting for internal gutters
// and for minima already established by single-cell items.
void GrowSpan(std::vector<Axis>& tracks, int start, int span, int gap, int Axis::*field, int target) {
    long long deficit = target - 1LL * gap * (span - 1);
    for (int i = 0; i < span; ++i) deficit -= tracks[start + i].*field;
    for (int i = 0; i < span && deficit > 0; ++i) {
        const int share = static_cast<int>(deficit / (span - i));
        tracks[start + i].*field += share;
        deficit -= share;
    }
}

void IncludeSpan(std::vector<Axis>& tracks, int start, int span, int gap, const Axis& child) {
    GrowSpan(tracks, start, span, gap, &Axis::minimum, child.minimum);
    GrowSpan(tracks, start, span, gap, &Axis::preferred, child.preferred);
    GrowSpan(tracks, start, span, gap, &Axis::maximum, child.maximum);
    for (int i = 0; i < span; ++i) {
        Axis& track = tracks[start + i];
        track.weight = std::max(track.weight, child.weight);
        track.preferred = std::max(track.preferred, track.minimum);
    }
}

void FinishTracks(std::vector<Axis>& tracks, const std::vector<int>& stretches) {
    for (size_t i = 0; i < tracks.size(); ++i) {
        auto& track = tracks[i];
        if (i < stretches.size() && stretches[i] >= 0) track.weight = stretches[i];
        if (track.maximum == 0) {
            track.maximum = kKLayoutMaximumSize;
            if (i >= stretches.size() || stretches[i] < 0) track.weight = 1;
        }
        track.maximum = std::max(track.maximum, track.preferred);
    }
}

int TrackHint(const std::vector<Axis>& tracks, int gap, KLayoutGroup::Hint hint) {
    long long result = 1LL * gap * (static_cast<int>(tracks.size()) - 1);
    for (const auto& track : tracks) result += HintValue(track, hint);
    return Limit(result);
}

int SpanSize(const std::vector<Axis>& tracks, int start, int span) {
    const Axis& last = tracks[start + span - 1];
    return last.position + last.size - tracks[start].position;
}
}

KGridLayout::Grid& KGridLayout::gridConstraints() const {
    // A resize changes available pixels, but not occupied cells, spans or
    // weights. A caller can still hide a child without calling invalidate().
    if (!constraints_dirty_) {
        for (size_t i = 0; i < items_.size(); ++i) {
            const bool present = items_[i].widget->visible() || items_[i].hidden_by_layout;
            if (!!grid_->participating[i] != present) {
                constraints_dirty_ = true;
                break;
            }
        }
        if (!constraints_dirty_) return *grid_;
    }
    grid_.reset(new Grid);
    auto& grid = *grid_;
    for (const auto& item : items_)
        grid.participating.push_back(item.widget->visible() || item.hidden_by_layout);
    grid.cells.resize(items_.size());
    InitTracks(grid.rows, rows_, row_minimum_heights_);
    InitTracks(grid.columns, columns_, column_minimum_widths_);

    // Store occupied row intervals rather than a rows * columns bitmap.
    using Interval = std::pair<long long, long long>;
    std::vector<Interval> occupied;
    for (size_t i = 0; i < items_.size(); ++i) {
        const auto& item = items_[i];
        if (!item.has_grid_position || item.row + item.row_span > rows_ ||
            item.column + item.column_span > columns_) continue;
        grid.cells[i] = { item.row, item.column };
        for (int r = item.row; r < item.row + item.row_span; ++r) {
            const long long start = 1LL * r * columns_ + item.column;
            occupied.emplace_back(start, start + item.column_span);
        }
    }
    std::sort(occupied.begin(), occupied.end());
    long long next = 0;
    size_t interval = 0;
    for (size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].has_grid_position) continue;
        while (interval < occupied.size() && occupied[interval].first <= next) {
            next = std::max(next, occupied[interval++].second);
        }
        if (next >= 1LL * rows_ * columns_) break;
        grid.cells[i] = { static_cast<int>(next / columns_), static_cast<int>(next % columns_) };
        ++next;
    }
    for (int pass = 0; pass < 2; ++pass) {
        for (size_t i = 0; i < items_.size(); ++i) {
            const auto& item = items_[i];
            const auto& cell = grid.cells[i];
            if (cell.row < 0 || !grid.participating[i]) continue;
            if ((item.row_span > 1) == pass)
                IncludeSpan(grid.rows, cell.row, item.row_span, spacing_, Constraint(item, false));
            if ((item.column_span > 1) == pass)
                IncludeSpan(grid.columns, cell.column, item.column_span, spacing_, Constraint(item, true));
        }
    }
    FinishTracks(grid.rows, row_stretches_);
    FinishTracks(grid.columns, column_stretches_);
    constraints_dirty_ = false;
    return grid;
}

KSize KGridLayout::measure(Hint hint) const {
    const Grid& grid = gridConstraints();
    return KSize(TrackHint(grid.columns, spacing_, hint), TrackHint(grid.rows, spacing_, hint));
}

void KGridLayout::arrange(int x, int y, int w, int h) {
    Grid& grid = gridConstraints();
    Distribute(grid.columns, w, spacing_);
    Distribute(grid.rows, h, spacing_);
    for (size_t i = 0; i < items_.size(); ++i) {
        auto& item = items_[i];
        const auto& cell = grid.cells[i];
        if (cell.row < 0) {
            if (item.widget->visible()) {
                item.hidden_by_layout = true;
                item.widget->hide();
            }
            continue;
        }
        if (!item.widget->visible() && !item.hidden_by_layout) continue;
        const int width = SpanSize(grid.columns, cell.column, item.column_span);
        const int height = SpanSize(grid.rows, cell.row, item.row_span);
        Place(item.widget, x + grid.columns[cell.column].position, y + grid.rows[cell.row].position,
            std::min(width, Constraint(item, true).maximum), std::min(height, Constraint(item, false).maximum));
        if (item.hidden_by_layout) {
            item.hidden_by_layout = false;
            item.widget->show();
        }
    }
}

KSplitterPane::KSplitterPane(int x, int y, int w, int h, const char* label)
    : KLayoutGroup(x, y, w, h, label, 0, 6) {}

void KSplitterPane::setOrientation(KSplitterPaneOrientation orientation) {
    orientation_ = orientation;
    dragging_ = false;
    relayout();
}

void KSplitterPane::setRatio(double ratio) {
    ratio_ = ClampRatio(ratio);
    relayout();
}

double KSplitterPane::ratio() const { return ratio_; }
void KSplitterPane::setSpacing(int spacing) { changeSpacing(spacing); }
void KSplitterPane::setStretch(int index, int stretch) {
    if (index >= 0 && index < 2) changeStretch(child(index), stretch);
}
void KSplitterPane::setStretch(Fl_Widget* widget, int stretch) { setStretch(find(widget), stretch); }

void KSplitterPane::stretchChanged() {
    if (children() < 2 || (!items_[0].stretch && !items_[1].stretch)) return;
    const double first = std::max(1, items_[0].stretch);
    ratio_ = ClampRatio(first / (first + std::max(1, items_[1].stretch)));
}

KSize KSplitterPane::measure(Hint hint) const {
    const bool horizontal = orientation_ == KSplitterPaneOrientation::Horizontal;
    int main = 0, cross = 0, count = 0;
    for (int i = 0; i < std::min(2, children()); ++i) {
        if (!child(i)->visible()) continue;
        main = Limit(main + (count++ ? spacing_ : 0) + HintValue(Constraint(items_[i], horizontal), hint));
        cross = std::max(cross, HintValue(Constraint(items_[i], !horizontal), hint));
    }
    return horizontal ? KSize(main, cross) : KSize(cross, main);
}

void KSplitterPane::arrange(int x, int y, int w, int h) {
    divider_w_ = divider_h_ = 0;
    if (children() < 2 || !child(0)->visible() || !child(1)->visible()) {
        dragging_ = false;
        for (int i = 0; i < std::min(2, children()); ++i) {
            if (child(i)->visible()) Place(child(i), x, y, std::min(w, Constraint(items_[i], true).maximum),
                std::min(h, Constraint(items_[i], false).maximum));
        }
        return;
    }
    const bool horizontal = orientation_ == KSplitterPaneOrientation::Horizontal;
    const int length = horizontal ? w : h;
    const int divider = std::min(length, spacing_);
    const int available = length - divider;
    const Axis a = Constraint(items_[0], horizontal), b = Constraint(items_[1], horizontal);
    int first = static_cast<int>(available * ratio_ + 0.5);
    if (available < a.minimum + b.minimum) {
        first = static_cast<int>(1LL * available * a.minimum / (a.minimum + b.minimum));
    } else {
        first = std::min(a.maximum, std::max(first, available - b.maximum));
        first = std::max(a.minimum, std::min(first, available - b.minimum));
    }
    const int second = std::min(b.maximum, available - first);
    const int cross_a = Constraint(items_[0], !horizontal).maximum;
    const int cross_b = Constraint(items_[1], !horizontal).maximum;
    divider_x_ = x + (horizontal ? first : 0);
    divider_y_ = y + (horizontal ? 0 : first);
    divider_w_ = horizontal ? divider : w;
    divider_h_ = horizontal ? h : divider;
    if (horizontal) {
        Place(child(0), x, y, first, std::min(h, cross_a));
        Place(child(1), divider_x_ + divider, y, second, std::min(h, cross_b));
    } else {
        Place(child(0), x, y, std::min(w, cross_a), first);
        Place(child(1), x, divider_y_ + divider, std::min(w, cross_b), second);
    }
}

void KSplitterPane::drawFrame() {
    if (divider_w_ <= 0 || divider_h_ <= 0) return;
    const auto& theme = KThemeManager::instance().theme();
    fl_color(dragging_ ? theme.primary : theme.border);
    fl_rectf(divider_x_, divider_y_, divider_w_, divider_h_);
}

int KSplitterPane::handle(int event) {
    const bool horizontal = orientation_ == KSplitterPaneOrientation::Horizontal;
    const int pointer = horizontal ? Fl::event_x() : Fl::event_y();
    if (event == FL_PUSH && Fl::event_button() == FL_LEFT_MOUSE) {
        activate();
        if (Fl::event_inside(divider_x_, divider_y_, divider_w_, divider_h_)) {
            dragging_ = true;
            drag_offset_ = pointer - (horizontal ? divider_x_ : divider_y_);
            redraw();
            return 1;
        }
    }
    if (event == FL_RELEASE && dragging_) {
        dragging_ = false;
        redraw();
        return 1;
    }
    if (event == FL_DRAG && dragging_) {
        const int start = horizontal ? x() + margins_.left : y() + margins_.top;
        const int available = horizontal ? w() - margins_.left - margins_.right - divider_w_ :
            h() - margins_.top - margins_.bottom - divider_h_;
        if (available > 0) setRatio(static_cast<double>(pointer - start - drag_offset_) / available);
        return 1;
    }
    return Fl_Group::handle(event);
}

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
