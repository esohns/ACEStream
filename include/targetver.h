#pragma once

// If you wish to build your application for a previous Windows platform, include WinSDKVer.h and
// set the _WIN32_WINNT macro to the platform you wish to support before including SDKDDKVer.h.
#include "winsdkver.h"

#if defined (WINVER) || defined (_WIN32_WINNT) || defined (NTDDI_VERSION)
#pragma message ("target platform set externally")
#else
#define WINVER 0x0602 // Windows 8
#define _WIN32_WINNT 0x0602
#define NTDDI_VERSION 0x06020000 // Windows 8
//#pragma message ("setting target platform to Windows 8")
#endif // WINVER || _WIN32_WINNT || NTDDI_VERSION

// Including SDKDDKVer.h defines the highest available Windows platform.
#include "sdkddkver.h"
