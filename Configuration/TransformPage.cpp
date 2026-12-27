
/** $VER: TransformPage.cpp (2026.11.11) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "TransformPage.h"
#include "Support.h"
#include "Log.h"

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
        auto ne = std::make_shared<numeric_edit_t>();

        ne->Initialize(GetDlgItem(IDC_HOP_SIZE_FRACTION));

        _NumericEdits.push_back(ne);

        SetNumericEdit(IDC_HOP_SIZE_FRACTION, (int64_t) (_State->_HopSizeFraction * 100.));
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
        SendDlgItemMessageW(IDC_SMOOTH_GAIN_TRANSITION, BM_SETCHECK, _State->_SmoothGainTransition);
        SendDlgItemMessageW(IDC_REASSIGNMENT_SHARPENING, BM_SETCHECK, _State->_UseReassignmentSharpening);
    }

    {
        auto ne = std::make_shared<numeric_edit_t>();

        ne->Initialize(GetDlgItem(IDC_KERNEL_SIZE));

        _NumericEdits.push_back(ne);

        SetNumericEdit(IDC_KERNEL_SIZE, (int64_t) _State->_KernelSize);

        auto w = CUpDownCtrl(GetDlgItem(IDC_KERNEL_SIZE_SPIN));

        w.SetRange32(MinKernelSize, MaxKernelSize);
        w.SetPos32(_State->_KernelSize);
    }

    // Peak Detection

    {
        {
            auto ne = std::make_shared<numeric_edit_t>();

            ne->Initialize(GetDlgItem(IDC_NUM_PEAKS));

            _NumericEdits.push_back(ne);

            SetNumericEdit(IDC_NUM_PEAKS, (int64_t) _State->_MaxPeakCount);
        }

        {
            auto ne = std::make_shared<numeric_edit_t>();

            ne->Initialize(GetDlgItem(IDC_MIN_PEAK_LEVEL));

            _NumericEdits.push_back(ne);

            SetNumericEdit(IDC_MIN_PEAK_LEVEL, (int64_t) (_State->_MinPeakLevel * 100.));
        }

        {
            auto ne = std::make_shared<numeric_edit_t>();

            ne->Initialize(GetDlgItem(IDC_MIN_PEAK_PROMINENCE));

            _NumericEdits.push_back(ne);

            SetNumericEdit(IDC_MIN_PEAK_PROMINENCE, (int64_t) (_State->_MinPeakProminence * 100.));
        }

        {
            auto ne = std::make_shared<numeric_edit_t>();

            ne->Initialize(GetDlgItem(IDC_BAND_SPAN));

            _NumericEdits.push_back(ne);

            SetNumericEdit(IDC_BAND_SPAN, (int64_t) _State->_BandSpan);
        }

        {
            auto ne = std::make_shared<numeric_edit_t>();

            ne->Initialize(GetDlgItem(IDC_MIN_PEAK_DISTANCE));

            _NumericEdits.push_back(ne);

            SetNumericEdit(IDC_MIN_PEAK_DISTANCE, _State->_MinPeakDistance);
        }

        SendDlgItemMessageW(IDC_PEAK_DETECTION, BM_SETCHECK, _State->_DetectPeaks);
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
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_WINDOW_PARAMETER)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_WINDOW_PARAMETER, _State->_WindowParameter);
    }
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_WINDOW_SKEW)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_WINDOW_SKEW, _State->_WindowSkew);
    }
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_REACTION_ALIGNMENT)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_REACTION_ALIGNMENT, _State->_ReactionAlignment);
    }


    // Brown-Puckette Kernel
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_BW_OFFSET)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_BW_OFFSET, _State->_BandwidthOffset);
    }
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_BW_CAP)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_BW_CAP, _State->_BandwidthCap);
    }
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_BW_AMOUNT)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_BW_AMOUNT, _State->_BandwidthAmount);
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
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_KERNEL_SHAPE_PARAMETER)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_KERNEL_SHAPE_PARAMETER, _State->_KernelShapeParameter);
    }
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_KERNEL_ASYMMETRY)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_KERNEL_ASYMMETRY, _State->_KernelAsymmetry);
    }


    // IIR (SWIFT / Analog-style)
    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_FBO)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_FBO, (int64_t) _State->_FilterBankOrder);
    }

    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_TR)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_TR, _State->_TimeResolution);
    }

    {
        auto ne = std::make_shared<numeric_edit_t>(); ne->Initialize(GetDlgItem(IDC_IIR_BW)); _NumericEdits.push_back(ne); SetNumericEdit(IDC_IIR_BW, _State->_IIRBandwidth);
    }

    SendDlgItemMessageW(IDC_CONSTANT_Q,    BM_SETCHECK, _State->_ConstantQ);
    SendDlgItemMessageW(IDC_COMPENSATE_BW, BM_SETCHECK, _State->_CompensateBandwidth);
    SendDlgItemMessageW(IDC_PREWARPED_Q,   BM_SETCHECK, _State->_UsePreWarpedQ);

    UpdateControls();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void transform_page_t::UpdateControls() noexcept
{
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
            SetNumericEdit(IDC_NUM_BINS_PARAMETER, (int64_t) _State->_FFTDuration);
            SetDlgItemTextW(IDC_NUM_BINS_PARAMETER_UNIT, L"ms");
            break;
    }
    #pragma warning (default: 4061)
}

/// <summary>
/// Terminates the controls of the dialog.
/// </summary>
/// <remarks>This is necessary to release the DirectX resources in case the control gets recreated later on.</remarks>
void transform_page_t::TerminateControls() noexcept
{
    for (auto & Iter : _NumericEdits)
        Iter->Terminate();

    _NumericEdits.clear();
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

    auto ChangedSettings = ConfigurationChanges::Renderer;

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    switch (id)
    {
        default:
            return;

        // FFT
        case IDC_NUM_BINS_PARAMETER:
        {
            #pragma warning (disable: 4061)
            switch (_State->_FFTMode)
            {
                default:
                    break;

                case FFTMode::FFTCustom:
                {
                    _State->_FFTCustom = (size_t) std::clamp(::_wtoi(Text), MinFFTSize, MaxFFTSize);
                    break;
                }

                case FFTMode::FFTDuration:
                {
                    _State->_FFTDuration= std::clamp(::_wtof(Text), MinFFTDuration, MaxFFTDuration);
                    break;
                }
            }
            #pragma warning (default: 4061)
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_HOP_SIZE_FRACTION:
        {
            _State->_HopSizeFraction = std::clamp(::_wtoi(Text) / 100., MinHopSizeFraction, MaxHopSizeFraction);
            return;
        }

        case IDC_KERNEL_SIZE:
        {
            _State->_KernelSize = std::clamp(::_wtoi(Text), MinKernelSize, MaxKernelSize);
            break;
        }

        // Peak Detection
        case IDC_NUM_PEAKS:
        {
            _State->_MaxPeakCount = std::clamp((size_t) ::_wtoi(Text), MinPeakCount, MaxPeakCount);
            break;
        }

        case IDC_MIN_PEAK_LEVEL:
        {
            _State->_MinPeakLevel = std::clamp((double) ::_wtoi(Text) / 100., MinPeakLevel, MaxPeakLevel);
            break;
        }

        case IDC_MIN_PEAK_PROMINENCE:
        {
            _State->_MinPeakProminence = std::clamp((double) ::_wtof(Text) / 100., MinPeakProminence, MaxPeakProminence);
            break;
        }

        case IDC_BAND_SPAN:
        {
            _State->_BandSpan = std::clamp((size_t) ::_wtoi(Text), MinBandSpan, MaxBandSpan);
            break;
        }

        case IDC_MIN_PEAK_DISTANCE:
        {
            _State->_MinPeakDistance = std::clamp(::_wtof(Text), MinPeakDistance, MaxPeakDistance);
            break;
        }

        // Window
        case IDC_WINDOW_PARAMETER:
        {
            _State->_WindowParameter = std::clamp(::_wtof(Text), MinWindowParameter, MaxWindowParameter);
            break;
        }

        case IDC_WINDOW_SKEW:
        {
            _State->_WindowSkew = std::clamp(::_wtof(Text), MinWindowSkew, MaxWindowSkew);
            break;
        }

        case IDC_REACTION_ALIGNMENT:
        {
            _State->_ReactionAlignment = std::clamp(::_wtof(Text), MinReactionAlignment, MaxReactionAlignment);
            break;
        }

        // Brown-Puckette CQT
        case IDC_BW_OFFSET:
        {
            _State->_BandwidthOffset = std::clamp(::_wtof(Text), MinBandwidthOffset, MaxBandwidthOffset);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_CAP:
        {
            _State->_BandwidthCap = std::clamp(::_wtof(Text), MinBandwidthCap, MaxBandwidthCap);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_AMOUNT:
        {
            _State->_BandwidthAmount = std::clamp(::_wtof(Text), MinBandwidthAmount, MaxBandwidthAmount);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_SHAPE_PARAMETER:
        {
            _State->_KernelShapeParameter = std::clamp(::_wtof(Text), MinWindowParameter, MaxWindowParameter);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_ASYMMETRY:
        {
            _State->_KernelAsymmetry = std::clamp(::_wtof(Text), MinWindowSkew, MaxWindowSkew);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        // SWIFT / Analog-style
        case IDC_FBO:
        {
            _State->_FilterBankOrder = std::clamp((size_t) ::_wtoi(Text), MinFilterBankOrder, MaxFilterBankOrder);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_TR:
        {
            _State->_TimeResolution = std::clamp(::_wtof(Text), MinTimeResolution, MaxTimeResolution);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_IIR_BW:
        {
            _State->_IIRBandwidth = std::clamp(::_wtof(Text), MinIIRBandwidth, MaxIIRBandwidth);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void transform_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    auto ChangedSettings = ConfigurationChanges::Renderer;

    switch (id)
    {
        default:
            return;

        // FFT
        case IDC_NUM_BINS_PARAMETER:
        {
            #pragma warning (disable: 4061)
            switch (_State->_FFTMode)
            {
                default:
                    break;

                case FFTMode::FFTCustom:
                {
                    SetNumericEdit(IDC_NUM_BINS_PARAMETER, (int64_t) _State->_FFTCustom); break;
                }

                case FFTMode::FFTDuration:
                {
                    SetNumericEdit(IDC_NUM_BINS_PARAMETER, (int64_t) _State->_FFTDuration); break;
                }
            }
            #pragma warning (default: 4061)
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_HOP_SIZE_FRACTION:
        {
            SetNumericEdit(id, (int64_t) (_State->_HopSizeFraction * 100.));
            break;
        }

        case IDC_KERNEL_SIZE:
        {
            SetNumericEdit(id, (int64_t) _State->_KernelSize);;
            break;
        }

        // Peak Detection
        case IDC_NUM_PEAKS:
        {
            SetNumericEdit(id, (int64_t) _State->_MaxPeakCount);;
            break;
        }

        case IDC_MIN_PEAK_LEVEL:
        {
            SetNumericEdit(id, (int64_t) (_State->_MinPeakLevel * 100.));
            break;
        }

        case IDC_MIN_PEAK_PROMINENCE:
        {
            SetNumericEdit(id, (int64_t) (_State->_MinPeakProminence * 100.));
            break;
        }

        case IDC_BAND_SPAN:
        {
            SetNumericEdit(id, (int64_t) _State->_BandSpan);
            break;
        }

        case IDC_MIN_PEAK_DISTANCE:
        {
            SetNumericEdit(id, _State->_MinPeakDistance);
            break;
        }

        // Window
        case IDC_WINDOW_PARAMETER:
        {
            SetNumericEdit(id, _State->_WindowParameter);
            break;
        }

        case IDC_WINDOW_SKEW:
        {
            SetNumericEdit(id, _State->_WindowSkew);
            break;
        }

        case IDC_REACTION_ALIGNMENT:
        {
            SetNumericEdit(id, _State->_ReactionAlignment);
            break;
        }

        // Brown-Puckette CQT
        case IDC_BW_OFFSET:
        {
            SetNumericEdit(id, _State->_BandwidthOffset);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_CAP:
        {
            SetNumericEdit(id, _State->_BandwidthCap);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_BW_AMOUNT:
        {
            SetNumericEdit(id, _State->_BandwidthAmount);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_SHAPE_PARAMETER:
        {
            SetNumericEdit(id, _State->_KernelShapeParameter);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_KERNEL_ASYMMETRY:
        {
            SetNumericEdit(id, _State->_KernelAsymmetry);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        // SWIFT / Analog-style
        case IDC_FBO:
        {
            SetNumericEdit(id, (int64_t) _State->_FilterBankOrder);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_TR:
        {
            SetNumericEdit(id, _State->_TimeResolution);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }

        case IDC_IIR_BW:
        {
            SetNumericEdit(id, _State->_IIRBandwidth);
            ChangedSettings = ConfigurationChanges::All;
            break;
        }
    }

    NotifyParent(ChangedSettings);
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
    if (_State == nullptr)
        return -1;

    auto ChangedSettings = ConfigurationChanges::All;
    auto nmud = (LPNMUPDOWN) nmhd;

    switch (nmhd->idFrom)
    {
        default:
            return -1;

        case IDC_KERNEL_SIZE_SPIN:
        {
            if (!SetProperty(_State->_KernelSize, ClampNewSpinPosition(nmud, MinKernelSize, MaxKernelSize)))
                return -1;

            break;
        }
    }

    NotifyParent(ChangedSettings);

    return 0;
}
