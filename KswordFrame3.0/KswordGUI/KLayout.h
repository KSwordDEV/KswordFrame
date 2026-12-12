#ifndef KSWORD_GUI_KLAYOUT_H
#define KSWORD_GUI_KLAYOUT_H

#include "KTheme.h"

#include "Fl_Group.H"
#include "Fl_Scroll.H"

#include <memory>
#include <string>
#include <vector>

// kKLayoutMaximumSize mirrors Qt's practical "unbounded" layout size value.
// It keeps maximumSizeHint() finite while still being large enough for windows.
constexpr int kKLayoutMaximumSize = 16777215;

// KSize is the small value type returned by layout size hint APIs.
struct KSize {
    // Creates a width/height pair. Negative inputs are normalized by callers.
    KSize(int width_value = 0, int height_value = 0);

    int width;
    int height;
};

// KMargins stores content insets in the same left/top/right/bottom order as Qt.
struct KMargins {
    // Creates a margin set used to reduce a layout's available content rect.
    KMargins(int left_value = 0, int top_value = 0, int right_value = 0, int bottom_value = 0);

    int left;
    int top;
    int right;
    int bottom;
};

// KSizePolicyType describes how one axis consumes the size offered by a layout.
enum class KSizePolicyType {
    Fixed,
    Minimum,
    Expanding,
    Fill
};

// KSizePolicy is the QSizePolicy-style policy object used by K layouts.
class KSizePolicy {
public:
    // Creates a per-axis policy. Stretch values are clamped to non-negative integers.
    KSizePolicy(KSizePolicyType horizontal = KSizePolicyType::Fill,
        KSizePolicyType vertical = KSizePolicyType::Fill,
        int horizontal_stretch = 0,
        int vertical_stretch = 0);

    // Factory helpers create the four common symmetric policies.
    static KSizePolicy Fixed();
    static KSizePolicy Minimum();
    static KSizePolicy Expanding(int horizontal_stretch = 1, int vertical_stretch = 1);
    static KSizePolicy Fill(int horizontal_stretch = 1, int vertical_stretch = 1);

    // Returns the horizontal policy without side effects.
    KSizePolicyType horizontalPolicy() const;
    // Returns the vertical policy without side effects.
    KSizePolicyType verticalPolicy() const;
    // Updates the horizontal policy and returns no value.
    void setHorizontalPolicy(KSizePolicyType policy);
    // Updates the vertical policy and returns no value.
    void setVerticalPolicy(KSizePolicyType policy);
    // Returns the horizontal stretch factor used by proportional layouts.
    int horizontalStretch() const;
    // Returns the vertical stretch factor used by proportional layouts.
    int verticalStretch() const;
    // Updates the horizontal stretch factor and returns no value.
    void setHorizontalStretch(int stretch);
    // Updates the vertical stretch factor and returns no value.
    void setVerticalStretch(int stretch);

private:
    KSizePolicyType horizontal_policy_;
    KSizePolicyType vertical_policy_;
    int horizontal_stretch_;
    int vertical_stretch_;
};

// KLayoutItem keeps per-child layout metadata without requiring every FLTK widget
// subclass to learn about size policies. The owning layout synchronizes this list
// with its actual FLTK child list before each layout pass.
struct KLayoutItem {
    // Creates an empty metadata record; callers normally use the widget overload.
    KLayoutItem();
    // Creates metadata for one widget using its construction geometry as a hint.
    explicit KLayoutItem(Fl_Widget* widget_value);

    Fl_Widget* widget;
    KSizePolicy size_policy;
    KSize minimum_size;
    KSize preferred_size;
    KSize maximum_size;
    int stretch;
    int row;
    int column;
    int row_span;
    int column_span;
    bool has_minimum_size;
    bool has_preferred_size;
    bool has_maximum_size;
    bool has_grid_position;
};

// Common FLTK child tracking and size constraints for managed layouts.
class KLayoutGroup : public Fl_Group {
public:
    void addWidget(Fl_Widget* widget, int stretch = 0);
    void setContentsMargins(int left, int top, int right, int bottom);
    void setSizePolicy(Fl_Widget* widget, const KSizePolicy& policy);
    void setSizeHints(Fl_Widget* widget, const KSize& minimum, const KSize& preferred, const KSize& maximum);
    void invalidate();
    // Returns true only when a layout pass was needed.
    bool activate();
    void layoutChildren();
    KSize minimumSizeHint() const;
    KSize preferredSizeHint() const;
    KSize maximumSizeHint() const;
    KSize sizeHint() const;
    void draw() override;
    void resize(int x, int y, int w, int h) override;

    enum class Hint { Minimum, Preferred, Maximum };
protected:
    KLayoutGroup(int x, int y, int w, int h, const char* label, int padding, int spacing);
    struct Item : KLayoutItem {
        explicit Item(Fl_Widget* child);
        bool visible = false;
        bool hidden_by_layout = false;
        int x = 0, y = 0, width = 0, height = 0;
    };
    virtual KSize measure(Hint hint) const = 0;
    virtual void arrange(int x, int y, int w, int h) = 0;
    virtual void drawFrame();
    virtual void stretchChanged() {}
    void changeSpacing(int spacing);
    void changeStretch(Fl_Widget* widget, int stretch);
    void relayout();
    Item* ensureItem(Fl_Widget* widget);
    int on_insert(Fl_Widget* widget, int index) override;
    int on_move(int from, int to) override;
    void on_remove(int index) override;

    int spacing_;
    KMargins margins_;
    std::vector<Item> items_;
    // Resizing the parent alone leaves track constraints reusable.
    mutable bool constraints_dirty_ = true;

private:
    KSize withMargins(Hint hint) const;
    bool dirty_ = true;
    bool arranging_ = false;
};

// KStack fills the content rectangle with one visible page at a time.
class KStack : public KLayoutGroup {
public:
    KStack(int x, int y, int w, int h, const char* label = nullptr);
    void setActiveIndex(int index);
    int activeIndex() const;
private:
    KSize measure(Hint hint) const override;
    void arrange(int x, int y, int w, int h) override;
    int active_index_ = 0;
};

// Box layouts distribute space among visible children only.
class KBoxLayout : public KLayoutGroup {
public:
    void setSpacing(int spacing);
    void setGap(int gap);
    void setPadding(int padding);
    // Index is relative to visible children.
    void setStretch(int index, int stretch);
    void setStretch(Fl_Widget* widget, int stretch);
protected:
    KBoxLayout(int x, int y, int w, int h, const char* label, bool horizontal);
    KSize measure(Hint hint) const override;
    void arrange(int x, int y, int w, int h) override;
    bool horizontal_;
};

class KVBox : public KBoxLayout {
public:
    KVBox(int x, int y, int w, int h, const char* label = nullptr);
};

class KHBox : public KBoxLayout {
public:
    KHBox(int x, int y, int w, int h, const char* label = nullptr);
};

// Explicit spans reserve their cells before automatic row-major placement.
class KGridLayout : public KLayoutGroup {
public:
    KGridLayout(int x, int y, int w, int h, const char* label = nullptr);
    ~KGridLayout() override;
    void setGrid(int rows, int columns);
    void setSpacing(int spacing);
    void setGap(int gap);
    void setPadding(int padding);
    void addWidget(Fl_Widget* widget, int stretch = 0);
    void addWidget(Fl_Widget* widget, int row, int column, int row_span = 1, int column_span = 1, int stretch = 0);
    void setStretch(int index, int stretch);
    void setStretch(Fl_Widget* widget, int stretch);
    void setRowStretch(int row, int stretch);
    void setColumnStretch(int column, int stretch);
    void setRowMinimumHeight(int row, int height);
    void setColumnMinimumWidth(int column, int width);
private:
    struct Grid;
    Grid& gridConstraints() const;
    mutable std::unique_ptr<Grid> grid_;
    void setTrack(std::vector<int>& values, int index, int value);
    KSize measure(Hint hint) const override;
    void arrange(int x, int y, int w, int h) override;
    int rows_ = 1;
    int columns_ = 1;
    std::vector<int> row_stretches_, column_stretches_;
    std::vector<int> row_minimum_heights_, column_minimum_widths_;
};

enum class KSplitterPaneOrientation { Horizontal, Vertical };

// The first two panes share a persistent ratio, clamped to 0.1 .. 0.9.
class KSplitterPane : public KLayoutGroup {
public:
    KSplitterPane(int x, int y, int w, int h, const char* label = nullptr);
    void setOrientation(KSplitterPaneOrientation orientation);
    void setRatio(double ratio);
    double ratio() const;
    void setSpacing(int spacing);
    void setStretch(int index, int stretch);
    void setStretch(Fl_Widget* widget, int stretch);
    int handle(int event) override;
private:
    void stretchChanged() override;
    KSize measure(Hint hint) const override;
    void arrange(int x, int y, int w, int h) override;
    void drawFrame() override;

    KSplitterPaneOrientation orientation_ = KSplitterPaneOrientation::Horizontal;
    double ratio_ = 0.5;
    bool dragging_ = false;
    int drag_offset_ = 0;
    int divider_x_ = 0, divider_y_ = 0, divider_w_ = 0, divider_h_ = 0;
};

// KAccordionSection stores one expandable text section.
struct KAccordionSection {
    std::string title;
    std::string content;
    bool expanded = false;
    bool enabled = true;
};

// KAccordion draws a compact list of expandable text sections.
class KAccordion : public Fl_Group {
public:
    // Creates an empty accordion and closes child capture immediately.
    KAccordion(int x, int y, int w, int h, const char* label = nullptr);
    // Copies all sections and returns no value.
    void setSections(const std::vector<KAccordionSection>& sections);
    // Toggles one section when valid and enabled; returns no value.
    void toggleSection(int index);
    // Sets active section index and returns no value.
    void setActiveIndex(int index);
    // Returns active section index, or -1 when none is active.
    int activeIndex() const;
    // Paints accordion headers and expanded content; returns no value.
    void draw() override;
    // Handles header clicks and returns FLTK event handling status.
    int handle(int event) override;
private:
    std::vector<KAccordionSection> sections_;
    int active_index_;
    int header_height_;
};

// KExpander is a titled collapsible group container.
class KExpander : public Fl_Group {
public:
    // Creates an expander with title initialized from label.
    KExpander(int x, int y, int w, int h, const char* label = nullptr);
    // Replaces title text and returns no value.
    void setText(const char* text);
    // Sets expanded state, updates child visibility, and returns no value.
    void setExpanded(bool expanded);
    // Returns true when content is visible.
    bool expanded() const;
    // Lays out child content below the header and returns no value.
    void layoutChildren();
    // Paints header, shell, and children when expanded; returns no value.
    void draw() override;
    // Handles header click toggle and returns FLTK event handling status.
    int handle(int event) override;
private:
    std::string text_;
    bool expanded_;
    int header_height_;
};

// KGroupBox is a titled themed container with square border.
class KGroupBox : public Fl_Group {
public:
    // Creates a group box with title initialized from label.
    KGroupBox(int x, int y, int w, int h, const char* label = nullptr);
    // Replaces title text and returns no value.
    void setTitle(const char* title);
    // Returns title text owned by the group box.
    const std::string& title() const;
    // Paints title, border, background, and children; returns no value.
    void draw() override;
private:
    std::string title_;
};

// KScrollablePanel is a themed scroll container with padding metadata.
class KScrollablePanel : public Fl_Scroll {
public:
    // Creates a scrollable panel; callers add content as FLTK children.
    KScrollablePanel(int x, int y, int w, int h, const char* label = nullptr);
    // Stores content padding hint and returns no value.
    void setContentPadding(int padding);
    // Sets explicit background color and returns no value.
    void setBackgroundColor(Fl_Color color);
    // Paints themed scroll surface and children; returns no value.
    void draw() override;
private:
    int padding_;
    Fl_Color background_color_;
};

KStack* KCreateStack(int x, int y, int w, int h, const char* label = nullptr);
KGridLayout* KCreateGridLayout(int x, int y, int w, int h, const char* label = nullptr);
KVBox* KCreateVBox(int x, int y, int w, int h, const char* label = nullptr);
KHBox* KCreateHBox(int x, int y, int w, int h, const char* label = nullptr);
KSplitterPane* KCreateSplitterPane(int x, int y, int w, int h, const char* label = nullptr);
KAccordion* KCreateAccordion(int x, int y, int w, int h, const char* label = nullptr);
KExpander* KCreateExpander(int x, int y, int w, int h, const char* label = nullptr);
KGroupBox* KCreateGroupBox(int x, int y, int w, int h, const char* label = nullptr);
KScrollablePanel* KCreateScrollablePanel(int x, int y, int w, int h, const char* label = nullptr);

#endif // KSWORD_GUI_KLAYOUT_H
