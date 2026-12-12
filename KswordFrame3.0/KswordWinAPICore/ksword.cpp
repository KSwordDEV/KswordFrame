#include "ksword.h"

#include <string_view>
#include <Lmcons.h>
#include <shobjidl.h>

namespace {
std::string Utf8(std::wstring_view text) {
    if (text.empty()) return {};
    const int size = static_cast<int>(text.size());
    const int count = WideCharToMultiByte(CP_UTF8, 0, text.data(), size, nullptr, 0, nullptr, nullptr);
    std::string result(count, '\0');
    if (count) WideCharToMultiByte(CP_UTF8, 0, text.data(), size, result.data(), count, nullptr, nullptr);
    return result;
}
}

std::string GetUserName() {
    wchar_t name[UNLEN + 1];
    DWORD size = UNLEN + 1;
    if (!GetUserNameW(name, &size) || !size) return {};
    return Utf8({name, size - 1});
}

std::string GetHostName() {
    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
    if (!GetComputerNameW(name, &size)) return {};
    return Utf8({name, size});
}

bool IsAdmin() {
    return ks::r3::common::IsRunningAsAdmin();
}

std::string GetSelfPath() {
    return Utf8(ks::r3::common::ModulePath());
}

bool KEnsureAppUserModelID() {
    static const bool applied = SUCCEEDED(SetCurrentProcessExplicitAppUserModelID(L"KswordFrame3.KswordFrame3_0"));
    return applied;
}
