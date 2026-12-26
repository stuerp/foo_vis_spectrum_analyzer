
/** $VER: FrequenciesPage.h (2026.12.16) P. Stuer - Declares a configuration dialog page. **/

#pragma once

#include "pch.h"

#include "Page.h"

#include <unordered_set>

class frequencies_page_t : public page_t
{
public:
    frequencies_page_t(int id) : page_t(id) { }

    frequencies_page_t(const frequencies_page_t &) = delete;
    frequencies_page_t(frequencies_page_t &&) = delete;

    frequencies_page_t & operator=(const frequencies_page_t &) = delete;
    frequencies_page_t & operator=(frequencies_page_t &&) = delete;

    virtual ~frequencies_page_t() = default;

    BOOL OnInitDialog(CWindow w, LPARAM lParam) noexcept override final;

    void OnSelectionChanged(UINT, int, CWindow) noexcept override final;
    void OnEditChange(UINT, int, CWindow) noexcept override final;
    void OnEditLostFocus(UINT code, int id, CWindow) noexcept override final;
    void OnButtonClick(UINT, int id, CWindow) noexcept override final;

    LRESULT OnDeltaPos(LPNMHDR nmhd) noexcept;

private:
    void InitializeControls() noexcept override final;
    void UpdateControls() noexcept override final;
    void TerminateControls() noexcept override final;

    bool CommitEdit(int id) noexcept;

private:
    std::unordered_set<int> _DirtyEdits;
};
