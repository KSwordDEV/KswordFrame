#ifndef KSWORD_GUI_KTHEME_H
#define KSWORD_GUI_KTHEME_H

#include "KFLTK.h"

#include <vector>

// KThemeMode selects the neutral palette while preserving the runtime accent color.
enum class KThemeMode {
    Light,
    Dark
};

// KTheme stores the resolved colors consumed by all K* widgets.
struct KTheme {
    Fl_Color primary = 0;
    Fl_Color primaryLight = 0;
    Fl_Color primaryDark = 0;
    Fl_Color windowBg = 0;
    Fl_Color panelBg = 0;
    Fl_Color controlBg = 0;
    Fl_Color controlAltBg = 0;
    Fl_Color text = 0;
    Fl_Color mutedText = 0;
    Fl_Color border = 0;
    Fl_Color hover = 0;
    Fl_Color pressed = 0;
    Fl_Color selection = 0;
    Fl_Color danger = 0;
    Fl_Color warning = 0;
    Fl_Color success = 0;
};

// KThemeManager owns the active theme and reapplies it to registered windows.
class KThemeManager {
public:
    // Returns the process-wide singleton; input is none, output is a stable manager reference.
    static KThemeManager& instance();

    // Returns the active resolved theme; input is none, output is a read-only palette reference.
    const KTheme& theme() const;

    // Returns the current light/dark mode; input is none, output is the active mode value.
    KThemeMode Mode() const;

    // Sets the neutral palette mode, rebuilds colors, and refreshes windows; returns no value.
    void SetMode(KThemeMode mode);

    // Toggles light/dark mode, rebuilds colors, and refreshes windows; returns no value.
    void ToggleMode();

    // Sets RGB accent channels, rebuilds derived accent colors, and refreshes windows; returns no value.
    void SetPrimaryColor(unsigned char red, unsigned char green, unsigned char blue);

    // Applies the active palette to one widget tree without scheduling redraw; widget may be null and no value is returned.
    void ApplyTo(Fl_Widget* widget);

    // Registers a live top-level window for dynamic theme refreshes without repainting it; returns no value.
    void RegisterWindow(Fl_Window* window);

    // Removes a top-level window from refresh tracking; returns no value.
    void UnregisterWindow(Fl_Window* window);

    // Reapplies the active palette and redraws each registered top-level window once; returns no value.
    void RefreshAll();

private:
    // Initializes default light mode and blue accent; construction has no external input.
    KThemeManager();

    // Recomputes every resolved color after mode/accent changes; returns no value.
    void RebuildTheme();

    // Checks if a window is already tracked; input is a pointer, output is true when present.
    bool IsRegistered(Fl_Window* window) const;

private:
    KThemeMode mode_;
    unsigned char primary_r_;
    unsigned char primary_g_;
    unsigned char primary_b_;
    KTheme theme_;
    std::vector<Fl_Window*> windows_;
};

// Returns the shared flat box type that fills with the widget color and strokes
// a 1px themed border. Editable/selectable controls (inputs, choices, sliders,
// value fields, progress) use it so they stay visible on same-colored panels and
// match the app's flat-with-border language. Registered by InitFlatThemeGlobal().
Fl_Boxtype KThemeInputBoxtype();

// Initializes global FLTK font and theme defaults; returns no value.
void InitFlatThemeGlobal();

// Applies/registers a themed window and schedules one top-level redraw; null input is ignored and no value is returned.
void SetWindowStyle(Fl_Window* win);

#endif // KSWORD_GUI_KTHEME_H
