#pragma once

// kwxComboCtrl / kwxOwnerDrawnComboBox / popup helpers.
//
// wxComboCtrl and wxOwnerDrawnComboBox dispatch their customisation through
// protected virtuals that a foreign language cannot override, so these classes
// forward them to C callbacks stored as void*. This is the same shape as
// kwxAccessible in kwx_helper_accessible.h.
//
// The two popup classes are concrete wxComboPopup implementations: Create() is
// pure virtual in wxComboPopup, so a binding cannot supply a popup of its own.
// Each popup owns the control it shows (GetControl() returns it) and the class
// itself is the wxComboPopup, which keeps the handle valid for
// wxComboCtrl_SetPopupControl().

// kwxHookResult, the scratch slot the value-returning overrides below fill through
// kwxComboCtrl_SetHookResult / kwxOwnerDrawnComboBox_SetHookResult.
#include "kwx_helper_hooks.h"

// Called when the drop-down button is clicked. pObject is the value passed to
// kwxComboCtrl_CreateDefault() / kwxComboCtrl_CreateWith().
typedef void (*ComboCtrlVoidFunc)(void* pObject);

// AnimateShow(): rect is in screen coordinates. Return 1 when the popup has
// finished showing immediately, 0 when the caller has to call DoShowPopup().
typedef int (*ComboCtrlAnimateShowFunc)(void* pObject, int x, int y, int width, int height,
                                        int flags);

typedef void (*ComboCtrlDoShowPopupFunc)(void* pObject, int x, int y, int width, int height,
                                         int flags);

// popup is a wxComboPopup*. An empty callback is the supported way to suppress
// the wxWidgets assertion for a combo with a custom button action.
typedef void (*ComboCtrlSetPopupControlFunc)(void* pObject, void* popup);

// dc is a wxDC* and rect a wxRect*; both are only valid for the duration of the
// call — a caller must not retain them. item may be wxNOT_FOUND when painting
// the control itself.
typedef void (*ComboDrawItemFunc)(void* pObject, void* dc, void* rect, int item, int flags);

// Returns the item height/width; return -1 for the wxWidgets default.
typedef int (*ComboMeasureItemFunc)(void* pObject, size_t item);

// The pointer-only hook shape a generated host can actually install: its callback
// trampoline forwards exactly three pointers and discards the return value, so neither
// an int argument nor a return value can cross it.
//
//   draw hooks     a = wxDC*, b = wxRect*; the item index and flags are readable with
//                  GetPendingItem()/GetPendingFlags() while the callback runs.
//   measure hooks  a = the row index as (void*)(intptr_t), b = nullptr; the answer is
//                  published with SetMeasureItemResult()/SetMeasureItemWidthResult()
//                  before returning.
//
// The pending values are valid only for the duration of the call, and the published
// result is cleared before each call, so a callback that answers nothing falls back to
// the wxWidgets default.
typedef void (*ComboItemHookFunc)(void* data, void* a, void* b);

class kwxComboCtrl : public wxComboCtrl
{
private:
    void* m_object;
    ComboCtrlVoidFunc m_button_click_func;
    ComboCtrlAnimateShowFunc m_animate_show_func;
    ComboCtrlSetPopupControlFunc m_set_popup_control_func;
    ComboCtrlDoShowPopupFunc m_do_show_popup_func;
    // Scratch slot the SetHookResult publisher fills; see kwxAppConsole.
    mutable kwxHookResult m_hook_result;

public:
    kwxComboCtrl(void* pObject);
    kwxComboCtrl(void* pObject, wxWindow* parent, wxWindowID id, const wxString& value,
                 const wxPoint& pos, const wxSize& size, long style);

    void SetHookResult(void* result)
    {
        m_hook_result.value = static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(result));
        m_hook_result.publish = true;
    }

    void SetOnButtonClick(void* pFunction) { m_button_click_func = (ComboCtrlVoidFunc) pFunction; }
    void SetOnAnimateShow(void* pFunction)
    {
        m_animate_show_func = (ComboCtrlAnimateShowFunc) pFunction;
    }
    void SetOnDoSetPopupControl(void* pFunction)
    {
        m_set_popup_control_func = (ComboCtrlSetPopupControlFunc) pFunction;
    }
    void SetOnDoShowPopup(void* pFunction)
    {
        m_do_show_popup_func = (ComboCtrlDoShowPopupFunc) pFunction;
    }

protected:
    void OnButtonClick() override;
    bool AnimateShow(const wxRect& rect, int flags) override;
    void DoSetPopupControl(wxComboPopup* popup) override;
    void DoShowPopup(const wxRect& rect, int flags) override;
};

class kwxOwnerDrawnComboBox : public wxOwnerDrawnComboBox
{
private:
    void* m_object;
    ComboDrawItemFunc m_draw_item_func;
    ComboDrawItemFunc m_draw_background_func;
    ComboMeasureItemFunc m_measure_item_func;
    ComboMeasureItemFunc m_measure_item_width_func;
    ComboItemHookFunc m_draw_item_data_func;
    ComboItemHookFunc m_draw_background_data_func;
    ComboItemHookFunc m_measure_item_data_func;
    ComboItemHookFunc m_measure_item_width_data_func;
    void* m_draw_item_data;
    void* m_draw_background_data;
    void* m_measure_item_data;
    void* m_measure_item_width_data;
    // Written by the const overrides, read by the getters the callback calls.
    mutable int m_pending_item;
    mutable int m_pending_flags;
    mutable int m_measure_item_result;
    mutable int m_measure_item_width_result;
    // Scratch slot the SetHookResult publisher fills; see kwxAppConsole.
    mutable kwxHookResult m_hook_result;

public:
    kwxOwnerDrawnComboBox(void* pObject);
    kwxOwnerDrawnComboBox(void* pObject, wxWindow* parent, wxWindowID id, const wxString& value,
                          const wxPoint& pos, const wxSize& size, long style);

    void SetHookResult(void* result)
    {
        m_hook_result.value = static_cast<std::int64_t>(reinterpret_cast<std::intptr_t>(result));
        m_hook_result.publish = true;
    }

    void SetOnDrawItem(void* pFunction) { m_draw_item_func = (ComboDrawItemFunc) pFunction; }
    void SetOnDrawBackground(void* pFunction)
    {
        m_draw_background_func = (ComboDrawItemFunc) pFunction;
    }
    void SetOnMeasureItem(void* pFunction)
    {
        m_measure_item_func = (ComboMeasureItemFunc) pFunction;
    }
    void SetOnMeasureItemWidth(void* pFunction)
    {
        m_measure_item_width_func = (ComboMeasureItemFunc) pFunction;
    }

    // Takes precedence over the typed hook of the same name.
    void SetOnDrawItemWithData(void* pFunction, void* data)
    {
        m_draw_item_data_func = (ComboItemHookFunc) pFunction;
        m_draw_item_data = data;
    }
    void SetOnDrawBackgroundWithData(void* pFunction, void* data)
    {
        m_draw_background_data_func = (ComboItemHookFunc) pFunction;
        m_draw_background_data = data;
    }
    void SetOnMeasureItemWithData(void* pFunction, void* data)
    {
        m_measure_item_data_func = (ComboItemHookFunc) pFunction;
        m_measure_item_data = data;
    }
    void SetOnMeasureItemWidthWithData(void* pFunction, void* data)
    {
        m_measure_item_width_data_func = (ComboItemHookFunc) pFunction;
        m_measure_item_width_data = data;
    }

    void SetMeasureItemResult(int result) { m_measure_item_result = result; }
    void SetMeasureItemWidthResult(int result) { m_measure_item_width_result = result; }
    int GetPendingItem() const { return m_pending_item; }
    int GetPendingFlags() const { return m_pending_flags; }

    // The background hook replaces wxOwnerDrawnComboBox::OnDrawBackground wholesale.  A
    // callback that customises only some rows calls this for the rest: it paints the
    // standard row (selection highlight, border, control chrome) for the item and flags the
    // accessors above report, without re-entering the hook.
    void CallBaseOnDrawBackground(wxDC& dc_target, const wxRect& rect) const
    {
        wxOwnerDrawnComboBox::OnDrawBackground(dc_target, rect, m_pending_item, m_pending_flags);
    }

protected:
    void OnDrawItem(wxDC& dc, const wxRect& rect, int item, int flags) const override;
    void OnDrawBackground(wxDC& dc, const wxRect& rect, int item, int flags) const override;
    wxCoord OnMeasureItem(size_t item) const override;
    wxCoord OnMeasureItemWidth(size_t item) const override;
};

// ---------------------------------------------------------------------------
// kwxVListBoxComboPopup — wxOwnerDrawnComboBox's own popup with foreign item hooks.
//
// wxVListBoxComboPopup paints and measures its rows through four protected virtuals
// (OnDrawItem(), OnDrawBg(), OnMeasureItem(), OnMeasureItemWidth();
// wx/odcombo.h:147-157), which is what the C++ sample's DemoODComboBox overrides.
// A foreign port cannot derive from a C++ class, so this subclass forwards them to
// the same two callback shapes as kwxOwnerDrawnComboBox above.  OnDrawBg() is the
// per-item background hook; the SetOnDrawBackground* setters name it for symmetry
// with kwxOwnerDrawnComboBox (wxVListBoxComboPopup has no OnDrawBackground(int) to
// override — that name belongs to the size_t virtual it implements itself).
//
// Hand the object to wxOwnerDrawnComboBox_SetPopupControl().
// ---------------------------------------------------------------------------

class kwxVListBoxComboPopup : public wxVListBoxComboPopup
{
private:
    void* m_object;
    ComboDrawItemFunc m_draw_item_func;
    ComboDrawItemFunc m_draw_background_func;
    ComboMeasureItemFunc m_measure_item_func;
    ComboMeasureItemFunc m_measure_item_width_func;
    ComboItemHookFunc m_draw_item_data_func;
    ComboItemHookFunc m_draw_background_data_func;
    ComboItemHookFunc m_measure_item_data_func;
    ComboItemHookFunc m_measure_item_width_data_func;
    void* m_draw_item_data;
    void* m_draw_background_data;
    void* m_measure_item_data;
    void* m_measure_item_width_data;
    mutable int m_pending_item;
    mutable int m_pending_flags;
    mutable int m_measure_item_result;
    mutable int m_measure_item_width_result;

public:
    explicit kwxVListBoxComboPopup(void* pObject);

    void SetOnDrawItem(void* pFunction) { m_draw_item_func = (ComboDrawItemFunc) pFunction; }
    void SetOnDrawBackground(void* pFunction)
    {
        m_draw_background_func = (ComboDrawItemFunc) pFunction;
    }
    void SetOnMeasureItem(void* pFunction)
    {
        m_measure_item_func = (ComboMeasureItemFunc) pFunction;
    }
    void SetOnMeasureItemWidth(void* pFunction)
    {
        m_measure_item_width_func = (ComboMeasureItemFunc) pFunction;
    }

    void SetOnDrawItemWithData(void* pFunction, void* data)
    {
        m_draw_item_data_func = (ComboItemHookFunc) pFunction;
        m_draw_item_data = data;
    }
    void SetOnDrawBackgroundWithData(void* pFunction, void* data)
    {
        m_draw_background_data_func = (ComboItemHookFunc) pFunction;
        m_draw_background_data = data;
    }
    void SetOnMeasureItemWithData(void* pFunction, void* data)
    {
        m_measure_item_data_func = (ComboItemHookFunc) pFunction;
        m_measure_item_data = data;
    }
    void SetOnMeasureItemWidthWithData(void* pFunction, void* data)
    {
        m_measure_item_width_data_func = (ComboItemHookFunc) pFunction;
        m_measure_item_width_data = data;
    }

    void SetMeasureItemResult(int result) { m_measure_item_result = result; }
    void SetMeasureItemWidthResult(int result) { m_measure_item_width_result = result; }
    int GetPendingItem() const { return m_pending_item; }
    int GetPendingFlags() const { return m_pending_flags; }

protected:
    // wxVListBox calls the size_t overload; wxVListBoxComboPopup implements it and
    // forwards to the (int item, int flags) form below.  Keeping the base overload
    // visible is what lets the row index still reach a SizeT caller.
    using wxVListBoxComboPopup::OnDrawItem;
    void OnDrawItem(wxDC& dc, const wxRect& rect, int item, int flags) const override;
    void OnDrawBg(wxDC& dc, const wxRect& rect, int item, int flags) const override;
    wxCoord OnMeasureItem(size_t item) const override;
    wxCoord OnMeasureItemWidth(size_t item) const override;
};

class kwxListViewComboPopup : public wxComboPopup
{
public:
    kwxListViewComboPopup();

    void Init() override;
    bool Create(wxWindow* parent) override;
    wxWindow* GetControl() override;
    void SetStringValue(const wxString& value) override;
    wxString GetStringValue() const override;

    // Item helpers. The wrapped wxListView is reachable only through these.
    void AddString(const wxString& item);
    int GetItemCount() const;

protected:
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);

    wxListView* m_listView;
    int m_value;     // selected item
    int m_itemHere;  // hot item
};

class kwxTreeCtrlComboPopup : public wxComboPopup
{
public:
    kwxTreeCtrlComboPopup();

    void Init() override;
    bool Create(wxWindow* parent) override;
    wxWindow* GetControl() override;
    void OnPopup() override;
    wxSize GetAdjustedSize(int minWidth, int prefHeight, int maxHeight) override;
    void SetStringValue(const wxString& value) override;
    wxString GetStringValue() const override;

    wxTreeItemId FindItemByText(wxTreeItemId parent, const wxString& text);

    // Item helpers. The wrapped wxTreeCtrl is reachable only through these.
    wxTreeItemId AddRoot(const wxString& text);
    wxTreeItemId AppendItem(wxTreeItemId parent, const wxString& text);

protected:
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);

    wxTreeCtrl* m_treeCtrl;
    wxTreeItemId m_value;     // selected item
    wxTreeItemId m_itemHere;  // hot item
};
