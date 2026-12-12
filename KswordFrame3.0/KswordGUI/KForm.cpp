#include "KForm.h"
#include "KTitleBar.h"
#include "KFLTK.h"

#include <algorithm>
#include <utility>

namespace {
// Isolate FLTK's implicit parenting from the caller, including nested forms.
struct CurrentGroup {
    Fl_Group* previous = Fl_Group::current();
    explicit CurrentGroup(Fl_Group* group) { Fl_Group::current(group); }
    ~CurrentGroup() { Fl_Group::current(previous); }
};

struct Action : Fl_Callback_User_Data {
    explicit Action(std::function<void()> fn) : clicked(std::move(fn)) {}
    std::function<void()> clicked;
    static void invoke(Fl_Widget*, void* data) {
        auto* action = static_cast<Action*>(data);
        if (action->clicked) action->clicked();
    }
};

class FormRows : public KVBox {
public:
    using KVBox::KVBox;
    void drawFrame() override {}
    void configureHeight(Fl_Widget* widget, int flexibleMinimum) {
        // Batch initial layout until the first show, even for a long form.
        if (auto* item = ensureItem(widget)) {
            if (flexibleMinimum > 0) {
                item->size_policy.setVerticalPolicy(KSizePolicyType::Expanding);
                item->minimum_size.height = flexibleMinimum;
                item->has_minimum_size = true;
            } else {
                item->size_policy.setVerticalPolicy(KSizePolicyType::Fixed);
            }
            invalidate();
        }
    }
};

class FormBody : public Fl_Scroll {
public:
    explicit FormBody(int width) : Fl_Scroll(0, 0, width, 120) {
        type(Fl_Scroll::VERTICAL);
        box(FL_NO_BOX);
        rows = new FormRows(0, 0, width, 120);
        rows->end();
        rows->setPadding(18);
        rows->setSpacing(8);
        end();
    }

    void fit() {
        // Only scroll the form after its flexible rows reach their minimum height.
        const int content = rows->minimumSizeHint().height;
        const int offset = std::min(yposition(), std::max(0, content - h()));
        if (offset != yposition()) scroll_to(0, offset);
        const int bar = content > h() ? Fl::scrollbar_size() : 0;
        rows->resize(x(), y() - offset, std::max(0, w() - bar), std::max(h(), content));
        redraw();
    }

    void resize(int x, int y, int w, int h) override {
        Fl_Scroll::resize(x, y, w, h);
        fit();
    }

    FormRows* rows;
};
}

struct KForm::Impl {
    Fl_Double_Window window;
    FormBody* body;
    bool prepared = false;

    Impl(const std::string& title, int width) : window(width, 120) {
        window.copy_label(title.c_str());
        body = new FormBody(width);
        window.end();
        window.resizable(body);
        SetWindowStyle(&window);
    }

    ~Impl() {
        KThemeManager::instance().UnregisterWindow(&window);
        window.hide();
    }

    template<class T>
    T* add(int height, const std::string& label, int flexibleMinimum = 0) {
        CurrentGroup parent(body->rows);
        auto* widget = new T(0, 0, 1, height);
        if (!label.empty()) widget->copy_label(label.c_str());
        body->rows->configureHeight(widget, flexibleMinimum);
        if (prepared) {
            KThemeManager::instance().ApplyTo(widget);
            body->fit();
        }
        return widget;
    }

    void prepare() {
        if (prepared) return;
        int x, y, width, height;
        Fl::screen_work_area(x, y, width, height);
        const int maxHeight = std::max(120, height - KTitleBarHeight() - 48);
        const int natural = std::max(120, body->rows->sizeHint().height);
        window.size(std::min(window.w(), std::max(280, width - 48)), std::min(natural, maxHeight));
        KInstallTitleBar(&window, KTitleBarStyle::Plain);
        window.size_range(280, 120 + KTitleBarHeight());
        KThemeManager::instance().ApplyTo(&window);
        body->fit();
        prepared = true;
    }
};

KForm::KForm(const std::string& title, int width) {
    CurrentGroup parent(nullptr);
    InitFlatThemeGlobal();
    impl_.reset(new Impl(title, std::max(280, width)));
}

KForm::~KForm() = default;

KText* KForm::text(const std::string& value) {
    auto* line = impl_->add<KText>(24, value);
    line->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_CLIP);
    return line;
}

KInput* KForm::input(const std::string& label, const std::string& initial) {
    if (!label.empty()) text(label);
    auto* field = impl_->add<KInput>(34, {});
    field->value(initial.c_str());
    return field;
}

KChoice* KForm::choice(const std::string& label, const std::vector<std::string>& items, int selected) {
    if (!label.empty()) text(label);
    auto* field = impl_->add<KChoice>(34, {});
    KChoiceSetItems(field, items, selected);
    return field;
}

KCheckBox* KForm::checkBox(const std::string& label, bool checked) {
    auto* box = impl_->add<KCheckBox>(28, label);
    box->value(checked);
    return box;
}

KProgressBar* KForm::progress(int maximum) {
    auto* bar = impl_->add<KProgressBar>(16, {});
    bar->maximum(static_cast<float>(std::max(1, maximum)));
    return bar;
}

KTable* KForm::table(const std::vector<std::string>& headers, int height) {
    // Keep the original initial height. Leave room for headers and a horizontal scrollbar.
    auto* grid = height == 0 ? impl_->add<KTable>(160, {}, 80)
                             : impl_->add<KTable>(std::max(64, height), {});
    grid->set_size(0, static_cast<int>(headers.size()));
    for (int col = 0; col < grid->cols(); ++col) {
        grid->set_col_header_label(col, headers[col].c_str());
    }
    return grid;
}

KButton* KForm::button(const std::string& label, std::function<void()> clicked) {
    auto* button = impl_->add<KButton>(36, label);
    button->callback(Action::invoke, new Action(std::move(clicked)), true);
    return button;
}

void KForm::show() {
    CurrentGroup parent(nullptr);
    impl_->prepare();
    if (!impl_->window.shown()) {
        impl_->window.show();
        KApplyWindowIcon(&impl_->window);
    }
}

void KForm::close() { impl_->window.hide(); }

int KForm::run() {
    show();
    return Fl::run();
}
