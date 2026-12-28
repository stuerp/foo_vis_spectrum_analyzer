
/** $VER: Debug.cpp (2026.12.28) P. Stuer - Debug routines **/

#include "pch.h"

#include <ShellScalingApi.h>   // GetDpiForMonitor, MONITOR_DPI_TYPE

#include <format>
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <utility>

#include <io.h>        // _setmode
#include <fcntl.h>     // _O_U8TEXT / _O_U16TEXT

#pragma comment(lib, "shcore.lib")

namespace msc
{

namespace
{

const char * MonitorDPITypeToString(MONITOR_DPI_TYPE t)
{
    switch (t)
    {
        case MDT_EFFECTIVE_DPI: return "MDT_EFFECTIVE_DPI";
        case MDT_ANGULAR_DPI:   return "MDT_ANGULAR_DPI";
        case MDT_RAW_DPI:       return "MDT_RAW_DPI";
        default:                return "Unknown";
    }
}

std::string RectToString(const char * name, const RECT & r)
{
    return std::format("{}: {{{},{}}}-{{{},{}}} ({}x{})", name, r.left, r.top, r.right, r.bottom, (r.right - r.left), (r.bottom - r.top));
}

}

std::string DebugDPI(HWND hWnd) noexcept
{
    std::string Text;

    // Show which awareness context is currently active for this process/thread.
    {
        std::cout << "=== Process / Thread DPI Awareness ===\n";

        DPI_AWARENESS_CONTEXT Current = ::GetThreadDpiAwarenessContext(); // GetProcessDpiAwarenessContext is available only on newer SDKs; GetThreadDpiAwarenessContext is the portable choice here.

        const std::vector<std::pair<DPI_AWARENESS_CONTEXT, const char *>> AllContexts =
        {
            { DPI_AWARENESS_CONTEXT_UNAWARE,              "DPI_AWARENESS_CONTEXT_UNAWARE" },
            { DPI_AWARENESS_CONTEXT_SYSTEM_AWARE,         "DPI_AWARENESS_CONTEXT_SYSTEM_AWARE" },
            { DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE,    "DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE" },
            { DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2, "DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2" },
            { DPI_AWARENESS_CONTEXT_UNAWARE_GDISCALED,    "DPI_AWARENESS_CONTEXT_UNAWARE_GDISCALED" },
        };

        Text = "Unknown";

        for (const auto & [Context, Name] : AllContexts)
        {
            if (::AreDpiAwarenessContextsEqual(Current, Context))
            {
                Text = Name;
                break;
            }
        }
    }

    HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);

    if (hMonitor)
    {
        MONITORINFOEXW mi { { .cbSize = sizeof(mi) } };

        if (::GetMonitorInfoW(hMonitor, &mi))
        {
            Text.append(std::format(", Device \"{}\"", msc::WideToUTF8(mi.szDevice)));
            Text.append(std::format(", Handle 0x{:08X}", (uintptr_t) hMonitor));
            Text.append(std::format(", Primary: {}\n", ((mi.dwFlags & MONITORINFOF_PRIMARY) ? "yes" : "no")));

            Text.append(std::format("{}\n", RectToString("Monitor area", mi.rcMonitor)));
            Text.append(std::format("{}\n", RectToString("Work area", mi.rcWork)));
        }

        {
            const MONITOR_DPI_TYPE DPITypes[] =
            {
                MDT_EFFECTIVE_DPI,
                MDT_ANGULAR_DPI,
                MDT_RAW_DPI
            };

            for (MONITOR_DPI_TYPE dt : DPITypes)
            {
                UINT DPIX = 0, DPIY = 0;

                HRESULT hr = ::GetDpiForMonitor(hMonitor, dt, &DPIX, &DPIY);

                if (SUCCEEDED(hr))
                    Text.append(std::format("{:20}: DPIX={} DPIY={} (Scale ≈ {:5.2f}x)\n", MonitorDPITypeToString(dt), DPIX, DPIY, (DPIX / 96.0)));
                else
                    Text.append(std::format("{:20}: 0x{:08X}\n", MonitorDPITypeToString(dt), hr));
            }
        }
    }

    {
        Text.append(std::format("GetDpiForSystem(): {}\n", ::GetDpiForSystem()));
        Text.append(std::format("GetDeviceCaps(LOGPIXELSX): {}\n", ::GetDeviceCaps(GetDC(nullptr), LOGPIXELSX)));

        // GetProcessDpiAwareness (older ShellScalingApi)
        PROCESS_DPI_AWARENESS pda { };

        if (SUCCEEDED(::GetProcessDpiAwareness(nullptr, &pda)))
        {
            const char * Names[] =
            {
                "PROCESS_DPI_UNAWARE",
                "PROCESS_SYSTEM_DPI_AWARE",
                "PROCESS_PER_MONITOR_DPI_AWARE"
            };

            Text.append(std::format("GetProcessDpiAwareness(): {}\n", (pda >= 0 && pda <= 2 ? Names[pda] : "unknown")));
        }
    }

    return Text;
}

}
