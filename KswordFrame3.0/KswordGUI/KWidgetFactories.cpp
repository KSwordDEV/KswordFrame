#include "KWidgets.h"

#include "Fl_Window.H"
#include "fl_draw.H"

#include <algorithm>
#include <cstdint>

namespace {
constexpr int kPopupFontSize = 12;

// CloseMessageCallback hides the modal message window passed in user data.
void CloseMessageCallback(Fl_Widget*, void* data) {
    Fl_Window* win = static_cast<Fl_Window*>(data);
    if (win) {
        win->hide();
    }
}

// PopupMenuState carries the selected index out of the modal popup loop.
struct PopupMenuState {
    int selected = -1;
    Fl_Window* window = nullptr;
};

// PopupMenuWindow closes when the user clicks outside its bounds.
class PopupMenuWindow : public Fl_Window {
public:
    // Creates a borderless popup at root-screen coordinates.
    explicit PopupMenuWindow(int x, int y, int w, int h)
        : Fl_Window(x, y, w, h) {
    }

    // Handles outside-click dismissal and delegates other events to Fl_Window.
    int handle(int event) override {
        if (event == FL_PUSH) {
            const int ex = Fl::event_x_root();
            const int ey = Fl::event_y_root();
            if (ex < x() || ex >= x() + w() || ey < y() || ey >= y() + h()) {
                hide();
                return 1;
            }
        }
        return Fl_Window::handle(event);
    }
};

// PopupMenuItemCallback stores the clicked item index and closes the popup.
void PopupMenuItemCallback(Fl_Widget* widget, void* data) {
    PopupMenuState* state = static_cast<PopupMenuState*>(data);
    if (!state || !state->window) {
        return;
    }
    state->selected = static_cast<int>(reinterpret_cast<intptr_t>(widget->user_data()));
    state->window->hide();
}
}

KButton* KCreateButton(int x, int y, int w, int h, const char* label, KButtonType type) {
    return new KButton(x, y, w, h, label, type);
}

KInput* KCreateInput(int x, int y, int w, int h, const char* label) {
    return new KInput(x, y, w, h, label);
}

KCheckBox* KCreateCheckBox(int x, int y, int w, int h, const char* label) {
    return new KCheckBox(x, y, w, h, label);
}

KSlider* KCreateSlider(int x, int y, int w, int h) {
    return new KSlider(x, y, w, h);
}

KText* KCreateText(int x, int y, int w, int h, const char* label) {
    return new KText(x, y, w, h, label);
}

KTextBox* KCreateTextBox(int x, int y, int w, int h, const char* label) {
    return new KTextBox(x, y, w, h, label);
}

KTable* KCreateTable(int x, int y, int w, int h, const char* label) {
    return new KTable(x, y, w, h, label);
}

KPanel* KCreatePanel(int x, int y, int w, int h, const char* label) {
    return new KPanel(x, y, w, h, label);
}

KCard* KCreateCard(int x, int y, int w, int h, const char* label) {
    // Factory returns an empty themed card container; callers add child widgets as needed.
    return new KCard(x, y, w, h, label);
}

KToolbar* KCreateToolbar(int x, int y, int w, int h, const char* label) {
    // Factory returns a square flat toolbar suitable for KButton and KInput children.
    return new KToolbar(x, y, w, h, label);
}

KStatusBar* KCreateStatusBar(int x, int y, int w, int h, const char* label) {
    // Factory returns a status strip with left text initialized from the optional label.
    return new KStatusBar(x, y, w, h, label);
}

KBadge* KCreateBadge(int x, int y, int w, int h, const char* label) {
    // Factory returns a compact state/count badge with theme primary accent.
    return new KBadge(x, y, w, h, label);
}

KSeparator* KCreateSeparator(int x, int y, int w, int h, KSeparatorOrientation orientation) {
    // Factory returns a paint-only divider in the requested horizontal or vertical orientation.
    return new KSeparator(x, y, w, h, orientation);
}

KChoice* KCreateChoice(int x, int y, int w, int h, const char* label) {
    return new KChoice(x, y, w, h, label);
}

void KChoiceSetItems(Fl_Choice* choice, const std::vector<std::string>& items, int selected) {
    if (!choice) {
        return;
    }
    choice->clear();
    for (const std::string& item : items) {
        choice->add(item.c_str());
    }
    if (!items.empty()) {
        selected = std::max(0, std::min(selected, static_cast<int>(items.size()) - 1));
        choice->value(selected);
    }
}

KOutput* KCreateOutput(int x, int y, int w, int h, const char* label) {
    return new KOutput(x, y, w, h, label);
}

KProgressBar* KCreateProgress(int x, int y, int w, int h, const char* label) {
    return new KProgressBar(x, y, w, h, label);
}

KRadioButton* KCreateRadioButton(int x, int y, int w, int h, const char* label) {
    return new KRadioButton(x, y, w, h, label);
}

KToggleButton* KCreateToggleButton(int x, int y, int w, int h, const char* label) {
    return new KToggleButton(x, y, w, h, label);
}

KLightButton* KCreateLightButton(int x, int y, int w, int h, const char* label) {
    return new KLightButton(x, y, w, h, label);
}

KScrollArea* KCreateScroll(int x, int y, int w, int h, const char* label) {
    return new KScrollArea(x, y, w, h, label);
}

KScrollBar* KCreateScrollBar(int x, int y, int w, int h, int type) {
    return new KScrollBar(x, y, w, h, type);
}

KTabs* KCreateTabs(int x, int y, int w, int h, const char* label) {
    return new KTabs(x, y, w, h, label);
}

KPanel* KCreateTabPage(int x, int y, int w, int h, const char* label) {
    return new KPanel(x, y, w, h, label);
}

KScrollArea* KCreateScrollArea(int x, int y, int w, int h, const char* label) {
    return new KScrollArea(x, y, w, h, label);
}

KTextDisplay* KCreateTextDisplay(int x, int y, int w, int h, const char* label) {
    return new KTextDisplay(x, y, w, h, label);
}

KImageView* KCreateImageView(int x, int y, int w, int h, const char* label) {
    // Factory returns a themed image view with no loaded image; callers set path or Fl_Image later.
    return new KImageView(x, y, w, h, label);
}

KImageView* KCreateImageViewFromFile(int x, int y, int w, int h, const char* path, const char* label, KImageFitMode mode) {
    // Factory creates the view, applies the requested fit mode, then loads through KImageResource.
    KImageView* view = new KImageView(x, y, w, h, label);
    view->set_fit_mode(mode);
    view->setImagePath(path);
    return view;
}

KBrowser* KCreateBrowser(int x, int y, int w, int h, const char* label) {
    return new KBrowser(x, y, w, h, label);
}

KMenuButton* KCreateMenuButton(int x, int y, int w, int h, const char* label) {
    return new KMenuButton(x, y, w, h, label);
}

KCounter* KCreateCounter(int x, int y, int w, int h, const char* label) {
    return new KCounter(x, y, w, h, label);
}

KSpinner* KCreateSpinner(int x, int y, int w, int h, const char* label) {
    return new KSpinner(x, y, w, h, label);
}

KValueInput* KCreateValueInput(int x, int y, int w, int h, const char* label) {
    return new KValueInput(x, y, w, h, label);
}

KSplitter* KCreateSplitter(int x, int y, int w, int h, const char* label) {
    return new KSplitter(x, y, w, h, label);
}

void KShowMessage(const char* title, const char* message) {
    Fl_Window dialog(380, 170, title ? title : "Message");
    dialog.set_modal();
    SetWindowStyle(&dialog);
    dialog.begin();
    KText msg(20, 20, 340, 75, message ? message : "");
    msg.align(FL_ALIGN_LEFT | FL_ALIGN_TOP | FL_ALIGN_INSIDE);
    KButton ok(140, 115, 100, 34, u8"确定", KBUTTON_HEAVY);
    ok.callback(CloseMessageCallback, &dialog);
    dialog.end();
    dialog.show();
    while (dialog.shown()) {
        Fl::wait();
    }
}

int KShowPopupMenu(int x, int y, const std::vector<std::string>& items) {
    if (items.empty()) {
        return -1;
    }

    const int item_height = 28;
    const int padding_x = 12;
    fl_font(FL_HELVETICA, kPopupFontSize);
    int max_label_width = 0;
    for (const std::string& item : items) {
        max_label_width = std::max(max_label_width, static_cast<int>(fl_width(item.c_str())));
    }

    const int menu_width = max_label_width + padding_x * 2 + 20;
    const int menu_height = static_cast<int>(items.size()) * item_height;
    int screen_x = 0;
    int screen_y = 0;
    int screen_w = 0;
    int screen_h = 0;
    Fl::screen_xywh(screen_x, screen_y, screen_w, screen_h, x, y);
    x = std::max(screen_x, std::min(x, screen_x + screen_w - menu_width));
    y = std::max(screen_y, std::min(y, screen_y + screen_h - menu_height));

    PopupMenuWindow menu_window(x, y, menu_width, menu_height);
    menu_window.border(0);
    SetWindowStyle(&menu_window);
    menu_window.set_modal();
    PopupMenuState state;
    state.window = &menu_window;

    menu_window.begin();
    for (std::size_t i = 0; i < items.size(); ++i) {
        KButton* button = new KButton(0, static_cast<int>(i) * item_height, menu_width, item_height, items[i].c_str(), KBUTTON_LIGHT);
        button->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        button->user_data(reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        button->callback(PopupMenuItemCallback, &state);
    }
    menu_window.end();

    menu_window.show();
    Fl::grab(&menu_window);
    while (menu_window.shown()) {
        Fl::wait();
    }
    Fl::grab(nullptr);
    return state.selected;
}
