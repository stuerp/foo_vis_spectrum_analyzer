
/** $VER: VisualizationPage.h (2027.01.01) P. Stuer - Declares a configuration dialog page. **/

#pragma once

#include "pch.h"

#include "Page.h"

#include <array>
#include <unordered_set>

class visualization_page_t : public page_t
{
public:
    visualization_page_t(int id) : page_t(id) { }

    visualization_page_t(const visualization_page_t &) = delete;
    visualization_page_t(visualization_page_t &&) = delete;

    visualization_page_t & operator=(const visualization_page_t &) = delete;
    visualization_page_t & operator=(visualization_page_t &&) = delete;

    virtual ~visualization_page_t() = default;

    BOOL OnInitDialog(CWindow w, LPARAM lParam) noexcept override final;

    void OnSelectionChanged(UINT, int, CWindow) noexcept override final;
    void OnButtonClick(UINT, int, CWindow) noexcept override final;

    LRESULT OnDeltaPos(LPNMHDR nmhd) noexcept override final;

private:
    void InitializeChildControls(HWND hPage) noexcept;
    void InitializeControls() noexcept override;
    void UpdateControls() noexcept override;
    void UpdateEffect() noexcept;

    bool CommitEdit(HWND hControl, int id) noexcept override final;

    static INT_PTR CALLBACK ChildDialogProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept;
    void CreateChildPages() noexcept;
    void ShowChildPages() noexcept;

private:
    static constexpr size_t PageCount = 9;

    std::array<HWND, PageCount> _ChildPages { };

    HWND _CurrentPage = nullptr;
};
