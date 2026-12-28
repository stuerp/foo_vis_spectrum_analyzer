
/** $VER: UIElement.cpp (2026.12.27) P. Stuer - UIElement methods that run on the UI thread. **/

#include "pch.h"

#include "UIElement.h"

#include "Support.h"
#include "Log.h"

#include "Color.h"
#include "PresetManager.h"
#include "CustomTitleFormatHook.h"

#include <Constants.h>

#pragma hdrstop

#ifdef _DEBUG
extern void RunTests();
#endif

#pragma region User Interface

uielement_t::~uielement_t() noexcept
{
    RestoreDetachedWindow();
}

/// <summary>
/// Gets the window class definition.
/// </summary>
CWndClassInfo & uielement_t::GetWndClassInfo()
{
    static ATL::CWndClassInfoW wci =
    {
        {
            sizeof(WNDCLASSEX),
            CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
            StartWindowProc,
            0, 0,
            NULL, // Instance,
            NULL, // Icon
            NULL, // Cursor
            NULL, // No background class brush. Required for semi-transparent background support.
            NULL, // Menu
            TEXT(STR_WINDOW_CLASS_NAME), // Class name
            NULL // Small Icon
        },
        NULL, NULL, IDC_ARROW, TRUE, 0, L""
    };

    return wci;
}

/// <summary>
/// Creates the window.
/// </summary>
LRESULT uielement_t::OnCreate(LPCREATESTRUCT cs) noexcept
{
    _hParent = ::GetAncestor(m_hWnd, GA_ROOT); // This is usually the main foobar2000 window but it can also be a flowin window.

    HRESULT hr = CreateDeviceIndependentResources();

    if (FAILED(hr))
        return -1;

    hr = _FrameCounter.CreateDeviceIndependentResources();

    if (FAILED(hr))
    {
        msc::error_t LastError((DWORD) hr);

        Log.AtFatal().Write(STR_COMPONENT_BASENAME " is unable to create frame counter resources: %s (0x%08X)", msc::WideToUTF8(LastError.Message()).c_str(), (int) hr);

        return -1;
    }

    hr = CreateDeviceResources();

    if (FAILED(hr))
        return -1;

    // Initialize the render context.
    _RenderContext.D3DDevice        = _D3DDevice.Get();
    _RenderContext.D3DDeviceContext = _D3DContext.Get();
    _RenderContext.D2DDeviceContext = _D2DContext.Get();

    // Create the visualisation stream.
    try
    {
        static_api_ptr_t<visualisation_manager> VisualisationManager;

        VisualisationManager->create_stream(_VisualisationStream, visualisation_manager::KStreamFlagNewFFT);

        if (_VisualisationStream.is_valid())
        {
            _VisualisationStream->request_backlog(1.0); // Initialize the back buffer allowing data requests up to 1s back in time.
            _VisualisationStream->set_channel_mode(visualisation_stream_v2::channel_mode_default);
        }
    }
    catch (std::exception & ex)
    {
        Log.AtFatal().Write(STR_COMPONENT_BASENAME " is unable to create visualisation stream: %s.", ex.what());

        return -1;
    }

    // Get the artwork for the currently playing track (in case we get instantiated when playback is already ongoing f.e. when going fullscreen in DUI).
    {
        metadb_handle_ptr CurrentTrack;

        if (playback_control::get()->get_now_playing(CurrentTrack))
        {
            if (GetArtwork(CurrentTrack))
                GetArtworkColors();
        }
    }

    // Create the tooltip control.
    CreateToolTipControl();

    // Apply the initial configuration.
    UpdateState(ConfigurationChanges::All);

    StartRenderer();

#ifdef _DEBUG
    {
        msc::scoped_dpi_awareness_t DPIAwareness(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        Log.AtDebug().Write(msc::DebugDPI(m_hWnd).c_str());
    }

    RunTests();
#endif

    return 0;
}

/// <summary>
/// Destroys the window.
/// </summary>
void uielement_t::OnDestroy() noexcept
{
    StopRenderer();

    TrackBackgroundWindows(nullptr);

    {
        msc::lock_t Lock(_CriticalSection);

        _Grid.Reset();

        _VisualisationStream.release();

        DeleteDeviceDependentResources();

        _RenderContext.Reset();

        DeleteDeviceResources();

        _FrameCounter.DeleteDeviceIndependentResources();

        DeleteDeviceIndependentResources();
    }
}

/// <summary>
/// Handles the WM_ERASEBKGND message.
/// </summary>
LRESULT uielement_t::OnEraseBackground(CDCHandle hDC) noexcept
{
    if (_IsPaintingUnderlay || hDC.IsNull())
        return 1;

    if (!_IsComposited)
    {
        TrackBackgroundWindows(nullptr);

        return 1;
    }

    CRect Rect;

    if (!GetClientRect(&Rect) || Rect.IsRectEmpty())
        return 1;

    const HWND Parent = ::GetAncestor(m_hWnd, GA_PARENT);

    if (!_NeedsUnderlay || _FullScreen.IsActive || _IsPopup || !(GetStyle() & WS_CHILD) || !Parent || Parent == ::GetDesktopWindow() || ::GetWindowThreadProcessId(Parent, nullptr) != ::GetCurrentThreadId())
    {
        TrackBackgroundWindows(nullptr);

        if (!_Underlay.IsNull())
        {
            _Underlay.DeleteObject();

            hDC.FillSolidRect(Rect, RGB(0, 0, 0));
        }

        return 1;
    }

    if (_IsJSplitter || !_BackgroundWindows.empty())
        TrackBackgroundWindows(_IsJSplitter ? Parent : nullptr);

    _IsPaintingUnderlay = true;

    if (!PaintParentBackground(hDC, Parent, Rect))
        hDC.FillSolidRect(Rect, RGB(0, 0, 0));

    _IsPaintingUnderlay = false;

    return 1;
}

/// <summary>
/// Tracks the ancestors that paint JSplitter's background. FPrism sends its own erase requests.
/// </summary>
void uielement_t::TrackBackgroundWindows(HWND parent) noexcept
{
    std::vector<HWND> Windows;

    while (parent && parent != ::GetDesktopWindow() && ::GetWindowThreadProcessId(parent, nullptr) == ::GetCurrentThreadId())
    {
        Windows.push_back(parent);

        if (!(::GetWindowLongPtrW(parent, GWL_STYLE) & WS_CHILD))
            break;

        parent = ::GetAncestor(parent, GA_PARENT);
    }

    if (Windows == _BackgroundWindows)
        return;

    const auto Id = (UINT_PTR) m_hWnd;

    for (HWND Window : _BackgroundWindows)
        ::RemoveWindowSubclass(Window, BackgroundWindowProc, Id);

    _BackgroundWindows.clear();

    for (HWND Window : Windows)
    {
        if (::SetWindowSubclass(Window, BackgroundWindowProc, Id, 0))
            _BackgroundWindows.push_back(Window);
        else
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to monitor JSplitter background changes.");
    }
}

/// <summary>
/// Invalidates the panel after an ancestor moves or repaints its background.
/// </summary>
LRESULT CALLBACK uielement_t::BackgroundWindowProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR)
{
    if (message == WM_NCDESTROY)
        ::RemoveWindowSubclass(window, BackgroundWindowProc, id);

    RECT Update { };

    const bool IsPaint = (message == WM_PAINT && !wp && ::GetUpdateRect(window, &Update, FALSE));
    const bool IsMove  = (message == WM_WINDOWPOSCHANGED && (((const WINDOWPOS *) lp)->flags & (SWP_NOMOVE | SWP_NOSIZE)) != (SWP_NOMOVE | SWP_NOSIZE));

    const LRESULT Result = ::DefSubclassProc(window, message, wp, lp);

    if (!IsPaint && !IsMove)
        return Result;

    // The host may have destroyed or transferred the panel while processing the message.
    const HWND Panel = (HWND) id;

    DWORD_PTR Data { };

    if (!::GetWindowSubclass(window, BackgroundWindowProc, id, &Data) || !::IsChild(window, Panel) || !::IsWindowVisible(Panel))
        return Result;

    if (IsPaint)
    {
        RECT Client { };

        ::MapWindowPoints(window, Panel, (POINT *) &Update, 2);

        if (!::GetClientRect(Panel, &Client) || !::IntersectRect(&Update, &Update, &Client))
            return Result;
    }

    ::InvalidateRect(Panel, IsPaint ? &Update : nullptr, TRUE);

    return Result;
}

/// <summary>
/// Paints the host background beneath the DirectComposition visual.
/// </summary>
bool uielement_t::PaintParentBackground(CDCHandle dc, HWND parent, const CRect & rect) noexcept
{
    CDC Memory;

    if (!Memory.CreateCompatibleDC(dc))
        return false;

    if (_Underlay.IsNull() || _UnderlaySize != rect.Size())
    {
        if (!_Underlay.IsNull())
            _Underlay.DeleteObject();

        if (!_Underlay.CreateCompatibleBitmap(dc, rect.Width(), rect.Height()))
            return false;

        _UnderlaySize = rect.Size();
    }

    // A memory DC lets the host paint even when it clips child windows. Only reuse the bitmap allocation, not its contents: the host may be animating.
    const HBITMAP Previous = Memory.SelectBitmap(_Underlay);

    if (!Previous)
        return false;

    Memory.FillSolidRect(rect, RGB(0, 0, 0));

    POINT Origin { };

    ::MapWindowPoints(m_hWnd, parent, &Origin, 1);

    const int IsSaved = Memory.SaveDC();
    bool IsPainted    = false;

    if (IsSaved)
    {
        if (::SetWindowOrgEx(Memory, Origin.x, Origin.y, nullptr))
            IsPainted = (::SendMessageW(parent, WM_ERASEBKGND, (WPARAM) Memory.m_hDC, 0) != 0);

        if (!Memory.RestoreDC(IsSaved))
            IsPainted = false;
    }

    if (IsPainted)
        IsPainted = (dc.BitBlt(0, 0, rect.Width(), rect.Height(), Memory, 0, 0, SRCCOPY) != FALSE);

    Memory.SelectBitmap(Previous);

    return IsPainted;
}

/// <summary>
/// Handles the WM_MOVE message.
/// </summary>
void uielement_t::OnMove(CPoint) noexcept
{
    if (_IsComposited && _NeedsUnderlay)
        Invalidate(TRUE);
}

/// <summary>
/// Handles the WM_PAINT message.
/// </summary>
void uielement_t::OnPaint(CDCHandle hDC) noexcept
{
//  ValidateRect(nullptr); // Prevent any further WM_PAINT messages.
    // `BeginPaint()` delivers pending erases without driving the renderer on the UI thread.
    CPaintDC Paint(m_hWnd);
}

/// <summary>
/// Handles the WM_SIZE message.
/// </summary>
void uielement_t::OnSize(UINT type, CSize size) noexcept
{
    if ((type == SIZE_MINIMIZED) || (size.cx <= 0) || (size.cy <= 0))
        return;

    HRESULT hr = ResizeSwapChain((UINT) size.cx, (UINT) size.cy);

    if (FAILED(hr))
        return;

    Resize();

//  ::InvalidateRect(m_hWnd, nullptr, FALSE); // Force a repaint.
}

/// <summary>
/// Handles a context menu selection.
/// </summary>
void uielement_t::OnContextMenu(CWindow wnd, CPoint position) noexcept
{
    CMenu Menu;
    CMenu RefreshRateLimitMenu;
    CMenu PresetMenu;

    std::vector<std::wstring> PresetNames;

    {
        Menu.CreatePopupMenu();

        Menu.AppendMenu((UINT) MF_STRING, IDM_CONFIGURE, L"Configure");
        Menu.AppendMenu((UINT) MF_SEPARATOR);
        Menu.AppendMenu((UINT) MF_STRING, IDM_TOGGLE_FULLSCREEN, L"Toggle Full-Screen Mode");
        Menu.AppendMenu((UINT) MF_STRING | (_UIState._ShowFrameCounter ? MF_CHECKED : 0), IDM_TOGGLE_FRAME_COUNTER, L"Frame Counter");

        {
            WCHAR Text[16] = { };

            RefreshRateLimitMenu.CreatePopupMenu();

            for (size_t i = 0; i < _countof(RefreshRates); ++i)
            {
                ::StringCchPrintfW(Text, _countof(Text), L"%dHz", (int) RefreshRates[i]);

                RefreshRateLimitMenu.AppendMenu
                (
                    (UINT) MF_STRING | ((_UIState._TargetRefreshRate == RefreshRates[i]) ? MF_CHECKED : 0),
                    IDM_REFRESH_RATE_LIMIT + i,
                    Text
                );
            }

            Menu.AppendMenu((UINT) MF_STRING, RefreshRateLimitMenu, L"Refresh Rate Limit");
        }

        {
            PresetMenu.CreatePopupMenu();

            PresetManager::GetPresetNames(_UIState.PresetsDirectoryPath, PresetNames);

            UINT_PTR i = 0;

            for (auto & PresetName : PresetNames)
            {
                PresetMenu.AppendMenu((UINT) MF_STRING | ((_UIState.ActivePresetName == PresetName) ? MF_CHECKED : 0), IDM_PRESET_NAME + i, PresetName.c_str());
                ++i;
            }

            Menu.AppendMenu((UINT) MF_STRING, PresetMenu, L"Presets");
        }

        Menu.AppendMenu((UINT) MF_SEPARATOR);
        Menu.AppendMenu((UINT) MF_STRING | (_IsFrozen ? MF_CHECKED : 0), IDM_FREEZE, (_IsFrozen ? L"Frozen" : L"Freeze"));

        Menu.SetMenuDefaultItem(IDM_CONFIGURE);
    }

    const int CommandId = Menu.TrackPopupMenu(TPM_RETURNCMD | TPM_VERNEGANIMATION | TPM_RIGHTBUTTON | TPM_NONOTIFY, position.x, position.y, *this);

    switch (CommandId)
    {
        case IDM_TOGGLE_FULLSCREEN:
        {
            ToggleFullScreen();
            break;
        }

        case IDM_TOGGLE_FRAME_COUNTER:
        {
            ToggleFrameCounter();
            break;
        }

        case IDM_CONFIGURE:
        {
            Configure();
            break;
        }

        case IDM_FREEZE:
        {
            _IsFrozen = !_IsFrozen;
            break;
        }

        default:
        {
            if (msc::InRange(CommandId, (int) IDM_REFRESH_RATE_LIMIT, std::min((int) IDM_REFRESH_RATE_LIMIT + (int) _countof(RefreshRates) - 1, (int) IDM_PRESET_NAME - 1)))
            {
                _UIState    ._TargetRefreshRate =
                _RenderState._TargetRefreshRate = (int32_t) RefreshRates[CommandId - IDM_REFRESH_RATE_LIMIT]; // Near-atomic
            }
            else
            if (CommandId >= IDM_PRESET_NAME)
            {
                state_t NewState;

                size_t Index = (size_t) CommandId - IDM_PRESET_NAME;

                if (Index < PresetNames.size())
                {
                    PresetManager::Load(_UIState.PresetsDirectoryPath, PresetNames[Index], &NewState);

                    NewState.IsDUI                 = _UIState.IsDUI;
                    NewState._ArtworkDominantColor = _UIState._ArtworkDominantColor;
                    NewState._UserInterfaceColors  = _UIState._UserInterfaceColors;

                    NewState.ActivePresetName = PresetNames[Index];

                    _UIState = NewState;

                    _UIState.SizeHasChanged    = true;
                    _UIState.ColorsHaveChanged = true;

                    UpdateState(ConfigurationChanges::All);

                    NotifyDialog(CC_PRESET_LOADED);
                }
            }
        }
    }

    Invalidate();
}

/// <summary>
/// Handles a key press.
/// </summary>
void uielement_t::OnKeyDown(UINT virtualKey, UINT repeatCount, UINT flags) noexcept
{
    if (!_FullScreen.IsActive)
        return;

    switch (virtualKey)
    {
        case VK_ESCAPE:
        {
            ToggleFullScreen();
            break;
        }

        case VK_PRIOR:
        {
            MoveFullScreenToNextMonitor(-1);
            break;
        }

        case VK_NEXT:
        {
            MoveFullScreenToNextMonitor( 1);
            break;
        }

        default:
            break;
    }
}

/// <summary>
/// Handles a left mousebutton down message.
/// </summary>
void uielement_t::OnLButtonDown(UINT flags, CPoint point) noexcept
{
   if (_UIState._ShowToolTipsAlways)
        return; // Already showing tooltips.

    _ToolTipControl.Activate(true);

    DeleteTrackingToolTip();

    _UIState.ShowToolTipsNow = true;

    OnMouseMove(flags, point);
}

/// <summary>
/// Handles a left mousebutton up message.
/// </summary>
void uielement_t::OnLButtonUp(UINT flags, CPoint point) noexcept
{
    if (_UIState._ShowToolTipsAlways)
        return; // Already showing tooltips.

    _ToolTipControl.Activate(false);

    DeleteTrackingToolTip();

    _UIState.ShowToolTipsNow = false;
}

/// <summary>
/// Toggles between panel and full screen mode.
/// </summary>
void uielement_t::OnLButtonDblClk(UINT flags, CPoint point) noexcept
{
    ToggleFullScreen();
}

/// <summary>
/// Handles a rotation of the mouse wheel.
/// </summary>
BOOL uielement_t::OnMouseWheel(UINT flags, short wheelDelta, CPoint pt) noexcept
{
    return (BOOL) 0;
}

/// <summary>
/// Handles a DPI change.
/// </summary>
LRESULT uielement_t::OnDPIChanged(UINT dpiX, UINT dpiY, PRECT newRect) noexcept
{
    Log.AtDebug().Write("DPI changed to (%d,%d).", dpiX, dpiY);

    _DPI = dpiX;

    DeleteDeviceDependentResources();

    return 0;
}

/// <summary>
/// Handles a display change.
/// </summary>
void uielement_t::OnDisplayChange(UINT bitsPerPixel, CSize resolution) noexcept
{
    if (_FullScreen.IsActive)
        MoveFullScreenToMonitor(::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST));
}

/// <summary>
/// Handles a timer tick.
/// </summary>
void uielement_t::OnTimer(UINT_PTR timerId) noexcept
{
    if (timerId == FullScreenTransitionTimerId)
        UpdateFullScreenTransition();
}

/// <summary>
/// Handles a change of the user interface colors.
/// </summary>
void uielement_t::OnColorsChanged() noexcept
{
    GetColors();

    {
        msc::lock_t Lock(_CriticalSection);

        _RenderState._UserInterfaceColors = _UIState._UserInterfaceColors;

        ::SetWindowTheme(_ToolTipControl, _DarkMode ? L"DarkMode_Explorer" : nullptr, nullptr);

        // Notify the render thread.
        _Event.Raise(event_t::UserInterfaceColorsChanged);
    }

    NotifyDialog(CC_COLORS);
}

/// <summary>
/// Handles the UM_CONFIGURATION_CHANGED message from the configuration dialog.
/// </summary>
LRESULT uielement_t::OnConfigurationChanged(UINT uMsg, WPARAM wParam, LPARAM lParam) noexcept
{
    UpdateState((ConfigurationChanges) wParam);

    return 0;
}

/// <summary>
/// Resizes all visual elements.
/// </summary>
void uielement_t::Resize()
{
    if (_D2DContext == nullptr)
        return;

    DeleteTrackingToolTip();

    const D2D1_SIZE_F SizeF = _D2DContext->GetSize(); // Gets the size in DPIs.

    // Reposition the frame counter.
    _FrameCounter.Resize(SizeF.width, SizeF.height);

    // Resize the grid.
    {
        RemoveTools();

        {
            msc::lock_t Lock(_CriticalSection);

            _Grid.Resize(SizeF.width, SizeF.height);

            _RenderState.SizeHasChanged = true;
        }

        AddTools();
    }
}

/// <summary>
/// Starts the render thread.
/// </summary>
void uielement_t::StartRenderer() noexcept
{
    assert(_hThread == NULL);

    _hStopRendering = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);

    if (_hStopRendering == NULL)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to create the renderer stop event: %u.", ::GetLastError());

        return;
    }

    DWORD ThreadId;

    _hThread = ::CreateThread(nullptr, 0, [](LPVOID context) noexcept -> DWORD
    {
        auto * This = (uielement_t *) context;

        This->RenderThreadProc();

        return 0;
    },
    this,
    0,
    &ThreadId);

    if (_hThread == NULL)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to create the render thread: %u.", ::GetLastError());
        ::CloseHandle(_hStopRendering);
        _hStopRendering = NULL;
    }
}

/// <summary>
/// Stops the render thread.
/// </summary>
void uielement_t::StopRenderer() noexcept
{
    if (_hThread == NULL)
    {
        if (_hStopRendering != NULL)
        {
            ::CloseHandle(_hStopRendering);
            _hStopRendering = NULL;
        }

        return;
    }

    if (_hStopRendering != NULL)
        ::SetEvent(_hStopRendering);

    ::WaitForSingleObject(_hThread, INFINITE);

    ::CloseHandle(_hThread);
    _hThread = NULL;

    if (_hStopRendering != NULL)
        ::CloseHandle(_hStopRendering);

    _hStopRendering = NULL;
}

/// <summary>
/// Toggles the frame counter display.
/// </summary>
void uielement_t::ToggleFrameCounter() noexcept
{
    _UIState._ShowFrameCounter = !_UIState._ShowFrameCounter;
}

/// <summary>
/// Shows the configuration dialog.
/// </summary>
void uielement_t::Configure() noexcept
{
    if (!_ConfigurationDialog.IsWindow())
    {
        dialog_parameters_t dp = { m_hWnd, &_UIState };

        if (_ConfigurationDialog.Create(m_hWnd, (LPARAM) &dp) != NULL)
            _ConfigurationDialog.ShowWindow(SW_SHOW);
    }
    else
        _ConfigurationDialog.BringWindowToTop();
}

/// <summary>
/// Gets the colors from the artwork.
/// </summary>
HRESULT uielement_t::GetArtworkColors() noexcept
{
    assert(fb2k::is_main_thread());

    // Get the colors from the artwork.
    HRESULT hr = _Artwork.GetColors(_RenderState._NumArtworkColors, _RenderState._LightnessThreshold, _RenderState._TransparencyThreshold, _RenderState._ArtworkColors);

    if (FAILED(hr) || _RenderState._ArtworkColors.empty())
        return S_FALSE; // Make sure resource creation continues.

    // Get the dominant color before sorting.
    _RenderState._ArtworkDominantColor = _RenderState._ArtworkColors[0];

    // Sort the colors.
    {
        #pragma warning(disable: 4061) // Enumerator not handled
        switch (_RenderState._ColorOrder)
        {
            case ColorOrder::None:
                break;

            case ColorOrder::HueAscending:
                color_t::SortColorsByHue(_RenderState._ArtworkColors, true);
                break;

            case ColorOrder::HueDescending:
                color_t::SortColorsByHue(_RenderState._ArtworkColors, false);
                break;

            case ColorOrder::SaturationAscending:
                color_t::SortColorsBySaturation(_RenderState._ArtworkColors, true);
                break;

            case ColorOrder::SaturationDescending:
                color_t::SortColorsBySaturation(_RenderState._ArtworkColors, false);
                break;

            case ColorOrder::LightnessAscending:
                color_t::SortColorsByLightness(_RenderState._ArtworkColors, true);
                break;

            case ColorOrder::LightnessDescending:
                color_t::SortColorsByLightness(_RenderState._ArtworkColors, false);
                break;

            case ColorOrder::DarkToLight:
                color_t::SortColorsDarkToLight(_RenderState._ArtworkColors, true);
                break;

            case ColorOrder::LightToDark:
                color_t::SortColorsDarkToLight(_RenderState._ArtworkColors, false);
                break;
        }
        #pragma warning(default: 4061)
    }

    // Create the gradient stops.
    _RenderState._ArtworkGradientStops = gradient_t::CreateGradientStops(_RenderState._ArtworkColors);

    // Notify the render thread.
    _Event.Raise(event_t::ArtworkColorsChanged);

    return S_OK;
}

/// <summary>
/// Updates the state.
/// </summary>
void uielement_t::UpdateState(ConfigurationChanges configurationChanges) noexcept
{
    assert(fb2k::is_main_thread());

    const bool NeedsUnderlay = std::any_of(_UIState._GraphOptions.begin(), _UIState._GraphOptions.end(), [this](auto & Options)
    {
        auto & Styles = Options._UseLocalStyles ? Options._StyleManager : _UIState._StyleManager;

        const auto * Background = Styles.GetStyle(VisualElement::GraphBackground);

        return (!Background->IsEnabled() || (Background->_Opacity < 1.f) || (Background->_ColorSource == ColorSource::Gradient) || ((Background->_ColorSource == ColorSource::Solid) && (Background->_CustomColor.a < 1.f)));
    });

    if (_NeedsUnderlay != NeedsUnderlay)
    {
        _NeedsUnderlay = NeedsUnderlay;

        Invalidate(TRUE);
    }

    if (configurationChanges == ConfigurationChanges::All)
    {
        DeleteTrackingToolTip();

        RemoveTools();
    }

    {
        msc::lock_t Lock(_CriticalSection);

        _RenderState = _UIState; // Copies only the settings that are relevant for rendering.

        switch (configurationChanges)
        {
            case ConfigurationChanges::All:
            {
                _RenderState._SampleRate        = 0;

                _RenderState.SizeHasChanged    = true;
                _RenderState.ColorsHaveChanged = true;

                // Get the artwork colors.
                GetArtworkColors();

                // Create the graphs.
                {
                    const bool OverlapGraphs = _RenderState.OverlapGraphs();

                    _Grid.Initialize(_RenderState._GridRowCount, _RenderState._GridColumnCount, _RenderState._VerticalLayout, OverlapGraphs);

                    size_t i = 0;

                    for (auto & Options : _RenderState._GraphOptions)
                    {
                        auto * Graph = new graph_t(_RenderState, _RenderContext);

                        const bool IsFirst = !OverlapGraphs || (OverlapGraphs && (i == 0));
                        const bool IsLast  = !OverlapGraphs || (OverlapGraphs && (i == _RenderState._GraphOptions.size() - 1));

                        Graph->Configure(&Options, IsFirst, IsLast);

                        _Grid.push_back(Graph);
                        ++i;
                    }
                }
                break;
            }
            
            case ConfigurationChanges::Layout:
            case ConfigurationChanges::Goniometer:
            {
                for (auto & Item : _Grid)
                    Item->OnConfigurationChanged(configurationChanges);
                break;
            }

            case ConfigurationChanges::UserInterfaceColors:
            {
                _RenderState._UserInterfaceColors = _UIState._UserInterfaceColors;
                _RenderState.ColorsHaveChanged   = true;
                break;
            }

            case ConfigurationChanges::None:
            case ConfigurationChanges::Renderer:
            case ConfigurationChanges::RefreshRate:
            case ConfigurationChanges::Oscilloscope:
            case ConfigurationChanges::Artwork:
            default:
                break;
        }
    }

    if (configurationChanges == ConfigurationChanges::All)
    {
        Resize();

        AddTools();
    }

    if (configurationChanges & ConfigurationChanges::Renderer)
        _ToolTipControl.Activate(_RenderState._ShowToolTipsAlways);
}

/// <summary>
/// Gets the graph that contains the specified point.
/// </summary>
graph_t * uielement_t::GetGraph(const CPoint & pt) noexcept
{
    for (auto & Item : _Grid)
    {
        if (Item->ContainsPoint(pt))
            return Item;
    }

    return nullptr;
}

/// <summary>
/// Notifies the configuration dialog about certain changes.
/// </summary>
void uielement_t::NotifyDialog(WPARAM wParam) noexcept
{
    if (!_ConfigurationDialog.IsWindow())
        return;

    _ConfigurationDialog.PostMessageW(UM_CONFIGURATION_CHANGED, wParam); // Must be sent outside the critical section.

    Log.AtDebug().Write(STR_COMPONENT_BASENAME " notified configuration dialog.");
}

/// <summary>
/// Applies a screen-space rectangle to a visual hosted by a stationary fullscreen window.
/// <returns></returns>
static HRESULT SetFullScreenVisualRect(IDCompositionDevice * device, IDCompositionVisual * visual, const RECT & bounds, const RECT & rect) noexcept
{
    if (!device || !visual)
        return E_FAIL;

    const float Width  = (float) (bounds.right  - bounds.left);
    const float Height = (float) (bounds.bottom - bounds.top);

    if (Width <= 0.f || Height <= 0.f)
        return E_INVALIDARG;

    const D2D_MATRIX_3X2_F Transform =
    {
        (float) (rect.right - rect.left) / Width, 0.f,
        0.f, (float) (rect.bottom - rect.top) / Height,
        (float) (rect.left - bounds.left), (float) (rect.top - bounds.top)
    };

    HRESULT hr = visual->SetTransform(Transform);

    if (SUCCEEDED(hr))
        hr = device->Commit();

    return hr;
}

/// <summary>
/// Enters fullscreen mode using the existing DUI child window and animates it to the monitor bounds.
/// </summary>
bool uielement_t::EnterFullScreen() noexcept
{
    assert(fb2k::is_main_thread());

    if (_FullScreen.IsActive || !::IsWindow(m_hWnd))
        return false;

    const HWND Parent = ::GetParent(m_hWnd);

    if (Parent == NULL)
        return false;

    fullscreen_state_t State
    {
        .hParent = Parent,
        .Style = (DWORD) ::GetWindowLongPtrW(m_hWnd, GWL_STYLE),
        .ExStyle = (DWORD) ::GetWindowLongPtrW(m_hWnd, GWL_EXSTYLE),
    };

    RECT StartRect { };

    if (!::GetWindowRect(m_hWnd, &StartRect))
        return false;

    State.OldRect = StartRect;

    ::MapWindowPoints(HWND_DESKTOP, State.hParent, (POINT *) &State.OldRect, 2);

    const HMONITOR hMonitor = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);

    MONITORINFOEXW mi { sizeof(mi) };

    if (!::GetMonitorInfoW(hMonitor, &mi))
        return false;

    State.hMonitor          = hMonitor;
    State.MonitorDeviceName = mi.szDevice;
    State.IsActive          = true;

    _FullScreen = State;

    const DWORD FullScreenStyle   = (_FullScreen.Style  & ~WS_CHILD) | WS_POPUP;
    const DWORD FullScreenExStyle = _FullScreen.ExStyle & ~(WS_EX_CONTROLPARENT | WS_EX_MDICHILD);

    ::ShowWindow(m_hWnd, SW_HIDE);
    ::SetLastError(ERROR_SUCCESS);

    if (::SetParent(m_hWnd, NULL) == NULL && (::GetLastError() != ERROR_SUCCESS))
    {
        _FullScreen.IsActive = false;

        ::ShowWindow(m_hWnd, SW_SHOW);

        return false;
    }

    ::SetWindowLongPtrW(m_hWnd, GWL_STYLE,   (LONG_PTR) FullScreenStyle);
    ::SetWindowLongPtrW(m_hWnd, GWL_EXSTYLE, (LONG_PTR) FullScreenExStyle);

    // Resize the HWND only once. DirectComposition animates its content thereafter.
    const RECT & Bounds = mi.rcMonitor;

    if (!::SetWindowPos(m_hWnd, HWND_TOP, Bounds.left, Bounds.top, Bounds.right - Bounds.left, Bounds.bottom - Bounds.top, SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOOWNERZORDER))
    {
        CompleteFullScreenExit();

        return false;
    }

    StartFullScreenTransition(StartRect, Bounds, true);

    DeleteTrackingToolTip();

    ::SetForegroundWindow(m_hWnd);
    ::SetFocus(m_hWnd);

    ::SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);

    return true;
}

/// <summary>
/// Animates the detached fullscreen window back to its original DUI rectangle.
/// </summary>
void uielement_t::ExitFullScreen() noexcept
{
    assert(fb2k::is_main_thread());

    if (!_FullScreen.IsActive || _FullScreen.TransitionActive)
        return;

    if (!::IsWindow(_FullScreen.hParent))
    {
        ::DestroyWindow(m_hWnd);
        return;
    }

    RECT StartRect { };

    if (!::GetWindowRect(m_hWnd, &StartRect))
        return;

    RECT EndRect = _FullScreen.OldRect;

    ::MapWindowPoints(_FullScreen.hParent, HWND_DESKTOP, (POINT *) &EndRect, 2);

    StartFullScreenTransition(StartRect, EndRect, false);
}

/// <summary>
/// Restores child-window mode immediately during teardown.
/// </summary>
void uielement_t::RestoreDetachedWindow() noexcept
{
    if (!_FullScreen.IsActive)
        return;

    ::KillTimer(m_hWnd, FullScreenTransitionTimerId);

    _FullScreen.TransitionActive = false;

    CompleteFullScreenExit();
}

/// <summary>
/// Move the fullscreen window to the specified monitor.
/// </summary>
void uielement_t::MoveFullScreenToMonitor(HMONITOR monitor) noexcept
{
    if (!_FullScreen.IsActive || _FullScreen.TransitionActive || (monitor == NULL))
        return;

    MONITORINFOEXW mi { sizeof(mi) };

    if (!::GetMonitorInfoW(monitor, &mi))
        return;

    _FullScreen.hMonitor           = monitor;
    _FullScreen.MonitorDeviceName = mi.szDevice;

    const RECT & Bounds = mi.rcMonitor;

    ::SetWindowPos(m_hWnd, HWND_TOP, Bounds.left, Bounds.top, Bounds.right - Bounds.left, Bounds.bottom - Bounds.top, SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

/// <summary>
/// Moves the fullscreen window the next monitor taking into account horizontal and vertical stacking.
/// </summary>
void uielement_t::MoveFullScreenToNextMonitor(int direction) noexcept
{
    if (!_FullScreen.IsActive || _FullScreen.TransitionActive || (direction == 0))
        return;

    std::vector<monitor_t> Monitors;

    ::EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR Handle, HDC, LPRECT, LPARAM Data) noexcept -> BOOL
    {
        MONITORINFOEXW mi { sizeof(mi) };

        if (::GetMonitorInfoW(Handle, &mi))
        {
            auto & Items = *(std::vector<monitor_t> *) Data;

            Items.push_back({ Handle, mi.szDevice, mi.rcMonitor, (mi.dwFlags & MONITORINFOF_PRIMARY) != 0 });
        }

        return TRUE;
    }, (LPARAM) &Monitors);

    if (Monitors.size() < 2)
        return;

    LONG MinLeft   = Monitors.front().Bounds.left;
    LONG MaxRight  = Monitors.front().Bounds.right;
    LONG MinTop    = Monitors.front().Bounds.top;
    LONG MaxBottom = Monitors.front().Bounds.bottom;

    for (const auto & Monitor : Monitors)
    {
        MinLeft   = std::min(MinLeft,   Monitor.Bounds.left);
        MaxRight  = std::max(MaxRight,  Monitor.Bounds.right);
        MinTop    = std::min(MinTop,    Monitor.Bounds.top);
        MaxBottom = std::max(MaxBottom, Monitor.Bounds.bottom);
    }

    const bool IsVerticalLayout = (MaxBottom - MinTop) > (MaxRight - MinLeft);

    std::sort(Monitors.begin(), Monitors.end(), [IsVerticalLayout](const monitor_t & Left, const monitor_t & Right)
    {
        const LONG LeftCenterX  = Left.Bounds.left  + (Left.Bounds.right   - Left.Bounds.left)  / 2;
        const LONG LeftCenterY  = Left.Bounds.top   + (Left.Bounds.bottom  - Left.Bounds.top)   / 2;
        const LONG RightCenterX = Right.Bounds.left + (Right.Bounds.right  - Right.Bounds.left) / 2;
        const LONG RightCenterY = Right.Bounds.top  + (Right.Bounds.bottom - Right.Bounds.top)  / 2;

        if (IsVerticalLayout)
            return (LeftCenterY != RightCenterY) ? LeftCenterY < RightCenterY : LeftCenterX < RightCenterX;

        return (LeftCenterX != RightCenterX) ? LeftCenterX < RightCenterX : LeftCenterY < RightCenterY;
    });

    const HMONITOR hCurrent = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);

    const auto Item = std::find_if(Monitors.begin(), Monitors.end(), [hCurrent](const monitor_t & Candidate)
    {
        return Candidate.Handle == hCurrent;
    });

    size_t Index = (Item == Monitors.end()) ? 0 : (size_t) std::distance(Monitors.begin(), Item);

    const size_t Count = Monitors.size();

    Index = (direction < 0) ? (Index + Count - 1) % Count : (Index + 1) % Count;

    MoveFullScreenToMonitor(Monitors[Index].Handle);
}

/// <summary>
/// Starts a smooth zoom transition between two screen-coordinate rectangles.
/// </summary>
void uielement_t::StartFullScreenTransition(const RECT & startRect, const RECT & endRect, bool entering) noexcept
{
    _FullScreen.TransitionStartRect = startRect;
    _FullScreen.TransitionEndRect   = endRect;
    _FullScreen.TransitionEntering  = entering;
    _FullScreen.TransitionStartTime = std::chrono::steady_clock::now();
    _FullScreen.TransitionActive    = true;

    if (::SetTimer(m_hWnd, FullScreenTransitionTimerId, FullScreenTransitionTimerInterval, nullptr) == 0)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to start the full screen transition timer.");

        _FullScreen.TransitionActive = false;

        if (entering)
            ::ShowWindow(m_hWnd, SW_SHOW);
        else
            CompleteFullScreenExit();

        return;
    }

    UpdateFullScreenTransition();
}

/// <summary>
/// Advances the fullscreen zoom transition using a DirectComposition visual transform.
/// </summary>
void uielement_t::UpdateFullScreenTransition() noexcept
{
    if (!_FullScreen.TransitionActive)
        return;

    // The HWND stays at the fullscreen monitor bounds for the entire transition.
    RECT Bounds { };

    if (!::GetWindowRect(m_hWnd, &Bounds))
        return;

    // CreateDeviceSpecificResources() runs on the render thread and may still be initializing or recreating the DirectComposition visual after the resize.
    {
        msc::lock_t Lock(_CriticalSection);

        if (!_CompositionDevice || !_CompositionRoot)
        {
            // Keep the HWND visible so the render thread can initialize its visual.
            if (std::chrono::steady_clock::now() - _FullScreen.TransitionStartTime > std::chrono::seconds(3))
            {
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " timed out waiting for full screen composition resources.");

                ::KillTimer(m_hWnd, FullScreenTransitionTimerId);

                _FullScreen.TransitionActive = false;

                if (_FullScreen.TransitionEntering)
                    ::ShowWindow(m_hWnd, SW_SHOW);
                else
                    CompleteFullScreenExit();
            }

            return;
        }
    }

    const auto Elapsed = std::chrono::steady_clock::now() - _FullScreen.TransitionStartTime;

    float Progress = std::chrono::duration<float>(Elapsed).count() / std::chrono::duration<float>(FullScreenTransitionDuration).count();

    Progress = std::clamp(Progress, 0.f, 1.f);

    if (!_UIState._AltFullscreenAnimation)
        Progress = 1.f;

    const float EasedProgress = Progress * Progress * (3.f - (2.f * Progress));

    const auto Interpolate = [](LONG start, LONG end, float amount) noexcept
    {
        return start + (LONG) std::lround((float) (end - start) * amount);
    };

    const RECT CurrentRect
    {
        Interpolate(_FullScreen.TransitionStartRect.left,   _FullScreen.TransitionEndRect.left,   EasedProgress),
        Interpolate(_FullScreen.TransitionStartRect.top,    _FullScreen.TransitionEndRect.top,    EasedProgress),
        Interpolate(_FullScreen.TransitionStartRect.right,  _FullScreen.TransitionEndRect.right,  EasedProgress),
        Interpolate(_FullScreen.TransitionStartRect.bottom, _FullScreen.TransitionEndRect.bottom, EasedProgress)
    };

    HRESULT hr = E_FAIL;

    {
        msc::lock_t Lock(_CriticalSection);

        hr = SetFullScreenVisualRect(_CompositionDevice.Get(), _CompositionRoot.Get(), Bounds, CurrentRect);
    }

    if (FAILED(hr))
    {
        ::KillTimer(m_hWnd, FullScreenTransitionTimerId);

        _FullScreen.TransitionActive = false;

        if (_FullScreen.TransitionEntering)
        {
            msc::lock_t Lock(_CriticalSection);

            if (_CompositionRoot && _CompositionDevice)
            {
                (void) _CompositionRoot->SetTransform((IDCompositionTransform *) nullptr);

                (void) _CompositionDevice->Commit();
            }
        }
        else
            CompleteFullScreenExit();

        if (_FullScreen.TransitionEntering)
            ::ShowWindow(m_hWnd, SW_SHOW);

        return;
    }

    if (_FullScreen.TransitionEntering && !::IsWindowVisible(m_hWnd))
        ::ShowWindow(m_hWnd, SW_SHOW);

    if (Progress < 1.f)
        return;

    ::KillTimer(m_hWnd, FullScreenTransitionTimerId);

    _FullScreen.TransitionActive = false;

    if (_FullScreen.TransitionEntering)
    {
        msc::lock_t Lock(_CriticalSection);
        (void) _CompositionRoot->SetTransform((IDCompositionTransform *) nullptr);
        (void) _CompositionDevice->Commit();
    }
    else
        CompleteFullScreenExit();
}

/// <summary>
/// Reattaches the animated window to its original DUI parent.
/// </summary>
void uielement_t::CompleteFullScreenExit() noexcept
{
    const auto State = _FullScreen;

    _FullScreen.TransitionActive = false;

    ::SetThreadExecutionState(ES_CONTINUOUS);

    ::ShowWindow(m_hWnd, SW_HIDE);

    // Restore the visual coordinate system before returning to child-window mode.
    {
        msc::lock_t Lock(_CriticalSection);

        if (_CompositionRoot && _CompositionDevice)
        {
            (void) _CompositionRoot->SetTransform((IDCompositionTransform *) nullptr);
            (void) _CompositionDevice->Commit();
        }
    }

    ::SetWindowLongPtrW(m_hWnd, GWL_STYLE,   (LONG_PTR) State.Style);
    ::SetWindowLongPtrW(m_hWnd, GWL_EXSTYLE, (LONG_PTR) State.ExStyle);

    if (!::IsWindow(State.hParent))
    {
        _FullScreen.IsActive = false;

        ::DestroyWindow(m_hWnd);

        return;
    }

    ::SetLastError(ERROR_SUCCESS);

    if ((::SetParent(m_hWnd, State.hParent) == NULL) && (::GetLastError() != ERROR_SUCCESS))
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to restore the full screen parent window.");

        ::ShowWindow(m_hWnd, SW_SHOW);

        return;
    }

    if (!::SetWindowPos(m_hWnd, nullptr, State.OldRect.left, State.OldRect.top, State.OldRect.right - State.OldRect.left, State.OldRect.bottom - State.OldRect.top, SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW))
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to restore the full screen window position.");

        ::ShowWindow(m_hWnd, SW_SHOW);

        return;
    }

    _FullScreen.IsActive = false;

    DeleteTrackingToolTip();
    Resize();
}

#pragma endregion

#pragma region play_callback_impl_base

/// <summary>
/// Playback advanced to new track.
/// </summary>
void uielement_t::on_playback_new_track(metadb_handle_ptr track)
{
    if (track.is_valid())
    {
        if (GetArtwork(track))
            GetArtworkColors();
    }

    // Notify the render thread.
    _Event.Raise(event_t::PlaybackNewTrack);
}

/// <summary>
/// Playback stopped.
/// </summary>
void uielement_t::on_playback_stop(play_control::t_stop_reason reason)
{
    _Artwork.DeleteWICResources();

    _UIState._SampleRate = 0;

    // Notify the render thread.
    _Event.Raise(event_t::PlaybackStopped);
}

/// <summary>
/// Playback paused/resumed.
/// </summary>
void uielement_t::on_playback_pause(bool state)
{
    // Notify the render thread.
    _Event.Raise(state ? event_t::PlaybackPaused : event_t::PlaybackResumed);
}

/// <summary>
/// Called every second, for time display.
/// </summary>
void uielement_t::on_playback_time(double time)
{
    _RenderState._TrackTime = time; // Near-atomic
}

#pragma endregion

#pragma region Artwork

/// <summary>
/// Gets the artwork for the specified track.
/// </summary>
bool uielement_t::GetArtwork(const metadb_handle_ptr & track) noexcept
{
    _Artwork.DeleteWICResources();

    if (_UIState._ArtworkFilePath.empty())
        return GetArtworkFromTrack(track, fb2k::noAbort);
    else
        return GetArtworkFromScript(track, fb2k::noAbort);
}

/// <summary>
/// Gets the artwork for the specified track.
/// </summary>
bool uielement_t::GetArtworkFromTrack(const metadb_handle_ptr & track, abort_callback & abort) noexcept
{
    Log.AtTrace().Write(STR_COMPONENT_BASENAME " is getting artwork for the playing track.");

    const GUID ArtworkGUID = GetArtworkTypeGUID(_UIState._ArtworkType);

    static_api_ptr_t<album_art_manager_v2> ArtworkManager;

    try
    {
        auto ArtworkExtractor = ArtworkManager->open(pfc::list_single_ref_t(track), pfc::list_single_ref_t(ArtworkGUID), abort);

        if (!ArtworkExtractor.is_valid())
            return false;

        album_art_data::ptr ArtworkData;

        if (!ArtworkExtractor->query(ArtworkGUID, ArtworkData, abort))
        {
            auto StubExtractor = ArtworkManager->open_stub(abort);

            if (!StubExtractor.is_valid())
                return false;

            if (!StubExtractor->query(ArtworkGUID, ArtworkData, abort))
                return false;
        }

        if (ArtworkData.is_valid())
        {
            HRESULT hr = _Artwork.CreateWICResources((uint8_t *) ArtworkData->data(), ArtworkData->size());

            if (FAILED(hr))
            {
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to get WIC resources: %08X", (DWORD) hr);

                return false;
            }

            return true;
        }
    }
    catch (const std::exception & e) // exception_aborted, exception_album_art_not_found
    {
        Log.AtTrace().Write(STR_COMPONENT_BASENAME " failed to get artwork for the playing track: %s", e.what());
    }

    return false;
}

/// <summary>
/// Gets the artwork for the specified track from a script.
/// </summary>
bool uielement_t::GetArtworkFromScript(const metadb_handle_ptr & track, abort_callback & abort) noexcept
{
    try
    {
        Log.AtTrace().Write(STR_COMPONENT_BASENAME " is getting artwork from script \"%s\".", pfc::utf8FromWide(_UIState._ArtworkFilePath.c_str()).c_str());

        titleformat_object::ptr tfo;

        if (!titleformat_compiler::get()->compile(tfo, pfc::utf8FromWide(_UIState._ArtworkFilePath.c_str())))
            return false;

        if (!tfo.is_valid())
            return false;

        pfc::string Result;

        custom_titleformat_hook_t Hook;

        if (!track->format_title(&Hook, Result, tfo, nullptr))
            return false;

        _Artwork.CreateWICResources(pfc::wideFromUTF8(Result).c_str());

        return true;
    }
    catch (const std::exception & e)
    {
        Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to get artwork from script: %s", e.what());

        return false;
    }
}

/// <summary>
/// Returns the API GUID for the specified artwork type.
/// </summary>
GUID uielement_t::GetArtworkTypeGUID(ArtworkType artworkType) noexcept
{
    switch (artworkType)
    {
        default:
        case ArtworkType::Front:  return album_art_ids::cover_front;
        case ArtworkType::Back:   return album_art_ids::cover_back;
        case ArtworkType::Disc:   return album_art_ids::disc;
        case ArtworkType::Icon:   return album_art_ids::icon;
        case ArtworkType::Artist: return album_art_ids::artist;
    }
}

#pragma endregion
