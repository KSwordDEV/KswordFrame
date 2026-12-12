#pragma once

#include "ProcessEnumerator.h"

namespace ks::r3::process {

// 操作目标应来自最近一次进程快照。创建时间用于识别已被重复使用的 PID。
enum class ProcessActionId {
    RequestClose,
    TerminateProcess,
    EnableEfficiencyMode,
    DisableEfficiencyMode,
    SetPriorityIdle,
    SetPriorityBelowNormal,
    SetPriorityNormal,
    SetPriorityAboveNormal,
    SetPriorityHigh
};

struct ProcessActionResult {
    bool success = false;
    std::wstring title;
    std::wstring detail;
};

struct ProcessOperationEvidence {
    bool unsupported = false;
    bool win32ErrorKnown = false;
    DWORD win32Error = ERROR_SUCCESS;
    bool identityMatched = false;
    ULONGLONG observedCreationTime = 0;
};

struct ProcessActionEntry {
    DWORD pid = 0;
    ULONGLONG creationTime = 0;
    bool success = false;
    ProcessOperationEvidence evidence;
};

const ProcessSnapshotRow* FindRowByPid(const std::vector<ProcessSnapshotRow>& rows, DWORD pid);
std::vector<ProcessSnapshotRow> BuildProcessActionTargets(
    const std::vector<DWORD>& selectedPids, const std::vector<ProcessSnapshotRow>& snapshotRows);

// 请求关闭一个可见的主窗口。成功表示请求已发送，应用仍可提示保存或取消退出。
ProcessActionResult RequestCloseProcess(const ProcessSnapshotRow& row);

// 只允许结束本程序直接创建的子进程。不会自动提权或结束子进程树。
ProcessActionResult TerminateProcesses(const std::vector<ProcessSnapshotRow>& actionTargets,
    UINT exitStatus = 1, std::vector<ProcessActionEntry>* entries = nullptr);

// 调度设置只适用于本程序和它的直接子进程。
DWORD PriorityClassForAction(ProcessActionId actionId);
bool SetPriorityForPid(DWORD pid, ULONGLONG expectedCreationTime100ns, DWORD priorityClass,
    std::wstring& detail, ProcessOperationEvidence* evidence = nullptr);
bool SetEfficiencyModeForPid(DWORD pid, ULONGLONG expectedCreationTime100ns, bool enable,
    std::wstring& message, ProcessOperationEvidence* evidence = nullptr);

// 批量操作返回逐项说明。空列表或任意一项失败时 success 为 false。
ProcessActionResult ExecuteLocalProcessAction(ProcessActionId actionId,
    const std::vector<ProcessSnapshotRow>& actionTargets);

} // namespace ks::r3::process
