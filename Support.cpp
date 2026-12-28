
/** $VER: Support.cpp (2026.12.26) P. Stuer **/

#include "pch.h"

#include "Support.h"
#include "CustomTitleformatHook.h"
#include "Log.h"

#include <Windows.h>
#include <windef.h>
#include <d2d1_2.h>

#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

#include <shellscalingapi.h>

#include <SDK/service.h>
#include <SDK/titleformat.h>
#include <SDK/titleformat_object.h>

#pragma comment(lib, "shcore")

#pragma hdrstop

/// <summary>
/// Initialize our DPI awareness.
/// </summary>
HRESULT InitializeDpiAwareness() noexcept
{
    return ::SetProcessDpiAwareness(PROCESS_PER_MONITOR_DPI_AWARE); // Stick with Windows 8.1 for now.
}

/// <summary>
/// Evaluates a foobar2000 Title Format script.
/// </summary>
HRESULT EvaluateTitleFormatScript(const std::wstring & script, pfc::string & result) noexcept
{
    service_ptr_t<titleformat_object> tfo;

    static_api_ptr_t<titleformat_compiler>()->compile_safe_ex(tfo, pfc::utf8FromWide(script.c_str()));

    if (!tfo.is_valid())
        return S_FALSE;

    custom_titleformat_hook_t Hook;

    tfo->run(&Hook, result, nullptr);

    return S_OK;
}
