#pragma once

// KSword 本地后端。保留原有命名空间和返回类型，无需引入 GUI 或 FLTK。
#include "KswordWinAPICore/ksword.h"
#include "KswordWinAPICore/NtApi.h"
#include "KswordWinAPICore/string/string.h"

#include "KswordWinAPICore/process/ProcessEnumerator.h"
#include "KswordWinAPICore/process/ProcessControls.h"
#include "KswordWinAPICore/process/ProcessCounters.h"
#include "KswordWinAPICore/process/ProcessEvidenceName.h"
#include "KswordWinAPICore/process/ProcessNavigationIdentity.h"
#include "KswordWinAPICore/service/ServiceEnumerator.h"
#include "KswordWinAPICore/registry/RegistryBackend.h"

#include "KswordWinAPICore/file/Directory.h"
#include "KswordWinAPICore/file/PathNavigator.h"
#include "KswordWinAPICore/file/FileOperations.h"
#include "KswordWinAPICore/file/FileMetadata.h"
#include "KswordWinAPICore/file/FileAnalysis.h"

#include "KswordWinAPICore/hardware/HardwareEnumerator.h"
#include "KswordWinAPICore/hardware/HardwareFormatting.h"
#include "KswordWinAPICore/hardware/PerformanceSampler.h"
#include "KswordWinAPICore/hardware/BusTopology.h"
#include "KswordWinAPICore/hardware/UsbTopology.h"

#include "KswordWinAPICore/network/Connections.h"
#include "KswordWinAPICore/network/NetworkRate.h"
#include "KswordWinAPICore/network/Diagnostics.h"
#include "KswordWinAPICore/monitor/EtwEventModel.h"
#include "KswordWinAPICore/monitor/EtwFilterModel.h"
#include "KswordWinAPICore/monitor/PassiveEtwDrainBudget.h"

#include "KswordWinAPICore/system/ContextMenuScanner.h"
#include "KswordWinAPICore/system/EventLogReader.h"
#include "KswordWinAPICore/system/SystemTimeInfo.h"
#include "KswordWinAPICore/window/ClipboardCopy.h"
#include "KswordWinAPICore/window/WindowActions.h"
#include "KswordWinAPICore/window/WindowEnumerator.h"
#include "KswordWinAPICore/window/WindowFormatting.h"
#include "KswordWinAPICore/window/WindowHierarchy.h"
#include "KswordWinAPICore/window/WindowQueries.h"
