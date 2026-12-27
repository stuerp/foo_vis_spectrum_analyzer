
/** $VER: FiltersPage.cpp (2026.12.27) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "FiltersPage.h"
#include "Support.h"
#include "Log.h"
#include <cmath>
#include <cstdint>

/// <summary>
/// Initializes the page.
/// </summary>
BOOL filters_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    static const std::pair<int, const char *> Tips[] =
    {
        { IDC_ACOUSTIC_FILTER,  "Selects the Weighting function that will be applied." },

        { IDC_FREQ_SHIFT,       "Shifts the frequency at which the complete weighting curve is evaluated. Expressed in spectrum-bin units that are converted to Hz using the current sample rate and bin count." },

        { IDC_FREQ_TILT,        "Adjusts the spectrum by the specified number of dB per octave. Positive values emphasize higher frequencies; negative values emphasize lower frequencies." },
        { IDC_FREQ_TILT_PIVOT,  "Frequency at which the tilt adjustment is 0 dB." },

        { IDC_EQ_AMT,           "Controls the strength of the equalization curve. Zero disables equalization; positive values increase the effect." },
        { IDC_EQ_DEPTH,         "Adjusts the scale and shape of the equalization curve." },
        { IDC_EQ_OFFS,          "Moves the equalization curve along the frequency axis. Higher values shift its features toward higher frequencies." },

        { IDC_WT_AMT,           "Sets how strongly the selected acoustic weighting curve is applied. Zero disables weighting; one applies the full curve." },

        { IDC_CROSSOVER_MODE,   "Selects the mode of the crossover filter." },

        { IDC_LOW_BAND,         "Specifies the end of the low frequency band of the crossover filter in Hz." },
        { IDC_HIGH_BAND,        "Specifies the start of the high frequency band of the crossover filter in Hz." },
    };

    for (const auto & [ID, Text] : Tips)
        _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) GetDlgItem(ID).m_hWnd, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void filters_page_t::InitializeControls() noexcept
{
    {
        auto w = (CComboBox) GetDlgItem(IDC_ACOUSTIC_FILTER);

        w.ResetContent();

        for (const auto & x : { L"None", L"A-weighting", L"B-weighting", L"C-weighting", L"D-weighting", L"M-weighting (ITU-R 468)" })
            w.AddString(x);

        w.SetCurSel((int) _State->_WeightingType);
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
        };

        InitializeNumericEdit(IDC_FREQ_SHIFT, _State->_FrequencyShift);
        InitializeSpinControl(IDC_FREQ_SHIFT_SPIN, (int) std::lround(_State->_FrequencyShift * 100.), (int) std::lround(MinFrequencyShift * 100.), (int) std::lround(MaxFrequencyShift * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
        };

        InitializeNumericEdit(IDC_FREQ_TILT, _State->_FrequencyTilt);
        InitializeSpinControl(IDC_FREQ_TILT_SPIN, (int) std::lround(_State->_FrequencyTilt * 100.), (int) std::lround(MinFrequencyTilt * 100.), (int) std::lround(MaxFrequencyTilt * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
            { 2,    1000 }, //    10.0
            { 3,    2500 }, //    25.0
            { 4,    5000 }, //    50.0
            { 5,   10000 }, //   100.0
            { 6,  100000 }, //  1000.0
            { 7, 1000000 }, // 10000.0
        };

        InitializeNumericEdit(IDC_FREQ_TILT_PIVOT, _State->_FrequencyTiltPivot);
        InitializeSpinControl(IDC_FREQ_TILT_PIVOT_SPIN, (int) std::lround(_State->_FrequencyTiltPivot * 100.), (int) std::lround(MinFrequencyTiltPivot * 100.), (int) std::lround(MaxFrequencyTiltPivot * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
        };

        InitializeNumericEdit(IDC_EQ_AMT, _State->_EqualizationAmount);
        InitializeSpinControl(IDC_EQ_AMT_SPIN, (int) std::lround(_State->_EqualizationAmount * 100.), (int) std::lround(MinEqualizationAmount * 100.), (int) std::lround(MaxEqualizationAmount * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
            { 2,    1000 }, //    10.0
            { 3,    2500 }, //    25.0
            { 4,    5000 }, //    50.0
            { 5,   10000 }, //   100.0
            { 6,  100000 }, //  1000.0
            { 7, 1000000 }, // 10000.0
        };

        InitializeNumericEdit(IDC_EQ_OFFS, _State->_EqualizationFreqScale);
        InitializeSpinControl(IDC_EQ_OFFS_SPIN, (int) std::lround(_State->_EqualizationFreqScale * 100.), (int) std::lround(MinEqualizationFreqScale * 100.), (int) std::lround(MaxEqualizationFreqScale * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,     100 }, //     1.0
            { 2,    1000 }, //    10.0
            { 3,    2500 }, //    25.0
            { 4,    5000 }, //    50.0
            { 5,   10000 }, //   100.0
            { 6,  100000 }, //  1000.0
            { 7, 1000000 }, // 10000.0
        };

        InitializeNumericEdit(IDC_EQ_DEPTH, _State->_EqualizationDepth);
        InitializeSpinControl(IDC_EQ_DEPTH_SPIN, (int) std::lround(_State->_EqualizationDepth * 100.), (int) std::lround(MinEqualizationDepth * 100.), (int) std::lround(MaxEqualizationDepth * 100.), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,  1 }, // 0.01
            { 2,  5 }, // 0.05
            { 3, 10 }, // 0.10
        };

        InitializeNumericEdit(IDC_WT_AMT, _State->_WeightingAmount);
        InitializeSpinControl(IDC_WT_AMT_SPIN, (int) std::lround(_State->_WeightingAmount * 100.), (int) std::lround(MinWeightingAmount * 100.), (int) std::lround(MaxWeightingAmount * 100.), Accel, std::size(Accel));
    }

    {
        auto w = (CComboBox) GetDlgItem(IDC_CROSSOVER_MODE);

        w.ResetContent();

        for (const auto & x : { L"None", L"1st order", L"4-th order Linkwitz-Riley", })
            w.AddString(x);

        w.SetCurSel((int) _State->_CrossoverMode);
    }

    {
        InitializeNumericEdit(IDC_LOW_BAND, _State->_LowBand);
    }

    {
        InitializeNumericEdit(IDC_HIGH_BAND, _State->_HighBand);
    }

    UpdateControls();

    _DirtyEdits.clear();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void filters_page_t::UpdateControls() noexcept
{
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsGoniometer   = (_State->_VisualizationType == VisualizationType::Goniometer);
    const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);

    const bool SupportsWeighingFilter = !(IsPeakMeter || IsBalanceMeter || IsOscilloscope || IsBitMeter || IsTester);

    {
        GetDlgItem(IDC_ACOUSTIC_FILTER).EnableWindow(SupportsWeighingFilter);

        const bool HasFilter = (_State->_WeightingType != WeightingType::None) && SupportsWeighingFilter;

        for (const auto & Iter : { IDC_FREQ_SHIFT, IDC_FREQ_SHIFT_SPIN, IDC_FREQ_TILT, IDC_FREQ_TILT_SPIN, IDC_FREQ_TILT_PIVOT, IDC_FREQ_TILT_PIVOT_SPIN, IDC_EQ_AMT, IDC_EQ_AMT_SPIN, IDC_EQ_OFFS, IDC_EQ_OFFS_SPIN, IDC_EQ_DEPTH, IDC_EQ_DEPTH_SPIN, IDC_WT_AMT, IDC_WT_AMT_SPIN })
            GetDlgItem(Iter).EnableWindow(HasFilter);
    }

    {
        GetDlgItem(IDC_CROSSOVER_MODE).EnableWindow(IsGoniometer);

        const bool HasCrossover = (_State->_CrossoverMode != crossover::Mode::None);

        GetDlgItem(IDC_LOW_BAND) .EnableWindow(IsGoniometer && HasCrossover);
        GetDlgItem(IDC_HIGH_BAND).EnableWindow(IsGoniometer && HasCrossover);
    }
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void filters_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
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

        case IDC_ACOUSTIC_FILTER:
        {
            _State->_WeightingType = (WeightingType) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_CROSSOVER_MODE:
        {
            _State->_CrossoverMode = (crossover::Mode) SelectedIndex;

            UpdateControls();
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void filters_page_t::OnEditChange(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    _DirtyEdits.insert(id);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void filters_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    CommitEdit(id);
}

/// <summary>
/// Handles a notification from an UpDown control.
/// </summary>
LRESULT filters_page_t::OnDeltaPos(LPNMHDR nmhd) noexcept
{
    if (_State == nullptr)
        return 1;

    int EditID = 0;

    switch (nmhd->idFrom)
    {
        case IDC_FREQ_SHIFT_SPIN:       EditID = IDC_FREQ_SHIFT; break;
        case IDC_FREQ_TILT_SPIN:        EditID = IDC_FREQ_TILT; break;
        case IDC_FREQ_TILT_PIVOT_SPIN:  EditID = IDC_FREQ_TILT_PIVOT; break;
        case IDC_EQ_AMT_SPIN:           EditID = IDC_EQ_AMT; break;
        case IDC_EQ_OFFS_SPIN:          EditID = IDC_EQ_OFFS; break;
        case IDC_EQ_DEPTH_SPIN:         EditID = IDC_EQ_DEPTH; break;
        case IDC_WT_AMT_SPIN:           EditID = IDC_WT_AMT; break;
        default:                        return 1;
    }

    CommitEdit(EditID);

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);
    auto nmud = (LPNMUPDOWN) nmhd;
    int Position = nmud->iPos;
    bool HasChanged = false;

    switch (nmhd->idFrom)
    {
        case IDC_FREQ_SHIFT_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_FrequencyShift * 100.), (int64_t) std::lround(MinFrequencyShift * 100.), (int64_t) std::lround(MaxFrequencyShift * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_FrequencyShift, (double) Position / 100.);
            SetNumericEdit(IDC_FREQ_SHIFT, _State->_FrequencyShift);
            break;
        }
        case IDC_FREQ_TILT_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_FrequencyTilt * 100.), (int64_t) std::lround(MinFrequencyTilt * 100.), (int64_t) std::lround(MaxFrequencyTilt * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_FrequencyTilt, (double) Position / 100.);
            SetNumericEdit(IDC_FREQ_TILT, _State->_FrequencyTilt);
            break;
        }
        case IDC_FREQ_TILT_PIVOT_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_FrequencyTiltPivot * 100.), (int64_t) std::lround(MinFrequencyTiltPivot * 100.), (int64_t) std::lround(MaxFrequencyTiltPivot * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_FrequencyTiltPivot, (double) Position / 100.);
            SetNumericEdit(IDC_FREQ_TILT_PIVOT, _State->_FrequencyTiltPivot);
            break;
        }
        case IDC_EQ_AMT_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_EqualizationAmount * 100.), (int64_t) std::lround(MinEqualizationAmount * 100.), (int64_t) std::lround(MaxEqualizationAmount * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_EqualizationAmount, (double) Position / 100.);
            SetNumericEdit(IDC_EQ_AMT, _State->_EqualizationAmount);
            break;
        }
        case IDC_EQ_OFFS_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_EqualizationFreqScale * 100.), (int64_t) std::lround(MinEqualizationFreqScale * 100.), (int64_t) std::lround(MaxEqualizationFreqScale * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_EqualizationFreqScale, (double) Position / 100.);
            SetNumericEdit(IDC_EQ_OFFS, _State->_EqualizationFreqScale);
            break;
        }
        case IDC_EQ_DEPTH_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_EqualizationDepth * 100.), (int64_t) std::lround(MinEqualizationDepth * 100.), (int64_t) std::lround(MaxEqualizationDepth * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_EqualizationDepth, (double) Position / 100.);
            SetNumericEdit(IDC_EQ_DEPTH, _State->_EqualizationDepth);
            break;
        }
        case IDC_WT_AMT_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_WeightingAmount * 100.), (int64_t) std::lround(MinWeightingAmount * 100.), (int64_t) std::lround(MaxWeightingAmount * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_WeightingAmount, (double) Position / 100.);
            SetNumericEdit(IDC_WT_AMT, _State->_WeightingAmount);
            break;
        }
        default:
            return 1;
    }

    // Keep the spinner and buddy edit synchronized without a second default increment.
    CUpDownCtrl(nmud->hdr.hwndFrom).SetPos32(Position);

    if (HasChanged)
        NotifyParent(ConfigurationChanges::All);

    return 1;
}

/// <summary>
/// Validates and commits a numeric edit control.
/// </summary>
bool filters_page_t::CommitEdit(int id) noexcept
{
    if ((_State == nullptr) || (_DirtyEdits.find(id) == _DirtyEdits.end()))
        return false;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    _DirtyEdits.erase(id);

    auto ChangedSettings = ConfigurationChanges::All;

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    const auto [Integer, Real, IsValid] = ParseNumericValue(Text, NumericType::Real);

    bool HasChanged = false;

    switch (id)
    {
        case IDC_FREQ_SHIFT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FrequencyShift, std::clamp(Real, MinFrequencyShift, MaxFrequencyShift));

            SetNumericEdit(id, _State->_FrequencyShift);
            SetSpinPosition(IDC_FREQ_SHIFT_SPIN, (int) std::lround(_State->_FrequencyShift * 100.));
            break;
        }

        case IDC_FREQ_TILT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FrequencyTilt, std::clamp(Real, MinFrequencyTilt, MaxFrequencyTilt));

            SetNumericEdit(id, _State->_FrequencyTilt);
            SetSpinPosition(IDC_FREQ_TILT_SPIN, (int) std::lround(_State->_FrequencyTilt * 100.));
            break;
        }

        case IDC_FREQ_TILT_PIVOT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_FrequencyTiltPivot, std::clamp(Real, MinFrequencyTiltPivot, MaxFrequencyTiltPivot));

            SetNumericEdit(id, _State->_FrequencyTiltPivot);
            SetSpinPosition(IDC_FREQ_TILT_PIVOT_SPIN, (int) std::lround(_State->_FrequencyTiltPivot * 100.));
            break;
        }

        case IDC_EQ_AMT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_EqualizationAmount, std::clamp(Real, MinEqualizationAmount, MaxEqualizationAmount));

            SetNumericEdit(id, _State->_EqualizationAmount);
            SetSpinPosition(IDC_EQ_AMT_SPIN, (int) std::lround(_State->_EqualizationAmount * 100.));
            break;
        }

        case IDC_EQ_OFFS:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_EqualizationFreqScale, std::clamp(Real, MinEqualizationFreqScale, MaxEqualizationFreqScale));

            SetNumericEdit(id, _State->_EqualizationFreqScale);
            SetSpinPosition(IDC_EQ_OFFS_SPIN, (int) std::lround(_State->_EqualizationFreqScale * 100.));
            break;
        }

        case IDC_EQ_DEPTH:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_EqualizationDepth, std::clamp(Real, MinEqualizationDepth, MaxEqualizationDepth));

            SetNumericEdit(id, _State->_EqualizationDepth);
            SetSpinPosition(IDC_EQ_DEPTH_SPIN, (int) std::lround(_State->_EqualizationDepth * 100.));
            break;
        }

        case IDC_WT_AMT:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_WeightingAmount, std::clamp(Real, MinWeightingAmount, MaxWeightingAmount));

            SetNumericEdit(id, _State->_WeightingAmount);
            SetSpinPosition(IDC_WT_AMT_SPIN, (int) std::lround(_State->_WeightingAmount * 100.));
            break;
        }

        case IDC_LOW_BAND:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_LowBand, std::clamp(Real, MinLowBand, MaxLowBand));

            SetNumericEdit(id, _State->_LowBand);
            break;
        }

        case IDC_HIGH_BAND:
        {
            if (IsValid)
                HasChanged = SetProperty(_State->_HighBand, std::clamp(Real, MinHighBand, MaxHighBand));

            SetNumericEdit(id, _State->_HighBand);
            break;
        }

        default:
            return false;
    }

    if (HasChanged)
        NotifyParent(ChangedSettings);

    return HasChanged;
}
