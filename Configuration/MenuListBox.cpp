
/** $VER: MenuListBox.cpp (2026.12.27) P. Stuer - Implements a list box acts like a menu using WTL. **/

#include "pch.h"

#include "MenuListBox.h"
#include "Theme.h"

#pragma hdrstop

/// <summary>
/// Initializes the control.
/// </summary>
void menu_list_box_t::Initialize(HWND hWnd) noexcept
{
    if (_IsSubclassed)
        return;

    ATLASSERT(::IsWindow(hWnd));

    _IsSubclassed = SubclassWindow(hWnd);
    _DPI = msc::GetDPI(hWnd);
}

/// <summary>
/// Terminates the control.
/// </summary>
/// <remarks>This is necessary to release the DirectX resources in case the control gets recreated later on.</remarks>
void menu_list_box_t::Terminate() noexcept
{
    if (!_IsSubclassed)
        return;

    if (IsWindow())
        UnsubclassWindow(TRUE);

    _IsSubclassed = false;
}

/// <summary>
/// Draws an item.
/// </summary>
void menu_list_box_t::DrawItem(LPDRAWITEMSTRUCT dis) noexcept
{
    if (dis->itemID == (UINT) -1)
        return;

    HDC hDC = dis->hDC;

    CRect ri = dis->rcItem;

    // Draw the background.
    {
        const COLORREF Color = _Theme.GetSysColor((dis->itemState & ODS_SELECTED) ? COLOR_HIGHLIGHT : COLOR_WINDOW);

        HBRUSH hBrush = ::CreateSolidBrush(Color);

        if (hBrush != nullptr)
        {
            ::FillRect(hDC, &dis->rcItem, hBrush);

            ::DeleteObject(hBrush);
        }
    }

    // Draw the foreground.
    {
        const COLORREF Color = _Theme.GetSysColor((dis->itemState & ODS_SELECTED) ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT);

        const COLORREF OldColor = ::SetTextColor(hDC, Color);

        const int OldBkMode = ::SetBkMode(hDC, TRANSPARENT);

        {
            CString Text;

            GetText((int) dis->itemID, Text);

            const int Padding = (int) ::MulDiv(4, (int) _DPI, USER_DEFAULT_SCREEN_DPI);

            ::InflateRect(&ri, -Padding, -Padding);

            ::DrawTextW(hDC, Text, Text.GetLength(), &ri, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        }

        ::SetBkMode(hDC, OldBkMode);

        ::SetTextColor(hDC, OldColor);
    }

    // Draw the focus rectangle.
    if (dis->itemState & ODS_FOCUS)
        ::DrawFocusRect(hDC, &dis->rcItem);
}

/// <summary>
/// Measures the size of an item.
/// </summary>
void menu_list_box_t::MeasureItem(LPMEASUREITEMSTRUCT mis) noexcept
{
    mis->itemHeight = (UINT) ::MulDiv(32, (int) _DPI, USER_DEFAULT_SCREEN_DPI);
}
