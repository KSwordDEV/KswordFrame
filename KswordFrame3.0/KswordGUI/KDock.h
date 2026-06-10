#ifndef KSWORD_GUI_KDOCK_H
#define KSWORD_GUI_KDOCK_H

// Keep FLTK legacy aliases quiet in projects that compile with stricter warnings.
#define FL_NO_DEPRECATED

#include "Fl_Group.H"
#include "Fl_Window.H"
#include "Fl_Widget.H"

#include <string>
#include <vector>

// KDockAreaPosition names the five stable docking targets managed by KDockManager.
enum class KDockAreaPosition {
    Left,
    Right,
    Top,
    Bottom,
    Center
};

class KDockArea;
class KDockManager;
class KDockWidget;

// KDockDropSide identifies the side selected by the drag overlay guides.
enum class KDockDropSide {
    None,
    Left,
    Right,
    Top,
    Bottom
};

// KDockDropScope separates main-window edge drops from dock-local split drops.
enum class KDockDropScope {
    None,
    MainWindow,
    DockWidget
};

// KDockDropTarget stores one computed drag target and the highlighted guide side.
struct KDockDropTarget {
    // Builds an invalid drop target; callers fill fields when a hit is found.
    KDockDropTarget();

    bool valid;
    KDockDropScope scope;
    KDockDropSide side;
    KDockArea* area;
    KDockWidget* dock;
    KDockAreaPosition position;
};

// KDockWidget is a lightweight FLTK-native dock panel with a draggable title bar.
class KDockWidget : public Fl_Group {
public:
    // Creates a dock widget and optionally adopts content into its client area.
    KDockWidget(int x, int y, int w, int h, const char* title = nullptr, Fl_Widget* content = nullptr);

    // Destroys the floating host window if one is still attached; returns no value.
    ~KDockWidget() override;

    // Draws the frame, title bar, title text, and close/float buttons.
    void draw() override;

    // Handles title-button clicks and drag-release docking through the manager.
    int handle(int event) override;

    // Replaces the content widget and reparents it under this dock; returns no value.
    void setContent(Fl_Widget* content);

    // Returns the current content widget pointer, or nullptr when empty.
    Fl_Widget* content() const;

    // Updates the stable title used by tabs and save/restore layout; returns no value.
    void setTitle(const std::string& title);

    // Returns the stable title used by tabs and save/restore layout.
    const std::string& title() const;

    // Assigns the docking manager that resolves future drag drops; returns no value.
    void setDockManager(KDockManager* manager);

    // Returns the current docking manager pointer, or nullptr when unmanaged.
    KDockManager* dockManager() const;

    // Assigns the area currently hosting this dock; returns no value.
    void setDockArea(KDockArea* area);

    // Returns the current dock area pointer, or nullptr when hidden or floating.
    KDockArea* dockArea() const;

    // Moves this dock into its own top-level Fl_Window; returns no value.
    void floatDock();

    // Hides this dock and removes it from the active area; returns no value.
    void closeDock();

    // Recomputes content geometry after a dock resize or tab activation; returns no value.
    void layoutContent();

    // Returns true when this dock is hosted by a floating Fl_Window.
    bool isFloating() const;

    // Keeps the title bar and content region aligned when FLTK resizes the dock.
    void resize(int x, int y, int w, int h) override;

private:
    // Allows KDockArea to clear the temporary floating host during redocking.
    friend class KDockArea;

    // Detaches and deletes the temporary floating host window; returns no value.
    void detachFloatingWindow();

    // Creates a floating host at the requested root position; returns no value.
    void createFloatingWindowAt(int root_x, int root_y, int width, int height);

    // Promotes a title-drag operation to a floating drag host; returns no value.
    void beginFloatingDrag(int root_x, int root_y);

    // Moves the floating host so the cursor keeps its title-bar offset.
    void moveFloatingWindowForDrag(int root_x, int root_y);

    // Returns true when a local point is inside the title bar drag region.
    bool inTitleBar(int local_x, int local_y) const;

    // Returns true when a local point is inside the close button rectangle.
    bool inCloseButton(int local_x, int local_y) const;

    // Returns true when a local point is inside the float button rectangle.
    bool inFloatButton(int local_x, int local_y) const;

private:
    std::string title_;
    Fl_Widget* content_;
    KDockManager* manager_;
    KDockArea* area_;
    Fl_Window* floating_window_;
    bool dragging_;
    bool drag_started_;
    bool layouting_content_;
    int drag_start_root_x_;
    int drag_start_root_y_;
    int drag_offset_x_;
    int drag_offset_y_;
};

// KDockArea hosts several dock widgets as a compact tab set in one manager region.
class KDockArea : public Fl_Group {
public:
    // Creates one docking area for a fixed manager position.
    KDockArea(int x, int y, int w, int h, KDockAreaPosition position, const char* label = nullptr);

    // Draws the area background, border, and tab strip before active dock content.
    void draw() override;

    // Handles tab selection clicks and delegates all other input to Fl_Group.
    int handle(int event) override;

    // Adds a dock widget to this tab set and makes it active; returns no value.
    void addDockWidget(KDockWidget* widget);

    // Removes a dock widget without deleting it; returns no value.
    void removeDockWidget(KDockWidget* widget);

    // Activates an existing dock widget by pointer; returns no value.
    void setActiveDockWidget(KDockWidget* widget);

    // Returns the active dock widget pointer, or nullptr when the area is empty.
    KDockWidget* activeDockWidget() const;

    // Returns the number of dock widgets currently tabbed in this area.
    int dockCount() const;

    // Returns the dock widget at index, or nullptr when index is out of range.
    KDockWidget* dockAt(int index) const;

    // Returns the fixed manager position represented by this area.
    KDockAreaPosition position() const;

    // Recalculates tab/content geometry and active visibility; returns no value.
    void layoutDocks();

    // Keeps the tab/content layout valid when FLTK resizes the area.
    void resize(int x, int y, int w, int h) override;

private:
    // Computes which tab contains a local point, or -1 when none matches.
    int tabIndexAt(int local_x, int local_y) const;

private:
    KDockAreaPosition position_;
    std::vector<KDockWidget*> docks_;
    int active_index_;
    bool layouting_docks_;
};

// KDockManager arranges left/right/top/bottom/center areas and resolves drag drops.
class KDockManager : public Fl_Group {
public:
    // Creates all five dock areas and lays them out inside the given rectangle.
    KDockManager(int x, int y, int w, int h, const char* label = nullptr);

    // Draws child dock areas and the optional drag/drop overlay guides.
    void draw() override;

    // Adds a dock widget to the requested area and records it for restore lookup.
    void addDockWidget(KDockAreaPosition position, KDockWidget* widget);

    // Returns the dock area for a position; the pointer is owned by the manager.
    KDockArea* area(KDockAreaPosition position) const;

    // Docks or floats a title-bar drag release using root-screen coordinates.
    void dockWidgetFromDrag(KDockWidget* widget, int root_x, int root_y);

    // Updates overlay state while a dock title bar is being dragged.
    void updateDockDrag(KDockWidget* widget, int root_x, int root_y);

    // Clears any active drag overlay and redraws the manager.
    void clearDockDrag();

    // Serializes current membership as a stable text format keyed by dock title.
    std::string saveLayout() const;

    // Restores a saveLayout() string by matching registered dock titles.
    bool restoreLayout(const std::string& layoutText);

    // Recomputes the five-region geometry and area visibility; returns no value.
    void layoutAreas();

    // Keeps all dock areas aligned with the manager after FLTK resizes it.
    void resize(int x, int y, int w, int h) override;

private:
    // Adds a dock pointer to the registry once so restoreLayout can find it later.
    void rememberDock(KDockWidget* widget);

    // Finds a registered dock by exact title match, or nullptr if absent.
    KDockWidget* findDockByTitle(const std::string& title) const;

    // Removes a dock from every managed area before moving it elsewhere.
    void removeDockFromAreas(KDockWidget* widget);

    // Maps root-screen coordinates into the nearest manager side position.
    KDockAreaPosition dropPositionForRootPoint(int root_x, int root_y) const;

    // Computes the precise overlay/drop target for one root-screen point.
    KDockDropTarget dropTargetForRootPoint(KDockWidget* widget, int root_x, int root_y) const;

    // Converts a computed target into the current fixed-region layout position.
    KDockAreaPosition positionForDropTarget(const KDockDropTarget& target) const;

    // Draws the active drop overlay guide set when a drag target is valid.
    void drawDropOverlay();

private:
    KDockArea* left_;
    KDockArea* right_;
    KDockArea* top_;
    KDockArea* bottom_;
    KDockArea* center_;
    std::vector<KDockWidget*> known_docks_;
    KDockDropTarget active_drop_target_;
    KDockWidget* dragging_widget_;
    int left_width_;
    int right_width_;
    int top_height_;
    int bottom_height_;
    bool layouting_areas_;
};

// Factory creates a dock manager with the public API's compact allocation syntax.
KDockManager* KCreateDockManager(int x, int y, int w, int h);

// Factory creates a dock widget using a title and caller-provided content widget.
KDockWidget* KCreateDockWidget(const char* title, Fl_Widget* content);

#endif // KSWORD_GUI_KDOCK_H
