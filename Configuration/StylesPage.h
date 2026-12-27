
/** $VER: StylesPage.h (2026.12.27) P. Stuer - Declares a configuration dialog page. **/

#pragma once

#include "pch.h"

#include "Page.h"

class styles_page_t : public CDialogResize<styles_page_t>, public page_t
{
public:
    styles_page_t(int id) : page_t(id) { }

    styles_page_t(const styles_page_t &) = delete;
    styles_page_t(styles_page_t &&) = delete;

    styles_page_t & operator=(const styles_page_t &) = delete;
    styles_page_t & operator=(styles_page_t &&) = delete;

    virtual ~styles_page_t() = default;

    BOOL OnInitDialog(CWindow w, LPARAM lParam) noexcept override final;

    void OnSelectionChanged(UINT, int, CWindow) noexcept override final;
    void OnEditChange(UINT, int, CWindow) noexcept override final;
    void OnEditLostFocus(UINT code, int id, CWindow) noexcept override final;
    void OnButtonClick(UINT, int, CWindow) noexcept override final;
    void OnDoubleClick(UINT code, int id, CWindow) noexcept override final;

    LRESULT OnDeltaPos(LPNMHDR nmhd) noexcept override final;
    LRESULT OnChanged(LPNMHDR nmhd) noexcept override final;

    LRESULT OnPositionChanging(LPNMHDR nmh) noexcept;

    LRESULT OnConfigurationChanged(UINT msg, WPARAM wParam, LPARAM lParam) noexcept override final;

    BEGIN_MSG_MAP(styles_page_t)
        NOTIFY_CODE_HANDLER_EX(CBN_POSITION_CHANGING, OnPositionChanging)

        CHAIN_MSG_MAP(page_t)
        CHAIN_MSG_MAP(CDialogResize<styles_page_t>)
    END_MSG_MAP()

    BEGIN_DLGRESIZE_MAP(styles_page_t)
        DLGRESIZE_CONTROL(IDC_STYLES, DLSZ_SIZE_Y)

        DLGRESIZE_CONTROL(IDC_GRADIENT, DLSZ_SIZE_Y)
        DLGRESIZE_CONTROL(IDC_GRADIENT_COLORS, DLSZ_SIZE_Y | DLSZ_REPAINT)

        DLGRESIZE_CONTROL(IDC_OPACITY_LBL, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_OPACITY, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_OPACITY_SPIN, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_OPACITY_UNIT, DLSZ_MOVE_Y)

        DLGRESIZE_CONTROL(IDC_THICKNESS_LBL, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_THICKNESS, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_THICKNESS_SPIN, DLSZ_MOVE_Y)

        DLGRESIZE_CONTROL(IDC_FONT_NAME_LBL, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_FONT_NAME, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_FONT_NAME_SELECT, DLSZ_MOVE_Y)

        DLGRESIZE_CONTROL(IDC_FONT_SIZE_LBL, DLSZ_MOVE_Y)
        DLGRESIZE_CONTROL(IDC_FONT_SIZE, DLSZ_MOVE_Y)
    END_DLGRESIZE_MAP()

private:
    void InitializeControls() noexcept final;
    void UpdateControls() noexcept override final;
    void TerminateControls() noexcept final;

    bool CommitEdit(int id) noexcept override final;
    void CommitPendingEdits() noexcept;

    void InitializeStyles() noexcept;
    void UpdateColorControls() noexcept;
    void UpdateGradientStopPositons(std::vector<gradient_stop_t> & gs, size_t index) const noexcept;
    void UpdateColorIndexControl(const style_t * style, int colorIndex) noexcept;

private:
    std::vector<VisualElement> _ActiveStyles;   // The styles that are relevant for the current visualization.
    size_t _SelectedStyle { };                  // Index of the selected style in the listbox.

    style_t * _PendingPositionStyle = nullptr;
    int _PendingPositionIndex = -1;

    color_button_t _ColorButton;
    color_button_t _GradientButton;
    color_list_box_t _ColorListBox;

    style_manager_t * _StyleManager;

    // An index of the styles to determine the display order in the configuration dialog.
    static constexpr VisualElement _StyleDisplayOrder[(size_t) VisualElement::Count] =
    {
        VisualElement::GraphBackground,
        VisualElement::GraphDescriptionText,
        VisualElement::GraphDescriptionBackground,

        VisualElement::XAxisText,
        VisualElement::XAxisLine,

        VisualElement::YAxisText,
        VisualElement::YAxisLine,

        VisualElement::HorizontalGridLine,
        VisualElement::VerticalGridLine,

        VisualElement::NyquistMarker,

        // Spectrum Analyzer
        VisualElement::BarArea,
        VisualElement::BarTop,

        VisualElement::BarPeakArea,
        VisualElement::BarPeakTop,

        VisualElement::BarDarkBackground,
        VisualElement::BarLightBackground,

        VisualElement::CurveLine,
        VisualElement::CurveArea,
        VisualElement::CurvePeakLine,
        VisualElement::CurvePeakArea,

        VisualElement::WindowFunction,
        VisualElement::WeighingFunction,

        VisualElement::PeakMarker,
        VisualElement::PeakText,

        // Spectrogram
        VisualElement::Spectrogram,

        // Peak Meter
        VisualElement::BarBackground,
        VisualElement::BarPeakLevel,
        VisualElement::Bar0dBPeakLevel,
        VisualElement::BarMaxPeakLevel,
        VisualElement::BarPeakLevelText,
        VisualElement::BarRMSLevel,
        VisualElement::Bar0dBRMSLevel,
        VisualElement::BarRMSLevelText,

        // Level Meter
        VisualElement::BarLeftRight,
        VisualElement::BarLeftRightIndicator,
        VisualElement::BarMidSide,
        VisualElement::BarMidSideIndicator,
        VisualElement::LevelMeterAxis,

        // Oscilloscope
        VisualElement::Signal,

        // Goniometer
        VisualElement::StaticText,
        VisualElement::StaticLines,

        // Bit Meter
        VisualElement::BarSign,
        VisualElement::BarExponent,
        VisualElement::BarMantissa,
    };
};
