
/** $VER: TransformPage.cpp (2026.12.27) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "TransformPage.h"
#include "Support.h"
#include "Log.h"

#include <cmath>
#include <cstdint>

// Display names for the window function / kernel drop list.
static const WCHAR * WindowFunctionNames[] =
{
    L"Box Car (Rectangular)",
    L"Hann", L"Hamming", L"Blackman", L"Nuttall", L"Flat Top",
    L"Bartlett (Triangular)", L"Parzen",
    L"Welch", L"Power-of-sine", L"Power-of-circle",
    L"Gaussian", L"Tukey", L"Kaiser", L"Poisson",
    L"Hyperbolic secant", L"Quadratic spline", L"Ogg Vorbis", L"Cascaded sine", L"Galss",
    L"Lanczos",
    L"Blackman-Harris (4 terms)",
};

/// <summary>
/// Initializes the page.
/// </summary>
BOOL transform_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    static const std::pair<int, const char *> Tips[] =
    {
        { IDC_METHOD, "Selects the method used to perform the Time to Frequency domain transform" },

        { IDC_WINDOW_FUNCTION, "Window function applied to the samples" },
        { IDC_WINDOW_PARAMETER, "Parameter used by certain window functions like Gaussian and Kaiser windows" },
        { IDC_WINDOW_SKEW, "Adjusts how the window function reacts to samples. Positive values makes it skew towards latest samples while negative values skews towards earliest samples. Defaults to 0 (None)." },

        { IDC_REACTION_ALIGNMENT, "Controls the delay between the actual playback and the visualization.\n"
                                  "< 0: All samples are ahead of the playback sample (with the first sample equal to the actual playback sample).\n"
                                  "= 0: The first half of samples are behind the current playback sample and the second half are ahead of it.\n"
                                  "> 0: All samples are behind the playback with the last sample equal to the current playback sample." },

        { IDC_NUM_BINS, "Sets the number of bins used by the Fourier transforms" },
        { IDC_NUM_BINS_PARAMETER, "Sets the parameter used to calculate the number of Fourier transform bins. Set the number of bins explicitly (Custom) or expressed as a number of ms taking the sample rate into account (Duration)" },

        { IDC_HOP_SIZE_FRACTION, "Specifies a hop size relative to the FFT size. Larger fractions (smaller hops) produce more frequent analysis updates but require progressively more CPU power." },

        { IDC_AGGREGATION_METHOD, "Selects the method used to aggregate FFT coefficients before mapping them onto the frequency bands." },
        { IDC_MAPPING_METHOD, "Determines how the FFT coefficients are mapped to the frequency bands." },

        { IDC_SMOOTH_LOWER_FREQUENCIES, "When enabled, the bandpower part only gets used when number of FFT bins to sum for each band is at least two or more." },
        { IDC_SMOOTH_GAIN_TRANSITION, "Smooths the frequency slope of the aggregation modes." },
        { IDC_REASSIGNMENT_SHARPENING, "Produces a sharper spectrum by relocating energy to a bin that represents more accurately the frequency at the cost of extra processing." },

        { IDC_KERNEL_SIZE, "Determines the size of the Lanczos kernel. The kernel is used to create a smooth transition between the FFT coefficients resulting in a visual pleasing result." },

        // Peak Detection
        { IDC_PEAK_DETECTION, "Enables peak detection. A peak is a local maximum level in the spectrum." },

        { IDC_NUM_PEAKS, "Specifies the maximum number of peaks that will be detected." },
        { IDC_MIN_PEAK_LEVEL, "The minimum normalized level before a frequency is considered a local maximum." },
        { IDC_MIN_PEAK_PROMINENCE, "The minimum required prominence of a frequency to be considered a local maximum." },
        { IDC_BAND_SPAN, "The number of frequency bands on each side of the candidate band that are evaluated when detecting a local maximum." },
        { IDC_MIN_PEAK_DISTANCE, "The minimum required distance between two peaks." },
        { IDC_INTERPOLATE_FREQUENCY, "Enable this setting to interpolate the candidate frequency with its neighbors." },

        // Brown-Puckette CQT
        { IDC_BW_OFFSET, "Offsets the bandwidth of the Brown-Puckette CQT" },
        { IDC_BW_CAP, "Minimum Brown-Puckette CQT kernel size" },
        { IDC_BW_AMOUNT, "Brown-Puckette CQT kernel size" },

        { IDC_GRANULAR_BW, "When disabled constrains the bandwidth to powers of 2." },

        { IDC_KERNEL_SHAPE, "Determines the shape of the Brown-Puckette CQT kernel." },
        { IDC_KERNEL_SHAPE_PARAMETER, "Parameter used by certain window functions like Gaussian and Kaiser windows." },
        { IDC_KERNEL_ASYMMETRY, "Adjusts how the window function reacts to samples. Positive values makes it skew towards latest samples while negative values skews towards earliest samples." },

        // IIR (SWIFT / Analog-style)
        { IDC_FBO, "Determines the order of the filter bank used to calculate the SWIFT and Analog-style transforms." },
        { IDC_TR, "Determines the maximum time resolution used by the SWIFT and Analog-style transforms." },
        { IDC_IIR_BW, "Determines the bandwidth used by the SWIFT and Analog-style transforms." },
        { IDC_CONSTANT_Q, "Uses constant-Q instead of variable-Q in the IIR transforms." },
        { IDC_COMPENSATE_BW, "Compensate bandwidth for narrowing on higher order IIR filters banks." },
        { IDC_PREWARPED_Q, "Prewarps Q to ensure the actual bandwidth is truly logarithmic at anything closer to the Nyquist frequency." },
    };

    for (const auto & [ID, Text] : Tips)
        _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) GetDlgItem(ID).m_hWnd, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void transform_page_t::InitializeControls() noexcept
{
    // Transform
    {
        auto w = (CComboBox) GetDlgItem(IDC_METHOD);

        w.ResetContent();

        for (const auto & x : { L"FFT", L"CQT", L"SWIFT", L"Analog-style", L"Composite Three-Tier FFT" })
            w.AddString(x);

        w.SetCurSel((int) _State->_TransformMethod);

        assert(w.GetCount() == ((int) TransformMethod::Max + 1));
    }

    // FFT
    {
        auto w = (CComboBox) GetDlgItem(IDC_NUM_BINS);

        w.ResetContent();

        WCHAR Text[32] = { };

        for (int i = 64, j = 0; i <= 65536; i *= 2, ++j)
        {
            ::StringCchPrintfW(Text, _countof(Text), L"%i", i);

            w.AddString(Text);
        }

        w.AddString(L"Custom");
        w.AddString(L"Sample rate based");

        w.SetCurSel((int) _State->_FFTMode);
    }

    {
        // The field represents either a custom FFT size or a duration, depending on FFTMode.
        if (_State->_FFTMode == FFTMode::FFTDuration)
            InitializeNumericEdit(IDC_NUM_BINS_PARAMETER, _State->_FFTDuration);
        else
            InitializeNumericEdit(IDC_NUM_BINS_PARAMETER, (int64_t) _State->_FFTCustom);
    }

    {
        InitializeNumericEdit(IDC_HOP_SIZE_FRACTION, (int64_t) std::lround(_State->_HopSizeFraction * 100.));
    }

    {
        auto w = (CComboBox) GetDlgItem(IDC_MAPPING_METHOD);

        w.ResetContent();

        for (const auto & x : { L"Standard", L"Triangular Filter Bank", L"Brown-Puckette CQT", L"Gaussian Filter" })
            w.AddString(x);

        w.SetCurSel((int) _State->_MappingMethod);
    }

    {
        auto w = (CComboBox) GetDlgItem(IDC_AGGREGATION_METHOD);

        w.ResetContent();

        for (const auto & x : { L"Minimum", L"Maximum", L"Sum", L"RMS (Residual Mean Square)", L"RMS Sum", L"Average", L"Median" })
            w.AddString(x);

        w.SetCurSel((int) _State->_AggregationMethod);
    }

    {
        SendDlgItemMessageW(IDC_SMOOTH_LOWER_FREQUENCIES, BM_SETCHECK, _State->_SmoothLowerFrequencies);
        SendDlgItemMessageW(IDC_SMOOTH_GAIN_TRANSITION,   BM_SETCHECK, _State->_SmoothGainTransition);
        SendDlgItemMessageW(IDC_REASSIGNMENT_SHARPENING,  BM_SETCHECK, _State->_UseReassignmentSharpening);
    }

    {
        InitializeNumericEdit(IDC_KERNEL_SIZE, (int64_t) _State->_KernelSize);

        InitializeSpinControl(IDC_KERNEL_SIZE_SPIN, (int) _State->_KernelSize, MinKernelSize, MaxKernelSize, nullptr, 0);
    }

    // Peak Detection

    {
        {
            InitializeNumericEdit(IDC_NUM_PEAKS, (int64_t) _State->_MaxPeakCount);
        }

        {
            InitializeNumericEdit(IDC_MIN_PEAK_LEVEL, (int64_t) std::lround(_State->_MinPeakLevel * 100.));
        }

        {
            InitializeNumericEdit(IDC_MIN_PEAK_PROMINENCE, (int64_t) std::lround(_State->_MinPeakProminence * 100.));
        }

        {
            InitializeNumericEdit(IDC_BAND_SPAN, (int64_t) _State->_BandSpan);
        }

        {
            InitializeNumericEdit(IDC_MIN_PEAK_DISTANCE, _State->_MinPeakDistance);
        }

        SendDlgItemMessageW(IDC_PEAK_DETECTION,        BM_SETCHECK, _State->_DetectPeaks);
        SendDlgItemMessageW(IDC_INTERPOLATE_FREQUENCY, BM_SETCHECK, _State->_InterpolateFrequency);
    }

    // Window Function
    {
        auto w = (CComboBox) GetDlgItem(IDC_WINDOW_FUNCTION);

        w.ResetContent();

        static_assert(((size_t) WindowFunctionType::Count == _countof(WindowFunctionNames)));

        for (size_t i = 0; i < _countof(WindowFunctionNames); ++i)
            w.AddString(WindowFunctionNames[i]);

        w.SetCurSel((int) _State->_WindowFunction);
    }
    {
        InitializeNumericEdit(IDC_WINDOW_PARAMETER, _State->_WindowParameter);
    }
    {
        InitializeNumericEdit(IDC_WINDOW_SKEW, _State->_WindowSkew);
    }
    {
        InitializeNumericEdit(IDC_REACTION_ALIGNMENT, _State->_ReactionAlignment);
    }


    // Brown-Puckette Kernel
    {
        InitializeNumericEdit(IDC_BW_OFFSET, _State->_BandwidthOffset);
    }
    {
        InitializeNumericEdit(IDC_BW_CAP, _State->_BandwidthCap);
    }
    {
        InitializeNumericEdit(IDC_BW_AMOUNT, _State->_BandwidthAmount);
    }

    SendDlgItemMessageW(IDC_GRANULAR_BW, BM_SETCHECK, _State->_UseGranularBandwidth);

    {
        auto w = (CComboBox) GetDlgItem(IDC_KERNEL_SHAPE);

        w.ResetContent();

        static_assert(((size_t) WindowFunctionType::Count == _countof(WindowFunctionNames)));

        for (size_t i = 0; i < _countof(WindowFunctionNames); ++i)
            w.AddString(WindowFunctionNames[i]);

        w.SetCurSel((int) _State->_KernelShape);
    }
    {
        InitializeNumericEdit(IDC_KERNEL_SHAPE_PARAMETER, _State->_KernelShapeParameter);
    }
    {
        InitializeNumericEdit(IDC_KERNEL_ASYMMETRY, _State->_KernelAsymmetry);
    }


    // IIR (SWIFT / Analog-style)
    {
        InitializeNumericEdit(IDC_FBO, (int64_t) _State->_FilterBankOrder);
    }

    {
        InitializeNumericEdit(IDC_TR, _State->_TimeResolution);
    }

    {
        InitializeNumericEdit(IDC_IIR_BW, _State->_IIRBandwidth);
    }

    SendDlgItemMessageW(IDC_CONSTANT_Q,    BM_SETCHECK, _State->_ConstantQ);
    SendDlgItemMessageW(IDC_COMPENSATE_BW, BM_SETCHECK, _State->_CompensateBandwidth);
    SendDlgItemMessageW(IDC_PREWARPED_Q,   BM_SETCHECK, _State->_UsePreWarpedQ);

    UpdateControls();
    _DirtyEdits.clear();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void transform_page_t::UpdateControls() noexcept
{
    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    const bool IsBars         = (_State->_VisualizationType == VisualizationType::Bars);
    const bool IsCurve        = (_State->_VisualizationType == VisualizationType::Curve);
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);

    const bool SupportsTransform = !(IsPeakMeter || IsBalanceMeter || IsOscilloscope || IsBitMeter || IsTester);

    const bool IsFFT = (_State->_TransformMethod == TransformMethod::FFT) || (_State->_TransformMethod == TransformMethod::CompositeFFT);
    const bool IsIIR = _State->IsSlidingWindowTransform();

    if (SupportsTransform)
    {
        // Transform
        GetDlgItem(IDC_METHOD).EnableWindow(TRUE);

        bool HasParameter = (_State->_WindowFunction == WindowFunctionType::PowerOfSine)
                         || (_State->_WindowFunction == WindowFunctionType::PowerOfCircle)
                         || (_State->_WindowFunction == WindowFunctionType::Gaussian)
                         || (_State->_WindowFunction == WindowFunctionType::Tukey)
                         || (_State->_WindowFunction == WindowFunctionType::Kaiser)
                         || (_State->_WindowFunction == WindowFunctionType::Poisson)
                         || (_State->_WindowFunction == WindowFunctionType::HyperbolicSecant);

        GetDlgItem(IDC_WINDOW_FUNCTION) .EnableWindow(!IsIIR);
        GetDlgItem(IDC_WINDOW_PARAMETER).EnableWindow(HasParameter && !IsIIR);
        GetDlgItem(IDC_WINDOW_SKEW)     .EnableWindow(!IsIIR);

        GetDlgItem(IDC_MAPPING_METHOD).EnableWindow(IsFFT);

        // FFT
        {
            const bool IsStandard = IsFFT && ((_State->_MappingMethod == CoefficientMapping::Standard) || (_State->_MappingMethod == CoefficientMapping::GaussianFilter));

            for (const auto & Iter : { IDC_NUM_BINS, IDC_HOP_SIZE_FRACTION, IDC_AGGREGATION_METHOD, IDC_SMOOTH_LOWER_FREQUENCIES, IDC_SMOOTH_GAIN_TRANSITION, IDC_KERNEL_SIZE })
                GetDlgItem(Iter).EnableWindow(IsStandard);

            GetDlgItem(IDC_REASSIGNMENT_SHARPENING).EnableWindow(IsFFT && (_State->_MappingMethod == CoefficientMapping::Standard));

            GetDlgItem(IDC_PEAK_DETECTION).EnableWindow(IsBars || IsCurve);

            for (const auto & Iter : { IDC_NUM_PEAKS, IDC_MIN_PEAK_LEVEL, IDC_MIN_PEAK_PROMINENCE, IDC_BAND_SPAN, IDC_MIN_PEAK_DISTANCE, IDC_INTERPOLATE_FREQUENCY })
                GetDlgItem(Iter).EnableWindow((IsBars || IsCurve) && _State->_DetectPeaks);
        }

        // Brown-Puckette CQT
        {
            const bool IsBrownPuckette = IsFFT && (_State->_MappingMethod == CoefficientMapping::BrownPuckette);

            for (const auto & Iter : { IDC_BW_OFFSET, IDC_BW_CAP, IDC_BW_AMOUNT, IDC_GRANULAR_BW, IDC_KERNEL_SHAPE, IDC_KERNEL_ASYMMETRY, })
                GetDlgItem(Iter).EnableWindow(IsBrownPuckette);

            GetDlgItem(IDC_KERNEL_SHAPE_PARAMETER).EnableWindow(IsBrownPuckette && HasParameter);
        }

        // IIR (SWIFT / Analog-style)
        {
            for (const auto & Iter : { IDC_FBO, IDC_TR, IDC_IIR_BW, IDC_CONSTANT_Q,IDC_COMPENSATE_BW, })
                GetDlgItem(Iter).EnableWindow(IsIIR);

            GetDlgItem(IDC_PREWARPED_Q).EnableWindow(_State->_TransformMethod == TransformMethod::AnalogStyle);
        }
    }
    else
    {
        for (const auto & Iter :
        {
            IDC_METHOD,
            IDC_WINDOW_FUNCTION, IDC_WINDOW_PARAMETER, IDC_WINDOW_SKEW, IDC_REACTION_ALIGNMENT,
            IDC_HOP_SIZE_FRACTION,
            IDC_MAPPING_METHOD, IDC_AGGREGATION_METHOD,
            IDC_SMOOTH_LOWER_FREQUENCIES, IDC_SMOOTH_GAIN_TRANSITION, IDC_REASSIGNMENT_SHARPENING,
            IDC_KERNEL_SIZE, IDC_KERNEL_SIZE_SPIN,
            IDC_PEAK_DETECTION, IDC_NUM_PEAKS, IDC_MIN_PEAK_LEVEL, IDC_MIN_PEAK_PROMINENCE, IDC_BAND_SPAN, IDC_MIN_PEAK_DISTANCE, IDC_INTERPOLATE_FREQUENCY,
            IDC_BW_OFFSET, IDC_BW_CAP, IDC_BW_AMOUNT, IDC_GRANULAR_BW,
            IDC_KERNEL_SHAPE, IDC_KERNEL_SHAPE_PARAMETER, IDC_KERNEL_ASYMMETRY,
            IDC_FBO, IDC_TR, IDC_IIR_BW, IDC_CONSTANT_Q, IDC_COMPENSATE_BW, IDC_PREWARPED_Q,
        })
            GetDlgItem(Iter).EnableWindow(SupportsTransform);
    }

    const bool IsVariableSize = (_State->_FFTMode == FFTMode::FFTCustom) || (_State->_FFTMode == FFTMode::FFTDuration);

    GetDlgItem(IDC_NUM_BINS_PARAMETER).EnableWindow((IsFFT || IsIIR) && IsVariableSize);

    #pragma warning (disable: 4061)
    switch (_State->_FFTMode)
    {
        default:
            SetDlgItemTextW(IDC_NUM_BINS_PARAMETER_UNIT, L"");
            break;

        case FFTMode::FFTCustom:
            SetNumericEdit(IDC_NUM_BINS_PARAMETER, (int64_t) _State->_FFTCustom);
            SetDlgItemTextW(IDC_NUM_BINS_PARAMETER_UNIT, L"samples");
            break;

        case FFTMode::FFTDuration:
            SetNumericEdit(IDC_NUM_BINS_PARAMETER, _State->_FFTDuration);
            SetDlgItemTextW(IDC_NUM_BINS_PARAMETER_UNIT, L"ms");
            break;
    }
    #pragma warning (default: 4061)
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void transform_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
{
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    auto cb = (CComboBox) w;

    const int SelectedIndex = cb.GetCurSel();

    switch (id)
    {
        default:
            return;

        case IDC_METHOD:
        {
            _State->_TransformMethod = (TransformMethod) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_WINDOW_FUNCTION:
        {
            _State->_WindowFunction = (WindowFunctionType) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_NUM_BINS:
        {
            CommitEdit(IDC_NUM_BINS_PARAMETER);
            _State->_FFTMode = (FFTMode) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_MAPPING_METHOD:
        {
            _State->_MappingMethod = (CoefficientMapping) SelectedIndex;

            if (_State->_MappingMethod == CoefficientMapping::TriangularFilterBank)
            {
                _State->_FrequencyDistribution = FrequencyDistribution::Mel;
                _State->_ScalingFunction       = ScalingFunction::Mel;
            }

            UpdateControls();
            break;
        }

        case IDC_AGGREGATION_METHOD:
        {
            _State->_AggregationMethod = (AggregationMethod) SelectedIndex;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void transform_page_t::OnEditChange(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    _DirtyEdits.insert(id);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void transform_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    CommitEdit(id);
}

/// <summary>
/// Handles the notification when a button is clicked.
/// </summary>
void transform_page_t::OnButtonClick(UINT, int id, CWindow) noexcept
{
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::All;

    switch (id)
    {
        default:
            return;

        case IDC_SMOOTH_LOWER_FREQUENCIES:
        {
            _State->_SmoothLowerFrequencies = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_SMOOTH_GAIN_TRANSITION:
        {
            _State->_SmoothGainTransition = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_REASSIGNMENT_SHARPENING:
        {
            _State->_UseReassignmentSharpening = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        // Peak Detection
        case IDC_PEAK_DETECTION:
        {
            _State->_DetectPeaks = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            UpdateControls();

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_INTERPOLATE_FREQUENCY:
        {
            _State->_InterpolateFrequency = (bool) SendDlgItemMessageW(id, BM_GETCHECK);

            ChangedSettings = ConfigurationChanges::Renderer;
            break;
        }

        case IDC_GRANULAR_BW:
        {
            _State->_UseGranularBandwidth = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_CONSTANT_Q:
        {
            _State->_ConstantQ = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_COMPENSATE_BW:
        {
            _State->_CompensateBandwidth = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }

        case IDC_PREWARPED_Q:
        {
            _State->_UsePreWarpedQ = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles a notification from an UpDown control.
/// </summary>
LRESULT transform_page_t::OnDeltaPos(LPNMHDR nmhd) noexcept
{
    if ((_State == nullptr) || (nmhd->idFrom != IDC_KERNEL_SIZE_SPIN))
        return 1;

    CommitEdit(IDC_KERNEL_SIZE);

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    auto ChangedSettings = ConfigurationChanges::All;
    auto nmud = (LPNMUPDOWN) nmhd;
    int Position = nmud->iPos;
    bool HasChanged = false;

    switch (nmhd->idFrom)
    {
        default:
            return 1;

        case IDC_KERNEL_SIZE_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_KernelSize, MinKernelSize, MaxKernelSize, nmud->iDelta);
            HasChanged = SetProperty(_State->_KernelSize, Position);

            SetNumericEdit(IDC_KERNEL_SIZE, (int64_t) _State->_KernelSize);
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
bool transform_page_t::CommitEdit(int id) noexcept
{
    if ((_State == nullptr) || (_DirtyEdits.find(id) == _DirtyEdits.end()))
        return false;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    _DirtyEdits.erase(id);

    auto ChangedSettings = ConfigurationChanges::Renderer;

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    const bool IsInteger = (id == IDC_KERNEL_SIZE) || (id == IDC_NUM_PEAKS) || (id == IDC_BAND_SPAN) || (id == IDC_FBO) || ((id == IDC_NUM_BINS_PARAMETER) && (_State->_FFTMode == FFTMode::FFTCustom));

    const auto [Integer, Real, IsValid] = ParseNumericValue(Text, IsInteger ? NumericType::Integer : NumericType::Real);

    bool HasChanged = false;

    #pragma warning (disable: 4061) // enumerator 'x' in switch of enum 'y' is not explicitely handle by a case label
    switch (id)
    {
        case IDC_NUM_BINS_PARAMETER:
        {
            switch (_State->_FFTMode)
            {
                case FFTMode::FFTCustom:
                {
                    if (IsValid)
                        HasChanged = SetProperty(_State->_FFTCustom, (size_t) std::clamp(Integer, (int64_t) MinFFTSize, (int64_t) MaxFFTSize));

                    SetNumericEdit(id, (int64_t) _State->_FFTCustom);
                    break;
                }

                case FFTMode::FFTDuration:
                {
                    if (IsValid)
                        HasChanged = SetProperty(_State->_FFTDuration, std::clamp(Real, MinFFTDuration, MaxFFTDuration));

                    SetNumericEdit(id, _State->_FFTDuration);
                    break;
                }

                default:
                    return false;
            }

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_HOP_SIZE_FRACTION:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_HopSizeFraction, std::clamp(Real / 100., MinHopSizeFraction, MaxHopSizeFraction));

            SetNumericEdit(id, (int64_t) std::lround(_State->_HopSizeFraction * 100.));

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_SIZE:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_KernelSize, (int) std::clamp(Integer, (int64_t) MinKernelSize, (int64_t) MaxKernelSize));

            SetNumericEdit(id, (int64_t) _State->_KernelSize);
            SetSpinPosition(IDC_KERNEL_SIZE_SPIN, (int) _State->_KernelSize);
            break;
        }

        case IDC_NUM_PEAKS:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MaxPeakCount, (size_t) std::clamp(Integer, (int64_t) MinPeakCount, (int64_t) MaxPeakCount));

            SetNumericEdit(id, (int64_t) _State->_MaxPeakCount);
            break;
        }

        case IDC_MIN_PEAK_LEVEL:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MinPeakLevel, std::clamp(Real / 100., MinPeakLevel, MaxPeakLevel));

            SetNumericEdit(id, (int64_t) std::lround(_State->_MinPeakLevel * 100.));
            break;
        }

        case IDC_MIN_PEAK_PROMINENCE:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MinPeakProminence, std::clamp(Real / 100., MinPeakProminence, MaxPeakProminence));

            SetNumericEdit(id, (int64_t) std::lround(_State->_MinPeakProminence * 100.));
            break;
        }

        case IDC_BAND_SPAN:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BandSpan, (size_t) std::clamp(Integer, (int64_t) MinBandSpan, (int64_t) MaxBandSpan));

            SetNumericEdit(id, (int64_t) _State->_BandSpan);
            break;
        }

        case IDC_MIN_PEAK_DISTANCE:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_MinPeakDistance, std::clamp(Real, MinPeakDistance, MaxPeakDistance));

            SetNumericEdit(id, _State->_MinPeakDistance);
            break;
        }

        case IDC_WINDOW_PARAMETER:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_WindowParameter, std::clamp(Real, MinWindowParameter, MaxWindowParameter));

            SetNumericEdit(id, _State->_WindowParameter);
            break;
        }

        case IDC_WINDOW_SKEW:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_WindowSkew, std::clamp(Real, MinWindowSkew, MaxWindowSkew));

            SetNumericEdit(id, _State->_WindowSkew);
            break;
        }

        case IDC_REACTION_ALIGNMENT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_ReactionAlignment, std::clamp(Real, MinReactionAlignment, MaxReactionAlignment));

            SetNumericEdit(id, _State->_ReactionAlignment);
            break;
        }

        case IDC_BW_OFFSET:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BandwidthOffset, std::clamp(Real, MinBandwidthOffset, MaxBandwidthOffset));

            SetNumericEdit(id, _State->_BandwidthOffset);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_CAP:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BandwidthCap, std::clamp(Real, MinBandwidthCap, MaxBandwidthCap));

            SetNumericEdit(id, _State->_BandwidthCap);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_AMOUNT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_BandwidthAmount, std::clamp(Real, MinBandwidthAmount, MaxBandwidthAmount));

            SetNumericEdit(id, _State->_BandwidthAmount);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_SHAPE_PARAMETER:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_KernelShapeParameter, std::clamp(Real, MinWindowParameter, MaxWindowParameter));

            SetNumericEdit(id, _State->_KernelShapeParameter);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_ASYMMETRY:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_KernelAsymmetry, std::clamp(Real, MinWindowSkew, MaxWindowSkew));

            SetNumericEdit(id, _State->_KernelAsymmetry);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_FBO:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FilterBankOrder, (size_t) std::clamp(Integer, (int64_t) MinFilterBankOrder, (int64_t) MaxFilterBankOrder));

            SetNumericEdit(id, (int64_t) _State->_FilterBankOrder);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_TR:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_TimeResolution, std::clamp(Real, MinTimeResolution, MaxTimeResolution));

            SetNumericEdit(id, _State->_TimeResolution);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_IIR_BW:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_IIRBandwidth, std::clamp(Real, MinIIRBandwidth, MaxIIRBandwidth));

            SetNumericEdit(id, _State->_IIRBandwidth);

            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        default:
            return false;
    }
    #pragma warning (default: 4061)

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return HasChanged;
}
