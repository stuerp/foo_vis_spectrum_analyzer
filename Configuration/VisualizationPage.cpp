
/** $VER: VisualizationPage.cpp (2026.11.05) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "VisualizationPage.h"

/// <summary>
/// Initializes the page.
/// </summary>
BOOL visualization_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    static const std::unordered_map<int, const char *> Tips =
    {
        { IDC_VISUALIZATION, "Selects the type of visualization." },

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
        { IDC_BAR_GAP, "Specifies the gap between the Peak/RMS meter bars (in pixels)." },
        { IDC_MAX_BAR_SIZE, "Specifies the max. size of a meter bar (in pixels). Use 0 to remove constraint." },

        { IDC_HORIZONTAL_LEVEL_METER, "Renders the Balance/Correlation meter horizontally." },

        { IDC_XY_MODE, "Enables X/Y mode." },
        { IDC_X_GAIN, "Specifies the input gain applied to the X signal." },
        { IDC_Y_GAIN, "Specifies the input gain applied to the Y signal." },
        { IDC_ROTATION, "Specifies the rotation angle of the signal in degrees." },
        { IDC_FRAME_COUNT, "Specifies the number of audio frames that will be used by the oscilloscope and goniometer per screen update." },
        { IDC_PHOSPHOR_DECAY, "Enables a phosphor decay effect simulation of analog oscilloscopes." },
        { IDC_VELOCITY_BRIGHTNESS, "Dims oscilloscope trace segments according to beam speed. Slow-moving parts stay brighter, like an analog CRT." },
        { IDC_VELOCITY_SENSITIVITY, "Sets the screen-distance-per-second at which trace brightness begins to fall. Lower values produce stronger dimming." },
        { IDC_VELOCITY_CURVE, "Shapes the relationship between speed and brightness. 1 is the current response; higher values make the transition sharper, lower values make dimming more gradual." },
        { IDC_MINIMUM_BRIGHTNESS, "Sets the minimum trace brightness as a percentage, so fast sections never disappear completely." },
        { IDC_BLUR_SIGMA, "Specifies the number of pixels used for the Gaussian blur. A higher value increases the blurring." },
        { IDC_AFTERGLOW, "Specifies the afterglow of the dispay in ms. Use lower values for a shorter afterglow." },
        { IDC_DOWNMIX, "Enable this setting to downmix the input audio of the oscilloscope to mono." },
        { IDC_ZERO_CROSSING, "Enables a zero trigger to synchronize the oscilloscope display to the signal's zero crossings, creating a stable and readable waveform display." },

        { IDC_GONIOMETER_MODE, "Selects the goniometer mode." },
        { IDC_LOW_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the low band points." },
        { IDC_MID_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the middle band points." },
        { IDC_HIGH_VISUAL_GAIN, "Specifies the gain in dB to the intensity of the high band points." },
    };

    for (const auto & [ID, Text] : Tips)
        _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) GetDlgItem(ID).m_hWnd, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void visualization_page_t::InitializeControls() noexcept
{
    // Visualization Type
    {
        const WCHAR * Names[] =
        {
            L"Bars", L"Curve", L"Spectrogram", L"Peak/RMS Meter", L"Balance/Correlation Meter", L"Radial Bars", L"Radial Curve", L"Oscilloscope", L"Bit Meter", L"Goniometer",
            L"Eye Candy",
        #ifdef _DEBUG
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

    // Peak Indicators
    {
        auto w = (CComboBox) GetDlgItem(IDC_PEAK_MODE);

        w.ResetContent();

        for (const auto & x : { L"None", L"Classic", L"Gravity", L"AIMP", L"Fade Out", L"Fading AIMP" })
            w.AddString(x);

        w.SetCurSel((int) _State->_PeakMode);

        SetDouble(IDC_HOLD_DURATION, _State->_HoldDuration, 0, 1);
        SetDouble(IDC_FALL_SPEED, _State->_FallSpeed, 0, 1);

        SendDlgItemMessageW(IDC_RESET_PEAKS, BM_SETCHECK, _State->_ResetPeaksOnTrackChange);
    }

    // LEDs
    {
        SendDlgItemMessageW(IDC_LED_MODE, BM_SETCHECK, _State->_LEDMode);

        SetDouble(IDC_LED_SIZE, _State->_LEDLight, 0, 0);
        SetDouble(IDC_LED_GAP, _State->_LEDGap, 0, 0);

        SendDlgItemMessageW(IDC_LED_INTEGRAL_SIZE, BM_SETCHECK, _State->_LEDIntegralSize);
    }

    // Radial Bars / Radial Curve
    {
        SetDouble(IDC_INNER_RADIUS, _State->_InnerRadius * 100., 0, 1);
        SetDouble(IDC_OUTER_RADIUS, _State->_OuterRadius * 100., 0, 1);
        SetDouble(IDC_ANGULAR_VELOCITY, _State->_AngularVelocity, 0, 1);
    }

    // Bit Meter
    {
        auto w = (CComboBox) GetDlgItem(IDC_BIT_METER_MODE);

        w.ResetContent();

        for (const auto & x : { L"Floating-point", L"Integer" })
            w.AddString(x);

        w.SetCurSel((int) _State->_BitMeterMode);

        SetInteger(IDC_BITS_PER_INTEGER, _State->_BitsPerInteger);

        SendDlgItemMessageW(IDC_OPACITY_MODE, BM_SETCHECK, _State->_OpacityMode);
    }

    // Spectrogram
    {
        SendDlgItemMessageW(IDC_SCROLLING_SPECTROGRAM,  BM_SETCHECK, _State->_IsScrollingSpectrogram);
        SendDlgItemMessageW(IDC_HORIZONTAL_SPECTROGRAM, BM_SETCHECK, _State->_IsHorizontalSpectrogram);
        SendDlgItemMessageW(IDC_SPECTRUM_BAR_METRICS,   BM_SETCHECK, _State->_UseSpectrumBarMetrics);
        SendDlgItemMessageW(IDC_SPECTROGRAM_LEGEND,     BM_SETCHECK, _State->_SpectrogramLegend);
    }

    // Peak/RMS Meter
    {
        SendDlgItemMessageW(IDC_HORIZONTAL_PEAK_METER, BM_SETCHECK, _State->_IsHorizontalPeakMeter);
        SendDlgItemMessageW(IDC_RMS_PLUS_3, BM_SETCHECK, _State->_HasRMSPlus3);
        SendDlgItemMessageW(IDC_CENTER_SCALE, BM_SETCHECK, _State->_HasCenterScale);
        SendDlgItemMessageW(IDC_SCALE_LINES, BM_SETCHECK, _State->_HasScaleLines);

        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_RMS_WINDOW)); _NumericEdits.push_back(ne);

            auto w = ::CUpDownCtrl(GetDlgItem(IDC_RMS_WINDOW_SPIN));

            UDACCEL Accel[] =
            {
                { 1,  100 }, // 100ms
                { 2,  500 }, // 500ms
                { 3, 1000 }, // 1s
            };

            w.SetRange32((int) (MinRMSWindow * 1000.f), (int) (MaxRMSWindow * 1000.f));
            w.SetPos32(0);
            w.SetAccel(_countof(Accel), Accel);

            SetDouble(IDC_RMS_WINDOW, _State->_RMSWindow, 0, 3);
            ((::CUpDownCtrl) GetDlgItem(IDC_RMS_WINDOW_SPIN)).SetPos32((int) (_State->_RMSWindow * 1000.));
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_BAR_GAP)); _NumericEdits.push_back(ne);

            SetInteger(IDC_BAR_GAP, (int64_t) _State->_BarGap);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_MAX_BAR_SIZE)); _NumericEdits.push_back(ne);

            SetInteger(IDC_MAX_BAR_SIZE, (int64_t) _State->_MaxBarSize);
        }
    }

    // Balance/Correlation Meter
    {
        SendDlgItemMessageW(IDC_HORIZONTAL_LEVEL_METER, BM_SETCHECK, _State->_IsHorizontalLevelMeter);
    }

    // Oscilloscope
    {
        SendDlgItemMessageW(IDC_XY_MODE, BM_SETCHECK, _State->_XYMode);

        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_X_GAIN)); _NumericEdits.push_back(ne); SetDouble(IDC_X_GAIN, _State->_XInputGain);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_Y_GAIN)); _NumericEdits.push_back(ne); SetDouble(IDC_Y_GAIN, _State->_YInputGain);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_ROTATION)); _NumericEdits.push_back(ne); SetDouble(IDC_ROTATION, _State->_Rotation);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_FRAME_COUNT)); _NumericEdits.push_back(ne); SetInteger(IDC_FRAME_COUNT, _State->_FrameCount);
        }

        SendDlgItemMessageW(IDC_PHOSPHOR_DECAY, BM_SETCHECK, _State->_HasPhosphorDecay);
        SendDlgItemMessageW(IDC_VELOCITY_BRIGHTNESS, BM_SETCHECK, _State->_HasVelocityBrightness);
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_VELOCITY_SENSITIVITY)); _NumericEdits.push_back(ne); SetDouble(IDC_VELOCITY_SENSITIVITY, _State->_VelocitySensitivity);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_MINIMUM_BRIGHTNESS)); _NumericEdits.push_back(ne); SetDouble(IDC_MINIMUM_BRIGHTNESS, _State->_MinimumTraceBrightness);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_VELOCITY_CURVE)); _NumericEdits.push_back(ne); SetDouble(IDC_VELOCITY_CURVE, _State->_VelocityCurve, 0, 2);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_BLUR_SIGMA)); _NumericEdits.push_back(ne); SetDouble(IDC_BLUR_SIGMA, _State->_BlurSigma);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_AFTERGLOW)); _NumericEdits.push_back(ne); SetDouble(IDC_AFTERGLOW, _State->_Afterglow);
        }

        SendDlgItemMessageW(IDC_DOWNMIX,       BM_SETCHECK, _State->_Downmix);
        SendDlgItemMessageW(IDC_ZERO_CROSSING, BM_SETCHECK, _State->_ZeroCrossingTrigger);

        {
            auto w = (CComboBox) GetDlgItem(IDC_GONIOMETER_MODE);

            w.ResetContent();

            for (const auto & x : { L"Mono", L"RGB", L"Triband" })
                w.AddString(x);

            w.SetCurSel((int) _State->_GoniometerColorMode);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_LOW_VISUAL_GAIN)); _NumericEdits.push_back(ne); SetDouble(IDC_LOW_VISUAL_GAIN, _State->_LowVisualGain);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_MID_VISUAL_GAIN)); _NumericEdits.push_back(ne); SetDouble(IDC_MID_VISUAL_GAIN, _State->_MidVisualGain);
        }
        {
            auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_HIGH_VISUAL_GAIN)); _NumericEdits.push_back(ne); SetDouble(IDC_HIGH_VISUAL_GAIN, _State->_HighVisualGain);
        }
    }

    UpdateControls();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void visualization_page_t::UpdateControls() noexcept
{
    const bool IsBars         = (_State->_VisualizationType == VisualizationType::Bars);
    const bool IsCurve        = (_State->_VisualizationType == VisualizationType::Curve);
    const bool IsRadialBars   = (_State->_VisualizationType == VisualizationType::RadialBars);
    const bool IsRadialCurve  = (_State->_VisualizationType == VisualizationType::RadialCurve);

    const bool IsSpectrogram  = (_State->_VisualizationType == VisualizationType::Spectrogram);
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsGoniometer   = (_State->_VisualizationType == VisualizationType::Goniometer);

//  const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);

    const bool HasPeaks = IsBars || IsCurve || IsRadialBars || IsRadialCurve || IsPeakMeter;
    const bool HasLEDs  = IsBars || IsPeakMeter || IsBalanceMeter;

    const bool IsRadial = IsRadialBars || IsRadialCurve;

    // Peak Indicators
    GetDlgItem(IDC_PEAK_MODE)               .EnableWindow(HasPeaks);

    GetDlgItem(IDC_HOLD_DURATION)           .EnableWindow(HasPeaks                     && (_State->_PeakMode != PeakMode::None));
    GetDlgItem(IDC_FALL_SPEED)              .EnableWindow((HasPeaks || IsBalanceMeter) && (_State->_PeakMode != PeakMode::None));

    GetDlgItem(IDC_RESET_PEAKS)             .EnableWindow(HasPeaks);

    // LEDs
    GetDlgItem(IDC_LED_MODE)                .EnableWindow(HasLEDs);

    GetDlgItem(IDC_LED_SIZE)                .EnableWindow(HasLEDs && _State->_LEDMode);
    GetDlgItem(IDC_LED_GAP)                 .EnableWindow(HasLEDs && _State->_LEDMode);
    GetDlgItem(IDC_LED_INTEGRAL_SIZE)       .EnableWindow(HasLEDs && _State->_LEDMode);

    // Radial Bars / Radial Curve
    GetDlgItem(IDC_INNER_RADIUS)            .EnableWindow(IsRadial);
    GetDlgItem(IDC_OUTER_RADIUS)            .EnableWindow(IsRadial);
    GetDlgItem(IDC_ANGULAR_VELOCITY)        .EnableWindow(IsRadial);

    // Bit Meter
    GetDlgItem(IDC_BIT_METER_MODE)          .EnableWindow(IsBitMeter);
    GetDlgItem(IDC_BITS_PER_INTEGER)        .EnableWindow(IsBitMeter && (_State->_BitMeterMode == BitMeterMode::Integer));
    GetDlgItem(IDC_OPACITY_MODE)            .EnableWindow(IsBitMeter);
 
    // Spectrogram
    GetDlgItem(IDC_SCROLLING_SPECTROGRAM)   .EnableWindow(IsSpectrogram);
    GetDlgItem(IDC_HORIZONTAL_SPECTROGRAM)  .EnableWindow(IsSpectrogram);
    GetDlgItem(IDC_SPECTRUM_BAR_METRICS)    .EnableWindow(IsSpectrogram && !_State->_IsHorizontalSpectrogram);
    GetDlgItem(IDC_SPECTROGRAM_LEGEND)      .EnableWindow(IsSpectrogram);

    // Peak/RMS Meter
    GetDlgItem(IDC_HORIZONTAL_PEAK_METER)   .EnableWindow(IsPeakMeter);
    GetDlgItem(IDC_RMS_PLUS_3)              .EnableWindow(IsPeakMeter);
    GetDlgItem(IDC_CENTER_SCALE)            .EnableWindow(IsPeakMeter);
    GetDlgItem(IDC_SCALE_LINES)             .EnableWindow(IsPeakMeter);

    GetDlgItem(IDC_RMS_WINDOW)              .EnableWindow(IsPeakMeter);
    GetDlgItem(IDC_BAR_GAP)                 .EnableWindow(IsPeakMeter);
    GetDlgItem(IDC_MAX_BAR_SIZE)            .EnableWindow(IsPeakMeter);

    // Balance/Correlation Meter
    GetDlgItem(IDC_HORIZONTAL_LEVEL_METER)  .EnableWindow(IsBalanceMeter);

    // Oscilloscope / Goniometer
    GetDlgItem(IDC_XY_MODE)             .EnableWindow(IsOscilloscope);

    GetDlgItem(IDC_X_GAIN)              .EnableWindow((IsOscilloscope && _State->_XYMode) || IsGoniometer);
    GetDlgItem(IDC_Y_GAIN)              .EnableWindow(IsOscilloscope || IsGoniometer);                        // Available in both oscilloscope modes.
    GetDlgItem(IDC_ROTATION)            .EnableWindow((IsOscilloscope && _State->_XYMode));
    GetDlgItem(IDC_FRAME_COUNT)         .EnableWindow(IsOscilloscope || IsGoniometer);                        // Available in both oscilloscope modes.

    GetDlgItem(IDC_PHOSPHOR_DECAY)      .EnableWindow(IsOscilloscope || IsGoniometer);
    GetDlgItem(IDC_VELOCITY_BRIGHTNESS) .EnableWindow(IsOscilloscope);
    GetDlgItem(IDC_VELOCITY_SENSITIVITY).EnableWindow(IsOscilloscope && _State->_HasVelocityBrightness);
    GetDlgItem(IDC_MINIMUM_BRIGHTNESS)  .EnableWindow(IsOscilloscope && _State->_HasVelocityBrightness);
    GetDlgItem(IDC_VELOCITY_CURVE)      .EnableWindow(IsOscilloscope && _State->_HasVelocityBrightness);

    GetDlgItem(IDC_BLUR_SIGMA)          .EnableWindow((IsOscilloscope ||IsGoniometer) && _State->_HasPhosphorDecay);
    GetDlgItem(IDC_AFTERGLOW)           .EnableWindow((IsOscilloscope ||IsGoniometer) && _State->_HasPhosphorDecay);

    GetDlgItem(IDC_DOWNMIX)             .EnableWindow(IsOscilloscope && !_State->_XYMode);
    GetDlgItem(IDC_ZERO_CROSSING)       .EnableWindow(IsOscilloscope && !_State->_XYMode);

    GetDlgItem(IDC_GONIOMETER_MODE)     .EnableWindow(IsGoniometer);
    GetDlgItem(IDC_LOW_VISUAL_GAIN)     .EnableWindow(IsGoniometer);
    GetDlgItem(IDC_MID_VISUAL_GAIN)     .EnableWindow(IsGoniometer);
    GetDlgItem(IDC_HIGH_VISUAL_GAIN)    .EnableWindow(IsGoniometer);
}

/// <summary>
/// Terminates the controls of the dialog.
/// </summary>
/// <remarks>This is necessary to release the DirectX resources in case the control gets recreated later on.</remarks>
void visualization_page_t::TerminateControls() noexcept
{
    for (auto & Iter : _NumericEdits)
        Iter->Terminate();

    _NumericEdits.clear();
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void visualization_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
{
    assert(_State);

    auto ChangedSettings = ConfigurationChanges::All;

    auto cb = (CComboBox) w;

    const int SelectedIndex = cb.GetCurSel();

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
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void visualization_page_t::OnEditChange(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    switch (id)
    {
        default:
            return;

        // Peak indicator
        case IDC_HOLD_DURATION:
        {
            if (!SetProperty(_State->_HoldDuration, std::clamp(::_wtof(Text), MinHoldDuration, MaxHoldDuration)))
                return;

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_FALL_SPEED:
        {
            if (!SetProperty(_State->_FallSpeed, std::clamp(::_wtof(Text), MinFallSpeed, MaxFallSpeed)))
                return;

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        // LEDs
        case IDC_LED_SIZE:
        {
            if (!SetProperty(_State->_LEDLight, std::clamp((FLOAT) ::_wtof(Text), MinLEDSize, MaxLEDSize)))
                return;

            break;
        }

        case IDC_LED_GAP:
        {
            if (!SetProperty(_State->_LEDGap, std::clamp((FLOAT) ::_wtof(Text), MinLEDGap, MaxLEDGap)))
                return;

            break;
        }

        // Radial Bars / Radial Curve
        case IDC_INNER_RADIUS:
        {
            if (!SetProperty(_State->_InnerRadius, (FLOAT) std::clamp(::_wtof(Text), MinInnerRadius, MaxInnerRadius) / 100.f))
                return;

            break;
        }

        case IDC_OUTER_RADIUS:
        {
            if (!SetProperty(_State->_OuterRadius, (FLOAT) std::clamp(::_wtof(Text), MinInnerRadius, MaxInnerRadius) / 100.f))
                return;

            break;
        }

        case IDC_ANGULAR_VELOCITY:
        {
            if (!SetProperty(_State->_AngularVelocity, (FLOAT) std::clamp(::_wtof(Text), MinAngularVelocity, MaxAngularVelocity)))
                return;

            break;
        }

        // Peak/RMS Meter
        case IDC_RMS_WINDOW:
        {
            if (!SetProperty(_State->_RMSWindow, std::clamp(::_wtof(Text), MinRMSWindow, MaxRMSWindow)))
                return;

            break;
        }

        case IDC_BAR_GAP:
        {
            if (!SetProperty(_State->_BarGap, std::clamp((FLOAT) ::_wtof(Text), MinBarGap, MaxBarGap)))
                return;

            break;
        }

        case IDC_MAX_BAR_SIZE:
        {
            if (!SetProperty(_State->_MaxBarSize, std::clamp((FLOAT) ::_wtof(Text), MinBarSize, MaxBarSize)))
                return;

            break;
        }

        // Bit Meter
        case IDC_BITS_PER_INTEGER:
        {
            if (!SetProperty(_State->_BitsPerInteger, std::clamp((uint8_t) ::_wtoi(Text), MinBitsPerInteger, MaxBitsPerInteger)))
                return;

            break;
        }

        // Oscilloscope
        case IDC_X_GAIN:
        {
            if (!SetProperty(_State->_XInputGain, std::clamp(::_wtof(Text), MinXGain, MaxXGain)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_Y_GAIN:
        {
            if (!SetProperty(_State->_YInputGain, std::clamp(::_wtof(Text), MinYGain, MaxYGain)))
                return;
            
            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_ROTATION:
        {
            if (!SetProperty(_State->_Rotation, std::clamp((FLOAT) ::_wtof(Text), MinRotation, MaxRotation)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_FRAME_COUNT:
        {
            if (!SetProperty(_State->_FrameCount, std::clamp((uint32_t) ::_wtoi(Text), MinFrameCount, MaxFrameCount)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_BLUR_SIGMA:
        {
            if (!SetProperty(_State->_BlurSigma, std::clamp((FLOAT) ::_wtof(Text), MinBlurSigma, MaxBlurSigma)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_AFTERGLOW:
        {
            if (!SetProperty(_State->_Afterglow, std::clamp((FLOAT) ::_wtof(Text), MinAfterGlow, MaxAfterglow)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_VELOCITY_SENSITIVITY:
        {
            if (!SetProperty(_State->_VelocitySensitivity, std::clamp((FLOAT) ::_wtof(Text), MinVelocitySensitivity, MaxVelocitySensitivity)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_MINIMUM_BRIGHTNESS:
        {
            if (!SetProperty(_State->_MinimumTraceBrightness, std::clamp((FLOAT) ::_wtof(Text), MinTraceBrightness, MaxTraceBrightness)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_VELOCITY_CURVE:
        {
            if (!SetProperty(_State->_VelocityCurve, std::clamp((FLOAT) ::_wtof(Text), MinVelocityCurve, MaxVelocityCurve)))
                return;

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        // Goniometer
        case IDC_LOW_VISUAL_GAIN:
        {
            if (!SetProperty(_State->_LowVisualGain, std::clamp(::_wtof(Text), MinVisualGain, MaxVisualGain)))
                return;

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_MID_VISUAL_GAIN:
        {
            if (!SetProperty(_State->_MidVisualGain, std::clamp(::_wtof(Text), MinVisualGain, MaxVisualGain)))
                return;

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_HIGH_VISUAL_GAIN:
        {
            if (!SetProperty(_State->_HighVisualGain, std::clamp(::_wtof(Text), MinVisualGain, MaxVisualGain)))
                return;

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void visualization_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    switch (id)
    {
        default:
            return;

        // Peak indicator
        case IDC_HOLD_DURATION:
        {
            SetDouble(id, _State->_HoldDuration, 0, 1);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_FALL_SPEED:
        {
            SetDouble(id, _State->_FallSpeed, 0, 1);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        // LEDs
        case IDC_LED_SIZE:
        {
            SetDouble(id, _State->_LEDLight, 0, 0);
            break;
        }

        case IDC_LED_GAP:
        {
            SetDouble(id, _State->_LEDGap, 0, 0);
            break;
        }

        // Bit Meter
        case IDC_BITS_PER_INTEGER:
        {
            SetInteger(id, (int64_t) _State->_BitsPerInteger);
            break;
        }

        // Radial Bars
        case IDC_INNER_RADIUS:
        {
            SetDouble(id, _State->_InnerRadius * 100., 0, 1);
            break;
        }

        case IDC_OUTER_RADIUS:
        {
            SetDouble(id, _State->_OuterRadius * 100., 0, 1);
            break;
        }

        case IDC_ANGULAR_VELOCITY:
        {
            SetDouble(id, _State->_AngularVelocity, 0, 1);
            break;
        }

        // Peak/RMS Meter
        case IDC_RMS_WINDOW:
        {
            SetDouble(id, _State->_RMSWindow, 0, 3);
            break;
        }

        case IDC_BAR_GAP:
        {
            SetInteger(id, (int64_t) _State->_BarGap);
            break;
        }

        case IDC_MAX_BAR_SIZE:
        {
            SetInteger(id, (int64_t) _State->_MaxBarSize);
            break;
        }

        // Oscilloscope / Goniometer
        case IDC_X_GAIN:
        {
            SetDouble(id, _State->_XInputGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_Y_GAIN:
        {
            SetDouble(id, _State->_YInputGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_ROTATION:
        {
            SetDouble(id, _State->_Rotation, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_FRAME_COUNT:
        {
            SetInteger(id, _State->_FrameCount);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_BLUR_SIGMA:
        {
            SetDouble(id, _State->_BlurSigma, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_AFTERGLOW:
        {
            SetDouble(id, _State->_Afterglow, 0, 2);

            ChangedSettings = ConfigurationChanges::Oscilloscope | ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_VELOCITY_SENSITIVITY:
        {
            SetDouble(id, _State->_VelocitySensitivity, 0, 0);
            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_MINIMUM_BRIGHTNESS:
        {
            SetDouble(id, _State->_MinimumTraceBrightness, 0, 1);
            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_VELOCITY_CURVE:
        {
            SetDouble(id, _State->_VelocityCurve, 0, 2);
            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        // Goniometer
        case IDC_LOW_VISUAL_GAIN:
        {
            SetDouble(id, _State->_LowVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_MID_VISUAL_GAIN:
        {
            SetDouble(id, _State->_MidVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }

        case IDC_HIGH_VISUAL_GAIN:
        {
            SetDouble(id, _State->_HighVisualGain, 0, 2);

            ChangedSettings = ConfigurationChanges::Goniometer;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when a button is clicked.
/// </summary>
void visualization_page_t::OnButtonClick(UINT, int id, CWindow) noexcept
{
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    switch (id)
    {
        default:
            return;

        case IDC_RESET_PEAKS:
        {
            _State->_ResetPeaksOnTrackChange = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();
            break;
        }

        case IDC_LED_MODE:
        {
            _State->_LEDMode = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();
            break;
        }

        case IDC_LED_INTEGRAL_SIZE:
        {
            _State->_LEDIntegralSize = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_SCROLLING_SPECTROGRAM:
        {
            _State->_IsScrollingSpectrogram = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_HORIZONTAL_SPECTROGRAM:
        {
            _State->_IsHorizontalSpectrogram = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();
            break;
        }

        case IDC_SPECTRUM_BAR_METRICS:
        {
            _State->_UseSpectrumBarMetrics = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_SPECTROGRAM_LEGEND:
        {
            _State->_SpectrogramLegend = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_OPACITY_MODE:
        {
            _State->_OpacityMode = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Layout;
            break;
        }

        case IDC_HORIZONTAL_PEAK_METER:
        {
            _State->_IsHorizontalPeakMeter = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_RMS_PLUS_3:
        {
            _State->_HasRMSPlus3 = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_CENTER_SCALE:
        {
            _State->_HasCenterScale = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_SCALE_LINES:
        {
            _State->_HasScaleLines = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_HORIZONTAL_LEVEL_METER:
        {
            _State->_IsHorizontalLevelMeter = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_XY_MODE:
        {
            _State->_XYMode = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_PHOSPHOR_DECAY:
        {
            _State->_HasPhosphorDecay = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_VELOCITY_BRIGHTNESS:
        {
            _State->_HasVelocityBrightness = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_DOWNMIX:
        {
            _State->_Downmix = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Oscilloscope;
            break;
        }

        case IDC_ZERO_CROSSING:
        {
            _State->_ZeroCrossingTrigger = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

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
    if (_State == nullptr)
        return -1;

    auto ChangedSettings = ConfigurationChanges::All;

    auto nmud = (LPNMUPDOWN) nmhd;

    switch (nmhd->idFrom)
    {
        default:
            return -1;

        case IDC_RMS_WINDOW_SPIN:
        {
            if (!SetProperty(_State->_RMSWindow, ClampNewSpinPosition(nmud, MinRMSWindow, MaxRMSWindow, 1000.)))
                return -1;

            SetDouble(IDC_RMS_WINDOW, _State->_RMSWindow, 0, 3);
            break;
        }
    }

    NotifyParent(ChangedSettings);

    return 0;
}
