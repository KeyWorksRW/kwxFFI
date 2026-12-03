#pragma once

/* Phase 6, residual wave R8c (plan section 6.1) -- scrolled/list controls, the
 * event classes, the toolbar, aui, sockets/IPC/DnD, webview/webrequest, the file
 * dialogs and the notification classes that the earlier waves left absent.
 *
 * Shapes follow docs/expressiveness.md:
 *   - a value returned by value is TClassOwned (the caller owns the copy);
 *   - a class returned by reference is a borrowed TClass, valid while the owner lives;
 *   - an in-place mutator returns void, so the fluent `X&` C++ return is not re-exported;
 *   - a wxString result is TString (dup'ed UTF-8, released with wxCFree);
 *   - a single character is int; an enumeration crosses as int and a bool as TBool;
 *   - a pointer-pair out parameter is TPointOut / TPointOutLong.
 *
 * Members inherited from the wxScrollHelper / wxScrolled<W> / wxVar*ScrollHelper mixins are
 * exported on the concrete class that the demand ledger names, because those mixins are not
 * in the model's mixin table (plan_state W3 dataview precedent). `Do*` members are internal.
 *
 * This file is included last from kwx_classes.h on purpose: member-inventory pairs one export
 * per declared C signature in declaration order, so a new overload of an existing member must
 * be declared after the export of the same name that is already there.
 */

/* ------------------------------------------------------------------------- */
/* Scroll helpers: wxVScrolledWindow                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxVScrolledWindow) int wxVScrolledWindow_CalcScrolledPosition(TSelf(wxVScrolledWindow)
                                                                            pObject,
                                                                        int coord);
int wxVScrolledWindow_CalcUnscrolledPosition(TSelf(wxVScrolledWindow) pObject, int coord);
void wxVScrolledWindow_DisableKeyboardScrolling(TSelf(wxVScrolledWindow) pObject);
/* The scrolling flag is the C++ default made explicit. */
void wxVScrolledWindow_EnablePhysicalScrolling(TSelf(wxVScrolledWindow) pObject, TBool scrolling);
/* Borrowed: the window the helper scrolls, owned by this window. */
TClass(wxWindow) wxVScrolledWindow_GetTargetWindow(TSelf(wxVScrolledWindow) pObject);
TBool wxVScrolledWindow_IsVisible(TSelf(wxVScrolledWindow) pObject, size_t unit);
void wxVScrolledWindow_RemoveScrollbar(TSelf(wxVScrolledWindow) pObject);
int wxVScrolledWindow_GetOrientationTargetSize(TSelf(wxVScrolledWindow) pObject);
int wxVScrolledWindow_GetNonOrientationTargetSize(TSelf(wxVScrolledWindow) pObject);
/* wxVERTICAL / wxHORIZONTAL. */
int wxVScrolledWindow_GetOrientation(TSelf(wxVScrolledWindow) pObject);
void wxVScrolledWindow_RefreshAll(TSelf(wxVScrolledWindow) pObject);
void wxVScrolledWindow_UpdateScrollbar(TSelf(wxVScrolledWindow) pObject);

/* ------------------------------------------------------------------------- */
/* Scroll helpers: wxHScrolledWindow                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxHScrolledWindow) int wxHScrolledWindow_CalcScrolledPosition(TSelf(wxHScrolledWindow)
                                                                            pObject,
                                                                        int coord);
int wxHScrolledWindow_CalcUnscrolledPosition(TSelf(wxHScrolledWindow) pObject, int coord);
void wxHScrolledWindow_DisableKeyboardScrolling(TSelf(wxHScrolledWindow) pObject);
void wxHScrolledWindow_EnablePhysicalScrolling(TSelf(wxHScrolledWindow) pObject, TBool scrolling);
TClass(wxWindow) wxHScrolledWindow_GetTargetWindow(TSelf(wxHScrolledWindow) pObject);
TBool wxHScrolledWindow_IsVisible(TSelf(wxHScrolledWindow) pObject, size_t unit);
void wxHScrolledWindow_RemoveScrollbar(TSelf(wxHScrolledWindow) pObject);
int wxHScrolledWindow_GetOrientationTargetSize(TSelf(wxHScrolledWindow) pObject);
int wxHScrolledWindow_GetNonOrientationTargetSize(TSelf(wxHScrolledWindow) pObject);
int wxHScrolledWindow_GetOrientation(TSelf(wxHScrolledWindow) pObject);
void wxHScrolledWindow_RefreshAll(TSelf(wxHScrolledWindow) pObject);
void wxHScrolledWindow_UpdateScrollbar(TSelf(wxHScrolledWindow) pObject);

/* ------------------------------------------------------------------------- */
/* Scroll helpers: wxHVScrolledWindow                                         */
/* ------------------------------------------------------------------------- */

TClassDef(wxHVScrolledWindow) int wxHVScrolledWindow_CalcScrolledPosition(TSelf(wxHVScrolledWindow)
                                                                              pObject,
                                                                          int coord);
int wxHVScrolledWindow_CalcUnscrolledPosition(TSelf(wxHVScrolledWindow) pObject, int coord);
void wxHVScrolledWindow_DisableKeyboardScrolling(TSelf(wxHVScrolledWindow) pObject);
/* The single-axis form inherited from wxVarScrollHelperBase. */
void wxHVScrolledWindow_EnablePhysicalScrolling(TSelf(wxHVScrolledWindow) pObject, TBool scrolling);
/* The two-axis form declared by wxVarHVScrollHelper. */
void wxHVScrolledWindow_EnablePhysicalScrollingBoth(TSelf(wxHVScrolledWindow) pObject,
                                                    TBool vscrolling, TBool hscrolling);
TClassOwned(wxSize) wxHVScrolledWindow_GetRowColumnCount(TSelf(wxHVScrolledWindow) pObject);
TClass(wxWindow) wxHVScrolledWindow_GetTargetWindow(TSelf(wxHVScrolledWindow) pObject);
/* The single-axis accessors are the size_t forms of wxVarScrollHelperBase. */
size_t wxHVScrolledWindow_GetVisibleBegin(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetVisibleEnd(TSelf(wxHVScrolledWindow) pObject);
TBool wxHVScrolledWindow_IsVisible(TSelf(wxHVScrolledWindow) pObject, size_t unit);
TBool wxHVScrolledWindow_IsVisibleCell(TSelf(wxHVScrolledWindow) pObject, size_t row,
                                       size_t column);
void wxHVScrolledWindow_RemoveScrollbar(TSelf(wxHVScrolledWindow) pObject);
TBool wxHVScrolledWindow_ScrollLayout(TSelf(wxHVScrolledWindow) pObject);
int wxHVScrolledWindow_GetOrientationTargetSize(TSelf(wxHVScrolledWindow) pObject);
int wxHVScrolledWindow_GetNonOrientationTargetSize(TSelf(wxHVScrolledWindow) pObject);
int wxHVScrolledWindow_GetOrientation(TSelf(wxHVScrolledWindow) pObject);
void wxHVScrolledWindow_RefreshAll(TSelf(wxHVScrolledWindow) pObject);
void wxHVScrolledWindow_RefreshColumns(TSelf(wxHVScrolledWindow) pObject, size_t from, size_t to);
void wxHVScrolledWindow_RefreshRows(TSelf(wxHVScrolledWindow) pObject, size_t from, size_t to);
TBool wxHVScrolledWindow_ScrollColumnPages(TSelf(wxHVScrolledWindow) pObject, int pages);
TBool wxHVScrolledWindow_ScrollRowPages(TSelf(wxHVScrolledWindow) pObject, int pages);
void wxHVScrolledWindow_UpdateScrollbar(TSelf(wxHVScrolledWindow) pObject);

/* ------------------------------------------------------------------------- */
/* wxVListBox -- its row members also cover wxHtmlListBox and                 */
/* wxSimpleHtmlListBox, whose model parent chain reaches wxVListBox.          */
/* ------------------------------------------------------------------------- */

TClassDef(wxVListBox) int wxVListBox_CalcScrolledPosition(TSelf(wxVListBox) pObject, int coord);
int wxVListBox_CalcUnscrolledPosition(TSelf(wxVListBox) pObject, int coord);
void wxVListBox_DisableKeyboardScrolling(TSelf(wxVListBox) pObject);
void wxVListBox_EnablePhysicalScrolling(TSelf(wxVListBox) pObject, TBool scrolling);
int wxVListBox_GetCurrent(TSelf(wxVListBox) pObject);
void wxVListBox_SetCurrent(TSelf(wxVListBox) pObject, int current);
TClassOwned(wxPoint) wxVListBox_GetMargins(TSelf(wxVListBox) pObject);
size_t wxVListBox_GetRowCount(TSelf(wxVListBox) pObject);
void wxVListBox_SetRowCount(TSelf(wxVListBox) pObject, size_t rowCount);
size_t wxVListBox_GetVisibleBegin(TSelf(wxVListBox) pObject);
size_t wxVListBox_GetVisibleEnd(TSelf(wxVListBox) pObject);
size_t wxVListBox_GetVisibleRowsBegin(TSelf(wxVListBox) pObject);
size_t wxVListBox_GetVisibleRowsEnd(TSelf(wxVListBox) pObject);
TBool wxVListBox_IsRowVisible(TSelf(wxVListBox) pObject, size_t row);
TBool wxVListBox_IsVisible(TSelf(wxVListBox) pObject, size_t unit);
TBool wxVListBox_ScrollToRow(TSelf(wxVListBox) pObject, size_t row);
TBool wxVListBox_ScrollRows(TSelf(wxVListBox) pObject, int rows);
TBool wxVListBox_ScrollRowPages(TSelf(wxVListBox) pObject, int pages);
void wxVListBox_RefreshRow(TSelf(wxVListBox) pObject, size_t row);
void wxVListBox_RefreshRows(TSelf(wxVListBox) pObject, size_t from, size_t to);
void wxVListBox_RefreshSelected(TSelf(wxVListBox) pObject);
void wxVListBox_RefreshAll(TSelf(wxVListBox) pObject);
TClass(wxWindow) wxVListBox_GetTargetWindow(TSelf(wxVListBox) pObject);
void wxVListBox_RemoveScrollbar(TSelf(wxVListBox) pObject);
int wxVListBox_GetOrientationTargetSize(TSelf(wxVListBox) pObject);
int wxVListBox_GetNonOrientationTargetSize(TSelf(wxVListBox) pObject);
int wxVListBox_GetOrientation(TSelf(wxVListBox) pObject);
void wxVListBox_UpdateScrollbar(TSelf(wxVListBox) pObject);

/* ------------------------------------------------------------------------- */
/* wxHtmlListBox -- only the row accessors that wxVListBox does not export.  */
/* ------------------------------------------------------------------------- */

TClassDef(wxHtmlListBox) size_t wxHtmlListBox_GetRowCount(TSelf(wxHtmlListBox) pObject);
void wxHtmlListBox_SetRowCount(TSelf(wxHtmlListBox) pObject, size_t rowCount);
size_t wxHtmlListBox_GetVisibleBegin(TSelf(wxHtmlListBox) pObject);
size_t wxHtmlListBox_GetVisibleEnd(TSelf(wxHtmlListBox) pObject);
size_t wxHtmlListBox_GetVisibleRowsBegin(TSelf(wxHtmlListBox) pObject);
size_t wxHtmlListBox_GetVisibleRowsEnd(TSelf(wxHtmlListBox) pObject);
TBool wxHtmlListBox_IsRowVisible(TSelf(wxHtmlListBox) pObject, size_t row);
TBool wxHtmlListBox_ScrollToRow(TSelf(wxHtmlListBox) pObject, size_t row);
TBool wxHtmlListBox_ScrollRows(TSelf(wxHtmlListBox) pObject, int rows);
TBool wxHtmlListBox_ScrollRowPages(TSelf(wxHtmlListBox) pObject, int pages);

/* ------------------------------------------------------------------------- */
/* wxGenericTreeCtrl                                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxGenericTreeCtrl) void wxGenericTreeCtrl_CalcScrolledPosition(TSelf(wxGenericTreeCtrl)
                                                                             pObject,
                                                                         int x, int y,
                                                                         TPointOut(xx, yy));
void wxGenericTreeCtrl_CalcUnscrolledPosition(TSelf(wxGenericTreeCtrl) pObject, int x, int y,
                                              TPointOut(xx, yy));
void wxGenericTreeCtrl_DisableAutoScrollOutside(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_DisableAutoscrollWithoutCapture(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_EnableAutoscrollWithoutCapture(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_DisableKeyboardScrolling(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_EnableSystemTheme(TSelf(wxGenericTreeCtrl) pObject, TBool enable);
int wxGenericTreeCtrl_GetScrollLines(TSelf(wxGenericTreeCtrl) pObject, int orient);
int wxGenericTreeCtrl_GetScrollPageSize(TSelf(wxGenericTreeCtrl) pObject, int orient);
void wxGenericTreeCtrl_SetScrollPageSize(TSelf(wxGenericTreeCtrl) pObject, int orient,
                                         int pageSize);
void wxGenericTreeCtrl_GetScrollPixelsPerUnit(TSelf(wxGenericTreeCtrl) pObject,
                                              TPointOut(pixelsPerUnitX, pixelsPerUnitY));
void wxGenericTreeCtrl_GetViewStart(TSelf(wxGenericTreeCtrl) pObject, TPointOut(x, y));
TClassOwned(wxPoint) wxGenericTreeCtrl_GetViewStartValue(TSelf(wxGenericTreeCtrl) pObject);
TClassOwned(wxRect) wxGenericTreeCtrl_GetTargetRect(TSelf(wxGenericTreeCtrl) pObject);
TClass(wxWindow) wxGenericTreeCtrl_GetTargetWindow(TSelf(wxGenericTreeCtrl) pObject);
double wxGenericTreeCtrl_GetScaleX(TSelf(wxGenericTreeCtrl) pObject);
double wxGenericTreeCtrl_GetScaleY(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_SetScale(TSelf(wxGenericTreeCtrl) pObject, double xs, double ys);
void wxGenericTreeCtrl_SetScrollRate(TSelf(wxGenericTreeCtrl) pObject, int xstep, int ystep);
void wxGenericTreeCtrl_SetScrollbars(TSelf(wxGenericTreeCtrl) pObject, int pixelsPerUnitX,
                                     int pixelsPerUnitY, int noUnitsX, int noUnitsY, int xPos,
                                     int yPos, TBool noRefresh);
void wxGenericTreeCtrl_EnableScrolling(TSelf(wxGenericTreeCtrl) pObject, TBool x_scrolling,
                                       TBool y_scrolling);
void wxGenericTreeCtrl_Scroll(TSelf(wxGenericTreeCtrl) pObject, int x, int y);
void wxGenericTreeCtrl_AdjustScrollbars(TSelf(wxGenericTreeCtrl) pObject);
TBool wxGenericTreeCtrl_IsScrollbarShown(TSelf(wxGenericTreeCtrl) pObject, int orient);
TBool wxGenericTreeCtrl_IsAutoScrolling(TSelf(wxGenericTreeCtrl) pObject);
void wxGenericTreeCtrl_StopAutoScrolling(TSelf(wxGenericTreeCtrl) pObject);
TBool wxGenericTreeCtrl_IsSystemThemeDisabled(TSelf(wxGenericTreeCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* wxTreeCtrlBase -- its image and theme members also cover wxGenericTreeCtrl */
/* and wxTreeListCtrl through the model parent chain where one exists.        */
/* ------------------------------------------------------------------------- */

TClassDef(wxTreeCtrlBase) void wxTreeCtrlBase_EnableSystemTheme(TSelf(wxTreeCtrlBase) pObject,
                                                                TBool enable);
int wxTreeCtrlBase_GetImageCount(TSelf(wxTreeCtrlBase) pObject);
/* Borrowed: the image list is owned by the control. */
TClass(wxImageList) wxTreeCtrlBase_GetImageList(TSelf(wxTreeCtrlBase) pObject);
TBool wxTreeCtrlBase_HasImages(TSelf(wxTreeCtrlBase) pObject);
TBool wxTreeCtrlBase_IsSystemThemeDisabled(TSelf(wxTreeCtrlBase) pObject);
void wxTreeCtrlBase_TakeOwnership(TSelf(wxTreeCtrlBase) pObject);

/* ------------------------------------------------------------------------- */
/* wxTreeListCtrl                                                             */
/* ------------------------------------------------------------------------- */

TClassDef(wxTreeListCtrl) int wxTreeListCtrl_GetImageCount(TSelf(wxTreeListCtrl) pObject);
TClass(wxImageList) wxTreeListCtrl_GetImageList(TSelf(wxTreeListCtrl) pObject);
TBool wxTreeListCtrl_HasImages(TSelf(wxTreeListCtrl) pObject);
void wxTreeListCtrl_TakeOwnership(TSelf(wxTreeListCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* wxTreeListItem                                                             */
/* ------------------------------------------------------------------------- */

TClassDef(wxTreeListItem)
    /* The item id: the same handle a wxTreeListCtrl function takes. */
    void wxTreeListItem_Unset(TSelf(wxTreeListItem) pObject);

/* ------------------------------------------------------------------------- */
/* wxHeaderColumnSimple / wxHeaderCtrlSimple                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxHeaderColumnSimple) void wxHeaderColumnSimple_ChangeFlag(TSelf(wxHeaderColumnSimple)
                                                                         pObject,
                                                                     int flag, TBool set);
void wxHeaderColumnSimple_ClearFlag(TSelf(wxHeaderColumnSimple) pObject, int flag);
TClassOwned(wxBitmap) wxHeaderColumnSimple_GetBitmap(TSelf(wxHeaderColumnSimple) pObject);
TClassOwned(wxBitmapBundle)
    wxHeaderColumnSimple_GetBitmapBundle(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_HasFlag(TSelf(wxHeaderColumnSimple) pObject, int flag);
TBool wxHeaderColumnSimple_IsShown(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsHidden(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsReorderable(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsResizeable(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsSortable(TSelf(wxHeaderColumnSimple) pObject);
void wxHeaderColumnSimple_SetFlag(TSelf(wxHeaderColumnSimple) pObject, int flag);
void wxHeaderColumnSimple_SetHidden(TSelf(wxHeaderColumnSimple) pObject, TBool hidden);
void wxHeaderColumnSimple_SetReorderable(TSelf(wxHeaderColumnSimple) pObject, TBool reorderable);
void wxHeaderColumnSimple_SetResizeable(TSelf(wxHeaderColumnSimple) pObject, TBool resizable);
void wxHeaderColumnSimple_SetSortable(TSelf(wxHeaderColumnSimple) pObject, TBool sortable);
void wxHeaderColumnSimple_ToggleFlag(TSelf(wxHeaderColumnSimple) pObject, int flag);
void wxHeaderColumnSimple_ToggleSortOrder(TSelf(wxHeaderColumnSimple) pObject);
void wxHeaderColumnSimple_UnsetAsSortKey(TSelf(wxHeaderColumnSimple) pObject);

TClassDef(wxHeaderCtrlSimple) void wxHeaderCtrlSimple_DeleteAllColumns(TSelf(wxHeaderCtrlSimple)
                                                                           pObject);

/* ------------------------------------------------------------------------- */
/* wxSimpleHtmlListBox / wxOwnerDrawnComboBox                                 */
/* ------------------------------------------------------------------------- */

TClassDef(wxSimpleHtmlListBox) TClassOwned(wxArrayString)
    wxSimpleHtmlListBox_GetStrings(TSelf(wxSimpleHtmlListBox) pObject);

TClassDef(wxOwnerDrawnComboBox) int wxOwnerDrawnComboBox_GetWidestItem(TSelf(wxOwnerDrawnComboBox)
                                                                           pObject);
int wxOwnerDrawnComboBox_GetWidestItemWidth(TSelf(wxOwnerDrawnComboBox) pObject);
TBool wxOwnerDrawnComboBox_IsSorted(TSelf(wxOwnerDrawnComboBox) pObject);

/* ------------------------------------------------------------------------- */
/* wxComboCtrl / wxGenericComboCtrl                                           */
/* ------------------------------------------------------------------------- */

TClassDef(wxComboCtrl) TClass(wxWindow) wxComboCtrl_GetButton(TSelf(wxComboCtrl) pObject);
TBool wxComboCtrl_IsCreated(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_OnPopupDestroy(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_OnPopupDismiss(TSelf(wxComboCtrl) pObject, TBool generateEvent);
void wxComboCtrl_OnButtonClick(TSelf(wxComboCtrl) pObject);

TClassDef(wxGenericComboCtrl) void wxGenericComboCtrl_SetFocusIgnoringChildren(
    TSelf(wxGenericComboCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* wxGenericDirCtrl                                                           */
/* ------------------------------------------------------------------------- */

TClassDef(wxGenericDirCtrl) TClassOwned(wxTreeItemId)
    wxGenericDirCtrl_GetRootId(TSelf(wxGenericDirCtrl) pObject);
TBool wxGenericDirCtrl_GetShowHidden(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_Init(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_SetupSections(TSelf(wxGenericDirCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* Event classes                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxAcceleratorKeyEvent) TClass(wxAcceleratorKeyEvent)
    wxAcceleratorKeyEvent_CreateDefault();

TClassDef(wxKeyEvent)
    /* The long* output form next to the existing GetPosition() value export. */
    void wxKeyEvent_GetPositionLong(TSelf(wxKeyEvent) pObject, TPointOutLong(x, y));
TBool wxKeyEvent_CmdDown(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_HasAnyModifiers(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_RawControlDown(TSelf(wxKeyEvent) pObject);
void wxKeyEvent_SetAltDown(TSelf(wxKeyEvent) pObject, TBool down);
void wxKeyEvent_SetControlDown(TSelf(wxKeyEvent) pObject, TBool down);
void wxKeyEvent_SetMetaDown(TSelf(wxKeyEvent) pObject, TBool down);
void wxKeyEvent_SetRawControlDown(TSelf(wxKeyEvent) pObject, TBool down);
void wxKeyEvent_SetShiftDown(TSelf(wxKeyEvent) pObject, TBool down);
/* The Windows-only setter for the full Unicode character. */
void wxKeyEvent_SetUnicodeChar(TSelf(wxKeyEvent) pObject, int uc);

TClassDef(wxMouseEvent)
    /* The long* output form next to the existing GetPosition() value export. */
    void wxMouseEvent_GetPositionLong(TSelf(wxMouseEvent) pObject, TPointOutLong(x, y));
TBool wxMouseEvent_CmdDown(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetClickCount(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetColumnsPerAction(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetLinesPerAction(TSelf(wxMouseEvent) pObject);
float wxMouseEvent_GetMagnification(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_HasAnyModifiers(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_HasModifiers(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_IsPageScroll(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_IsSynthesized(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Magnify(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_RawControlDown(TSelf(wxMouseEvent) pObject);
void wxMouseEvent_SetAltDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetAux1Down(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetAux2Down(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetControlDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetLeftDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetMetaDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetMiddleDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetRawControlDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetRightDown(TSelf(wxMouseEvent) pObject, TBool down);
void wxMouseEvent_SetShiftDown(TSelf(wxMouseEvent) pObject, TBool down);

TClassDef(wxSizeEvent) TClass(wxSizeEvent) wxSizeEvent_CreateDefault();
TClassOwned(wxRect) wxSizeEvent_GetRect(TSelf(wxSizeEvent) pObject);

TClassDef(wxMoveEvent) TClass(wxMoveEvent) wxMoveEvent_CreateDefault();
TClassOwned(wxRect) wxMoveEvent_GetRect(TSelf(wxMoveEvent) pObject);

TClassDef(wxDisplayChangedEvent) TClass(wxDisplayChangedEvent)
    wxDisplayChangedEvent_CreateDefault();

TClassDef(wxPowerEvent) TClass(wxPowerEvent) wxPowerEvent_CreateDefault();

TClassDef(wxNavigationKeyEvent) TClass(wxNavigationKeyEvent) wxNavigationKeyEvent_CreateDefault();
TBool wxNavigationKeyEvent_IsFromTab(TSelf(wxNavigationKeyEvent) pObject);
void wxNavigationKeyEvent_SetFlags(TSelf(wxNavigationKeyEvent) pObject, long flags);
void wxNavigationKeyEvent_SetFromTab(TSelf(wxNavigationKeyEvent) pObject, TBool bIs);

TClassDef(wxListEvent) void wxListEvent_SetCacheFrom(TSelf(wxListEvent) pObject, long cacheFrom);
void wxListEvent_SetCacheTo(TSelf(wxListEvent) pObject, long cacheTo);
void wxListEvent_SetColumn(TSelf(wxListEvent) pObject, int col);
void wxListEvent_SetEditCanceled(TSelf(wxListEvent) pObject, TBool editCancelled);
void wxListEvent_SetIndex(TSelf(wxListEvent) pObject, long index);
void wxListEvent_SetKeyCode(TSelf(wxListEvent) pObject, int code);

TClassDef(wxUpdateUIEvent) void wxUpdateUIEvent_Allow3rdState(TSelf(wxUpdateUIEvent) pObject,
                                                              TBool b);
void wxUpdateUIEvent_DisallowCheck(TSelf(wxUpdateUIEvent) pObject);
/* wxCheckBoxState. */
int wxUpdateUIEvent_Get3StateValue(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetSetShown(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetShown(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_Is3State(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_IsCheckable(TSelf(wxUpdateUIEvent) pObject);
void wxUpdateUIEvent_Show(TSelf(wxUpdateUIEvent) pObject, TBool show);
int wxUpdateUIEvent_GetMode();
long wxUpdateUIEvent_GetUpdateInterval();
void wxUpdateUIEvent_ResetUpdateTime();
void wxUpdateUIEvent_SetUpdateInterval(long updateInterval);

TClassDef(wxScrollEvent) void wxScrollEvent_SetOrientation(TSelf(wxScrollEvent) pObject,
                                                           int orient);
void wxScrollEvent_SetPosition(TSelf(wxScrollEvent) pObject, int pos);

TClassDef(wxScrollWinEvent) int wxScrollWinEvent_GetPixelOffset(TSelf(wxScrollWinEvent) pObject);
void wxScrollWinEvent_SetPixelOffset(TSelf(wxScrollWinEvent) pObject, int pixelOffset);

TClassDef(wxSpinEvent) int wxSpinEvent_GetValue(TSelf(wxSpinEvent) pObject);
void wxSpinEvent_SetValue(TSelf(wxSpinEvent) pObject, int value);

TClassDef(wxBookCtrlEvent) void wxBookCtrlEvent_SetOldSelection(TSelf(wxBookCtrlEvent) pObject,
                                                                int nOldSel);
void wxBookCtrlEvent_SetSelection(TSelf(wxBookCtrlEvent) pObject, int nSel);

TClassDef(wxAuiNotebookEvent) void wxAuiNotebookEvent_SetOldSelection(TSelf(wxAuiNotebookEvent)
                                                                          pObject,
                                                                      int nOldSel);
void wxAuiNotebookEvent_SetSelection(TSelf(wxAuiNotebookEvent) pObject, int nSel);

TClassDef(wxAuiToolBarEvent) void wxAuiToolBarEvent_SetDropDownClicked(TSelf(wxAuiToolBarEvent)
                                                                           pObject,
                                                                       TBool c);
void wxAuiToolBarEvent_SetToolId(TSelf(wxAuiToolBarEvent) pObject, int toolId);

TClassDef(wxDPIChangedEvent) int wxDPIChangedEvent_ScaleX(TSelf(wxDPIChangedEvent) pObject, int x);
int wxDPIChangedEvent_ScaleY(TSelf(wxDPIChangedEvent) pObject, int y);

TClassDef(wxTreeEvent) int wxTreeEvent_GetKeyCode(TSelf(wxTreeEvent) pObject);
TString wxTreeEvent_GetToolTip(TSelf(wxTreeEvent) pObject);
void wxTreeEvent_SetEditCanceled(TSelf(wxTreeEvent) pObject, TBool editCancelled);
void wxTreeEvent_SetLabel(TSelf(wxTreeEvent) pObject, TClass(wxString) label);
void wxTreeEvent_SetToolTip(TSelf(wxTreeEvent) pObject, TClass(wxString) toolTip);

TClassDef(wxFindDialogEvent) void wxFindDialogEvent_SetFindString(TSelf(wxFindDialogEvent) pObject,
                                                                  TClass(wxString) str);
void wxFindDialogEvent_SetFlags(TSelf(wxFindDialogEvent) pObject, int flags);
void wxFindDialogEvent_SetReplaceString(TSelf(wxFindDialogEvent) pObject, TClass(wxString) str);

TClassDef(wxMenuEvent) TClass(wxMenuItem) wxMenuEvent_GetMenuItem(TSelf(wxMenuEvent) pObject);

TClassDef(wxActivateEvent)
    /* wxActivateEvent::Reason */
    int wxActivateEvent_GetActivationReason(TSelf(wxActivateEvent) pObject);

TClassDef(wxTimerEvent)
    /* Borrowed: the timer owned by the event target. */
    TClass(wxTimer) wxTimerEvent_GetTimer(TSelf(wxTimerEvent) pObject);

TClassDef(wxJoystickEvent) int wxJoystickEvent_GetButtonOrdinal(TSelf(wxJoystickEvent) pObject);

TClassDef(wxWebRequestEvent) int wxWebRequestEvent_GetState(TSelf(wxWebRequestEvent) pObject);

/* ------------------------------------------------------------------------- */
/* wxToolBarBase                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxToolBarBase) TClass(wxToolBarToolBase)
    wxToolBarBase_FindById(TSelf(wxToolBarBase) pObject, int toolid);
TClass(wxToolBarToolBase) wxToolBarBase_GetToolByPos(TSelf(wxToolBarBase) pObject, int pos);
int wxToolBarBase_GetDirection(TSelf(wxToolBarBase) pObject);
TClassOwned(wxSize) wxToolBarBase_GetMargins(TSelf(wxToolBarBase) pObject);
int wxToolBarBase_GetMaxCols(TSelf(wxToolBarBase) pObject);
int wxToolBarBase_GetMaxRows(TSelf(wxToolBarBase) pObject);
void wxToolBarBase_SetMaxRowsCols(TSelf(wxToolBarBase) pObject, int rows, int cols);
void wxToolBarBase_ClearTools(TSelf(wxToolBarBase) pObject);
TBool wxToolBarBase_DeleteToolByPos(TSelf(wxToolBarBase) pObject, size_t pos);
TClass(wxControl) wxToolBarBase_FindControl(TSelf(wxToolBarBase) pObject, int toolid);
TClassOwned(wxSize) wxToolBarBase_GetToolBitmapSize(TSelf(wxToolBarBase) pObject);
TClass(wxObject) wxToolBarBase_GetToolClientData(TSelf(wxToolBarBase) pObject, int toolid);
TClass(wxString) wxToolBarBase_GetToolLongHelp(TSelf(wxToolBarBase) pObject, int toolid);
TClassOwned(wxSize) wxToolBarBase_GetToolMargins(TSelf(wxToolBarBase) pObject);
int wxToolBarBase_GetToolPos(TSelf(wxToolBarBase) pObject, int id);
int wxToolBarBase_GetToolSeparation(TSelf(wxToolBarBase) pObject);
TClass(wxString) wxToolBarBase_GetToolShortHelp(TSelf(wxToolBarBase) pObject, int toolid);
TClassOwned(wxSize) wxToolBarBase_GetToolSize(TSelf(wxToolBarBase) pObject);
TClass(wxToolBarToolBase) wxToolBarBase_InsertSeparator(TSelf(wxToolBarBase) pObject, size_t pos);
TClass(wxToolBarToolBase)
    wxToolBarBase_InsertStretchableSpace(TSelf(wxToolBarBase) pObject, size_t pos);
TBool wxToolBarBase_OnLeftClick(TSelf(wxToolBarBase) pObject, int toolid, TBool toggleDown);
void wxToolBarBase_OnMouseEnter(TSelf(wxToolBarBase) pObject, int toolid);
void wxToolBarBase_OnRightClick(TSelf(wxToolBarBase) pObject, int toolid, long x, long y);
void wxToolBarBase_SetToggle(TSelf(wxToolBarBase) pObject, int toolid, TBool toggle);
void wxToolBarBase_SetToolLongHelp(TSelf(wxToolBarBase) pObject, int toolid,
                                   TClass(wxString) helpString);
void wxToolBarBase_SetToolPacking(TSelf(wxToolBarBase) pObject, int packing);

TClassDef(wxToolTip) void wxToolTip_SetDarkOrLightMode();
void wxToolTip_UpdateVisibility();

/* ------------------------------------------------------------------------- */
/* wxAuiPaneInfo                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxAuiPaneInfo) TBool wxAuiPaneInfo_IsDestroyOnClose(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsHorizontal(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsValid(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsVertical(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsVerticalOrCenter(TSelf(wxAuiPaneInfo) pObject);
void wxAuiPaneInfo_Maximize(TSelf(wxAuiPaneInfo) pObject);
void wxAuiPaneInfo_Restore(TSelf(wxAuiPaneInfo) pObject);

TClassDef(wxAuiManager) TClassOwned(wxSize)
    wxAuiManager_GetMinPaneSize(TSelf(wxAuiManager) pObject);

TClassDef(wxAuiDockArt) void wxAuiDockArt_UpdateColoursFromSystem(TSelf(wxAuiDockArt) pObject);

TClassDef(wxAuiTabArt) TClassOwned(wxFont) wxAuiTabArt_GetNormalFont(TSelf(wxAuiTabArt) pObject);
TClassOwned(wxFont) wxAuiTabArt_GetSelectedFont(TSelf(wxAuiTabArt) pObject);
void wxAuiTabArt_UpdateColoursFromSystem(TSelf(wxAuiTabArt) pObject);
void wxAuiTabArt_UpdateDpi(TSelf(wxAuiTabArt) pObject);

TClassDef(wxAuiFlatTabArt)
    /* The factory wxAuiFlatTabArt_Create allocates, so the class needs a release path. */
    void wxAuiFlatTabArt_Delete(TSelf(wxAuiFlatTabArt) pObject);
TClassOwned(wxFont) wxAuiFlatTabArt_GetNormalFont(TSelf(wxAuiFlatTabArt) pObject);
TClassOwned(wxFont) wxAuiFlatTabArt_GetSelectedFont(TSelf(wxAuiFlatTabArt) pObject);
void wxAuiFlatTabArt_UpdateColoursFromSystem(TSelf(wxAuiFlatTabArt) pObject);
void wxAuiFlatTabArt_UpdateDpi(TSelf(wxAuiFlatTabArt) pObject);

TClassDef(wxAuiGenericTabArt) TClassOwned(wxFont)
    wxAuiGenericTabArt_GetNormalFont(TSelf(wxAuiGenericTabArt) pObject);
TClassOwned(wxFont) wxAuiGenericTabArt_GetSelectedFont(TSelf(wxAuiGenericTabArt) pObject);
void wxAuiGenericTabArt_UpdateColoursFromSystem(TSelf(wxAuiGenericTabArt) pObject);
void wxAuiGenericTabArt_UpdateDpi(TSelf(wxAuiGenericTabArt) pObject);

TClassDef(wxAuiSimpleTabArt) TClassOwned(wxFont)
    wxAuiSimpleTabArt_GetNormalFont(TSelf(wxAuiSimpleTabArt) pObject);
TClassOwned(wxFont) wxAuiSimpleTabArt_GetSelectedFont(TSelf(wxAuiSimpleTabArt) pObject);
void wxAuiSimpleTabArt_UpdateColoursFromSystem(TSelf(wxAuiSimpleTabArt) pObject);
void wxAuiSimpleTabArt_UpdateDpi(TSelf(wxAuiSimpleTabArt) pObject);

TClassDef(wxAuiTabCtrl) TClass(wxAuiNotebook) wxAuiTabCtrl_GetBook(TSelf(wxAuiTabCtrl) pObject);
TClassOwned(wxRect) wxAuiTabCtrl_GetHintScreenRect(TSelf(wxAuiTabCtrl) pObject);
TBool wxAuiTabCtrl_IsDragging(TSelf(wxAuiTabCtrl) pObject);
TBool wxAuiTabCtrl_IsFlagSet(TSelf(wxAuiTabCtrl) pObject, unsigned int flag);
void wxAuiTabCtrl_RemoveAll(TSelf(wxAuiTabCtrl) pObject);
void wxAuiTabCtrl_RemovePageAt(TSelf(wxAuiTabCtrl) pObject, size_t idx);
void wxAuiTabCtrl_SetRowHeight(TSelf(wxAuiTabCtrl) pObject, int rowHeight);

TClassDef(wxAuiNotebook) TClass(wxAuiManager)
    wxAuiNotebook_GetAuiManager(TSelf(wxAuiNotebook) pObject);
void wxAuiNotebook_SetFocusIgnoringChildren(TSelf(wxAuiNotebook) pObject);

TClassDef(wxAuiToolBar) TBool wxAuiToolBar_CanStretch(TSelf(wxAuiToolBar) pObject);
/* wxAuiTextDirection */
int wxAuiToolBar_GetToolTextDirection(TSelf(wxAuiToolBar) pObject);
TBool wxAuiToolBar_IsToolTextVertical(TSelf(wxAuiToolBar) pObject);

TClassDef(wxAuiToolBarItem) TBool wxAuiToolBarItem_CanBeToggled(TSelf(wxAuiToolBarItem) pObject);
/* Borrowed: the bundle is a member of the item. */
TClass(wxBitmapBundle) wxAuiToolBarItem_GetBitmapBundle(TSelf(wxAuiToolBarItem) pObject);
TClass(wxBitmapBundle) wxAuiToolBarItem_GetDisabledBitmapBundle(TSelf(wxAuiToolBarItem) pObject);
TClass(wxBitmapBundle) wxAuiToolBarItem_GetHoverBitmapBundle(TSelf(wxAuiToolBarItem) pObject);
TClass(wxObject) wxAuiToolBarItem_GetClientData(TSelf(wxAuiToolBarItem) pObject);

TClassDef(wxAuiMDIChildFrame) TClass(wxAuiMDIParentFrame)
    wxAuiMDIChildFrame_GetMDIParentFrame(TSelf(wxAuiMDIChildFrame) pObject);
TClass(wxMDIParentFrame)
    wxAuiMDIChildFrame_GetMDIParentFrameBase(TSelf(wxAuiMDIChildFrame) pObject);

TClassDef(wxAuiMDIParentFrame) TClass(wxAuiTabArt)
    wxAuiMDIParentFrame_GetArtProvider(TSelf(wxAuiMDIParentFrame) pObject);
TClass(wxAuiMDIClientWindow)
    wxAuiMDIParentFrame_GetClientWindow(TSelf(wxAuiMDIParentFrame) pObject);
TClass(wxMenu) wxAuiMDIParentFrame_GetWindowMenu(TSelf(wxAuiMDIParentFrame) pObject);
void wxAuiMDIParentFrame_ArrangeIcons(TSelf(wxAuiMDIParentFrame) pObject);
TClass(wxAuiMDIClientWindow) wxAuiMDIParentFrame_OnCreateClient(TSelf(wxAuiMDIParentFrame) pObject);

TClassDef(wxAuiXmlHandler) void wxAuiXmlHandler_AddStyle(TSelf(wxAuiXmlHandler) pObject,
                                                         TClass(wxString) name, int value);
void wxAuiXmlHandler_AddWindowStyles(TSelf(wxAuiXmlHandler) pObject);

TClassDef(wxAuiToolBarXmlHandler) void wxAuiToolBarXmlHandler_AddStyle(TSelf(wxAuiToolBarXmlHandler)
                                                                           pObject,
                                                                       TClass(wxString) name,
                                                                       int value);
void wxAuiToolBarXmlHandler_AddWindowStyles(TSelf(wxAuiToolBarXmlHandler) pObject);

/* ------------------------------------------------------------------------- */
/* wxAccessible / wxWindowAccessible                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxAccessible)
    /* The name override is a wxString member; copy it out. */
    TString wxAccessible_GetNameOverride(TSelf(wxAccessible) pObject);
void wxAccessible_SetNameOverride(TSelf(wxAccessible) pObject, TClass(wxString) name);

/* ------------------------------------------------------------------------- */
/* IPC: wxConnectionBase / wxDDEClient                                        */
/* ------------------------------------------------------------------------- */

TClassDef(wxConnectionBase)
    /* The char* form of Execute/Advise/Poke next to the wxString form. */
    TBool wxConnectionBase_ExecuteStr(TSelf(wxConnectionBase) pObject, TString s, size_t size);
TBool wxConnectionBase_Execute(TSelf(wxConnectionBase) pObject, TClass(wxString) s);
TBool wxConnectionBase_PokeStr(TSelf(wxConnectionBase) pObject, TClass(wxString) item, TString s,
                               size_t size);
TBool wxConnectionBase_Poke(TSelf(wxConnectionBase) pObject, TClass(wxString) item,
                            TClass(wxString) s);
TBool wxConnectionBase_AdviseStr(TSelf(wxConnectionBase) pObject, TClass(wxString) item, TString s,
                                 size_t size);
TBool wxConnectionBase_Advise(TSelf(wxConnectionBase) pObject, TClass(wxString) item,
                              TClass(wxString) s);
void* wxConnectionBase_GetBufferAtLeast(TSelf(wxConnectionBase) pObject, size_t bytes);
TBool wxConnectionBase_GetConnected(TSelf(wxConnectionBase) pObject);
void wxConnectionBase_SetConnected(TSelf(wxConnectionBase) pObject, TBool c);
TBool wxConnectionBase_OnExec(TSelf(wxConnectionBase) pObject, TClass(wxString) topic,
                              TClass(wxString) data);
TBool wxConnectionBase_OnStartAdvise(TSelf(wxConnectionBase) pObject, TClass(wxString) topic,
                                     TClass(wxString) item);
TBool wxConnectionBase_OnStopAdvise(TSelf(wxConnectionBase) pObject, TClass(wxString) topic,
                                    TClass(wxString) item);

TClassDef(wxDDEClient) TClass(wxDDEClient) wxDDEClient_CreateDefault();
TBool wxDDEClient_ValidHost(TSelf(wxDDEClient) pObject, TClass(wxString) host);
TClass(wxConnectionBase) wxDDEClient_OnMakeConnection(TSelf(wxDDEClient) pObject);

/* ------------------------------------------------------------------------- */
/* wxDropTarget and its two standard subclasses                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxDropTarget)
    /* wxDragResult */
    int wxDropTarget_GetDefaultAction(TSelf(wxDropTarget) pObject);
TClassOwned(wxDataFormat) wxDropTarget_GetMatchingPair(TSelf(wxDropTarget) pObject);
void wxDropTarget_OnLeave(TSelf(wxDropTarget) pObject);

/* ------------------------------------------------------------------------- */
/* Sockets                                                                    */
/* ------------------------------------------------------------------------- */

TClassDef(wxSocketBase) TClass(wxSocketBase) wxSocketBase_CreateDefault();
/* wxSocketType */
int wxSocketBase_GetType(TSelf(wxSocketBase) pObject);
void wxSocketBase_Init(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_IsNoWait(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_Ok(TSelf(wxSocketBase) pObject);
int wxSocketBase_GetBlockingFlagIfNeeded();

/* ------------------------------------------------------------------------- */
/* Addresses                                                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxIPV4address) TBool wxIPV4address_AnyAddress(TSelf(wxIPV4address) pObject);
TBool wxIPV4address_LocalHost(TSelf(wxIPV4address) pObject);
TString wxIPV4address_OrigHostname(TSelf(wxIPV4address) pObject);
TBool wxIPV4address_IsLocalHost(TSelf(wxIPV4address) pObject);
/* wxIPaddress::Family */
int wxIPV4address_Type(TSelf(wxIPV4address) pObject);

/* ------------------------------------------------------------------------- */
/* OLE data objects                                                           */
/* ------------------------------------------------------------------------- */

/* wxURLDataObject has no text accessors in this configuration. On MSW the class is
 * wx/msw/ole/dataobj2.h:219-241, which provides GetURL/SetURL only; the GetFormat/GetText/
 * SetText declarations the inventory reports come from the fallback wxTextDataObject
 * spelling in wx/dataobj.h:577-581. They are ledgered platform-absent. */

/* ------------------------------------------------------------------------- */
/* File systems                                                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxFileSystem) TBool
    wxFileSystem_FindFileInPath(TSelf(wxFileSystem) pObject, TClass(wxString) pStr,
                                TClass(wxString) path, TClass(wxString) file);
void wxFileSystem_CleanUpHandlers();
TBool wxFileSystem_HasHandlerForPath(TClass(wxString) location);

TClassDef(wxFileSystemHandler) TString
    wxFileSystemHandler_GetMimeTypeFromExt(TClass(wxString) location);
TClass(wxString) wxFileSystemHandler_FindFirst(TSelf(wxFileSystemHandler) pObject,
                                               TClass(wxString) spec, int flags);
TClass(wxString) wxFileSystemHandler_FindNext(TSelf(wxFileSystemHandler) pObject);

TClassDef(wxArchiveFSHandler) TClass(wxArchiveFSHandler) wxArchiveFSHandler_CreateDefault();

/* ------------------------------------------------------------------------- */
/* File dialogs                                                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxFileDialog) TBool wxFileDialog_HasFdFlag(TSelf(wxFileDialog) pObject, int flag);
void wxFileDialog_SetFilterIndexFromExt(TSelf(wxFileDialog) pObject, TClass(wxString) ext);
TString wxFileDialog_AppendExtension(TClass(wxString) filePath, TClass(wxString) extensionList);
TBool wxFileDialog_SupportsExtraControl(TSelf(wxFileDialog) pObject);

TClassDef(wxGenericFileDialog) TClass(wxWindow)
    wxGenericFileDialog_GetExtraControl(TSelf(wxGenericFileDialog) pObject);
TBool wxGenericFileDialog_HasFdFlag(TSelf(wxGenericFileDialog) pObject, int flag);
void wxGenericFileDialog_SetFilterIndexFromExt(TSelf(wxGenericFileDialog) pObject,
                                               TClass(wxString) ext);
TString wxGenericFileDialog_AppendExtension(TClass(wxString) filePath,
                                            TClass(wxString) extensionList);
TBool wxGenericFileDialog_AddShortcut(TSelf(wxGenericFileDialog) pObject,
                                      TClass(wxString) directory, int flags);
int wxGenericFileDialog_GetCurrentlySelectedFilterIndex(TSelf(wxGenericFileDialog) pObject);
TBool wxGenericFileDialog_SupportsExtraControl(TSelf(wxGenericFileDialog) pObject);

TClassDef(wxFileDialogCustomizeHook) void wxFileDialogCustomizeHook_TransferDataFromCustomControls(
    TSelf(wxFileDialogCustomizeHook) pObject);
void wxFileDialogCustomizeHook_UpdateCustomControls(TSelf(wxFileDialogCustomizeHook) pObject);

/* ------------------------------------------------------------------------- */
/* Notifications, taskbar, busy info                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxNotificationMessage)
    /* The MSW build uses the native notification implementation, which has no timeout
     * statics; they exist only in wxGenericNotificationMessage (see the ledger). */

    TClassDef(wxGenericNotificationMessage)
    /* GetDefaultTimeout is declared there but defined nowhere in wx 3.3 (see the ledger). */
    void wxGenericNotificationMessage_SetDefaultTimeout(int timeout);

TClassDef(wxTaskBarIcon) void wxTaskBarIcon_Destroy(TSelf(wxTaskBarIcon) pObject);

TClassDef(wxBusyInfo) void wxBusyInfo_UpdateLabel(TSelf(wxBusyInfo) pObject, TClass(wxString) str);
void wxBusyInfo_UpdateText(TSelf(wxBusyInfo) pObject, TClass(wxString) str);

TClassDef(wxBusyInfoFlags) void wxBusyInfoFlags_Label(TSelf(wxBusyInfoFlags) pObject,
                                                      TClass(wxString) label);
void wxBusyInfoFlags_Text(TSelf(wxBusyInfoFlags) pObject, TClass(wxString) text);
void wxBusyInfoFlags_Title(TSelf(wxBusyInfoFlags) pObject, TClass(wxString) title);

/* ------------------------------------------------------------------------- */
/* Dialogs and other controls                                                 */
/* ------------------------------------------------------------------------- */

TClassDef(wxTextEntryDialog) void wxTextEntryDialog_ForceUpper(TSelf(wxTextEntryDialog) pObject);
TClass(wxTextValidator) wxTextEntryDialog_GetTextValidator(TSelf(wxTextEntryDialog) pObject);
void wxTextEntryDialog_SetMaxLength(TSelf(wxTextEntryDialog) pObject, unsigned long len);

TClassDef(wxGenericCalendarCtrl) TClass(wxControl)
    wxGenericCalendarCtrl_GetMonthControl(TSelf(wxGenericCalendarCtrl) pObject);
TClass(wxControl) wxGenericCalendarCtrl_GetYearControl(TSelf(wxGenericCalendarCtrl) pObject);

TClassDef(wxGenericColourDialog) void wxGenericColourDialog_CalculateMeasurements(
    TSelf(wxGenericColourDialog) pObject);
void wxGenericColourDialog_InitializeColours(TSelf(wxGenericColourDialog) pObject);
void wxGenericColourDialog_OnBasicColourClick(TSelf(wxGenericColourDialog) pObject, int which);
void wxGenericColourDialog_OnCustomColourClick(TSelf(wxGenericColourDialog) pObject, int which);

TClassDef(wxGenericFontDialog) void wxGenericFontDialog_InitializeFont(TSelf(wxGenericFontDialog)
                                                                           pObject);

TClassDef(wxSymbolPickerDialog) TClassOwned(wxBitmap)
    wxSymbolPickerDialog_GetBitmapResource(TSelf(wxSymbolPickerDialog) pObject,
                                           TClass(wxString) name);
TClassOwned(wxIcon) wxSymbolPickerDialog_GetIconResource(TSelf(wxSymbolPickerDialog) pObject,
                                                         TClass(wxString) name);
void wxSymbolPickerDialog_UpdateSymbolDisplay(TSelf(wxSymbolPickerDialog) pObject,
                                              TBool updateSymbolList, TBool showAtSubset);
void wxSymbolPickerDialog_SetShowToolTips(TBool show);
TBool wxSymbolPickerDialog_ShowToolTips();

TClassDef(wxModalDialogHook) int wxModalDialogHook_GetOpenCount();

/* ------------------------------------------------------------------------- */
/* Encoding / number formatting                                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxEncodingConverter) TString
    wxEncodingConverter_ConvertUtf8(TSelf(wxEncodingConverter) pObject, TClass(wxString) input);

TClassDef(wxNumberFormatter) TBool
    wxNumberFormatter_FromStringLongLong(TClass(wxString) s, TInt64Out value);
TBool wxNumberFormatter_FromStringULongLong(TClass(wxString) s, TInt64Out value);

/* ------------------------------------------------------------------------- */
/* wxPopupTransientWindow                                                     */
/* The MSW* owner/dismiss members are native plumbing and are ledgered.       */
/* ------------------------------------------------------------------------- */

TClassDef(wxPopupTransientWindow) TBool
    wxPopupTransientWindow_CanDismiss(TSelf(wxPopupTransientWindow) pObject);

/* ------------------------------------------------------------------------- */
/* Web requests / sessions                                                    */
/* ------------------------------------------------------------------------- */

TClassDef(wxWebRequest) void wxWebRequest_DisablePeerVerify(TSelf(wxWebRequest) pObject,
                                                            TBool disable);
TInt64 wxWebRequest_GetBytesExpectedToSend(TSelf(wxWebRequest) pObject);
TInt64 wxWebRequest_GetBytesSent(TSelf(wxWebRequest) pObject);
int wxWebRequest_GetSecurityFlags(TSelf(wxWebRequest) pObject);
/* wxWebRequest::Storage */
int wxWebRequest_GetStorage(TSelf(wxWebRequest) pObject);
TBool wxWebRequest_IsPeerVerifyDisabled(TSelf(wxWebRequest) pObject);
void wxWebRequest_MakeInsecure(TSelf(wxWebRequest) pObject, int flags);
void wxWebRequest_SetHeader(TSelf(wxWebRequest) pObject, TClass(wxString) name,
                            TClass(wxString) value);
void wxWebRequest_SetMethod(TSelf(wxWebRequest) pObject, TClass(wxString) method);
void wxWebRequest_SetTimeouts(TSelf(wxWebRequest) pObject, long connectionTimeoutMs,
                              long dataTimeoutMs);

TClassDef(wxWebSession) void wxWebSession_AddCommonHeader(TSelf(wxWebSession) pObject,
                                                          TClass(wxString) name,
                                                          TClass(wxString) value);
void wxWebSession_Close(TSelf(wxWebSession) pObject);
TClassOwned(wxVersionInfo) wxWebSession_GetLibraryVersionInfo(TSelf(wxWebSession) pObject);
TString wxWebSession_GetTempDir(TSelf(wxWebSession) pObject);
TBool wxWebSession_IsOpened(TSelf(wxWebSession) pObject);
TBool wxWebSession_SetBaseURL(TSelf(wxWebSession) pObject, TClass(wxString) url);
void wxWebSession_SetTempDir(TSelf(wxWebSession) pObject, TClass(wxString) dir);
TBool wxWebSession_IsBackendAvailable(TClass(wxString) backend);

/* ------------------------------------------------------------------------- */
/* Web view                                                                   */
/* ------------------------------------------------------------------------- */

TClassDef(wxWebView) void wxWebView_RemoveAllUserScripts(TSelf(wxWebView) pObject);
TBool wxWebView_RemoveScriptMessageHandler(TSelf(wxWebView) pObject, TClass(wxString) name);

TClassDef(wxWebViewHandler) TString
    wxWebViewHandler_GetSecurityURL(TSelf(wxWebViewHandler) pObject);
TString wxWebViewHandler_GetVirtualHost(TSelf(wxWebViewHandler) pObject);
void wxWebViewHandler_SetSecurityURL(TSelf(wxWebViewHandler) pObject, TClass(wxString) url);
void wxWebViewHandler_SetVirtualHost(TSelf(wxWebViewHandler) pObject, TClass(wxString) host);

TClassDef(wxWebViewConfiguration) TString
    wxWebViewConfiguration_GetBackend(TSelf(wxWebViewConfiguration) pObject);
TString wxWebViewConfiguration_GetDataPath(TSelf(wxWebViewConfiguration) pObject);
void wxWebViewConfiguration_SetDataPath(TSelf(wxWebViewConfiguration) pObject,
                                        TClass(wxString) path);
TBool wxWebViewConfiguration_DisableGPUAcceleration();
