
/** $VER: CUIElement.cpp (2026.12.26) P. Stuer **/

#include "pch.h"

#include "CUIElement.h"
#include "CUIColorClient.h"

#include "Color.h"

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
/// Destroys this instance.
/// </summary>
cui_element_t::~cui_element_t() noexcept
{
}

/// <summary>
/// Creates or transfers the window.
/// </summary>
HWND cui_element_t::create_or_transfer_window(HWND hParent, const window_host_ptr & newHost, const ui_helpers::window_position_t & position)
{
    static constexpr GUID JSplitterHost = { 0x4cd6d8a3, 0xf5d8, 0x4981, { 0x90, 0x0a, 0x54, 0x30, 0x13, 0x8c, 0xf4, 0x5b } };

    _IsJSplitter = (newHost->get_host_guid() == JSplitterHost);

    if (*this == nullptr)
    {
        _Host = newHost;

        CRect r;

        position.convert_to_rect(r);

        Create(hParent, r, 0, WS_CHILD, 0);

        _hParent = hParent;
    }
    else
    {
        ShowWindow(SW_HIDE);
        SetParent(hParent);

        _Host->relinquish_ownership(*this);
        _Host = newHost;

        SetWindowPos(NULL, position.x, position.y, (int) position.cx, (int) position.cy, SWP_NOZORDER);

        Invalidate(TRUE);
    }

    cui_color_client_t::Register(this);

    return *this;
}

/// <summary>
/// Destroys the window.
/// </summary>
void cui_element_t::destroy_window()
{
    cui_color_client_t::Unregister(this);

    ::DestroyWindow(*this);

    _Host.release();
}

/// <summary>
/// Toggles full screen mode.
/// </summary>
void cui_element_t::ToggleFullScreen() noexcept
{
    msc::lock_t Lock(_CriticalSection);

    if (!_FullScreen.IsActive)
    {
        HMONITOR hMonitor = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);

        if (hMonitor != NULL)
        {
            MONITORINFOEXW mix = { { sizeof(mix) } };

            if (::GetMonitorInfoW(hMonitor, &mix))
            {
                GetWindowRect(&_OldRect);

                CWindow(_hParent).ScreenToClient(&_OldRect);

                ShowWindow(SW_HIDE);
                SetParent(::GetDesktopWindow());

                LONG_PTR Style = ::GetWindowLongPtrW(m_hWnd, GWL_STYLE);

                ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, (Style & (LONG_PTR) ~WS_CHILD) | (LONG_PTR) WS_POPUP);

                SetWindowPos(HWND_TOP, &mix.rcWork, SWP_ASYNCWINDOWPOS | SWP_NOZORDER | SWP_SHOWWINDOW);

                _Host->relinquish_ownership(nullptr);

                UpdateState(ConfigurationChanges::All);

                _FullScreen.IsActive = true;
            }
        }
    }
    else
    {
        ShowWindow(SW_HIDE);
        SetParent(_hParent);

        LONG_PTR Style = ::GetWindowLongPtrW(m_hWnd, GWL_STYLE);

        ::SetWindowLongPtrW(m_hWnd, GWL_STYLE, (Style & (LONG_PTR) ~WS_POPUP) | (LONG_PTR) WS_CHILD);

        SetWindowPos(NULL, &_OldRect, SWP_ASYNCWINDOWPOS | SWP_NOZORDER | SWP_SHOWWINDOW);

        _Host->relinquish_ownership(_hParent);

        UpdateState(ConfigurationChanges::All);

        _FullScreen.IsActive = false;
    }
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
