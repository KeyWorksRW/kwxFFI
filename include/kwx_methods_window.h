#pragma once

/* Phase 9A: method fill for window and control classes.
 *
 * These blocks extend the class definitions in kwx_classes.h.  kwxgen merges
 * repeated TClassDef/TClassDefExtend blocks by class name, so the declarations
 * below are appended to the existing wxWindow/wxControl/wxTextCtrl/... method
 * lists.
 *
 * Accessibility methods (SetAccessible, GetAccessible, GetOrCreateAccessible,
 * SetAccessibleName, CreateAccessible) belong to Phase 14 and are deliberately
 * absent here.
 */

/* ------------------------------------------------------------------------- */
/* wxWindow                                                                  */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxWindow, wxEvtHandler) int wxWindow_NewControlId(int count);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxWindow_CentreOnParent(TSelf(wxWindow) pObject, int dir);
TClass(wxWindow) wxWindow_FindWindowById(long winid, void* parent);
TClass(wxWindow) wxWindow_FindWindowByName(TClass(wxString) name, void* parent);
TClass(wxSizer) wxWindow_GetContainingSizer(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetMinSizeFromKnownDirection(TSelf(wxWindow) pObject, int direction,
                                                          int size, int availableOtherDir);
TBool wxWindow_IsTransparentBackgroundSupported(TSelf(wxWindow) pObject, void* reason);
// The explanation wxWidgets gives for refusing a transparent background.  This is the
// `wxString* reason` out-parameter of wxWindowBase::IsTransparentBackgroundSupported(),
// which a foreign caller cannot supply: the callee writes into a wxString it does not own,
// and a TClass(wxString) parameter is emitted as a throwaway input string in several
// backends, so that slot must stay a bare pointer.  The return is an owned TString (release
// it with wxCFree) and is empty when the background IS supported.
// wxWindowMSW::IsTransparentBackgroundSupported() is a hard `true` and never writes the
// reason, so this returns "" on MSW; on platforms that refuse, it carries their text.
// Use wxWindow_IsTransparentBackgroundSupported for the boolean answer.
TString wxWindow_GetTransparentBackgroundReason(TSelf(wxWindow) pObject);
void wxWindow_PostSizeEvent(TSelf(wxWindow) pObject);
void wxWindow_UnreserveControlId(int id, int count);
int wxWindow_GetWindowVariant(TSelf(wxWindow) pObject);
void wxWindow_SetWindowVariant(TSelf(wxWindow) pObject, int variant);
int wxWindow_GetLayoutDirection(TSelf(wxWindow) pObject);
void wxWindow_SetLayoutDirection(TSelf(wxWindow) pObject, int direction);
void wxWindow_SetPosition(TSelf(wxWindow) pObject, TPoint(x, y));
void wxWindow_GetScreenPosition(TSelf(wxWindow) pObject, TPointOut(x, y));
TClassOwned(wxRect) wxWindow_GetScreenRect(TSelf(wxWindow) pObject);
void wxWindow_GetClientAreaOrigin(TSelf(wxWindow) pObject, TPointOut(x, y));
TClassOwned(wxRect) wxWindow_GetClientRect(TSelf(wxWindow) pObject);
void wxWindow_ClientToWindowSize(TSelf(wxWindow) pObject, TSizeOut(width, height));
void wxWindow_SetSizeWH(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_WindowToClientSize(TSelf(wxWindow) pObject, TSizeOut(width, height));
int wxWindow_GetBestHeight(TSelf(wxWindow) pObject, int width);
int wxWindow_GetBestWidth(TSelf(wxWindow) pObject, int height);
void wxWindow_InvalidateBestSize(TSelf(wxWindow) pObject);
void wxWindow_CacheBestSize(TSelf(wxWindow) pObject, TSize(width, height));
TBool wxWindow_SetInitialSize(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_Centre(TSelf(wxWindow) pObject, int direction);
TClassOwned(wxSize) wxWindow_GetMinSize(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetMaxSize(TSelf(wxWindow) pObject);
void wxWindow_SetMinClientSize(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_SetMaxClientSize(TSelf(wxWindow) pObject, TSize(width, height));
TClassOwned(wxSize) wxWindow_GetMinClientSize(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetMaxClientSize(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetBestVirtualSize(TSelf(wxWindow) pObject);
double wxWindow_GetContentScaleFactor(TSelf(wxWindow) pObject);
double wxWindow_GetDPIScaleFactor(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetWindowBorderSize(TSelf(wxWindow) pObject);
void wxWindow_SendSizeEvent(TSelf(wxWindow) pObject, int flags);
void wxWindow_SendSizeEventToParent(TSelf(wxWindow) pObject, int flags);
TBool wxWindow_ShowWithEffect(TSelf(wxWindow) pObject, int effect, int timeout);
TBool wxWindow_HideWithEffect(TSelf(wxWindow) pObject, int effect, int timeout);
TBool wxWindow_IsThisEnabled(TSelf(wxWindow) pObject);
TBool wxWindow_IsShownOnScreen(TSelf(wxWindow) pObject);
void wxWindow_SetWindowStyle(TSelf(wxWindow) pObject, long style);
long wxWindow_GetWindowStyle(TSelf(wxWindow) pObject);
TBool wxWindow_IsRetained(TSelf(wxWindow) pObject);
TBool wxWindow_ToggleWindowStyle(TSelf(wxWindow) pObject, int flag);
long wxWindow_GetExtraStyle(TSelf(wxWindow) pObject);
TBool wxWindow_HasExtraStyle(TSelf(wxWindow) pObject, int exFlag);
void wxWindow_SetThemeEnabled(TSelf(wxWindow) pObject, TBool enableTheme);
TBool wxWindow_GetThemeEnabled(TSelf(wxWindow) pObject);
void wxWindow_SetFocusFromKbd(TSelf(wxWindow) pObject);
TBool wxWindow_AcceptsFocus(TSelf(wxWindow) pObject);
TBool wxWindow_AcceptsFocusRecursively(TSelf(wxWindow) pObject);
TBool wxWindow_AcceptsFocusFromKeyboard(TSelf(wxWindow) pObject);
void wxWindow_DisableFocusFromKeyboard(TSelf(wxWindow) pObject);
void wxWindow_EnableFocusFromKeyboard(TSelf(wxWindow) pObject);
TBool wxWindow_CanBeFocused(TSelf(wxWindow) pObject);
TBool wxWindow_IsFocusable(TSelf(wxWindow) pObject);
TBool wxWindow_CanAcceptFocus(TSelf(wxWindow) pObject);
TBool wxWindow_CanAcceptFocusFromKeyboard(TSelf(wxWindow) pObject);
void wxWindow_SetCanFocus(TSelf(wxWindow) pObject, TBool canFocus);
void wxWindow_EnableVisibleFocus(TSelf(wxWindow) pObject, TBool enabled);
TBool wxWindow_NavigateIn(TSelf(wxWindow) pObject, int flags);
TBool wxWindow_Navigate(TSelf(wxWindow) pObject, int flags);
void wxWindow_MoveBeforeInTabOrder(TSelf(wxWindow) pObject, TClass(wxWindow) win);
void wxWindow_MoveAfterInTabOrder(TSelf(wxWindow) pObject, TClass(wxWindow) win);
TBool wxWindow_IsDescendant(TSelf(wxWindow) pObject, TClass(wxWindow) win);
void wxWindow_SetParent(TSelf(wxWindow) pObject, TClass(wxWindow) parent);
void wxWindow_SetEventHandler(TSelf(wxWindow) pObject, TClass(wxEvtHandler) handler);
TBool wxWindow_RemoveEventHandler(TSelf(wxWindow) pObject, TClass(wxEvtHandler) handler);
TBool wxWindow_ProcessWindowEvent(TSelf(wxWindow) pObject, TClass(wxEvent) event);
TBool wxWindow_ProcessWindowEventLocally(TSelf(wxWindow) pObject, TClass(wxEvent) event);
TBool wxWindow_HandleWindowEvent(TSelf(wxWindow) pObject, TClass(wxEvent) event);
TClass(wxAcceleratorTable) wxWindow_GetAcceleratorTable(TSelf(wxWindow) pObject);
TBool wxWindow_RegisterHotKey(TSelf(wxWindow) pObject, int hotkeyId, int modifiers, int keycode);
TBool wxWindow_UnregisterHotKey(TSelf(wxWindow) pObject, int hotkeyId);
TClassOwned(wxSize) wxWindow_GetDPI(TSelf(wxWindow) pObject);
int wxWindow_FromDIP(TSelf(wxWindow) pObject, int value);
int wxWindow_ToDIP(TSelf(wxWindow) pObject, int value);
// The scalar FromDIP/ToDIP forms above cannot scale a size, so every port multiplied its own
// scalars.  The two-argument static overload is the only way to scale a size before the window
// exists (wxWidgets treats a null window as "use the primary display"), which is what a frame
// constructor needs for its initial size.  Both return a heap wxSize the caller owns.
TClassOwned(wxSize) wxWindow_FromDIPSize(TSelf(wxWindow) pObject, TSize(width, height));
TClassOwned(wxSize) wxWindow_FromDIPSizeForWindow(TSize(width, height), TClass(wxWindow) window);
// The no-window form: `wxWindow::FromDIP(size, nullptr)` scales against the primary display's
// DPI, which is what a frame constructor needs for its initial size.  rust and fortran cannot
// express a null TClass(wxWindow), so this export is their path to the same behaviour.
TClassOwned(wxSize) wxWindow_FromDIPSizeDefault(TSize(width, height));
TBool wxWindow_HasCapture(TSelf(wxWindow) pObject);
TBool wxWindow_EnableTouchEvents(TSelf(wxWindow) pObject, int eventsMask);
TBool wxWindow_IsFrozen(TSelf(wxWindow) pObject);
void wxWindow_SetDoubleBuffered(TSelf(wxWindow) pObject, TBool on);
TBool wxWindow_IsDoubleBuffered(TSelf(wxWindow) pObject);
TClassOwned(wxRect) wxWindow_GetUpdateClientRect(TSelf(wxWindow) pObject);
void wxWindow_SetOwnBackgroundColour(TSelf(wxWindow) pObject, TClass(wxColour) colour);
TBool wxWindow_UseBgCol(TSelf(wxWindow) pObject);
TBool wxWindow_UseBackgroundColour(TSelf(wxWindow) pObject);
TBool wxWindow_InheritsBackgroundColour(TSelf(wxWindow) pObject);
void wxWindow_SetOwnForegroundColour(TSelf(wxWindow) pObject, TClass(wxColour) colour);
TBool wxWindow_UseForegroundColour(TSelf(wxWindow) pObject);
TBool wxWindow_InheritsForegroundColour(TSelf(wxWindow) pObject);
TBool wxWindow_SetBackgroundStyle(TSelf(wxWindow) pObject, int style);
int wxWindow_GetBackgroundStyle(TSelf(wxWindow) pObject);
TBool wxWindow_HasTransparentBackground(TSelf(wxWindow) pObject);
void wxWindow_SetOwnFont(TSelf(wxWindow) pObject, TClass(wxFont) font);
void wxWindow_EnableInputMethod(TSelf(wxWindow) pObject, TBool enable);
TBool wxWindow_IsInputMethodEnabled(TSelf(wxWindow) pObject);
void wxWindow_UpdateInputMethodCursorRect(TSelf(wxWindow) pObject, TRect(x, y, width, height));
TClassOwned(wxRect) wxWindow_GetInputMethodCursorRect(TSelf(wxWindow) pObject);
int wxWindow_HitTest(TSelf(wxWindow) pObject, TPoint(x, y));
int wxWindow_GetBorder(TSelf(wxWindow) pObject, long flags);
TBool wxWindow_HasMultiplePages(TSelf(wxWindow) pObject);
TBool wxWindow_CanScroll(TSelf(wxWindow) pObject, int orient);
TBool wxWindow_HasScrollbar(TSelf(wxWindow) pObject, int orient);
int wxWindow_GetScrollbarSize(TSelf(wxWindow) pObject, int orient);
TBool wxWindow_ScrollLines(TSelf(wxWindow) pObject, int lines);
TBool wxWindow_ScrollPages(TSelf(wxWindow) pObject, int pages);
TBool wxWindow_LineUp(TSelf(wxWindow) pObject);
TBool wxWindow_LineDown(TSelf(wxWindow) pObject);
TBool wxWindow_PageUp(TSelf(wxWindow) pObject);
TBool wxWindow_PageDown(TSelf(wxWindow) pObject);
void wxWindow_AlwaysShowScrollbars(TSelf(wxWindow) pObject, TBool horz, TBool vert);
TBool wxWindow_IsScrollbarAlwaysShown(TSelf(wxWindow) pObject, int orient);
void wxWindow_SetHelpText(TSelf(wxWindow) pObject, TClass(wxString) text);
TClass(wxString) wxWindow_GetHelpText(TSelf(wxWindow) pObject);
void wxWindow_UnsetToolTip(TSelf(wxWindow) pObject);
TClass(wxString) wxWindow_GetToolTipText(TSelf(wxWindow) pObject);
void wxWindow_DragAcceptFiles(TSelf(wxWindow) pObject, TBool accept);
void wxWindow_SetContainingSizer(TSelf(wxWindow) pObject, TClass(wxSizer) sizer);
TBool wxWindow_SetTransparent(TSelf(wxWindow) pObject, TUInt8 alpha);
TBool wxWindow_CanSetTransparent(TSelf(wxWindow) pObject);
TClassOwned(wxPalette) wxWindow_GetPalette(TSelf(wxWindow) pObject);
void wxWindow_SetPalette(TSelf(wxWindow) pObject, TClass(wxPalette) palette);
TBool wxWindow_HasCustomPalette(TSelf(wxWindow) pObject);
void wxWindow_InheritAttributes(TSelf(wxWindow) pObject);
TBool wxWindow_ShouldInheritColours(TSelf(wxWindow) pObject);
int wxWindow_GetPopupMenuSelectionFromUser(TSelf(wxWindow) pObject, TClass(wxMenu) menu,
                                           TPoint(x, y));
int wxWindow_AdjustForLayoutDirection(TSelf(wxWindow) pObject, int x, int width, int widthTotal);
TBool wxWindow_BeginRepositioningChildren(TSelf(wxWindow) pObject);
void wxWindow_EndRepositioningChildren(TSelf(wxWindow) pObject);
TBool wxWindow_IsClientAreaChild(TSelf(wxWindow) pObject, TClass(wxWindow) child);
int wxWindow_FromPhys(TSelf(wxWindow) pObject, int value);
int wxWindow_ToPhys(TSelf(wxWindow) pObject, int value);
TClass(wxString) wxWindow_GetHelpTextAtPoint(TSelf(wxWindow) pObject, TPoint(x, y), int origin);
int wxWindow_GetHelpIdAtPoint(TSelf(wxWindow) pObject, TPoint(x, y));
TBool wxWindow_CopyToolTip(TSelf(wxWindow) pObject, TClass(wxToolTip) tip);
TBool wxWindow_CanBeOutsideClientArea(TSelf(wxWindow) pObject);
TBool wxWindow_CanApplyThemeBorder(TSelf(wxWindow) pObject);
TBool wxWindow_IsTopNavigationDomain(TSelf(wxWindow) pObject, int kind);

/* ------------------------------------------------------------------------- */
/* wxControl                                                                 */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxControl, wxWindow) int wxControl_FindAccelIndex(TClass(wxString) label);
TBool wxControl_ShouldInheritColours(TSelf(wxControl) pObject);

/* ------------------------------------------------------------------------- */
/* wxTextCtrl                                                                */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxTextCtrl, wxControl) TClassOwned(wxPoint)
    wxTextCtrl_PositionToCoords(TSelf(wxTextCtrl) pObject, long pos);
int wxTextCtrl_HitTest(TSelf(wxTextCtrl) pObject, TPoint(x, y), TLongOut pos);
int wxTextCtrl_HitTestColumnRow(TSelf(wxTextCtrl) pObject, TPoint(x, y), TLongOut column,
                                TLongOut row);
TBool wxTextCtrl_IsRTFSupported(TSelf(wxTextCtrl) pObject);
TClass(wxString) wxTextCtrl_GetRTFValue(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_SetRTFValue(TSelf(wxTextCtrl) pObject, TClass(wxString) value);
TBool wxTextCtrl_ShouldInheritColours(TSelf(wxTextCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* wxTextEntry                                                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxTextEntry) void wxTextEntry_ConvertToUpperCase(TClass(wxTextEntry) self);
void wxTextEntry_ForwardEnableTextChangedEvents(TClass(wxTextEntry) self, TBool enable);

/* ------------------------------------------------------------------------- */
/* wxItemContainer                                                           */
/* ------------------------------------------------------------------------- */

TClassDef(wxItemContainer) void wxItemContainer_AppendString(TClass(wxItemContainer) self,
                                                             TClass(wxString) item);
void wxItemContainer_SetClientObject(TClass(wxItemContainer) self, unsigned int n,
                                     TClass(wxClientData) clientData);
TClass(wxClientData) wxItemContainer_GetClientObject(TClass(wxItemContainer) self, unsigned int n);
TClass(wxClientData)
    wxItemContainer_DetachClientObject(TClass(wxItemContainer) self, unsigned int n);
int wxItemContainer_GetClientDataType(TClass(wxItemContainer) self);
TBool wxItemContainer_HasClientObjectData(TClass(wxItemContainer) self);
TBool wxItemContainer_HasClientUntypedData(TClass(wxItemContainer) self);

/* ------------------------------------------------------------------------- */
/* wxDialog                                                                  */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxDialog, wxTopLevelWindow) void wxDialog_ShowWindowModal(TSelf(wxDialog) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDialog_Show(TSelf(wxDialog) pObject, TBool show);
int wxDialog_GetModality(TSelf(wxDialog) pObject);
void wxDialog_AddMainButtonId(TSelf(wxDialog) pObject, int id);
TBool wxDialog_IsMainButtonId(TSelf(wxDialog) pObject, int id);
void wxDialog_SetLayoutAdaptationLevel(TSelf(wxDialog) pObject, int level);
int wxDialog_GetLayoutAdaptationLevel(TSelf(wxDialog) pObject);
void wxDialog_SetLayoutAdaptationMode(TSelf(wxDialog) pObject, int mode);
int wxDialog_GetLayoutAdaptationMode(TSelf(wxDialog) pObject);
void wxDialog_SetLayoutAdaptationDone(TSelf(wxDialog) pObject, TBool adaptationDone);
TBool wxDialog_GetLayoutAdaptationDone(TSelf(wxDialog) pObject);
TBool wxDialog_IsLayoutAdaptationEnabled();
void wxDialog_EnableLayoutAdaptation(TBool enable);
TBool wxDialog_CanDoLayoutAdaptation(TSelf(wxDialog) pObject);
TBool wxDialog_DoLayoutAdaptation(TSelf(wxDialog) pObject);
TClass(wxWindow) wxDialog_GetContentWindow(TSelf(wxDialog) pObject);

/* ------------------------------------------------------------------------- */
/* wxFrame                                                                   */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxFrame, wxTopLevelWindow) TClassOwned(wxPoint)
    wxFrame_GetClientAreaOriginPoint(TSelf(wxFrame) pObject);
void wxFrame_SetWindowModality(TSelf(wxFrame) pObject, int modality);
TBool wxFrame_ProcessCommandItem(TSelf(wxFrame) pObject, TClass(wxMenuItem) item);
void wxFrame_DoMenuUpdates(TSelf(wxFrame) pObject, TClass(wxMenu) menu);
TBool wxFrame_IsClientAreaChild(TSelf(wxFrame) pObject, TClass(wxWindow) child);

/* ------------------------------------------------------------------------- */
/* wxTopLevelWindow                                                          */
/* ------------------------------------------------------------------------- */

TClassDefExtend(wxTopLevelWindow, wxNonOwnedWindow) TBool
    wxTopLevelWindow_IsAlwaysMaximized(TSelf(wxTopLevelWindow) pObject);
TClass(wxIconBundle) wxTopLevelWindow_GetIcons(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_EnableFullScreenView(TSelf(wxTopLevelWindow) pObject, TBool enable,
                                            long style);
int wxTopLevelWindow_GetContentProtection(TSelf(wxTopLevelWindow) pObject);
TClassOwned(wxSize) wxTopLevelWindow_GetDefaultSize();
/* ------------------------------------------------------------------------- */
/* W1 batch 1 -- base-widget member fill (plan Phase 6, wave W1)             */
/* ------------------------------------------------------------------------- */

/* The remaining public members of the base-widget family.  Blocks are re-opened
 * with the parent the primary block names, which is what kwxgen merges by class
 * name.  Shapes follow docs/expressiveness.md: an owned return allocates
 * (TClassOwned), a string handed out is a dup'ed UTF-8 TString, a geometry value
 * is either an owned struct or a TPointOut/TSizeOut pair, and a bool/enumeration
 * crosses as int. */

/* wxWindow ------------------------------------------------------------------ */

TClassDefExtend(wxWindow, wxEvtHandler) TClass(wxWindow) wxWindow_AsWindow(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetCapture();
TClass(wxWindow) wxWindow_GetGrandParent(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetNextSibling(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetPrevSibling(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetAncestorWithCustomPalette(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetMainWindowOfCompositeControl(TSelf(wxWindow) pObject);
// The child-window search by name; the id form is wxWindow_FindWindow.  The name
// differs from the static wxWindow_FindWindowByName, which takes no receiver.
TClass(wxWindow) wxWindow_FindWindowForName(TSelf(wxWindow) pObject, TClass(wxString) name);
void* wxWindow_GetScrollHelper(TSelf(wxWindow) pObject);
TClass(wxClientData) wxWindow_GetClientObject(TSelf(wxWindow) pObject);
TClassOwned(wxCursorBundle) wxWindow_GetCursorBundle(TSelf(wxWindow) pObject);
// wxBorder for the window's current style flag (the long-argument form is
// wxWindow_GetBorder).
int wxWindow_GetBorderDefault(TSelf(wxWindow) pObject);
// The out-parameter forms of the geometry getters, next to the owned-struct
// exports (wxWindow_GetBestSize, _GetClientSize, _GetSize, _GetPosition,
// _GetScreenPosition, _GetVirtualSize).
void wxWindow_GetBestSizeWH(TSelf(wxWindow) pObject, TSizeOut(width, height));
void wxWindow_GetClientSizeWH(TSelf(wxWindow) pObject, TSizeOut(width, height));
void wxWindow_GetSizeWH(TSelf(wxWindow) pObject, TSizeOut(width, height));
void wxWindow_GetVirtualSizeWH(TSelf(wxWindow) pObject, TSizeOut(width, height));
void wxWindow_GetPositionXY(TSelf(wxWindow) pObject, TPointOut(x, y));
TClassOwned(wxPoint) wxWindow_GetScreenPositionPoint(TSelf(wxWindow) pObject);
void wxWindow_GetViewStartPixels(TSelf(wxWindow) pObject, TPointOut(x, y));
TClassOwned(wxPoint) wxWindow_GetViewStartPixelsPoint(TSelf(wxWindow) pObject);
// The four-coordinate form of IsExposed (the two-coordinate form is
// wxWindow_IsExposed).
TBool wxWindow_IsExposedArea(TSelf(wxWindow) pObject, TRect(x, y, width, height));
// The visual defaults, as three caller-owned objects (the shape
// wxWindow_GetFont / _GetBackgroundColour already use).
void wxWindow_GetDefaultAttributes(TSelf(wxWindow) pObject, TClass(wxFont) font,
                                   TClass(wxColour) foreground, TClass(wxColour) background);
TBool wxWindow_IsUnlinked(TSelf(wxWindow) pObject);
TBool wxWindow_InformFirstDirection(TSelf(wxWindow) pObject, int direction, int size,
                                    int availableOtherDir);
// The public virtual wxWidgets calls when the event loop is idle.
void wxWindow_OnInternalIdle(TSelf(wxWindow) pObject);
void wxWindow_PostSizeEventToParent(TSelf(wxWindow) pObject);

/* wxControl ----------------------------------------------------------------- */

// The static mnemonic-stripping helper; the virtual `wxString GetLabelText() const`
// is wxControl_GetLabelText.
TClassDefExtend(wxControl, wxWindow) TString wxControl_GetLabelTextOf(TClass(wxString) label);
// wxArrayLong cannot cross, so GetSubcontrols() is a count plus an index accessor.
int wxControl_GetSubcontrolsCount(TSelf(wxControl) pObject);
long wxControl_GetSubcontrolAt(TSelf(wxControl) pObject, int index);

/* wxDialog ------------------------------------------------------------------ */

TClassDefExtend(wxDialog, wxTopLevelWindow) TClass(wxWindow)
    wxDialog_GetParentForModalDialog(TSelf(wxDialog) pObject);
void wxDialog_SetFocusIgnoringChildren(TSelf(wxDialog) pObject);
// Copy-out form of `wxArrayInt& GetMainButtonIds()`; returns the number of ids written.
int wxDialog_GetMainButtonIds(TSelf(wxDialog) pObject, TIntArrayOut ids, int count);

/* wxSplitterWindow ---------------------------------------------------------- */

TClassDefExtend(wxSplitterWindow,
                wxWindow) void wxSplitterWindow_SetFocusIgnoringChildren(TSelf(wxSplitterWindow)
                                                                             pObject);

/* wxScrolledWindow ---------------------------------------------------------- */

TClassDefExtend(wxScrolledWindow, wxPanel) TClassOwned(wxRect)
    wxScrolledWindow_GetTargetRect(TSelf(wxScrolledWindow) pObject);
TBool wxScrolledWindow_IsAutoScrolling(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_StopAutoScrolling(TSelf(wxScrolledWindow) pObject);

/* wxSizer ------------------------------------------------------------------- */

TClassDefExtend(wxSizer, wxObject) TClassOwned(wxSizerItem)
    wxSizer_DetachItem(TSelf(wxSizer) pObject, size_t index);
TClass(wxClientData) wxSizer_GetClientObject(TSelf(wxSizer) pObject);
void* wxSizer_GetClientData(TSelf(wxSizer) pObject);
TClassOwned(wxSize) wxSizer_CalcMinSizeFromKnownDirection(TSelf(wxSizer) pObject, int direction,
                                                          int size, int availableOtherDir);

/* wxSizerItem --------------------------------------------------------------- */

TClassDefExtend(wxSizerItem, wxObject) void wxSizerItem_DetachWindow(TSelf(wxSizerItem) pObject);
int wxSizerItem_GetId(TSelf(wxSizerItem) pObject);
void wxSizerItem_SetId(TSelf(wxSizerItem) pObject, int id);
TClassOwned(wxSize) wxSizerItem_GetMaxSize(TSelf(wxSizerItem) pObject);
TClassOwned(wxSize) wxSizerItem_GetMaxSizeWithBorder(TSelf(wxSizerItem) pObject);
TClassOwned(wxSize) wxSizerItem_GetMinSizeWithBorder(TSelf(wxSizerItem) pObject);
TBool wxSizerItem_InformFirstDirection(TSelf(wxSizerItem) pObject, int direction, int size,
                                       int availableOtherDir);

/* wxSizerFlags -------------------------------------------------------------- */

// The British spellings are separate C++ declarations next to wxSizerFlags_Center,
// _CenterHorizontal and _CenterVertical.
TClassDef(wxSizerFlags) void wxSizerFlags_Centre(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_CentreHorizontal(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_CentreVertical(TSelf(wxSizerFlags) pObject);

/* ------------------------------------------------------------------------- */
/* W1 batch 2 -- frame / menu / statusbar / toolbar / bookctrl members        */
/* ------------------------------------------------------------------------- */

/* The remaining public members of the frame, menu, status-bar, toolbar and book-control
 * families (plan Phase 6, wave W1, batch 2).  Blocks are re-opened with the parent the
 * primary block names, which is what kwxgen merges by class name.  Shapes follow
 * docs/expressiveness.md: an owned return allocates (TClassOwned), a string handed out is a
 * dup'ed UTF-8 TString released with wxCFree, a borrowed member object is TClass, a geometry
 * value is an owned struct or an out-parameter pair, and a bool/enumeration crosses as int. */

/* wxTopLevelWindow ---------------------------------------------------------- */

TClassDefExtend(wxTopLevelWindow, wxNonOwnedWindow) TClass(wxWindow)
    wxTopLevelWindow_GetTmpDefaultItem(TSelf(wxTopLevelWindow) pObject);
// The public IsVisible() override; the wxWindow spelling of the same test is wxWindow_IsShown.
TBool wxTopLevelWindow_IsVisible(TSelf(wxTopLevelWindow) pObject);
// The rectangle used to centre a top-level child, written into a caller-owned wxRect (the
// shape wxStatusBar_GetFieldRect already uses).
void wxTopLevelWindow_GetRectForTopLevelChildren(TSelf(wxTopLevelWindow) pObject,
                                                 TClass(wxRect) rect);

/* wxFrame ------------------------------------------------------------------ */

// The public virtual that shows help text for the selected menu or toolbar item (normally in
// the status bar) or restores the text it replaced.
TClassDefExtend(wxFrame, wxTopLevelWindow) void wxFrame_DoGiveHelp(TSelf(wxFrame) pObject,
                                                                   TString text, TBool show);
// MSW-only switches for the native status-bar implementation.  The non-MSW body keeps a
// no-op setter and reports false, so a port can set and query the flag on every platform.
void wxFrame_UseNativeStatusBar(TBool useNative);
TBool wxFrame_UsesNativeStatusBar();

/* wxMenu ------------------------------------------------------------------- */

TClassDefExtend(wxMenu, wxEvtHandler) int wxMenu_FindAccel(TSelf(wxMenu) pObject, int id);
int wxMenu_GetAccelCount(TSelf(wxMenu) pObject);
TClass(wxClientData) wxMenu_GetClientObject(TSelf(wxMenu) pObject);
// The MSW native menu handle; null on the other platforms.
void* wxMenu_GetHMenu(TSelf(wxMenu) pObject);
int wxMenu_GetMaxAccelWidth(TSelf(wxMenu) pObject);
TBool wxMenu_HasAccels(TSelf(wxMenu) pObject);
TBool wxMenu_IsUnlinked(TSelf(wxMenu) pObject);
void wxMenu_ResetMaxAccelWidth(TSelf(wxMenu) pObject);
// The `checked` argument is the tri-state wxMenuBase::SendEvent() takes: 1 checked, 0
// unchecked, -1 for an item that cannot be checked.  It was a C++ default argument.
TBool wxMenu_SendEvent(TSelf(wxMenu) pObject, int itemid, int checked);
// The static factory (wxMenu::New); the constructor exports are wxMenu_Create/_CreateDefault.
TClassOwned(wxMenu) wxMenu_New(TClass(wxString) title, int style);

/* wxMenuBar ---------------------------------------------------------------- */

// The MSW native menu-bar handle; null on the other platforms.
TClassDefExtend(wxMenuBar, wxWindow) void* wxMenuBar_GetHMenu(TSelf(wxMenuBar) pObject);
// Rebuilds the accelerator table after the menus changed; a no-op on the other platforms.
void wxMenuBar_RebuildAccelTable(TSelf(wxMenuBar) pObject);

/* wxMenuItem --------------------------------------------------------------- */

TClassDefExtend(wxMenuItem, wxObject) TClassOwned(wxBitmap)
    wxMenuItem_GetBitmapChecked(TSelf(wxMenuItem) pObject, TBool checked);
TClassOwned(wxBitmapBundle) wxMenuItem_GetBitmapBundle(TSelf(wxMenuItem) pObject);
TClassOwned(wxBitmapBundle)
    wxMenuItem_GetBitmapBundleChecked(TSelf(wxMenuItem) pObject, TBool checked);
TClassOwned(wxBitmap) wxMenuItem_GetDisabledBitmap(TSelf(wxMenuItem) pObject);
TClassOwned(wxBitmapBundle) wxMenuItem_GetDisabledBitmapBundle(TSelf(wxMenuItem) pObject);
// Borrowed references to the owner-drawn attributes: never free them, and do not keep them
// past the wxMenuItem they came from.
TClass(wxFont) wxMenuItem_GetFont(TSelf(wxMenuItem) pObject);
TClass(wxColour) wxMenuItem_GetTextColour(TSelf(wxMenuItem) pObject);
TClass(wxColour) wxMenuItem_GetBackgroundColour(TSelf(wxMenuItem) pObject);
int wxMenuItem_GetMarginWidth(TSelf(wxMenuItem) pObject);
void wxMenuItem_SetMarginWidth(TSelf(wxMenuItem) pObject, int width);
int wxMenuItem_GetDefaultMarginWidth();
int wxMenuItem_MeasureAccelWidth(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsOwnerDrawn(TSelf(wxMenuItem) pObject);
void wxMenuItem_SetOwnerDrawn(TSelf(wxMenuItem) pObject, TBool ownerDrawn);
// The item name with mnemonics, i.e. the label text (wxOwnerDrawnBase::GetName).
TString wxMenuItem_GetName(TSelf(wxMenuItem) pObject);
// The static accelerator parser; the caller owns the entry it returns.
TClassOwned(wxAcceleratorEntry) wxMenuItem_GetAccelFromString(TClass(wxString) label);
void wxMenuItem_ClearExtraAccels(TSelf(wxMenuItem) pObject);

/* wxToolBar ---------------------------------------------------------------- */

// The three deprecated-but-public tool event helpers of wxToolBarBase; wxWidgets still calls
// them from its own mouse handling, so they keep their behaviour.
TClassDefExtend(wxToolBar, wxToolBarBase) TBool
    wxToolBar_OnLeftClick(TSelf(wxToolBar) pObject, int toolid, TBool toggleDown);
void wxToolBar_OnRightClick(TSelf(wxToolBar) pObject, int toolid, long x, long y);
void wxToolBar_OnMouseEnter(TSelf(wxToolBar) pObject, int toolid);

/* wxToolBarToolBase -------------------------------------------------------- */

TClassDefExtend(wxToolBarToolBase, wxObject) TBool
    wxToolBarToolBase_CanBeToggled(TSelf(wxToolBarToolBase) pObject);
void wxToolBarToolBase_Detach(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_Enable(TSelf(wxToolBarToolBase) pObject, TBool enable);
// The client data is the wxObject* the tool carries (or its control's); the wx-level
// container exports are wxToolBar_GetToolClientData / _SetToolClientData.
void* wxToolBarToolBase_GetClientData(TSelf(wxToolBarToolBase) pObject);
TClass(wxControl) wxToolBarToolBase_GetControl(TSelf(wxToolBarToolBase) pObject);
TClassOwned(wxBitmapBundle)
    wxToolBarToolBase_GetDisabledBitmapBundle(TSelf(wxToolBarToolBase) pObject);
TClass(wxMenu) wxToolBarToolBase_GetDropdownMenu(TSelf(wxToolBarToolBase) pObject);
int wxToolBarToolBase_GetId(TSelf(wxToolBarToolBase) pObject);
int wxToolBarToolBase_GetKind(TSelf(wxToolBarToolBase) pObject);
TString wxToolBarToolBase_GetLabel(TSelf(wxToolBarToolBase) pObject);
TString wxToolBarToolBase_GetLongHelp(TSelf(wxToolBarToolBase) pObject);
TClassOwned(wxBitmapBundle)
    wxToolBarToolBase_GetNormalBitmapBundle(TSelf(wxToolBarToolBase) pObject);
TString wxToolBarToolBase_GetShortHelp(TSelf(wxToolBarToolBase) pObject);
int wxToolBarToolBase_GetStyle(TSelf(wxToolBarToolBase) pObject);
TClass(wxToolBarBase) wxToolBarToolBase_GetToolBar(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsButton(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsControl(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsEnabled(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsSeparator(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsStretchable(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsStretchableSpace(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_IsToggled(TSelf(wxToolBarToolBase) pObject);
void wxToolBarToolBase_MakeStretchable(TSelf(wxToolBarToolBase) pObject);
void wxToolBarToolBase_SetLabel(TSelf(wxToolBarToolBase) pObject, TClass(wxString) label);
TBool wxToolBarToolBase_SetLongHelp(TSelf(wxToolBarToolBase) pObject, TClass(wxString) help);
TBool wxToolBarToolBase_SetShortHelp(TSelf(wxToolBarToolBase) pObject, TClass(wxString) help);
TBool wxToolBarToolBase_SetToggle(TSelf(wxToolBarToolBase) pObject, TBool toggle);
// The two Toggle() overloads of wxToolBarToolBase: the no-argument form flips the state, the
// bool form sets it and reports whether it changed.
void wxToolBarToolBase_Toggle(TSelf(wxToolBarToolBase) pObject);
TBool wxToolBarToolBase_ToggleOn(TSelf(wxToolBarToolBase) pObject, TBool toggle);

/* wxBookCtrlBase ----------------------------------------------------------- */

TClassDefExtend(wxBookCtrlBase, wxControl) TClassOwned(wxSize)
    wxBookCtrlBase_GetControllerSize(TSelf(wxBookCtrlBase) pObject);
int wxBookCtrlBase_GetControlMargin(TSelf(wxBookCtrlBase) pObject);
TClass(wxSizer) wxBookCtrlBase_GetControlSizer(TSelf(wxBookCtrlBase) pObject);
TBool wxBookCtrlBase_GetFitToCurrentPage(TSelf(wxBookCtrlBase) pObject);
unsigned int wxBookCtrlBase_GetInternalBorder(TSelf(wxBookCtrlBase) pObject);
TClassOwned(wxBitmapBundle)
    wxBookCtrlBase_GetPageBitmapBundle(TSelf(wxBookCtrlBase) pObject, size_t index);
TBool wxBookCtrlBase_IsVertical(TSelf(wxBookCtrlBase) pObject);
void wxBookCtrlBase_SetControlMargin(TSelf(wxBookCtrlBase) pObject, int margin);
void wxBookCtrlBase_SetFitToCurrentPage(TSelf(wxBookCtrlBase) pObject, TBool fit);
void wxBookCtrlBase_SetInternalBorder(TSelf(wxBookCtrlBase) pObject, unsigned int border);
// SetFocusIgnoringChildren() comes from wxNavigationEnabled<W>, a template base the model does
// not link; the four book controls that inherit it through wxCompositeBookCtrlBase get one
// export each (wxBookCtrlBase itself does not have the method).
TClassDefExtend(wxChoicebook,
                wxBookCtrlBase) void wxChoicebook_SetFocusIgnoringChildren(TSelf(wxChoicebook)
                                                                               pObject);
TClassDefExtend(wxListbook,
                wxBookCtrlBase) void wxListbook_SetFocusIgnoringChildren(TSelf(wxListbook) pObject);
TClassDefExtend(wxTreebook,
                wxBookCtrlBase) void wxTreebook_SetFocusIgnoringChildren(TSelf(wxTreebook) pObject);
TClassDefExtend(wxSimplebook,
                wxBookCtrlBase) void wxSimplebook_SetFocusIgnoringChildren(TSelf(wxSimplebook)
                                                                               pObject);
// TakeOwnership() of the wxWithImages mixin: the control deletes the image list it holds.
void wxBookCtrlBase_TakeOwnership(TSelf(wxBookCtrlBase) pObject);
/* ------------------------------------------------------------------------- */
/* W2 batch 1 — buttons, text entry / text / search / hyperlink controls      */
/* ------------------------------------------------------------------------- */
// wxAnyButtonBase is the common base of the button family (wx/anybutton.h:51).  Its own public
// API is the per-state bitmap accessors and the label-state tests; the five concrete button
// classes (wxAnyButton, wxButton, wxBitmapButton, wxToggleButton, wxBitmapToggleButton) now reach
// these exports through the parent chain.  Only members whose C parameter list is expressible are
// exported: the wxBitmapBundle setters and the wxBitmap overloads of SetBitmapSelected /
// SetBitmapHover have no C shape (docs/expressiveness.md §2) and carry `non-portable` rows.
TClassDefExtend(wxAnyButtonBase, wxControl) TClassOwned(wxBitmap)
    wxAnyButtonBase_GetBitmap(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapLabel(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapPressed(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapDisabled(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapCurrent(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapFocus(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapSelected(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxBitmap) wxAnyButtonBase_GetBitmapHover(TSelf(wxAnyButtonBase) pObject);
TClassOwned(wxSize) wxAnyButtonBase_GetBitmapMargins(TSelf(wxAnyButtonBase) pObject);
void wxAnyButtonBase_SetBitmapMargins(TSelf(wxAnyButtonBase) pObject, int x_margin, int y_margin);
void wxAnyButtonBase_SetBitmapPosition(TSelf(wxAnyButtonBase) pObject, int dir);
int wxAnyButtonBase_GetNormalState(TSelf(wxAnyButtonBase) pObject);
TBool wxAnyButtonBase_DontShowLabel(TSelf(wxAnyButtonBase) pObject);
TBool wxAnyButtonBase_ShowsLabel(TSelf(wxAnyButtonBase) pObject);
// wxTextCtrl's MSW rich-edit implementation declares extra public members (wx/msw/textctrl.h).
// Their bodies are guarded and fall back to the plain-text answer on the other ports, so the
// declarations stay unconditional (tests/checks/guard_lint.py rejects a guarded declaration).
TClassDefExtend(wxTextCtrl, wxControl) TBool wxTextCtrl_IsRich(TSelf(wxTextCtrl) pObject);
int wxTextCtrl_GetRichVersion(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_IsInkEdit(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_ShowNativeCaret(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_HideNativeCaret(TSelf(wxTextCtrl) pObject);
// wxTextProofOptions is a private-constructor value type with no wrapper (docs/expressiveness.md,
// nested types row), so it crosses as its scalar components: a bit mask of the enabled checks
// (1 = spelling, 2 = grammar) and the language tag of the proofing options.
int wxTextCtrl_GetProofCheckOptions(TSelf(wxTextCtrl) pObject);
TString wxTextCtrl_GetProofCheckLanguage(TSelf(wxTextCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* W2 batch 2 — item containers, choice/combo/list/check/radio, header/list/tree */
/* ------------------------------------------------------------------------- */

/* The remaining public members of the item-container interfaces and the controls that
 * derive from them (plan Phase 6, wave W2, batch 2).  Blocks are re-opened with the parent
 * the primary block names, which is what kwxgen merges by class name.  Shapes follow
 * docs/expressiveness.md: an owned return allocates (TClassOwned), a string handed out is a
 * dup'ed UTF-8 TString released with wxCFree, a borrowed member object is TClass, a geometry
 * value is an owned struct, and a bool/enumeration crosses as int. */

/* wxItemContainerImmutable -------------------------------------------------- */

/* wxItemContainerImmutable is the interface wxRadioBox and wxItemContainer derive from
 * (wx/ctrlsub.h:33).  It is a mixin in the model, like wxItemContainer: every export takes
 * the consumer control as an untyped receiver and casts it to the interface in the body, so
 * one set of exports serves every control that implements it.  No constructor crosses -- the
 * interface has no public construction path, only the concrete controls. */
TClassDef(wxItemContainerImmutable) unsigned int wxItemContainerImmutable_GetCount(
    TClass(wxItemContainerImmutable) self);
TBool wxItemContainerImmutable_IsEmpty(TClass(wxItemContainerImmutable) self);
TString wxItemContainerImmutable_GetString(TClass(wxItemContainerImmutable) self, unsigned int n);
TClassOwned(wxArrayString)
    wxItemContainerImmutable_GetStrings(TClass(wxItemContainerImmutable) self);
void wxItemContainerImmutable_SetString(TClass(wxItemContainerImmutable) self, unsigned int n,
                                        TClass(wxString) text);
int wxItemContainerImmutable_FindString(TClass(wxItemContainerImmutable) self,
                                        TClass(wxString) text, TBool caseSensitive);
int wxItemContainerImmutable_GetSelection(TClass(wxItemContainerImmutable) self);
void wxItemContainerImmutable_SetSelection(TClass(wxItemContainerImmutable) self, int n);
TBool wxItemContainerImmutable_SetStringSelection(TClass(wxItemContainerImmutable) self,
                                                  TClass(wxString) text);
TString wxItemContainerImmutable_GetStringSelection(TClass(wxItemContainerImmutable) self);
void wxItemContainerImmutable_Select(TClass(wxItemContainerImmutable) self, int n);

/* wxItemContainer ----------------------------------------------------------- */

/* The one immutable member the mutable item-container mixin was missing. */
TClassDef(wxItemContainer) TClassOwned(wxArrayString)
    wxItemContainer_GetStrings(TClass(wxItemContainer) self);

/* wxControlWithItems -------------------------------------------------------- */

/* The abstract base of wxChoice and wxListBox (wx/ctrlsub.h:439).  The per-item
 * client-data overloads and the item API come from the wxItemContainer mixin, the
 * single-object client-data forms from wxControl.  ShouldInheritColours is its own public
 * override (wxControlWithItemsBase, wx/ctrlsub.h:447), and it is exported because a class
 * with no method of its own would get no module in the Fortran backend. */
TClassDefExtend(wxControlWithItems, wxControl) TBool
    wxControlWithItems_ShouldInheritColours(TSelf(wxControlWithItems) pObject);

/* wxListBox ---------------------------------------------------------------- */

/* AppendAndEnsureVisible / Deselect / DeselectAll / HasMultipleSelection / SetFirstItem /
 * SetHorizontalExtent are wxListBoxBase's public members (wx/listbox.h:52-86,
 * wx/msw/listbox.h:121-128); CreateLboxItem is the owner-drawn item factory
 * (wx/msw/listbox.h:109).  The int form of SetFirstItem is wxListBox_SetFirstItem. */
TClassDefExtend(wxListBox, wxControl) void wxListBox_AppendAndEnsureVisible(TSelf(wxListBox)
                                                                                pObject,
                                                                            TClass(wxString) item);
void wxListBox_Deselect(TSelf(wxListBox) pObject, int n);
void wxListBox_DeselectAll(TSelf(wxListBox) pObject, int itemToLeaveSelected);
TBool wxListBox_HasMultipleSelection(TSelf(wxListBox) pObject);
TBool wxListBox_RefreshItem(TSelf(wxListBox) pObject, size_t n);
void wxListBox_SetFirstItemString(TSelf(wxListBox) pObject, TClass(wxString) item);
void wxListBox_SetHorizontalExtent(TSelf(wxListBox) pObject, TClass(wxString) extent);

/* wxComboBox --------------------------------------------------------------- */

/* IsTextEmpty() is the unambiguous text test wxComboBoxBase adds next to the item
 * container's IsEmpty() (wx/combobox.h:46). */
TClassDefExtend(wxComboBox, wxChoice) TBool wxComboBox_IsTextEmpty(TSelf(wxComboBox) pObject);

/* wxRadioBox --------------------------------------------------------------- */

/* wxRadioBoxBase's per-item tooltip/help accessors (wx/radiobox.h:56-78) and the
 * HasToolTips() override (wx/msw/radiobox.h).  The item API itself comes from the
 * wxItemContainerImmutable mixin; SendNotificationEvent and DoSetToolTipText are
 * implementation-only and carry ledger rows. */
TClassDefExtend(wxRadioBox, wxControl) TString
    wxRadioBox_GetItemHelpText(TSelf(wxRadioBox) pObject, unsigned int n);
// Borrowed: the tooltip object belongs to the radio box.
TClass(wxToolTip) wxRadioBox_GetItemToolTip(TSelf(wxRadioBox) pObject, unsigned int item);
TBool wxRadioBox_HasToolTips(TSelf(wxRadioBox) pObject);
void wxRadioBox_SetItemHelpText(TSelf(wxRadioBox) pObject, unsigned int n,
                                TClass(wxString) helpText);
void wxRadioBox_SetItemToolTip(TSelf(wxRadioBox) pObject, unsigned int item, TClass(wxString) text);

/* wxListCtrl --------------------------------------------------------------- */

/* EnableSystemTheme / IsSystemThemeDisabled come from wxSystemThemedControl<wxControl>, a
 * template base the model does not link (same treatment as wxBookCtrlBase's
 * SetFocusIgnoringChildren); GetColumnsOrder is the control's own override
 * (wx/msw/listctrl.h:136).  The On* exports are wxListCtrlBase's protected virtual item
 * callbacks: they are the base fallback a port's kwxListCtrl callback chains to, and on a
 * plain control they answer the wxListCtrlBase default. */
TClassDefExtend(wxListCtrl, wxControl) void wxListCtrl_EnableSystemTheme(TSelf(wxListCtrl) pObject,
                                                                         TBool enable);
TBool wxListCtrl_IsSystemThemeDisabled(TSelf(wxListCtrl) pObject);
TClassOwned(wxArrayInt) wxListCtrl_GetColumnsOrder(TSelf(wxListCtrl) pObject);
TString wxListCtrl_OnGetItemText(TSelf(wxListCtrl) pObject, long item, long column);
TClass(wxItemAttr) wxListCtrl_OnGetItemAttr(TSelf(wxListCtrl) pObject, long item);
TBool wxListCtrl_OnGetItemIsChecked(TSelf(wxListCtrl) pObject, long item);
int wxListCtrl_OnGetItemColumnImage(TSelf(wxListCtrl) pObject, long item, long column);

/* wxTreeCtrl --------------------------------------------------------------- */

/* EnableSystemTheme / IsSystemThemeDisabled are the same template-base pair as on
 * wxListCtrl; Get/SetQuickBestSize and TakeOwnership are public on wxTreeCtrlBase /
 * wxWithImages but reach wxTreeCtrl only through bases the model does not link, so each
 * gets one export here (the wxBookCtrlBase_TakeOwnership precedent). */
TClassDefExtend(wxTreeCtrl, wxControl) void wxTreeCtrl_EnableSystemTheme(TSelf(wxTreeCtrl) pObject,
                                                                         TBool enable);
TBool wxTreeCtrl_IsSystemThemeDisabled(TSelf(wxTreeCtrl) pObject);
TBool wxTreeCtrl_GetQuickBestSize(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_SetQuickBestSize(TSelf(wxTreeCtrl) pObject, TBool quick);
void wxTreeCtrl_TakeOwnership(TSelf(wxTreeCtrl) pObject);

/* ------------------------------------------------------------------------- */
/* W2 batch 3 — ranges, pickers, progress dialogs, calendar/date/time, info     */
/* bar, collapsible, activity, animation, wrap sizer, tip window                */
/* ------------------------------------------------------------------------- */

/* The remaining public members of the range controls, the picker family, the
 * calendar/date/time controls, the info bar / collapsible pane / activity
 * indicator / animation control / tip window, the two sizers that only carry object
 * plumbing, the two progress dialogs and the wxFontInfo value class (plan Phase 6,
 * wave W2, batch 3).  Blocks are re-opened with the parent the primary block names,
 * which is what kwxgen merges by class name.  Shapes follow docs/expressiveness.md:
 * a wxSize / wxColour / wxFont / wxBitmap / wxAnimation return is an owned copy
 * (TClassOwned), a borrowed member object is TClass, a string handed out is a dup'ed
 * UTF-8 TString released with wxCFree, a bool or enumeration crosses as int, a
 * wxRange return is a component pair of out parameters, and an in-place fluent
 * mutator returns void. */

/* wxFontInfo --------------------------------------------------------------- */

/* wxFontInfo is a value class (wx/font.h:125) whose named setters return
 * wxFontInfo& purely for chaining, so each crosses as a void in-place mutator
 * (docs/expressiveness.md §5); the defaulted bool becomes an explicit parameter
 * (§6).  Encoding, Family and Style are the wx member spellings the font sample
 * uses and repeat SetEncoding / SetFamily / SetStyle one-for-one, because a
 * sample call resolves by member name. */
TClassDef(wxFontInfo) void wxFontInfo_AllFlags(TSelf(wxFontInfo) pObject, int flags);
void wxFontInfo_AntiAliased(TSelf(wxFontInfo) pObject, TBool antiAliased);
void wxFontInfo_Bold(TSelf(wxFontInfo) pObject, TBool bold);
void wxFontInfo_Encoding(TSelf(wxFontInfo) pObject, int encoding);
void wxFontInfo_FaceName(TSelf(wxFontInfo) pObject, TClass(wxString) faceName);
void wxFontInfo_Family(TSelf(wxFontInfo) pObject, int family);
void wxFontInfo_Italic(TSelf(wxFontInfo) pObject, TBool italic);
void wxFontInfo_Light(TSelf(wxFontInfo) pObject, TBool light);
void wxFontInfo_Slant(TSelf(wxFontInfo) pObject, TBool slant);
void wxFontInfo_Style(TSelf(wxFontInfo) pObject, int style);
void wxFontInfo_Strikethrough(TSelf(wxFontInfo) pObject, TBool strikethrough);
void wxFontInfo_Underlined(TSelf(wxFontInfo) pObject, TBool underlined);
void wxFontInfo_Weight(TSelf(wxFontInfo) pObject, int weight);
// wxSize has its own wrapper, so the pixel size crosses as an owned geometry value
// rather than a component pair; GetPointSize is the scalar point-size form.
TClassOwned(wxSize) wxFontInfo_GetPixelSize(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetPointSize(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetWeight(TSelf(wxFontInfo) pObject);
// Static helper: the nearest wxFONTWEIGHT_* constant for an arbitrary numeric
// weight (wx/font.h:263).
int wxFontInfo_GetWeightClosestToNumericValue(int numWeight);
TBool wxFontInfo_HasFaceName(TSelf(wxFontInfo) pObject);
TBool wxFontInfo_IsAntiAliased(TSelf(wxFontInfo) pObject);
TBool wxFontInfo_IsUsingSizeInPixels(TSelf(wxFontInfo) pObject);

/* wxSlider ---------------------------------------------------------------- */

/* SetMin / SetMax are wxSliderBase's inline one-ended range setters
 * (wx/slider.h:58); the two-ended form is the existing wxSlider_SetRange. */
TClassDefExtend(wxSlider, wxControl) void wxSlider_SetMin(TSelf(wxSlider) pObject, int minValue);
void wxSlider_SetMax(TSelf(wxSlider) pObject, int maxValue);

/* wxSpinButton ------------------------------------------------------------ */

/* GetRange returns the wxRange value class (wx/range.h:12), which crosses as the
 * (min, max) component pair; IsVertical / GetIncrement / SetMin / SetMax are the
 * public wxSpinButtonBase members (wx/spinbutt.h:34-66).  The wxRange overload of
 * SetRange has no C shape and carries a ledger row. */
TClassDefExtend(wxSpinButton, wxControl) void wxSpinButton_GetRange(TSelf(wxSpinButton) pObject,
                                                                    TIntOut minVal, TIntOut maxVal);
TBool wxSpinButton_IsVertical(TSelf(wxSpinButton) pObject);
int wxSpinButton_GetIncrement(TSelf(wxSpinButton) pObject);
void wxSpinButton_SetMin(TSelf(wxSpinButton) pObject, int minVal);
void wxSpinButton_SetMax(TSelf(wxSpinButton) pObject, int maxVal);

/* wxSpinCtrl -------------------------------------------------------------- */

/* On MSW wxSpinCtrl derives from wxSpinButton (wx/msw/spinctrl.h:22), so the
 * spin-button range/orientation/increment members are inherited here; the model
 * links wxSpinCtrl to wxControl only, because on GTK and the generic build the
 * control derives from wxSpinCtrlBase instead, so each inherited member gets one
 * export on wxSpinCtrl (the template-base treatment).  SetSelection and
 * GetTextValue are wxSpinCtrl's own public members (wx/msw/spinctrl.h:47-57). */
TClassDefExtend(wxSpinCtrl, wxControl) void wxSpinCtrl_GetRange(TSelf(wxSpinCtrl) pObject,
                                                                TIntOut minVal, TIntOut maxVal);
TBool wxSpinCtrl_IsVertical(TSelf(wxSpinCtrl) pObject);
int wxSpinCtrl_GetIncrement(TSelf(wxSpinCtrl) pObject);
void wxSpinCtrl_SetMin(TSelf(wxSpinCtrl) pObject, int minVal);
void wxSpinCtrl_SetMax(TSelf(wxSpinCtrl) pObject, int maxVal);
void wxSpinCtrl_SetSelection(TSelf(wxSpinCtrl) pObject, long from, long to);
TString wxSpinCtrl_GetTextValue(TSelf(wxSpinCtrl) pObject);

/* wxSpinCtrlDouble -------------------------------------------------------- */

/* GetBase / GetTextValue / GetSnapToTicks / SetSnapToTicks / SetSelection are
 * wxSpinCtrlBase's public virtuals (wx/spinctrl.h:29-49); GetSpinButton returns the
 * control's borrowed spin button (wx/generic/spinctlg.h) and
 * SetFocusIgnoringChildren comes from the wxNavigationEnabled template base (the
 * wxBookCtrlBase precedent). */
TClassDefExtend(wxSpinCtrlDouble, wxControl) TClass(wxSpinButton)
    wxSpinCtrlDouble_GetSpinButton(TSelf(wxSpinCtrlDouble) pObject);
void wxSpinCtrlDouble_SetFocusIgnoringChildren(TSelf(wxSpinCtrlDouble) pObject);
void wxSpinCtrlDouble_SetSelection(TSelf(wxSpinCtrlDouble) pObject, long from, long to);
int wxSpinCtrlDouble_GetBase(TSelf(wxSpinCtrlDouble) pObject);
TBool wxSpinCtrlDouble_GetSnapToTicks(TSelf(wxSpinCtrlDouble) pObject);
TString wxSpinCtrlDouble_GetTextValue(TSelf(wxSpinCtrlDouble) pObject);
void wxSpinCtrlDouble_SetSnapToTicks(TSelf(wxSpinCtrlDouble) pObject, TBool snapToTicks);

/* The picker family ------------------------------------------------------- */

/* SetFocusIgnoringChildren is the wxNavigationEnabled template-base member the
 * pickers reach through wxPickerBase; it is exported per class like the book
 * controls' pair.  GetEventType / GetTextCtrlValue / IsCwdToUpdate are the
 * wxFileDirPickerCtrlBase "internal functions" (wx/filepicker.h:166-176) that the
 * base implementation calls through its abstract pointer, String2Font is
 * wxFontPickerCtrl's public converter (wx/fontpicker.h:161) and GetSelectedColour /
 * GetMinPointSize / SetMinPointSize are its public API (wx/fontpicker.h:137-151). */
TClassDefExtend(wxColourPickerCtrl, wxPickerBase) void wxColourPickerCtrl_SetFocusIgnoringChildren(
    TSelf(wxColourPickerCtrl) pObject);
/* The allocating factory.  wxColourPickerCtrl exposes only the member
 * wxColourPickerCtrl_Create, which needs an instance to exist first (and needs a
 * validator and name to pass to it), so no binding could construct the picker at all.
 * This allocates one; the validator and name stay on their wxDefaultValidator /
 * wxColourPickerCtrlNameStr defaults, the same way wxTextCtrl_Create drops them. */
TClassDefExtend(wxColourPickerCtrl, wxPickerBase) TClass(wxColourPickerCtrl)
    wxColourPickerCtrl_New(TClass(wxWindow) parent, int id, TClass(wxColour) col, TPoint(x, y),
                           TSize(width, height), long style);
TClassDefExtend(wxFilePickerCtrl,
                wxPickerBase) void wxFilePickerCtrl_SetFocusIgnoringChildren(TSelf(wxFilePickerCtrl)
                                                                                 pObject);
int wxFilePickerCtrl_GetEventType(TSelf(wxFilePickerCtrl) pObject);
TString wxFilePickerCtrl_GetTextCtrlValue(TSelf(wxFilePickerCtrl) pObject);
TBool wxFilePickerCtrl_IsCwdToUpdate(TSelf(wxFilePickerCtrl) pObject);
TClassDefExtend(wxDirPickerCtrl,
                wxPickerBase) void wxDirPickerCtrl_SetFocusIgnoringChildren(TSelf(wxDirPickerCtrl)
                                                                                pObject);
int wxDirPickerCtrl_GetEventType(TSelf(wxDirPickerCtrl) pObject);
TString wxDirPickerCtrl_GetTextCtrlValue(TSelf(wxDirPickerCtrl) pObject);
TBool wxDirPickerCtrl_IsCwdToUpdate(TSelf(wxDirPickerCtrl) pObject);
TClassDefExtend(wxFontPickerCtrl,
                wxPickerBase) void wxFontPickerCtrl_SetFocusIgnoringChildren(TSelf(wxFontPickerCtrl)
                                                                                 pObject);
// A wxColour / wxFont value has its own wrapper, so both cross as owned copies.
TClassOwned(wxColour) wxFontPickerCtrl_GetSelectedColour(TSelf(wxFontPickerCtrl) pObject);
unsigned int wxFontPickerCtrl_GetMinPointSize(TSelf(wxFontPickerCtrl) pObject);
void wxFontPickerCtrl_SetMinPointSize(TSelf(wxFontPickerCtrl) pObject, unsigned int min);
TClassOwned(wxFont)
    wxFontPickerCtrl_String2Font(TSelf(wxFontPickerCtrl) pObject, TClass(wxString) font);

/* wxAnimationCtrl --------------------------------------------------------- */

/* wxGenericAnimationCtrl is the MSW implementation of wxAnimationCtrl
 * (wx/animate.h:242) and the model does not link it, so its public API is
 * exported per class: IsUsingWindowBackgroundColour /
 * SetUseWindowBackgroundColour, the looped overload of Play, and GetBackingStore
 * (wx/generic/animate.h:60-76).  The no-argument Play() is the existing
 * wxAnimationCtrl_Play, so the fully-parameterised form takes the §4.3 `Ex`
 * suffix. */
TClassDefExtend(wxAnimationCtrl, wxControl) TBool
    wxAnimationCtrl_IsUsingWindowBackgroundColour(TSelf(wxAnimationCtrl) pObject);
void wxAnimationCtrl_SetUseWindowBackgroundColour(TSelf(wxAnimationCtrl) pObject,
                                                  TBool useWinBackground);
TBool wxAnimationCtrl_PlayEx(TSelf(wxAnimationCtrl) pObject, TBool looped);
// The backing store belongs to the control; the caller gets an owned copy.
TClassOwned(wxBitmap) wxAnimationCtrl_GetBackingStore(TSelf(wxAnimationCtrl) pObject);

/* The generated block for wxGenericAnimationCtrl declares only the instance exports
 * Init/Create, so nothing in it can produce a wxGenericAnimationCtrl*: both real
 * constructors have an inline body in wx/generic/animate.h, and the generator's header
 * index then reports the class as abstract (the inherited pure DoCreateAnimationImpl is
 * overridden here) and drops the pair as `skipped abstract-class`.  This hand-written
 * block supplies the missing allocating factory -- the C equivalent of
 * `new wxGenericAnimationCtrl(parent, id, anim, pos, size, style, name)` at
 * wxSamples/src/animate/anitest.cpp:298 -- while the generated exports keep their shapes. */
TClassDefExtend(wxGenericAnimationCtrl, wxAnimationCtrlBase) TClass(wxGenericAnimationCtrl)
    wxGenericAnimationCtrl_CreateWithAnimation(TClass(wxWindow) parent, int id,
                                               TClass(wxAnimation) anim, TPoint(x, y),
                                               TSize(width, height), long style,
                                               TClass(wxString) name);

/* wxTipWindow ------------------------------------------------------------- */

/* New() is the modern factory (wx/tipwin.h:61) replacing the deprecated
 * two-pointer constructor: it returns a wxTipWindow::Ref, a move-only weak
 * reference with no C shape, so the wrapper returns the borrowed wxTipWindow it
 * refers to and the window still closes (and destroys) itself.  rectBound is the
 * optional screen rectangle that dismisses the window, and is nullable
 * (docs/expressiveness.md §2).  CanDismiss is wxPopupTransientWindowBase's public
 * virtual (wx/popupwin.h:66). */
TClassDefExtend(wxTipWindow, wxPopupTransientWindow) TClass(wxTipWindow)
    wxTipWindow_New(TClass(wxWindow) parent, TClass(wxString) text, int maxLength,
                    TClass(wxRect) rectBound);
TBool wxTipWindow_CanDismiss(TSelf(wxTipWindow) pObject);

/* Progress dialogs -------------------------------------------------------- */

/* wxGenericProgressDialog's public accessors and controls (wx/generic/progdlgg.h:44-64)
 * are also the hook surface the audit reports for the class: a port reads the
 * state and cancels through them instead of overriding an application virtual.
 * wxProgressDialog overrides the same set on MSW (wx/msw/progdlg.h:20-34) and
 * inherits the rest, so the exports exist on both classes (the template-base
 * treatment: a wxProgressDialog receiver resolves on its own chain). */
TClassDefExtend(wxGenericProgressDialog, wxDialog) TString
    wxGenericProgressDialog_GetMessage(TSelf(wxGenericProgressDialog) pObject);
int wxGenericProgressDialog_GetRange(TSelf(wxGenericProgressDialog) pObject);
int wxGenericProgressDialog_GetValue(TSelf(wxGenericProgressDialog) pObject);
void wxGenericProgressDialog_SetRange(TSelf(wxGenericProgressDialog) pObject, int maximum);
TBool wxGenericProgressDialog_WasCancelled(TSelf(wxGenericProgressDialog) pObject);
TBool wxGenericProgressDialog_WasSkipped(TSelf(wxGenericProgressDialog) pObject);
TClassDefExtend(wxProgressDialog, wxDialog) TString
    wxProgressDialog_GetMessage(TSelf(wxProgressDialog) pObject);
int wxProgressDialog_GetRange(TSelf(wxProgressDialog) pObject);
int wxProgressDialog_GetValue(TSelf(wxProgressDialog) pObject);
void wxProgressDialog_SetRange(TSelf(wxProgressDialog) pObject, int maximum);
TBool wxProgressDialog_WasCancelled(TSelf(wxProgressDialog) pObject);
TBool wxProgressDialog_WasSkipped(TSelf(wxProgressDialog) pObject);
/* ========================================================================= */
/* W3 grid family (round 1)                                                  */
/*                                                                           */
/* wxGrid and the classes its table, cell-attribute, editor, renderer and    */
/* event API hands to a port.  Every block below extends the class          */
/* definition in kwx_classes.h / kwx_grid_extra.h; the bodies live in       */
/* src/kwx_grid.cpp.  The hook classes (kwxGridTable, kwxGridCell*) stay in */
/* include/kwx_grid.h and include/kwx_grid_extra.h because their ABI shape   */
/* is a class definition, not a member block.                                */
/* ========================================================================= */

/* wxGridCellWorker ---------------------------------------------------------- */
/* The refcounted base of every editor and renderer (wx/generic/grid.h:146).  */
/* IncRef/DecRef are the only supported way to keep or drop a cell renderer  */
/* or editor: both have a protected destructor, so there is no _Delete.      */
/* SetParameters is the base virtual that parses the "attr:..." type         */
/* parameter string; the derived renderers override it.                      */
TClassDef(wxGridCellWorker) void wxGridCellWorker_SetParameters(TSelf(wxGridCellWorker) pObject,
                                                                TClass(wxString) params);
void wxGridCellWorker_IncRef(TSelf(wxGridCellWorker) pObject);
void wxGridCellWorker_DecRef(TSelf(wxGridCellWorker) pObject);
int wxGridCellWorker_GetRefCount(TSelf(wxGridCellWorker) pObject);
void* wxGridCellWorker_GetClientData(TSelf(wxGridCellWorker) pObject);
TClass(wxClientData) wxGridCellWorker_GetClientObject(TSelf(wxGridCellWorker) pObject);

/* wxGridCellEditor --------------------------------------------------------- */
/* GetWindow is the in-place edit control while editing, GetCellAttr the     */
/* attribute the cell is drawn with; both are borrowed.  GetValue reads the   */
/* live edit control, so it is valid only while the editor is editing (after  */
/* Create/BeginEdit and before the control is destroyed) -- the concrete      */
/* implementations dereference their control.  Clone returns a new editor     */
/* with refcount 1 that the caller must release with                          */
/* wxGridCellEditor_DecRef.                                                  */
TClassDefExtend(wxGridCellEditor, wxGridCellWorker) TClass(wxWindow)
    wxGridCellEditor_GetWindow(TSelf(wxGridCellEditor) pObject);
TClass(wxGridCellAttr) wxGridCellEditor_GetCellAttr(TSelf(wxGridCellEditor) pObject);
TBool wxGridCellEditor_AcceptsTextInput(TSelf(wxGridCellEditor) pObject);
TString wxGridCellEditor_GetValue(TSelf(wxGridCellEditor) pObject);
TClass(wxGridCellEditor) wxGridCellEditor_Clone(TSelf(wxGridCellEditor) pObject);

/* wxGridCellRenderer ------------------------------------------------------- */
/* Clone is how wxWidgets copies a renderer into an attribute: the returned  */
/* renderer has refcount 1 and must be released with DecRef.                 */
TClassDefExtend(wxGridCellRenderer, wxGridCellWorker) TClass(wxGridCellRenderer)
    wxGridCellRenderer_Clone(TSelf(wxGridCellRenderer) pObject);

/* Concrete renderer factories --------------------------------------------- */
/* The string renderer is the base every text renderer builds on, and the    */
/* number renderer takes the value range its editor enforces.  The no-arg    */
/* wxGridCellNumberRenderer_Ctor covers the default range; the range form    */
/* takes the §4.3 semantic suffix because C has no overloading.              */
TClassDefExtend(wxGridCellStringRenderer, wxGridCellRenderer) TClass(wxGridCellStringRenderer)
    wxGridCellStringRenderer_Ctor();
TClass(wxGridCellNumberRenderer) wxGridCellNumberRenderer_CtorRange(long minValue, long maxValue);

/* wxGridCellBoolEditor ------------------------------------------------------ */
/* The string-value mode lets a port show "yes"/"no" (or any pair) instead of */
/* the numeric 0/1 the bool editor uses by default.                          */
TClassDefExtend(wxGridCellBoolEditor, wxGridCellEditor) TBool
    wxGridCellBoolEditor_IsTrueValue(TClass(wxString) value);
void wxGridCellBoolEditor_UseStringValues(TClass(wxString) valueTrue, TClass(wxString) valueFalse);

/* wxGridCellAttr ------------------------------------------------------------ */
/* The attribute is reference counted (created by _Ctor with refcount 1,      */
/* shared through SetCellAttr/SetColAttr which take their own reference).    */
/* GetSize/GetNonDefaultAlignment are out-parameter forms because              */
/* docs/expressiveness.md §2 forbids a nullable reference; GetFitMode is a    */
/* small value class so it crosses as an owned copy.  GetFitMode, GetOverflow  */
/* and CanOverflow ask wxWidgets for the fit mode, which asserts unless the    */
/* attribute has one of its own or a default attribute (wx/generic/grid.cpp:  */
/* 819); call SetOverflow/SetFitMode first or read them on a grid attribute.  */
TClassDef(wxGridCellAttr) TBool wxGridCellAttr_CanOverflow(TSelf(wxGridCellAttr) pObject);
void* wxGridCellAttr_GetClientData(TSelf(wxGridCellAttr) pObject);
TClass(wxClientData) wxGridCellAttr_GetClientObject(TSelf(wxGridCellAttr) pObject);
TClassOwned(wxGridFitMode) wxGridCellAttr_GetFitMode(TSelf(wxGridCellAttr) pObject);
int wxGridCellAttr_GetKind(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_GetNonDefaultAlignment(TSelf(wxGridCellAttr) pObject, TIntOut hAlign,
                                           TIntOut vAlign);
TBool wxGridCellAttr_GetOverflow(TSelf(wxGridCellAttr) pObject);
int wxGridCellAttr_GetRefCount(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_GetSize(TSelf(wxGridCellAttr) pObject, TIntOut numRows, TIntOut numCols);
TBool wxGridCellAttr_HasOverflowMode(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasReadWriteMode(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasSize(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_SetOverflow(TSelf(wxGridCellAttr) pObject, TBool allow);
void wxGridCellAttr_SetSize(TSelf(wxGridCellAttr) pObject, int numRows, int numCols);

/* wxGridCellAttrProvider ---------------------------------------------------- */
/* GetAttr returns a reference the caller owns (DecRef it); the hook class in  */
/* kwx_grid_extra.h publishes an attribute through a callback and           */
/* GetBaseAttr falls back to this method.  The row/column/corner header       */
/* renderers are returned by reference and are never null; only the column    */
/* one is modelled as a class, so it is the one a port can name.             */
TClassDefExtend(wxGridCellAttrProvider, wxClientDataContainer) TClass(wxGridCellAttr)
    wxGridCellAttrProvider_GetAttr(TSelf(wxGridCellAttrProvider) pObject, int row, int col,
                                   int kind);
TClass(wxGridColumnHeaderRenderer)
    wxGridCellAttrProvider_GetColumnHeaderRenderer(TSelf(wxGridCellAttrProvider) pObject, int col);

/* wxGridTableBase ----------------------------------------------------------- */
/* The client-data accessors come from the wxClientDataContainer mixin and   */
/* are part of the class's public surface like wxSizer's pair.               */
TClassDefExtend(wxGridTableBase,
                wxObject) void* wxGridTableBase_GetClientData(TSelf(wxGridTableBase) pObject);
TClass(wxClientData) wxGridTableBase_GetClientObject(TSelf(wxGridTableBase) pObject);

/* wxGridTableMessage -------------------------------------------------------- */
TClassDef(wxGridTableMessage) int wxGridTableMessage_GetId(TSelf(wxGridTableMessage) pObject);
void wxGridTableMessage_SetId(TSelf(wxGridTableMessage) pObject, int id);

/* wxGridCellCoords ---------------------------------------------------------- */
/* A cell coordinate is a value struct.  Every owned-copy return of it           */
/* (wxGrid_GetGridCursorCoords, wxGridBlockCoords_GetTopLeft/_GetBottomRight)    */
/* names TClassOwned, so the type needs its own _Delete.                        */
TClassDef(wxGridCellCoords) void wxGridCellCoords_Delete(TSelf(wxGridCellCoords) pObject);

/* wxGridSizesInfo ----------------------------------------------------------- */
/* A value struct (wx/generic/grid.h:1531) with a default constructor and a   */
/* GetSize(pos) accessor; wxGrid stores the whole row/column map and hands it */
/* back by value, so the wrapper allocates a copy.                           */
TClassDef(wxGridSizesInfo) TClass(wxGridSizesInfo) wxGridSizesInfo_CreateDefault();
void wxGridSizesInfo_Delete(TSelf(wxGridSizesInfo) pObject);
int wxGridSizesInfo_GetSize(TSelf(wxGridSizesInfo) pObject, int pos);
int wxGridSizesInfo_GetDefaultSize(TSelf(wxGridSizesInfo) pObject);

/* wxGridFitMode ------------------------------------------------------------- */
/* The three static factories return a value object (owned copy) and the      */
/* predicates answer what the mode does.  The existing _Create* helpers stay  */
/* as the constructor form.                                                  */
TClassDef(wxGridFitMode) TClassOwned(wxGridFitMode) wxGridFitMode_Clip();
/* The sample calls the static directly, so the named factory is Ellipsize;    */
/* wxGridFitMode_CreateEllipsize stays as the constructor form.              */
TClassOwned(wxGridFitMode) wxGridFitMode_Ellipsize(int ellipsizeMode);
TClassOwned(wxGridFitMode) wxGridFitMode_Overflow();
TClassOwned(wxGridFitMode) wxGridFitMode_FromOverflowFlag(TBool allow);
int wxGridFitMode_GetEllipsizeMode(TSelf(wxGridFitMode) pObject);
TBool wxGridFitMode_IsClip(TSelf(wxGridFitMode) pObject);
TBool wxGridFitMode_IsOverflow(TSelf(wxGridFitMode) pObject);
TBool wxGridFitMode_IsSpecified(TSelf(wxGridFitMode) pObject);

/* wxGrid --------------------------------------------------------------------- */
/* The remainder of wxGrid's own public API (wx/generic/grid.h).  The frozen   */
/* panes, dyadic resize, overlay selection and fit-mode members are the       */
/* wx 3.2+/3.3 additions the grid sample exercises; the *_Window accessors     */
/* return the internal subwindow that owns the pixels (borrowed, owned by the  */
/* grid).  CellToGridWindow/DevicePosToGridWindow report the same objects      */
/* from a cell or a device position.  A fit mode and a size map cross as       */
/* owned copies of the value class; a pen and a colour cross as owned copies   */
/* because wxGrid hands them back by value.                                   */
TClassDefExtend(wxGrid, wxScrolledWindow) TBool
    wxGrid_AreHorzGridLinesClipped(TSelf(wxGrid) pObject);
TBool wxGrid_AreVertGridLinesClipped(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragCell(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragColLabelSize(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragColMove(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragGridColEdges(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragGridRowEdges(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragRowLabelSize(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragRowMove(TSelf(wxGrid) pObject);
void wxGrid_CancelMouseCapture(TSelf(wxGrid) pObject);
void wxGrid_ClipHorzGridLines(TSelf(wxGrid) pObject, TBool clip);
void wxGrid_ClipVertGridLines(TSelf(wxGrid) pObject, TBool clip);
TBool wxGrid_CopySelection(TSelf(wxGrid) pObject);
void wxGrid_DisableColResize(TSelf(wxGrid) pObject, int col);
void wxGrid_DisableDragCell(TSelf(wxGrid) pObject);
void wxGrid_DisableDragColLabelSize(TSelf(wxGrid) pObject);
void wxGrid_DisableDragColMove(TSelf(wxGrid) pObject);
void wxGrid_DisableDragRowLabelSize(TSelf(wxGrid) pObject);
void wxGrid_DisableDragRowMove(TSelf(wxGrid) pObject);
void wxGrid_DisableHidingColumns(TSelf(wxGrid) pObject);
void wxGrid_EnableColResize(TSelf(wxGrid) pObject, int col);
void wxGrid_EnableRowResize(TSelf(wxGrid) pObject, int row);
TClassOwned(wxGridFitMode) wxGrid_GetCellFitMode(TSelf(wxGrid) pObject, int row, int col);
TBool wxGrid_GetCellOverflow(TSelf(wxGrid) pObject, int row, int col);
int wxGrid_GetColLabelMinimalSize(TSelf(wxGrid) pObject);
int wxGrid_GetColLabelTextOrientation(TSelf(wxGrid) pObject);
int wxGrid_GetColMinimalAcceptableWidth(TSelf(wxGrid) pObject);
TClassOwned(wxGridSizesInfo) wxGrid_GetColSizes(TSelf(wxGrid) pObject);
TString wxGrid_GetCornerLabelValue(TSelf(wxGrid) pObject);
TClassOwned(wxGridFitMode) wxGrid_GetDefaultCellFitMode(TSelf(wxGrid) pObject);
TBool wxGrid_GetDefaultCellOverflow(TSelf(wxGrid) pObject);
int wxGrid_GetFirstFullyVisibleColumn(TSelf(wxGrid) pObject);
int wxGrid_GetFirstFullyVisibleRow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetFrozenColGridWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetFrozenColLabelWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetFrozenCornerGridWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetFrozenRowGridWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetFrozenRowLabelWindow(TSelf(wxGrid) pObject);
TClass(wxHeaderCtrl) wxGrid_GetGridColHeader(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetGridColLabelWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetGridCornerLabelWindow(TSelf(wxGrid) pObject);
TClassOwned(wxGridCellCoords) wxGrid_GetGridCursorCoords(TSelf(wxGrid) pObject);
TClassOwned(wxColour) wxGrid_GetGridFrozenBorderColour(TSelf(wxGrid) pObject);
int wxGrid_GetGridFrozenBorderPenWidth(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetGridRowLabelWindow(TSelf(wxGrid) pObject);
TClass(wxWindow) wxGrid_GetGridWindow(TSelf(wxGrid) pObject);
int wxGrid_GetNumberFrozenCols(TSelf(wxGrid) pObject);
int wxGrid_GetNumberFrozenRows(TSelf(wxGrid) pObject);
/* Returns a reference the caller owns: DecRef it when done. */
TClass(wxGridCellAttr) wxGrid_GetOrCreateCellAttr(TSelf(wxGrid) pObject, int row, int col);
int wxGrid_GetRowHeight(TSelf(wxGrid) pObject, int row);
int wxGrid_GetRowLabelMinimalSize(TSelf(wxGrid) pObject);
int wxGrid_GetRowMinimalAcceptableHeight(TSelf(wxGrid) pObject);
TClassOwned(wxGridSizesInfo) wxGrid_GetRowSizes(TSelf(wxGrid) pObject);
int wxGrid_GetScrollLineX(TSelf(wxGrid) pObject);
int wxGrid_GetScrollLineY(TSelf(wxGrid) pObject);
/* The selected blocks are copied into the indexable wxGridBlockCoordsArray. */
TClass(wxGridBlockCoordsArray) wxGrid_GetSelectedColBlocks(TSelf(wxGrid) pObject);
TClass(wxGridBlockCoordsArray) wxGrid_GetSelectedRowBlocks(TSelf(wxGrid) pObject);
void wxGrid_GoToCell(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_HideColLabels(TSelf(wxGrid) pObject);
void wxGrid_InvalidateOverlaySelection(TSelf(wxGrid) pObject);
TBool wxGrid_IsColLabelHighlighted(TSelf(wxGrid) pObject, int col);
TBool wxGrid_IsColShown(TSelf(wxGrid) pObject, int col);
TBool wxGrid_IsRowLabelHighlighted(TSelf(wxGrid) pObject, int row);
TBool wxGrid_IsRowShown(TSelf(wxGrid) pObject, int row);
TBool wxGrid_IsUsingNativeHeader(TSelf(wxGrid) pObject);
void wxGrid_RefreshArea(TSelf(wxGrid) pObject, int areas);
void wxGrid_RefreshAttr(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_RefreshBlock(TSelf(wxGrid) pObject, int topRow, int leftCol, int bottomRow,
                         int rightCol);
void wxGrid_ResetRowPos(TSelf(wxGrid) pObject);
void wxGrid_SetColLabelMinimalSize(TSelf(wxGrid) pObject, int height);
void wxGrid_SetColLabelTextOrientation(TSelf(wxGrid) pObject, int textOrientation);
void wxGrid_SetColMinimalAcceptableWidth(TSelf(wxGrid) pObject, int width);
void wxGrid_SetCornerLabelValue(TSelf(wxGrid) pObject, TClass(wxString) value);
void wxGrid_SetGridFrozenBorderPenWidth(TSelf(wxGrid) pObject, int width);
void wxGrid_SetRowLabelMinimalSize(TSelf(wxGrid) pObject, int width);
void wxGrid_SetRowMinimalAcceptableHeight(TSelf(wxGrid) pObject, int width);
void wxGrid_SetRowPos(TSelf(wxGrid) pObject, int idx, int pos);
void wxGrid_SetScrollLineX(TSelf(wxGrid) pObject, int xPos);
void wxGrid_SetScrollLineY(TSelf(wxGrid) pObject, int yPos);
void wxGrid_UnsetSortingColumn(TSelf(wxGrid) pObject);
void wxGrid_UpdateGridWindows(TSelf(wxGrid) pObject);
TBool wxGrid_UsesOverlaySelection(TSelf(wxGrid) pObject);
/* The grid-line pens are virtual so a themed grid can replace them; each is  */
/* handed back by value and crosses as an owned copy.                        */
TClassOwned(wxPen) wxGrid_GetColGridLinePen(TSelf(wxGrid) pObject, int col);
TClassOwned(wxPen) wxGrid_GetRowGridLinePen(TSelf(wxGrid) pObject, int row);
TClassOwned(wxPen) wxGrid_GetDefaultGridLinePen(TSelf(wxGrid) pObject);
/* The internal subwindow under a cell or a device position (the returned      */
/* wxGridWindow is a wxWindow owned by the grid).                             */
TClass(wxWindow) wxGrid_CellToGridWindow(TSelf(wxGrid) pObject, int row, int col);
TClass(wxWindow) wxGrid_DevicePosToGridWindow(TSelf(wxGrid) pObject, int xPos, int yPos);

/* Grid events ---------------------------------------------------------------- */
/* wxGridEvent, wxGridSizeEvent and wxGridRangeSelectEvent multiply inherit    */
/* from wxNotifyEvent and wxKeyboardState (wx/generic/grid.h:3298-3425).  The */
/* model links only the notify-event chain, so the keyboard-state accessors    */
/* are exported per class, exactly like AltDown/ControlDown/MetaDown/ShiftDown */
/* already were (the template-base treatment).  Clone is the wxEvent virtual  */
/* wxWidgets uses when it queues a bound event; the returned event is new.    */
TClassDefExtend(wxGridEvent, wxNotifyEvent) TClass(wxEvent)
    wxGridEvent_Clone(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_CmdDown(TSelf(wxGridEvent) pObject);
int wxGridEvent_GetModifiers(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_HasAnyModifiers(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_HasModifiers(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_RawControlDown(TSelf(wxGridEvent) pObject);
void wxGridEvent_SetAltDown(TSelf(wxGridEvent) pObject, TBool down);
void wxGridEvent_SetControlDown(TSelf(wxGridEvent) pObject, TBool down);
void wxGridEvent_SetMetaDown(TSelf(wxGridEvent) pObject, TBool down);
void wxGridEvent_SetRawControlDown(TSelf(wxGridEvent) pObject, TBool down);
void wxGridEvent_SetShiftDown(TSelf(wxGridEvent) pObject, TBool down);

TClassDefExtend(wxGridSizeEvent, wxNotifyEvent) TClass(wxEvent)
    wxGridSizeEvent_Clone(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_CmdDown(TSelf(wxGridSizeEvent) pObject);
int wxGridSizeEvent_GetModifiers(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_HasAnyModifiers(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_HasModifiers(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_RawControlDown(TSelf(wxGridSizeEvent) pObject);
void wxGridSizeEvent_SetAltDown(TSelf(wxGridSizeEvent) pObject, TBool down);
void wxGridSizeEvent_SetControlDown(TSelf(wxGridSizeEvent) pObject, TBool down);
void wxGridSizeEvent_SetMetaDown(TSelf(wxGridSizeEvent) pObject, TBool down);
void wxGridSizeEvent_SetRawControlDown(TSelf(wxGridSizeEvent) pObject, TBool down);
void wxGridSizeEvent_SetShiftDown(TSelf(wxGridSizeEvent) pObject, TBool down);

TClassDefExtend(wxGridRangeSelectEvent, wxNotifyEvent) TClass(wxEvent)
    wxGridRangeSelectEvent_Clone(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_CmdDown(TSelf(wxGridRangeSelectEvent) pObject);
int wxGridRangeSelectEvent_GetModifiers(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_HasAnyModifiers(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_HasModifiers(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_RawControlDown(TSelf(wxGridRangeSelectEvent) pObject);
void wxGridRangeSelectEvent_SetAltDown(TSelf(wxGridRangeSelectEvent) pObject, TBool down);
void wxGridRangeSelectEvent_SetControlDown(TSelf(wxGridRangeSelectEvent) pObject, TBool down);
void wxGridRangeSelectEvent_SetMetaDown(TSelf(wxGridRangeSelectEvent) pObject, TBool down);
void wxGridRangeSelectEvent_SetRawControlDown(TSelf(wxGridRangeSelectEvent) pObject, TBool down);
void wxGridRangeSelectEvent_SetShiftDown(TSelf(wxGridRangeSelectEvent) pObject, TBool down);

/* wxGridEditorCreatedEvent derives from wxCommandEvent, so it has no          */
/* keyboard-state surface; GetWindow is the edit control the grid created.    */
TClassDefExtend(wxGridEditorCreatedEvent, wxCommandEvent) TClass(wxEvent)
    wxGridEditorCreatedEvent_Clone(TSelf(wxGridEditorCreatedEvent) pObject);
TClass(wxWindow) wxGridEditorCreatedEvent_GetWindow(TSelf(wxGridEditorCreatedEvent) pObject);

/* ========================================================================= */
/* W3 dataview family (round 2)                                              */
/*                                                                           */
/* wxDataViewCtrl, its models/stores, the item and variant value classes,    */
/* the renderer hierarchy and wxDataViewEvent.  Every block below extends a  */
/* class defined in kwx_classes.h / kwx_methods_views.h; the bodies live in   */
/* src/kwx_dataview.cpp.  The 6.2 hook classes (kwxDataViewModel,            */
/* kwxDataViewVirtualListModel, kwxDataViewIndexListModel,                   */
/* kwxDataViewListStore, kwxDataViewCustomRenderer) and their exports live   */
/* in include/kwx_helper_hooks.h and include/kwx_hook_exports.h and are      */
/* verified, not duplicated, by this round.                                  */
/* ========================================================================= */

/* wxDataViewCtrl ------------------------------------------------------------ */
/* wxDataViewCtrl multiply inherits wxScrollHelper (wx/generic/dataview.h:    */
/* 184), which the model cannot express, so the scroll-helper surface is      */
/* exported on wxDataViewCtrl itself; every derived class resolves it on its  */
/* chain.  GetAlternateRowColour/GetBestColumnWidth/GetColumnAt/              */
/* GetModelColumnIndex and the OnColumn* notifiers exist only on the generic  */
/* implementation this build uses (wx/generic/dataview.h:300-359); their      */
/* bodies answer a documented default when wxWidgets was built native.        */
/* GetSortingColumns() is a wxVector and stays the existing                  */
/* GetSortingColumnCount/GetSortingColumnAt pair (kwx_methods_views.h:229).   */
TClassDefExtend(wxDataViewCtrl, wxControl) TClassOwned(wxColour)
    wxDataViewCtrl_GetAlternateRowColour(TSelf(wxDataViewCtrl) pObject);
unsigned int wxDataViewCtrl_GetBestColumnWidth(TSelf(wxDataViewCtrl) pObject, int idx);
TClass(wxDataViewColumn)
    wxDataViewCtrl_GetColumnAt(TSelf(wxDataViewCtrl) pObject, unsigned int pos);
int wxDataViewCtrl_GetModelColumnIndex(TSelf(wxDataViewCtrl) pObject, unsigned int model_column);
void wxDataViewCtrl_OnColumnChange(TSelf(wxDataViewCtrl) pObject, unsigned int idx);
void wxDataViewCtrl_OnColumnResized(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_OnColumnWidthChange(TSelf(wxDataViewCtrl) pObject, unsigned int idx);
void wxDataViewCtrl_OnColumnsCountChanged(TSelf(wxDataViewCtrl) pObject);
int wxDataViewCtrl_GetDefaultBorder(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_CalcScrolledPosition(TSelf(wxDataViewCtrl) pObject, int x, int y, TIntOut xx,
                                         TIntOut yy);
void wxDataViewCtrl_CalcUnscrolledPosition(TSelf(wxDataViewCtrl) pObject, int x, int y, TIntOut xx,
                                           TIntOut yy);
void wxDataViewCtrl_DisableAutoScrollOutside(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_DisableAutoscrollWithoutCapture(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_DisableKeyboardScrolling(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_EnableAutoscrollWithoutCapture(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_EnableScrolling(TSelf(wxDataViewCtrl) pObject, TBool x_scrolling,
                                    TBool y_scrolling);
void wxDataViewCtrl_GetScrollPixelsPerUnit(TSelf(wxDataViewCtrl) pObject, TIntOut pixelsPerUnitX,
                                           TIntOut pixelsPerUnitY);
TClassOwned(wxRect) wxDataViewCtrl_GetTargetRect(TSelf(wxDataViewCtrl) pObject);
TClass(wxWindow) wxDataViewCtrl_GetTargetWindow(TSelf(wxDataViewCtrl) pObject);
TBool wxDataViewCtrl_IsAutoScrolling(TSelf(wxDataViewCtrl) pObject);
TBool wxDataViewCtrl_IsScrollbarShown(TSelf(wxDataViewCtrl) pObject, int orient);
void wxDataViewCtrl_SetScale(TSelf(wxDataViewCtrl) pObject, double xs, double ys);
void wxDataViewCtrl_SetScrollPageSize(TSelf(wxDataViewCtrl) pObject, int orient, int pageSize);
void wxDataViewCtrl_SetScrollRate(TSelf(wxDataViewCtrl) pObject, int xstep, int ystep);
void wxDataViewCtrl_SetScrollbars(TSelf(wxDataViewCtrl) pObject, int pixelsPerUnitX,
                                  int pixelsPerUnitY, int noUnitsX, int noUnitsY, int xPos,
                                  int yPos, TBool noRefresh);
void wxDataViewCtrl_StopAutoScrolling(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_AdjustScrollbars(TSelf(wxDataViewCtrl) pObject);
double wxDataViewCtrl_GetScaleX(TSelf(wxDataViewCtrl) pObject);
double wxDataViewCtrl_GetScaleY(TSelf(wxDataViewCtrl) pObject);
int wxDataViewCtrl_GetScrollLines(TSelf(wxDataViewCtrl) pObject, int orient);
int wxDataViewCtrl_GetScrollPageSize(TSelf(wxDataViewCtrl) pObject, int orient);

/* wxDataViewEvent ---------------------------------------------------------- */
/* Clone is the wxEvent virtual the event queue uses; the returned event is  */
/* a new heap object, exactly like the wxGridEvent_Clone exports.  The cache */
/* hint and column payloads are public event data.  The propagation          */
/* bookkeeping (ShouldPropagate, WasProcessed, ...) is excluded as internal  */
/* in the ledger, the wxGridEvent treatment.                                 */
TClassDefExtend(wxDataViewEvent, wxNotifyEvent) TClass(wxEvent)
    wxDataViewEvent_Clone(TSelf(wxDataViewEvent) pObject);
int wxDataViewEvent_GetCacheFrom(TSelf(wxDataViewEvent) pObject);
int wxDataViewEvent_GetCacheTo(TSelf(wxDataViewEvent) pObject);
void wxDataViewEvent_SetCache(TSelf(wxDataViewEvent) pObject, int from, int to);
void wxDataViewEvent_SetColumn(TSelf(wxDataViewEvent) pObject, int col);

/* wxDataViewModel and the list models --------------------------------------- */
/* wxDataViewModel derives from wxRefCounter: the refcount accessors are the  */
/* ownership path (IncRef/DecRef already exist), IsListModel/                 */
/* IsVirtualListModel answer the model-kind queries the control uses.        */
/* wxDataViewListModel is not a modelled class, so GetCount/IsEnabledByRow   */
/* are exported per concrete subclass.                                       */
TClassDefExtend(wxDataViewModel,
                wxObject) int wxDataViewModel_GetRefCount(TSelf(wxDataViewModel) pObject);
TBool wxDataViewModel_IsListModel(TSelf(wxDataViewModel) pObject);
TBool wxDataViewModel_IsVirtualListModel(TSelf(wxDataViewModel) pObject);
TClassDefExtend(
    wxDataViewVirtualListModel,
    wxDataViewModel) unsigned int wxDataViewVirtualListModel_GetCount(TSelf(wxDataViewVirtualListModel)
                                                                          pObject);
TBool wxDataViewVirtualListModel_IsEnabledByRow(TSelf(wxDataViewVirtualListModel) pObject,
                                                unsigned int row, unsigned int col);
TClassDefExtend(
    wxDataViewIndexListModel,
    wxDataViewModel) unsigned int wxDataViewIndexListModel_GetCount(TSelf(wxDataViewIndexListModel)
                                                                        pObject);
TBool wxDataViewIndexListModel_IsEnabledByRow(TSelf(wxDataViewIndexListModel) pObject,
                                              unsigned int row, unsigned int col);

/* wxDataViewListStore ------------------------------------------------------- */
/* The grid model: rows of wxVariant values.  GetItem returns a new           */
/* wxDataViewItem handle (release with wxDataViewItem_Delete); the Row*      */
/* notifiers tell an associated control what changed.                        */
TClassDefExtend(wxDataViewListStore, wxDataViewModel) unsigned int wxDataViewListStore_GetCount(
    TSelf(wxDataViewListStore) pObject);
TClassOwned(wxDataViewItem)
    wxDataViewListStore_GetItem(TSelf(wxDataViewListStore) pObject, unsigned int row);
void wxDataViewListStore_Reset(TSelf(wxDataViewListStore) pObject, unsigned int new_size);
void wxDataViewListStore_RowAppended(TSelf(wxDataViewListStore) pObject);
void wxDataViewListStore_RowChanged(TSelf(wxDataViewListStore) pObject, unsigned int row);
void wxDataViewListStore_RowDeleted(TSelf(wxDataViewListStore) pObject, unsigned int row);
void wxDataViewListStore_RowInserted(TSelf(wxDataViewListStore) pObject, unsigned int before);
void wxDataViewListStore_RowPrepended(TSelf(wxDataViewListStore) pObject);
void wxDataViewListStore_RowValueChanged(TSelf(wxDataViewListStore) pObject, unsigned int row,
                                         unsigned int col);

/* wxDataViewTreeCtrl -------------------------------------------------------- */
/* GetImageCount/HasImages/TakeOwnership come from wxWithImages, the other    */
/* base of the tree control (multiple inheritance; wx/generic/dataview.h:     */
/* 1404).  TakeOwnership makes the control delete the image list it was       */
/* handed.                                                                   */
TClassDefExtend(wxDataViewTreeCtrl,
                wxDataViewCtrl) int wxDataViewTreeCtrl_GetImageCount(TSelf(wxDataViewTreeCtrl)
                                                                         pObject);
TBool wxDataViewTreeCtrl_HasImages(TSelf(wxDataViewTreeCtrl) pObject);
void wxDataViewTreeCtrl_TakeOwnership(TSelf(wxDataViewTreeCtrl) pObject);

/* wxDataViewColumn ---------------------------------------------------------- */
/* The individual header-flag accessors come from wxSettableHeaderColumn      */
/* (wx/headercol.h:181-203); GetOwner is the control the column was appended  */
/* to (borrowed).  GetBitmap returns a wxBitmap by value, so it crosses as an */
/* owned copy.  WXUpdateWidth/WXOnResize are documented as wxWidgets-internal */
/* (wx/generic/dataview.h:134-147) and are ledger rows, not exports.          */
TClassDef(wxDataViewColumn) void wxDataViewColumn_ClearFlag(TSelf(wxDataViewColumn) pObject,
                                                            int flag);
TBool wxDataViewColumn_HasFlag(TSelf(wxDataViewColumn) pObject, int flag);
void wxDataViewColumn_ToggleFlag(TSelf(wxDataViewColumn) pObject, int flag);
void wxDataViewColumn_ToggleSortOrder(TSelf(wxDataViewColumn) pObject);
TClass(wxDataViewCtrl) wxDataViewColumn_GetOwner(TSelf(wxDataViewColumn) pObject);
TClassOwned(wxBitmap) wxDataViewColumn_GetBitmap(TSelf(wxDataViewColumn) pObject);
int wxDataViewColumn_WXGetSpecifiedWidth(TSelf(wxDataViewColumn) pObject);

/* wxDataViewItem ------------------------------------------------------------ */
/* Unset() resets an item to the invalid (null) handle; the handle itself     */
/* stays owned by the caller.                                               */
TClassDef(wxDataViewItem) void wxDataViewItem_Unset(TSelf(wxDataViewItem) pObject);

/* Renderer hierarchy -------------------------------------------------------- */
/* GetAttr/GetEnabled/SetState/IsCustomRenderer/HasEditorCtrl/               */
/* IsCompatibleVariantType/GetSize live on wxDataViewRenderer or its         */
/* wxDataViewCustomRendererBase base (wx/dvrenderers.h:150-457,             */
/* wx/generic/dvrenderer.h:18-72); one export on wxDataViewRenderer covers   */
/* every concrete renderer through the model chain.  GetAttr/GetEnabled are   */
/* meaningful only inside a Render() call: wxWidgets fills them in            */
/* PrepareForItem before dispatching, and the hook accessors expose the same  */
/* state.  GetSize is the pure virtual a custom renderer implements: calling  */
/* it on the base dispatches to the concrete override, and the hook class     */
/* kwxDataViewCustomRenderer publishes a callback result instead.  GetDC is   */
/* the render-time DC and is borrowed.  GetDefaultType is static and          */
/* exported per concrete class.                                             */
TClassDefExtend(wxDataViewRenderer, wxObject) TClass(wxDataViewItemAttr)
    wxDataViewRenderer_GetAttr(TSelf(wxDataViewRenderer) pObject);
TBool wxDataViewRenderer_GetEnabled(TSelf(wxDataViewRenderer) pObject);
void wxDataViewRenderer_SetState(TSelf(wxDataViewRenderer) pObject, int state);
TBool wxDataViewRenderer_IsCustomRenderer(TSelf(wxDataViewRenderer) pObject);
TBool wxDataViewRenderer_IsCompatibleVariantType(TSelf(wxDataViewRenderer) pObject,
                                                 TClass(wxString) variantType);
TBool wxDataViewRenderer_HasEditorCtrl(TSelf(wxDataViewRenderer) pObject);
TClassOwned(wxSize) wxDataViewRenderer_GetSize(TSelf(wxDataViewRenderer) pObject);
TClass(wxDC) wxDataViewRenderer_GetDC(TSelf(wxDataViewRenderer) pObject);
TString wxDataViewCustomRenderer_GetDefaultType();
TString wxDataViewTextRenderer_GetDefaultType();
TString wxDataViewBitmapRenderer_GetDefaultType();
TString wxDataViewToggleRenderer_GetDefaultType();
TString wxDataViewProgressRenderer_GetDefaultType();
TString wxDataViewIconTextRenderer_GetDefaultType();
TString wxDataViewSpinRenderer_GetDefaultType();
TString wxDataViewChoiceRenderer_GetDefaultType();
TString wxDataViewChoiceByIndexRenderer_GetDefaultType();
TString wxDataViewDateRenderer_GetDefaultType();
TString wxDataViewCheckIconTextRenderer_GetDefaultType();
