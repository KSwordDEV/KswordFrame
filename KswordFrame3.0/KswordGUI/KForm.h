#ifndef KSWORD_GUI_KFORM_H
#define KSWORD_GUI_KFORM_H

#include "KWidgets.h"
#include <functional>
#include <memory>

// Single-column forms. Returned controls are owned by the form, and remain
// available to callbacks until the form is destroyed on the GUI thread.
class KForm {
public:
    explicit KForm(const std::string& title = "KSword", int width = 420);
    ~KForm();
    KForm(const KForm&) = delete;
    KForm& operator=(const KForm&) = delete;

    KText* text(const std::string& value = {});
    KInput* input(const std::string& label = {}, const std::string& initial = {});
    KChoice* choice(const std::string& label, const std::vector<std::string>& items, int selected = 0);
    KCheckBox* checkBox(const std::string& label, bool checked = false);
    KProgressBar* progress(int maximum = 100);
    KTable* table(const std::vector<std::string>& headers, int height = 160);
    KButton* button(const std::string& label, std::function<void()> clicked);

    void show();
    void close();
    int run();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

#endif
