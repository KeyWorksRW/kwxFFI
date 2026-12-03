#pragma once

// Phase 6 residual package R4 (plan §6.1): application-level members the sample corpus calls
// whose declaring class had no export.  Each block below is the C shape of one C++ member; the
// bodies are in src/kwx_surface_residual.cpp (and, for the two wxDynamicLibrary methods, in
// src/wx_thread_extra.cpp next to the kwxDynamicLibraryList helper they return).
//
// kwxgen merges repeated `TClassDef`/`TClassDefExtend` blocks, so a block here adds methods to
// the class's existing block instead of redefining it (the convention documented in
// include/kwx_thread_extra.h).
//
// Ownership follows docs/expressiveness.md and plan §6.3: `TString` is a dup'ed UTF-8 char*
// released with wxCFree; `TClassOwned` marks a non-constructor method that allocates; and a
// fluent C++ setter that returns `*this` crosses as `void` (in-place mutation).

// ---------------------------------------------------------------------------
// wxBitmapHelpers -- static helpers with no instance state.
// ---------------------------------------------------------------------------
TClassDef(wxBitmapHelpers) void wxBitmapHelpers_Rescale(TClass(wxBitmap) bmp, TSize(width, height));
// The samples reach the inherited helper as wxBitmap::Rescale(); wxBitmapBase inherits
// wxBitmapHelpers in the wx headers, a link the single-parent model does not carry.
TClassDefExtend(wxBitmap, wxGDIObject) void wxBitmap_Rescale(TSelf(wxBitmap) pObject,
                                                             TSize(width, height));

// ---------------------------------------------------------------------------
// wxBitmapBundle -- FromSVG (the const char* overload, which copies the data).
// ---------------------------------------------------------------------------
TClassDef(wxBitmapBundle) TClassOwned(wxBitmapBundle)
    wxBitmapBundle_FromSVG(TString data, TSize(width, height));

// ---------------------------------------------------------------------------
// wxGraphicsPenInfo -- the fluent setters of wxPenInfoBase<wxGraphicsPenInfo>.
// wxPenJoin/wxPenCap cross as int (expwxJOIN_*/expwxCAP_*); the gradient stop overloads take
// a wrapped wxGraphicsGradientStops.
// ---------------------------------------------------------------------------
TClassDef(wxGraphicsPenInfo) void wxGraphicsPenInfo_Join(TSelf(wxGraphicsPenInfo) pObject,
                                                         int join);
void wxGraphicsPenInfo_LinearGradient(TSelf(wxGraphicsPenInfo) pObject, double x_start,
                                      double y_start, double x_end, double y_end,
                                      TClass(wxColour) start_colour, TClass(wxColour) end_colour);
void wxGraphicsPenInfo_LinearGradientStops(TSelf(wxGraphicsPenInfo) pObject, double x_start,
                                           double y_start, double x_end, double y_end,
                                           TClass(wxGraphicsGradientStops) stops);
void wxGraphicsPenInfo_RadialGradient(TSelf(wxGraphicsPenInfo) pObject, double start_x,
                                      double start_y, double end_x, double end_y, double radius,
                                      TClass(wxColour) outer_colour,
                                      TClass(wxColour) centre_colour);
void wxGraphicsPenInfo_RadialGradientStops(TSelf(wxGraphicsPenInfo) pObject, double start_x,
                                           double start_y, double end_x, double end_y,
                                           double radius, TClass(wxGraphicsGradientStops) stops);

// ---------------------------------------------------------------------------
// wxAppConsoleBase -- statics available before the wxApp instance exists.
// ---------------------------------------------------------------------------
TClassDefExtend(wxAppConsoleBase, wxEvtHandler) TBool
    wxAppConsoleBase_CheckBuildOptions(TString options_signature, TString component_name);
TClass(wxAppConsole) wxAppConsoleBase_GetInstance();
// Callable base implementations (plan section 6.2): the same base calls as the
// wxAppConsole_* spellings in include/kwx_hook_exports.h, exported under the class
// whose headers declare them so a typed wxAppConsoleBase receiver resolves them.
// The implementations (src/kwx_hooks.cpp) use a qualified base call, so a
// kwxAppConsole override is not re-entered.
EXPORT int wxAppConsoleBase_OnInit(TSelf(wxAppConsoleBase) pObject);
EXPORT int wxAppConsoleBase_OnExit(TSelf(wxAppConsoleBase) pObject);
EXPORT int wxAppConsoleBase_OnRun(TSelf(wxAppConsoleBase) pObject);
EXPORT int wxAppConsoleBase_OnCmdLineParsed(TSelf(wxAppConsoleBase) pObject,
                                            TClass(wxCmdLineParser) parser);
EXPORT void wxAppConsoleBase_OnInitCmdLine(TSelf(wxAppConsoleBase) pObject,
                                           TClass(wxCmdLineParser) parser);
EXPORT int wxAppConsoleBase_FilterEvent(TSelf(wxAppConsoleBase) pObject, TClass(wxEvent) event);
EXPORT void wxAppConsoleBase_OnAssertFailure(TSelf(wxAppConsoleBase) pObject, TString file,
                                             int line, TString func, TString cond, TString msg);
// The samples call these statics through wxApp, which inherits wxAppConsoleBase through
// wxAppBase. The model still links wxApp to wxEvtHandler: the real chain is blocked by the
// `wxApp_OnInit`/`wxApp_OnCmdLineParsed` per-class hooks (TBool) disagreeing with the
// inherited wxAppConsole hooks (int) in the TypeScript override check, so each static keeps
// its own export (the per-class base treatment; see the R7 report).
TClassDefExtend(wxApp, wxEvtHandler) TBool
    wxApp_CheckBuildOptions(TString options_signature, TString component_name);
TClass(wxAppConsole) wxApp_GetInstance();

// ---------------------------------------------------------------------------
// wxIPV4address -- Hostname()/Service() are declared on wxIPaddress in the wx headers. The
// model links wxIPV4address to wxSockAddress only: linking wxIPaddress would make these
// per-class hooks (TString/Pointer) override the wxIPaddress forms (wxString), which the
// TypeScript override check rejects (see the R7 report), so each inherited accessor is
// exported on the receiver (the per-class base treatment).
// ---------------------------------------------------------------------------
TClassDefExtend(wxIPV4address, wxSockAddress) TString
    wxIPV4address_Hostname(TSelf(wxIPV4address) pObject);
TBool wxIPV4address_HostnameSet(TSelf(wxIPV4address) pObject, TClass(wxString) hostname);
unsigned short wxIPV4address_Service(TSelf(wxIPV4address) pObject);
TBool wxIPV4address_ServiceSetPort(TSelf(wxIPV4address) pObject, unsigned short service);
// IPAddress() is declared on wxIPaddress in the wx headers and overridden by
// wxIPV4address; the receiver gets its own export (the same per-class base treatment as the
// three above) because the parent link stops at wxSockAddress.
TString wxIPV4address_IPAddress(TSelf(wxIPV4address) pObject);

// ---------------------------------------------------------------------------
// wxFileSystemWatcherBase -- RemoveTree is a public virtual with a real base
// implementation.  No wxFileSystemWatcher block exists in the model yet, so add
// the class and its base here; RemoveTree resolves on the base and the parent
// link keeps the chain intact for a future wxFileSystemWatcher wrapper.
// ---------------------------------------------------------------------------
TClassDefExtend(wxFileSystemWatcherBase, wxEvtHandler) TBool
    wxFileSystemWatcherBase_RemoveTree(TSelf(wxFileSystemWatcherBase) pObject,
                                       TClass(wxFileName) path);
TClassDefExtend(wxFileSystemWatcher, wxFileSystemWatcherBase)

    // ---------------------------------------------------------------------------
    // kwxDocVector / wxDocManager.  wxDocManager::GetDocumentsVector() returns a
    // wxVector<wxDocument*> by value, so it crosses as an owning indexable helper (the
    // container rule in docs/expressiveness.md and the kwxDynamicLibraryList precedent).
    // ---------------------------------------------------------------------------
    TClassDef(kwxDocVector) TClass(kwxDocVector) kwxDocVector_Create(TClass(wxDocManager) manager);
void kwxDocVector_Delete(TSelf(kwxDocVector) pObject);
size_t kwxDocVector_GetCount(TSelf(kwxDocVector) pObject);
// Borrowed pointer owned by the helper; null when index is out of range.
TClass(wxDocument) kwxDocVector_GetDocument(TSelf(kwxDocVector) pObject, size_t index);

TClassDefExtend(wxDocManager, wxEvtHandler) TClassOwned(kwxDocVector)
    wxDocManager_GetDocumentsVector(TSelf(wxDocManager) pObject);

// ---------------------------------------------------------------------------
// wxColourDatabase -- GetAllNames() returns wxVector<wxString>, copied into a wrapped
// wxArrayString the caller owns.
// ---------------------------------------------------------------------------
TClassDef(wxColourDatabase) TClassOwned(wxArrayString)
    wxColourDatabase_GetAllNames(TSelf(wxColourDatabase) pObject);

// ---------------------------------------------------------------------------
// wxFileType -- GetExpandedCommand().  wxFileType::MessageParameters (a nested value class)
// crosses in component form: the filename and MIME type are separate parameters.
// ---------------------------------------------------------------------------
TClassDef(wxFileType) TString
    wxFileType_GetExpandedCommand(TSelf(wxFileType) pObject, TClass(wxString) verb,
                                  TClass(wxString) filename, TClass(wxString) mime_type);

// ---------------------------------------------------------------------------
// wxFontEnumerator
// ---------------------------------------------------------------------------
TClassDef(wxFontEnumerator) TClassOwned(wxArrayString)
    wxFontEnumerator_GetFacenames(int encoding, TBool fixed_width_only);

// ---------------------------------------------------------------------------
// wxHtmlHelpController / wxHtmlWindow / wxHtmlTag
// ---------------------------------------------------------------------------
TClassDefExtend(wxHtmlHelpController, wxHelpControllerBase) void wxHtmlHelpController_SetHelpWindow(
    TSelf(wxHtmlHelpController) pObject, TClass(wxHtmlHelpWindow) help_window);

TClassDefExtend(wxHtmlWindow,
                wxScrolledWindow) void wxHtmlWindow_AddProcessor(TSelf(wxHtmlWindow) pObject,
                                                                 TClass(wxHtmlProcessor) processor);

TClassDefExtend(wxHtmlTag, wxObject) int wxHtmlTag_ScanParam(TSelf(wxHtmlTag) pObject,
                                                             TClass(wxString) parameter,
                                                             TString format, void* param);

// ---------------------------------------------------------------------------
// wxListCtrl -- SetNormalImages/SetSmallImages are declared on wxListCtrlBase in the wx
// headers, a base the model does not link; the per-class export is the treatment
// EnableSystemTheme and SetFocusIgnoringChildren received.  The parameter is the wrapped
// wxBitmapBundleArray (= wxVector<wxBitmapBundle>).
// ---------------------------------------------------------------------------
TClassDefExtend(wxListCtrl, wxControl) void wxListCtrl_SetNormalImages(TSelf(wxListCtrl) pObject,
                                                                       TClass(wxBitmapBundleArray)
                                                                           images);
void wxListCtrl_SetSmallImages(TSelf(wxListCtrl) pObject, TClass(wxBitmapBundleArray) images);

// ---------------------------------------------------------------------------
// wxMenuItem -- SetFont/SetTextColour come from the second base wxOwnerDrawnBase (through
// wxOwnerDrawn), which the model's single-parent chain does not link; each is exported on
// wxMenuItem.
// ---------------------------------------------------------------------------
TClassDefExtend(wxMenuItem, wxObject) void wxMenuItem_SetFont(TSelf(wxMenuItem) pObject,
                                                              TClass(wxFont) font);
void wxMenuItem_SetTextColour(TSelf(wxMenuItem) pObject, TClass(wxColour) text_colour);

// ---------------------------------------------------------------------------
// wxPGProperty
// ---------------------------------------------------------------------------
TClassDefExtend(wxPGProperty, wxObject) void wxPGProperty_SetValue(TSelf(wxPGProperty) pObject,
                                                                   TClass(wxVariant) value);

// ---------------------------------------------------------------------------
// wxBusyInfoFlags
// ---------------------------------------------------------------------------
TClassDef(wxBusyInfoFlags) void wxBusyInfoFlags_Parent(TSelf(wxBusyInfoFlags) pObject,
                                                       TClass(wxWindow) parent);

// ---------------------------------------------------------------------------
// wxRendererNative -- global renderer selection.  Get/GetGeneric/GetDefault return the
// process singletons (borrowed); Load and Set hand back heap objects the caller deletes.
// ---------------------------------------------------------------------------
TClassDef(wxRendererNative) TClass(wxRendererNative) wxRendererNative_Get();
TClass(wxRendererNative) wxRendererNative_GetGeneric();
TClass(wxRendererNative) wxRendererNative_GetDefault();
TClassOwned(wxRendererNative) wxRendererNative_Load(TClass(wxString) name);
TClassOwned(wxRendererNative) wxRendererNative_Set(TClass(wxRendererNative) renderer);
void wxRendererNative_Delete(TSelf(wxRendererNative) pObject);

// ---------------------------------------------------------------------------
// wxSecretValue
// ---------------------------------------------------------------------------
TClassDef(wxSecretValue) void wxSecretValue_Wipe(size_t size, void* data);

// ---------------------------------------------------------------------------
// wxPrintPaperDatabase -- the process-wide database (wxThePrintPaperDatabase), populated by
// the wxPrintPaperModule at start-up.  Get() returns it borrowed; the paper types are owned
// by the database.
// ---------------------------------------------------------------------------
TClassDef(wxPrintPaperDatabase) TClass(wxPrintPaperDatabase) wxPrintPaperDatabase_Get();
TClass(wxPrintPaperType)
    wxPrintPaperDatabase_FindPaperType(TSelf(wxPrintPaperDatabase) pObject, TClass(wxString) name);
TClass(wxPrintPaperType)
    wxPrintPaperDatabase_FindPaperTypeById(TSelf(wxPrintPaperDatabase) pObject, int id);
TClass(wxPrintPaperType)
    wxPrintPaperDatabase_FindPaperTypeByPlatformId(TSelf(wxPrintPaperDatabase) pObject, int id);

// ---------------------------------------------------------------------------
// wxSVGAttributes
// ---------------------------------------------------------------------------
TClassDef(wxSVGAttributes) void wxSVGAttributes_Role(TSelf(wxSVGAttributes) pObject,
                                                     TClass(wxString) role);
void wxSVGAttributes_AriaLabel(TSelf(wxSVGAttributes) pObject, TClass(wxString) label);

// ---------------------------------------------------------------------------
// wxTaskBarIconBase / wxTaskBarIcon
// ---------------------------------------------------------------------------
TClassDefExtend(wxTaskBarIconBase, wxEvtHandler) TBool wxTaskBarIconBase_IsAvailable();

TClassDefExtend(wxTaskBarIcon, wxEvtHandler) TBool wxTaskBarIcon_IsAvailable();
TBool wxTaskBarIcon_ShowBalloon(TSelf(wxTaskBarIcon) pObject, TClass(wxString) title,
                                TClass(wxString) text, unsigned msec, int flags);

// ---------------------------------------------------------------------------
// wxLog
// ---------------------------------------------------------------------------
TClassDefExtend(wxLog, wxObject) void wxLog_LogRecord(TSelf(wxLog) pObject, int level,
                                                      TClass(wxString) message,
                                                      TClass(wxLogRecordInfo) info);

// ---------------------------------------------------------------------------
// wxPoint2DDouble
// ---------------------------------------------------------------------------
TClassDef(wxPoint2DDouble) TClassOwned(wxPoint)
    wxPoint2DDouble_GetRounded(TSelf(wxPoint2DDouble) pObject);

// ---------------------------------------------------------------------------
// wxTouchSequenceId -- Unset() is inherited from the wxItemId<T> template base.
// ---------------------------------------------------------------------------
TClassDefExtend(wxTouchSequenceId,
                wxItemId) void wxTouchSequenceId_Unset(TSelf(wxTouchSequenceId) pObject);

// ---------------------------------------------------------------------------
// wxTreeListCtrl -- the comparator is a wxTreeListItemComparator the caller owns and keeps
// alive; null reverts to the default alphabetical comparison.
// ---------------------------------------------------------------------------
TClassDefExtend(wxTreeListCtrl,
                wxWindow) void wxTreeListCtrl_SetItemComparator(TSelf(wxTreeListCtrl) pObject,
                                                                TClass(wxTreeListItemComparator)
                                                                    comparator);

// ---------------------------------------------------------------------------
// wxWebView
// ---------------------------------------------------------------------------
TClassDefExtend(wxWebView, wxControl) TClassOwned(wxVersionInfo)
    wxWebView_GetBackendVersionInfo(TClass(wxString) backend, int context);

// ---------------------------------------------------------------------------
// wxFileConfig -- MigrateLocalFile().  wxFileConfig::MigrationResult crosses in component
// form: each field is written through a wxString the caller owns.
// ---------------------------------------------------------------------------
TClassDefExtend(wxFileConfig, wxConfigBase) void wxFileConfig_MigrateLocalFile(
    TClass(wxString) name, int new_style, int old_style, TClass(wxString) old_path_out,
    TClass(wxString) new_path_out, TClass(wxString) error_out);

// ===========================================================================
// Phase 6 residual package R6 (plan §6.1): the last `uncertain` audit symbols.
// Every block below adds a member to a block that already exists (kwxgen merges
// repeated TClassDef/TClassDefExtend blocks), so no class is redefined. Each
// declaration quotes the wx header line that declares the member.
// ===========================================================================

// wxArchiveClassFactory::NewStream -- the output overload the archive sample calls
// (archive/archive.cpp:202). The generated block spells the overloads
// NewStreamInput/NewStreamOutput; the unsuffixed C++ name is kept here for the
// audit and for a port that reads the sample.
TClassDefExtend(wxArchiveClassFactory, wxFilterClassFactoryBase) TClassOwned(wxArchiveOutputStream)
    wxArchiveClassFactory_NewStream(TSelf(wxArchiveClassFactory) pObject,
                                    TClass(wxOutputStream) stream);

// wxArrayTreeItemIds::Count -- the dynarray base accessor (wx/dynarray.h:341); the
// generated block carries Add/Insert/Item only.
TClassDefExtend(wxArrayTreeItemIds, wxArrayTreeItemIdsBase) size_t
    wxArrayTreeItemIds_Count(TSelf(wxArrayTreeItemIds) pObject);

// GetDockArt is not a wxAuiManager member: `MyFrame::GetDockArt()` (aui/auidemo.cpp:1153)
// returns m_mgr.GetArtProvider(), and wxAuiManager declares GetArtProvider (already bound). The
// audit classifies the sample-local accessor in `IsSampleLocalBorrowedAccessor`, so no
// wxAuiManager member is added here.

// wxScrolledCanvas is a typedef of wxScrolled<wxWindow> and had no model block, so the
// wxBackstageItemList -> wxScrolledCanvas parent link stopped at a dead end. Declaring the
// class with its real parent restores the chain: `wxScrolledCanvas::GetParent`
// (dnd/dnd.cpp:1927) resolves to wxWindow_GetParent and `wxBackstageItemList::SetMinSize`
// (ribbon/ribbondemo.cpp:940) to wxWindow_SetMinSize, with no duplicate export.
TClassDefExtend(wxScrolledCanvas, wxWindow)

    // wxGLCanvas::GetSwapInterval / SetSwapInterval (wx/glcanvas.h:280,298; opengl/cube/cube.cpp
    // 578/612). Both return/accept the SwapInterval enum, which crosses as int.
    TClassDefExtend(wxGLCanvas,
                    wxScrolledWindow) int wxGLCanvas_GetSwapInterval(TSelf(wxGLCanvas) pObject);
int wxGLCanvas_SetSwapInterval(TSelf(wxGLCanvas) pObject, int interval);

// wxGLContext::IsOK (wx/glcanvas.h:203; opengl/pyramid/pyramid.cpp:401).
TClassDef(wxGLContext) TBool wxGLContext_IsOK(TSelf(wxGLContext) pObject);

// wxDataObject::GetAllFormats (wx/dataobj.h:223; dnd/dnd.cpp:568). The caller owns the
// wxDataFormat array and must size it from GetFormatCount(direction).
TClassDef(wxDataObject) void wxDataObject_GetAllFormats(TSelf(wxDataObject) pObject,
                                                        TClass(wxDataFormat) formats,
                                                        int direction);

// wxBitmap::CreateWithLogicalSize (wx/bitmap.h:194; stylus/stylus.cpp:137).
TClassDefExtend(wxBitmap, wxGDIObject) TBool
    wxBitmap_CreateWithLogicalSize(TSelf(wxBitmap) pObject, int width, int height, double scale);

// wxTextCtrl::EnableProofCheck() (wx/textctrl.h:924; text/text.cpp:1161 passes the default
// options, so the no-argument form is the exact call the sample makes).
TClassDefExtend(wxTextCtrl, wxControl) TBool wxTextCtrl_EnableProofCheck(TSelf(wxTextCtrl) pObject);

// wxFileSystemWatcher::AddTree (wx/fswatcher.h:316; fswatcher/fswatcher.cpp:387).
TClassDefExtend(wxFileSystemWatcher, wxFileSystemWatcherBase) TBool
    wxFileSystemWatcher_AddTree(TSelf(wxFileSystemWatcher) pObject, TClass(wxFileName) path,
                                int events, TClass(wxString) filespec);

// wxListCtrl::SetColumnsOrder (wx/listbase.h:416; listctrl/listtest.cpp:832).
TClassDefExtend(wxListCtrl, wxControl) TBool
    wxListCtrl_SetColumnsOrder(TSelf(wxListCtrl) pObject, TClass(wxArrayInt) order);

// wxWebRequest base members (wx/webrequest.h:236,251,265,267; webrequest/webrequest.cpp).
TClassDefExtend(wxWebRequest, wxWebRequestBase) TBool
    wxWebRequest_IsOk(TSelf(wxWebRequest) pObject);
void wxWebRequest_SetStorage(TSelf(wxWebRequest) pObject, int storage);
TInt64 wxWebRequest_GetBytesReceived(TSelf(wxWebRequest) pObject);
TInt64 wxWebRequest_GetBytesExpectedToReceive(TSelf(wxWebRequest) pObject);

// wxWebResponse (wx/webrequest.h:93-123; webrequest.cpp:284,288,303). The class had no block
// of its own; the string returns are dup'ed UTF-8 per plan §6.3.
TClassDef(wxWebResponse) TString wxWebResponse_AsString(TSelf(wxWebResponse) pObject);
TInt64 wxWebResponse_GetContentLength(TSelf(wxWebResponse) pObject);
TString wxWebResponse_GetSuggestedFileName(TSelf(wxWebResponse) pObject);

// wxWebSessionBase::EnablePersistentStorage (wx/webrequest.h:427; webrequest.cpp:205).
TClassDefExtend(wxWebSession, wxWebSessionBase) TBool
    wxWebSession_EnablePersistentStorage(TSelf(wxWebSession) pObject, TBool enable);

// wxWebViewConfiguration::EnablePersistentStorage (wx/webview.h:174; webview.cpp:503).
TClassDefExtend(wxWebViewConfiguration, wxObject) TBool
    wxWebViewConfiguration_EnablePersistentStorage(TSelf(wxWebViewConfiguration) pObject,
                                                   TBool enable);

// kwxWebViewHistory -- the container form of wxWebView::GetBackwardHistory() /
// GetForwardHistory() (wx/webview.h:328-329), which return
// wxVector<wxSharedPtr<wxWebViewHistoryItem>>. The helper owns the vector for its lifetime
// and lends each item out (the kwxDocVector precedent, plan §6.0 container rule).
TClassDef(kwxWebViewHistory) TClass(kwxWebViewHistory)
    kwxWebViewHistory_Create(TClass(wxWebView) web_view, TBool backward);
void kwxWebViewHistory_Delete(TSelf(kwxWebViewHistory) pObject);
size_t kwxWebViewHistory_GetCount(TSelf(kwxWebViewHistory) pObject);
TClass(wxWebViewHistoryItem)
    kwxWebViewHistory_GetItem(TSelf(kwxWebViewHistory) pObject, size_t index);

// wxWebView history/script/PDF members (wx/webview.h:264,280,298,328-330;
// webview/webview.cpp:1079,1360,1373,1448,1556,1785).
TClassDefExtend(wxWebView, wxControl) TClassOwned(kwxWebViewHistory)
    wxWebView_GetBackwardHistory(TSelf(wxWebView) pObject);
TClassOwned(kwxWebViewHistory) wxWebView_GetForwardHistory(TSelf(wxWebView) pObject);
void wxWebView_LoadHistoryItem(TSelf(wxWebView) pObject, TClass(wxWebViewHistoryItem) item);
void wxWebView_EnableBrowserAcceleratorKeys(TSelf(wxWebView) pObject, TBool enable);
TBool wxWebView_PrintToPDF(TSelf(wxWebView) pObject, TClass(wxString) filePath);
void wxWebView_RunScriptAsync(TSelf(wxWebView) pObject, TClass(wxString) javascript);

// wxWebViewHandlerResponse::Finish(const wxString&) (wx/webview.h:140;
// webview/webview.cpp:340). The generated block spells the (text, conv) overload Finish2.
TClassDef(wxWebViewHandlerResponse) void wxWebViewHandlerResponse_Finish(
    TSelf(wxWebViewHandlerResponse) pObject, TClass(wxString) text);

// ===========================================================================
// Phase 6 residual wave R8a (plan §6.1): the remaining application members.
// The wxApp block repeats the wxAppConsoleBase accessors because the model links
// wxApp directly to wxEvtHandler, not through wxAppConsoleBase -- the per-class
// base treatment already documented above for CheckBuildOptions/GetInstance.
// ===========================================================================

// The non-virtual accessors/mutators of wxAppConsoleBase (wx/app.h:142-282,
// 365-497).  Every remaining virtual is a plan §6.2 hook candidate and is
// recorded in include/gen/kwx_exclusions.tsv instead.
TClassDefExtend(wxAppConsoleBase, wxEvtHandler) TString
    wxAppConsoleBase_GetClassName(TSelf(wxAppConsoleBase) pObject);
TString wxAppConsoleBase_GetVendorDisplayName(TSelf(wxAppConsoleBase) pObject);
void wxAppConsoleBase_SetClassName(TSelf(wxAppConsoleBase) pObject, TClass(wxString) name);
void wxAppConsoleBase_SetVendorDisplayName(TSelf(wxAppConsoleBase) pObject, TClass(wxString) name);
int wxAppConsoleBase_GetErrorExitCode(TSelf(wxAppConsoleBase) pObject);
TClass(wxEventLoopBase) wxAppConsoleBase_GetMainLoop(TSelf(wxAppConsoleBase) pObject);
TClass(wxAppTraits) wxAppConsoleBase_GetTraits(TSelf(wxAppConsoleBase) pObject);
TBool wxAppConsoleBase_HasPendingEvents(TSelf(wxAppConsoleBase) pObject);
void wxAppConsoleBase_SuspendProcessingOfPendingEvents(TSelf(wxAppConsoleBase) pObject);
void wxAppConsoleBase_ResumeProcessingOfPendingEvents(TSelf(wxAppConsoleBase) pObject);
int wxAppConsoleBase_CallOnExit(TSelf(wxAppConsoleBase) pObject);
int wxAppConsoleBase_GetFatalErrorExitCode();
void wxAppConsoleBase_SetFatalErrorExitCode(int code);
TClass(wxAppTraits) wxAppConsoleBase_GetTraitsIfExists();
TBool wxAppConsoleBase_IsMainLoopRunning();

TClassDefExtend(wxApp, wxEvtHandler) TString wxApp_GetClassName(TSelf(wxApp) pObject);
TString wxApp_GetVendorDisplayName(TSelf(wxApp) pObject);
void wxApp_SetClassName(TSelf(wxApp) pObject, TClass(wxString) name);
void wxApp_SetVendorDisplayName(TSelf(wxApp) pObject, TClass(wxString) name);
int wxApp_GetErrorExitCode(TSelf(wxApp) pObject);
TClass(wxEventLoopBase) wxApp_GetMainLoop(TSelf(wxApp) pObject);
TBool wxApp_HasPendingEvents(TSelf(wxApp) pObject);
void wxApp_SuspendProcessingOfPendingEvents(TSelf(wxApp) pObject);
void wxApp_ResumeProcessingOfPendingEvents(TSelf(wxApp) pObject);
int wxApp_CallOnExit(TSelf(wxApp) pObject);
int wxApp_GetFatalErrorExitCode();
void wxApp_SetFatalErrorExitCode(int code);
TClass(wxAppTraits) wxApp_GetTraitsIfExists();
TBool wxApp_IsMainLoopRunning();
TBool wxApp_GetUseBestVisual(TSelf(wxApp) pObject);
// forceTrueColour is the second C++ parameter of SetUseBestVisual (default false).
void wxApp_SetUseBestVisual(TSelf(wxApp) pObject, TBool flag, TBool force_true_colour);
// MSW-only in wxWidgets; the body is guarded.
void wxApp_MSWProcessPendingEventsIfNeeded(TSelf(wxApp) pObject);
TClass(wxApp) wxApp_GetGUIInstance();
TClass(wxWindow) wxApp_GetMainTopWindow();
TBool wxApp_IsRegisteredClassName(TClass(wxString) name);
void wxApp_UnregisterWindowClasses();
