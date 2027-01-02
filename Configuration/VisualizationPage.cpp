
/** $VER: VisualizationPage.cpp (2027.01.02) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "VisualizationPage.h"
#include "VisualizationPageLayout.h"

#include <cmath>
#include <cstdint>

/// <summary>
/// Initializes the page.
/// </summary>
BOOL visualization_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    CreateChildPages();

    static constexpr std::pair<int, const char *> Tips[] =
    {
        { IDC_VISUALIZATION, "Selects the type of visualization." },

        { IDC_BAR_GAP, "Specifies the gap between the spectrum bars (in pixels)." },

        { IDC_PEAK_MODE, "Determines how to display the peak values." },
        { IDC_HOLD_DURATION, "Determines how long the peak values are held before they fall in seconds." },
        { IDC_FALL_SPEED, "Determines the fall speed of the peak value in dB/s." },
        { IDC_RESET_PEAKS, "Enable to resets the peaks on a track change. Useful when you have set the hold duration to 0 which will keep the peaks visible at their maximum value." },

        { IDC_LED_MODE, "Renders the spectrum bars Peak/RMS and Balance/Correlation meters as LEDs." },
        { IDC_LED_SIZE, "Specifies the size of a LED in pixels." },
        { IDC_LED_GAP, "Specifies the gap between the LEDs in pixels." },
        { IDC_LED_INTEGRAL_SIZE, "Renders the LEDs as full blocks." },

        { IDC_INNER_RADIUS, "Sets the inner radius as a percentage of the smallest side of the graph area." },
        { IDC_OUTER_RADIUS, "Sets the outer radius as a percentage of the smallest side of the graph area." },
        { IDC_ANGULAR_VELOCITY, "Sets the angular velocity of the rotation in degrees per second. Positive values result in clockwise rotation; negative values in anti-clockwise rotation." },

        { IDC_BIT_METER_MODE, "Determines the mode of the bit meter visualization." },
        { IDC_BITS_PER_INTEGER, "Specifies the number of bits represented by each integer in Integer mode." },
        { IDC_OPACITY_MODE, "Renders the bit occurancy using opacity." },

        { IDC_SCROLLING_SPECTROGRAM, "Activates scrolling of the spectrogram." },
        { IDC_HORIZONTAL_SPECTROGRAM, "Renders the spectrogram horizontally." },
        { IDC_SPECTRUM_BAR_METRICS, "Uses the same rounding algorithm as when displaying spectrum bars. This makes it easier to align a vertical spectrogram with a spectrum bar visualization." },
        { IDC_SPECTROGRAM_LEGEND, "Shows a color legend on the spectrogram." },

        { IDC_HORIZONTAL_PEAK_METER, "Renders the Peak/RMS meter horizontally." },
        { IDC_RMS_PLUS_3, "Enables RMS readings compliant with IEC 61606:1997 / AES17-1998 standard (RMS +3)." },
        { IDC_CENTER_SCALE, "Renders a scale between the meter bars" },
        { IDC_SCALE_LINES, "Renders a scale line on the background of the meter bars" },
        { IDC_RMS_WINDOW, "Specifies the duration of each RMS measurement." },
        { IDC_PEAK_BAR_GAP, "Specifies the gap between the Peak/RMS meter bars (in pixels)." },
        { IDC_MAX_BAR_SIZE, "Specifies the max. size of a meter bar (in pixels). Use 0 to remove constraint." },

        { IDC_HORIZONTAL_LEVEL_METER, "Renders the Balance/Correlation meter horizontally." },

        { IDC_XY_MODE, "Enables X/Y mode." },
        { IDC_X_GAIN, "Specifies the input gain applied to the X signal." },
        { IDC_Y_GAIN, "Specifies the input gain applied to the Y signal." },
        { IDC_ROTATION, "Specifies the rotation angle of the signal in degrees." },
        { IDC_FRAME_COUNT, "Specifies the number of audio frames that will be used by the oscilloscope and goniometer per screen update." },
        { IDC_PHOSPHOR_DECAY, "Enables a phosphor decay effect simulation of analog oscilloscopes." },
        { IDC_BLUR_SIGMA, "Specifies the number of pixels used for the Gaussian blur. A higher value increases the blurring." },
        { IDC_AFTERGLOW, "Specifies the afterglow of the dispay in ms. Use lower values for a shorter afterglow." },
        { IDC_DOWNMIX, "Enable this setting to downmix the input audio of the oscilloscope to mono." },
        { IDC_ZERO_CROSSING, "Enables a zero trigger to synchronize the oscilloscope display to the signal's zero crossings, creating a stable and readable waveform display." },

        { IDC_GONIOMETER_MODE, "Selects the goniometer mode." },
        { IDC_LOW_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the low band points." },
        { IDC_MID_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the middle band points." },
        { IDC_HIGH_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the high band points." },

        { IDC_EFFECT_CATEGORY,      "Specifies the eye candy effect category." },
        { IDC_EFFECT,               "Selects the eye candy effect." },

        { IDC_EFFECT_QUALITY,       "Configures the overall parameters that control the render quality of the effect." },
        { IDC_EFFECT_SPEED,         "Configures the overall parameters that control the render speed of the effect." },
        { IDC_EFFECT_BRIGHTNESS,    "Configures the overall parameters that control the brightness of the effect." },
        { IDC_EFFECT_DENSITY,       "Configures the overall parameters that control the density of the effect." },
    };

    // Register tooltips for the parent dialog and all child dialog pages.
    const auto AddToolTips = [&](HWND hPage) -> void
    {
        if (hPage == nullptr)
            return;

        for (const auto & [Id, Text] : Tips)
        {
            const HWND hControl = ::GetDlgItem(hPage, Id);

            if (hControl == nullptr)
                continue;

            _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) hControl, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));
        }
    };

    AddToolTips(m_hWnd);

    for (const auto hPage : _ChildPages)
        AddToolTips(hPage);

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void visualization_page_t::InitializeControls() noexcept
{
    // Initialize every control instance, including IDs reused by different child dialogs.
    for (const auto hPage : _ChildPages)
    {
        if (hPage != nullptr)
            InitializeChildControls(hPage);
    }

    // Visualization Type
    {
        const WCHAR * Names[] =
        {
            L"Spectrum Bars", L"Spectrum Curve",
            L"Spectrogram",
            L"Peak/RMS Meter",
            L"Balance/Correlation Meter",
            L"Radial Spectrum Bars", L"Radial Spectrum Curve",
            L"Oscilloscope",
            L"Bit Meter",
            L"Goniometer",
            L"Eye Candy",
        #if defined(_DEBUG)
            L"Tester",
            L"D3D Tester",
        #endif
        };

        auto w = (CComboBox) GetDlgItem(IDC_VISUALIZATION);

        w.ResetContent();

        for (const auto & x : Names)
            w.AddString(x);

        w.SetCurSel((int) _State->_VisualizationType);
    }

    UpdateControls();

    _DirtyEdits.clear();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void visualization_page_t::UpdateControls() noexcept
{
    ShowChildPages();

    const auto EnablePageItem = [&](int id, bool enable) -> void
    {
        const HWND hWnd = ::GetDlgItem(_CurrentPage, id);

        if (hWnd != nullptr)
            ::EnableWindow(hWnd, (BOOL) enable);
    };

    const bool IsBars         = (_State->_VisualizationType == VisualizationType::Bars);
    const bool IsCurve        = (_State->_VisualizationType == VisualizationType::Curve);
    const bool IsRadialBars   = (_State->_VisualizationType == VisualizationType::RadialBars);
    const bool IsRadialCurve  = (_State->_VisualizationType == VisualizationType::RadialCurve);
    const bool IsSpectrogram  = (_State->_VisualizationType == VisualizationType::Spectrogram);
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsGoniometer   = (_State->_VisualizationType == VisualizationType::Goniometer);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsEyeCandy     = (_State->_VisualizationType == VisualizationType::EyeCandy);

//  const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);

    const bool HasPeaks = IsBars || IsCurve || IsRadialBars || IsRadialCurve || IsPeakMeter || IsBalanceMeter;
    const bool HasLEDs  = IsBars || IsPeakMeter || IsBalanceMeter;

    const bool IsRadial = IsRadialBars || IsRadialCurve;

    // Spectrum Bars
    EnablePageItem(IDC_BAR_GAP,                 IsBars);

    // Peak Indicators
    EnablePageItem(IDC_PEAK_MODE,               HasPeaks);

    EnablePageItem(IDC_HOLD_DURATION,           HasPeaks                     && (_State->_PeakMode != PeakMode::None));
    EnablePageItem(IDC_FALL_SPEED,              (HasPeaks || IsBalanceMeter) && (_State->_PeakMode != PeakMode::None));

    EnablePageItem(IDC_RESET_PEAKS,             HasPeaks);

    // LEDs
    EnablePageItem(IDC_LED_MODE,                HasLEDs);

    EnablePageItem(IDC_LED_SIZE,                HasLEDs && _State->_LEDMode);
    EnablePageItem(IDC_LED_GAP,                 HasLEDs && _State->_LEDMode);
    EnablePageItem(IDC_LED_INTEGRAL_SIZE,       HasLEDs && _State->_LEDMode);

    // Radial Bars / Radial Curve
    EnablePageItem(IDC_INNER_RADIUS,            IsRadial);
    EnablePageItem(IDC_OUTER_RADIUS,            IsRadial);
    EnablePageItem(IDC_ANGULAR_VELOCITY,        IsRadial);

    // Bit Meter
    EnablePageItem(IDC_BIT_METER_MODE,          IsBitMeter);
    EnablePageItem(IDC_BITS_PER_INTEGER,        IsBitMeter && (_State->_BitMeterMode == BitMeterMode::Integer));
    EnablePageItem(IDC_OPACITY_MODE,            IsBitMeter);
 
    // Spectrogram
    EnablePageItem(IDC_SCROLLING_SPECTROGRAM,   IsSpectrogram);
    EnablePageItem(IDC_HORIZONTAL_SPECTROGRAM,  IsSpectrogram);
    EnablePageItem(IDC_SPECTRUM_BAR_METRICS,    IsSpectrogram && !_State->_IsHorizontalSpectrogram);
    EnablePageItem(IDC_SPECTROGRAM_LEGEND,      IsSpectrogram);

    // Peak/RMS Meter
    for (const auto & Iter :
    {
        IDC_HORIZONTAL_PEAK_METER,
        IDC_RMS_PLUS_3,
        IDC_CENTER_SCALE,
        IDC_SCALE_LINES,

        IDC_RMS_WINDOW,
        IDC_RMS_WINDOW_SPIN,
        IDC_PEAK_BAR_GAP,
        IDC_MAX_BAR_SIZE,
    })
        EnablePageItem(Iter, IsPeakMeter);

    // Balance/Correlation Meter
    EnablePageItem(IDC_HORIZONTAL_LEVEL_METER,  IsBalanceMeter);

    // Oscilloscope / Goniometer
    EnablePageItem(IDC_XY_MODE,                 IsOscilloscope);

    EnablePageItem(IDC_X_GAIN,                  (IsOscilloscope && _State->_XYMode) || IsGoniometer);
    EnablePageItem(IDC_Y_GAIN,                  IsOscilloscope || IsGoniometer);                        // Available in both oscilloscope modes.
    EnablePageItem(IDC_ROTATION,                (IsOscilloscope && _State->_XYMode));
    EnablePageItem(IDC_FRAME_COUNT,             IsOscilloscope || IsGoniometer);                        // Available in both oscilloscope modes.

    EnablePageItem(IDC_PHOSPHOR_DECAY,          IsOscilloscope || IsGoniometer);

    EnablePageItem(IDC_BLUR_SIGMA,              (IsOscilloscope ||IsGoniometer) && _State->_HasPhosphorDecay);
    EnablePageItem(IDC_AFTERGLOW,               (IsOscilloscope ||IsGoniometer) && _State->_HasPhosphorDecay);

    EnablePageItem(IDC_DOWNMIX,                 IsOscilloscope && !_State->_XYMode);
    EnablePageItem(IDC_ZERO_CROSSING,           IsOscilloscope);

    for (const auto & Iter :
    {
        IDC_GONIOMETER_MODE,
        IDC_LOW_VISUAL_GAIN,
        IDC_MID_VISUAL_GAIN,
        IDC_HIGH_VISUAL_GAIN,
    })
        EnablePageItem(Iter, IsGoniometer);

    if (IsEyeCandy)
        UpdateEffect();

    for (const auto & Iter :
    {
        IDC_EFFECT_CATEGORY,
        IDC_EFFECT,
        IDC_EFFECT_QUALITY,
        IDC_EFFECT_SPEED,
        IDC_EFFECT_BRIGHTNESS,
        IDC_EFFECT_DENSITY,
    })
        EnablePageItem(Iter, IsEyeCandy);
}

/// <summary>
/// Updates the Effects combobox.
/// </summary>
void visualization_page_t::UpdateEffect() noexcept
{
    const auto Category = EffectCategories[(size_t) _State->_EffectCategoryId];

    auto w = CComboBox(::GetDlgItem(_CurrentPage, IDC_EFFECT));

    w.ResetContent();

    for (const auto & x : Category.Effects)
        w.AddString(x.Name.c_str());

    auto it = std::ranges::find_if(Category.Effects, [&](effect_descriptor_t ed) { return ed.Id == _State->_EffectId; });

    if (it != Category.Effects.end())
        w.SetCurSel((int) std::ranges::distance(Category.Effects.begin(), it));
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void visualization_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
{
    assert(_State);

    auto ChangedSettings = ConfigurationChanges::All;

    const int SelectedIndex = (int) ::SendMessageW(w, CB_GETCURSEL, 0, 0);

    switch (id)
    {
        default:
            return;

        case IDC_VISUALIZATION:
        {
            _State->_VisualizationType = (VisualizationType) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_BIT_METER_MODE:
        {
            _State->_BitMeterMode = (BitMeterMode) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_PEAK_MODE:
        {
            _State->_PeakMode = (PeakMode) SelectedIndex;

            UpdateControls();
            ChangedSettings = ConfigurationChanges::Renderer;

            break;
        }

        case IDC_GONIOMETER_MODE:
        {
            _State->_GoniometerColorMode = (goniometer::ColorMode) SelectedIndex;

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }
        case IDC_EFFECT_CATEGORY:
        {
            _State->_EffectCategoryId = (EyeCandy::Category) SelectedIndex;

            const auto Category = EffectCategories[(size_t) _State->_EffectCategoryId];

            _State->_EffectId = Category.Effects[0].Id;

            UpdateEffect();

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_EFFECT:
        {
            const auto Category = EffectCategories[(size_t) _State->_EffectCategoryId];

            _State->_EffectId = Category.Effects[(size_t) SelectedIndex].Id;

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_EFFECT_QUALITY:
        {
            _State->_EffectQuality = (EyeCandy::Quality) SelectedIndex;
            break;
        }

        case IDC_EFFECT_SPEED:
        {
            _State->_EffectSpeed = (EyeCandy::Speed) SelectedIndex;
            break;
        }

        case IDC_EFFECT_BRIGHTNESS:
        {
            _State->_EffectBrightness = (EyeCandy::Brightness) SelectedIndex;
            break;
        }

        case IDC_EFFECT_DENSITY:
        {
            _State->_EffectDensity = (EyeCandy::Density) SelectedIndex;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when a button is clicked.
/// </summary>
void visualization_page_t::OnButtonClick(UINT, int id, CWindow w) noexcept
{
    if (_State == nullptr)
        return;

    const bool IsChecked = (::SendMessageW(w, BM_GETCHECK, 0, 0) == BST_CHECKED);

    auto ChangedSettings = ConfigurationChanges::All;

    switch (id)
    {
        default:
            return;

        case IDC_RESET_PEAKS:
        {
            _State->_ResetPeaksOnTrackChange = IsChecked;

            UpdateControls();
            break;
        }

        case IDC_LED_MODE:
        {
            _State->_LEDMode = IsChecked;

            UpdateControls();
            break;
        }

        case IDC_LED_INTEGRAL_SIZE:
        {
            _State->_LEDIntegralSize = IsChecked;
            break;
        }

        case IDC_SCROLLING_SPECTROGRAM:
        {
            _State->_IsScrollingSpectrogram = IsChecked;
            break;
        }

        case IDC_HORIZONTAL_SPECTROGRAM:
        {
            _State->_IsHorizontalSpectrogram = IsChecked;

            UpdateControls();
            break;
        }

        case IDC_SPECTRUM_BAR_METRICS:
        {
            _State->_UseSpectrumBarMetrics = IsChecked;
            break;
        }

        case IDC_SPECTROGRAM_LEGEND:
        {
            _State->_SpectrogramLegend = IsChecked;
            break;
        }

        case IDC_OPACITY_MODE:
        {
            _State->_OpacityMode = IsChecked;

            ChangedSettings = ConfigurationChanges::Layout;
            break;
        }

        case IDC_HORIZONTAL_PEAK_METER:
        {
            _State->_IsHorizontalPeakMeter = IsChecked;
            break;
        }

        case IDC_RMS_PLUS_3:
        {
            _State->_HasRMSPlus3 = IsChecked;
            break;
        }

        case IDC_CENTER_SCALE:
        {
            _State->_HasCenterScale = IsChecked;
            break;
        }

        case IDC_SCALE_LINES:
        {
            _State->_HasScaleLines = IsChecked;
            break;
        }

        case IDC_HORIZONTAL_LEVEL_METER:
        {
            _State->_IsHorizontalLevelMeter = IsChecked;

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_XY_MODE:
        {
            _State->_XYMode = IsChecked;

            UpdateControls();

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_PHOSPHOR_DECAY:
        {
            _State->_HasPhosphorDecay = IsChecked;

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_DOWNMIX:
        {
            _State->_Downmix = IsChecked;

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_ZERO_CROSSING:
        {
            _State->_ZeroCrossingTrigger = IsChecked;

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles a notification from an UpDown control.
/// </summary>
LRESULT visualization_page_t::OnDeltaPos(LPNMHDR nmhd) noexcept
{
    if ((_State == nullptr) || (nmhd->idFrom != IDC_RMS_WINDOW_SPIN))
        return 1;

    // Commit the changes to the editbox.
    const HWND hEdit = CUpDownCtrl(nmhd->hwndFrom).GetBuddy();

    if (hEdit == nullptr)
        return 1;

    CommitEdit(hEdit, ::GetDlgCtrlID(hEdit));

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    auto ChangedSettings = ConfigurationChanges::All;
    auto nmud = (LPNMUPDOWN) nmhd;
    int Position = nmud->iPos;
    bool HasChanged = false;

    switch (nmhd->idFrom)
    {
        default:
            return 1;

        case IDC_RMS_WINDOW_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_RMSWindow * 1000.), (int64_t) std::lround(MinRMSWindow * 1000.), (int64_t) std::lround(MaxRMSWindow * 1000.), nmud->iDelta);

            HasChanged = SetProperty(_State->_RMSWindow, (double) Position / 1000.);

            SetNumericEdit(hEdit, _State->_RMSWindow, 0, 3);
            break;
        }
    }

    // Keep the spinner and buddy edit synchronized without a second default increment.
    CUpDownCtrl(nmud->hdr.hwndFrom).SetPos32(Position);

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return 1;
}

/// <summary>
/// Validates and commits a numeric edit control.
/// </summary>
bool visualization_page_t::CommitEdit(HWND hControl, int id) noexcept
{
    if ((_State == nullptr) || (_DirtyEdits.find(hControl) == _DirtyEdits.end()))
        return false;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    _DirtyEdits.erase(hControl);

    auto ChangedSettings = ConfigurationChanges::All;

    WCHAR Text[MAX_PATH] = { };

    (void) ::GetWindowTextW(hControl, Text, std::size(Text));

    const bool IsInteger = (id == IDC_BITS_PER_INTEGER) || (id == IDC_FRAME_COUNT);
    const auto [Integer, Real, IsValid] = ParseNumericValue(Text, IsInteger ? NumericType::Integer : NumericType::Real);

    bool HasChanged = false;

    switch (id)
    {
        case IDC_BAR_GAP:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BarGap, (float) std::clamp(Real, (double) MinBarGap, (double) MaxBarGap));

            SetNumericEdit(hControl, (int64_t) std::lround(_State->_BarGap));
            break;
        }

        case IDC_HOLD_DURATION:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_HoldDuration, (double) std::clamp(Real, (double) MinHoldDuration, (double) MaxHoldDuration));

            SetNumericEdit(hControl, _State->_HoldDuration, 0, 1);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_FALL_SPEED:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FallSpeed, (double) std::clamp(Real, (double) MinFallSpeed, (double) MaxFallSpeed));

            SetNumericEdit(hControl, _State->_FallSpeed, 0, 1);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_LED_SIZE:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_LEDLight, (float) std::clamp(Real, (double) MinLEDSize, (double) MaxLEDSize));

            SetNumericEdit(hControl, _State->_LEDLight, 0, 0);
            break;
        }

        case IDC_LED_GAP:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_LEDGap, (float) std::clamp(Real, (double) MinLEDGap, (double) MaxLEDGap));

            SetNumericEdit(hControl, _State->_LEDGap, 0, 0);
            break;
        }

        case IDC_INNER_RADIUS:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_InnerRadius, (float) (std::clamp(Real, (double) MinInnerRadius, (double) MaxInnerRadius) / 100.));

            SetNumericEdit(hControl, _State->_InnerRadius * 100., 0, 1);
            break;
        }

        case IDC_OUTER_RADIUS:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_OuterRadius, (float) (std::clamp(Real, (double) MinInnerRadius, (double) MaxInnerRadius) / 100.));

            SetNumericEdit(hControl, _State->_OuterRadius * 100., 0, 1);
            break;
        }

        case IDC_ANGULAR_VELOCITY:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_AngularVelocity, (float) std::clamp(Real, (double) MinAngularVelocity, (double) MaxAngularVelocity));

            SetNumericEdit(hControl, _State->_AngularVelocity, 0, 1);
            break;
        }

        case IDC_BITS_PER_INTEGER:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BitsPerInteger, (uint8_t) std::clamp(Integer, (int64_t) MinBitsPerInteger, (int64_t) MaxBitsPerInteger));

            SetNumericEdit(hControl, (int64_t) _State->_BitsPerInteger);
            break;
        }

        case IDC_RMS_WINDOW:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_RMSWindow, (double) std::clamp(Real, (double) MinRMSWindow, (double) MaxRMSWindow));

            SetNumericEdit(hControl, _State->_RMSWindow, 0, 3);

            SetSpinPosition(hControl, (int) std::lround(_State->_RMSWindow * 1000.));
            break;
        }

        case IDC_PEAK_BAR_GAP:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_PeakBarGap, (float) std::clamp(Real, (double) MinBarGap, (double) MaxBarGap));

            SetNumericEdit(hControl, (int64_t) std::lround(_State->_PeakBarGap));
            break;
        }

        case IDC_MAX_BAR_SIZE:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MaxBarSize, (float) std::clamp(Real, (double) MinBarSize, (double) MaxBarSize));

            SetNumericEdit(hControl, (int64_t) std::lround(_State->_MaxBarSize));
            break;
        }

        case IDC_X_GAIN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_XInputGain, (double) std::clamp(Real, (double) MinXGain, (double) MaxXGain));

            SetNumericEdit(hControl, _State->_XInputGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_Y_GAIN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_YInputGain, (double) std::clamp(Real, (double) MinYGain, (double) MaxYGain));

            SetNumericEdit(hControl, _State->_YInputGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_ROTATION:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_Rotation, (float) std::clamp(Real, (double) MinRotation, (double) MaxRotation));

            SetNumericEdit(hControl, _State->_Rotation, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_FRAME_COUNT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FrameCount, (uint32_t) std::clamp(Integer, (int64_t) MinFrameCount, (int64_t) MaxFrameCount));

            SetNumericEdit(hControl, (int64_t) _State->_FrameCount);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_BLUR_SIGMA:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BlurSigma, (float) std::clamp(Real, (double) MinBlurSigma, (double) MaxBlurSigma));

            SetNumericEdit(hControl, _State->_BlurSigma, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_AFTERGLOW:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_Afterglow, (float) std::clamp(Real, (double) MinAfterGlow, (double) MaxAfterglow));

            SetNumericEdit(hControl, _State->_Afterglow, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_LOW_VISUAL_GAIN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_LowVisualGain, (double) std::clamp(Real, (double) MinVisualGain, (double) MaxVisualGain));

            SetNumericEdit(hControl, _State->_LowVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_MID_VISUAL_GAIN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MidVisualGain, (double) std::clamp(Real, (double) MinVisualGain, (double) MaxVisualGain));

            SetNumericEdit(hControl, _State->_MidVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_HIGH_VISUAL_GAIN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_HighVisualGain, (double) std::clamp(Real, (double) MinVisualGain, (double) MaxVisualGain));

            SetNumericEdit(hControl, _State->_HighVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        default:
            return false;
    }

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return HasChanged;
}

/// <summary>
/// Refreshes the controls of a child page when it becomes visible.
/// </summary>
void visualization_page_t::InitializeChildControls(HWND hPage) noexcept
{
    if (_State == nullptr)
        return;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    for (auto hControl = ::GetWindow(hPage, GW_CHILD); hControl != nullptr; hControl = ::GetWindow(hControl, GW_HWNDNEXT))
    {
        const int ID = ::GetDlgCtrlID(hControl);

        switch (ID)
        {
            case IDC_RESET_PEAKS:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_ResetPeaksOnTrackChange, 0);
                break;
            }

            case IDC_LED_MODE:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_LEDMode, 0);
                break;
            }

            case IDC_LED_INTEGRAL_SIZE:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_LEDIntegralSize, 0);
                break;
            }

            case IDC_OPACITY_MODE:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_OpacityMode, 0);
                break;
            }

            case IDC_SCROLLING_SPECTROGRAM:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_IsScrollingSpectrogram, 0);
                break;
            }

            case IDC_HORIZONTAL_SPECTROGRAM:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_IsHorizontalSpectrogram, 0);
                break;
            }

            case IDC_SPECTRUM_BAR_METRICS:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_UseSpectrumBarMetrics, 0);
                break;
            }

            case IDC_SPECTROGRAM_LEGEND:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_SpectrogramLegend, 0);
                break;
            }

            case IDC_HORIZONTAL_PEAK_METER:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_IsHorizontalPeakMeter, 0);
                break;
            }

            case IDC_RMS_PLUS_3:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_HasRMSPlus3, 0);
                break;
            }

            case IDC_CENTER_SCALE:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_HasCenterScale, 0);
                break;
            }

            case IDC_SCALE_LINES:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_HasScaleLines, 0);
                break;
            }

            case IDC_HORIZONTAL_LEVEL_METER:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_IsHorizontalLevelMeter, 0);
                break;
            }

            case IDC_XY_MODE:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_XYMode, 0);
                break;
            }

            case IDC_PHOSPHOR_DECAY:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_HasPhosphorDecay, 0);
                break;
            }

            case IDC_DOWNMIX:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_Downmix, 0);
                break;
            }

            case IDC_ZERO_CROSSING:
            {
                ::SendMessageW(hControl, BM_SETCHECK, _State->_ZeroCrossingTrigger, 0);
                break;
            }

            case IDC_PEAK_MODE:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & Name : { L"None", L"Classic", L"Gravity", L"AIMP", L"Fade Out", L"Fading AIMP" })
                        ComboBox.AddString(Name);
                }

                ComboBox.SetCurSel((int) _State->_PeakMode);
                break;
            }

            case IDC_BIT_METER_MODE:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & Name : { L"Floating-point", L"Integer" })
                        ComboBox.AddString(Name);
                }

                ComboBox.SetCurSel((int) _State->_BitMeterMode);
                break;
            }

            case IDC_GONIOMETER_MODE:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & Name : { L"Mono", L"RGB", L"Triband" })
                        ComboBox.AddString(Name);
                }

                ComboBox.SetCurSel((int) _State->_GoniometerColorMode);
                break;
            }

            // Effect Category
            case IDC_EFFECT_CATEGORY:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & x : EffectCategories)
                        ComboBox.AddString(x.Name.c_str());
                }

                auto it = std::ranges::find_if(EffectCategories, [&](effect_category_t ec) { return ec.Id == _State->_EffectCategoryId; });

                if (it != EffectCategories.end())
                    ComboBox.SetCurSel((int) std::ranges::distance(EffectCategories.begin(), it));

                break;
            }

            // Effect Quality
            case IDC_EFFECT_QUALITY:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & x : { L"Low", L"Medium", L"High" })
                        ComboBox.AddString(x);
                }

                ComboBox.SetCurSel((int) _State->_EffectQuality);
                break;
            }

            // Effect Speed
            case IDC_EFFECT_SPEED:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & x : { L"Slow", L"Normal", L"Fast" })
                        ComboBox.AddString(x);
                }

                ComboBox.SetCurSel((int) _State->_EffectSpeed);
                break;
            }

            // Effect Brightness
            case IDC_EFFECT_BRIGHTNESS:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & x : { L"Low", L"Medium", L"High" })
                        ComboBox.AddString(x);
                }

                ComboBox.SetCurSel((int) _State->_EffectBrightness);
                break;
            }

            // Effect Density
            case IDC_EFFECT_DENSITY:
            {
                auto ComboBox = CComboBox(hControl);

                if (ComboBox.GetCount() == 0)
                {
                    for (const auto & x : { L"Low", L"Medium", L"High" })
                        ComboBox.AddString(x);
                }

                ComboBox.SetCurSel((int) _State->_EffectDensity);
                break;
            }

            case IDC_RMS_WINDOW:
            {
                InitializeNumericEdit(hControl, _State->_RMSWindow, 0, 3);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_RMSWindow, 0, 3)));

                break;
            }

            case IDC_RMS_WINDOW_SPIN:
            {
                UDACCEL Accel[] =
                {
                    { 1,  100 }, // 100ms
                    { 2,  500 }, // 500ms
                    { 3, 1000 }, // 1s
                };

                InitializeSpinControl(hControl, (int) std::lround(_State->_RMSWindow * 1000.), (int) std::lround(MinRMSWindow * 1000.), (int) std::lround(MaxRMSWindow * 1000.), Accel, std::size(Accel));
                break;
            }

            case IDC_BAR_GAP:
            {
                InitializeNumericEdit(hControl, (int64_t) _State->_BarGap);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_int((int64_t) _State->_BarGap)));
                break;
            }

            case IDC_BITS_PER_INTEGER:
            {
                InitializeNumericEdit(hControl, (int64_t) _State->_BitsPerInteger);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_int((int64_t) _State->_BitsPerInteger)));
                break;
            }

            case IDC_PEAK_BAR_GAP:
            {
                InitializeNumericEdit(hControl, (int64_t) _State->_PeakBarGap);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_int((int64_t) _State->_PeakBarGap)));
                break;
            }

            case IDC_MAX_BAR_SIZE:
            {
                InitializeNumericEdit(hControl, (int64_t) _State->_MaxBarSize);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_int((int64_t) _State->_MaxBarSize)));
                break;
            }

            case IDC_FRAME_COUNT:
            {
                InitializeNumericEdit(hControl, (int64_t) _State->_FrameCount);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_int((int64_t) _State->_FrameCount)));
                break;
            }

            case IDC_HOLD_DURATION:
            {
                InitializeNumericEdit(hControl, _State->_HoldDuration, 0, 1);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_HoldDuration, 0, 1)));
                break;
            }

            case IDC_FALL_SPEED:
            {
                InitializeNumericEdit(hControl, _State->_FallSpeed, 0, 1);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_FallSpeed, 0, 1)));
                break;
            }

            case IDC_LED_SIZE:
            {
                InitializeNumericEdit(hControl, _State->_LEDLight, 0, 0);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_LEDLight, 0, 0)));
                break;
            }

            case IDC_LED_GAP:
            {
                InitializeNumericEdit(hControl, _State->_LEDGap, 0, 0);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_LEDGap, 0, 0)));
                break;
            }

            case IDC_INNER_RADIUS:
            {
                InitializeNumericEdit(hControl, _State->_InnerRadius * 100., 0, 1);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_InnerRadius * 100., 0, 1)));
                break;
            }

            case IDC_OUTER_RADIUS:
            {
                InitializeNumericEdit(hControl, _State->_OuterRadius * 100., 0, 1);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_OuterRadius * 100., 0, 1)));
                break;
            }

            case IDC_ANGULAR_VELOCITY:
            {
                InitializeNumericEdit(hControl, _State->_AngularVelocity, 0, 1);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_AngularVelocity, 0, 1)));
                break;
            }

            case IDC_X_GAIN:
            {
                InitializeNumericEdit(hControl, _State->_XInputGain);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_XInputGain, 0, 2)));
                break;
            }

            case IDC_Y_GAIN:
            {
                InitializeNumericEdit(hControl, _State->_YInputGain);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_YInputGain, 0, 2)));
                break;
            }

            case IDC_ROTATION:
            {
                InitializeNumericEdit(hControl, _State->_Rotation);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_Rotation, 0, 2)));
                break;
            }

            case IDC_BLUR_SIGMA:
            {
                InitializeNumericEdit(hControl, _State->_BlurSigma);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_BlurSigma, 0, 2)));
                break;
            }

            case IDC_AFTERGLOW:
            {
                InitializeNumericEdit(hControl, _State->_Afterglow);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_Afterglow, 0, 2)));
                break;
            }

            case IDC_LOW_VISUAL_GAIN:
            {
                InitializeNumericEdit(hControl, _State->_LowVisualGain);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_LowVisualGain, 0, 2)));
                break;
            }

            case IDC_MID_VISUAL_GAIN:
            {
                InitializeNumericEdit(hControl, _State->_MidVisualGain);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_MidVisualGain, 0, 2)));
                break;
            }

            case IDC_HIGH_VISUAL_GAIN:
            {
                InitializeNumericEdit(hControl, _State->_HighVisualGain);

                if (!_DirtyEdits.contains(hControl))
                    CEdit(hControl).SetWindowTextW(pfc::wideFromUTF8(pfc::format_float(_State->_HighVisualGain, 0, 2)));
                break;
            }

            default:
                break;
        }
    }
}

/// <summary>
/// Forwards notifications from the child dialog controls to the configuration page.
/// </summary>
INT_PTR CALLBACK visualization_page_t::ChildDialogProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    if (msg == WM_INITDIALOG)
    {
        ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, lParam);

        return TRUE;
    }

    const auto Page = (visualization_page_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

    if (Page == nullptr)
        return FALSE;

    switch (msg)
    {
        case WM_COMMAND:
        {
            ::SendMessageW(Page->m_hWnd, msg, wParam, lParam);

            return TRUE;
        }

        case WM_NOTIFY:
        {
            ::SetWindowLongPtrW(hWnd, DWLP_MSGRESULT, ::SendMessageW(Page->m_hWnd, msg, wParam, lParam));

            return TRUE;
        }
    }

    return FALSE;
}

/// <summary>
/// Creates the visualization-specific child dialog pages.
/// </summary>
void visualization_page_t::CreateChildPages() noexcept
{
    static constexpr int Resources[] =
    {
        IDD_VISUALIZATION_SPECTRUM_BARS,
        IDD_VISUALIZATION_SPECTRUM_CURVE,
        IDD_VISUALIZATION_SPECTROGRAM,
        IDD_VISUALIZATION_PEAK_METER,
        IDD_VISUALIZATION_LEVEL_METER,
        IDD_VISUALIZATION_RADIAL,
        IDD_VISUALIZATION_OSCILLOSCOPE,
        IDD_VISUALIZATION_BIT_METER,
        IDD_VISUALIZATION_EYE_CANDY,
    };

    const auto hInstance = (HINSTANCE) ::GetWindowLongPtrW(m_hWnd, GWLP_HINSTANCE);

    for (size_t i = 0; i < _ChildPages.size(); ++i)
    {
        _ChildPages[i] = ::CreateDialogParamW(hInstance, MAKEINTRESOURCEW(Resources[i]), m_hWnd, ChildDialogProc, (LPARAM) this);

        if (_ChildPages[i] != nullptr)
            _DarkMode.AddDialogWithControls(_ChildPages[i]);
    }
}

/// <summary>
/// Displays only the child page applicable to the selected visualization.
/// </summary>
void visualization_page_t::ShowChildPages() noexcept
{
    const auto Type = _State->_VisualizationType;

    const auto IsBars         = (Type == VisualizationType::Bars);
    const auto IsCurve        = (Type == VisualizationType::Curve);
    const auto IsSpectrogram  = (Type == VisualizationType::Spectrogram);
    const auto IsPeakMeter    = (Type == VisualizationType::PeakMeter);
    const auto IsBalanceMeter = (Type == VisualizationType::BalanceMeter);
    const auto IsRadial       = (Type == VisualizationType::RadialBars)   || (Type == VisualizationType::RadialCurve);
    const auto IsOscilloscope = (Type == VisualizationType::Oscilloscope) || (Type == VisualizationType::Goniometer);
    const auto IsBitMeter     = (Type == VisualizationType::BitMeter);
    const auto IsEyeCandy     = (Type == VisualizationType::EyeCandy);

    const bool IsVisible[] =
    {
        IsBars,
        IsCurve,
        IsSpectrogram,
        IsPeakMeter,
        IsBalanceMeter,
        IsRadial,
        IsOscilloscope,
        IsBitMeter,
        IsEyeCandy,
    };

    for (size_t i = 0; i < _ChildPages.size(); ++i)
    {
        const auto hPage = _ChildPages[i];

        if (hPage == nullptr)
            continue;

        if (!IsVisible[i])
        {
            ::ShowWindow(hPage, SW_HIDE);
            continue;
        }

        _CurrentPage = hPage;

        // Stack the groupboxes vertically, preserving the relative positions of their controls.
        int Y = 0;

        int OffsetX = 0;
        int OffsetY = 0;

        RECT Spacing = { 0, 0, 0, IY };

        ::MapDialogRect(hPage, &Spacing);

        for (auto hControl = ::GetWindow(hPage, GW_CHILD); hControl != nullptr; hControl = ::GetWindow(hControl, GW_HWNDNEXT))
        {
            RECT Position;

            ::GetWindowRect(hControl, &Position);
            ::MapWindowPoints(HWND_DESKTOP, hPage, (LPPOINT) &Position, 2);

            WCHAR ClassName[32] = { };

            ::GetClassNameW(hControl, ClassName, std::size(ClassName));

            const bool IsGroupBox = (::_wcsicmp(ClassName, L"Button") == 0) && ((::GetWindowLongPtrW(hControl, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX);

            if (IsGroupBox)
            {
                OffsetX = -Position.left;
                OffsetY = Y - Position.top;

                Y += Position.bottom - Position.top + Spacing.bottom;
            }

            ::SetWindowPos(hControl, nullptr, Position.left + OffsetX, Position.top + OffsetY, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        }

        if (!::IsWindowVisible(hPage))
            InitializeChildControls(hPage);

        ::ShowWindow(hPage, SW_SHOWNA);
    }
}
