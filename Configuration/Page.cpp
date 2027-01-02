
/** $VER: Page.cpp (2027.01.02) P. Stuer - Implements the configuration page base class. **/

#include "pch.h"

#include "Page.h"

#include "Theme.h"

#include <Toggle.h>

/// <summary>
/// Initialize the dialog.
/// </summary>
BOOL page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    auto dp = (const dialog_parameters_t *) lParam;

    _hParent = dp->_hWnd;
    _State = dp->_State;

    _Theme.Initialize(_DarkMode);

    // Create the tooltip control.
    _ToolTipControl.Create(m_hWnd, nullptr, nullptr, TTS_ALWAYSTIP | TTS_NOANIMATE);

    if (_ToolTipControl.IsWindow())
    {
        _ToolTipControl.SetMaxTipWidth(200);
        ::SetWindowTheme(_ToolTipControl, _DarkMode ? L"DarkMode_Explorer" : nullptr, nullptr);
    }

    _DarkMode.AddDialogWithControls(*this);

    return TRUE;
}

/// <summary>
/// Sent to a window when the window is about to be hidden or shown.
/// </summary>
void page_t::OnShowWindow(BOOL isBeingShown, INT status) noexcept
{
    if (!isBeingShown)
        return;

    auto Scope = msc::toggle_t(_IsInitializing, true);

    InitializeControls();
}

/// <summary>
/// Returns a brush that the system uses to draw the dialog background. For layout debugging purposes.
/// </summary>
HBRUSH page_t::OnCtlColorDlg(HDC, HWND) const noexcept
{
#if defined(_DEBUG)
    return ::CreateSolidBrush(RGB(248, 248, 248));
#else
    return FALSE;
#endif
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void page_t::OnEditChange(UINT code, int id, CWindow w) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    // Keep incomplete input in the edit control until it loses focus.
    _DirtyEdits.insert(w);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void page_t::OnEditLostFocus(UINT code, int id, CWindow w) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    CommitEdit(w, id);
}

/// <summary>
/// Sent when a window is being destroyed after the window is removed from the screen.
/// </summary>
void page_t::OnDestroy() noexcept
{
}

/// <summary>
/// Handles the UM_CONFIGURATION_CHANGED message.
/// </summary>
LRESULT page_t::OnConfigurationChanged(UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    switch (wParam)
    {
        case CC_PRESET_LOADED:
        {
            auto Scope = msc::toggle_t(_IsInitializing, true);

            InitializeControls();
            break;
        }

        case CC_COLORS:
        {
            _Theme.Initialize(_DarkMode);

            ::SetWindowTheme(_ToolTipControl, _DarkMode ? L"DarkMode_Explorer" : nullptr, nullptr);
            break;
        }
    }

    return 0;
}

/// <summary>
/// Initializes a number edit control.
/// </summary>
void page_t::InitializeNumericEdit(int id, int64_t value) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(GetDlgItem(id));

    _NumericEdits.push_back(ne);

    SetNumericEdit(id, value);
}

/// <summary>
/// Initializes a number edit control.
/// </summary>
void page_t::InitializeNumericEdit(HWND hWnd, int64_t value) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(hWnd);

    _NumericEdits.push_back(ne);

    SetNumericEdit(hWnd, value);
}

/// <summary>
/// Initializes a number edit control.
/// </summary>
void page_t::InitializeNumericEdit(int id, double value, unsigned width, unsigned precision) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(GetDlgItem(id));

    _NumericEdits.push_back(ne);

    SetNumericEdit(id, value, width, precision);
}

/// <summary>
/// Initializes a number edit control.
/// </summary>
void page_t::InitializeNumericEdit(HWND hWnd, double value, unsigned width, unsigned precision) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(hWnd);

    _NumericEdits.push_back(ne);

    SetNumericEdit(hWnd, value, width, precision);
}

/// <summary>
/// Initializes a note edit control.
/// </summary>
void page_t::InitializeNoteEdit(int id, uint32_t value) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(GetDlgItem(id));

    _NumericEdits.push_back(ne);

    SetNote(id, value);
}

/// <summary>
/// Initializes a note edit control.
/// </summary>
void page_t::InitializeNoteEdit(HWND hWnd, uint32_t value) noexcept
{
    auto ne = std::make_shared<numeric_edit_t>();

    ne->Initialize(hWnd);

    _NumericEdits.push_back(ne);

    SetNote(hWnd, value);
}

/// <summary>
/// Initializes a note edit control.
/// </summary>
void page_t::InitializeSpinControl(int id, int value, int minimum, int maximum, UDACCEL * accelerators, size_t acceleratorCount) noexcept
{
    auto w = CUpDownCtrl(GetDlgItem(id));

    w.SetRange32(minimum, maximum);
    w.SetPos32(value);

    if ((accelerators != nullptr) && (acceleratorCount != 0))
        w.SetAccel((int) acceleratorCount, accelerators);
}

/// <summary>
/// Initializes a note edit control.
/// </summary>
void page_t::InitializeSpinControl(HWND hWnd, int value, int minimum, int maximum, UDACCEL * accelerators, size_t acceleratorCount) noexcept
{
    auto w = CUpDownCtrl(hWnd);

    w.SetRange32(minimum, maximum);
    w.SetPos32(value);

    if ((accelerators != nullptr) && (acceleratorCount != 0))
        w.SetAccel((int) acceleratorCount, accelerators);
}

/// <summary>
/// Sets the display value of an integer number.
/// </summary>
void page_t::SetNumericEdit(int id, int64_t value) noexcept
{
    CEdit Edit(GetDlgItem(id));

    const auto CaretIndex = Edit.GetCaretIndex();

    Edit.SetWindowTextW(pfc::wideFromUTF8(pfc::format_int(value)));

    Edit.SetCaretIndex(CaretIndex); // Restore the caret index.
}

/// <summary>
/// Sets the display value of an integer number.
/// </summary>
void page_t::SetNumericEdit(HWND hWnd, int64_t value) noexcept
{
    CEdit Edit(hWnd);

    const auto CaretIndex = Edit.GetCaretIndex();

    Edit.SetWindowTextW(pfc::wideFromUTF8(pfc::format_int(value)));

    Edit.SetCaretIndex(CaretIndex); // Restore the caret index.
}

/// <summary>
/// Sets the display value of a real number.
/// </summary>
void page_t::SetNumericEdit(int id, double value, unsigned width, unsigned precision) noexcept
{
    CEdit Edit(GetDlgItem(id));

    const auto CaretIndex = Edit.GetCaretIndex();

    Edit.SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(value, width, precision)));

    Edit.SetCaretIndex(CaretIndex); // Restore the caret index.
}

/// <summary>
/// Sets the display value of a real number.
/// </summary>
void page_t::SetNumericEdit(HWND hWnd, double value, unsigned width, unsigned precision) noexcept
{
    CEdit Edit(hWnd);

    const auto CaretIndex = Edit.GetCaretIndex();

    Edit.SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(value, width, precision)));

    Edit.SetCaretIndex(CaretIndex); // Restore the caret index.
}

/// <summary>
/// Sets the display value of a note number.
/// </summary>
void page_t::SetNote(int id, uint32_t noteNumber) noexcept
{
    static const WCHAR * Notes[] = { L"C%d", L"C#%d", L"D%d", L"D#%d", L"E%d", L"F%d", L"F#%d", L"G%d", L"G#%d", L"A%d", L"A#%d", L"B%d" };

    WCHAR Text[16] = { };

    const size_t NoteIndex = (size_t) (noteNumber % 12);
    const int Octave = (int) (noteNumber / 12);

    ::StringCchPrintfW(Text, _countof(Text), Notes[NoteIndex], Octave);

    SetDlgItemTextW(id, Text);
}

/// <summary>
/// Sets the display value of a note number.
/// </summary>
void page_t::SetNote(HWND hWnd, uint32_t noteNumber) noexcept
{
    static const WCHAR * Notes[] = { L"C%d", L"C#%d", L"D%d", L"D#%d", L"E%d", L"F%d", L"F#%d", L"G%d", L"G#%d", L"A%d", L"A#%d", L"B%d" };

    WCHAR Text[16] = { };

    const size_t NoteIndex = (size_t) (noteNumber % 12);
    const int Octave = (int) (noteNumber / 12);

    ::StringCchPrintfW(Text, _countof(Text), Notes[NoteIndex], Octave);

    ::SetWindowTextW(hWnd, Text);
}

/// <summary>
/// Validates and updates the notification from the up-down control.
/// </summary>
int page_t::ClampNewSpinPosition(LPNMUPDOWN nmud, int minValue, int maxValue) noexcept
{
    if ((nmud->iPos + nmud->iDelta) < minValue)
    {
        nmud->iPos   = minValue;
        nmud->iDelta = 0;
    }
    else
    if ((nmud->iPos + nmud->iDelta) > maxValue)
    {
        nmud->iPos   = maxValue;
        nmud->iDelta = 0;
    }

    return nmud->iPos + nmud->iDelta;
}

/// <summary>
/// Validates and updates the notification from the up-down control.
/// </summary>
double page_t::ClampNewSpinPosition(LPNMUPDOWN nmud, double minValue, double maxValue, double scaleFactor) noexcept
{
    if ((nmud->iPos + nmud->iDelta) / scaleFactor < minValue)
    {
        nmud->iPos   = (int) (minValue * scaleFactor);
        nmud->iDelta = 0;
    }
    else
    if ((nmud->iPos + nmud->iDelta) / scaleFactor > maxValue)
    {
        nmud->iPos   = (int) (maxValue * scaleFactor);
        nmud->iDelta = 0;
    }

    return (double) (nmud->iPos + nmud->iDelta) / scaleFactor;
}

/// <summary>
/// Parses the input text into an integer or a real number.
/// </summary>
page_t::NumericValue page_t::ParseNumericValue(WCHAR * text, NumericType type) noexcept
{
    NumericValue Result;

    if ((type == NumericType::Unknown) || (text == nullptr))
        return Result;

    static const numeric_locale_t Locale;

    if (Locale.Value == nullptr)
        return Result;

    // Accept either decimal separator without changing the displayed format.
    if ((type == NumericType::Real) && (::wcschr(text, L',') != nullptr) && (::wcschr(text, L'.') == nullptr))
    {
        for (auto * Character = text; *Character != L'\0'; ++Character)
        {
            if (*Character == L',')
                *Character = L'.';
        }
    }

    errno = 0;

    wchar_t * End = nullptr;

    switch (type)
    {
        case NumericType::Integer:
        {
            Result.Integer = ::_wcstoi64_l(text, &End, 10, Locale.Value);
            break;
        }

        case NumericType::Real:
        {
            Result.Real = ::_wcstod_l(text, &End, Locale.Value);
            break;
        }

        default:
        case NumericType::Unknown:
            return Result;
    }

    while ((End != nullptr) && ((*End == L' ') || (*End == L'\t')))
        ++End;

    Result.IsValid = (End != text) && (End != nullptr) && (*End == L'\0') && (errno != ERANGE) && ((type == NumericType::Integer) || std::isfinite(Result.Real));

    return Result;
}

/// <summary>
/// Terminates the controls of the dialog.
/// </summary>
void page_t::TerminateControls() noexcept
{
    _DirtyEdits.clear();

    for (auto & Iter : _NumericEdits)
        Iter->Terminate();

    _NumericEdits.clear();
}

/// <summary>
/// Notifies the UI thread of the changed settings.
/// </summary>
void page_t::NotifyParent(ConfigurationChanges settings) const noexcept
{
    if (_IsInitializing)
        return;

    // Clearing the active preset name signals that the current state is no longer the same as the serialized version.
    _State->ActivePresetName.clear();

    Log.AtDebug().Write(STR_COMPONENT_BASENAME " configuration dialog notified parent of configuration change (%08X).", (uint32_t) settings);

    ::PostMessageW(_hParent, UM_CONFIGURATION_CHANGED, (WPARAM) settings, 0);
}
