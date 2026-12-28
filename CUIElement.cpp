
/** $VER: CUIElement.cpp (2026.12.28) P. Stuer **/

#include "pch.h"

#include "CUIElement.h"
#include "CUIColorClient.h"

#include "Color.h"

#include "MemoryStream.h"

#pragma hdrstop

namespace uie
{

/// <summary>
/// Initializes a new instance.
/// </summary>
cui_element_t::cui_element_t()
{
    _IsVisible = true; // CUI does send notifications.

    _UIState.IsDUI = false;

    GetColors();
}

/// <summary>
/// Creates or transfers the window.
/// </summary>
HWND cui_element_t::create_or_transfer_window(HWND hParent, const window_host_ptr & newHost, const ui_helpers::window_position_t & position)
{
    static constexpr GUID JSplitterHost = { 0x4cd6d8a3, 0xf5d8, 0x4981, { 0x90, 0x0a, 0x54, 0x30, 0x13, 0x8c, 0xf4, 0x5b } };

    if (!::IsWindow(hParent) || !newHost.is_valid())
        return nullptr;

    if (_FullScreen.IsActive)
    {
        ToggleFullScreen();

        if (_FullScreen.IsActive)
            return nullptr;
    }

    if (*this == nullptr)
    {
        CRect r;

        position.convert_to_rect(r);

        if (Create(hParent, r, 0, WS_CHILD, 0) == nullptr)
            return nullptr;
    }
    else
    {
        const HWND hOldParent = ::GetParent(m_hWnd);
        const BOOL WasVisible = ::IsWindowVisible(m_hWnd);

        ShowWindow(SW_HIDE);

        ::SetLastError(ERROR_SUCCESS);

        if ((::SetParent(m_hWnd, hParent) == nullptr) && (::GetLastError() != ERROR_SUCCESS))
        {
            if (WasVisible)
                ShowWindow(SW_SHOW);

            return nullptr;
        }

        if (!SetWindowPos(NULL, position.x, position.y, (int) position.cx, (int) position.cy, (UINT) (SWP_NOZORDER | (WasVisible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW))))
        {
            ::SetParent(m_hWnd, hOldParent);

            if (WasVisible)
                ShowWindow(SW_SHOW);

            return nullptr;
        }

        if (_Host.is_valid())
            _Host->relinquish_ownership(*this);
    }

    _hParent = hParent;
    _Host    = newHost;

    _IsJSplitter = (newHost->get_host_guid() == JSplitterHost);

    if (!_IsColorClientRegistered)
    {
        cui_color_client_t::Register(this);

        _IsColorClientRegistered = true;
    }

    Invalidate(TRUE);

    return *this;
}

/// <summary>
/// Destroys the window.
/// </summary>
void cui_element_t::destroy_window()
{
    if (_IsColorClientRegistered)
    {
        cui_color_client_t::Unregister(this);

        _IsColorClientRegistered = false;
    }

    if (::IsWindow(m_hWnd))
        ::DestroyWindow(m_hWnd);

    _Host.release();
    _hParent = nullptr;

    _FullScreen.IsActive = false;
}

/// <summary>
/// Sets an instance of the configuration data.
/// </summary>
void cui_element_t::set_config(stream_reader * stream, size_t size, abort_callback & abortHandler)
{
    std::vector<uint8_t> Config(size);

    stream->read(Config.data(), size, abortHandler);

    // Try to read the data as JSON first. (v0.11.0.0 and later)
    try
    {
        _UIState.FromJSON((const char *) Config.data(), Config.size());
    }
    catch (...)
    {
        service_ptr_t<file> Stream;

        try
        {
            Stream = fb2k::service_new<memory_stream_t>(Config.data(), Config.size());

            _UIState.Read(Stream.get_ptr(), size, abortHandler);
        }
        catch (const exception_io & e)
        {
            Log.AtError().Write(STR_COMPONENT_BASENAME " failed to deserialize configuration to binary stream. Error: ", e.what());
        }
    }
}

/// <summary>
/// Gets an instance of the configuration data.
/// </summary>
void cui_element_t::get_config(stream_writer * stream, abort_callback & abortHandler) const
{
    // Try to write the data as JSON first. (v0.11.0.0 and later)
    try
    {
        std::string Config = _UIState.ToJSON(false).dump(-1);

        stream->write_string_raw(Config.c_str(), abortHandler);
    }
    catch (const std::exception & e)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to serialize configuration to JSON, falling back to binary stream. Error: ", e.what());

        // Try to write the data as a binary stream. (Legacy)
        _UIState.Write(stream, abortHandler);
    }
}

/// <summary>
/// Toggles full screen mode.
/// </summary>
void cui_element_t::ToggleFullScreen() noexcept
{
    msc::lock_t Lock(_CriticalSection);

    if (!::IsWindow(m_hWnd) || !::IsWindow(_hParent))
        return;

    const HWND hOldParent   = ::GetParent(m_hWnd);
    const LONG_PTR OldStyle = ::GetWindowLongPtrW(m_hWnd, GWL_STYLE);

    CRect OldRect;

    GetWindowRect(&OldRect);

    const BOOL WasVisible = ::IsWindowVisible(m_hWnd);

    if (!_FullScreen.IsActive)
    {
        HMONITOR hMonitor = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);

        if (hMonitor == NULL)
            return;

        MONITORINFOEXW mix = { { sizeof(mix) } };

        if (!::GetMonitorInfoW(hMonitor, &mix))
            return;

        CRect WindowedRect = OldRect;

        CWindow(_hParent).ScreenToClient(&WindowedRect);

        ShowWindow(SW_HIDE);

        ::SetLastError(ERROR_SUCCESS);

        if ((::SetParent(m_hWnd, ::GetDesktopWindow()) == NULL) && (::GetLastError() != ERROR_SUCCESS))
        {
            if (WasVisible)
                ShowWindow(SW_SHOW);

            return;
        }

        ::SetLastError(ERROR_SUCCESS);

        const LONG_PTR Style = ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, (OldStyle & (LONG_PTR) ~WS_CHILD) | (LONG_PTR) WS_POPUP);

        if ((Style == 0) && (::GetLastError() != ERROR_SUCCESS))
        {
            ::SetParent(m_hWnd, hOldParent);

            if (WasVisible)
                ShowWindow(SW_SHOW);

            return;
        }

        if (!SetWindowPos(HWND_TOP, &mix.rcMonitor, SWP_FRAMECHANGED | SWP_SHOWWINDOW))
        {
            ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, OldStyle);
            ::SetParent(m_hWnd, hOldParent);

            SetWindowPos(NULL, &WindowedRect, (UINT) (SWP_FRAMECHANGED | SWP_NOZORDER | (WasVisible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW)));

            return;
        }

        _OldRect = WindowedRect;

        _Host->relinquish_ownership(NULL);
        _FullScreen.IsActive = true;
    }
    else
    {
        ShowWindow(SW_HIDE);

        ::SetLastError(ERROR_SUCCESS);

        if ((::SetParent(m_hWnd, _hParent) == NULL) && (::GetLastError() != ERROR_SUCCESS))
        {
            if (WasVisible)
                ShowWindow(SW_SHOW);

            return;
        }

        ::SetLastError(ERROR_SUCCESS);

        const LONG_PTR Style = ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, (OldStyle & (LONG_PTR) ~WS_POPUP) | (LONG_PTR) WS_CHILD);

        if ((Style == 0) && (::GetLastError() != ERROR_SUCCESS))
        {
            ::SetParent(m_hWnd, hOldParent);

            if (WasVisible)
                ShowWindow(SW_SHOW);

            return;
        }

        if (!SetWindowPos(NULL, &_OldRect, SWP_FRAMECHANGED | SWP_NOZORDER | SWP_SHOWWINDOW))
        {
            ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, OldStyle);
            ::SetParent(m_hWnd, hOldParent);

            SetWindowPos(NULL, &OldRect, (UINT) (SWP_FRAMECHANGED | SWP_NOZORDER | (WasVisible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW)));

            return;
        }

        _Host->relinquish_ownership(_hParent);
        _FullScreen.IsActive = false;
    }

    UpdateState(ConfigurationChanges::All);
}

/// <summary>
/// Gets the user interface colors.
/// </summary>
void cui_element_t::GetColors() noexcept
{
    cui::colours::helper Helper(pfc::guid_null);

    _UIState._UserInterfaceColors.clear();

    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_text)));
    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_selection_text)));
    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_inactive_selection_text)));

    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_background)));
    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_selection_background)));
    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_inactive_selection_background)));

    _UIState._UserInterfaceColors.push_back(color_t::ToD2D1_COLOR_F(Helper.get_colour(cui::colours::colour_active_item_frame)));
}

static uie::window_factory<cui_element_t> _WindowFactory;

}
