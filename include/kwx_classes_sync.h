#pragma once

// Declarations for implementations that previously had no declaration in include/.
// The function list is taken from .private/coverage-baseline.md (`## Undeclared exports`);
// each signature matches the EXPORT definition in the source file that implements it.
// Phase 10 (wxProcess, wxKill) and Phase 13 (wxLog hierarchy) exports are deliberately
// omitted here because those phases own them.

TClassDef(kwxHtmlEvent) TClass(wxString) kwxHtmlEvent_GetHref(TSelf(kwxHtmlEvent) pObject);
void* kwxHtmlEvent_GetHtmlCell(TSelf(kwxHtmlEvent) pObject);
TClass(wxString) kwxHtmlEvent_GetHtmlCellId(TSelf(kwxHtmlEvent) pObject);
TClassOwned(wxPoint) kwxHtmlEvent_GetLogicalPosition(TSelf(kwxHtmlEvent) pObject);
void* kwxHtmlEvent_GetMouseEvent(TSelf(kwxHtmlEvent) pObject);
TClass(wxString) kwxHtmlEvent_GetTarget(TSelf(kwxHtmlEvent) pObject);

TClassDef(kwxHtmlWindow) TClass(kwxHtmlWindow)
    kwxHtmlWindow_Create(TClass(wxWindow) parent, int id, int x, int y, int width, int height,
                         long style, TClass(wxString) name);

TClassDef(kwxPrintout) void* kwxPrintout_Create(void* title, void* self, void* fnBeginDocument,
                                                void* fnEndDocument, void* fnBeginPrinting,
                                                void* fnEndPrinting, void* fnPreparePrinting,
                                                void* fnPrintPage, void* fnHasPage,
                                                void* DoOnPageInfo);
void kwxPrintout_Delete(TSelf(kwxPrintout) pObject);
void* kwxPrintout_GetDC(TSelf(kwxPrintout) pObject);
void kwxPrintout_GetPageSizeMM(void* pObject, TSizeOut(width, height));
void kwxPrintout_GetPageSizePixels(void* pObject, TSizeOut(width, height));
void kwxPrintout_GetPPIPrinter(void* pObject, TPointOut(x, y));
void kwxPrintout_GetPPIScreen(void* pObject, TPointOut(x, y));
TClass(wxString) kwxPrintout_GetTitle(TSelf(kwxPrintout) pObject);
TBool kwxPrintout_IsPreview(TSelf(kwxPrintout) pObject);
void kwxPrintout_SetDC(TSelf(kwxPrintout) pObject, TClass(wxDC) dc);
void kwxPrintout_SetPageSizeMM(void* pObject, int width, int height);
void kwxPrintout_SetPageSizePixels(void* pObject, int width, int height);
void kwxPrintout_SetPPIPrinter(void* pObject, int x, int y);
void kwxPrintout_SetPPIScreen(void* pObject, int x, int y);

TClassDef(kwxTreeItemData) TClass(kwxTreeItemData)
    kwxTreeItemData_Create(TClass(wxClosure) closure);
TClass(wxClosure) kwxTreeItemData_GetClientClosure(TSelf(kwxTreeItemData) pObject);
void kwxTreeItemData_SetClientClosure(TSelf(kwxTreeItemData) pObject, TClass(wxClosure) closure);

TClassDef(wxAboutDialogInfo) void wxAboutDialogInfo_AddArtist(TSelf(wxAboutDialogInfo) pObject,
                                                              TClass(wxString) artist);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxAboutDialogInfo_SetDocWriters(TSelf(wxAboutDialogInfo) pObject,
                                     TClass(wxArrayString) docwriters);
void wxAboutDialogInfo_AddDeveloper(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) developer);
void wxAboutDialogInfo_AddDocWriter(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) docwriter);
void wxAboutDialogInfo_AddTranslator(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) translator);
void* wxAboutDialogInfo_Create();
void wxAboutDialogInfo_Delete(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetCopyright(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetDescription(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetLicence(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetLongVersion(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetName(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetVersion(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetWebSiteDescription(TSelf(wxAboutDialogInfo) pObject);
TClass(wxString) wxAboutDialogInfo_GetWebSiteURL(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasArtists(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasDevelopers(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasDocWriters(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasIcon(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasLicence(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasTranslators(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasWebSite(TSelf(wxAboutDialogInfo) pObject);
void wxAboutDialogInfo_SetCopyright(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) copyright);
void wxAboutDialogInfo_SetDescription(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) desc);
void wxAboutDialogInfo_SetIcon(TSelf(wxAboutDialogInfo) pObject, TClass(wxIcon) icon);
void wxAboutDialogInfo_SetLicence(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) licence);
void wxAboutDialogInfo_SetLicense(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) licence);
void wxAboutDialogInfo_SetName(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) name);
void wxAboutDialogInfo_SetVersion(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) version,
                                  TClass(wxString) longVersion);
void wxAboutDialogInfo_SetWebSite(TSelf(wxAboutDialogInfo) pObject, TClass(wxString) url,
                                  TClass(wxString) desc);

TClassDef(wxBitmap) TClass(wxBitmap) wxBitmap_CreateFromImage(TClass(wxImage) image, int depth);

TClassDef(wxClassInfo) TClass(wxClassInfo) wxClassInfo_FindClass(TClass(wxString) name);
TClass(wxString) wxClassInfo_GetBaseClassName1(TSelf(wxClassInfo) pObject);
TClass(wxString) wxClassInfo_GetBaseClassName2(TSelf(wxClassInfo) pObject);
TClass(wxString) wxClassInfo_GetClassNameEx(TSelf(wxClassInfo) pObject);
int wxClassInfo_GetSize(TSelf(wxClassInfo) pObject);
TBool wxClassInfo_IsKindOfEx(TSelf(wxClassInfo) pObject, TClass(wxClassInfo) classInfo);

TClassDef(wxClipboard) void wxClipboard_Delete(TSelf(wxClipboard) pObject);

TClassDefExtend(wxColorPickerCtrl, wxControl) TClass(wxColorPickerCtrl)
    wxColorPickerCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxColour) colour, int x, int y,
                             int width, int height, int style);
void wxColorPickerCtrl_GetColour(TSelf(wxColorPickerCtrl) pObject, TClass(wxColour) colour);
void wxColorPickerCtrl_SetColour(TSelf(wxColorPickerCtrl) pObject, TClass(wxColour) colour);

TClassDef(wxColour) TClass(wxColour) wxColour_CreateFromInt(int rgb);
TClass(wxColour) wxColour_CreateFromUnsignedInt(unsigned int rgba);
int wxColour_GetInt(TSelf(wxColour) pObject);
unsigned int wxColour_GetUnsignedInt(TSelf(wxColour) pObject);

TClassDefExtend(wxComboCtrl, wxControl) void wxComboCtrl_Copy(TSelf(wxComboCtrl) pObject);
void* wxComboCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) value, int x, int y,
                         int width, int height, long style);
void wxComboCtrl_Cut(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_Dismiss(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_EnablePopupAnimation(TSelf(wxComboCtrl) pObject, TBool enable);
TClassOwned(wxBitmap) wxComboCtrl_GetBitmapDisabled(TSelf(wxComboCtrl) pObject);
TClassOwned(wxBitmap) wxComboCtrl_GetBitmapHover(TSelf(wxComboCtrl) pObject);
TClassOwned(wxBitmap) wxComboCtrl_GetBitmapNormal(TSelf(wxComboCtrl) pObject);
TClassOwned(wxBitmap) wxComboCtrl_GetBitmapPressed(TSelf(wxComboCtrl) pObject);
TClassOwned(wxSize) wxComboCtrl_GetButtonSize(TSelf(wxComboCtrl) pObject);
int wxComboCtrl_GetCustomPaintWidth(TSelf(wxComboCtrl) pObject);
int wxComboCtrl_GetFeatures();
TClass(wxString) wxComboCtrl_GetHint(TSelf(wxComboCtrl) pObject);
long wxComboCtrl_GetInsertionPoint(TSelf(wxComboCtrl) pObject);
long wxComboCtrl_GetLastPosition(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_GetMargins(TSelf(wxComboCtrl) pObject, TPointOut(left, top));
TClass(wxComboPopup) wxComboCtrl_GetPopupControl(TSelf(wxComboCtrl) pObject);
void* wxComboCtrl_GetPopupWindow(TSelf(wxComboCtrl) pObject);
int wxComboCtrl_GetPopupWindowState(TSelf(wxComboCtrl) pObject);
void* wxComboCtrl_GetTextCtrl(TSelf(wxComboCtrl) pObject);
TClassOwned(wxRect) wxComboCtrl_GetTextRect(TSelf(wxComboCtrl) pObject);
TClass(wxString) wxComboCtrl_GetValue(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_HidePopup(TSelf(wxComboCtrl) pObject, TBool generateEvent);
TBool wxComboCtrl_IsEditable(TSelf(wxComboCtrl) pObject);
TBool wxComboCtrl_IsKeyPopupToggle(TSelf(wxComboCtrl) pObject, TClass(wxKeyEvent) event);
TBool wxComboCtrl_IsPopupShown(TSelf(wxComboCtrl) pObject);
TBool wxComboCtrl_IsPopupWindowState(TSelf(wxComboCtrl) pObject, int state);
void wxComboCtrl_Paste(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_Popup(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_PrepareBackground(TSelf(wxComboCtrl) pObject, TClass(wxDC) dc,
                                   TRect(x, y, width, height), int flags);
void wxComboCtrl_Remove(TSelf(wxComboCtrl) pObject, long from, long toPos);
void wxComboCtrl_Replace(TSelf(wxComboCtrl) pObject, long from, long toPos, TClass(wxString) value);
void wxComboCtrl_SelectAll(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_SetButtonBitmaps(TSelf(wxComboCtrl) pObject, TClass(wxBitmapBundle) bmpNormal,
                                  TBool pushButtonBg, TClass(wxBitmapBundle) bmpPressed,
                                  TClass(wxBitmapBundle) bmpHover,
                                  TClass(wxBitmapBundle) bmpDisabled);
void wxComboCtrl_SetButtonPosition(TSelf(wxComboCtrl) pObject, int width, int height, int side,
                                   int spacingX);
void wxComboCtrl_SetCustomPaintWidth(TSelf(wxComboCtrl) pObject, int width);
TBool wxComboCtrl_SetHint(TSelf(wxComboCtrl) pObject, TClass(wxString) hint);
void wxComboCtrl_SetInsertionPoint(TSelf(wxComboCtrl) pObject, long pos);
void wxComboCtrl_SetInsertionPointEnd(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_SetMainControl(TSelf(wxComboCtrl) pObject, TClass(wxWindow) win);
void wxComboCtrl_SetMargins(TSelf(wxComboCtrl) pObject, int left, int top);
void wxComboCtrl_SetPopupAnchor(TSelf(wxComboCtrl) pObject, int anchorSide);
void wxComboCtrl_SetPopupControl(TSelf(wxComboCtrl) pObject, TClass(wxComboPopup) popup);
void wxComboCtrl_SetPopupExtents(TSelf(wxComboCtrl) pObject, int extLeft, int extRight);
void wxComboCtrl_SetPopupMaxHeight(TSelf(wxComboCtrl) pObject, int height);
void wxComboCtrl_SetPopupMinWidth(TSelf(wxComboCtrl) pObject, int width);
void wxComboCtrl_SetSelection(TSelf(wxComboCtrl) pObject, long from, long toPos);
void wxComboCtrl_SetText(TSelf(wxComboCtrl) pObject, TClass(wxString) value);
void wxComboCtrl_SetTextCtrlStyle(TSelf(wxComboCtrl) pObject, int style);
void wxComboCtrl_SetValue(TSelf(wxComboCtrl) pObject, TClass(wxString) value);
void wxComboCtrl_SetValueByUser(TSelf(wxComboCtrl) pObject, TClass(wxString) value);
TBool wxComboCtrl_ShouldDrawFocus(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_ShowPopup(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_Undo(TSelf(wxComboCtrl) pObject);
void wxComboCtrl_UseAltPopupWindow(TSelf(wxComboCtrl) pObject, TBool enable);

TClassDef(wxConfigBase) TClass(wxConfigBase) wxConfigBase_Get();
void wxConfigBase_Set(TSelf(wxConfigBase) pObject);
// wxConfigBase::Set() is a STATIC that swaps the global current config object and returns
// the previous one (wx/confbase.h:98). wxConfigBase_Set() above declares it as an instance
// method taking no argument, so a caller can neither detach the current config nor reach the
// pointer it returns. This receiver-less declaration is the correct shape: pass a config
// object to make it current. A NULL argument does detach the current config, but that is not
// portable across backends - Rust's class-valued parameters are non-null references - so
// wxConfigBase_DetachCurrent below is the form to use for detaching. The returned pointer is
// the PREVIOUS current config; wxWidgets no longer owns it once it has been swapped out, so
// the caller releases it with wxConfigBase_Delete. TClassOwned is what makes the generated
// TypeScript free function return an owning wrapper instead of a raw Pointer.
TClassOwned(wxConfigBase) wxConfigBase_SetCurrent(TClass(wxConfigBase) config);
// The parameterless form of the same static: detach the current config and hand it back.
// This is the exact port of `delete wxConfig::Set(nullptr)` and needs no nullable argument,
// which Rust's class-valued parameters cannot express.
TClassOwned(wxConfigBase) wxConfigBase_DetachCurrent();

TClassDef(wxcPrintEvent) TBool wxcPrintEvent_GetContinue(TSelf(wxcPrintEvent) pObject);
int wxcPrintEvent_GetEndPage(TSelf(wxcPrintEvent) pObject);
int wxcPrintEvent_GetPage(TSelf(wxcPrintEvent) pObject);
TClass(wxcPrintout) wxcPrintEvent_GetPrintout(TSelf(wxcPrintEvent) pObject);
void wxcPrintEvent_SetContinue(TSelf(wxcPrintEvent) pObject, TBool cont);
void wxcPrintEvent_SetPageLimits(TSelf(wxcPrintEvent) pObject, int startPage, int endPage,
                                 int fromPage, int toPage);

TClassDef(wxcPrintout) TClass(wxcPrintout) wxcPrintout_Create(TClass(wxString) title);
void wxcPrintout_Delete(TSelf(wxcPrintout) pObject);
TClass(wxEvtHandler) wxcPrintout_GetEvtHandler(TSelf(wxcPrintout) pObject);
void wxcPrintout_SetPageLimits(TSelf(wxcPrintout) pObject, int startPage, int endPage, int fromPage,
                               int toPage);

TClassDef(wxCursor) void wxCursor_Delete(TSelf(wxCursor) pObject);

TClassDef(wxDateTime) void wxDateTime_Delete(TSelf(wxDateTime) pObject);

TClassDef(wxDC) void wxDC_GetPixel2(TSelf(wxDC) pObject, int x, int y, TClass(wxColour) col);
double wxDC_GetUserScaleX(TSelf(wxDC) pObject);
double wxDC_GetUserScaleY(TSelf(wxDC) pObject);

// wxArrayVideoModes is `wxBaseArray<wxVideoMode>` (wx/display.h).  It has no wxObject base
// and is only produced by wxDisplay::GetModes(), so it is declared next to wxDisplay.
TClassDef(wxArrayVideoModes) TClass(wxArrayVideoModes) wxArrayVideoModes_Create();
void wxArrayVideoModes_Delete(TSelf(wxArrayVideoModes) pObject);
int wxArrayVideoModes_GetCount(TSelf(wxArrayVideoModes) pObject);
// Handed back as a caller-owned copy so the array can be released independently.
TClassOwned(wxVideoMode) wxArrayVideoModes_Item(TSelf(wxArrayVideoModes) pObject, int index);

TClassDef(wxDisplay) void* wxDisplay_Create(unsigned int index);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDisplay_ChangeMode(TSelf(wxDisplay) pObject, TClass(wxVideoMode) mode);
// Enumerates every mode the display supports (no filter mode), returning a caller-owned
// array.  wxDisplay::GetModes() re-enumerates on each call, so callers must read the
// whole array from one call instead of querying it per index.
TClassOwned(wxArrayVideoModes) wxDisplay_GetModes(TSelf(wxDisplay) pObject);
int wxDisplay_GetDepth(TSelf(wxDisplay) pObject);
TClassOwned(wxSize) wxDisplay_GetRawPPI(TSelf(wxDisplay) pObject);
void wxDisplay_ResetMode(TSelf(wxDisplay) pObject);
void* wxDisplay_CreateFromWindow(TClass(wxWindow) win);
void wxDisplay_Delete(TSelf(wxDisplay) pObject);
void wxDisplay_GetClientArea(TSelf(wxDisplay) pObject, TRectOut(x, y, width, height));
int wxDisplay_GetCount();
TClassOwned(wxVideoMode) wxDisplay_GetCurrentMode(TSelf(wxDisplay) pObject);
int wxDisplay_GetFromPoint(int x, int y);
int wxDisplay_GetFromWindow(TClass(wxWindow) win);
void wxDisplay_GetGeometry(TSelf(wxDisplay) pObject, TRectOut(x, y, width, height));
TClass(wxString) wxDisplay_GetName(TSelf(wxDisplay) pObject);
void wxDisplay_GetPPI(TSelf(wxDisplay) pObject, TSizeOut(width, height));
double wxDisplay_GetScaleFactor(TSelf(wxDisplay) pObject);
TBool wxDisplay_IsOk(TSelf(wxDisplay) pObject);
TBool wxDisplay_IsPrimary(TSelf(wxDisplay) pObject);

TClassDef(wxDragImage) TBool
    wxDragImage_BeginDrag(TSelf(wxDragImage) pObject, int x, int y, TClass(wxWindow) window,
                          TClass(wxWindow) boundingWindow);
TBool wxDragImage_BeginDragFullScreen(TSelf(wxDragImage) pObject, int x_pos, int y_pos,
                                      TClass(wxWindow) window, TBool fullScreen,
                                      TClass(wxRect) rect);
// The C++ overload `BeginDrag(hotspot, window, fullScreen, wxRect* rect = nullptr)`.  `rect`
// bounds the drag on the generic implementation (GTK/macOS/Qt), where a zero-sized wxRect
// makes BeginDrag size its backing bitmap 0x0 and clip the whole drag away; a port that has no
// bounding rectangle must call this rather than pass an empty wxRect.  MSW ignores the
// rectangle either way.
TBool wxDragImage_BeginDragFullScreenDefault(TSelf(wxDragImage) pObject, int x_pos, int y_pos,
                                             TClass(wxWindow) window, TBool fullScreen);
// `x` and `y` are accepted for source compatibility only and are ignored: neither wxDragImage
// constructor takes a hotspot (BeginDrag supplies it).  The cursor is copied, so the caller
// may delete its wxCursor as soon as this returns.
TClass(wxDragImage) wxDragImage_Create(TClass(wxBitmap) image, int x, int y);
TClass(wxDragImage) wxDragImage_CreateWithCursor(TClass(wxBitmap) image, TClass(wxCursor) cursor);
void wxDragImage_Delete(TSelf(wxDragImage) pObject);
TBool wxDragImage_EndDrag(TSelf(wxDragImage) pObject);
TBool wxDragImage_Hide(TSelf(wxDragImage) pObject);
TBool wxDragImage_Move(TSelf(wxDragImage) pObject, int x, int y);
TBool wxDragImage_Show(TSelf(wxDragImage) pObject);

TClassDef(wxEvent) void* wxEvent_GetCallbackUserData(TSelf(wxEvent) pObject);
void wxEvent_SetCallbackUserData(TSelf(wxEvent) pObject, TClass(wxObject) obj);

TClassDef(wxEvtHandler) TClass(wxClosure)
    wxEvtHandler_GetClientClosure(TSelf(wxEvtHandler) pObject);
void wxEvtHandler_SetClientClosure(TSelf(wxEvtHandler) pObject, TClass(wxClosure) closure);

// Phase 5: the <Base>_SetOn spellings the portability matrix resolves an ovh
// row to.  The kwxEvtHandler_* helper functions are declared in the kwxEvtHandler
// block in include/kwx_helper_hooks.h; this one takes the same helper object.
EXPORT void wxEvtHandler_SetOnProcessEvent(TSelf(wxEvtHandler) pObject, void* pFunction);

TClassDef(wxFileConfig) TClass(wxFileConfig) wxFileConfig_Create(TClass(wxInputStream) inp);

TClassDef(wxFileInputStream) TClass(wxFileInputStream)
    wxFileInputStream_Create(TClass(wxString) ofileName);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TInt64 wxFileInputStream_GetLength(TSelf(wxFileInputStream) pObject);
void wxFileInputStream_Delete(TSelf(wxFileInputStream) pObject);
TBool wxFileInputStream_IsOk(TSelf(wxFileInputStream) pObject);

TClassDef(wxFileOutputStream) TClass(wxFileOutputStream)
    wxFileOutputStream_Create(TClass(wxString) ofileName);
void wxFileOutputStream_Delete(TSelf(wxFileOutputStream) pObject);
TBool wxFileOutputStream_IsOk(TSelf(wxFileOutputStream) pObject);

TClassDefExtend(wxStringOutputStream, wxOutputStream) TClass(wxStringOutputStream)
    wxStringOutputStream_Create();
void wxStringOutputStream_Delete(TSelf(wxStringOutputStream) self);
TClass(wxString) wxStringOutputStream_GetString(TSelf(wxStringOutputStream) self);

// wxStringInputStream wraps a wxString copy: parsing layout XML from text that the caller
// already holds needs no file or byte buffer.  The stream owns its copy of the string, so
// the argument may be released as soon as Create() returns.
TClassDefExtend(wxStringInputStream, wxInputStream) TClass(wxStringInputStream)
    wxStringInputStream_Create(TClass(wxString) str);
void wxStringInputStream_Delete(TSelf(wxStringInputStream) self);

TClassDef(wxFrame) void wxFrame_Centre(TSelf(wxFrame) pObject, int orientation);
TClassOwned(wxIcon) wxFrame_GetIcon(TSelf(wxFrame) pObject);
TClass(wxString) wxFrame_GetTitle(TSelf(wxFrame) pObject);
TBool wxFrame_Iconize(TSelf(wxFrame) pObject);
TBool wxFrame_IsFullScreen(TSelf(wxFrame) pObject);
TBool wxFrame_IsIconized(TSelf(wxFrame) pObject);
TBool wxFrame_IsMaximized(TSelf(wxFrame) pObject);
void wxFrame_Maximize(TSelf(wxFrame) pObject);
void wxFrame_SetIcon(TSelf(wxFrame) pObject, TClass(wxIcon) icon);
// Redundant since wxFrame inherits wxNonOwnedWindow_SetShape; kept because dropping an export is
// an ABI break.
TBool wxFrame_SetShape(TSelf(wxFrame) pObject, TClass(wxRegion) region);
void wxFrame_SetTitle(TSelf(wxFrame) pObject, TClass(wxString) text);
TBool wxFrame_ShowFullScreen(TSelf(wxFrame) pObject, TBool show, int style);

TClassDefExtend(wxGCDC, wxDC) TClass(wxGCDC) wxGCDC_Create(TClass(wxWindowDC) dc);
TClass(wxGCDC) wxGCDC_CreateFromMemory(TClass(wxMemoryDC) dc);
TClass(wxGCDC) wxGCDC_CreateFromPrinter(TClass(wxPrinterDC) dc);
// wxGCDC() — the default constructor. Pair it with wxGCDC_SetGraphicsContext to put a
// *chosen* renderer's context into the DC (drawing.cpp:2157-2191); SetGraphicsContext
// deletes the context the DC already held and owns the new one from then on, so the
// caller must not delete the wxGraphicsContext afterwards.
TClass(wxGCDC) wxGCDC_CreateDefault();
void wxGCDC_Delete(TSelf(wxGCDC) pObject);
TClass(wxGraphicsContext) wxGCDC_GetGraphicsContext(TSelf(wxGCDC) pObject);
void wxGCDC_SetGraphicsContext(TSelf(wxGCDC) pObject, TClass(wxGraphicsContext) gc);

TClassDef(wxGenericDirCtrl) TBool
    wxGenericDirCtrl_CollapsePath(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) path);
void wxGenericDirCtrl_CollapseTree(TSelf(wxGenericDirCtrl) pObject);
void* wxGenericDirCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) dir, int x, int y,
                              int width, int height, long style, TClass(wxString) filter,
                              int defaultFilter);
TBool wxGenericDirCtrl_ExpandPath(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) path);
TClass(wxString) wxGenericDirCtrl_GetDefaultPath(TSelf(wxGenericDirCtrl) pObject);
TClass(wxString) wxGenericDirCtrl_GetFilePath(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_GetFilePaths(TSelf(wxGenericDirCtrl) pObject, TClass(wxArrayString) paths);
TClass(wxString) wxGenericDirCtrl_GetFilter(TSelf(wxGenericDirCtrl) pObject);
int wxGenericDirCtrl_GetFilterIndex(TSelf(wxGenericDirCtrl) pObject);
void* wxGenericDirCtrl_GetFilterListCtrl(TSelf(wxGenericDirCtrl) pObject);
TClass(wxString) wxGenericDirCtrl_GetPath(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_GetPaths(TSelf(wxGenericDirCtrl) pObject, TClass(wxArrayString) paths);
void* wxGenericDirCtrl_GetTreeCtrl(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_ReCreateTree(TSelf(wxGenericDirCtrl) pObject);
void wxGenericDirCtrl_SelectPath(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) path,
                                 TBool select);
void wxGenericDirCtrl_SelectPaths(TSelf(wxGenericDirCtrl) pObject, TClass(wxArrayString) paths);
void wxGenericDirCtrl_SetDefaultPath(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) path);
void wxGenericDirCtrl_SetFilter(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) filter);
void wxGenericDirCtrl_SetFilterIndex(TSelf(wxGenericDirCtrl) pObject, int index);
void wxGenericDirCtrl_SetPath(TSelf(wxGenericDirCtrl) pObject, TClass(wxString) path);
// The DIRCTRL_* bits are creation-time style bits; this stores them and rebuilds the tree.
void wxGenericDirCtrl_SetFlags(TSelf(wxGenericDirCtrl) pObject, long flags);
void wxGenericDirCtrl_ShowHidden(TSelf(wxGenericDirCtrl) pObject, TBool show);
void wxGenericDirCtrl_UnselectAll(TSelf(wxGenericDirCtrl) pObject);

TClassDefExtend(wxGenericDragImage, wxObject) TClass(wxGenericDragImage)
    wxGenericDragImage_Create(TClass(wxCursor) cursor);
TBool wxGenericDragImage_DoDrawImage(TSelf(wxGenericDragImage) pObject, TClass(wxDC) dc, int x,
                                     int y);
TClassOwned(wxRect)
    wxGenericDragImage_GetImageRect(TSelf(wxGenericDragImage) pObject, int x_pos, int y_pos);
TBool wxGenericDragImage_UpdateBackingFromWindow(TSelf(wxGenericDragImage) pObject,
                                                 TClass(wxDC) windowDC, TClass(wxMemoryDC) destDC,
                                                 int x, int y, int width, int height, int xdest,
                                                 int ydest, int destWidth, int destHeight);

TClassDef(wxGLCanvas) TClass(wxGLCanvas)
    wxGLCanvas_Create(TClass(wxWindow) parent, int windowID, TIntArrayIn attributes, int x, int y,
                      int width, int height, int style, TClass(wxString) title,
                      TClass(wxPalette) palette);
TBool wxGLCanvas_IsDisplaySupported(TIntArrayIn attributes);
TBool wxGLCanvas_IsExtensionSupported(TClass(wxString) extension);
TBool wxGLCanvas_SetColour(TSelf(wxGLCanvas) pObject, TClass(wxColour) colour);
TBool wxGLCanvas_SetCurrent(TSelf(wxGLCanvas) pObject, TClass(wxGLContext) ctxt);
TBool wxGLCanvas_SwapBuffers(TSelf(wxGLCanvas) pObject);

TClassDef(wxGLContext) TClass(wxGLContext)
    wxGLContext_Create(TClass(wxGLCanvas) win, TClass(wxGLContext) other);
TClass(wxGLContext) wxGLContext_CreateFromNull(TClass(wxGLCanvas) win);
TBool wxGLContext_SetCurrent(TSelf(wxGLContext) pObject, TClass(wxGLCanvas) win);

TClassDefExtend(wxGraphicsBrush, wxGraphicsObject) TClass(wxGraphicsBrush) wxGraphicsBrush_Create();
void wxGraphicsBrush_Delete(TSelf(wxGraphicsBrush) pObject);

TClassDefExtend(wxGraphicsContext,
                wxGraphicsObject) void wxGraphicsContext_Clip(TSelf(wxGraphicsContext) pObject,
                                                              TClass(wxRegion) region);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxGraphicsContext_BeginLayer(TSelf(wxGraphicsContext) pObject, double opacity);
// A wxGraphics* object created from a context or a renderer is caller-owned — release it with
// the matching wxGraphics*_Delete. wxGCDC_GetGraphicsContext stays borrowed (the DC owns it).
TClassOwned(wxGraphicsBitmap)
    wxGraphicsContext_CreateBitmap(TSelf(wxGraphicsContext) pObject, TClass(wxBitmap) bitmap);
TClassOwned(wxGraphicsBitmap)
    wxGraphicsContext_CreateBitmapFromImage(TSelf(wxGraphicsContext) pObject,
                                            TClass(wxImage) image);
TClassOwned(wxGraphicsFont) wxGraphicsContext_CreateFont(TSelf(wxGraphicsContext) pObject,
                                                         TClass(wxFont) font, TClass(wxColour) col);
void* wxGraphicsContext_CreateFromUnknownDC(TClass(wxDC) dc);
TClassOwned(wxGraphicsBrush)
    wxGraphicsContext_CreateLinearGradientBrush(TSelf(wxGraphicsContext) pObject, double x1,
                                                double y1, double x2, double y2,
                                                TClass(wxColour) c1, TClass(wxColour) c2,
                                                TClass(wxGraphicsMatrix) matrix);
TClassOwned(wxGraphicsPen)
    wxGraphicsContext_CreatePen(TSelf(wxGraphicsContext) pObject, TClass(wxPen) pen);
TClassOwned(wxGraphicsPen) wxGraphicsContext_CreatePenFromInfo(TSelf(wxGraphicsContext) pObject,
                                                               TClass(wxGraphicsPenInfo) info);
TClassOwned(wxGraphicsBrush)
    wxGraphicsContext_CreateLinearGradientBrushFromStops(TSelf(wxGraphicsContext) pObject,
                                                         double x1, double y1, double x2, double y2,
                                                         TClass(wxGraphicsGradientStops) stops,
                                                         TClass(wxGraphicsMatrix) matrix);
TClassOwned(wxGraphicsBrush) wxGraphicsContext_CreateRadialGradientBrushFromStops(
    TSelf(wxGraphicsContext) pObject, double startX, double startY, double endX, double endY,
    double radius, TClass(wxGraphicsGradientStops) stops, TClass(wxGraphicsMatrix) matrix);
TClassOwned(wxGraphicsBrush)
    wxGraphicsContext_CreateRadialGradientBrush(TSelf(wxGraphicsContext) pObject, double startX,
                                                double startY, double endX, double endY,
                                                double radius, TClass(wxColour) oColor,
                                                TClass(wxColour) cColor,
                                                TClass(wxGraphicsMatrix) matrix);
TClassOwned(wxGraphicsBitmap)
    wxGraphicsContext_CreateSubBitmap(TSelf(wxGraphicsContext) pObject,
                                      TClass(wxGraphicsBitmap) bitmap, double x, double y, double w,
                                      double h);
void wxGraphicsContext_EndLayer(TSelf(wxGraphicsContext) pObject);
TClassOwned(wxSize) wxGraphicsContext_FromDIP(TSelf(wxGraphicsContext) pObject, TClass(wxSize) sz);
// The int overload of FromDIP — the graphics-context counterpart of wxDC_FromDIP, so a scalar
// DIP conversion needs no throwaway wxSize. FromDIP above stays the wxSize form.
int wxGraphicsContext_FromDIPInt(TSelf(wxGraphicsContext) pObject, int value);
TBool wxGraphicsContext_SetAntialiasMode(TSelf(wxGraphicsContext) pObject, int antialias);
TBool wxGraphicsContext_SetCompositionMode(TSelf(wxGraphicsContext) pObject, int op);
void wxGraphicsContext_ClipByRectangle(TSelf(wxGraphicsContext) pObject, double x, double y,
                                       double width, double height);
void wxGraphicsContext_ConcatTransform(TSelf(wxGraphicsContext) pObject,
                                       TClass(wxGraphicsMatrix) matrix);
TClass(wxGraphicsContext) wxGraphicsContext_Create(TClass(wxWindowDC) dc);
TClassOwned(wxGraphicsMatrix)
    wxGraphicsContext_CreateDefaultMatrix(TSelf(wxGraphicsContext) pObject);
TClass(wxGraphicsContext) wxGraphicsContext_CreateFromMemory(TClass(wxMemoryDC) dc);
TClass(wxGraphicsContext) wxGraphicsContext_CreateFromNative(void* context);
TClass(wxGraphicsContext) wxGraphicsContext_CreateFromNativeWindow(void* window);
TClass(wxGraphicsContext) wxGraphicsContext_CreateFromPrinter(TClass(wxPrinterDC) dc);
TClass(wxGraphicsContext) wxGraphicsContext_CreateFromWindow(TClass(wxWindow) window);
TClassOwned(wxGraphicsMatrix)
    wxGraphicsContext_CreateMatrix(TSelf(wxGraphicsContext) pObject, double a, double b, double c,
                                   double d, double tx, double ty);
TClassOwned(wxGraphicsPath) wxGraphicsContext_CreatePath(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_Delete(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_DrawBitmap(TSelf(wxGraphicsContext) pObject, TClass(wxBitmap) bmp, double x,
                                  double y, double width, double height);
// The wxGraphicsBitmap overload of DrawBitmap, and the only way to draw what
// wxGraphicsContext_CreateBitmap / _CreateSubBitmap return (drawing.cpp:1423,1427).
void wxGraphicsContext_DrawGraphicsBitmap(TSelf(wxGraphicsContext) pObject,
                                          TClass(wxGraphicsBitmap) bmp, double x, double y,
                                          double width, double height);
void wxGraphicsContext_DrawEllipse(TSelf(wxGraphicsContext) pObject, double x, double y,
                                   double width, double height);
void wxGraphicsContext_DrawIcon(TSelf(wxGraphicsContext) pObject, TClass(wxIcon) icon, double x,
                                double y, double width, double height);
void wxGraphicsContext_DrawLines(TSelf(wxGraphicsContext) pObject, size_t count, void* x, void* y,
                                 int fillStyle);
void wxGraphicsContext_DrawPath(TSelf(wxGraphicsContext) pObject, TClass(wxGraphicsPath) path,
                                int fillStyle);
void wxGraphicsContext_DrawRectangle(TSelf(wxGraphicsContext) pObject, double x, double y,
                                     double width, double height);
void wxGraphicsContext_DrawRoundedRectangle(TSelf(wxGraphicsContext) pObject, double x, double y,
                                            double width, double height, double radius);
void wxGraphicsContext_DrawText(TSelf(wxGraphicsContext) pObject, TClass(wxString) str, double x,
                                double y);
void wxGraphicsContext_DrawTextWithAngle(TSelf(wxGraphicsContext) pObject, TClass(wxString) str,
                                         double x, double y, double angle);
void wxGraphicsContext_FillPath(TSelf(wxGraphicsContext) pObject, TClass(wxGraphicsPath) path,
                                int fillStyle);
void* wxGraphicsContext_GetNativeContext(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_GetPartialTextExtents(TSelf(wxGraphicsContext) pObject,
                                             TClass(wxString) text, TDoubleArrayOut widths,
                                             size_t count);
void wxGraphicsContext_GetTextExtent(TSelf(wxGraphicsContext) pObject, TClass(wxString) text,
                                     TDoubleOut width, TDoubleOut height, TDoubleOut descent,
                                     TDoubleOut externalLeading);
void wxGraphicsContext_PopState(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_PushState(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_ResetClip(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_Rotate(TSelf(wxGraphicsContext) pObject, double angle);
void wxGraphicsContext_Scale(TSelf(wxGraphicsContext) pObject, double xScale, double yScale);
void wxGraphicsContext_SetBrush(TSelf(wxGraphicsContext) pObject, TClass(wxBrush) brush);
void wxGraphicsContext_SetFont(TSelf(wxGraphicsContext) pObject, TClass(wxFont) font,
                               TClass(wxColour) colour);
void wxGraphicsContext_SetGraphicsBrush(TSelf(wxGraphicsContext) pObject,
                                        TClass(wxGraphicsBrush) brush);
void wxGraphicsContext_SetGraphicsFont(TSelf(wxGraphicsContext) pObject,
                                       TClass(wxGraphicsFont) font);
void wxGraphicsContext_SetGraphicsPen(TSelf(wxGraphicsContext) pObject, TClass(wxGraphicsPen) pen);
void wxGraphicsContext_SetPen(TSelf(wxGraphicsContext) pObject, TClass(wxPen) pen);
void wxGraphicsContext_SetTransform(TSelf(wxGraphicsContext) pObject,
                                    TClass(wxGraphicsMatrix) matrix);
void wxGraphicsContext_StrokeLine(TSelf(wxGraphicsContext) pObject, double x1, double y1, double x2,
                                  double y2);
void wxGraphicsContext_StrokeLines(TSelf(wxGraphicsContext) pObject, size_t count, void* x, void* y,
                                   int fillStyle);
void wxGraphicsContext_StrokeLinesStartAndEnd(TSelf(wxGraphicsContext) pObject, size_t count,
                                              TClass(wxPoint2DDouble) beginPoints,
                                              TClass(wxPoint2DDouble) endPoints);
void wxGraphicsContext_StrokePath(TSelf(wxGraphicsContext) pObject, TClass(wxGraphicsPath) path);
void wxGraphicsContext_Translate(TSelf(wxGraphicsContext) pObject, double dx, double dy);

TClassDefExtend(wxGraphicsFont, wxGraphicsObject) TClass(wxGraphicsFont) wxGraphicsFont_Create();
void wxGraphicsFont_Delete(TSelf(wxGraphicsFont) pObject);

TClassDefExtend(wxGraphicsMatrix,
                wxGraphicsObject) void wxGraphicsMatrix_Concat(TSelf(wxGraphicsMatrix) pObject,
                                                               TClass(wxGraphicsMatrix) matrix);
TClass(wxGraphicsMatrix) wxGraphicsMatrix_Create();
void wxGraphicsMatrix_Delete(TSelf(wxGraphicsMatrix) pObject);
void wxGraphicsMatrix_Get(TSelf(wxGraphicsMatrix) pObject, TDoubleOut a, TDoubleOut b, TDoubleOut c,
                          TDoubleOut d, TDoubleOut tx, TDoubleOut ty);
void* wxGraphicsMatrix_GetNativeMatrix(TSelf(wxGraphicsMatrix) pObject);
void wxGraphicsMatrix_Invert(TSelf(wxGraphicsMatrix) pObject);
TBool wxGraphicsMatrix_IsEqual(TSelf(wxGraphicsMatrix) pObject, TClass(wxGraphicsMatrix) t);
TBool wxGraphicsMatrix_IsIdentity(TSelf(wxGraphicsMatrix) pObject);
void wxGraphicsMatrix_Rotate(TSelf(wxGraphicsMatrix) pObject, double angle);
void wxGraphicsMatrix_Scale(TSelf(wxGraphicsMatrix) pObject, double xScale, double yScale);
void wxGraphicsMatrix_Set(TSelf(wxGraphicsMatrix) pObject, double a, double b, double c, double d,
                          double tx, double ty);
void wxGraphicsMatrix_TransformDistance(TSelf(wxGraphicsMatrix) pObject, TDoubleInOut dx,
                                        TDoubleInOut dy);
void wxGraphicsMatrix_TransformPoint(TSelf(wxGraphicsMatrix) pObject, TDoubleInOut x,
                                     TDoubleInOut y);
void wxGraphicsMatrix_Translate(TSelf(wxGraphicsMatrix) pObject, double dx, double dy);

TClassDefExtend(wxGraphicsObject, wxObject) TClass(wxGraphicsObject) wxGraphicsObject_Create();
void wxGraphicsObject_Delete(TSelf(wxGraphicsObject) pObject);
TClass(wxGraphicsRenderer) wxGraphicsObject_GetRenderer(TSelf(wxGraphicsObject) pObject);
TBool wxGraphicsObject_IsNull(TSelf(wxGraphicsObject) pObject);

TClassDefExtend(wxGraphicsBitmap, wxGraphicsObject)
    // The factories that produce one (wxGraphicsContext_CreateBitmap / _CreateSubBitmap /
    // _CreateBitmapFromImage) allocate a new wxGraphicsBitmap, so the caller owns it.
    void wxGraphicsBitmap_Delete(TSelf(wxGraphicsBitmap) pObject);

TClassDefExtend(wxGraphicsPath,
                wxGraphicsObject) void wxGraphicsPath_AddArc(TSelf(wxGraphicsPath) pObject,
                                                             double x, double y, double r,
                                                             double startAngle, double endAngle,
                                                             TBool clockwise);
void wxGraphicsPath_AddArcToPoint(TSelf(wxGraphicsPath) pObject, double x1, double y1, double x2,
                                  double y2, double r);
void wxGraphicsPath_AddCircle(TSelf(wxGraphicsPath) pObject, double x, double y, double r);
void wxGraphicsPath_AddCurveToPoint(TSelf(wxGraphicsPath) pObject, double cx1, double cy1,
                                    double cx2, double cy2, double x, double y);
void wxGraphicsPath_AddEllipse(TSelf(wxGraphicsPath) pObject, double x, double y, double width,
                               double height);
void wxGraphicsPath_AddLineToPoint(TSelf(wxGraphicsPath) pObject, double x, double y);
void wxGraphicsPath_AddPath(TSelf(wxGraphicsPath) pObject, TClass(wxGraphicsPath) path);
void wxGraphicsPath_AddQuadCurveToPoint(TSelf(wxGraphicsPath) pObject, double cx, double cy,
                                        double x, double y);
void wxGraphicsPath_AddRectangle(TSelf(wxGraphicsPath) pObject, double x, double y, double width,
                                 double height);
void wxGraphicsPath_AddRoundedRectangle(TSelf(wxGraphicsPath) pObject, double x, double y,
                                        double width, double height, double radius);
void wxGraphicsPath_CloseSubpath(TSelf(wxGraphicsPath) pObject);
void wxGraphicsPath_Contains(TSelf(wxGraphicsPath) pObject, double x, double y, int fillStyle);
void wxGraphicsPath_Delete(TSelf(wxGraphicsPath) pObject);
void wxGraphicsPath_GetBox(TSelf(wxGraphicsPath) pObject, TDoubleOut x, TDoubleOut y,
                           TDoubleOut width, TDoubleOut height);
void wxGraphicsPath_GetCurrentPoint(TSelf(wxGraphicsPath) pObject, TDoubleOut x, TDoubleOut y);
void* wxGraphicsPath_GetNativePath(TSelf(wxGraphicsPath) pObject);
void wxGraphicsPath_MoveToPoint(TSelf(wxGraphicsPath) pObject, double x, double y);
void wxGraphicsPath_Transform(TSelf(wxGraphicsPath) pObject, TClass(wxGraphicsMatrix) matrix);
void wxGraphicsPath_UnGetNativePath(TSelf(wxGraphicsPath) pObject, void* nativePath);

TClassDefExtend(wxGraphicsPen, wxGraphicsObject) TClass(wxGraphicsPen) wxGraphicsPen_Create();
void wxGraphicsPen_Delete(TSelf(wxGraphicsPen) pObject);

TClassDef(wxGraphicsGradientStops) TClass(wxGraphicsGradientStops)
    wxGraphicsGradientStops_Create(TClass(wxColour) startColour, TClass(wxColour) endColour);
void wxGraphicsGradientStops_Add(TSelf(wxGraphicsGradientStops) pObject, TClass(wxColour) colour,
                                 float pos);
size_t wxGraphicsGradientStops_GetCount(TSelf(wxGraphicsGradientStops) pObject);
TClassOwned(wxColour)
    wxGraphicsGradientStops_GetStartColour(TSelf(wxGraphicsGradientStops) pObject);
void wxGraphicsGradientStops_SetStartColour(TSelf(wxGraphicsGradientStops) pObject,
                                            TClass(wxColour) colour);
TClassOwned(wxColour) wxGraphicsGradientStops_GetEndColour(TSelf(wxGraphicsGradientStops) pObject);
void wxGraphicsGradientStops_SetEndColour(TSelf(wxGraphicsGradientStops) pObject,
                                          TClass(wxColour) colour);
void wxGraphicsGradientStops_Delete(TSelf(wxGraphicsGradientStops) pObject);

TClassDef(wxGraphicsPenInfo) TClass(wxGraphicsPenInfo)
    wxGraphicsPenInfo_Create(TClass(wxColour) colour, double width, int style);
TClass(wxGraphicsPenInfo) wxGraphicsPenInfo_CreateDefault();
void wxGraphicsPenInfo_Delete(TSelf(wxGraphicsPenInfo) pObject);
// wxPenInfoBase<wxGraphicsPenInfo> fluent setters (the C++ form returns *this, so void here).
// wxPenJoin/wxPenCap cross as int — see expwxJOIN_*/expwxCAP_* .
void wxGraphicsPenInfo_SetColour(TSelf(wxGraphicsPenInfo) pObject, TClass(wxColour) colour);
void wxGraphicsPenInfo_SetStyle(TSelf(wxGraphicsPenInfo) pObject, int style);
void wxGraphicsPenInfo_SetStipple(TSelf(wxGraphicsPenInfo) pObject, TClass(wxBitmap) stipple);
void wxGraphicsPenInfo_SetDashes(TSelf(wxGraphicsPenInfo) pObject, int nb_dashes, void* dash);
void wxGraphicsPenInfo_SetJoin(TSelf(wxGraphicsPenInfo) pObject, int join);
void wxGraphicsPenInfo_SetCap(TSelf(wxGraphicsPenInfo) pObject, int cap);
void wxGraphicsPenInfo_SetWidth(TSelf(wxGraphicsPenInfo) pObject, double width);
void wxGraphicsPenInfo_SetLinearGradient(TSelf(wxGraphicsPenInfo) pObject, double x1, double y1,
                                         double x2, double y2, TClass(wxColour) c1,
                                         TClass(wxColour) c2);
void wxGraphicsPenInfo_SetLinearGradientStops(TSelf(wxGraphicsPenInfo) pObject, double x1,
                                              double y1, double x2, double y2,
                                              TClass(wxGraphicsGradientStops) stops);
void wxGraphicsPenInfo_SetRadialGradient(TSelf(wxGraphicsPenInfo) pObject, double startX,
                                         double startY, double endX, double endY, double radius,
                                         TClass(wxColour) oColor, TClass(wxColour) cColor);
void wxGraphicsPenInfo_SetRadialGradientStops(TSelf(wxGraphicsPenInfo) pObject, double startX,
                                              double startY, double endX, double endY,
                                              double radius, TClass(wxGraphicsGradientStops) stops);

TClassDefExtend(wxGraphicsRenderer, wxObject) TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContext(TSelf(wxGraphicsRenderer) pObject, TClass(wxWindowDC) dc);
TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContextFromWindow(TSelf(wxGraphicsRenderer) pObject,
                                               TClass(wxWindow) window);
// wxGraphicsRenderer::CreateContext(const wxMemoryDC&) — drawing.cpp:2168, and the route
// for a chosen renderer with a memory or buffered DC. Takes ownership of nothing; the
// returned context is caller-owned and is normally handed to wxGCDC_SetGraphicsContext.
TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContextFromMemory(TSelf(wxGraphicsRenderer) pObject,
                                               TClass(wxMemoryDC) dc);
// wxGraphicsRenderer::CreateContextFromUnknownDC — the DC-type-dispatching route, and
// the only way a *chosen* renderer can drive a metafile, printer or SVG DC: wx 3.3
// declares no CreateContext(const wxMetafileDC&) overload (on MSW wxMetafileDC IS
// wxEnhMetaFileDC, which the enh-metafile overload handles). Returns null for a DC
// type this renderer cannot drive. Caller-owned; normally handed to
// wxGCDC_SetGraphicsContext, which takes ownership.
TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContextFromUnknownDC(TSelf(wxGraphicsRenderer) pObject,
                                                  TClass(wxDC) dc);
TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContextFromNativeContext(TSelf(wxGraphicsRenderer) pObject,
                                                      void* context);
TClassOwned(wxGraphicsContext)
    wxGraphicsRenderer_CreateContextFromNativeWindow(TSelf(wxGraphicsRenderer) pObject,
                                                     void* window);
TClassOwned(wxGraphicsPath) wxGraphicsRenderer_CreatePath(TSelf(wxGraphicsRenderer) pObject);
void wxGraphicsRenderer_Delete(TSelf(wxGraphicsRenderer) pObject);
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetCairoRenderer(TSelf(wxGraphicsRenderer) pObject);
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetDefaultRenderer(TSelf(wxGraphicsRenderer) pObject);
TClass(wxGraphicsRenderer)
    wxGraphicsRenderer_GetDirect2DRenderer(TSelf(wxGraphicsRenderer) pObject);
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetGDIPlusRenderer(TSelf(wxGraphicsRenderer) pObject);
TClass(wxString) wxGraphicsRenderer_GetName(TSelf(wxGraphicsRenderer) pObject);
void wxGraphicsRenderer_GetVersion(TSelf(wxGraphicsRenderer) pObject, TIntOut major, TIntOut minor,
                                   TIntOut micro);
// wxGraphicsRenderer::GetDefaultRenderer() &c. are C++ *static* members, but the declarations
// above carry a TSelf receiver, so every backend makes the caller supply a dummy renderer
// object (the Julia port had to raw-call wxGraphicsRenderer_GetCairoRenderer(C_NULL)). These
// receiverless companions return the borrowed singleton; never delete one.
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetDefault();
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetCairo();
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetGDIPlus();
TClass(wxGraphicsRenderer) wxGraphicsRenderer_GetDirect2D();

TClassDef(wxGridCellTextEnterEditor) TClass(wxGridCellTextEnterEditor)
    wxGridCellTextEnterEditor_Ctor();

// wxHeaderColumn — the abstract per-column descriptor a header control hands out
// (wx/headercol.h:54).  wxHeaderColumnSimple is the concrete implementation the sample
// constructs; the accessors below let a port read any column through the base interface.
//
// There is no constructor and no destructor on purpose: the column is owned by the control
// that appended it, so `Delete` must never be called on this handle.  wxWidgets keeps the
// mutators on the derived wxSettableHeaderColumn (wx/headercol.h:167), and the setters a
// port needs are already exported on wxHeaderColumnSimple.
TClassDef(wxHeaderColumn) int wxHeaderColumn_GetAlignment(TSelf(wxHeaderColumn) pObject);
int wxHeaderColumn_GetFlags(TSelf(wxHeaderColumn) pObject);
int wxHeaderColumn_GetMinWidth(TSelf(wxHeaderColumn) pObject);
TClass(wxString) wxHeaderColumn_GetTitle(TSelf(wxHeaderColumn) pObject);
int wxHeaderColumn_GetWidth(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsHidden(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsReorderable(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsResizeable(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsShown(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsSortable(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsSortKey(TSelf(wxHeaderColumn) pObject);
TBool wxHeaderColumn_IsSortOrderAscending(TSelf(wxHeaderColumn) pObject);

TClassDef(wxHeaderColumnSimple) void* wxHeaderColumnSimple_Create(TClass(wxString) title, int width,
                                                                  int align, int flags);
void* wxHeaderColumnSimple_CreateWithBitmap(TClass(wxBitmapBundle) bitmap, int width, int align,
                                            int flags);
void wxHeaderColumnSimple_Delete(TSelf(wxHeaderColumnSimple) pObject);
int wxHeaderColumnSimple_GetAlignment(TSelf(wxHeaderColumnSimple) pObject);
int wxHeaderColumnSimple_GetFlags(TSelf(wxHeaderColumnSimple) pObject);
int wxHeaderColumnSimple_GetMinWidth(TSelf(wxHeaderColumnSimple) pObject);
TClass(wxString) wxHeaderColumnSimple_GetTitle(TSelf(wxHeaderColumnSimple) pObject);
int wxHeaderColumnSimple_GetWidth(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsSortKey(TSelf(wxHeaderColumnSimple) pObject);
TBool wxHeaderColumnSimple_IsSortOrderAscending(TSelf(wxHeaderColumnSimple) pObject);
void wxHeaderColumnSimple_SetAlignment(TSelf(wxHeaderColumnSimple) pObject, int align);
void wxHeaderColumnSimple_SetBitmap(TSelf(wxHeaderColumnSimple) pObject,
                                    TClass(wxBitmapBundle) bitmap);
void wxHeaderColumnSimple_SetFlags(TSelf(wxHeaderColumnSimple) pObject, int flags);
void wxHeaderColumnSimple_SetMinWidth(TSelf(wxHeaderColumnSimple) pObject, int minWidth);
void wxHeaderColumnSimple_SetSortOrder(TSelf(wxHeaderColumnSimple) pObject, TBool ascending);
void wxHeaderColumnSimple_SetTitle(TSelf(wxHeaderColumnSimple) pObject, TClass(wxString) title);
void wxHeaderColumnSimple_SetWidth(TSelf(wxHeaderColumnSimple) pObject, int width);

TClassDefExtend(wxHeaderCtrl, wxControl) unsigned int wxHeaderCtrl_GetColumnAt(TSelf(wxHeaderCtrl)
                                                                                   pObject,
                                                                               unsigned int pos);
unsigned int wxHeaderCtrl_GetColumnCount(TSelf(wxHeaderCtrl) pObject);
unsigned int wxHeaderCtrl_GetColumnPos(TSelf(wxHeaderCtrl) pObject, unsigned int idx);
TBool wxHeaderCtrl_IsEmpty(TSelf(wxHeaderCtrl) pObject);
void wxHeaderCtrl_MoveColumnInOrderArray(TSelf(wxHeaderCtrl) pObject, unsigned int idx,
                                         unsigned int pos);
void wxHeaderCtrl_ResetColumnsOrder(TSelf(wxHeaderCtrl) pObject);
void wxHeaderCtrl_SetColumnCount(TSelf(wxHeaderCtrl) pObject, unsigned int count);
void wxHeaderCtrl_UpdateColumn(TSelf(wxHeaderCtrl) pObject, unsigned int idx);
// wxHeaderCtrlBase::GetColumn() is protected in wx 3.3 (wx/headerctrl.h:182) and has no
// public accessor, so a port keeps its own wxHeaderColumnSimple objects and re-appends them
// with DeleteAllColumns/AppendColumn (both bound) to read-modify-replace a column.

TClassDefExtend(wxHeaderCtrlSimple, wxHeaderCtrl) void wxHeaderCtrlSimple_AppendColumn(
    TSelf(wxHeaderCtrlSimple) pObject, TClass(wxHeaderColumnSimple) col);
void* wxHeaderCtrlSimple_Create(TClass(wxWindow) parent, int id, int x, int y, int width,
                                int height, long style);
void wxHeaderCtrlSimple_DeleteColumn(TSelf(wxHeaderCtrlSimple) pObject, unsigned int idx);
void wxHeaderCtrlSimple_HideColumn(TSelf(wxHeaderCtrlSimple) pObject, unsigned int idx);
void wxHeaderCtrlSimple_InsertColumn(TSelf(wxHeaderCtrlSimple) pObject,
                                     TClass(wxHeaderColumnSimple) col, unsigned int idx);
void wxHeaderCtrlSimple_RemoveSortIndicator(TSelf(wxHeaderCtrlSimple) pObject);
// wxHeaderCtrlSimple has no public AddColumn/SetColumn; SetColumn re-creates the slot at idx.
void wxHeaderCtrlSimple_AddColumn(TSelf(wxHeaderCtrlSimple) pObject,
                                  TClass(wxHeaderColumnSimple) col);
void wxHeaderCtrlSimple_SetColumn(TSelf(wxHeaderCtrlSimple) pObject, unsigned int idx,
                                  TClass(wxHeaderColumnSimple) col);
void wxHeaderCtrlSimple_ShowColumn(TSelf(wxHeaderCtrlSimple) pObject, unsigned int idx, TBool show);
void wxHeaderCtrlSimple_ShowSortIndicator(TSelf(wxHeaderCtrlSimple) pObject, unsigned int idx,
                                          TBool ascending);

// wxHScrolledWindow derives from wxPanel plus wxVarHScrollHelper
// (wx/vscroll.h:669-670).  wxVarHScrollHelper is a mixin, so the one base kwxgen
// can record is wxPanel; the var-scroll members are therefore declared
// explicitly on this block and are NOT inherited through the mixin.
TClassDefExtend(wxHScrolledWindow, wxPanel) TBool
    wxHScrolledWindow_Create(TSelf(wxHScrolledWindow) pObject, TClass(wxWindow) parent, int id,
                             int x, int y, int width, int height, long style,
                             TClass(wxString) name);
size_t wxHScrolledWindow_GetColumnCount(TSelf(wxHScrolledWindow) pObject);
size_t wxHScrolledWindow_GetVisibleColumnsBegin(TSelf(wxHScrolledWindow) pObject);
size_t wxHScrolledWindow_GetVisibleColumnsEnd(TSelf(wxHScrolledWindow) pObject);
TBool wxHScrolledWindow_IsColumnVisible(TSelf(wxHScrolledWindow) pObject, size_t column);
void wxHScrolledWindow_RefreshColumn(TSelf(wxHScrolledWindow) pObject, size_t column);
void wxHScrolledWindow_RefreshColumns(TSelf(wxHScrolledWindow) pObject, size_t from, size_t toPos);
TBool wxHScrolledWindow_ScrollColumnPages(TSelf(wxHScrolledWindow) pObject, int pages);
TBool wxHScrolledWindow_ScrollColumns(TSelf(wxHScrolledWindow) pObject, int columns);
TBool wxHScrolledWindow_ScrollToColumn(TSelf(wxHScrolledWindow) pObject, size_t column);
void wxHScrolledWindow_SetColumnCount(TSelf(wxHScrolledWindow) pObject, size_t columnCount);

// wx/vscroll.h:418 leaves OnGetColumnWidth() pure virtual: see the wxVScrolledWindow
// note below; the callback must be installed before SetColumnCount().
EXPORT TClass(wxHScrolledWindow)
    wxHScrolledWindow_CreateWithHooks(void* pObject, TClass(wxWindow) parent, int id,
                                      TRect(x, y, width, height), long style);
EXPORT void wxHScrolledWindow_SetOnOnGetColumnWidth(TSelf(wxHScrolledWindow) pObject,
                                                    void* pFunction);
EXPORT void wxHScrolledWindow_SetOnOnGetColumnWidthWithData(TSelf(wxHScrolledWindow) pObject,
                                                            void* pFunction, void* data);
EXPORT void wxHScrolledWindow_SetOnGetColumnWidthResult(TSelf(wxHScrolledWindow) pObject,
                                                        int result);
EXPORT unsigned int wxHScrolledWindow_GetPendingColumn(TSelf(wxHScrolledWindow) pObject);
size_t wxHScrolledWindow_GetVisibleBegin(TSelf(wxHScrolledWindow) pObject);
size_t wxHScrolledWindow_GetVisibleEnd(TSelf(wxHScrolledWindow) pObject);

TClassDef(wxHtmlWindow) TBool
    wxHtmlWindow_AppendToPage(TSelf(wxHtmlWindow) pObject, TClass(wxString) source);
TClass(wxHtmlWindow) wxHtmlWindow_Create(TClass(wxWindow) parent, int id, int x, int y, int width,
                                         int height, long style, TClass(wxString) name);
TClass(wxHtmlContainerCell) wxHtmlWindow_GetInternalRepresentation(TSelf(wxHtmlWindow) pObject);
TClass(wxString) wxHtmlWindow_GetOpenedAnchor(TSelf(wxHtmlWindow) pObject);
TClass(wxString) wxHtmlWindow_GetOpenedPage(TSelf(wxHtmlWindow) pObject);
TClass(wxString) wxHtmlWindow_GetOpenedPageTitle(TSelf(wxHtmlWindow) pObject);
TClass(wxFrame) wxHtmlWindow_GetRelatedFrame(TSelf(wxHtmlWindow) pObject);
TBool wxHtmlWindow_HistoryBack(TSelf(wxHtmlWindow) pObject);
TBool wxHtmlWindow_HistoryCanBack(TSelf(wxHtmlWindow) pObject);
TBool wxHtmlWindow_HistoryCanForward(TSelf(wxHtmlWindow) pObject);
void wxHtmlWindow_HistoryClear(TSelf(wxHtmlWindow) pObject);
TBool wxHtmlWindow_HistoryForward(TSelf(wxHtmlWindow) pObject);
TBool wxHtmlWindow_LoadPage(TSelf(wxHtmlWindow) pObject, TClass(wxString) location);
void wxHtmlWindow_ReadCustomization(TSelf(wxHtmlWindow) pObject, TClass(wxConfigBase) cfg,
                                    TClass(wxString) path);
void wxHtmlWindow_SetBorders(TSelf(wxHtmlWindow) pObject, int borders);
void wxHtmlWindow_SetFonts(TSelf(wxHtmlWindow) pObject, TClass(wxString) normal_face,
                           TClass(wxString) fixed_face, TIntArrayIn sizes);
int wxHtmlWindow_SetPage(TSelf(wxHtmlWindow) pObject, TClass(wxString) source);
void wxHtmlWindow_SetRelatedFrame(TSelf(wxHtmlWindow) pObject, TClass(wxFrame) frame,
                                  TClass(wxString) format);
void wxHtmlWindow_SetRelatedStatusBar(TSelf(wxHtmlWindow) pObject, int bar);
void wxHtmlWindow_WriteCustomization(TSelf(wxHtmlWindow) pObject, TClass(wxConfigBase) cfg,
                                     TClass(wxString) path);

// wxHVScrolledWindow derives from wxPanel plus wxVarHVScrollHelper
// (wx/vscroll.h:730-731).  wxVarHVScrollHelper is a mixin, so the one base
// kwxgen can record is wxPanel; the var-scroll members are therefore declared
// explicitly on this block and are NOT inherited through the mixin.
TClassDefExtend(wxHVScrolledWindow, wxPanel) TBool
    wxHVScrolledWindow_Create(TSelf(wxHVScrolledWindow) pObject, TClass(wxWindow) parent, int id,
                              int x, int y, int width, int height, long style,
                              TClass(wxString) name);
void wxHVScrolledWindow_RefreshRowColumn(TSelf(wxHVScrolledWindow) pObject, size_t row,
                                         size_t column);
void wxHVScrolledWindow_RefreshRowsColumns(TSelf(wxHVScrolledWindow) pObject, size_t fromRow,
                                           size_t toRow, size_t fromCol, size_t toCol);
TBool wxHVScrolledWindow_ScrollToRowColumn(TSelf(wxHVScrolledWindow) pObject, size_t row,
                                           size_t column);

// Both size virtuals are pure (wx/vscroll.h:338, :418); this factory answers both.
EXPORT TClass(wxHVScrolledWindow)
    wxHVScrolledWindow_CreateWithHooks(void* pObject, TClass(wxWindow) parent, int id,
                                       TRect(x, y, width, height), long style);
EXPORT void wxHVScrolledWindow_SetOnOnGetRowHeight(TSelf(wxHVScrolledWindow) pObject,
                                                   void* pFunction);
EXPORT void wxHVScrolledWindow_SetOnOnGetRowHeightWithData(TSelf(wxHVScrolledWindow) pObject,
                                                           void* pFunction, void* data);
EXPORT void wxHVScrolledWindow_SetOnGetRowHeightResult(TSelf(wxHVScrolledWindow) pObject,
                                                       int result);
EXPORT unsigned int wxHVScrolledWindow_GetPendingRow(TSelf(wxHVScrolledWindow) pObject);
EXPORT void wxHVScrolledWindow_SetOnOnGetColumnWidth(TSelf(wxHVScrolledWindow) pObject,
                                                     void* pFunction);
EXPORT void wxHVScrolledWindow_SetOnOnGetColumnWidthWithData(TSelf(wxHVScrolledWindow) pObject,
                                                             void* pFunction, void* data);
EXPORT void wxHVScrolledWindow_SetOnGetColumnWidthResult(TSelf(wxHVScrolledWindow) pObject,
                                                         int result);
EXPORT unsigned int wxHVScrolledWindow_GetPendingColumn(TSelf(wxHVScrolledWindow) pObject);

// wxVarHVScrollHelper inherits wxVarVScrollHelper and wxVarHScrollHelper
// non-virtually (wx/vscroll.h:451-452), so GetVisibleBegin, GetVisibleEnd,
// IsVisible, RefreshAll, EnablePhysicalScrolling and EstimateTotalSize are
// ambiguous here and are deliberately not declared.
void wxHVScrolledWindow_SetRowColumnCount(TSelf(wxHVScrolledWindow) pObject, size_t rowCount,
                                          size_t columnCount);
void wxHVScrolledWindow_SetRowCount(TSelf(wxHVScrolledWindow) pObject, size_t rowCount);
void wxHVScrolledWindow_SetColumnCount(TSelf(wxHVScrolledWindow) pObject, size_t columnCount);
size_t wxHVScrolledWindow_GetRowCount(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetColumnCount(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetVisibleRowsBegin(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetVisibleRowsEnd(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetVisibleColumnsBegin(TSelf(wxHVScrolledWindow) pObject);
size_t wxHVScrolledWindow_GetVisibleColumnsEnd(TSelf(wxHVScrolledWindow) pObject);
TBool wxHVScrolledWindow_IsRowVisible(TSelf(wxHVScrolledWindow) pObject, size_t row);
TBool wxHVScrolledWindow_IsColumnVisible(TSelf(wxHVScrolledWindow) pObject, size_t column);
void wxHVScrolledWindow_RefreshRow(TSelf(wxHVScrolledWindow) pObject, size_t row);
void wxHVScrolledWindow_RefreshColumn(TSelf(wxHVScrolledWindow) pObject, size_t column);
TBool wxHVScrolledWindow_ScrollRows(TSelf(wxHVScrolledWindow) pObject, int rows);
TBool wxHVScrolledWindow_ScrollColumns(TSelf(wxHVScrolledWindow) pObject, int columns);
TBool wxHVScrolledWindow_ScrollToRow(TSelf(wxHVScrolledWindow) pObject, size_t row);
TBool wxHVScrolledWindow_ScrollToColumn(TSelf(wxHVScrolledWindow) pObject, size_t column);

TClassDefExtend(wxHyperlinkCtrl, wxControl) TClass(wxHyperlinkCtrl)
    wxHyperlinkCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                           TClass(wxString) url, int x, int y, int width, int height, int style);
TClassOwned(wxColour) wxHyperlinkCtrl_GetHoverColour(TSelf(wxHyperlinkCtrl) pObject);
TClassOwned(wxColour) wxHyperlinkCtrl_GetNormalColour(TSelf(wxHyperlinkCtrl) pObject);
TClass(wxString) wxHyperlinkCtrl_GetURL(TSelf(wxHyperlinkCtrl) pObject);
TBool wxHyperlinkCtrl_GetVisited(TSelf(wxHyperlinkCtrl) pObject);
TClassOwned(wxColour) wxHyperlinkCtrl_GetVisitedColour(TSelf(wxHyperlinkCtrl) pObject);
void wxHyperlinkCtrl_SetHoverColour(TSelf(wxHyperlinkCtrl) pObject, TClass(wxColour) colour);
void wxHyperlinkCtrl_SetNormalColour(TSelf(wxHyperlinkCtrl) pObject, TClass(wxColour) colour);
void wxHyperlinkCtrl_SetURL(TSelf(wxHyperlinkCtrl) pObject, TClass(wxString) url);
void wxHyperlinkCtrl_SetVisited(TSelf(wxHyperlinkCtrl) pObject, TBool visited);
void wxHyperlinkCtrl_SetVisitedColour(TSelf(wxHyperlinkCtrl) pObject, TClass(wxColour) colour);

TClassDef(wxImage) TClass(wxImage)
    wxImage_CreateFromDataEx(int width, int height, void* data, TBool isStaticData);
void wxImage_Delete(TSelf(wxImage) pObject);

TClassDef(wxInputSink) TClass(wxInputSink)
    wxInputSink_Create(TClass(wxInputStream) input, TClass(wxEvtHandler) evtHandler, int bufferLen);
int wxInputSink_GetId(TSelf(wxInputSink) pObject);
void wxInputSink_Start(TSelf(wxInputSink) pObject);

TClassDef(wxInputSinkEvent) int wxInputSinkEvent_LastError(TSelf(wxInputSinkEvent) pObject);
TString wxInputSinkEvent_LastInput(TSelf(wxInputSinkEvent) pObject);
int wxInputSinkEvent_LastRead(TSelf(wxInputSinkEvent) pObject);

TClassDef(wxInputStream) TBool wxInputStream_CanRead(TSelf(wxInputStream) pObject);

TClassDefExtend(wxIPaddress, wxSockAddress) TBool
    wxIPaddress_AnyAddress(TSelf(wxIPaddress) pObject);
TClass(wxString) wxIPaddress_Hostname(TSelf(wxIPaddress) pObject);
TBool wxIPaddress_HostnameSet(TSelf(wxIPaddress) pObject, TClass(wxString) hostname);
TClass(wxString) wxIPaddress_IPAddress(TSelf(wxIPaddress) pObject);
TBool wxIPaddress_IsLocalHost(TSelf(wxIPaddress) pObject);
TBool wxIPaddress_LocalHost(TSelf(wxIPaddress) pObject);
unsigned short wxIPaddress_Service(TSelf(wxIPaddress) pObject);
TBool wxIPaddress_ServiceSet(TSelf(wxIPaddress) pObject, TClass(wxString) service);
TBool wxIPaddress_ServiceSetPort(TSelf(wxIPaddress) pObject, unsigned short service);

TClassDefExtend(wxIPV4address, wxSockAddress) TClass(wxIPV4address) wxIPV4address_Create();
void wxIPV4address_Delete(TSelf(wxIPV4address) pObject);

TClassDef(wxListCtrl) void wxListCtrl_AssignImageList(TSelf(wxListCtrl) pObject,
                                                      TClass(wxImageList) images, int which);
void wxListCtrl_GetColumn2(TSelf(wxListCtrl) pObject, int col, TClass(wxListItem) item);
void wxListCtrl_GetItem2(TSelf(wxListCtrl) pObject, TClass(wxListItem) info);
TClassOwned(wxPoint) wxListCtrl_GetItemPosition2(TSelf(wxListCtrl) pObject, int item);
void wxListCtrl_RefreshItems(TSelf(wxListCtrl) pObject, long from, long toPos);
TBool wxListCtrl_SortItems2(TSelf(wxListCtrl) pObject, TClass(wxClosure) closure);

TClassDef(wxListEvent) int wxListEvent_GetCacheFrom(TSelf(wxListEvent) pObject);
int wxListEvent_GetCacheTo(TSelf(wxListEvent) pObject);

TClassDefExtend(wxMediaCtrl, wxControl) TClass(wxMediaCtrl)
    wxMediaCtrl_Create(void* parent, int id, TClass(wxString) fileName, int x, int y, int width,
                       int height, long style, TClass(wxString) szBackend, TClass(wxString) name);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxMediaCtrl_GetDownloadProgress(TSelf(wxMediaCtrl) pObject);
int wxMediaCtrl_GetDownloadTotal(TSelf(wxMediaCtrl) pObject);
void wxMediaCtrl_Delete(TSelf(wxMediaCtrl) pObject);
TClassOwned(wxSize) wxMediaCtrl_GetBestSize(TSelf(wxMediaCtrl) pObject);
double wxMediaCtrl_GetPlaybackRate(TSelf(wxMediaCtrl) pObject);
int wxMediaCtrl_GetState(TSelf(wxMediaCtrl) pObject);
double wxMediaCtrl_GetVolume(TSelf(wxMediaCtrl) pObject);
TInt64 wxMediaCtrl_Length(TSelf(wxMediaCtrl) pObject);
TBool wxMediaCtrl_Load(TSelf(wxMediaCtrl) pObject, TClass(wxString) fileName);
TBool wxMediaCtrl_LoadURI(TSelf(wxMediaCtrl) pObject, TClass(wxString) uri);
TBool wxMediaCtrl_LoadURIWithProxy(TSelf(wxMediaCtrl) pObject, TClass(wxString) uri,
                                   TClass(wxString) proxy);
TBool wxMediaCtrl_Pause(TSelf(wxMediaCtrl) pObject);
TBool wxMediaCtrl_Play(TSelf(wxMediaCtrl) pObject);
TInt64 wxMediaCtrl_Seek(TSelf(wxMediaCtrl) pObject, TInt64 offsetWhere, int mode);
TBool wxMediaCtrl_SetPlaybackRate(TSelf(wxMediaCtrl) pObject, double dRate);
TBool wxMediaCtrl_SetVolume(TSelf(wxMediaCtrl) pObject, double dVolume);
TBool wxMediaCtrl_ShowPlayerControls(TSelf(wxMediaCtrl) pObject, int flags);
TBool wxMediaCtrl_Stop(TSelf(wxMediaCtrl) pObject);
TInt64 wxMediaCtrl_Tell(TSelf(wxMediaCtrl) pObject);

TClassDef(wxMemoryInputStream) TClass(wxMemoryInputStream)
    wxMemoryInputStream_Create(void* data, int len);
void wxMemoryInputStream_Delete(TSelf(wxMemoryInputStream) pObject);

TClassDef(wxMenu) TClass(wxMenuBar) wxMenu_GetMenuBar(TSelf(wxMenu) pObject);

TClassDef(wxMenuBar) TClass(wxFrame) wxMenuBar_GetFrame(TSelf(wxMenuBar) pObject);

TClassDef(wxMenuItem) TClass(wxMenuItem)
    wxMenuItem_CreateEx(int id, TClass(wxString) text, TClass(wxString) helpstr, int itemkind,
                        TClass(wxMenu) submenu);
TClass(wxMenuItem)
    wxMenuItem_CreateExWithParent(TClass(wxMenu) parentMenu, int id, TClass(wxString) text,
                                  TClass(wxString) helpstr, int itemkind, TClass(wxMenu) subMenu);
TClass(wxMenuItem) wxMenuItem_CreateSeparator();

TClassDef(wxMouseEvent) int wxMouseEvent_GetButton(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetWheelDelta(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetWheelRotation(TSelf(wxMouseEvent) pObject);

TClassDef(wxNotebook) void wxNotebook_AssignImageList(TSelf(wxNotebook) pObject,
                                                      TClass(wxImageList) imageList);

TClassDefExtend(wxNotificationMessage, wxEvtHandler) TBool
    wxNotificationMessage_AddAction(TSelf(wxNotificationMessage) pObject, int actionid,
                                    TClass(wxString) label);
TBool wxNotificationMessage_Close(TSelf(wxNotificationMessage) pObject);
TClass(wxNotificationMessage)
    wxNotificationMessage_Create(TClass(wxString) title, TClass(wxString) message,
                                 TClass(wxWindow) parent, int flags);
void wxNotificationMessage_Delete(TSelf(wxNotificationMessage) pObject);
TBool wxNotificationMessage_MSWUseToasts(TClass(wxString) shortcutPath, TClass(wxString) appId);
void wxNotificationMessage_SetFlags(TSelf(wxNotificationMessage) pObject, int flags);
void wxNotificationMessage_SetIcon(TSelf(wxNotificationMessage) pObject, TClass(wxIcon) icon);
void wxNotificationMessage_SetIconBitmap(TSelf(wxNotificationMessage) pObject,
                                         TClass(wxBitmap) icon);
void wxNotificationMessage_SetMessage(TSelf(wxNotificationMessage) pObject,
                                      TClass(wxString) message);
void wxNotificationMessage_SetParent(TSelf(wxNotificationMessage) pObject, TClass(wxWindow) parent);
void wxNotificationMessage_SetTitle(TSelf(wxNotificationMessage) pObject, TClass(wxString) title);
TBool wxNotificationMessage_Show(TSelf(wxNotificationMessage) pObject, int timeout);
TBool wxNotificationMessage_UseTaskBarIcon(TClass(wxTaskBarIcon) icon);

TClassDefExtend(wxGenericNotificationMessage, wxNotificationMessage)
    TClass(wxGenericNotificationMessage)
        wxGenericNotificationMessage_Create(TClass(wxString) title, TClass(wxString) message,
                                            TClass(wxWindow) parent);

TClassDef(wxObject) void wxObject_Delete(TSelf(wxObject) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxObject_IsSameAs(TSelf(wxObject) pObject, TClass(wxObject) o);
TClass(wxClassInfo) wxObject_GetClassInfo(TSelf(wxObject) pObject);
// wxObject::UnShare() detaches a copy-on-write object from its shared reference data.  Every
// wxObject-derived class inherits the declaration, so one export on the root covers them all
// (the derived blocks do not repeat it).
void wxObject_UnShare(TSelf(wxObject) pObject);
TClass(wxClosure) wxObject_GetClientClosure(TSelf(wxObject) pObject);
TBool wxObject_IsKindOf(TSelf(wxObject) pObject, TClass(wxClassInfo) classInfo);
TBool wxObject_IsScrolledWindow(TSelf(wxObject) pObject);
// Runtime class test by name.  wxObject_IsKindOf takes a wxClassInfo*, which a binding
// cannot obtain from a class name; this mirrors wxEvent_IsOfClass so every backend can
// perform wxDynamicCast-style checks (e.g. "wxRichTextImage", "wxRichTextTable").
TBool wxObject_IsOfClass(TSelf(wxObject) pObject, TString className);
void wxObject_SetClientClosure(TSelf(wxObject) pObject, TClass(wxClosure) closure);
// Phase 5: alias for kwxObject_SetOnGetClassInfo
// (include/kwx_helper_hooks.h).  Declared here because wxObject already owns
// this block; a second block header would rewrite its hierarchy.
EXPORT void wxObject_SetOnGetClassInfo(TSelf(wxObject) pObject, void* pFunction);

TClassDefExtend(wxOwnerDrawnComboBox,
                wxComboCtrl) int wxOwnerDrawnComboBox_Append(TSelf(wxOwnerDrawnComboBox) pObject,
                                                             TClass(wxString) item);
int wxOwnerDrawnComboBox_AppendWithClientData(TSelf(wxOwnerDrawnComboBox) pObject,
                                              TClass(wxString) item, void* clientData);
// Append with a wxClientData object; the combo takes ownership of it from then on.
int wxOwnerDrawnComboBox_AppendWithClientObject(TSelf(wxOwnerDrawnComboBox) pObject,
                                                TClass(wxString) item,
                                                TClass(wxClientData) clientObject);
void wxOwnerDrawnComboBox_Clear(TSelf(wxOwnerDrawnComboBox) pObject);
void* wxOwnerDrawnComboBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) value, int x,
                                  int y, int width, int height, long style);
void* wxOwnerDrawnComboBox_CreateWithChoices(TClass(wxWindow) parent, int id,
                                             TClass(wxString) value, int x, int y, int width,
                                             int height, TArrayString(count, choices), long style);
void wxOwnerDrawnComboBox_Delete(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index);
int wxOwnerDrawnComboBox_FindString(TSelf(wxOwnerDrawnComboBox) pObject, TClass(wxString) str,
                                    TBool caseSensitive);
TClass(wxClientData)
    wxOwnerDrawnComboBox_GetClientData(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index);
// Borrowed object: the combo keeps ownership of the returned client data.
TClass(wxClientData)
    wxOwnerDrawnComboBox_GetClientObject(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index);
unsigned int wxOwnerDrawnComboBox_GetCount(TSelf(wxOwnerDrawnComboBox) pObject);
int wxOwnerDrawnComboBox_GetSelection(TSelf(wxOwnerDrawnComboBox) pObject);
TClass(wxString)
    wxOwnerDrawnComboBox_GetString(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index);
TClass(wxString) wxOwnerDrawnComboBox_GetStringSelection(TSelf(wxOwnerDrawnComboBox) pObject);
TBool wxOwnerDrawnComboBox_HasClientObjectData(TSelf(wxOwnerDrawnComboBox) pObject);
int wxOwnerDrawnComboBox_Insert(TSelf(wxOwnerDrawnComboBox) pObject, TClass(wxString) item,
                                unsigned int pos);
int wxOwnerDrawnComboBox_InsertWithClientData(TSelf(wxOwnerDrawnComboBox) pObject,
                                              TClass(wxString) item, unsigned int pos,
                                              void* clientData);
TBool wxOwnerDrawnComboBox_IsListEmpty(TSelf(wxOwnerDrawnComboBox) pObject);
TBool wxOwnerDrawnComboBox_IsTextEmpty(TSelf(wxOwnerDrawnComboBox) pObject);
void wxOwnerDrawnComboBox_SetClientData(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index,
                                        void* data);
void wxOwnerDrawnComboBox_SetClientObject(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index,
                                          TClass(wxClientData) data);
void wxOwnerDrawnComboBox_SetSelection(TSelf(wxOwnerDrawnComboBox) pObject, int index);
void wxOwnerDrawnComboBox_SetString(TSelf(wxOwnerDrawnComboBox) pObject, unsigned int index,
                                    TClass(wxString) str);
void wxOwnerDrawnComboBox_SetStringSelection(TSelf(wxOwnerDrawnComboBox) pObject,
                                             TClass(wxString) str);

TClassDef(wxPanel) void* wxPanel_GetDefaultItem(void* pObject);
void wxPanel_SetDefaultItem(void* pObject, void* btn);

TClassDef(wxPopupTransientWindow) void* wxPopupTransientWindow_Create(TClass(wxWindow) parent,
                                                                      int flags);
void wxPopupTransientWindow_Dismiss(TSelf(wxPopupTransientWindow) pObject);
void wxPopupTransientWindow_Popup(TSelf(wxPopupTransientWindow) pObject, TClass(wxWindow) focus);

TClassDef(wxPopupWindow) void* wxPopupWindow_Create(TClass(wxWindow) parent, int flags);
TBool wxPopupWindow_Create2(TSelf(wxPopupWindow) pObject, TClass(wxWindow) parent, int flags);
void wxPopupWindow_Position(TSelf(wxPopupWindow) pObject, int ptOriginX, int ptOriginY, int sizeW,
                            int sizeH);

TClassDef(wxPreviewFrame) TClass(wxPreviewFrame)
    wxPreviewFrame_Create(TClass(wxPrintPreview) preview, TClass(wxFrame) parent,
                          TClass(wxString) title, int x, int y, int width, int height, int style,
                          TClass(wxString) name);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxPreviewFrame_InitializeWithModality(TSelf(wxPreviewFrame) pObject, int kind);
void wxPreviewFrame_Delete(TSelf(wxPreviewFrame) pObject);
void wxPreviewFrame_Initialize(TSelf(wxPreviewFrame) pObject);

TClassDef(wxPrintout) void* wxPrintout_GetDC(void* pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxPrintout_FitThisSizeToPageMargins(TSelf(wxPrintout) pObject, TClass(wxSize) imageSize,
                                         TClass(wxPageSetupDialogData) pageSetupData);
TClassOwned(wxRect)
    wxPrintout_GetLogicalPageMarginsRect(TSelf(wxPrintout) pObject,
                                         TClass(wxPageSetupDialogData) pageSetupData);
void wxPrintout_MapScreenSizeToPage(TSelf(wxPrintout) pObject);
void wxPrintout_OffsetLogicalOrigin(TSelf(wxPrintout) pObject, int xoff, int yoff);
void wxPrintout_GetPageSizeMM(void* pObject, TSizeOut(width, height));
void wxPrintout_GetPageSizePixels(void* pObject, TSizeOut(width, height));
void wxPrintout_GetPPIPrinter(void* pObject, TPointOut(x, y));
void wxPrintout_GetPPIScreen(void* pObject, TPointOut(x, y));
TClass(wxString) wxPrintout_GetTitle(void* pObject);
TBool wxPrintout_IsPreview(TSelf(wxPrintout) pObject);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// The sample overrides OnBeginDocument and calls wxPrintout::OnBeginDocument.
// Qualified, so the kwxPrintout override (which also runs the callback) is bypassed.
TBool wxPrintout_OnBeginDocument(TSelf(wxPrintout) pObject, int startPage, int endPage);
void wxPrintout_SetDC(void* pObject, void* dc);
void wxPrintout_SetPageSizeMM(void* pObject, int width, int height);
void wxPrintout_SetPageSizePixels(void* pObject, int width, int height);
void wxPrintout_SetPPIPrinter(void* pObject, int x, int y);
void wxPrintout_SetPPIScreen(void* pObject, int x, int y);

TClassDefExtend(wxProgressDialog, wxDialog) TClass(wxProgressDialog)
    wxProgressDialog_Create(TClass(wxString) title, TClass(wxString) message, int max,
                            TClass(wxWindow) parent, int style);
void wxProgressDialog_Delete(TSelf(wxProgressDialog) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxProgressDialog_Fit(TSelf(wxProgressDialog) pObject);
void wxProgressDialog_Resume(TSelf(wxProgressDialog) pObject);
TBool wxProgressDialog_Update(TSelf(wxProgressDialog) pObject, int value);
TBool wxProgressDialog_UpdateWithMessage(TSelf(wxProgressDialog) pObject, int value,
                                         TClass(wxString) message);
TBool wxProgressDialog_UpdateWithSkip(TSelf(wxProgressDialog) pObject, int value,
                                      TClass(wxString) message, TIntInOut skip);
TBool wxProgressDialog_Pulse(TSelf(wxProgressDialog) pObject, TClass(wxString) message,
                             TIntInOut skip);

TClassDefExtend(wxGenericProgressDialog, wxDialog) TClass(wxGenericProgressDialog)
    wxGenericProgressDialog_Create(TClass(wxString) title, TClass(wxString) message, int maximum,
                                   TClass(wxWindow) parent, int style);
TBool wxGenericProgressDialog_Update(TSelf(wxGenericProgressDialog) pObject, int value,
                                     TClass(wxString) message, TIntInOut skip);
TBool wxGenericProgressDialog_Pulse(TSelf(wxGenericProgressDialog) pObject,
                                    TClass(wxString) message, TIntInOut skip);
void wxGenericProgressDialog_Resume(TSelf(wxGenericProgressDialog) pObject);
void wxGenericProgressDialog_Delete(TSelf(wxGenericProgressDialog) pObject);

TClassDef(wxRect) void* wxRect_Create(int x, int y, int width, int height);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxRect) wxRect_CentreIn(TSelf(wxRect) pObject, TClass(wxRect) r, int dir);
TBool wxRect_Contains(TSelf(wxRect) pObject, int x, int y);
TClassOwned(wxRect) wxRect_Deflate(TSelf(wxRect) pObject, int dx, int dy);
int wxRect_GetBottom(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetBottomLeft(TSelf(wxRect) pObject);
int wxRect_GetLeft(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetLeftTop(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetPosition(TSelf(wxRect) pObject);
int wxRect_GetRight(TSelf(wxRect) pObject);
TClassOwned(wxSize) wxRect_GetSize(TSelf(wxRect) pObject);
int wxRect_GetTop(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetTopLeft(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetTopRight(TSelf(wxRect) pObject);
TClassOwned(wxRect) wxRect_Inflate(TSelf(wxRect) pObject, int dx, int dy);
void wxRect_Offset(TSelf(wxRect) pObject, int dx, int dy);
void wxRect_SetLeft(TSelf(wxRect) pObject, int left);
void wxRect_SetPosition(TSelf(wxRect) pObject, TClass(wxPoint) p);
void wxRect_Delete(void* pObject);
int wxRect_GetHeight(TSelf(wxRect) pObject);
int wxRect_GetWidth(TSelf(wxRect) pObject);
int wxRect_GetX(TSelf(wxRect) pObject);
int wxRect_GetY(TSelf(wxRect) pObject);
void wxRect_SetHeight(TSelf(wxRect) pObject, int height);
void wxRect_SetWidth(TSelf(wxRect) pObject, int width);
void wxRect_SetX(TSelf(wxRect) pObject, int x);
void wxRect_SetY(TSelf(wxRect) pObject, int y);

TClassDef(wxScrolledWindow) void wxScrolledWindow_SetScrollRate(TSelf(wxScrolledWindow) pObject,
                                                                int xstep, int ystep);

TClassDef(wxSockAddress) void wxSockAddress_Clear(TSelf(wxSockAddress) pObject);
void wxSockAddress_Delete(TSelf(wxSockAddress) pObject);

TClassDef(wxSocketBase) TBool wxSocketBase_Close(TSelf(wxSocketBase) pObject);
void wxSocketBase_Delete(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_Destroy(TSelf(wxSocketBase) pObject);
TClass(wxSocketBase) wxSocketBase_Discard(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_Error(TSelf(wxSocketBase) pObject);
void* wxSocketBase_GetClientData(TSelf(wxSocketBase) pObject);
int wxSocketBase_GetFlags(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_GetLocal(TSelf(wxSocketBase) pObject, TClass(wxSockAddress) addr);
TBool wxSocketBase_GetPeer(TSelf(wxSocketBase) pObject, TClass(wxSockAddress) addr);
void wxSocketBase_InterruptWait(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_IsConnected(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_IsData(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_IsDisconnected(TSelf(wxSocketBase) pObject);
TBool wxSocketBase_IsOk(TSelf(wxSocketBase) pObject);
TUInt32 wxSocketBase_LastCount(TSelf(wxSocketBase) pObject);
int wxSocketBase_LastError(TSelf(wxSocketBase) pObject);
void wxSocketBase_Notify(TSelf(wxSocketBase) pObject, TBool notify);
TClass(wxSocketBase) wxSocketBase_Peek(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);
TClass(wxSocketBase) wxSocketBase_Read(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);
TClass(wxSocketBase)
    wxSocketBase_ReadMsg(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);
void wxSocketBase_RestoreState(TSelf(wxSocketBase) pObject);
void wxSocketBase_SaveState(TSelf(wxSocketBase) pObject);
void wxSocketBase_SetClientData(TSelf(wxSocketBase) pObject, void* data);
void wxSocketBase_SetEventHandler(TSelf(wxSocketBase) pObject, TClass(wxEvtHandler) handler,
                                  int id);
void wxSocketBase_SetFlags(TSelf(wxSocketBase) pObject, int flags);
TBool wxSocketBase_SetLocal(TSelf(wxSocketBase) pObject, TClass(wxIPV4address) local);
void wxSocketBase_SetNotify(TSelf(wxSocketBase) pObject, int flags);
void wxSocketBase_SetTimeout(TSelf(wxSocketBase) pObject, int seconds);
TClass(wxSocketBase) wxSocketBase_Unread(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);
TBool wxSocketBase_Wait(TSelf(wxSocketBase) pObject, long seconds, long millisecond);
TBool wxSocketBase_WaitForLost(TSelf(wxSocketBase) pObject, long seconds, long millisecond);
TBool wxSocketBase_WaitForRead(TSelf(wxSocketBase) pObject, long seconds, long millisecond);
TBool wxSocketBase_WaitForWrite(TSelf(wxSocketBase) pObject, long seconds, long millisecond);
TClass(wxSocketBase) wxSocketBase_Write(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);
TClass(wxSocketBase)
    wxSocketBase_WriteMsg(TSelf(wxSocketBase) pObject, void* buffer, TUInt32 nbytes);

TClassDef(wxSocketClient) TBool wxSocketClient_Connect(TSelf(wxSocketClient) pObject,
                                                       TClass(wxSockAddress) address, TBool wait);
TBool wxSocketClient_ConnectLocal(TSelf(wxSocketClient) pObject, TClass(wxSockAddress) address,
                                  TClass(wxSockAddress) local, TBool wait);
TClass(wxSocketClient) wxSocketClient_Create(int flags);
void wxSocketClient_Delete(TSelf(wxSocketClient) pObject);
TBool wxSocketClient_WaitOnConnect(TSelf(wxSocketClient) pObject, long seconds, long millisecond);

TClassDef(wxSocketEvent) TClass(wxSocketEvent) wxSocketEvent_Create(int id);
void wxSocketEvent_Delete(TSelf(wxSocketEvent) pObject);
void* wxSocketEvent_GetClientData(TSelf(wxSocketEvent) pObject);
TClass(wxSocketBase) wxSocketEvent_GetSocket(TSelf(wxSocketEvent) pObject);
int wxSocketEvent_GetSocketEvent(TSelf(wxSocketEvent) pObject);

TClassDef(wxSocketServer) TClass(wxSocketBase)
    wxSocketServer_Accept(TSelf(wxSocketServer) pObject, TBool wait);
TBool wxSocketServer_AcceptWith(TSelf(wxSocketServer) pObject, TClass(wxSocketBase) socket,
                                TBool wait);
TClass(wxSocketServer) wxSocketServer_Create(TClass(wxSockAddress) address, int flags);
void wxSocketServer_Delete(TSelf(wxSocketServer) pObject);
TBool wxSocketServer_WaitForAccept(TSelf(wxSocketServer) pObject, long seconds, long millisecond);

TClassDef(wxSound) TClass(wxSound) wxSound_Create(TClass(wxString) fileName, TBool isResource);
// The in-memory WAV construction path: it builds a playable sound from a WAV-format buffer.
// The bytes are copied, so the caller keeps ownership of `data` and may release it as soon as
// this returns. wxSound_Create covers only the file and Windows-resource forms.
TClass(wxSound) wxSound_CreateFromData(size_t size, TBytesIn data);
void wxSound_Delete(TSelf(wxSound) pObject);
TBool wxSound_IsOk(TSelf(wxSound) pObject);
TBool wxSound_Play(TSelf(wxSound) pObject, unsigned flag);
void wxSound_Stop(TSelf(wxSound) pObject);

TClassDef(wxStreamBase) void wxStreamBase_Delete(TSelf(wxStreamBase) pObject);

TClassDefExtend(wxStyledTextCtrl, wxControl) void wxStyledTextCtrl_AddRefDocument(void* pObject,
                                                                                  void* docPointer);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxStyledTextCtrl_AnnotationClearAll(TSelf(wxStyledTextCtrl) pObject);
TClass(wxString) wxStyledTextCtrl_AnnotationGetText(TSelf(wxStyledTextCtrl) pObject, int line);
void wxStyledTextCtrl_AnnotationSetStyle(TSelf(wxStyledTextCtrl) pObject, int line, int style);
void wxStyledTextCtrl_AnnotationSetText(TSelf(wxStyledTextCtrl) pObject, int line,
                                        TClass(wxString) text);
void wxStyledTextCtrl_AnnotationSetVisible(TSelf(wxStyledTextCtrl) pObject, int visible);
TBool wxStyledTextCtrl_GetAdditionalSelectionTyping(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetIndicatorCurrent(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetMultiPaste(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetMultipleSelection(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_IndicatorClearRange(TSelf(wxStyledTextCtrl) pObject, int start,
                                          int lengthClear);
void wxStyledTextCtrl_IndicatorFillRange(TSelf(wxStyledTextCtrl) pObject, int start,
                                         int lengthFill);
void wxStyledTextCtrl_SetAdditionalSelectionTyping(TSelf(wxStyledTextCtrl) pObject,
                                                   TBool additionalSelectionTyping);
void wxStyledTextCtrl_SetMultiPaste(TSelf(wxStyledTextCtrl) pObject, int multiPaste);
void wxStyledTextCtrl_SetMultipleSelection(TSelf(wxStyledTextCtrl) pObject,
                                           TBool multipleSelection);
void wxStyledTextCtrl_SetTechnology(TSelf(wxStyledTextCtrl) pObject, int technology);
void wxStyledTextCtrl_SetWrapVisualFlags(TSelf(wxStyledTextCtrl) pObject, int wrapVisualFlags);
TClassOwned(wxColour)
    wxStyledTextCtrl_StyleGetBackground(TSelf(wxStyledTextCtrl) pObject, int style);
TClassOwned(wxColour)
    wxStyledTextCtrl_StyleGetForeground(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_StyleGetSizeFractional(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_StyleSetSizeFractional(TSelf(wxStyledTextCtrl) pObject, int style,
                                             int sizeHundredthPoints);
void wxStyledTextCtrl_AddStyledText(void* pObject, void* data);
void wxStyledTextCtrl_AddText(void* pObject, TClass(wxString) text);
void wxStyledTextCtrl_AppendText(void* pObject, TClass(wxString) text);
TBool wxStyledTextCtrl_AutoCompActive(void* pObject);
void wxStyledTextCtrl_AutoCompCancel(void* pObject);
void wxStyledTextCtrl_AutoCompComplete(void* pObject);
TBool wxStyledTextCtrl_AutoCompGetAutoHide(void* pObject);
TBool wxStyledTextCtrl_AutoCompGetCancelAtStart(void* pObject);
TBool wxStyledTextCtrl_AutoCompGetChooseSingle(void* pObject);
TBool wxStyledTextCtrl_AutoCompGetDropRestOfWord(void* pObject);
TBool wxStyledTextCtrl_AutoCompGetIgnoreCase(void* pObject);
int wxStyledTextCtrl_AutoCompGetSeparator(void* pObject);
int wxStyledTextCtrl_AutoCompGetTypeSeparator(void* pObject);
int wxStyledTextCtrl_AutoCompPosStart(void* pObject);
void wxStyledTextCtrl_AutoCompSelect(void* pObject, TClass(wxString) text);
void wxStyledTextCtrl_AutoCompSetAutoHide(void* pObject, TBool autoHide);
void wxStyledTextCtrl_AutoCompSetCancelAtStart(void* pObject, TBool cancel);
void wxStyledTextCtrl_AutoCompSetChooseSingle(void* pObject, TBool chooseSingle);
void wxStyledTextCtrl_AutoCompSetDropRestOfWord(void* pObject, TBool dropRestOfWord);
void wxStyledTextCtrl_AutoCompSetFillUps(void* pObject, TClass(wxString) characterSet);
void wxStyledTextCtrl_AutoCompSetIgnoreCase(void* pObject, TBool ignoreCase);
void wxStyledTextCtrl_AutoCompSetSeparator(void* pObject, int separatorCharacter);
void wxStyledTextCtrl_AutoCompSetTypeSeparator(void* pObject, int separatorCharacter);
void wxStyledTextCtrl_AutoCompShow(void* pObject, int lenEntered, TClass(wxString) itemList);
void wxStyledTextCtrl_AutoCompStops(void* pObject, TClass(wxString) characterSet);
void wxStyledTextCtrl_BeginUndoAction(void* pObject);
void wxStyledTextCtrl_BraceBadLight(void* pObject, int pos);
void wxStyledTextCtrl_BraceHighlight(void* pObject, int pos1, int pos2);
int wxStyledTextCtrl_BraceMatch(void* pObject, int pos);
TBool wxStyledTextCtrl_CallTipActive(void* pObject);
void wxStyledTextCtrl_CallTipCancel(void* pObject);
int wxStyledTextCtrl_CallTipPosAtStart(void* pObject);
void wxStyledTextCtrl_CallTipSetBackground(void* pObject, int back_r, int back_g, int back_b);
void wxStyledTextCtrl_CallTipSetForeground(void* pObject, int fore_r, int fore_g, int fore_b);
void wxStyledTextCtrl_CallTipSetForegroundHighlight(void* pObject, int fore_r, int fore_g,
                                                    int fore_b);
void wxStyledTextCtrl_CallTipSetHighlight(void* pObject, int start, int end);
void wxStyledTextCtrl_CallTipShow(void* pObject, int pos, TClass(wxString) definition);
TBool wxStyledTextCtrl_CanPaste(void* pObject);
TBool wxStyledTextCtrl_CanRedo(void* pObject);
TBool wxStyledTextCtrl_CanUndo(void* pObject);
void wxStyledTextCtrl_ChooseCaretX(void* pObject);
void wxStyledTextCtrl_Clear(void* pObject);
void wxStyledTextCtrl_ClearAll(void* pObject);
void wxStyledTextCtrl_ClearDocumentStyle(void* pObject);
void wxStyledTextCtrl_ClearRegisteredImages(void* pObject);
void wxStyledTextCtrl_CmdKeyAssign(void* pObject, int key, int modifiers, int cmd);
void wxStyledTextCtrl_CmdKeyClear(void* pObject, int key, int modifiers);
void wxStyledTextCtrl_CmdKeyClearAll(void* pObject);
void wxStyledTextCtrl_CmdKeyExecute(void* pObject, int cmd);
void wxStyledTextCtrl_Colourise(void* pObject, int start, int end);
void wxStyledTextCtrl_ConvertEOLs(void* pObject, int eolMode);
void wxStyledTextCtrl_Copy(void* pObject);
void wxStyledTextCtrl_CopyRange(void* pObject, int start, int end);
void wxStyledTextCtrl_CopyText(void* pObject, int length, TClass(wxString) text);
void* wxStyledTextCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) text, int x, int y,
                              int width, int height, int style);
void* wxStyledTextCtrl_CreateDocument(void* pObject);
void wxStyledTextCtrl_Cut(void* pObject);
void wxStyledTextCtrl_DelLineLeft(void* pObject);
void wxStyledTextCtrl_DelLineRight(void* pObject);
int wxStyledTextCtrl_DocLineFromVisible(void* pObject, int lineDisplay);
void wxStyledTextCtrl_EmptyUndoBuffer(void* pObject);
void wxStyledTextCtrl_EndUndoAction(void* pObject);
void wxStyledTextCtrl_EnsureCaretVisible(void* pObject);
void wxStyledTextCtrl_EnsureVisible(void* pObject, int line);
void wxStyledTextCtrl_EnsureVisibleEnforcePolicy(void* pObject, int line);
int wxStyledTextCtrl_FindText(void* pObject, int minPos, int maxPos, TClass(wxString) text,
                              int flags);
int wxStyledTextCtrl_FormatRange(void* pObject, TBool doDraw, int startPos, int endPos, void* draw,
                                 void* target, void* renderRect, void* pageRect);
int wxStyledTextCtrl_GetAnchor(void* pObject);
TBool wxStyledTextCtrl_GetBackSpaceUnIndents(void* pObject);
TBool wxStyledTextCtrl_GetBufferedDraw(void* pObject);
void* wxStyledTextCtrl_GetCaretForeground(void* pObject);
void* wxStyledTextCtrl_GetCaretLineBackground(void* pObject);
TBool wxStyledTextCtrl_GetCaretLineVisible(void* pObject);
int wxStyledTextCtrl_GetCaretPeriod(void* pObject);
int wxStyledTextCtrl_GetCaretWidth(void* pObject);
int wxStyledTextCtrl_GetCharAt(void* pObject, int pos);
int wxStyledTextCtrl_GetCodePage(void* pObject);
int wxStyledTextCtrl_GetColumn(void* pObject, int pos);
int wxStyledTextCtrl_GetControlCharSymbol(void* pObject);
int wxStyledTextCtrl_GetCurrentLine(void* pObject);
int wxStyledTextCtrl_GetCurrentPos(void* pObject);
void* wxStyledTextCtrl_GetDocPointer(void* pObject);
void* wxStyledTextCtrl_GetEdgeColour(void* pObject);
int wxStyledTextCtrl_GetEdgeColumn(void* pObject);
int wxStyledTextCtrl_GetEdgeMode(void* pObject);
int wxStyledTextCtrl_GetEndAtLastLine(void* pObject);
int wxStyledTextCtrl_GetEndStyled(void* pObject);
int wxStyledTextCtrl_GetEOLMode(void* pObject);
int wxStyledTextCtrl_GetFirstVisibleLine(void* pObject);
TBool wxStyledTextCtrl_GetFoldExpanded(void* pObject, int line);
int wxStyledTextCtrl_GetFoldLevel(void* pObject, int line);
int wxStyledTextCtrl_GetFoldParent(void* pObject, int line);
int wxStyledTextCtrl_GetHighlightGuide(void* pObject);
int wxStyledTextCtrl_GetIndent(void* pObject);
TBool wxStyledTextCtrl_GetIndentationGuides(void* pObject);
int wxStyledTextCtrl_GetLastChild(void* pObject, int line, int level);
TBool wxStyledTextCtrl_GetLastKeydownProcessed(void* pObject);
int wxStyledTextCtrl_GetLayoutCache(void* pObject);
int wxStyledTextCtrl_GetLength(void* pObject);
int wxStyledTextCtrl_GetLexer(void* pObject);
void* wxStyledTextCtrl_GetLine(void* pObject, int line);
int wxStyledTextCtrl_GetLineCount(void* pObject);
int wxStyledTextCtrl_GetLineEndPosition(void* pObject, int line);
int wxStyledTextCtrl_GetLineIndentation(void* pObject, int line);
int wxStyledTextCtrl_GetLineIndentPosition(void* pObject, int line);
int wxStyledTextCtrl_GetLineState(void* pObject, int line);
TBool wxStyledTextCtrl_GetLineVisible(void* pObject, int line);
int wxStyledTextCtrl_GetMarginLeft(void* pObject);
int wxStyledTextCtrl_GetMarginMask(void* pObject, int margin);
int wxStyledTextCtrl_GetMarginRight(void* pObject);
TBool wxStyledTextCtrl_GetMarginSensitive(void* pObject, int margin);
int wxStyledTextCtrl_GetMarginType(void* pObject, int margin);
int wxStyledTextCtrl_GetMarginWidth(void* pObject, int margin);
int wxStyledTextCtrl_GetMaxLineState(void* pObject);
int wxStyledTextCtrl_GetModEventMask(void* pObject);
TBool wxStyledTextCtrl_GetModify(void* pObject);
TBool wxStyledTextCtrl_GetMouseDownCaptures(void* pObject);
int wxStyledTextCtrl_GetMouseDwellTime(void* pObject);
TBool wxStyledTextCtrl_GetOvertype(void* pObject);
int wxStyledTextCtrl_GetPrintColourMode(void* pObject);
int wxStyledTextCtrl_GetPrintMagnification(void* pObject);
int wxStyledTextCtrl_GetPrintWrapMode(void* pObject);
TBool wxStyledTextCtrl_GetReadOnly(void* pObject);
int wxStyledTextCtrl_GetScrollWidth(void* pObject);
int wxStyledTextCtrl_GetSearchFlags(void* pObject);
void* wxStyledTextCtrl_GetSelectedText(void* pObject);
void wxStyledTextCtrl_GetSelection(void* pObject, void* startPos, void* endPos);
int wxStyledTextCtrl_GetSelectionEnd(void* pObject);
int wxStyledTextCtrl_GetSelectionStart(void* pObject);
int wxStyledTextCtrl_GetStatus(void* pObject);
int wxStyledTextCtrl_GetSTCCursor(void* pObject);
TBool wxStyledTextCtrl_GetSTCFocus(void* pObject);
int wxStyledTextCtrl_GetStyleAt(void* pObject, int pos);
TBool wxStyledTextCtrl_GetTabIndents(void* pObject);
int wxStyledTextCtrl_GetTabWidth(void* pObject);
int wxStyledTextCtrl_GetTargetEnd(void* pObject);
int wxStyledTextCtrl_GetTargetStart(void* pObject);
void* wxStyledTextCtrl_GetText(void* pObject);
int wxStyledTextCtrl_GetTextLength(void* pObject);
void* wxStyledTextCtrl_GetTextRange(void* pObject, int startPos, int endPos);
TBool wxStyledTextCtrl_GetUndoCollection(void* pObject);
TBool wxStyledTextCtrl_GetUseHorizontalScrollBar(void* pObject);
TBool wxStyledTextCtrl_GetUseTabs(void* pObject);
TBool wxStyledTextCtrl_GetUseVerticalScrollBar(void* pObject);
TBool wxStyledTextCtrl_GetViewEOL(void* pObject);
int wxStyledTextCtrl_GetViewWhiteSpace(void* pObject);
int wxStyledTextCtrl_GetWrapMode(void* pObject);
int wxStyledTextCtrl_GetXOffset(void* pObject);
int wxStyledTextCtrl_GetZoom(void* pObject);
void wxStyledTextCtrl_GotoLine(void* pObject, int line);
void wxStyledTextCtrl_GotoPos(void* pObject, int pos);
void wxStyledTextCtrl_HideLines(void* pObject, int lineStart, int lineEnd);
void wxStyledTextCtrl_HideSelection(void* pObject, TBool normal);
void wxStyledTextCtrl_HomeDisplay(void* pObject);
void wxStyledTextCtrl_HomeDisplayExtend(void* pObject);
void* wxStyledTextCtrl_IndicatorGetForeground(void* pObject, int indic);
int wxStyledTextCtrl_IndicatorGetStyle(void* pObject, int indic);
void wxStyledTextCtrl_IndicatorSetForeground(void* pObject, int indic, int fore_r, int fore_g,
                                             int fore_b);
void wxStyledTextCtrl_IndicatorSetStyle(void* pObject, int indic, int style);
void wxStyledTextCtrl_InsertText(void* pObject, int pos, TClass(wxString) text);
void wxStyledTextCtrl_LineCopy(void* pObject);
void wxStyledTextCtrl_LineDuplicate(void* pObject);
void wxStyledTextCtrl_LineEndDisplay(void* pObject);
void wxStyledTextCtrl_LineEndDisplayExtend(void* pObject);
int wxStyledTextCtrl_LineFromPosition(void* pObject, int pos);
int wxStyledTextCtrl_LineLength(void* pObject, int line);
void wxStyledTextCtrl_LineScroll(void* pObject, int columns, int lines);
void wxStyledTextCtrl_LinesJoin(void* pObject);
int wxStyledTextCtrl_LinesOnScreen(void* pObject);
void wxStyledTextCtrl_LinesSplit(void* pObject, int pixelWidth);
TBool wxStyledTextCtrl_LoadFile(void* pObject, TClass(wxString) filename);
int wxStyledTextCtrl_MarkerAdd(void* pObject, int line, int markerNumber);
void wxStyledTextCtrl_MarkerDefine(void* pObject, int markerNumber, int markerSymbol,
                                   int foreground_r, int foreground_g, int foreground_b,
                                   int background_r, int background_g, int background_b);
void wxStyledTextCtrl_MarkerDefineBitmap(void* pObject, int markerNumber, void* bmp);
void wxStyledTextCtrl_MarkerDelete(void* pObject, int line, int markerNumber);
void wxStyledTextCtrl_MarkerDeleteAll(void* pObject, int markerNumber);
void wxStyledTextCtrl_MarkerDeleteHandle(void* pObject, int handle);
int wxStyledTextCtrl_MarkerGet(void* pObject, int line);
int wxStyledTextCtrl_MarkerLineFromHandle(void* pObject, int handle);
int wxStyledTextCtrl_MarkerNext(void* pObject, int lineStart, int markerMask);
int wxStyledTextCtrl_MarkerPrevious(void* pObject, int lineStart, int markerMask);
void wxStyledTextCtrl_MarkerSetBackground(void* pObject, int markerNumber, int back_r, int back_g,
                                          int back_b);
void wxStyledTextCtrl_MarkerSetForeground(void* pObject, int markerNumber, int fore_r, int fore_g,
                                          int fore_b);
void wxStyledTextCtrl_MoveCaretInsideView(void* pObject);
void wxStyledTextCtrl_Paste(void* pObject);
void* wxStyledTextCtrl_PointFromPosition(void* pObject, int pos);
int wxStyledTextCtrl_PositionAfter(void* pObject, int pos);
int wxStyledTextCtrl_PositionBefore(void* pObject, int pos);
int wxStyledTextCtrl_PositionFromLine(void* pObject, int line);
int wxStyledTextCtrl_PositionFromPoint(void* pObject, int pt_x, int pt_y);
int wxStyledTextCtrl_PositionFromPointClose(void* pObject, int x, int y);
void wxStyledTextCtrl_Redo(void* pObject);
void wxStyledTextCtrl_RegisterImage(void* pObject, int type, void* bmp);
void wxStyledTextCtrl_ReleaseDocument(void* pObject, void* docPointer);
void wxStyledTextCtrl_ReplaceSelection(void* pObject, TClass(wxString) text);
int wxStyledTextCtrl_ReplaceTarget(void* pObject, TClass(wxString) text);
int wxStyledTextCtrl_ReplaceTargetRE(void* pObject, TClass(wxString) text);
TBool wxStyledTextCtrl_SaveFile(void* pObject, TClass(wxString) filename);
void wxStyledTextCtrl_ScrollToColumn(void* pObject, int column);
void wxStyledTextCtrl_ScrollToLine(void* pObject, int line);
void wxStyledTextCtrl_SearchAnchor(void* pObject);
int wxStyledTextCtrl_SearchInTarget(void* pObject, TClass(wxString) text);
int wxStyledTextCtrl_SearchNext(void* pObject, int flags, TClass(wxString) text);
int wxStyledTextCtrl_SearchPrev(void* pObject, int flags, TClass(wxString) text);
void wxStyledTextCtrl_SelectAll(void* pObject);
TBool wxStyledTextCtrl_SelectionIsRectangle(void* pObject);
void wxStyledTextCtrl_SetAnchor(void* pObject, int posAnchor);
void wxStyledTextCtrl_SetBackSpaceUnIndents(void* pObject, TBool bsUnIndents);
void wxStyledTextCtrl_SetBufferedDraw(void* pObject, TBool buffered);
void wxStyledTextCtrl_SetCaretForeground(void* pObject, int fore_r, int fore_g, int fore_b);
void wxStyledTextCtrl_SetCaretLineBackground(void* pObject, int back_r, int back_g, int back_b);
void wxStyledTextCtrl_SetCaretLineVisible(void* pObject, TBool show);
void wxStyledTextCtrl_SetCaretPeriod(void* pObject, int periodMilliseconds);
void wxStyledTextCtrl_SetCaretWidth(void* pObject, int pixelWidth);
void wxStyledTextCtrl_SetCodePage(void* pObject, int codePage);
void wxStyledTextCtrl_SetControlCharSymbol(void* pObject, int symbol);
void wxStyledTextCtrl_SetCurrentPos(void* pObject, int pos);
void wxStyledTextCtrl_SetDocPointer(void* pObject, void* docPointer);
void wxStyledTextCtrl_SetEdgeColour(void* pObject, int edgeColour_r, int edgeColour_g,
                                    int edgeColour_b);
void wxStyledTextCtrl_SetEdgeColumn(void* pObject, int column);
void wxStyledTextCtrl_SetEdgeMode(void* pObject, int mode);
void wxStyledTextCtrl_SetEndAtLastLine(void* pObject, TBool endAtLastLine);
void wxStyledTextCtrl_SetEOLMode(void* pObject, int eolMode);
void wxStyledTextCtrl_SetFoldExpanded(void* pObject, int line, TBool expanded);
void wxStyledTextCtrl_SetFoldFlags(void* pObject, int flags);
void wxStyledTextCtrl_SetFoldLevel(void* pObject, int line, int level);
void wxStyledTextCtrl_SetFoldMarginColour(void* pObject, TBool useSetting, int back_r, int back_g,
                                          int back_b);
void wxStyledTextCtrl_SetFoldMarginHiColour(void* pObject, TBool useSetting, int fore_r, int fore_g,
                                            int fore_b);
void wxStyledTextCtrl_SetHighlightGuide(void* pObject, int column);
void wxStyledTextCtrl_SetHotspotActiveBackground(void* pObject, TBool useSetting, int back_r,
                                                 int back_g, int back_b);
void wxStyledTextCtrl_SetHotspotActiveForeground(void* pObject, TBool useSetting, int fore_r,
                                                 int fore_g, int fore_b);
void wxStyledTextCtrl_SetHotspotActiveUnderline(void* pObject, TBool underline);
void wxStyledTextCtrl_SetHScrollBar(void* pObject, void* bar);
void wxStyledTextCtrl_SetIndent(void* pObject, int indentSize);
void wxStyledTextCtrl_SetIndentationGuides(void* pObject, TBool show);
void wxStyledTextCtrl_SetKeyWords(void* pObject, int keywordSet, TClass(wxString) keyWords);
void wxStyledTextCtrl_SetLastKeydownProcessed(void* pObject, TBool val);
void wxStyledTextCtrl_SetLayoutCache(void* pObject, int mode);
void wxStyledTextCtrl_SetLexer(void* pObject, int lexer);
void wxStyledTextCtrl_SetLexerLanguage(void* pObject, TClass(wxString) language);
void wxStyledTextCtrl_SetLineIndentation(void* pObject, int line, int indentSize);
void wxStyledTextCtrl_SetLineState(void* pObject, int line, int state);
void wxStyledTextCtrl_SetMarginLeft(void* pObject, int pixelWidth);
void wxStyledTextCtrl_SetMarginMask(void* pObject, int margin, int mask);
void wxStyledTextCtrl_SetMarginRight(void* pObject, int pixelWidth);
void wxStyledTextCtrl_SetMargins(void* pObject, int left, int right);
void wxStyledTextCtrl_SetMarginSensitive(void* pObject, int margin, TBool sensitive);
void wxStyledTextCtrl_SetMarginType(void* pObject, int margin, int marginType);
void wxStyledTextCtrl_SetMarginWidth(void* pObject, int margin, int pixelWidth);
void wxStyledTextCtrl_SetModEventMask(void* pObject, int mask);
void wxStyledTextCtrl_SetMouseDownCaptures(void* pObject, TBool captures);
void wxStyledTextCtrl_SetMouseDwellTime(void* pObject, int periodMilliseconds);
void wxStyledTextCtrl_SetOvertype(void* pObject, TBool overtype);
void wxStyledTextCtrl_SetPrintColourMode(void* pObject, int mode);
void wxStyledTextCtrl_SetPrintMagnification(void* pObject, int magnification);
void wxStyledTextCtrl_SetPrintWrapMode(void* pObject, int mode);
void wxStyledTextCtrl_SetProperty(void* pObject, TClass(wxString) key, TClass(wxString) value);
void wxStyledTextCtrl_SetReadOnly(void* pObject, TBool readOnly);
void wxStyledTextCtrl_SetSavePoint(void* pObject);
void wxStyledTextCtrl_SetScrollWidth(void* pObject, int pixelWidth);
void wxStyledTextCtrl_SetSearchFlags(void* pObject, int flags);
void wxStyledTextCtrl_SetSelBackground(void* pObject, TBool useSetting, int back_r, int back_g,
                                       int back_b);
void wxStyledTextCtrl_SetSelection(void* pObject, int start, int end);
void wxStyledTextCtrl_SetSelectionEnd(void* pObject, int pos);
void wxStyledTextCtrl_SetSelectionStart(void* pObject, int pos);
void wxStyledTextCtrl_SetSelForeground(void* pObject, TBool useSetting, int fore_r, int fore_g,
                                       int fore_b);
void wxStyledTextCtrl_SetStatus(void* pObject, int statusCode);
void wxStyledTextCtrl_SetSTCCursor(void* pObject, int cursorType);
void wxStyledTextCtrl_SetSTCFocus(void* pObject, TBool focus);
void wxStyledTextCtrl_SetStyleBytes(void* pObject, int length, void* styleBytes);
void wxStyledTextCtrl_SetStyling(void* pObject, int length, int style);
void wxStyledTextCtrl_SetTabIndents(void* pObject, TBool tabIndents);
void wxStyledTextCtrl_SetTabWidth(void* pObject, int tabWidth);
void wxStyledTextCtrl_SetTargetEnd(void* pObject, int pos);
void wxStyledTextCtrl_SetTargetStart(void* pObject, int pos);
void wxStyledTextCtrl_SetText(void* pObject, TClass(wxString) text);
void wxStyledTextCtrl_SetUndoCollection(void* pObject, TBool collectUndo);
void wxStyledTextCtrl_SetUseHorizontalScrollBar(void* pObject, TBool show);
void wxStyledTextCtrl_SetUseTabs(void* pObject, TBool useTabs);
void wxStyledTextCtrl_SetUseVerticalScrollBar(void* pObject, TBool show);
void wxStyledTextCtrl_SetViewEOL(void* pObject, TBool visible);
void wxStyledTextCtrl_SetViewWhiteSpace(void* pObject, int viewWS);
void wxStyledTextCtrl_SetVisiblePolicy(void* pObject, int visiblePolicy, int visibleSlop);
void wxStyledTextCtrl_SetVScrollBar(void* pObject, void* bar);
void wxStyledTextCtrl_SetWhitespaceBackground(void* pObject, TBool useSetting, int back_r,
                                              int back_g, int back_b);
void wxStyledTextCtrl_SetWhitespaceForeground(void* pObject, TBool useSetting, int fore_r,
                                              int fore_g, int fore_b);
void wxStyledTextCtrl_SetWordChars(void* pObject, TClass(wxString) characters);
void wxStyledTextCtrl_SetWrapMode(void* pObject, int mode);
void wxStyledTextCtrl_SetXCaretPolicy(void* pObject, int caretPolicy, int caretSlop);
void wxStyledTextCtrl_SetXOffset(void* pObject, int newOffset);
void wxStyledTextCtrl_SetYCaretPolicy(void* pObject, int caretPolicy, int caretSlop);
void wxStyledTextCtrl_SetZoom(void* pObject, int zoom);
void wxStyledTextCtrl_ShowLines(void* pObject, int lineStart, int lineEnd);
void wxStyledTextCtrl_StartRecord(void* pObject);
void wxStyledTextCtrl_StartStyling(void* pObject, int pos);
void wxStyledTextCtrl_StopRecord(void* pObject);
void wxStyledTextCtrl_StyleClearAll(void* pObject);
void wxStyledTextCtrl_StyleResetDefault(void* pObject);
void wxStyledTextCtrl_StyleSetBackground(void* pObject, int style, int back_r, int back_g,
                                         int back_b);
void wxStyledTextCtrl_StyleSetBold(void* pObject, int style, TBool bold);
void wxStyledTextCtrl_StyleSetCase(void* pObject, int style, int caseForce);
void wxStyledTextCtrl_StyleSetChangeable(void* pObject, int style, TBool changeable);
void wxStyledTextCtrl_StyleSetCharacterSet(void* pObject, int style, int characterSet);
void wxStyledTextCtrl_StyleSetEOLFilled(void* pObject, int style, TBool filled);
void wxStyledTextCtrl_StyleSetFaceName(void* pObject, int style, TClass(wxString) fontName);
void wxStyledTextCtrl_StyleSetFont(void* pObject, int styleNum, void* font);
void wxStyledTextCtrl_StyleSetFontAttr(void* pObject, int styleNum, int size,
                                       TClass(wxString) faceName, TBool bold, TBool italic,
                                       TBool underline);
void wxStyledTextCtrl_StyleSetForeground(void* pObject, int style, int fore_r, int fore_g,
                                         int fore_b);
void wxStyledTextCtrl_StyleSetHotSpot(void* pObject, int style, TBool hotspot);
void wxStyledTextCtrl_StyleSetItalic(void* pObject, int style, TBool italic);
void wxStyledTextCtrl_StyleSetSize(void* pObject, int style, int sizePoints);
void wxStyledTextCtrl_StyleSetSpec(void* pObject, int styleNum, TClass(wxString) spec);
void wxStyledTextCtrl_StyleSetUnderline(void* pObject, int style, TBool underline);
void wxStyledTextCtrl_StyleSetVisible(void* pObject, int style, TBool visible);
void wxStyledTextCtrl_TargetFromSelection(void* pObject);
int wxStyledTextCtrl_TextHeight(void* pObject, int line);
int wxStyledTextCtrl_TextWidth(void* pObject, int style, TClass(wxString) text);
void wxStyledTextCtrl_ToggleFold(void* pObject, int line);
void wxStyledTextCtrl_Undo(void* pObject);
void wxStyledTextCtrl_UsePopUp(void* pObject, TBool allowPopUp);
void wxStyledTextCtrl_UserListShow(void* pObject, int listType, TClass(wxString) itemList);
int wxStyledTextCtrl_VisibleFromDocLine(void* pObject, int line);
int wxStyledTextCtrl_WordEndPosition(void* pObject, int pos, TBool onlyWordCharacters);
void wxStyledTextCtrl_WordPartLeft(void* pObject);
void wxStyledTextCtrl_WordPartLeftExtend(void* pObject);
void wxStyledTextCtrl_WordPartRight(void* pObject);
void wxStyledTextCtrl_WordPartRightExtend(void* pObject);
int wxStyledTextCtrl_WordStartPosition(void* pObject, int pos, TBool onlyWordCharacters);

TClassDefExtend(wxStyledTextEvent, wxCommandEvent) void* wxStyledTextEvent_Clone(void* pObject);
TBool wxStyledTextEvent_GetAlt(void* pObject);
TBool wxStyledTextEvent_GetControl(void* pObject);
TBool wxStyledTextEvent_GetDragAllowMove(void* pObject);
int wxStyledTextEvent_GetDragResult(void* pObject);
void* wxStyledTextEvent_GetDragText(void* pObject);
int wxStyledTextEvent_GetFoldLevelNow(void* pObject);
int wxStyledTextEvent_GetFoldLevelPrev(void* pObject);
int wxStyledTextEvent_GetKey(void* pObject);
int wxStyledTextEvent_GetLength(void* pObject);
int wxStyledTextEvent_GetLine(void* pObject);
int wxStyledTextEvent_GetLinesAdded(void* pObject);
int wxStyledTextEvent_GetListType(void* pObject);
int wxStyledTextEvent_GetLParam(void* pObject);
int wxStyledTextEvent_GetMargin(void* pObject);
int wxStyledTextEvent_GetMessage(void* pObject);
int wxStyledTextEvent_GetModificationType(void* pObject);
int wxStyledTextEvent_GetModifiers(void* pObject);
int wxStyledTextEvent_GetPosition(void* pObject);
TBool wxStyledTextEvent_GetShift(void* pObject);
void* wxStyledTextEvent_GetText(void* pObject);
int wxStyledTextEvent_GetWParam(void* pObject);
int wxStyledTextEvent_GetX(void* pObject);
int wxStyledTextEvent_GetY(void* pObject);
void wxStyledTextEvent_SetDragAllowMove(void* pObject, int val);
void wxStyledTextEvent_SetDragResult(void* pObject, int val);
void wxStyledTextEvent_SetDragText(void* pObject, void* val);
void wxStyledTextEvent_SetFoldLevelNow(void* pObject, int val);
void wxStyledTextEvent_SetFoldLevelPrev(void* pObject, int val);
void wxStyledTextEvent_SetKey(void* pObject, int keyCode);
void wxStyledTextEvent_SetLength(void* pObject, int len);
void wxStyledTextEvent_SetLine(void* pObject, int val);
void wxStyledTextEvent_SetLinesAdded(void* pObject, int num);
void wxStyledTextEvent_SetListType(void* pObject, int val);
void wxStyledTextEvent_SetLParam(void* pObject, int val);
void wxStyledTextEvent_SetMargin(void* pObject, int val);
void wxStyledTextEvent_SetMessage(void* pObject, int val);
void wxStyledTextEvent_SetModificationType(void* pObject, int modType);
void wxStyledTextEvent_SetModifiers(void* pObject, int modifiers);
void wxStyledTextEvent_SetPosition(void* pObject, int pos);
void wxStyledTextEvent_SetText(void* pObject, void* text);
void wxStyledTextEvent_SetWParam(void* pObject, int val);
void wxStyledTextEvent_SetX(void* pObject, int val);
void wxStyledTextEvent_SetY(void* pObject, int val);

TClassDef(wxTextAttr) TClass(wxTextAttr)
    wxTextAttr_Create(TClass(wxColour) colText, TClass(wxColour) colBack, TClass(wxFont) font);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxTextAttr_GetAlignment(TSelf(wxTextAttr) pObject);
long wxTextAttr_GetLeftIndent(TSelf(wxTextAttr) pObject);
int wxTextAttr_GetParagraphSpacingAfter(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_HasAlignment(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_HasFontPixelSize(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_HasLeftIndent(TSelf(wxTextAttr) pObject);
void wxTextAttr_SetAlignment(TSelf(wxTextAttr) pObject, int alignment);
void wxTextAttr_SetFlags(TSelf(wxTextAttr) pObject, long flags);
void wxTextAttr_SetFontFaceName(TSelf(wxTextAttr) pObject, TClass(wxString) faceName);
void wxTextAttr_SetFontSize(TSelf(wxTextAttr) pObject, int pointSize);
void wxTextAttr_SetFontStyle(TSelf(wxTextAttr) pObject, int fontStyle);
void wxTextAttr_SetFontUnderlined(TSelf(wxTextAttr) pObject, TBool underlined);
void wxTextAttr_SetFontWeight(TSelf(wxTextAttr) pObject, int fontWeight);
void wxTextAttr_SetLeftIndent(TSelf(wxTextAttr) pObject, int indent, int subIndent);
void wxTextAttr_SetLineSpacing(TSelf(wxTextAttr) pObject, int spacing);
void wxTextAttr_SetParagraphSpacingAfter(TSelf(wxTextAttr) pObject, int spacing);
void wxTextAttr_SetRightIndent(TSelf(wxTextAttr) pObject, int indent);
TClass(wxTextAttr) wxTextAttr_CreateDefault();
void wxTextAttr_Delete(TSelf(wxTextAttr) pObject);
void wxTextAttr_GetBackgroundColour(TSelf(wxTextAttr) pObject, TClass(wxColour) colour);
void wxTextAttr_GetFont(TSelf(wxTextAttr) pObject, TClass(wxFont) font);
void wxTextAttr_GetTextColour(TSelf(wxTextAttr) pObject, TClass(wxColour) colour);
TBool wxTextAttr_HasBackgroundColour(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_HasFont(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_HasTextColour(TSelf(wxTextAttr) pObject);
TBool wxTextAttr_IsDefault(TSelf(wxTextAttr) pObject);
void wxTextAttr_SetBackgroundColour(TSelf(wxTextAttr) pObject, TClass(wxColour) colour);
void wxTextAttr_SetFont(TSelf(wxTextAttr) pObject, TClass(wxFont) font);
void wxTextAttr_SetTextColour(TSelf(wxTextAttr) pObject, TClass(wxColour) colour);
void wxTextAttr_SetTabs(TSelf(wxTextAttr) pObject, TClass(wxArrayInt) tabs);
TClassOwned(wxArrayInt) wxTextAttr_GetTabs(TSelf(wxTextAttr) pObject);

TClassDef(wxTextCtrl) int wxTextCtrl_EmulateKeyPress(TSelf(wxTextCtrl) pObject,
                                                     TClass(wxKeyEvent) keyevent);
TClass(wxString) wxTextCtrl_GetRange(TSelf(wxTextCtrl) pObject, long from, long toPos);
TClass(wxString) wxTextCtrl_GetStringSelection(TSelf(wxTextCtrl) pObject);

TClassDef(wxTextInputStream) TClass(wxTextInputStream)
    wxTextInputStream_Create(TClass(wxInputStream) inputStream, TClass(wxString) sep);
void wxTextInputStream_Delete(TSelf(wxTextInputStream) pObject);
TClass(wxString) wxTextInputStream_ReadLine(TSelf(wxTextInputStream) pObject);

TClassDef(wxTextOutputStream) TClass(wxTextOutputStream)
    wxTextOutputStream_Create(TClass(wxOutputStream) outputStream, int mode);
void wxTextOutputStream_Delete(TSelf(wxTextOutputStream) pObject);
void wxTextOutputStream_WriteString(TSelf(wxTextOutputStream) pObject, TClass(wxString) txt);

TClassDef(wxTimerEx) void wxTimerEx_Connect(TSelf(wxTimerEx) pObject, TClass(wxClosure) closure);
TClass(wxTimerEx) wxTimerEx_Create();
TClass(wxClosure) wxTimerEx_GetClosure(TSelf(wxTimerEx) pObject);

TClassDef(wxToolBar) void wxToolBar_AddTool2(TSelf(wxToolBar) pObject, int toolId,
                                             TClass(wxString) label, TClass(wxBitmap) bmp,
                                             TClass(wxBitmap) bmpDisabled, int itemKind,
                                             TClass(wxString) shortHelp, TClass(wxString) longHelp);

TClassDef(wxToolTip) void* wxToolTip_Create(TClass(wxString) tip);
void wxToolTip_Enable(TBool flag);
TClass(wxString) wxToolTip_GetTip(TSelf(wxToolTip) pObject);
void* wxToolTip_GetWindow(TSelf(wxToolTip) pObject);
void wxToolTip_SetAutoPop(long milliseconds);
void wxToolTip_SetDelay(long milliseconds);
void wxToolTip_SetMaxWidth(int width);
void wxToolTip_SetReshow(long milliseconds);
void wxToolTip_SetTip(TSelf(wxToolTip) pObject, TClass(wxString) tip);

TClassDef(wxTreeCtrl) void wxTreeCtrl_AssignImageList(TSelf(wxTreeCtrl) pObject,
                                                      TClass(wxImageList) imageList);
void wxTreeCtrl_AssignStateImageList(TSelf(wxTreeCtrl) pObject, TClass(wxImageList) imageList);
TClass(wxTreeCtrl) wxTreeCtrl_Create2(TClass(wxWindow) parent, int id, int x, int y, int width,
                                      int height, int style);
void* wxTreeCtrl_GetItemClientClosure(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_InsertItem2(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent,
                            TClass(wxTreeItemId) idPrevious, TClass(wxString) text, int image,
                            int selectedImage, TClass(wxClosure) closure,
                            TClass(wxTreeItemId) item);
void wxTreeCtrl_InsertItemByIndex2(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent,
                                   int index, TClass(wxString) text, int image, int selectedImage,
                                   TClass(wxClosure) data, TClass(wxTreeItemId) item);
void wxTreeCtrl_SetItemClientClosure(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                     TClass(wxClosure) closure);

TClassDef(wxTreeEvent) void wxTreeEvent_Allow(TSelf(wxTreeEvent) pObject);
TClass(wxKeyEvent) wxTreeEvent_GetKeyEvent(TSelf(wxTreeEvent) pObject);
TBool wxTreeEvent_IsEditCancelled(TSelf(wxTreeEvent) pObject);

TClassDef(wxTreeItemId) TClass(wxTreeItemId) wxTreeItemId_Clone(TSelf(wxTreeItemId) pObject);
TClass(wxTreeItemId) wxTreeItemId_CreateFromValue(intptr_t value);
intptr_t wxTreeItemId_GetValue(TSelf(wxTreeItemId) pObject);

TClassDef(wxUIActionSimulator) TBool
    wxUIActionSimulator_Char(TSelf(wxUIActionSimulator) pObject, int keycode, int modifiers);
void* wxUIActionSimulator_Create();
void wxUIActionSimulator_Delete(TSelf(wxUIActionSimulator) pObject);
TBool wxUIActionSimulator_KeyDown(TSelf(wxUIActionSimulator) pObject, int keycode, int modifiers);
TBool wxUIActionSimulator_KeyUp(TSelf(wxUIActionSimulator) pObject, int keycode, int modifiers);
TBool wxUIActionSimulator_MouseClick(TSelf(wxUIActionSimulator) pObject, int button);
TBool wxUIActionSimulator_MouseDblClick(TSelf(wxUIActionSimulator) pObject, int button);
TBool wxUIActionSimulator_MouseDown(TSelf(wxUIActionSimulator) pObject, int button);
TBool wxUIActionSimulator_MouseDragDrop(TSelf(wxUIActionSimulator) pObject, int x1, int y1, int x2,
                                        int y2, int button);
TBool wxUIActionSimulator_MouseMove(TSelf(wxUIActionSimulator) pObject, int x, int y);
TBool wxUIActionSimulator_MouseMoveToWindow(TSelf(wxUIActionSimulator) pObject,
                                            TClass(wxWindow) window, int x, int y);
TBool wxUIActionSimulator_MouseUp(TSelf(wxUIActionSimulator) pObject, int button);
TBool wxUIActionSimulator_Select(TSelf(wxUIActionSimulator) pObject, TClass(wxString) text);
TBool wxUIActionSimulator_Text(TSelf(wxUIActionSimulator) pObject, TClass(wxString) text);

TClassDef(wxVideoMode) void* wxVideoMode_Create(int width, int height, int depth, int freq);
void wxVideoMode_Delete(TSelf(wxVideoMode) pObject);
int wxVideoMode_GetDepth(TSelf(wxVideoMode) pObject);
int wxVideoMode_GetHeight(TSelf(wxVideoMode) pObject);
// Refresh rate in Hz; 0 means unspecified/unknown.
int wxVideoMode_GetRefresh(TSelf(wxVideoMode) pObject);
int wxVideoMode_GetWidth(TSelf(wxVideoMode) pObject);
TBool wxVideoMode_IsOk(TSelf(wxVideoMode) pObject);
TBool wxVideoMode_Matches(TSelf(wxVideoMode) pObject, TClass(wxVideoMode) other);

TClassDefExtend(wxVListBox, wxVScrolledCanvas) void wxVListBox_Clear(TSelf(wxVListBox) pObject);
TBool wxVListBox_Create(TSelf(wxVListBox) pObject, TClass(wxWindow) parent, int id, int x, int y,
                        int width, int height, long style, TClass(wxString) name);
TBool wxVListBox_DeselectAll(TSelf(wxVListBox) pObject);
int wxVListBox_GetFirstSelected(TSelf(wxVListBox) pObject, TULongInOut cookie);
size_t wxVListBox_GetItemCount(TSelf(wxVListBox) pObject);
void wxVListBox_GetItemRect(TSelf(wxVListBox) pObject, size_t item, TRectOut(x, y, width, height));
int wxVListBox_GetNextSelected(TSelf(wxVListBox) pObject, TULongInOut cookie);
size_t wxVListBox_GetSelectedCount(TSelf(wxVListBox) pObject);
int wxVListBox_GetSelection(TSelf(wxVListBox) pObject);
void wxVListBox_GetSelectionBackground(TSelf(wxVListBox) pObject, TClass(wxColour) colour);
TBool wxVListBox_HasMultipleSelection(TSelf(wxVListBox) pObject);
TBool wxVListBox_IsCurrent(TSelf(wxVListBox) pObject, size_t item);
TBool wxVListBox_IsSelected(TSelf(wxVListBox) pObject, size_t item);
TBool wxVListBox_Select(TSelf(wxVListBox) pObject, size_t item, TBool select);
TBool wxVListBox_SelectAll(TSelf(wxVListBox) pObject);
TBool wxVListBox_SelectRange(TSelf(wxVListBox) pObject, size_t from, size_t toPos);
void wxVListBox_SetItemCount(TSelf(wxVListBox) pObject, size_t count);
void wxVListBox_SetMargins(TSelf(wxVListBox) pObject, int x, int y);
void wxVListBox_SetSelection(TSelf(wxVListBox) pObject, int selection);
void wxVListBox_SetSelectionBackground(TSelf(wxVListBox) pObject, TClass(wxColour) col);
void wxVListBox_Toggle(TSelf(wxVListBox) pObject, size_t item);
// Phase 5: the <Base>_SetOn spellings the portability matrix resolves an ovh row
// to.  The kwxVListBox_* helper functions are declared in the kwxVListBox block
// in include/kwx_helper_hooks.h; these take the same helper object.
EXPORT void wxVListBox_SetOnOnDrawItem(TSelf(wxVListBox) pObject, void* pFunction);
EXPORT void wxVListBox_SetOnOnDrawSeparator(TSelf(wxVListBox) pObject, void* pFunction);
EXPORT void wxVListBox_SetOnOnMeasureItem(TSelf(wxVListBox) pObject, void* pFunction);

TClassDefExtend(wxVScrolledWindow, wxPanel) TBool
    wxVScrolledWindow_Create(TSelf(wxVScrolledWindow) pObject, TClass(wxWindow) parent, int id,
                             int x, int y, int width, int height, long style,
                             TClass(wxString) name);
size_t wxVScrolledWindow_GetRowCount(TSelf(wxVScrolledWindow) pObject);
size_t wxVScrolledWindow_GetVisibleRowsBegin(TSelf(wxVScrolledWindow) pObject);
size_t wxVScrolledWindow_GetVisibleRowsEnd(TSelf(wxVScrolledWindow) pObject);
TBool wxVScrolledWindow_IsRowVisible(TSelf(wxVScrolledWindow) pObject, size_t row);
void wxVScrolledWindow_RefreshRow(TSelf(wxVScrolledWindow) pObject, size_t row);
void wxVScrolledWindow_RefreshRows(TSelf(wxVScrolledWindow) pObject, size_t from, size_t toPos);
TBool wxVScrolledWindow_ScrollRowPages(TSelf(wxVScrolledWindow) pObject, int pages);
TBool wxVScrolledWindow_ScrollRows(TSelf(wxVScrolledWindow) pObject, int rows);
TBool wxVScrolledWindow_ScrollToRow(TSelf(wxVScrolledWindow) pObject, size_t row);
void wxVScrolledWindow_SetRowCount(TSelf(wxVScrolledWindow) pObject, size_t rowCount);

// wx/vscroll.h:338 leaves OnGetRowHeight() pure virtual, so wxVScrolledWindow is
// abstract and cannot be allocated.  CreateWithHooks returns a kwxVScrolledWindow
// (include/kwx_helper_hooks.h) that answers it from the installed callback.
// Install the callback BEFORE SetRowCount(); an unset hook answers 0.
EXPORT TClass(wxVScrolledWindow)
    wxVScrolledWindow_CreateWithHooks(void* pObject, TClass(wxWindow) parent, int id,
                                      TRect(x, y, width, height), long style);
EXPORT void wxVScrolledWindow_SetOnOnGetRowHeight(TSelf(wxVScrolledWindow) pObject,
                                                  void* pFunction);
EXPORT void wxVScrolledWindow_SetOnOnGetRowHeightWithData(TSelf(wxVScrolledWindow) pObject,
                                                          void* pFunction, void* data);
EXPORT void wxVScrolledWindow_SetOnGetRowHeightResult(TSelf(wxVScrolledWindow) pObject, int result);
EXPORT unsigned int wxVScrolledWindow_GetPendingRow(TSelf(wxVScrolledWindow) pObject);
size_t wxVScrolledWindow_GetVisibleBegin(TSelf(wxVScrolledWindow) pObject);
size_t wxVScrolledWindow_GetVisibleEnd(TSelf(wxVScrolledWindow) pObject);

TClassDef(wxWindow) TClassOwned(wxPoint)
    wxWindow_ConvertDialogToPixelsEx(TSelf(wxWindow) pObject, int x, int y);
TClassOwned(wxPoint) wxWindow_ConvertPixelsToDialogEx(TSelf(wxWindow) pObject, int x, int y);
TClassOwned(wxPoint) wxWindow_ScreenToClient2(TSelf(wxWindow) pObject, int x, int y);

TClassDef(wxWindowDisabler) void* wxWindowDisabler_Create(TClass(wxWindow) winToSkip);
void wxWindowDisabler_Delete(TSelf(wxWindowDisabler) pObject);

TClassDef(wxXmlResource) void* wxXmlResource_GetStyledTextCtrl(TClass(wxWindow) win,
                                                               TClass(wxString) strId);

// Free functions (no class prefix). These must follow a class block so that the
// class parser records them as free functions.
void kwxBeginBusyCursor();
void kwxBell();
// Decodes a base64 payload (data: URI header, embedded whitespace and gzip are all
// accepted) and returns a new wxBitmap owned by the caller.
// Returns nullptr on decode failure, or when the payload is an SVG document — in that
// case the caller must use kwxSvgStringFromBase64 instead.
TClassOwned(wxBitmap) kwxBitmapFromBase64(TBytesIn base64, size_t len);
void kwxEndBusyCursor();
void kwxFree(void* pObject);
TClassOwned(wxPoint) kwxGetMousePosition();
int kwxGetPixelRGB(void* buffer, int width, int x, int y);
int kwxGetPixelRGBA(void* buffer, int width, int x, int y);
void kwxInitPixelsRGB(void* buffer, int width, int height, int rgb);
void kwxInitPixelsRGBA(void* buffer, int width, int height, int rgba);
int kwxIsBusy();
void* kwxMalloc(int size);
void kwxSetPixelRGB(void* buffer, int width, int x, int y, int rgb);
void kwxSetPixelRGBA(void* buffer, int width, int x, int y, unsigned int rgba);
void kwxSetPixelRowRGB(void* buffer, int width, int x, int y, int rgb0, int rgb1, int count);
void kwxSetPixelRowRGBA(void* buffer, int width, int x, int y, unsigned int rgba0,
                        unsigned int rgba1, unsigned int count);
// Decodes a base64 payload (data: URI header, embedded whitespace and gzip are all
// accepted) and returns the SVG document text as a NUL-terminated UTF-8 string owned
// by the caller (release it with kwxFree).
// Returns nullptr on decode failure, or when the payload is not an SVG document.
TString kwxSvgStringFromBase64(TBytesIn base64, size_t len);
TClassOwned(wxColour) kwxSystemSettingsGetColour(int systemColour);
void kwxWakeUpIdle();
void wxAboutBox(TClass(wxAboutDialogInfo) info, TClass(wxWindow) parent);
// The wxDragImage constructors take an optional cursor (default wxNullCursor); the plain forms
// pin it to wxNullCursor, so a port that needs the C++ cursor must use the WithCursor form.
// The cursor is copied and may be deleted immediately after the call; a null cursor means
// wxNullCursor.  `x`/`y` on the plain forms exist for source compatibility only and are
// ignored — the hotspot is supplied to BeginDrag.
TClassOwned(wxDragImage) wxDragIcon(TClass(wxIcon) icon, int x, int y);
TClassOwned(wxDragImage) wxDragIconWithCursor(TClass(wxIcon) icon, TClass(wxCursor) cursor);
TClassOwned(wxDragImage) wxDragListItem(TClass(wxListCtrl) listCtrl, long id);
TClassOwned(wxDragImage) wxDragString(TClass(wxString) text, int x, int y);
TClassOwned(wxDragImage) wxDragStringWithCursor(TClass(wxString) text, TClass(wxCursor) cursor);
TClassOwned(wxDragImage) wxDragTreeItem(TClass(wxTreeCtrl) treeCtrl, TClass(wxTreeItemId) id);
TClass(wxGenericDragImage) wxGenericDragIcon(TClass(wxIcon) icon);
TClass(wxGenericDragImage)
    wxGenericDragIconWithCursor(TClass(wxIcon) icon, TClass(wxCursor) cursor);
TClass(wxGenericDragImage) wxGenericDragListItem(TClass(wxListCtrl) listCtrl, long id);
TClass(wxGenericDragImage) wxGenericDragString(TClass(wxString) text);
TClass(wxGenericDragImage)
    wxGenericDragStringWithCursor(TClass(wxString) text, TClass(wxCursor) cursor);
TClass(wxGenericDragImage)
    wxGenericDragTreeItem(TClass(wxTreeCtrl) treeCtrl, TClass(wxTreeItemId) id);
TClass(wxString) wxGetApplicationDir();
TClass(wxString) wxGetApplicationPath();
void wxGetColourFromUser(TClass(wxWindow) parent, TClass(wxColour) colInit,
                         TClass(wxColour) colour);
void wxGetColourFromUserEx(TClass(wxWindow) parent, TClass(wxColour) colInit,
                           TClass(wxString) caption, TClass(wxColour) colour);
void wxGetFontFromUser(TClass(wxWindow) parent, TClass(wxFont) fontInit, TClass(wxFont) font);
long wxGetNumberFromUser(TClass(wxString) message, TClass(wxString) prompt,
                         TClass(wxString) caption, long value, long min, long max,
                         TClass(wxWindow) parent, int x, int y);
int wxGetPasswordFromUser(TString message, TString caption, TString defaultText,
                          TClass(wxWindow) parent, TString buffer);
int wxGetTextFromUser(TString message, TString caption, TString defaultText,
                      TClass(wxWindow) parent, int x, int y, int center, TString buffer);
TClass(wxString) wxGetPasswordFromUserEx(TString message, TString caption, TString defaultText,
                                         TClass(wxWindow) parent);
TClass(wxString) wxGetTextFromUserEx(TString message, TString caption, TString defaultText,
                                     TClass(wxWindow) parent, int x, int y, int center);
int wxIsDefined(TString name);
int wxVersionNumber();
TClass(wxString) wxVersionString();

// ---------------------------------------------------------------------------
// R7 model hierarchy corrections
// ---------------------------------------------------------------------------
// Seven classes exist in the model only as hierarchy links: no member is wrapped on them, but
// the derived class's inherited declarations are measured against the chain, so the link has
// to name the real base. A template base is never declared (see the wxTreeCtrlBase and
// wxVListBox notes in the R7 report); the non-template base is linked instead.
//
// wxPageSetupDialogBase : public wxDialog          (wx/printdlg.h:76)
// wxAppTraitsBase                                  (wx/apptrait.h:38)
// wxGUIAppTraitsBase : public wxAppTraits          (wx/apptrait.h:254)
// wxAuiDockCoords                                  (wx/aui/framemanager.h:158)
// wxDynamicObject : public wxObject                 (wx/xti2.h:24)
// wxVScrolledCanvas : public wxVScrolled<wxWindow>  (wx/vscroll.h:638)
//
// The next block re-states the parent of a class whose block is emitted by surface-gen
// (`include/gen/kwx_gen_classes.h`). This header is parsed after the generated one, so the
// final declaration wins.
//
// wxTreeCtrlBase : public wxSystemThemedControl<wxControl>, public wxWithImages
//                                                  (wx/treectrl.h:35-36)
//   wxSystemThemedControl<C> : public C, public wxSystemThemedControlBase
//                                                  (wx/systhemectrl.h:63-65)
//   A template is never declared, so the link names the non-template companion
//   class wxSystemThemedControlBase; the C base is the mixin's template argument and
//   is left to BuildMixinMap.
TClassDefExtend(wxPageSetupDialogBase, wxDialog)

    TClassDef(wxAppTraitsBase)

        TClassDefExtend(wxGUIAppTraitsBase, wxAppTraits)

            TClassDef(wxAuiDockCoords)

                TClassDef(wxSystemThemedControlBase)

                    TClassDefExtend(wxVScrolledCanvas, wxWindow)

                        TClassDefExtend(wxTreeCtrlBase, wxSystemThemedControlBase)

                            TClassDefExtend(wxDynamicObject, wxObject)
