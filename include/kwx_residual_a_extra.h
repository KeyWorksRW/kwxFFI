#pragma once

// Phase 6 residual wave R8a (plan §6.1): the remaining public members of the application,
// document/view, printing, help and dialog families whose declaring class had no export.
//
// Bodies live in src/kwx_residual_app.cpp (the app/printing/docview/help bodies) and in the
// file that already owns the family for the classes below that have one
// (src/wx_thread_extra.cpp, src/wx_process.cpp, src/wx_messagedialog.cpp).
//
// kwxgen merges repeated `TClassDef`/`TClassDefExtend` blocks, so a block here adds members to
// the class's existing block instead of redefining it.
//
// Ownership follows docs/expressiveness.md and plan §6.3: a `TString` return is a dup'ed
// UTF-8 `char*` released with wxCFree, a `TClassOwned` return is freshly allocated, an in-place
// setter returns void, and a defaulted C++ parameter is passed explicitly.

// ---------------------------------------------------------------------------
// wxCmdLineParser -- the two portable constructors and the members the samples reach.
// ---------------------------------------------------------------------------
TClassDef(wxCmdLineParser) TClass(wxCmdLineParser)
    wxCmdLineParser_CreateFromArgv(TArrayString(argc, argv));
TClass(wxCmdLineParser) wxCmdLineParser_CreateFromString(TClass(wxString) cmdline);
void wxCmdLineParser_AddLongSwitch(TSelf(wxCmdLineParser) pObject, TClass(wxString) long_name,
                                   TClass(wxString) desc, int flags);
TBool wxCmdLineParser_AreLongOptionsEnabled(TSelf(wxCmdLineParser) pObject);
void wxCmdLineParser_DisableLongOptions(TSelf(wxCmdLineParser) pObject);
void wxCmdLineParser_EnableLongOptions(TSelf(wxCmdLineParser) pObject, TBool enable);
// The caller owns the out value (a wxString it passes in) and the returned success flag.
TBool wxCmdLineParser_FoundDouble(TSelf(wxCmdLineParser) pObject, TClass(wxString) name,
                                  TDoubleOut value);
TBool wxCmdLineParser_FoundLong(TSelf(wxCmdLineParser) pObject, TClass(wxString) name,
                                TLongOut value);
TBool wxCmdLineParser_FoundStr(TSelf(wxCmdLineParser) pObject, TClass(wxString) name,
                               TClass(wxString) value);
void wxCmdLineParser_Reset(TSelf(wxCmdLineParser) pObject);
void wxCmdLineParser_SetCmdLine(TSelf(wxCmdLineParser) pObject, TClass(wxString) cmdline);
void wxCmdLineParser_SetCmdLineArgv(TSelf(wxCmdLineParser) pObject, TArrayString(argc, argv));
void wxCmdLineParser_SetLogo(TSelf(wxCmdLineParser) pObject, TClass(wxString) logo);
void wxCmdLineParser_SetSwitchChars(TSelf(wxCmdLineParser) pObject, TClass(wxString) switch_chars);
void wxCmdLineParser_SetUsageSynopsis(TSelf(wxCmdLineParser) pObject, TClass(wxString) synopsis);

// ---------------------------------------------------------------------------
// wxDocument -- the accessors and mutators; every remaining virtual is a plan §6.2 hook
// candidate and is recorded in include/gen/kwx_exclusions.tsv instead.
// ---------------------------------------------------------------------------
TClassDefExtend(wxDocument, wxEvtHandler) void wxDocument_Activate(TSelf(wxDocument) pObject);
TString wxDocument_GetDocumentName(TSelf(wxDocument) pObject);
TBool wxDocument_GetDocumentSaved(TSelf(wxDocument) pObject);
TString wxDocument_GetTitle(TSelf(wxDocument) pObject);
TBool wxDocument_IsChildDocument(TSelf(wxDocument) pObject);
void wxDocument_SetDocumentName(TSelf(wxDocument) pObject, TClass(wxString) name);
void wxDocument_SetDocumentSaved(TSelf(wxDocument) pObject, TBool saved);
void wxDocument_SetTitle(TSelf(wxDocument) pObject, TClass(wxString) title);

// ---------------------------------------------------------------------------
// wxView
// ---------------------------------------------------------------------------
TClassDefExtend(wxView, wxEvtHandler) TClass(wxDocManager)
    wxView_GetDocumentManager(TSelf(wxView) pObject);
TString wxView_GetViewName(TSelf(wxView) pObject);
void wxView_SetViewName(TSelf(wxView) pObject, TClass(wxString) name);

// ---------------------------------------------------------------------------
// wxDocManager
// ---------------------------------------------------------------------------
TClassDefExtend(wxDocManager, wxEvtHandler) TClass(wxDocument)
    wxDocManager_FindDocumentByPath(TSelf(wxDocManager) pObject, TClass(wxString) path);
TClass(wxView) wxDocManager_GetAnyUsableView(TSelf(wxDocManager) pObject);
TString wxDocManager_GetLastDirectory(TSelf(wxDocManager) pObject);
void wxDocManager_SetLastDirectory(TSelf(wxDocManager) pObject, TClass(wxString) dir);

// ---------------------------------------------------------------------------
// wxDocTemplate
// ---------------------------------------------------------------------------
TClassDefExtend(wxDocTemplate, wxObject) TBool
    wxDocTemplate_IsVisible(TSelf(wxDocTemplate) pObject);
void wxDocTemplate_SetDefaultExtension(TSelf(wxDocTemplate) pObject, TClass(wxString) extension);
void wxDocTemplate_SetDescription(TSelf(wxDocTemplate) pObject, TClass(wxString) descr);
void wxDocTemplate_SetFlags(TSelf(wxDocTemplate) pObject, long flags);

// ---------------------------------------------------------------------------
// wxCommand -- Do()/Undo() are pure virtual, so the class itself is not constructible from a
// port; the remaining members are recorded in the exclusion ledger.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// wxPrintout -- the non-virtual geometry accessors and display mapping.
// ---------------------------------------------------------------------------
TClassDefExtend(wxPrintout, wxObject) TClassOwned(wxRect)
    wxPrintout_GetLogicalPageRect(TSelf(wxPrintout) pObject);
TClassOwned(wxRect) wxPrintout_GetLogicalPaperRect(TSelf(wxPrintout) pObject);
TClassOwned(wxRect) wxPrintout_GetPaperRectPixels(TSelf(wxPrintout) pObject);
TClass(wxPrintPreview) wxPrintout_GetPreview(TSelf(wxPrintout) pObject);
void wxPrintout_MapScreenSizeToDevice(TSelf(wxPrintout) pObject);
void wxPrintout_MapScreenSizeToPaper(TSelf(wxPrintout) pObject);

// ---------------------------------------------------------------------------
// wxPreviewFrame
// ---------------------------------------------------------------------------
TClassDefExtend(wxPreviewFrame, wxFrame) TClass(wxPreviewControlBar)
    wxPreviewFrame_GetControlBar(TSelf(wxPreviewFrame) pObject);

// ---------------------------------------------------------------------------
// wxPrintData -- the portable value accessors.  The native-data and private-blob members do
// not cross (see the exclusion ledger).
// ---------------------------------------------------------------------------
TClassDefExtend(wxPrintData, wxObject) int wxPrintData_GetBin(TSelf(wxPrintData) pObject);
int wxPrintData_GetMedia(TSelf(wxPrintData) pObject);
int wxPrintData_GetPrivDataLen(TSelf(wxPrintData) pObject);
TBool wxPrintData_IsOk(TSelf(wxPrintData) pObject);
TBool wxPrintData_IsOrientationReversed(TSelf(wxPrintData) pObject);
TBool wxPrintData_Ok(TSelf(wxPrintData) pObject);
void wxPrintData_SetMedia(TSelf(wxPrintData) pObject, int media);
void wxPrintData_SetOrientationReversed(TSelf(wxPrintData) pObject, TBool reversed);

// ---------------------------------------------------------------------------
// wxPrintDialogData
// ---------------------------------------------------------------------------
TClassDefExtend(wxPrintDialogData, wxObject) TBool
    wxPrintDialogData_GetEnableCurrentPage(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetMaxPageRanges(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetSpecifiedPages(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_IsOk(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_Ok(TSelf(wxPrintDialogData) pObject);
void wxPrintDialogData_SetCurrentPage(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_SetMaxPageRanges(TSelf(wxPrintDialogData) pObject, int max_page_ranges);

// ---------------------------------------------------------------------------
// wxPageSetupDialogData
// ---------------------------------------------------------------------------
TClassDefExtend(wxPageSetupDialogData, wxObject) TBool
    wxPageSetupDialogData_IsOk(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_Ok(TSelf(wxPageSetupDialogData) pObject);

// ---------------------------------------------------------------------------
// wxMessageDialog -- labels/state accessors plus the MSW-only message font.
// ---------------------------------------------------------------------------
TClassDefExtend(wxMessageDialog, wxDialog) TString
    wxMessageDialog_GetCancelLabel(TSelf(wxMessageDialog) pObject);
TString wxMessageDialog_GetCaption(TSelf(wxMessageDialog) pObject);
TString wxMessageDialog_GetHelpLabel(TSelf(wxMessageDialog) pObject);
long wxMessageDialog_GetMessageDialogStyle(TSelf(wxMessageDialog) pObject);
TString wxMessageDialog_GetNoLabel(TSelf(wxMessageDialog) pObject);
TString wxMessageDialog_GetOKLabel(TSelf(wxMessageDialog) pObject);
TString wxMessageDialog_GetYesLabel(TSelf(wxMessageDialog) pObject);
TBool wxMessageDialog_HasCustomLabels(TSelf(wxMessageDialog) pObject);
void wxMessageDialog_SetMessageDialogStyle(TSelf(wxMessageDialog) pObject, long style);
// MSW-only in wxWidgets; the body is guarded and returns the default font elsewhere.
TClassOwned(wxFont) wxMessageDialog_GetMessageFont();

// ---------------------------------------------------------------------------
// wxContextHelp
// ---------------------------------------------------------------------------
TClassDefExtend(wxContextHelp, wxObject) TBool
    wxContextHelp_EventLoop(TSelf(wxContextHelp) pObject);
void wxContextHelp_SetStatus(TSelf(wxContextHelp) pObject, TBool status);

// ---------------------------------------------------------------------------
// wxHelpControllerBase -- GetParentWindow is a plain accessor; it resolves for every help
// controller through the model parent chain.
// ---------------------------------------------------------------------------
TClassDefExtend(wxHelpControllerBase, wxObject) TClass(wxWindow)
    wxHelpControllerBase_GetParentWindow(TSelf(wxHelpControllerBase) pObject);

// ---------------------------------------------------------------------------
// wxPlatform -- the generated block spells the second and later overloads with a numeric
// suffix (`wxPlatform_IfNot2`), which the member inventory cannot attribute to `IfNot`
// because the next character is not upper case.  These typed aliases pair the declarations
// and forward to the same C++ static/method.
// ---------------------------------------------------------------------------
TClassDef(wxPlatform) TClassOwned(wxPlatform) wxPlatform_IfNotInt(int platform, int value);
TClassOwned(wxPlatform) wxPlatform_IfNotDouble(int platform, double value);
TClassOwned(wxPlatform) wxPlatform_IfNotStr(int platform, TClass(wxString) value);
TClass(wxPlatform) wxPlatform_ElseIfNotInt(TSelf(wxPlatform) pObject, int platform, int value);
TClass(wxPlatform)
    wxPlatform_ElseIfNotDouble(TSelf(wxPlatform) pObject, int platform, double value);
TClass(wxPlatform)
    wxPlatform_ElseIfNotStr(TSelf(wxPlatform) pObject, int platform, TClass(wxString) value);

// ---------------------------------------------------------------------------
// wxStopWatch
// ---------------------------------------------------------------------------
TClassDef(wxStopWatch) TInt64 wxStopWatch_TimeInMicro(TSelf(wxStopWatch) pObject);

// ---------------------------------------------------------------------------
// wxInitializer -- the default constructor is the portable form; the argc/argv constructors
// stay in the exclusion ledger.
// ---------------------------------------------------------------------------
TClassDef(wxInitializer) TClass(wxInitializer) wxInitializer_Create();

// ---------------------------------------------------------------------------
// wxTimer -- the state accessors; Notify() is a virtual hook candidate and stays in the ledger.
// ---------------------------------------------------------------------------
TClassDefExtend(wxTimer, wxEvtHandler) int wxTimer_GetId(TSelf(wxTimer) pObject);
TClass(wxEvtHandler) wxTimer_GetOwner(TSelf(wxTimer) pObject);
