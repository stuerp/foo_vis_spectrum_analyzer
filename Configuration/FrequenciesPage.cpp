
/** $VER: FrequenciesPage.cpp (2026.12.27) P. Stuer - Implements a configuration dialog page. **/

#include "pch.h"

#include "FrequenciesPage.h"
#include "Support.h"
#include "Log.h"

#include <cerrno>
#include <cmath>
#include <cwchar>

/// <summary>
/// Initializes the page.
/// </summary>
BOOL frequencies_page_t::OnInitDialog(CWindow w, LPARAM lParam) noexcept
{
    __super::OnInitDialog(w, lParam);

    static const std::pair<int, const char *> Tips[] =
    {
        { IDC_DISTRIBUTION, "Determines how the frequencies are distributed" },

        { IDC_NUM_BANDS, "Determines how many frequency bands are used" },
        { IDC_NUM_MEL_BANDS, "Determines how many mel bands are used" },

        { IDC_LO_FREQUENCY, "Center frequency of the first band" },
        { IDC_HI_FREQUENCY, "Center frequency of the last band" },

        { IDC_MIN_NOTE, "Note that determines the center frequency of the first band" },
        { IDC_MAX_NOTE, "Note that determines the center frequency of the last band" },

        { IDC_BANDS_PER_OCTAVE, "Number of frequency bands per octave" },

        { IDC_PITCH, "Frequency of the tuning pitch" },
        { IDC_TRANSPOSE, "Determines how many semitones the frequencies will be transposed." },

        { IDC_SCALING_FUNCTION, "Determines which function is used to scale the frequencies." },
        { IDC_SKEW_FACTOR, "Affects any adjustable frequency scaling functions like hyperbolic sine and nth root. Higher values mean a more linear spectrum." },
        { IDC_BANDWIDTH, "Distance between the low and high frequency boundaries for each frequency band" },
    };

    for (const auto & [ID, Text] : Tips)
        _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) GetDlgItem(ID).m_hWnd, nullptr, (LPWSTR) msc::UTF8ToWide(Text).c_str()));

    return TRUE;
}

/// <summary>
/// Initializes the controls of the page.
/// </summary>
void frequencies_page_t::InitializeControls() noexcept
{
    {
        auto w = (CComboBox) GetDlgItem(IDC_DISTRIBUTION);

        w.ResetContent();

        for (const auto & x : { L"Linear", L"Octaves", L"AveePlayer", L"Mel", L"Decades" })
            w.AddString(x);

        w.SetCurSel((int) _State->_FrequencyDistribution);
    }

    {
        UDACCEL Accel[] =
        {
            { 1,  5 },
            { 2, 10 },
            { 3, 50 },
        };

        InitializeNumericEdit(IDC_NUM_BANDS, (int64_t) _State->_BandCount);
        InitializeSpinControl(IDC_NUM_BANDS_SPIN, (int) _State->_BandCount, MinBands, MaxBands, Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,  4 },
            { 2, 16 },
            { 3, 64 },
        };

        InitializeNumericEdit(IDC_NUM_MEL_BANDS, (int64_t) _State->_MelBandCount);
        InitializeSpinControl(IDC_NUM_MEL_BANDS_SPIN, (int) _State->_MelBandCount, MinMelBands, MaxMelBands, Accel, std::size(Accel));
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

        {
            InitializeNumericEdit(IDC_LO_FREQUENCY, (double) _State->_LoFrequency);
            InitializeSpinControl(IDC_LO_FREQUENCY_SPIN, (int) std::lround(_State->_LoFrequency * 100.f), (int) std::lround(MinFrequency * 100.f), (int) std::lround(MaxFrequency * 100.f), Accel, std::size(Accel));
        }

        {
            InitializeNumericEdit(IDC_HI_FREQUENCY, (double) _State->_HiFrequency);
            InitializeSpinControl(IDC_HI_FREQUENCY_SPIN, (int) std::lround(_State->_HiFrequency * 100.f), (int) std::lround(MinFrequency * 100.f), (int) std::lround(MaxFrequency * 100.f), Accel, std::size(Accel));
        }
    }

    {
        InitializeNoteEdit(IDC_MIN_NOTE, _State->_LoNote);
        InitializeSpinControl(IDC_MIN_NOTE_SPIN, (int) _State->_LoNote, (int) MinNote, (int) MaxNote, nullptr, 0);
    }

    {
        InitializeNoteEdit(IDC_MAX_NOTE, _State->_HiNote);
        InitializeSpinControl(IDC_MAX_NOTE_SPIN, (int) _State->_HiNote, (int) MinNote, (int) MaxNote, nullptr, 0);
    }

    {
        InitializeNumericEdit(IDC_BANDS_PER_OCTAVE, (int64_t) _State->_BandsPerOctave);
        InitializeSpinControl(IDC_BANDS_PER_OCTAVE_SPIN, (int) _State->_BandsPerOctave, (int) MinBandsPerOctave, (int) MaxBandsPerOctave, nullptr, 0);
    }

    {
        UDACCEL Accel[] =
        {
            { 1,    50 }, //   0.5
            { 2,   100 }, //   1.0
            { 3,  1000 }, //  10.0
            { 4,  2500 }, //  25.0
            { 5,  5000 }, //  50.0
            { 6, 10000 }, // 100.0
        };

        InitializeNumericEdit(IDC_PITCH, (double) _State->_TuningPitch);
        InitializeSpinControl(IDC_PITCH_SPIN, (int) std::lround(_State->_TuningPitch * 100.f), (int) std::lround(MinPitch * 100.f), (int) std::lround(MaxPitch * 100.f), Accel, std::size(Accel));
    }

    {
        InitializeNumericEdit(IDC_TRANSPOSE, (int64_t) _State->_Transpose);
        InitializeSpinControl(IDC_TRANSPOSE_SPIN, (int) _State->_Transpose, (int) MinTranspose, (int) MaxTranspose, nullptr, 0);
    }

    {
        auto w = (CComboBox) GetDlgItem(IDC_SCALING_FUNCTION);

        w.ResetContent();

        for (const auto & x : { L"Linear", L"Logarithmic", L"Shifted Logarithmic", L"Mel", L"Bark", L"Adjustable Bark", L"ERB", L"Cams", L"Hyperbolic Sine", L"Nth Root", L"Negative Exponential", L"Period" })
            w.AddString(x);

        w.SetCurSel((int) _State->_ScalingFunction);
    }

    {
        UDACCEL Accel[] =
        {
            { 1,    1 }, // 0.01
            { 2,    5 }, // 0.05
            { 3,   10 }, // 0.10
        };

        InitializeNumericEdit(IDC_SKEW_FACTOR, (double) _State->_SkewFactor);
        InitializeSpinControl(IDC_SKEW_FACTOR_SPIN, (int) std::lround(_State->_SkewFactor * 100.f), (int) std::lround(MinSkewFactor * 100.f), (int) std::lround(MaxSkewFactor * 100.f), Accel, std::size(Accel));
    }

    {
        UDACCEL Accel[] =
        {
            { 1,   1 }, //  0.1
            { 2,   5 }, //  0.5
            { 3,  10 }, //  1.0
            { 4,  50 }, //  5.0
        };

        InitializeNumericEdit(IDC_BANDWIDTH, (double) _State->_Bandwidth, 0, 1);
        InitializeSpinControl(IDC_BANDWIDTH_SPIN, (int) std::lround(_State->_Bandwidth * 10.f), (int) std::lround(MinBandwidth * 10.f), (int) std::lround(MaxBandwidth * 10.f), Accel, std::size(Accel));
    }

    UpdateControls();

    _DirtyEdits.clear();
}

/// <summary>
/// Updates the controls of the page.
/// </summary>
void frequencies_page_t::UpdateControls() noexcept
{
    const bool IsPeakMeter    = (_State->_VisualizationType == VisualizationType::PeakMeter);
    const bool IsBalanceMeter = (_State->_VisualizationType == VisualizationType::BalanceMeter);
    const bool IsOscilloscope = (_State->_VisualizationType == VisualizationType::Oscilloscope);
    const bool IsBitMeter     = (_State->_VisualizationType == VisualizationType::BitMeter);
    const bool IsTester       = (_State->_VisualizationType == VisualizationType::Tester);
    const bool IsD3DTester    = (_State->_VisualizationType == VisualizationType::D3DTester);

    const bool SupportsFrequencies = !(IsPeakMeter || IsBalanceMeter || IsOscilloscope || IsBitMeter || IsTester || IsD3DTester);

    if (SupportsFrequencies)
    {
        for (const auto & Iter : { IDC_DISTRIBUTION, IDC_SCALING_FUNCTION })
            GetDlgItem(Iter).EnableWindow(true);

        const bool IsOctaves = (_State->_FrequencyDistribution == FrequencyDistribution::Octaves);
        const bool IsMel     = (_State->_FrequencyDistribution == FrequencyDistribution::Mel);

        GetDlgItem(IDC_NUM_BANDS)     .EnableWindow(!IsOctaves && !IsMel);
        GetDlgItem(IDC_NUM_BANDS_SPIN).EnableWindow(!IsOctaves && !IsMel);

        for (const auto & Iter : { IDC_MIN_NOTE, IDC_MIN_NOTE_SPIN, IDC_MAX_NOTE, IDC_MAX_NOTE_SPIN, IDC_BANDS_PER_OCTAVE, IDC_BANDS_PER_OCTAVE_SPIN, IDC_PITCH, IDC_PITCH_SPIN, IDC_TRANSPOSE, IDC_TRANSPOSE_SPIN })
            GetDlgItem(Iter).EnableWindow(IsOctaves);

        for (const auto & Iter : { IDC_LO_FREQUENCY, IDC_LO_FREQUENCY_SPIN, IDC_HI_FREQUENCY, IDC_HI_FREQUENCY_SPIN })
            GetDlgItem(Iter).EnableWindow(!IsOctaves);

        for (const auto & Iter : { IDC_NUM_MEL_BANDS, IDC_NUM_MEL_BANDS_SPIN })
            GetDlgItem(Iter).EnableWindow(IsMel);

        for (const auto & Iter : { IDC_SKEW_FACTOR, IDC_SKEW_FACTOR_SPIN, IDC_BANDWIDTH, IDC_BANDWIDTH_SPIN })
            GetDlgItem(Iter).EnableWindow(!IsMel);
    }
    else
    {
        for (const auto & Iter :
        {
            IDC_DISTRIBUTION,
            IDC_NUM_BANDS, IDC_NUM_BANDS_SPIN,
            IDC_NUM_MEL_BANDS, IDC_NUM_MEL_BANDS_SPIN,
            IDC_LO_FREQUENCY, IDC_LO_FREQUENCY_SPIN, IDC_HI_FREQUENCY, IDC_HI_FREQUENCY_SPIN,
            IDC_MIN_NOTE, IDC_MIN_NOTE_SPIN, IDC_MAX_NOTE, IDC_MAX_NOTE_SPIN,
            IDC_BANDS_PER_OCTAVE, IDC_BANDS_PER_OCTAVE_SPIN,
            IDC_PITCH, IDC_PITCH_SPIN,
            IDC_TRANSPOSE, IDC_TRANSPOSE_SPIN,
            IDC_SCALING_FUNCTION,
            IDC_SKEW_FACTOR, IDC_SKEW_FACTOR_SPIN,
            IDC_BANDWIDTH, IDC_BANDWIDTH_SPIN,
        })
            GetDlgItem(Iter).EnableWindow(false);
    }
}

/// <summary>
/// Terminates the controls of the dialog.
/// </summary>
/// <remarks>This is necessary to release the DirectX resources in case the control gets recreated later on.</remarks>
void frequencies_page_t::TerminateControls() noexcept
{
    _DirtyEdits.clear();

    for (auto & Iter : _NumericEdits)
        Iter->Terminate();

    _NumericEdits.clear();
}

/// <summary>
/// Handles an update of the selected item of a combo box.
/// </summary>
void frequencies_page_t::OnSelectionChanged(UINT notificationCode, int id, CWindow w) noexcept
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

        case IDC_DISTRIBUTION:
        {
            _State->_FrequencyDistribution = (FrequencyDistribution) SelectedIndex;

            UpdateControls();
            break;
        }

        case IDC_SCALING_FUNCTION:
        {
            _State->_ScalingFunction = (ScalingFunction) SelectedIndex;
            break;
        }
    }

    NotifyParent(ChangedSettings);
}

/// <summary>
/// Handles the notification when the content of an edit control has been changed.
/// </summary>
void frequencies_page_t::OnEditChange(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications || (code != EN_CHANGE))
        return;

    // Keep incomplete input in the edit control until it loses focus.
    _DirtyEdits.insert(id);
}

/// <summary>
/// Handles the notification when a control loses focus.
/// </summary>
void frequencies_page_t::OnEditLostFocus(UINT code, int id, CWindow) noexcept
{
    if ((_State == nullptr) || _IgnoreNotifications)
        return;

    CommitEdit(id);
}

/// <summary>
/// Handles a notification from an UpDown control.
/// </summary>
LRESULT frequencies_page_t::OnDeltaPos(LPNMHDR nmhd) noexcept
{
    if (_State == nullptr)
        return 1;

    {
        int EditID = 0;

        switch (nmhd->idFrom)
        {
            case IDC_NUM_BANDS_SPIN:        EditID = IDC_NUM_BANDS; break;
            case IDC_NUM_MEL_BANDS_SPIN:    EditID = IDC_NUM_MEL_BANDS; break;
            case IDC_LO_FREQUENCY_SPIN:     EditID = IDC_LO_FREQUENCY; break;
            case IDC_HI_FREQUENCY_SPIN:     EditID = IDC_HI_FREQUENCY; break;
            case IDC_MIN_NOTE_SPIN:         EditID = IDC_MIN_NOTE; break;
            case IDC_MAX_NOTE_SPIN:         EditID = IDC_MAX_NOTE; break;
            case IDC_BANDS_PER_OCTAVE_SPIN: EditID = IDC_BANDS_PER_OCTAVE; break;
            case IDC_PITCH_SPIN:            EditID = IDC_PITCH; break;
            case IDC_TRANSPOSE_SPIN:        EditID = IDC_TRANSPOSE; break;
            case IDC_SKEW_FACTOR_SPIN:      EditID = IDC_SKEW_FACTOR; break;
            case IDC_BANDWIDTH_SPIN:        EditID = IDC_BANDWIDTH; break;
            default:                        return 1;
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

        case IDC_NUM_BANDS_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_BandCount, MinBands, MaxBands, nmud->iDelta);
            HasChanged = SetProperty(_State->_BandCount, (size_t) Position);

            SetNumericEdit(IDC_NUM_BANDS, (int64_t) _State->_BandCount);
            break;
        }

        case IDC_NUM_MEL_BANDS_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_MelBandCount, MinMelBands, MaxMelBands, nmud->iDelta);
            HasChanged = SetProperty(_State->_MelBandCount, (size_t) Position);

            SetNumericEdit(IDC_NUM_MEL_BANDS, (int64_t) _State->_MelBandCount);
            break;
        }

        case IDC_LO_FREQUENCY_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_LoFrequency * 100.), (int64_t) std::lround(MinFrequency * 100.), (int64_t) std::lround(std::min(MaxFrequency, _State->_HiFrequency) * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_LoFrequency, (double) Position / 100.);

            SetNumericEdit(IDC_LO_FREQUENCY, _State->_LoFrequency);
            break;
        }

        case IDC_HI_FREQUENCY_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_HiFrequency * 100.), (int64_t) std::lround(std::max(MinFrequency, _State->_LoFrequency) * 100.), (int64_t) std::lround(MaxFrequency * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_HiFrequency, (double) Position / 100.);

            SetNumericEdit(IDC_HI_FREQUENCY, _State->_HiFrequency);
            break;
        }

        case IDC_MIN_NOTE_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_LoNote, MinNote, std::min((uint32_t) MaxNote, _State->_HiNote), nmud->iDelta);
            HasChanged = SetProperty(_State->_LoNote, (uint32_t) Position);

            SetNote(IDC_MIN_NOTE, _State->_LoNote);
            break;
        }

        case IDC_MAX_NOTE_SPIN:
        {
            Position = CalculateSpinPosition( (int64_t) _State->_HiNote, std::max((uint32_t) MinNote, _State->_LoNote), MaxNote, nmud->iDelta);
            HasChanged = SetProperty(_State->_HiNote, (uint32_t) Position);

            SetNote(IDC_MAX_NOTE, _State->_HiNote);
            break;
        }

        case IDC_BANDS_PER_OCTAVE_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) _State->_BandsPerOctave, MinBandsPerOctave, MaxBandsPerOctave, nmud->iDelta);
            HasChanged = SetProperty(_State->_BandsPerOctave, (uint32_t) Position);

            SetNumericEdit(IDC_BANDS_PER_OCTAVE, (int64_t) _State->_BandsPerOctave);
            break;
        }

        case IDC_PITCH_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_TuningPitch * 100.), (int64_t) std::lround(MinPitch * 100.), (int64_t) std::lround(MaxPitch * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_TuningPitch, (double) Position / 100.);

            SetNumericEdit(IDC_PITCH, _State->_TuningPitch);
            break;
        }

        case IDC_TRANSPOSE_SPIN:
        {
            Position = CalculateSpinPosition(_State->_Transpose, MinTranspose, MaxTranspose, nmud->iDelta);
            HasChanged = SetProperty(_State->_Transpose, Position);

            SetNumericEdit(IDC_TRANSPOSE, (int64_t) _State->_Transpose);
            break;
        }

        case IDC_SKEW_FACTOR_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_SkewFactor * 100.), (int64_t) std::lround(MinSkewFactor * 100.), (int64_t) std::lround(MaxSkewFactor * 100.), nmud->iDelta);
            HasChanged = SetProperty(_State->_SkewFactor, (double) Position / 100.);

            SetNumericEdit(IDC_SKEW_FACTOR, _State->_SkewFactor);
            break;
        }

        case IDC_BANDWIDTH_SPIN:
        {
            Position = CalculateSpinPosition((int64_t) std::lround(_State->_Bandwidth * 10.), (int64_t) std::lround(MinBandwidth * 10.), (int64_t) std::lround(MaxBandwidth * 10.), nmud->iDelta);
            HasChanged = SetProperty(_State->_Bandwidth, (double) Position / 10.);

            SetNumericEdit(IDC_BANDWIDTH, _State->_Bandwidth, 0, 1);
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
/// Handles the notification when a button is clicked.
/// </summary>
void frequencies_page_t::OnButtonClick(UINT, int id, CWindow) noexcept
{
/*
    if (_State == nullptr)
        return;

    auto ChangedSettings = ConfigurationChanges::Renderer;

    switch (id)
    {
        default:
            return;
    }

    NotifyParent(ChangedSettings);
*/
}

/// <summary>
/// Validates and commits a numeric edit control.
/// </summary>
bool frequencies_page_t::CommitEdit(int id) noexcept
{
    if ((_State == nullptr) || (_DirtyEdits.find(id) == _DirtyEdits.end()))
        return false;

    auto Scope = msc::toggle_t(_IgnoreNotifications, true);

    _DirtyEdits.erase(id);

    WCHAR Text[MAX_PATH] = { };

    GetDlgItemTextW(id, Text, _countof(Text));

    const auto Type = ((id == IDC_NUM_BANDS) || (id == IDC_NUM_MEL_BANDS) || (id == IDC_BANDS_PER_OCTAVE) || (id == IDC_TRANSPOSE)) ? NumericType::Integer : NumericType::Real;
    const auto [Integer, Real, IsValid] = ParseNumericValue(Text, Type);

    bool Changed = false;

    switch (id)
    {
        default:
        {
            return false;
        }

        case IDC_NUM_BANDS:
            if (IsValid)
                Changed = SetProperty(_State->_BandCount, (size_t) std::clamp(Integer, (int64_t) MinBands, (int64_t) MaxBands));

            SetNumericEdit(id, (int64_t) _State->_BandCount);
            SetSpinPosition(IDC_NUM_BANDS_SPIN, (int) _State->_BandCount);
            break;

        case IDC_NUM_MEL_BANDS:
            if (IsValid)
                Changed = SetProperty(_State->_MelBandCount, (size_t) std::clamp(Integer, (int64_t) MinMelBands, (int64_t) MaxMelBands));

            SetNumericEdit(id, (int64_t) _State->_MelBandCount);
            SetSpinPosition(IDC_NUM_MEL_BANDS_SPIN, (int) _State->_MelBandCount);
            break;

        case IDC_LO_FREQUENCY:
        {
            if (IsValid)
                Changed = SetProperty(_State->_LoFrequency, std::min(std::clamp(Real, MinFrequency, MaxFrequency), _State->_HiFrequency));

            SetNumericEdit(id, _State->_LoFrequency);
            SetSpinPosition(IDC_LO_FREQUENCY_SPIN, (int) std::lround(_State->_LoFrequency * 100.));
            break;
        }

        case IDC_HI_FREQUENCY:
            if (IsValid)
                Changed = SetProperty(_State->_HiFrequency, std::max(std::clamp(Real, MinFrequency, MaxFrequency), _State->_LoFrequency));

            SetNumericEdit(id, _State->_HiFrequency);
            SetSpinPosition(IDC_HI_FREQUENCY_SPIN, (int) std::lround(_State->_HiFrequency * 100.));
            break;

        case IDC_MIN_NOTE:
            // Notes are displayed as names; retain the spin control as their editor.
            SetNote(id, _State->_LoNote);
            break;

        case IDC_MAX_NOTE:
            // Notes are displayed as names; retain the spin control as their editor.
            SetNote(id, _State->_HiNote);
            break;

        case IDC_BANDS_PER_OCTAVE:
        {
            if (IsValid)
                Changed = SetProperty(_State->_BandsPerOctave, (uint32_t) std::clamp(Integer, (int64_t) MinBandsPerOctave, (int64_t) MaxBandsPerOctave));

            SetNumericEdit(id, (int64_t) _State->_BandsPerOctave);
            SetSpinPosition(IDC_BANDS_PER_OCTAVE_SPIN, (int) _State->_BandsPerOctave);
            break;
        }

        case IDC_PITCH:
        {
            if (IsValid)
                Changed = SetProperty(_State->_TuningPitch, std::clamp(Real, MinPitch, MaxPitch));

            SetNumericEdit(id, _State->_TuningPitch);
            SetSpinPosition(IDC_PITCH_SPIN, (int) std::lround(_State->_TuningPitch * 100.));
            break;
        }

        case IDC_TRANSPOSE:
            if (IsValid)
                Changed = SetProperty(_State->_Transpose, (int) std::clamp(Integer, (int64_t) MinTranspose, (int64_t) MaxTranspose));

            SetNumericEdit(id, (int64_t) _State->_Transpose);
            SetSpinPosition(IDC_TRANSPOSE_SPIN, _State->_Transpose);
            break;

        case IDC_SKEW_FACTOR:
            if (IsValid)
                Changed = SetProperty(_State->_SkewFactor, std::clamp(Real, MinSkewFactor, MaxSkewFactor));

            SetNumericEdit(id, _State->_SkewFactor);
            SetSpinPosition(IDC_SKEW_FACTOR_SPIN, (int) std::lround(_State->_SkewFactor * 100.));
            break;

        case IDC_BANDWIDTH:
            if (IsValid)
                Changed = SetProperty(_State->_Bandwidth, std::clamp(Real, MinBandwidth, MaxBandwidth));

            SetNumericEdit(id, _State->_Bandwidth, 0, 1);
            SetSpinPosition(IDC_BANDWIDTH_SPIN, (int) std::lround(_State->_Bandwidth * 10.));
            break;
    }

    if (Changed)
        NotifyParent(ConfigurationChanges::All);

    return Changed;
}
