
/** $VER: CommonPage.cpp (2026.12.27) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "CommonPage.h"
#include "Log.h"

#include <cstdint>

/// <summary>
/// Initializes the page.
/// </summary>
BOOL common_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    static const std::pair<int, const char *> Tips[] =
    {
        { IDC_SMOOTHING_METHOD, "Determines how the spectrum coefficients and the peak meter values are smoothed." },
        { IDC_SMOOTHING_FACTOR, "Determines the strength of the smoothing." },

        { IDC_SHOW_TOOLTIPS, "Enable the check box to see a tooltip with the center frequency and when appropriate, the name of the note, of the frequency band." },
        { IDC_SUPPRESS_MIRROR_IMAGE, "Prevents the mirror image of the spectrum (anything above the Nyquist frequency) from being rendered." },
        { IDC_VISUALIZE_DURING_PAUSE, "Continue visualization when playback is paused." },
        { IDC_STOP_RENDERING_WHEN_COVERED, "Stops rendering to save CPU and GPU resources when the window is completely covered by one of more windows." },
        { IDC_ALT_FULLSCREEN, "Enable to reuse the current component window instead of opening a second instance when going fullscreen." },
        { IDC_ALT_FULLSCREEN_ANIMATION, "Enable to animate the fullscreen transition." },

        // Artwork
        { IDC_NUM_ARTWORK_COLORS, "Max. number of colors to select from the artwork. The colors can be used in a dynamic gradient." },
        { IDC_LIGHTNESS_THRESHOLD, "Determines when a color is considered light. Expressed as a percentage of whiteness." },
        { IDC_COLOR_ORDER, "Determines how to sort the colors selected from the artwork." },

        { IDC_ARTWORK_BACKGROUND, "Renders artwork on the graph background." },
        { IDC_ARTWORK_TYPE, "Specifies which artwork will be shown on the graph background or will be used to extract colors from." },

        { IDC_FIT_MODE, "Determines how over- and undersized artwork is rendered." },
        { IDC_ALLOW_UPSCALING, "Select to allow smaller artwork to be upscaled taking the Fit mode into account." },
        { IDC_FIT_WINDOW, "Use the component window size instead of the client area of the graph to fit the artwork." },

        { IDC_ARTWORK_OPACITY, "Determines the opacity of the artwork when displayed." },

        { IDC_ARTWORK_BLUR_SIGMA_SLIDER, "Specifies the number of pixels used for the Gaussian blur. A higher value increases the blurring." },

        { IDC_ARTWORK_FILE_PATH, "A fully-qualified file path or a foobar2000 script that returns the file path of an image to display on the graph background" },

        // Component
        { IDC_LOG_LEVEL, "Sets the verbosity of the log information that gets written to the console." },
        { IDC_SHOW_WINDOW_FUNCTION, "Renders the window function over the spectrum." },
        { IDC_SHOW_WEIGHING_FUNCTION, "Renders the weighing function over the spectrum." },
    };

    for (const auto & [ID, Text] : Tips)
        _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) GetDlgItem(ID).m_hWnd, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void common_page_t::InitializeControls() noexcept
{
    {
        auto w = (CComboBox) GetDlgItem(IDC_SMOOTHING_METHOD);

        w.ResetContent();

        for (const auto & x : { L"None", L"Average", L"Peak" })
            w.AddString(x);

        assert(w.GetCount() == (int) SmoothingMethod::Max + 1);

        w.SetCurSel((int) _State->_SmoothingMethod);

        SetNumericEdit(IDC_SMOOTHING_FACTOR, _State->_SmoothingFactor, 0, 2);
    }

    {
        SendDlgItemMessageW(IDC_SHOW_TOOLTIPS, BM_SETCHECK, _State->_ShowToolTipsAlways);
        SendDlgItemMessageW(IDC_SUPPRESS_MIRROR_IMAGE, BM_SETCHECK, _State->_SuppressMirrorImage);
        SendDlgItemMessageW(IDC_VISUALIZE_DURING_PAUSE, BM_SETCHECK, _State->_VisualizeDuringPause);
        SendDlgItemMessageW(IDC_STOP_RENDERING_WHEN_COVERED, BM_SETCHECK, _State->_StopRenderingWhenCovered);
        SendDlgItemMessageW(IDC_ALT_FULLSCREEN, BM_SETCHECK, _State->_AltFullscreen);
        SendDlgItemMessageW(IDC_ALT_FULLSCREEN_ANIMATION, BM_SETCHECK, _State->_AltFullscreenAnimation);

    }

    // Artwork
    {
        SendDlgItemMessageW(IDC_ARTWORK_BACKGROUND, BM_SETCHECK, _State->_ShowArtworkOnBackground);
    }
    {
        auto w = (CComboBox) GetDlgItem(IDC_FIT_MODE);

        w.ResetContent();

        for (const auto & x : { L"Free", L"Fit largest", L"Fit width", L"Fit height", L"Fit smallest", L"Cover" })
            w.AddString(x);

        assert(w.GetCount() == (int) FitMode::Max + 1);

        w.SetCurSel((int) _State->_FitMode);
    }
    {
        SendDlgItemMessageW(IDC_ALLOW_UPSCALING, BM_SETCHECK, _State->_AllowUpscaling);
        SendDlgItemMessageW(IDC_FIT_WINDOW,      BM_SETCHECK, _State->_FitWindow);
    }
    {
        auto w = (CTrackBarCtrl) GetDlgItem(IDC_ARTWORK_BLUR_SIGMA_SLIDER);

        w.SetBuddy(GetDlgItem(IDC_ARTWORK_BLUR_SIGMA), TRUE);
        w.SetRange((int) MinArtworkBlurSigma, (int) MaxArtworkBlurSigma * 10);
        w.SetPageSize(1);
        w.SetPos((int) (_State->_ArtworkBlurSigma * 10.f));

        SetDlgItemText(IDC_ARTWORK_BLUR_SIGMA, msc::FormatText(L"%.1f pixels", _State->_ArtworkBlurSigma * 3.f).c_str()); // Blur radius = 3 x σ (ref. D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION)
    }
    {
        UDACCEL Accel[] =
        {
            { 1,  1 },
            { 2,  2 },
            { 3,  8 },
            { 4, 16 },
        };

        InitializeNumericEdit(IDC_NUM_ARTWORK_COLORS, (int64_t) _State->_NumArtworkColors);
        InitializeSpinControl(IDC_NUM_ARTWORK_COLORS_SPIN, (int) _State->_NumArtworkColors, (int) MinArtworkColors, (int) MaxArtworkColors, Accel, std::size(Accel));
    }
    {
        UDACCEL Accel[] =
        {
            { 1,  1 },
            { 2,  5 },
            { 3, 10 },
        };

        InitializeNumericEdit(IDC_LIGHTNESS_THRESHOLD, (int64_t) std::lround(_State->_LightnessThreshold * 100.f));
        InitializeSpinControl(IDC_LIGHTNESS_THRESHOLD_SPIN, (int) std::lround(_State->_LightnessThreshold * 100.f), (int) std::lround(MinLightnessThreshold * 100.f), (int) std::lround(MaxLightnessThreshold * 100.f), Accel, std::size(Accel));
    }
    {
        auto w = (CComboBox) GetDlgItem(IDC_COLOR_ORDER);

        w.ResetContent();

        for (const auto & x : { L"None", L"Increasing hue", L"Decreasing hue", L"Increasing lightness", L"Decreasing lightness", L"Increasing saturation", L"Decreasing saturation", L"Dark to light", L"Light to dark" })
            w.AddString(x);

        assert(w.GetCount() == (int) ColorOrder::Max + 1);

        w.SetCurSel((int) _State->_ColorOrder);
    }
    {
        UDACCEL Accel[] =
        {
            { 1,  1 },
            { 2,  5 },
            { 3, 10 },
        };

        InitializeNumericEdit(IDC_ARTWORK_OPACITY, (int64_t) std::lround(_State->_ArtworkOpacity * 100.f));
        InitializeSpinControl(IDC_ARTWORK_OPACITY_SPIN, (int) std::lround(_State->_ArtworkOpacity * 100.f), (int) std::lround(MinArtworkOpacity * 100.f), (int) std::lround(MaxArtworkOpacity * 100.f), Accel, std::size(Accel));
    }
    {
        auto w = (CComboBox) GetDlgItem(IDC_ARTWORK_TYPE);

        w.ResetContent();

        for (const auto & x : { L"Front", L"Back", L"Disc", L"Icon", L"Artist" })
            w.AddString(x);

        assert(w.GetCount() == (int) ArtworkType::Max + 1);

        w.SetCurSel((int) _State->_ArtworkType);
    }
    {
        GetDlgItem(IDC_ARTWORK_FILE_PATH).SetWindowTextW(_State->_ArtworkFilePath.c_str());
    }

    // Component
    {
        auto w = (CComboBox) GetDlgItem(IDC_LOG_LEVEL);

        w.ResetContent();

        int i = -1;

        for (const auto & Text : { L"Never", L"Fatal", L"Error", L"Warn", L"Info", L"Debug", L"Trace", L"Always", })
        {
            w.AddString(Text);

            if (++i == CfgLogLevel)
                w.SetCurSel((int) i);
        }

        assert(w.GetCount() == (int) LogLevel::Max + 1);

        SendDlgItemMessageW(IDC_SHOW_WINDOW_FUNCTION, BM_SETCHECK, _State->_ShowWindowFunction);
        SendDlgItemMessageW(IDC_SHOW_WEIGHING_FUNCTION, BM_SETCHECK, _State->_ShowWeighingFunction);
    }

    UpdateControls();

    _DirtyEdits.clear();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void common_page_t::UpdateControls() noexcept
{
    const bool IsSpectrum     = (_State->_VisualizationType == VisualizationType::Bars) || (_State->_VisualizationType == VisualizationType::Curve);
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);

    // Common
    const bool SupportsFFT = !(IsPeakMeter || IsBalanceMeter || IsOscilloscope || IsBitMeter || IsTester);

    for (const auto Id : { IDC_SMOOTHING_METHOD, IDC_SHOW_TOOLTIPS, IDC_SUPPRESS_MIRROR_IMAGE })
        GetDlgItem(Id).EnableWindow(SupportsFFT);

    GetDlgItem(IDC_ALT_FULLSCREEN_ANIMATION).EnableWindow(_State->_AltFullscreen);

    // Smoothing
    GetDlgItem(IDC_SMOOTHING_FACTOR).EnableWindow(SupportsFFT && (_State->_SmoothingMethod != SmoothingMethod::None));

    // Artwork
    const bool SupportsArtworkOnBackground = !(IsPeakMeter || IsBalanceMeter || IsOscilloscope || IsBitMeter);

    GetDlgItem(IDC_ARTWORK_BACKGROUND).EnableWindow(SupportsArtworkOnBackground);

    const bool EnableArtworkOnBackground = SupportsArtworkOnBackground && _State->_ShowArtworkOnBackground;

    for (const auto Id :
    {
        IDC_FIT_MODE, IDC_FIT_WINDOW,
        IDC_ARTWORK_OPACITY, IDC_ARTWORK_OPACITY_SPIN,
        IDC_ARTWORK_BLUR_SIGMA, IDC_ARTWORK_BLUR_SIGMA_SLIDER,
        IDC_ARTWORK_FILE_PATH
    })
        GetDlgItem(Id).EnableWindow(EnableArtworkOnBackground);

    GetDlgItem(IDC_ALLOW_UPSCALING).EnableWindow(EnableArtworkOnBackground && (_State->_FitMode != FitMode::Free));

    // Diagnostics
    GetDlgItem(IDC_SHOW_WINDOW_FUNCTION)  .EnableWindow(IsSpectrum);
    GetDlgItem(IDC_SHOW_WEIGHING_FUNCTION).EnableWindow(IsSpectrum && (_State->_WeightingType != WeightingType::None));
}

/// <summary>
/// Terminates the controls of the dialog.
/// </summary>
/// <remarks>This is necessary to release the DirectX resources in case the control gets recreated later on.</remarks>
void common_page_t::TerminateControls() noexcept
{
    _DirtyEdits.clear();

    for (auto & Iter : _NumericEdits)
        Iter->Terminate();

    _NumericEdits.clear();
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void common_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
{
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    const auto cb = (CComboBox) w;

    const int SelectedIndex = cb.GetCurSel();

    switch (id)
    {
        default:
            return;

        case IDC_SMOOTHING_METHOD:
        {
            _State->_SmoothingMethod = (SmoothingMethod) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_COLOR_ORDER:
        {
            _State->_ColorOrder = (ColorOrder) SelectedIndex;
            break;
        }

        case IDC_ARTWORK_TYPE:
        {
            _State->_ArtworkType = (ArtworkType) SelectedIndex;
            break;
        }

        case IDC_FIT_MODE:
        {
            _State->_FitMode = (FitMode) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_LOG_LEVEL:
        {
            CfgLogLevel = (int64_t) SelectedIndex;

            Log.SetLevel((LogLevel) CfgLogLevel.get());

            return;
        }

    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void common_page_t::OnEditChange(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    // Keep incomplete input in the edit control until it loses focus.
    _DirtyEdits.insert(id);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void common_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    CommitEdit(id);
}

/// <summary>
/// Handles the notification when a button is clicked.
/// </summary>
void common_page_t::OnButtonClick(UINT, int id, CWindow) noexcept
{
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    switch (id)
    {
        default:
            return;

        case IDC_SHOW_TOOLTIPS:
        {
            _State->_ShowToolTipsAlways = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_SUPPRESS_MIRROR_IMAGE:
        {
            _State->_SuppressMirrorImage = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_VISUALIZE_DURING_PAUSE:
        {
            _State->_VisualizeDuringPause = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_STOP_RENDERING_WHEN_COVERED:
        {
            _State->_StopRenderingWhenCovered = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_ALT_FULLSCREEN:
        {
            _State->_AltFullscreen = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            return;
        }

        case IDC_ALT_FULLSCREEN_ANIMATION:
        {
            _State->_AltFullscreenAnimation = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            return;
        }

        case IDC_ARTWORK_BACKGROUND:
        {
            _State->_ShowArtworkOnBackground = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_ALLOW_UPSCALING:
        {
            _State->_AllowUpscaling = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_FIT_WINDOW:
        {
            _State->_FitWindow = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_SHOW_WINDOW_FUNCTION:
        {
            _State->_ShowWindowFunction = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_SHOW_WEIGHING_FUNCTION:
        {
            _State->_ShowWeighingFunction = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles a notification from an UpDown control.
/// </summary>
LRESULT common_page_t::OnDeltaPos(LPNMHDR nmhd) noexcept
{
    if (_State == nullptr)
        return 1;

    {
        int EditID = 0;

        switch (nmhd->idFrom)
        {
            case IDC_NUM_ARTWORK_COLORS_SPIN:   EditID = IDC_NUM_ARTWORK_COLORS; break;
            case IDC_LIGHTNESS_THRESHOLD_SPIN:  EditID = IDC_LIGHTNESS_THRESHOLD; break;
            case IDC_ARTWORK_OPACITY_SPIN:      EditID = IDC_ARTWORK_OPACITY; break;
            default:                            return 1;
        }

        CommitEdit(EditID);
    }

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    auto ChangedSettings = ConfigurationChanges::All;
    auto nmud = (LPNMUPDOWN) nmhd;
    int Position = nmud->iPos;
    bool HasChanged = false;

    switch (nmhd->idFrom)
    {
        default:
            return 1;

        case IDC_NUM_ARTWORK_COLORS_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_NumArtworkColors, MinArtworkColors, MaxArtworkColors, nmud->iDelta);
            HasChanged = SetProperty(_State->_NumArtworkColors, (uint32_t) Position);

            SetNumericEdit(IDC_NUM_ARTWORK_COLORS, (int64_t) _State->_NumArtworkColors);
            break;
        }

        case IDC_LIGHTNESS_THRESHOLD_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_LightnessThreshold * 100.f), (int64_t) (MinLightnessThreshold * 100.f), (int64_t) (MaxLightnessThreshold * 100.f), nmud->iDelta);
            HasChanged = SetProperty(_State->_LightnessThreshold, (float) Position / 100.f);

            SetNumericEdit(IDC_LIGHTNESS_THRESHOLD, (int64_t) Position);
            break;
        }

        case IDC_ARTWORK_OPACITY_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_ArtworkOpacity * 100.f), (int64_t) (MinArtworkOpacity * 100.f), (int64_t) (MaxArtworkOpacity * 100.f), nmud->iDelta);
            HasChanged = SetProperty(_State->_ArtworkOpacity, (float) Position / 100.f);

            SetNumericEdit(IDC_ARTWORK_OPACITY, (int64_t) Position);
        }
    }

    // Keep the spinner and buddy edit synchronized without a second default increment.
    CUpDownCtrl(nmud->hdr.hwndFrom).SetPos32(Position);

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return 1;
}

/// <summary>
/// Handles the notification from the track bar.
/// </summary>
LRESULT common_page_t::OnHScroll(UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    if ((LOWORD(wParam) != TB_ENDTRACK) && (LOWORD(wParam) != TB_THUMBTRACK))
        return 1;

    const int ID = ::GetDlgCtrlID((HWND) lParam);
    auto w = (CTrackBarCtrl) GetDlgItem(ID);

    switch (ID)
    {
        case IDC_ARTWORK_BLUR_SIGMA_SLIDER:
        {
            _State->_ArtworkBlurSigma = (FLOAT) w.GetPos() / 10.f;

            SetDlgItemText(IDC_ARTWORK_BLUR_SIGMA, msc::FormatText(L"%.1f pixels", _State->_ArtworkBlurSigma * 3.f).c_str()); // Blur radius = 3 x σ (ref. D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION)
            break;
        }

        default:
            return 1; // Notification not processed
    }

    NotifyParent(ConfigurationChanges::Artwork);

    return 0;
}

/// <summary>
/// Validates and commits a numeric edit control.
/// </summary>
bool common_page_t::CommitEdit(int id) noexcept
{
    if ((_State == nullptr) || (_DirtyEdits.find(id) == _DirtyEdits.end()))
        return false;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    _DirtyEdits.erase(id);

    auto ChangedSettings = ConfigurationChanges::All;

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    const auto Type = (id == IDC_ARTWORK_FILE_PATH) ? NumericType::Unknown : ((id == IDC_NUM_ARTWORK_COLORS) ? NumericType::Integer : NumericType::Real);
    const auto [Integer, Real, IsValid] = ParseNumericValue(Text, Type);

    bool HasChanged = false;

    switch (id)
    {
        default:
        {
            return false;
        }

        // Spectrum Smoothing
        case IDC_SMOOTHING_FACTOR:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_SmoothingFactor, std::clamp(Real, MinSmoothingFactor, MaxSmoothingFactor));

            SetNumericEdit(id, _State->_SmoothingFactor);
            break;
        }

        // Artwork
        case IDC_NUM_ARTWORK_COLORS:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_NumArtworkColors, (uint32_t) std::clamp(Integer, (int64_t) MinArtworkColors, (int64_t) MaxArtworkColors));

            SetNumericEdit(id, (int64_t) _State->_NumArtworkColors);
            SetSpinPosition(IDC_NUM_ARTWORK_COLORS_SPIN, (int) _State->_NumArtworkColors);
            break;
        }

        case IDC_LIGHTNESS_THRESHOLD:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_LightnessThreshold, std::clamp((float) Real / 100.f, MinLightnessThreshold, MaxLightnessThreshold));

            SetNumericEdit(id, (int64_t) std::lround(_State->_LightnessThreshold * 100.f));
            SetSpinPosition(IDC_LIGHTNESS_THRESHOLD_SPIN, (int) std::lround(_State->_LightnessThreshold * 100.f));
            break;
        }

        // Artwork Background
        case IDC_ARTWORK_OPACITY:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_ArtworkOpacity, std::clamp((float) Real / 100.f, MinArtworkOpacity, MaxArtworkOpacity));

            SetNumericEdit(id, (int64_t) std::lround(_State->_ArtworkOpacity * 100.f));
            SetSpinPosition(IDC_ARTWORK_OPACITY_SPIN, (int) std::lround(_State->_ArtworkOpacity * 100.f));
            break;
        }

        case IDC_ARTWORK_FILE_PATH:
        {
            _State->_ArtworkFilePath = Text;
            break;
        }
    }

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return HasChanged;
}
