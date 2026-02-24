#include "ksword.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <Lmcons.h>
#include <mutex>
#include <sstream>
#include <vector>

namespace {

struct ThreadLogState {
    KLogStream* active_logger = nullptr;
    std::ostringstream buffer;
    std::unique_ptr<std::unique_lock<std::mutex>> lock;
};

std::mutex& LogMutex() {
    static std::mutex mutex;
    return mutex;
}

ThreadLogState& GetThreadLogState() {
    static thread_local ThreadLogState state;
    return state;
}

std::string BuildTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t now_time = std::chrono::system_clock::to_time_t(now);
    std::tm local_time = {};
    localtime_s(&local_time, &now_time);

    std::ostringstream timestamp;
    timestamp << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S");
    return timestamp.str();
}

const char* PrefixForLevel(KLogLevel level) {
    switch (level) {
    case KLogLevel::Info:
        return "[ + ]";
    case KLogLevel::Warn:
        return "[ ! ]";
    case KLogLevel::Error:
    default:
        return "[ \xC3\x97 ]";
    }
}

WORD ColorForLevel(KLogLevel level) {
    switch (level) {
    case KLogLevel::Info:
        return FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    case KLogLevel::Warn:
        return FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    case KLogLevel::Error:
    default:
        return FOREGROUND_RED | FOREGROUND_INTENSITY;
    }
}

std::ostream& OutputForLevel(KLogLevel level) {
    return (level == KLogLevel::Error) ? std::cerr : std::cout;
}

DWORD HandleIdForLevel(KLogLevel level) {
    return (level == KLogLevel::Error) ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE;
}

} // namespace

std::string GetUserName() {
    DWORD size = UNLEN + 1;
    std::vector<char> buffer(size, '\0');

    if (!::GetUserNameA(buffer.data(), &size)) {
        return {};
    }

    if (size > 0) {
        --size;
    }
    return std::string(buffer.data(), size);
}

std::string GetHostName() {
    char computer_name[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
    if (!::GetComputerNameA(computer_name, &size)) {
        return {};
    }
    return std::string(computer_name, size);
}

bool IsAdmin() {
    BOOL is_admin = FALSE;
    SID_IDENTIFIER_AUTHORITY nt_authority = SECURITY_NT_AUTHORITY;
    PSID admin_group = nullptr;

    if (::AllocateAndInitializeSid(
            &nt_authority,
            2,
            SECURITY_BUILTIN_DOMAIN_RID,
            DOMAIN_ALIAS_RID_ADMINS,
            0,
            0,
            0,
            0,
            0,
            0,
            &admin_group)) {
        ::CheckTokenMembership(nullptr, admin_group, &is_admin);
        ::FreeSid(admin_group);
    }

    return is_admin == TRUE;
}

std::string GetSelfPath() {
    std::vector<char> buffer(MAX_PATH, '\0');
    while (true) {
        const DWORD length = ::GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return {};
        }
        if (length < buffer.size() - 1) {
            return std::string(buffer.data(), length);
        }
        buffer.resize(buffer.size() * 2, '\0');
    }
}

KLogStream::KLogStream(KLogLevel level) : level_(level) {}

KLogStream& KLogStream::operator<<(OStreamManipulator manipulator) {
    BeginLine();
    manipulator(CurrentBuffer());
    if (manipulator == static_cast<OStreamManipulator>(std::endl<char, std::char_traits<char>>)) {
        FlushLine();
    }
    return *this;
}

KLogStream& KLogStream::operator<<(IOSManipulator manipulator) {
    BeginLine();
    manipulator(CurrentBuffer());
    return *this;
}

KLogStream& KLogStream::operator<<(IOSBaseManipulator manipulator) {
    BeginLine();
    manipulator(CurrentBuffer());
    return *this;
}

void KLogStream::BeginLine() {
    ThreadLogState& state = GetThreadLogState();
    if (state.active_logger == this) {
        return;
    }

    if (state.active_logger != nullptr) {
        // Same thread switched logger before endl, close previous line first.
        state.active_logger->FlushLine();
    }

    state.lock = std::make_unique<std::unique_lock<std::mutex>>(LogMutex());
    state.active_logger = this;
    state.buffer.str("");
    state.buffer.clear();
}

std::ostringstream& KLogStream::CurrentBuffer() {
    return GetThreadLogState().buffer;
}

void KLogStream::FlushLine() {
    ThreadLogState& state = GetThreadLogState();
    if (state.active_logger != this) {
        return;
    }

    std::string line = state.buffer.str();
    if (!line.empty() && line.back() == '\n') {
        line.pop_back();
    }
    EmitLine(line);

    state.buffer.str("");
    state.buffer.clear();
    state.active_logger = nullptr;
    state.lock.reset();
}

void KLogStream::EmitLine(const std::string& line) const {
    std::ostream& out = OutputForLevel(level_);
    HANDLE handle = ::GetStdHandle(HandleIdForLevel(level_));

    CONSOLE_SCREEN_BUFFER_INFO old_info = {};
    const bool has_console_color = handle != nullptr &&
        handle != INVALID_HANDLE_VALUE &&
        ::GetConsoleScreenBufferInfo(handle, &old_info);

    if (has_console_color) {
        ::SetConsoleTextAttribute(handle, ColorForLevel(level_));
    }

    out << PrefixForLevel(level_) << "[" << BuildTimestamp() << "] ";

    if (has_console_color) {
        ::SetConsoleTextAttribute(handle, old_info.wAttributes);
    }

    out << line << std::endl;
}

KLogStream info(KLogLevel::Info);
KLogStream warn(KLogLevel::Warn);
KLogStream err(KLogLevel::Error);
