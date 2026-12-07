#pragma once

// wxComboCtrl / wxComboPopup additions (kwxFFI issue #73).
//
// kwxgen merges repeated TClassDef/TClassDefExtend blocks by class name, so the
// blocks below extend the declarations in kwx_classes_sync.h instead of
// duplicating them.
//
// The kwx* classes are implemented in kwx_helper_combo.h; this header only
// carries their declaration model.

// ---------------------------------------------------------------------------
// wxComboPopup: the mix-in every popup control implements.
//
// Every method takes TClass(wxComboPopup) as its receiver (not TSelf) so that
// kwxgen's DetectMixinClasses() classifies the block as a mix-in and
// BuildMixinMap() attaches these methods to the concrete popup consumers.
// Create() is pure virtual, which is why the concrete helpers below exist.
// ---------------------------------------------------------------------------

TClassDef(wxComboPopup) void wxComboPopup_Init(TClass(wxComboPopup) pObject);
void wxComboPopup_DestroyPopup(TClass(wxComboPopup) pObject);
TClass(wxWindow) wxComboPopup_GetControl(TClass(wxComboPopup) pObject);
void wxComboPopup_OnPopup(TClass(wxComboPopup) pObject);
void wxComboPopup_OnDismiss(TClass(wxComboPopup) pObject);
void wxComboPopup_SetStringValue(TClass(wxComboPopup) pObject, TClass(wxString) value);
TClass(wxString) wxComboPopup_GetStringValue(TClass(wxComboPopup) pObject);
TBool wxComboPopup_FindItem(TClass(wxComboPopup) pObject, TClass(wxString) item,
                            TClass(wxString) trueItem);
void wxComboPopup_PaintComboControl(TClass(wxComboPopup) pObject, TClass(wxDC) dc,
                                    TRect(x, y, width, height));
void wxComboPopup_OnComboKeyEvent(TClass(wxComboPopup) pObject, TClass(wxKeyEvent) event);
void wxComboPopup_OnComboCharEvent(TClass(wxComboPopup) pObject, TClass(wxKeyEvent) event);
void wxComboPopup_OnComboDoubleClick(TClass(wxComboPopup) pObject);
void wxComboPopup_GetAdjustedSize(TClass(wxComboPopup) pObject, int minWidth, int prefHeight,
                                  int maxHeight, TSizeOut(width, height));
TBool wxComboPopup_LazyCreate(TClass(wxComboPopup) pObject);
void wxComboPopup_Dismiss(TClass(wxComboPopup) pObject);
TBool wxComboPopup_IsCreated(TClass(wxComboPopup) pObject);
TClass(wxComboCtrl) wxComboPopup_GetComboCtrl(TClass(wxComboPopup) pObject);

// ---------------------------------------------------------------------------
// wxGenericComboCtrl: the generic implementation exercised by the combo sample.
// On MSW wxGenericComboCtrl is an alias for the native wxComboCtrl; on the other
// ports it is the generic wxComboCtrlBase implementation. wxComboCtrl is used as
// the declaration-model parent so the bindings expose the wxComboCtrl methods.
// ---------------------------------------------------------------------------

TClassDefExtend(wxGenericComboCtrl, wxComboCtrl) TClass(wxComboCtrl)
    wxGenericComboCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) value, int x, int y,
                              int width, int height, long style);

// ---------------------------------------------------------------------------
// kwxComboCtrl: wxComboCtrl with callback overrides (see kwx_helper_combo.h).
// ---------------------------------------------------------------------------

TClassDefExtend(kwxComboCtrl, wxComboCtrl) TClass(kwxComboCtrl)
    kwxComboCtrl_CreateDefault(void* pObject);
TClass(kwxComboCtrl)
    kwxComboCtrl_CreateWith(void* pObject, TClass(wxWindow) parent, int id, TClass(wxString) value,
                            TRect(x, y, width, height), long style);
TBool kwxComboCtrl_Create(TSelf(kwxComboCtrl) pObject, TClass(wxWindow) parent, int id,
                          TClass(wxString) value, TRect(x, y, width, height), long style);
void kwxComboCtrl_SetOnButtonClick(TSelf(kwxComboCtrl) pObject, void* pFunction);
void kwxComboCtrl_SetOnAnimateShow(TSelf(kwxComboCtrl) pObject, void* pFunction);
void kwxComboCtrl_SetOnDoSetPopupControl(TSelf(kwxComboCtrl) pObject, void* pFunction);
void kwxComboCtrl_SetOnDoShowPopup(TSelf(kwxComboCtrl) pObject, void* pFunction);
// Result publisher for the value-returning overrides (AnimateShow); a runtime whose
// callback trampoline cannot return a value publishes it here instead.
void kwxComboCtrl_SetHookResult(TSelf(kwxComboCtrl) pObject, void* result);

// ---------------------------------------------------------------------------
// kwxOwnerDrawnComboBox: wxOwnerDrawnComboBox with callback overrides.
// ---------------------------------------------------------------------------

TClassDefExtend(kwxOwnerDrawnComboBox, wxOwnerDrawnComboBox) TClass(kwxOwnerDrawnComboBox)
    kwxOwnerDrawnComboBox_CreateDefault(void* pObject);
TClass(kwxOwnerDrawnComboBox)
    kwxOwnerDrawnComboBox_CreateWith(void* pObject, TClass(wxWindow) parent, int id,
                                     TClass(wxString) value, TRect(x, y, width, height),
                                     long style);
TBool kwxOwnerDrawnComboBox_Create(TSelf(kwxOwnerDrawnComboBox) pObject, TClass(wxWindow) parent,
                                   int id, TClass(wxString) value, TRect(x, y, width, height),
                                   long style);
void kwxOwnerDrawnComboBox_SetOnDrawItem(TSelf(kwxOwnerDrawnComboBox) pObject, void* pFunction);
void kwxOwnerDrawnComboBox_SetOnDrawBackground(TSelf(kwxOwnerDrawnComboBox) pObject,
                                               void* pFunction);
void kwxOwnerDrawnComboBox_SetOnMeasureItem(TSelf(kwxOwnerDrawnComboBox) pObject, void* pFunction);
void kwxOwnerDrawnComboBox_SetOnMeasureItemWidth(TSelf(kwxOwnerDrawnComboBox) pObject,
                                                 void* pFunction);
// Result publisher for the value-returning measure overrides (OnMeasureItem /
// OnMeasureItemWidth); a runtime whose callback trampoline cannot return a value
// publishes it here instead.
void kwxOwnerDrawnComboBox_SetHookResult(TSelf(kwxOwnerDrawnComboBox) pObject, void* result);
// The typed setters above carry the (dc, rect, item, flags) callback a runtime whose
// trampoline forwards a full signature can install.  A runtime that forwards pointers only
// installs the *WithData form instead: the callback receives (data, dc, rect) and reads the
// item index and flags with GetPendingItem()/GetPendingFlags() while it runs.  Both forms
// override the same wxOwnerDrawnComboBox virtual; the *WithData one takes precedence.
void kwxOwnerDrawnComboBox_SetOnDrawItemWithData(TSelf(kwxOwnerDrawnComboBox) pObject,
                                                 void* pFunction, void* data);
void kwxOwnerDrawnComboBox_SetOnDrawBackgroundWithData(TSelf(kwxOwnerDrawnComboBox) pObject,
                                                       void* pFunction, void* data);
int kwxOwnerDrawnComboBox_GetPendingItem(TSelf(kwxOwnerDrawnComboBox) pObject);
int kwxOwnerDrawnComboBox_GetPendingFlags(TSelf(kwxOwnerDrawnComboBox) pObject);
// A draw-background callback replaces wxOwnerDrawnComboBox::OnDrawBackground outright, so a
// callback that customises only some rows (for example alternating stripes) must be able to
// paint every other row with the standard implementation.  Call this from inside the
// callback: it paints the row for the item/flags GetPendingItem()/GetPendingFlags() report.
void kwxOwnerDrawnComboBox_CallBaseOnDrawBackground(TSelf(kwxOwnerDrawnComboBox) pObject,
                                                    TClass(wxDC) dc, TRect(x, y, width, height));

// ---------------------------------------------------------------------------
// Concrete wxComboPopup implementations (see kwx_helper_combo.h).
//
// Each helper owns its control: the object itself is the wxComboPopup and
// GetControl() returns the wrapped wxListView / wxTreeCtrl. The handle can
// therefore be passed straight to wxComboCtrl_SetPopupControl(), and the item
// helpers below are the only way to populate the popup.
// ---------------------------------------------------------------------------

TClassDef(kwxListViewComboPopup) TClass(kwxListViewComboPopup) kwxListViewComboPopup_Create();
void kwxListViewComboPopup_AddString(TSelf(kwxListViewComboPopup) pObject, TClass(wxString) item);
int kwxListViewComboPopup_GetItemCount(TSelf(kwxListViewComboPopup) pObject);

TClassDef(kwxTreeCtrlComboPopup) TClass(kwxTreeCtrlComboPopup) kwxTreeCtrlComboPopup_Create();
void kwxTreeCtrlComboPopup_AddRoot(TSelf(kwxTreeCtrlComboPopup) pObject, TClass(wxString) text,
                                   TClassRef(wxTreeItemId) result);
void kwxTreeCtrlComboPopup_AppendItem(TSelf(kwxTreeCtrlComboPopup) pObject,
                                      TClass(wxTreeItemId) parent, TClass(wxString) text,
                                      TClassRef(wxTreeItemId) result);

// ---------------------------------------------------------------------------
// wxVListBoxComboPopup: the popup wxOwnerDrawnComboBox builds for itself
// (wx/odcombo.h:68).  The class is concrete, so a port can create one, populate it
// and hand it to wxOwnerDrawnComboBox_SetPopupControl().  Item painting and measuring
// go through protected virtuals; kwxVListBoxComboPopup below forwards those.
// ---------------------------------------------------------------------------
TClassDefExtend(wxVListBoxComboPopup, wxVListBox) TClass(wxVListBoxComboPopup)
    wxVListBoxComboPopup_Create();
void wxVListBoxComboPopup_Delete(TSelf(wxVListBoxComboPopup) pObject);
int wxVListBoxComboPopup_Append(TSelf(wxVListBoxComboPopup) pObject, TClass(wxString) item);
void wxVListBoxComboPopup_Insert(TSelf(wxVListBoxComboPopup) pObject, TClass(wxString) item,
                                 int pos);
void wxVListBoxComboPopup_Clear(TSelf(wxVListBoxComboPopup) pObject);
void wxVListBoxComboPopup_Remove(TSelf(wxVListBoxComboPopup) pObject, unsigned int item);
unsigned int wxVListBoxComboPopup_GetCount(TSelf(wxVListBoxComboPopup) pObject);
TClass(wxString)
    wxVListBoxComboPopup_GetString(TSelf(wxVListBoxComboPopup) pObject, unsigned int item);
void wxVListBoxComboPopup_SetString(TSelf(wxVListBoxComboPopup) pObject, unsigned int item,
                                    TClass(wxString) text);
TBool wxVListBoxComboPopup_FindString(TSelf(wxVListBoxComboPopup) pObject, TClass(wxString) item,
                                      TBool case_sensitive);
void wxVListBoxComboPopup_SetSelection(TSelf(wxVListBoxComboPopup) pObject, int item);
int wxVListBoxComboPopup_GetSelection(TSelf(wxVListBoxComboPopup) pObject);
void wxVListBoxComboPopup_SetStringValue(TSelf(wxVListBoxComboPopup) pObject,
                                         TClass(wxString) value);
TClass(wxString) wxVListBoxComboPopup_GetStringValue(TSelf(wxVListBoxComboPopup) pObject);

// wxOwnerDrawnComboBox::SetPopupControl(wxVListBoxComboPopup*) hides the wxComboCtrl
// overload (wx/odcombo.h:318), so the popup handle is offered on this class.
TClassDefExtend(wxOwnerDrawnComboBox, wxComboCtrl) void wxOwnerDrawnComboBox_SetPopupControl(
    TSelf(wxOwnerDrawnComboBox) pObject, TClass(wxVListBoxComboPopup) popup);

// ---------------------------------------------------------------------------
// kwxVListBoxComboPopup: wxVListBoxComboPopup with callback item hooks
// (include/kwx_helper_combo.h).
//
// The *WithData setters take the three-pointer, void-return callback shape a generated
// host installs; the item being handled is read with GetPendingItem()/GetPendingFlags()
// and a measurement is published with SetMeasureItemResult() /
// SetMeasureItemWidthResult() before the callback returns.
// ---------------------------------------------------------------------------
TClassDefExtend(kwxVListBoxComboPopup, wxVListBoxComboPopup) TClass(kwxVListBoxComboPopup)
    kwxVListBoxComboPopup_Create(void* pObject);
void kwxVListBoxComboPopup_Delete(TSelf(kwxVListBoxComboPopup) pObject);
void kwxVListBoxComboPopup_SetOnDrawItem(TSelf(kwxVListBoxComboPopup) pObject, void* pFunction);
void kwxVListBoxComboPopup_SetOnDrawBackground(TSelf(kwxVListBoxComboPopup) pObject,
                                               void* pFunction);
void kwxVListBoxComboPopup_SetOnMeasureItem(TSelf(kwxVListBoxComboPopup) pObject, void* pFunction);
void kwxVListBoxComboPopup_SetOnMeasureItemWidth(TSelf(kwxVListBoxComboPopup) pObject,
                                                 void* pFunction);
void kwxVListBoxComboPopup_SetOnDrawItemWithData(TSelf(kwxVListBoxComboPopup) pObject,
                                                 void* pFunction, void* data);
void kwxVListBoxComboPopup_SetOnDrawBackgroundWithData(TSelf(kwxVListBoxComboPopup) pObject,
                                                       void* pFunction, void* data);
void kwxVListBoxComboPopup_SetOnMeasureItemWithData(TSelf(kwxVListBoxComboPopup) pObject,
                                                    void* pFunction, void* data);
void kwxVListBoxComboPopup_SetOnMeasureItemWidthWithData(TSelf(kwxVListBoxComboPopup) pObject,
                                                         void* pFunction, void* data);
void kwxVListBoxComboPopup_SetMeasureItemResult(TSelf(kwxVListBoxComboPopup) pObject, int height);
void kwxVListBoxComboPopup_SetMeasureItemWidthResult(TSelf(kwxVListBoxComboPopup) pObject,
                                                     int width);
int kwxVListBoxComboPopup_GetPendingItem(TSelf(kwxVListBoxComboPopup) pObject);
int kwxVListBoxComboPopup_GetPendingFlags(TSelf(kwxVListBoxComboPopup) pObject);
