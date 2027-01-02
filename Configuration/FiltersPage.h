
/** $VER: FiltersPage.h (2027.01.02) P. Stuer - Declares a configuration dialog page. **/

#pragma once

#include "pch.h"

#include "Page.h"

class filters_page_t : public page_t
{
public:
    filters_page_t(int id) : page_t(id) { }

    filters_page_t(const filters_page_t &) = delete;
    filters_page_t(filters_page_t &&) = delete;

    filters_page_t & operator=(const filters_page_t &) = delete;
    filters_page_t & operator=(filters_page_t &&) = delete;

    virtual ~filters_page_t() = default;

    BOOL OnInitDialog(CWindow w, LPARAM lParam) noexcept override final;

    void OnSelectionChanged(UINT, int, CWindow) noexcept override final;

    LRESULT OnDeltaPos(LPNMHDR nmhd) noexcept;

private:
    void InitializeControls() noexcept override final;
    void UpdateControls() noexcept override final;

    bool CommitEdit(HWND hControl, int id) noexcept override final;
};
