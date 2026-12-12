#include "ProcessControls.h"

#include "../Common.h"
#include "../window/WindowActions.h"
#include <tlhelp32.h>
#include <algorithm>
#include <unordered_set>
#include <utility>

namespace ks::r3::process {

const ProcessSnapshotRow* FindRowByPid(const std::vector<ProcessSnapshotRow>& rows, DWORD pid) {
    const auto it = std::find_if(rows.begin(), rows.end(), [pid](const ProcessSnapshotRow& row) {
        return row.processId == pid;
    });
    return it == rows.end() ? nullptr : &*it;
}

std::vector<ProcessSnapshotRow> BuildProcessActionTargets(
    const std::vector<DWORD>& selectedPids,
    const std::vector<ProcessSnapshotRow>& snapshotRows) {
    std::vector<ProcessSnapshotRow> targets;
    targets.reserve(selectedPids.size());
    std::unordered_set<DWORD> visitedPids;
    visitedPids.reserve(selectedPids.size());
    for (const DWORD pid : selectedPids) {
        if (pid == 0U || !visitedPids.insert(pid).second) {
            continue;
        }
        const ProcessSnapshotRow* row = FindRowByPid(snapshotRows, pid);
        if (row != nullptr) {
            targets.push_back(*row);
            continue;
        }
        ProcessSnapshotRow missingTarget{};
        missingTarget.processId = pid;
        targets.push_back(std::move(missingTarget));
    }
    return targets;
}

DWORD PriorityClassForAction(ProcessActionId actionId) {
    switch (actionId) {
    case ProcessActionId::SetPriorityIdle: return IDLE_PRIORITY_CLASS;
    case ProcessActionId::SetPriorityBelowNormal: return BELOW_NORMAL_PRIORITY_CLASS;
    case ProcessActionId::SetPriorityNormal: return NORMAL_PRIORITY_CLASS;
    case ProcessActionId::SetPriorityAboveNormal: return ABOVE_NORMAL_PRIORITY_CLASS;
    case ProcessActionId::SetPriorityHigh: return HIGH_PRIORITY_CLASS;
    default: return 0;
    }
}

namespace {
using common::UniqueHandle;

ULONGLONG CreationTime(HANDLE process) {
    FILETIME created{}, exited{}, kernel{}, user{};
    if (!GetProcessTimes(process, &created, &exited, &kernel, &user)) return 0;
    return (static_cast<ULONGLONG>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
}

// Never authorize an operation using the caller-supplied parentProcessId field.
bool DirectChild(DWORD pid, ULONGLONG created) {
    const auto start = CreationTime(GetCurrentProcess());
    if (!start || created < start || pid == GetCurrentProcessId()) return false;
    UniqueHandle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snapshot.valid()) return false;
    PROCESSENTRY32W item{};
    item.dwSize = sizeof(item);
    if (!Process32FirstW(snapshot.get(), &item)) return false;
    do {
        if (item.th32ProcessID == pid) return item.th32ParentProcessID == GetCurrentProcessId();
    } while (Process32NextW(snapshot.get(), &item));
    return false;
}

bool Report(ProcessOperationEvidence& info, std::wstring& text, DWORD error, const wchar_t* message) {
    info.win32ErrorKnown = true;
    info.win32Error = error;
    text = message;
    if (error) text += L" (" + std::to_wstring(error) + L")";
    return error == ERROR_SUCCESS;
}

enum class Operation { CloseWindow, Schedule, EndChild };

UniqueHandle CheckTarget(DWORD pid, ULONGLONG expected, Operation operation,
                         ProcessOperationEvidence& info, std::wstring& message) {
    info = {};
    if (!pid || !expected) {
        Report(info, message, ERROR_INVALID_PARAMETER, L"缺少进程标识或创建时间，请刷新");
        return {};
    }
    DWORD access = PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE;
    if (operation != Operation::CloseWindow) {
        const bool selfSchedule = operation == Operation::Schedule && pid == GetCurrentProcessId();
        if (!selfSchedule && !DirectChild(pid, expected)) {
            Report(info, message, ERROR_ACCESS_DENIED, L"目标不是本程序的直接子进程");
            return {};
        }
        access |= operation == Operation::Schedule ? PROCESS_SET_INFORMATION : PROCESS_TERMINATE;
    }
    UniqueHandle target(OpenProcess(access, FALSE, pid));
    if (!target.valid()) {
        Report(info, message, GetLastError(), L"无法打开进程");
        return {};
    }
    info.observedCreationTime = CreationTime(target.get());
    info.identityMatched = info.observedCreationTime == expected;
    if (!info.identityMatched || WaitForSingleObject(target.get(), 0) != WAIT_TIMEOUT) {
        Report(info, message, ERROR_INVALID_DATA, L"进程已退出或身份已变化，请刷新");
        return {};
    }
    return target;
}

struct MainWindow {
    DWORD pid;
    HWND hwnd = nullptr;
};

BOOL CALLBACK FindMainWindow(HWND hwnd, LPARAM param) {
    auto& main = *reinterpret_cast<MainWindow*>(param);
    DWORD owner = 0;
    GetWindowThreadProcessId(hwnd, &owner);
    if (owner != main.pid || !IsWindowVisible(hwnd) || !IsWindowEnabled(hwnd)
        || GetWindow(hwnd, GW_OWNER) || hwnd == GetShellWindow()
        || (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)) return TRUE;
    main.hwnd = hwnd;
    return FALSE;
}

void AppendResult(ProcessActionResult& result, DWORD pid, bool ok, const std::wstring& message) {
    result.success = result.success && ok;
    if (!result.detail.empty()) result.detail += L"\n";
    result.detail += L"PID " + std::to_wstring(pid) + L"  " + message;
}
} // namespace

ProcessActionResult RequestCloseProcess(const ProcessSnapshotRow& row) {
    ProcessActionResult result{ false, L"请求关闭窗口", {} };
    ProcessOperationEvidence info;
    auto target = CheckTarget(row.processId, row.creationTime100ns, Operation::CloseWindow, info, result.detail);
    if (!target.valid()) return result;
    MainWindow main{row.processId};
    EnumWindows(FindMainWindow, reinterpret_cast<LPARAM>(&main));
    DWORD pid = 0;
    if (!main.hwnd || !GetWindowThreadProcessId(main.hwnd, &pid) || pid != row.processId
        || WaitForSingleObject(target.get(), 0) != WAIT_TIMEOUT) {
        result.detail = L"未找到可关闭的主窗口";
        return result;
    }
    const auto close = window::CloseWindowGracefully(main.hwnd);
    result.success = close.success;
    result.detail = close.success ? L"已发送关闭请求，应用可取消退出" : close.message;
    return result;
}

bool SetPriorityForPid(DWORD pid, ULONGLONG expected, DWORD priority, std::wstring& detail,
                       ProcessOperationEvidence* evidence) {
    ProcessOperationEvidence local;
    auto& info = evidence ? *evidence : local;
    auto target = CheckTarget(pid, expected, Operation::Schedule, info, detail);
    if (!target.valid()) return false;
    if (priority != IDLE_PRIORITY_CLASS && priority != BELOW_NORMAL_PRIORITY_CLASS
        && priority != NORMAL_PRIORITY_CLASS && priority != ABOVE_NORMAL_PRIORITY_CLASS
        && priority != HIGH_PRIORITY_CLASS) {
        return Report(info, detail, ERROR_INVALID_PARAMETER, L"不支持该优先级");
    }
    if (!SetPriorityClass(target.get(), priority))
        return Report(info, detail, GetLastError(), L"优先级设置失败");
    return Report(info, detail, ERROR_SUCCESS, L"优先级已更新");
}

bool SetEfficiencyModeForPid(DWORD pid, ULONGLONG expected, bool enable, std::wstring& message,
                             ProcessOperationEvidence* evidence) {
    ProcessOperationEvidence local;
    auto& info = evidence ? *evidence : local;
    auto target = CheckTarget(pid, expected, Operation::Schedule, info, message);
    if (!target.valid()) return false;
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    state.StateMask = enable ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;
    if (!SetProcessInformation(target.get(), ProcessPowerThrottling, &state, sizeof(state))) {
        const DWORD error = GetLastError();
        info.unsupported = error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_PARAMETER;
        return Report(info, message, error, L"效率模式设置失败");
    }
    return Report(info, message, ERROR_SUCCESS, enable ? L"已开启效率模式" : L"已关闭效率模式");
}

ProcessActionResult TerminateProcesses(const std::vector<ProcessSnapshotRow>& targets, UINT exitStatus,
                                       std::vector<ProcessActionEntry>* entries) {
    ProcessActionResult result{ !targets.empty(), L"结束子进程", {} };
    if (entries) entries->clear();
    if (targets.empty()) result.detail = L"未选择进程";
    for (const auto& row : targets) {
        ProcessActionEntry entry{row.processId, row.creationTime100ns};
        std::wstring message;
        auto child = CheckTarget(entry.pid, entry.creationTime, Operation::EndChild, entry.evidence, message);
        if (child.valid()) {
            if (!::TerminateProcess(child.get(), exitStatus)) {
                Report(entry.evidence, message, GetLastError(), L"子进程结束失败");
            } else {
                entry.success = Report(entry.evidence, message, ERROR_SUCCESS, L"已提交子进程结束请求");
            }
        }
        if (entries) entries->push_back(entry);
        AppendResult(result, entry.pid, entry.success, message);
    }
    return result;
}

ProcessActionResult ExecuteLocalProcessAction(ProcessActionId action,
                                             const std::vector<ProcessSnapshotRow>& targets) {
    if (action == ProcessActionId::TerminateProcess) return TerminateProcesses(targets);
    if (targets.empty()) return { false, L"进程操作", L"未选择进程" };
    ProcessActionResult result{ true, L"进程操作", {} };
    for (const auto& row : targets) {
        std::wstring message;
        bool ok = false;
        if (action == ProcessActionId::RequestClose) {
            auto close = RequestCloseProcess(row);
            ok = close.success;
            message = std::move(close.detail);
        } else if (action == ProcessActionId::EnableEfficiencyMode || action == ProcessActionId::DisableEfficiencyMode) {
            ok = SetEfficiencyModeForPid(row.processId, row.creationTime100ns,
                action == ProcessActionId::EnableEfficiencyMode, message);
        } else if (const DWORD priority = PriorityClassForAction(action)) {
            ok = SetPriorityForPid(row.processId, row.creationTime100ns, priority, message);
        } else {
            return { false, L"进程操作", L"不支持此操作" };
        }
        AppendResult(result, row.processId, ok, message);
    }
    return result;
}

} // namespace ks::r3::process
