
/** $VER: DXGI.cpp (2026.12.25) P. Stuer **/

#include "pch.h"

#include "DXGI.h"

#pragma comment(lib, "dxgi")

#pragma hdrstop

ComPtr<DXGIFactory::Interface> DXGIFactory::_Factory;
int64_t DXGIFactory::_ReferenceCount = 0;
bool DXGIFactory::_SupportsFlip = true;
bool DXGIFactory::_SupportsHDR = true;
bool DXGIFactory::_AllowTearing = true;

HRESULT DXGIFactory::Initialize() noexcept
{
    std::lock_guard Lock(_Mutex);

    HRESULT hr = E_FAIL;

    ++_ReferenceCount;

    if (_Factory)
        return S_OK;

    {
        #if defined(_DEBUG)
            constexpr UINT Flags = DXGI_CREATE_FACTORY_DEBUG;
        #else
            constexpr UINT Flags = 0;
        #endif

        hr = ::CreateDXGIFactory2(Flags, IID_PPV_ARGS(_Factory.GetAddressOf()));

        if (FAILED(hr))
            return hr;
    }

    // Is Flip supported by this OS?
    if (_SupportsFlip)
    {
        ComPtr<IDXGIFactory4> Factory4;

        _SupportsFlip = SUCCEEDED(_Factory.As(&Factory4));
    }

    // Is HDR supported by this OS?
    if (_SupportsHDR)
    {
        ComPtr<IDXGIFactory5> Factory5;

        _SupportsHDR = SUCCEEDED(_Factory.As(&Factory5));
    }

    // Is tearing supported for fullscreen borderless windows?
    if (_AllowTearing)
    {
        ComPtr<IDXGIFactory5> Factory5;

        if (SUCCEEDED(_Factory.As(&Factory5)))
        {
            BOOL IsFeatureSupported = FALSE;

            hr = Factory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &IsFeatureSupported, sizeof(IsFeatureSupported));

            if (FAILED(hr) || !IsFeatureSupported)
                _AllowTearing = false;
        }
    }

    return hr;
}

void DXGIFactory::Terminate() noexcept
{
    std::lock_guard Lock(_Mutex);

    --_ReferenceCount;

    if (_ReferenceCount == 0)
        _Factory.Reset();
}

/// <summary>
/// Gets the refresh rate of the current display.
/// </summary>
HRESULT DXGI::GetRefreshRate(IDXGIDevice1 * dxgiDevice, double & refreshRate) noexcept
{
    refreshRate = 0.;

    if (dxgiDevice == nullptr)
        return E_POINTER;

    // Get the current desktop resolution for mode matching.
    DEVMODE DisplaySettings = { .dmSize = sizeof(DEVMODE) };

    if (!::EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &DisplaySettings))
        return HRESULT_FROM_WIN32(::GetLastError());

    ComPtr<IDXGIAdapter> DXGIAdapter;

    HRESULT hr = dxgiDevice->GetAdapter(DXGIAdapter.GetAddressOf());

    if (FAILED(hr))
        return hr;

    ComPtr<IDXGIOutput> DXGIOutput;

    // Primary output (index 0)
    hr = DXGIAdapter->EnumOutputs(0, DXGIOutput.GetAddressOf());

    if (FAILED(hr))
        return hr;

    // Find the closest matching mode (includes current refresh rate).
    const DXGI_MODE_DESC TargetMode =
    {
        .Width            = DisplaySettings.dmPelsWidth,
        .Height           = DisplaySettings.dmPelsHeight,
        .Format           = DXGI_FORMAT_R8G8B8A8_UNORM,  // Common format
        .ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED,
        .Scaling          = DXGI_MODE_SCALING_UNSPECIFIED
    };

    DXGI_MODE_DESC MatchedMode = { };

    hr = DXGIOutput->FindClosestMatchingMode(&TargetMode, &MatchedMode, nullptr);

    if (SUCCEEDED(hr))
    {
        refreshRate = (double) MatchedMode.RefreshRate.Numerator / MatchedMode.RefreshRate.Denominator;

        return hr;
    }

    // Fallback: Enumerate all modes and return the refresh rate of the first exact resolution match.

    const UINT Flags = 0;  // Use 0 for current mode matching
    UINT ModeCount = 0;

    hr = DXGIOutput->GetDisplayModeList(DXGI_FORMAT_R8G8B8A8_UNORM, Flags, &ModeCount, nullptr);

    if (FAILED(hr) || (ModeCount == 0))
        return hr;

    std::vector<DXGI_MODE_DESC> Modes(ModeCount);

    hr = DXGIOutput->GetDisplayModeList(DXGI_FORMAT_R8G8B8A8_UNORM, Flags, &ModeCount, Modes.data());

    if (FAILED(hr))
        return hr;

    for (const auto & Mode : Modes)
    {
        if (Mode.Width == TargetMode.Width && Mode.Height == TargetMode.Height)
        {
            refreshRate = (double) Mode.RefreshRate.Numerator / Mode.RefreshRate.Denominator;
            break;
        }
    }

    return hr;
}
