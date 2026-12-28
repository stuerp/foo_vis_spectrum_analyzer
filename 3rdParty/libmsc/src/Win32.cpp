
/** $VER: Win32.cpp (2026.12.28) P. Stuer - Win32 routines **/

#include "pch.h"

#include "Win32.h"
#include "RAII.h"

#include <windef.h>
#include <d2d1_2.h>

#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#include <shellscalingapi.h>

#include <cassert>

#pragma comment(lib, "comdlg32")
#pragma comment(lib, "shcore")      // GetDpiForMonitor()
#pragma comment(lib, "d2d1")        // D2D1CreateFactory()

namespace msc
{

/// <summary>
/// Converts a GUID to a wide string.
/// </summary>
std::wstring GUIDToWide(const GUID & id) noexcept
{
    OLECHAR Text[39] = { }; // {00000000-0000-0000-0000-000000000000}\0

    (void) ::StringFromGUID2(id, Text, (int) _countof(Text));

    return std::wstring(Text);
}

/// <summary>
/// Converts a wide string to a GUID.
/// </summary>
GUID WideToGUID(const std::wstring & text) noexcept
{
    GUID Id;

    HRESULT hResult = ::IIDFromString(text.c_str(), &Id);

    if (!SUCCEEDED(hResult))
        return GUID();

    return Id;
}

/// <summary>
/// Returns the fully-expanded file path of the specified file.
/// </summary>
std::wstring GetFullPath(const std::wstring & fileName) noexcept
{
    std::vector<wchar_t> Text(32768);

    const DWORD Length = ::SearchPathW(nullptr, fileName.c_str(), nullptr, (DWORD) Text.size(), Text.data(), nullptr);

    if ((Length == 0) || (Length >= Text.size()))
        return L"";

    return std::wstring(Text.data(), Length);
}

/// <summary>
/// Displays a dialog to select a file for opening.
/// </summary>
bool OpenFileDialog(HWND hParent, const std::vector<std::pair<std::wstring_view, std::wstring_view>> & filters, uint32_t selectedFilter, const std::wstring_view & defaultExtension, const std::wstring_view & title, const std::wstring_view & directoryPath, std::wstring & filePath) noexcept
{
    std::wstring FilterText;

    // Construct the filter text.
    {
        for (auto Filter : filters)
        {
            FilterText.append(Filter.first);
            FilterText.push_back('\0');
            FilterText.append(Filter.second);
            FilterText.push_back('\0');
        }

        FilterText.push_back('\0');
        FilterText.push_back('\0');
    }

    OPENFILENAMEW ofn =
    {
        .lStructSize     = sizeof(ofn),
        .hwndOwner       = hParent,
        .lpstrFilter     = FilterText.c_str(),
        .nFilterIndex    = (DWORD) selectedFilter,
        .lpstrFile       = (LPWSTR) filePath.data(),
        .nMaxFile        = (DWORD) filePath.capacity(),
        .lpstrInitialDir = directoryPath.data(),
        .lpstrTitle      = title.data(),
        .Flags           = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_LONGNAMES | OFN_EXPLORER | OFN_ENABLESIZING,
        .lpstrDefExt     = defaultExtension.data(),
    };

    if (!::GetOpenFileNameW(&ofn))
        return false;

    filePath = ofn.lpstrFile;

    return true;
}

/// <summary>
/// Gets the DPI setting of the specified window.
/// </summary>
UINT GetDPI(HWND hWnd) noexcept
{
    assert(hWnd);

    auto Module = module_t(L"user32.dll");

    {
        typedef UINT (WINAPI * GetDpiForWindow_t)(HWND hwnd);

        #pragma warning(disable: 4191) // 'type cast': unsafe conversion from 'FARPROC' to 'GetDPI::GetDpiForWindow_t'
        const auto GetDpiForWindow_ = (GetDpiForWindow_t) Module.GetFunctionAddress("GetDpiForWindow"); // Windows 10 or higher
        #pragma warning(default: 4191)

        if (GetDpiForWindow_ != nullptr)
        {
            UINT DPI = GetDpiForWindow_(hWnd);

        #if defined(_DEBUG)
            // Define DEBUG_DPI to test rendering at other DPI settings without changing the system.
//          #define DEBUG_DPI 96

            #if defined(DEBUG_DPI)
            DPI = DEBUG_DPI;
            #endif
        #endif

            return DPI;
        }
    }

    {
        HMONITOR Monitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);

        UINT DPIX, DPIY;

        if (SUCCEEDED(::GetDpiForMonitor(Monitor, MDT_EFFECTIVE_DPI, &DPIX, &DPIY)))
            return (UINT) DPIX;
    }

    {
        ComPtr<ID2D1Factory2> D2DFactory;

        D2D1_FACTORY_OPTIONS Options {};

    #ifdef _DEBUG
        Options.debugLevel = D2D1_DEBUG_LEVEL_INFORMATION;
    #endif

        HRESULT hr = ::D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, Options, D2DFactory.GetAddressOf());

        if (SUCCEEDED(hr))
        {
            FLOAT DPIX, DPIY;

            #pragma warning(disable: 4996) // 'ID2D1Factory::GetDesktopDpi': Deprecated.
            D2DFactory->GetDesktopDpi(&DPIX, &DPIY);
            #pragma warning(default: 4996)

            return (UINT) DPIX;
        }
    }

    return USER_DEFAULT_SCREEN_DPI;
}

/// <summary>
/// Gets the DPI setting for the monitor of the specified window.
/// </summary>
uint32_t GetMonitorDPI(HWND hWnd) noexcept
{
    if (hWnd == nullptr)
        return USER_DEFAULT_SCREEN_DPI;

    const HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);

    if (hMonitor == nullptr)
        return USER_DEFAULT_SCREEN_DPI;

    UINT DPIX = 0, DPIY = 0;

    HRESULT hr = ::GetDpiForMonitor(hMonitor, MDT_EFFECTIVE_DPI, &DPIX, &DPIY);

    return DPIX;
}

/// <summary>
/// Gets the scale for the monitor of the specified window.
/// </summary>
uint32_t GetMonitorScale(HWND hWnd) noexcept
{
    DEVICE_SCALE_FACTOR Scale = DEVICE_SCALE_FACTOR_INVALID;

    if (hWnd != nullptr)
    {
        const HMONITOR hMonitor = ::MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);

        if (hMonitor != nullptr)
        {
            const HRESULT hr = ::GetScaleFactorForMonitor(hMonitor, &Scale);

            if (FAILED(hr))
                Scale = DEVICE_SCALE_FACTOR_INVALID;
        }
    }

    return (uint32_t) Scale;
}

}
