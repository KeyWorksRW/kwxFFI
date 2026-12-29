#pragma once

#include "kwx_types.h"
// EXPORT is used by the module headers included below. kwx_def.h must precede them so
// a plain C translation unit (e.g. the cgo preamble) sees the macro definition.
#include "kwx_def.h"

// Generated scaffold (`kwxgen surface-gen`). The files are empty until a class's
// hand-written block is removed in the same change that adds it to
// src/kwx_surface_classes.txt -- a class must never be declared twice. Never edit them by
// hand; change the generator or src/kwx_surface_annotations.tsv.
#include "gen/kwx_gen_classes.h"

#include "kwx_accessible.h"
#include "kwx_aui_serializer.h"
#include "kwx_classes_sync.h"
#include "kwx_combo_extra.h"
#include "kwx_console.h"
#include "kwx_core_extra.h"
#include "kwx_custom_background.h"
#include "kwx_date_locale_extra.h"
#include "kwx_debugreport.h"
#include "kwx_dialogs_extra.h"
#include "kwx_file_stream_extra.h"
#include "kwx_gesture_extra.h"
#include "kwx_grid_extra.h"
#include "kwx_hook_exports.h"
#include "kwx_html.h"
#include "kwx_log.h"
#include "kwx_methods_gdi.h"
#include "kwx_methods_views.h"
#include "kwx_methods_window.h"
#include "kwx_msaa.h"
#include "kwx_msw_aliases.h"
#include "kwx_net_extra.h"
#include "kwx_platform_aliases.h"
#include "kwx_process.h"
#include "kwx_propgrid_extra.h"
#include "kwx_propgrid_hooks.h"
#include "kwx_regex_xml_extra.h"
#include "kwx_residual_a_extra.h"
#include "kwx_ribbon_extra.h"
#include "kwx_richtext.h"
#include "kwx_richtext_hooks.h"
#include "kwx_spec_residual.h"
#include "kwx_stc_extra.h"
#include "kwx_surface_residual_extra.h"
#include "kwx_thread_extra.h"
#include "kwx_value_extra.h"
#include "kwx_xrc_extra.h"

// Classes named only by a TClass/TSelf signature type in this header set. They have no
// wrapper block of their own, but a binding generator needs the name so the pointer gets
// a wrapper type instead of an anonymous handle.
// clang-format off
// wxItemAttr is what wxDataViewCtrl_SetHeaderAttr / wxListCtrl_SetHeaderAttr take.
// Its three getters return a borrowed pointer to a member: valid only while the
// attribute lives.
TClassDef(wxItemAttr)
    TClass(wxItemAttr) wxItemAttr_Create();
    void wxItemAttr_Copy(TSelf(wxItemAttr) pObject, TClass(wxItemAttr) other);
    void wxItemAttr_Delete(TSelf(wxItemAttr) pObject);
    void wxItemAttr_SetTextColour(TSelf(wxItemAttr) pObject, TClass(wxColour) colour);
    void wxItemAttr_SetBackgroundColour(TSelf(wxItemAttr) pObject, TClass(wxColour) colour);
    void wxItemAttr_SetFont(TSelf(wxItemAttr) pObject, TClass(wxFont) font);
    TBool wxItemAttr_HasTextColour(TSelf(wxItemAttr) pObject);
    TBool wxItemAttr_HasBackgroundColour(TSelf(wxItemAttr) pObject);
    TBool wxItemAttr_HasFont(TSelf(wxItemAttr) pObject);
    TBool wxItemAttr_HasColours(TSelf(wxItemAttr) pObject);
    TClass(wxColour) wxItemAttr_GetTextColour(TSelf(wxItemAttr) pObject);
    TClass(wxColour) wxItemAttr_GetBackgroundColour(TSelf(wxItemAttr) pObject);
    TClass(wxFont) wxItemAttr_GetFont(TSelf(wxItemAttr) pObject);
TClassDef(wxOverlay)
// An overlay is initialised automatically by wxOverlayDC / wxDCOverlay. Reset() clears it
// without restoring the previous state. SetOpacity(-1) selects per-pixel alpha and must
// be called before the DC is created; otherwise pass 0-255 for a constant alpha. The
// object is caller-owned: release it with wxOverlay_Delete, and never while a
// wxOverlayDC created from it is still alive.
TClass(wxOverlay) wxOverlay_Create();
void wxOverlay_Delete(TSelf(wxOverlay) pObject);
void wxOverlay_Reset(TSelf(wxOverlay) pObject);
void wxOverlay_SetOpacity(TSelf(wxOverlay) pObject, int alpha);
TClassDef(wxHtmlWindowInterface)
TClassDef(wxOwnerDrawn)
TClassDefExtend(wxGridCellAttrProvider, wxClientDataContainer)
TClassDefExtend(wxToolBarToolBase, wxObject)
TClassDefExtend(wxWebViewConfiguration, wxObject)
// kwxArtProv -- a custom art provider a binding installs and then pushes.
//
// A ...WithData callback has the type
//
//     void (*)(void* data, void* pId, void* pClient)
//
// `data` is the per-hook token given to kwxArtProv_SetOnCreateBitmapWithData -- not
// the pObject passed to kwxArtProv_Create. `pId` and `pClient` are NUL-terminated
// UTF-8 const char* strings valid only for the duration of the call; copy them if
// you need them afterwards. The requested size is read from inside the callback
// with kwxArtProv_GetRequestedWidth / kwxArtProv_GetRequestedHeight, and the bitmap
// is published with kwxArtProv_SetCreateBitmapResult, which copies it -- you keep
// ownership of the wxBitmap* you publish and may delete it as soon as that setter
// returns. A callback that publishes nothing yields the null bitmap and lets the
// rest of the provider stack continue. A ...WithData callback takes precedence over
// the plain typed callback passed to kwxArtProv_Create; a NULL pFunction clears it.
//
// Push adds the provider to the TOP of the provider stack, PushBack to the BOTTOM.
// Both hand ownership of the helper to wxWidgets, which deletes it on Pop()/Delete(),
// so kwxArtProv_Release on a pushed helper only detaches it.
TClassDefExtend(kwxArtProv, wxArtProvider) TClass(kwxArtProv)
    kwxArtProv_Create(void* pObject, void* callback);
void kwxArtProv_Release(TSelf(kwxArtProv) pObject);
void kwxArtProv_Push(TSelf(kwxArtProv) pObject);
void kwxArtProv_PushBack(TSelf(kwxArtProv) pObject);
void kwxArtProv_SetOnCreateBitmapWithData(TSelf(kwxArtProv) pObject, void* pFunction, void* data);
int kwxArtProv_GetRequestedWidth(TSelf(kwxArtProv) pObject);
int kwxArtProv_GetRequestedHeight(TSelf(kwxArtProv) pObject);
void kwxArtProv_SetCreateBitmapResult(TSelf(kwxArtProv) pObject, TClass(wxBitmap) bitmap);
// clang-format on

TClassDefExtend(kwxClient, wxClient) TClass(kwxClient)
    kwxClient_Create(void* kwxObject, void* connectFunc);
void kwxClient_Delete(TSelf(kwxClient) pObject);
void kwxClient_MakeConnection(TSelf(kwxClient) pObject, TClass(wxString) host,
                              TClass(wxServer) server, TClass(wxString) topic);

// kwxCommand -- a command whose Do()/Undo() the binding implements.
//
// The `callback` handed to kwxCommand_Create has the type
//
//     void (*)(void* pObject, int undo)
//
// `undo` is 0 for Do() and 1 for Undo(). Every language runtime's callback thunk returns
// void, so the callback reports its outcome with kwxCommand_SetDoResult before it returns:
// Do()/Undo() return the published value instead of the thunk's (indeterminate) return.
// A callback that publishes nothing is treated as success, because
// wxCommandProcessor::Submit() deletes a command whose Do() returns false -- publishing
// false is only correct when the callback also reverted its own change to the model.
TClassDefExtend(kwxCommand, wxCommand) TBool kwxCommand_CanUndo(TSelf(kwxCommand) pObject);
TClass(kwxCommand)
    kwxCommand_Create(int canUndo, TClass(wxString) name, void* pObject, void* callback);
void kwxCommand_Delete(TSelf(kwxCommand) pObject);
TClass(wxString) kwxCommand_GetName(TSelf(kwxCommand) pObject);
void kwxCommand_SetDoResult(TSelf(kwxCommand) pObject, TBool result);

TClassDefExtend(kwxConnection, wxConnection) int kwxConnection_Advise(TSelf(kwxConnection) pObject,
                                                                      TClass(wxString) item,
                                                                      void* data, int size,
                                                                      int format);
void kwxConnection_Compress(TSelf(kwxConnection) pObject, int enable);
TClass(kwxConnection) kwxConnection_Create(void* pObject, void* buffer, int size);
TClass(kwxConnection) kwxConnection_CreateDefault();
void kwxConnection_Delete(TSelf(kwxConnection) pObject);
TBool kwxConnection_Disconnect(TSelf(kwxConnection) pObject);
TBool kwxConnection_Execute(TSelf(kwxConnection) pObject, TClass(wxString) data, int size,
                            int format);
TBool kwxConnection_Poke(TSelf(kwxConnection) pObject, TClass(wxString) item, void* data, int size,
                         int format);
void* kwxConnection_Request(TSelf(kwxConnection) pObject, TClass(wxString) item,
                            TClass(wxSize) size, int format);
void kwxConnection_SetOnAdvise(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnDisconnect(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnExecute(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnPoke(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnRequest(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnStartAdvise(TSelf(kwxConnection) pObject, void* pFunction);
void kwxConnection_SetOnStopAdvise(TSelf(kwxConnection) pObject, void* pFunction);
// Result publisher for the value-returning callbacks (OnAdvise / OnDisconnect / OnExecute /
// OnPoke / OnRequest / OnStartAdvise / OnStopAdvise); a runtime whose callback trampoline
// cannot return a value publishes the answer here instead.  For OnRequest the published
// pointer is borrowed and the callback's own return value keeps its ownership rule.
void kwxConnection_SetHookResult(TSelf(kwxConnection) pObject, void* result);
TBool kwxConnection_StartAdvise(TSelf(kwxConnection) pObject, TClass(wxString) item);
TBool kwxConnection_StopAdvise(TSelf(kwxConnection) pObject, TClass(wxString) item);

TClassDef(kwxDragDataObject) TClass(kwxDragDataObject)
    kwxDragDataObject_Create(void* pObject, TClass(wxString) format, void* fnGetDataSize,
                             void* fnGetDataHere, void* fnSetData);
void kwxDragDataObject_Delete(TSelf(kwxDragDataObject) pObject);

// ---- Uniform drop-hook family -------------------------------------------------
// A runtime owns exactly one native thunk, void (*)(void* data, void* arg1, void* arg2),
// so every hook of the three drop-target helpers below is installable in that shape.
// For a drag hook arg1/arg2 are the drop x and y delivered as (void*)(intptr_t)value,
// the incoming wxDragResult is GetDropResult(), and the text or files the drop carries
// are GetDropText()/GetDropFiles(). The answer is published with Set…Result from inside
// the hook call. A hook that publishes nothing behaves like the base class: a drag hook
// answers the incoming result, a bool hook answers false. The pFunction argument of the
// existing Create exports may be null.
TClassDefExtend(kwxDropTarget, wxDropTarget) TClass(kwxDropTarget)
    kwxDropTarget_Create(void* pObject);
void kwxDropTarget_Delete(TSelf(kwxDropTarget) pObject);
void kwxDropTarget_SetOnData(TSelf(kwxDropTarget) pObject, void* pFunction);
void kwxDropTarget_SetOnDragOver(TSelf(kwxDropTarget) pObject, void* pFunction);
void kwxDropTarget_SetOnDrop(TSelf(kwxDropTarget) pObject, void* pFunction);
void kwxDropTarget_SetOnEnter(TSelf(kwxDropTarget) pObject, void* pFunction);
void kwxDropTarget_SetOnLeave(TSelf(kwxDropTarget) pObject, void* pFunction);
void kwxDropTarget_SetOnDataWithData(TSelf(kwxDropTarget) pObject, void* pFunction, void* data);
void kwxDropTarget_SetOnDropWithData(TSelf(kwxDropTarget) pObject, void* pFunction, void* data);
void kwxDropTarget_SetOnEnterWithData(TSelf(kwxDropTarget) pObject, void* pFunction, void* data);
void kwxDropTarget_SetOnDragOverWithData(TSelf(kwxDropTarget) pObject, void* pFunction, void* data);
void kwxDropTarget_SetOnLeaveWithData(TSelf(kwxDropTarget) pObject, void* pFunction, void* data);
void kwxDropTarget_SetDataResult(TSelf(kwxDropTarget) pObject, int result);
void kwxDropTarget_SetDropResult(TSelf(kwxDropTarget) pObject, int result);
void kwxDropTarget_SetEnterResult(TSelf(kwxDropTarget) pObject, int result);
void kwxDropTarget_SetDragOverResult(TSelf(kwxDropTarget) pObject, int result);
// The incoming wxDragResult of the hook currently running.
int kwxDropTarget_GetDropResult(TSelf(kwxDropTarget) pObject);

TClassDefExtend(kwxFileDropTarget, wxFileDropTarget) TClass(kwxFileDropTarget)
    kwxFileDropTarget_Create(void* pObject, void* pFunction);
void kwxFileDropTarget_Delete(TSelf(kwxFileDropTarget) pObject);
void kwxFileDropTarget_SetOnData(TSelf(kwxFileDropTarget) pObject, void* pFunction);
void kwxFileDropTarget_SetOnDragOver(TSelf(kwxFileDropTarget) pObject, void* pFunction);
void kwxFileDropTarget_SetOnDrop(TSelf(kwxFileDropTarget) pObject, void* pFunction);
void kwxFileDropTarget_SetOnEnter(TSelf(kwxFileDropTarget) pObject, void* pFunction);
void kwxFileDropTarget_SetOnLeave(TSelf(kwxFileDropTarget) pObject, void* pFunction);
void kwxFileDropTarget_SetOnDataWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                         void* data);
void kwxFileDropTarget_SetOnDropWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                         void* data);
void kwxFileDropTarget_SetOnEnterWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                          void* data);
void kwxFileDropTarget_SetOnDragOverWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                             void* data);
void kwxFileDropTarget_SetOnLeaveWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                          void* data);
void kwxFileDropTarget_SetDataResult(TSelf(kwxFileDropTarget) pObject, int result);
void kwxFileDropTarget_SetDropResult(TSelf(kwxFileDropTarget) pObject, int result);
void kwxFileDropTarget_SetEnterResult(TSelf(kwxFileDropTarget) pObject, int result);
void kwxFileDropTarget_SetDragOverResult(TSelf(kwxFileDropTarget) pObject, int result);
int kwxFileDropTarget_GetDropResult(TSelf(kwxFileDropTarget) pObject);
void kwxFileDropTarget_SetOnDropFilesWithData(TSelf(kwxFileDropTarget) pObject, void* pFunction,
                                              void* data);
void kwxFileDropTarget_SetDropFilesResult(TSelf(kwxFileDropTarget) pObject, int result);
// owned: a newly allocated copy of the dropped files, released with wxArrayString_Delete
TClass(wxArrayString) kwxFileDropTarget_GetDropFiles(TSelf(kwxFileDropTarget) pObject);

TClassDefExtend(kwxGridTable, wxGridTableBase) TClass(kwxGridTable)
    kwxGridTable_Create(void* pObject, void* fnGetNumberRows, void* fnGetNumberCols,
                        void* fnGetValue, void* fnSetValue, void* fnIsEmptyCell, void* fnClear,
                        void* fnInsertRows, void* fnAppendRows, void* fnDeleteRows,
                        void* fnInsertCols, void* fnAppendCols, void* fnDeleteCols,
                        void* fnSetRowLabelValue, void* fnSetColLabelValue,
                        void* fnGetRowLabelValue, void* fnGetColLabelValue);
void kwxGridTable_Delete(TSelf(kwxGridTable) pObject);
TClass(wxGrid) kwxGridTable_GetView(TSelf(kwxGridTable) pObject);
void* kwxGridTable_SendTableMessage(TSelf(kwxGridTable) pObject, int id, int val1, int val2);
// ---- Phase 6: typed-value override hooks ----
// These extend the one existing kwxGridTable helper with the seven typed-value
// virtuals of wxGridTableBase (wx/generic/grid.h:1312-1322) rather than adding a
// second helper class for that base.
//
// Every value-returning override also honours a value published with
// kwxGridTable_SetHookResult, which a runtime whose callback trampoline cannot return a
// value uses instead; a publisher that is never called leaves the callback's own return
// value (and the wxGridTableBase fallback) in charge, exactly as before.
EXPORT void kwxGridTable_SetHookResult(TSelf(kwxGridTable) pObject, void* result);
EXPORT void kwxGridTable_SetOnGetTypeName(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnCanGetValueAs(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnCanSetValueAs(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnGetValueAsLong(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnGetValueAsBool(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnSetValueAsLong(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnSetValueAsBool(TSelf(kwxGridTable) pObject, void* pFunction);

TClassDef(wxGridTableBase) EXPORT
    void wxGridTableBase_SetOnGetTypeName(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnCanGetValueAs(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnCanSetValueAs(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnGetValueAsLong(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnGetValueAsBool(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnSetValueAsLong(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void wxGridTableBase_SetOnSetValueAsBool(TSelf(wxGridTableBase) pObject, void* pFunction);

// The seven virtuals the kwxGridTable constructor already takes as callbacks
// also need the two setters the matrix resolves an ovh row to.
EXPORT void kwxGridTable_SetOnGetNumberRows(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnGetNumberCols(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnGetValue(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnSetValue(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnIsEmptyCell(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnGetColLabelValue(TSelf(kwxGridTable) pObject, void* pFunction);
EXPORT void kwxGridTable_SetOnSetColLabelValue(TSelf(kwxGridTable) pObject, void* pFunction);

TClassDef(kwxGridTableBase) EXPORT
    void kwxGridTableBase_SetOnGetNumberRows(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnGetNumberCols(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnGetValue(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnSetValue(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnIsEmptyCell(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnGetColLabelValue(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnSetColLabelValue(TSelf(wxGridTableBase) pObject, void* pFunction);

// The matrix's kwx<suffix> spelling for the typed-value setters uses the base
// name, not the helper name, so those seven aliases are declared here too.
EXPORT void kwxGridTableBase_SetOnGetTypeName(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnCanGetValueAs(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnCanSetValueAs(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnGetValueAsLong(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnGetValueAsBool(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnSetValueAsLong(TSelf(wxGridTableBase) pObject, void* pFunction);
EXPORT void kwxGridTableBase_SetOnSetValueAsBool(TSelf(wxGridTableBase) pObject, void* pFunction);
// The base-name spelling of the same publisher, so a hook found through the
// wxGridTableBase alias resolves its result the way the kwxGridTable one does.
EXPORT void kwxGridTableBase_SetHookResult(TSelf(wxGridTableBase) pObject, void* result);

TClassDefExtend(kwxLog, wxLog) void kwxLog_AddTraceMask(TSelf(kwxLog) pObject, TString str);
TClass(kwxLog) kwxLog_Create(void* pObject, void* pFunction);
void kwxLog_Delete(TSelf(kwxLog) pObject);
// ---- Phase 6: DoLogRecord()/DoLogTextAtLevel() override hooks ----
// kwxLog already derives from wxLog, so these two virtuals were added to it
// instead of introducing a second helper class for the same base.  The
// <Base>_SetOn spellings the portability matrix also resolves are declared in
// the wxLog block of include/kwx_log.h.
EXPORT void kwxLog_SetOnDoLogRecord(TSelf(kwxLog) pObject, void* pFunction);
EXPORT void kwxLog_SetOnDoLogTextAtLevel(TSelf(kwxLog) pObject, void* pFunction);
void kwxLog_DontCreateOnDemand(TSelf(kwxLog) pObject);
TBool kwxLog_EnableLogging(TSelf(kwxLog) pObject, TBool doIt);
void kwxLog_Flush(TSelf(kwxLog) pObject);
void kwxLog_FlushActive(TSelf(kwxLog) pObject);
TClass(wxLog) kwxLog_GetActiveTarget();
void* kwxLog_GetTimestamp(TSelf(kwxLog) pObject);
TBool kwxLog_GetVerbose(TSelf(kwxLog) pObject);
TBool kwxLog_HasPendingMessages(TSelf(kwxLog) pObject);
TBool kwxLog_IsAllowedTraceMask(TSelf(kwxLog) pObject, TString mask);
TBool kwxLog_IsEnabled(TSelf(kwxLog) pObject);
void kwxLog_OnLog(TSelf(kwxLog) pObject, int level, void* szString, int timestamp);
void kwxLog_RemoveTraceMask(TSelf(kwxLog) pObject, TString str);
void kwxLog_Resume(TSelf(kwxLog) pObject);
void* kwxLog_SetActiveTarget(TSelf(kwxLog) pLogger);
void kwxLog_SetTimestamp(TSelf(kwxLog) pObject, TString timestamp);
void kwxLog_SetVerbose(TSelf(kwxLog) pObject, TBool bVerbose);
void kwxLog_Suspend(TSelf(kwxLog) pObject);

TClassDefExtend(kwxPreviewControlBar, wxPreviewControlBar) TClass(kwxPreviewControlBar)
    kwxPreviewControlBar_Create(void* preview, int buttons, TClass(wxWindow) parent, void* title,
                                TRect(x, y, width, height), int style);

TClassDefExtend(kwxPreviewFrame, wxPreviewFrame) TClass(kwxPreviewFrame)
    kwxPreviewFrame_Create(void* pObject, void* init, void* createCanvas, void* createToolbar,
                           void* preview, TClass(wxWindow) parent, void* title,
                           TRect(x, y, width, height), int style);
TClass(wxPreviewControlBar) kwxPreviewFrame_GetControlBar(TSelf(kwxPreviewFrame) pObject);
TClass(wxPreviewCanvas) kwxPreviewFrame_GetPreviewCanvas(TSelf(kwxPreviewFrame) pObject);
TClass(wxPrintPreview) kwxPreviewFrame_GetPrintPreview(TSelf(kwxPreviewFrame) pObject);
void kwxPreviewFrame_Initialize(TSelf(kwxPreviewFrame) pObject);
void kwxPreviewFrame_SetControlBar(TSelf(kwxPreviewFrame) pObject, void* obj);
void kwxPreviewFrame_SetPreviewCanvas(TSelf(kwxPreviewFrame) pObject, TClass(wxPreviewCanvas) obj);
void kwxPreviewFrame_SetPrintPreview(TSelf(kwxPreviewFrame) pObject, TClass(wxPrintPreview) obj);

TClassDefExtend(kwxServer, wxServer) TClass(kwxServer)
    kwxServer_Create(void* kwxObject, void* connectFunc);
void kwxServer_Delete(TSelf(kwxServer) pObject);
int kwxServer_Initialize(TSelf(kwxServer) pObject, TClass(wxString) name);

TClassDefExtend(kwxTextDropTarget, wxTextDropTarget) TClass(kwxTextDropTarget)
    kwxTextDropTarget_Create(void* pObject, void* pFunction);
void kwxTextDropTarget_Delete(TSelf(kwxTextDropTarget) pObject);
void kwxTextDropTarget_SetOnData(TSelf(kwxTextDropTarget) pObject, void* pFunction);
void kwxTextDropTarget_SetOnDragOver(TSelf(kwxTextDropTarget) pObject, void* pFunction);
void kwxTextDropTarget_SetOnDrop(TSelf(kwxTextDropTarget) pObject, void* pFunction);
void kwxTextDropTarget_SetOnEnter(TSelf(kwxTextDropTarget) pObject, void* pFunction);
void kwxTextDropTarget_SetOnLeave(TSelf(kwxTextDropTarget) pObject, void* pFunction);
void kwxTextDropTarget_SetOnDataWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                         void* data);
void kwxTextDropTarget_SetOnDropWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                         void* data);
void kwxTextDropTarget_SetOnEnterWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                          void* data);
void kwxTextDropTarget_SetOnDragOverWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                             void* data);
void kwxTextDropTarget_SetOnLeaveWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                          void* data);
void kwxTextDropTarget_SetDataResult(TSelf(kwxTextDropTarget) pObject, int result);
void kwxTextDropTarget_SetDropResult(TSelf(kwxTextDropTarget) pObject, int result);
void kwxTextDropTarget_SetEnterResult(TSelf(kwxTextDropTarget) pObject, int result);
void kwxTextDropTarget_SetDragOverResult(TSelf(kwxTextDropTarget) pObject, int result);
int kwxTextDropTarget_GetDropResult(TSelf(kwxTextDropTarget) pObject);
void kwxTextDropTarget_SetOnDropTextWithData(TSelf(kwxTextDropTarget) pObject, void* pFunction,
                                             void* data);
void kwxTextDropTarget_SetDropTextResult(TSelf(kwxTextDropTarget) pObject, int result);
// owned: a newly allocated copy of the dropped text, released with wxString_Delete
TClass(wxString) kwxTextDropTarget_GetDropText(TSelf(kwxTextDropTarget) pObject);

TClassDefExtend(kwxTextValidator, wxTextValidator) TClass(kwxTextValidator)
    kwxTextValidator_Create(void* pObject, void* pFunction, TStringVoid text, int style);

TClassDef(wxAcceleratorEntry) TClass(wxAcceleratorEntry)
    wxAcceleratorEntry_Create(int flags, int keyCode, int cmd);
void wxAcceleratorEntry_Delete(TSelf(wxAcceleratorEntry) pObject);
int wxAcceleratorEntry_GetCommand(TSelf(wxAcceleratorEntry) pObject);
int wxAcceleratorEntry_GetFlags(TSelf(wxAcceleratorEntry) pObject);
int wxAcceleratorEntry_GetKeyCode(TSelf(wxAcceleratorEntry) pObject);
void wxAcceleratorEntry_Set(TSelf(wxAcceleratorEntry) pObject, int flags, int keyCode, int cmd,
                            void* item);

TClassDef(wxAcceleratorTable) TClass(wxAcceleratorTable)
    wxAcceleratorTable_Create(int count, void* entries);
void wxAcceleratorTable_Delete(TSelf(wxAcceleratorTable) pObject);

TClassDefExtend(wxActivityIndicator, wxControl) TClass(wxActivityIndicator)
    wxActivityIndicator_Create(TClass(wxWindow) parent, int id, int x, int y, int width, int height,
                               int style);
TBool wxActivityIndicator_IsRunning(TSelf(wxActivityIndicator) self);
void wxActivityIndicator_Start(TSelf(wxActivityIndicator) self);
void wxActivityIndicator_Stop(TSelf(wxActivityIndicator) self);

TClassDefExtend(wxAnimation, wxObject) TClass(wxAnimation) wxAnimation_Create();
TClass(wxAnimation) wxAnimation_CreateFromFile(TClass(wxString) filename, int type);
void wxAnimation_Delete(TSelf(wxAnimation) self);
int wxAnimation_GetDelay(TSelf(wxAnimation) self, int frame);
int wxAnimation_GetFrameCount(TSelf(wxAnimation) self);
void wxAnimation_GetFrame(TSelf(wxAnimation) self, int frame, TClass(wxImage) image);
void wxAnimation_GetSize(TSelf(wxAnimation) self, TSizeOut(width, height));
TBool wxAnimation_IsOk(TSelf(wxAnimation) self);
TBool wxAnimation_LoadFile(TSelf(wxAnimation) self, TClass(wxString) filename, int type);
TBool wxAnimation_Load(TSelf(wxAnimation) self, TClass(wxInputStream) stream, int type);

TClassDef(wxAnimationBundle) TClass(wxAnimationBundle) wxAnimationBundle_Create();
TClass(wxAnimationBundle) wxAnimationBundle_CreateFromAnimation(TClass(wxAnimation) anim);
TClass(wxAnimationBundle) wxAnimationBundle_CreateFromFile(TClass(wxString) filename, int type);
void wxAnimationBundle_Delete(TSelf(wxAnimationBundle) self);
void wxAnimationBundle_Add(TSelf(wxAnimationBundle) self, TClass(wxAnimation) anim);
void wxAnimationBundle_AddFile(TSelf(wxAnimationBundle) self, TClass(wxString) filename, int type);
TBool wxAnimationBundle_IsOk(TSelf(wxAnimationBundle) self);

TClassDefExtend(wxAnimationCtrl, wxControl) TClass(wxAnimationCtrl)
    wxAnimationCtrl_Create(TClass(wxWindow) parent, int id, int x, int y, int width, int height,
                           int style);
TClass(wxAnimationCtrl)
    wxAnimationCtrl_CreateWithAnimation(TClass(wxWindow) parent, int id, TClass(wxAnimation) anim,
                                        int x, int y, int width, int height, int style);
void wxAnimationCtrl_GetAnimation(TSelf(wxAnimationCtrl) self, TClass(wxAnimation) anim);
void wxAnimationCtrl_GetInactiveBitmap(TSelf(wxAnimationCtrl) self, TClass(wxBitmap) bmp);
TBool wxAnimationCtrl_IsPlaying(TSelf(wxAnimationCtrl) self);
TBool wxAnimationCtrl_LoadFile(TSelf(wxAnimationCtrl) self, TClass(wxString) filename, int type);
TBool wxAnimationCtrl_Load(TSelf(wxAnimationCtrl) self, TClass(wxInputStream) stream, int type);
TBool wxAnimationCtrl_Play(TSelf(wxAnimationCtrl) self);
void wxAnimationCtrl_SetAnimation(TSelf(wxAnimationCtrl) self, TClass(wxAnimation) anim);
void wxAnimationCtrl_SetInactiveBitmap(TSelf(wxAnimationCtrl) self, TClass(wxBitmap) bmp);
void wxAnimationCtrl_Stop(TSelf(wxAnimationCtrl) self);
void wxAnimationCtrl_CreateAnimation(TSelf(wxAnimationCtrl) self, TClass(wxAnimation) anim);
void wxAnimationCtrl_GetCompatibleAnimation(TClass(wxAnimation) anim);
void wxAnimationCtrl_SetAnimationBundle(TSelf(wxAnimationCtrl) self,
                                        TClass(wxAnimationBundle) bundle);

TClassDefExtend(wxActivateEvent, wxEvent) TBool
    wxActivateEvent_GetActive(TSelf(wxActivateEvent) pObject);

TClassDefExtend(wxApp, wxEvtHandler) TClass(wxApp) wxApp_GetApp();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxString) wxApp_GetAppDisplayName(TSelf(wxApp) pObject);
TClass(wxString) wxApp_GetAppName(TSelf(wxApp) pObject);
int wxApp_GetComCtl32Version();
TClass(wxString) wxApp_GetVendorName(TSelf(wxApp) pObject);
void wxApp_SetAppDisplayName(TSelf(wxApp) pObject, TClass(wxString) name);
void wxApp_SetAppName(TSelf(wxApp) pObject, TClass(wxString) name);
int wxApp_SetAppearance(TSelf(wxApp) pObject, int appearance);
void wxApp_SetVendorName(TSelf(wxApp) pObject, TClass(wxString) name);
TBool wxApp_Yield(TSelf(wxApp) pObject, TBool onlyIfNeeded);
void wxApp_ProcessPendingEvents(TSelf(wxApp) pObject);
void wxApp_SetExitOnFrameDelete(TSelf(wxApp) pObject, TBool flag);
TBool wxApp_GetExitOnFrameDelete(TSelf(wxApp) pObject);
TClass(wxWindow) wxApp_GetTopWindow(TSelf(wxApp) pObject);
// Returns the application's traits object.  The returned object belongs to the
// application; do not delete it.
TClass(wxAppTraits) wxApp_GetTraits(TSelf(wxApp) pObject);
void wxApp_ExitMainLoop(TSelf(wxApp) pObject);
// Command-line accessors: wxAppConsoleBase keeps the process argc/argv public for the
// lifetime of the application, so a port can rebuild a parser input before the frame
// exists.  GetCommandLine returns a new wxString built from argv[0]; GetArgvArray
// returns a new wxArrayString copy of argv[0..argc-1].  Both belong to the caller and
// must be deleted.
int wxApp_GetArgc(TSelf(wxApp) pObject);
TClassOwned(wxString) wxApp_GetCommandLine(TSelf(wxApp) pObject);
TClassOwned(wxArrayString) wxApp_GetArgvArray(TSelf(wxApp) pObject);
// Callable base implementations (plan section 6.2): a port that overrides one of
// these virtuals writes the sample's `wxApp::OnInit()` base call.  Each export runs
// the wxWidgets implementation directly (qualified in src/wx_app.cpp), so the kwxApp
// override that carries the callback is not re-entered.  The wxAppConsoleBase_* and
// wxAppConsole_* spellings of the same calls are in include/kwx_hook_exports.h and
// include/kwx_surface_residual_extra.h.
EXPORT TBool wxApp_OnInit(TSelf(wxApp) pObject);
EXPORT int wxApp_OnExit(TSelf(wxApp) pObject);
EXPORT int wxApp_OnRun(TSelf(wxApp) pObject);
EXPORT TBool wxApp_OnCmdLineParsed(TSelf(wxApp) pObject, TClass(wxCmdLineParser) parser);
EXPORT void wxApp_OnInitCmdLine(TSelf(wxApp) pObject, TClass(wxCmdLineParser) parser);
EXPORT int wxApp_FilterEvent(TSelf(wxApp) pObject, TClass(wxEvent) event);
EXPORT void wxApp_OnAssertFailure(TSelf(wxApp) pObject, TString file, int line, TString func,
                                  TString cond, TString msg);
// Phase 5: the <Base>_SetOn spellings the portability matrix resolves an ovh
// row to.  The kwxApp_* helper functions are declared in the kwxApp block in
// include/kwx_helper_hooks.h; these take the same kwxApp object.
EXPORT void wxApp_SetOnOnInit(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnRun(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnCmdLineParsed(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnInitCmdLine(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnExit(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnFilterEvent(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnGetClassInfo(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnAssertFailure(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnCreateTraits(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnFatalException(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnUnhandledException(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnStoreCurrentException(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnOnExceptionInMainLoop(TSelf(wxApp) pObject, void* pFunction);
EXPORT void wxApp_SetOnRethrowStoredException(TSelf(wxApp) pObject, void* pFunction);

TClassDef(wxArray)

    TClassDefExtend(wxArrayString, wxArray)

        TClass(wxArrayString) wxArrayString_Create();
// Builds an array from an array of UTF-8 strings, copied in order.  A null entry is stored as
// an empty string.
TClass(wxArrayString) wxArrayString_CreateFromStrings(TArrayString(count, strings));
// Builds an array holding copies of `count` borrowed wxString objects.
TClass(wxArrayString) wxArrayString_CreateFromArray(TArrayObject(count, wxString, strings));
// Builds an array holding `count` empty strings (wxBaseArray's explicit size constructor).
TClass(wxArrayString) wxArrayString_CreateCount(TArrayLen count);
void wxArrayString_Add(TSelf(wxArrayString) pObject, TClass(wxString) str);
TArrayLen wxArrayString_GetCount(TSelf(wxArrayString) pObject);
TArrayLen wxArrayString_Count(TSelf(wxArrayString) pObject);
void wxArrayString_Insert(TSelf(wxArrayString) pObject, TClass(wxString) str, TArrayLen index);
void wxArrayString_RemoveAt(TSelf(wxArrayString) pObject, TArrayLen index, TArrayLen count);
TBool wxArrayString_IsEmpty(TSelf(wxArrayString) pObject);
TClass(wxString) wxArrayString_Item(TSelf(wxArrayString) pObject, TArrayLen index);
void wxArrayString_Sort(TSelf(wxArrayString) pObject, TBool reverse);
void wxArrayString_Alloc(TSelf(wxArrayString) pObject, TArrayLen count);
void wxArrayString_Clear(TSelf(wxArrayString) pObject);
// Empties the array without releasing its capacity (wxBaseArray::Empty).
void wxArrayString_Empty(TSelf(wxArrayString) pObject);
// Releases the unused capacity.
void wxArrayString_Shrink(TSelf(wxArrayString) pObject);
// Case-sensitive by default; `case_sensitive`/`from_end` are the C++ defaults made explicit.
// Returns the index or -1 when the item is not present (wxNOT_FOUND).
TArrayLen wxArrayString_Index(TSelf(wxArrayString) pObject, TClass(wxString) item,
                              TBool case_sensitive, TBool from_end);
// Borrowed reference to the last entry; 0 when the array is empty (the C++ asserts instead).
TClass(wxString) wxArrayString_Last(TSelf(wxArrayString) pObject);
// Removes the first entry that compares equal to `item`; a no-op when it is not present.
void wxArrayString_Remove(TSelf(wxArrayString) pObject, TClass(wxString) item);
void wxArrayString_Delete(TSelf(wxArrayString) pObject);

// wxArrayInt is `wxBaseArray<int>` (WX_DEFINE_USER_EXPORTED_ARRAY_INT in wx/dynarray.h), so its
// block below is the shared wxBaseArray surface with `T` == int.
TClassDef(wxArrayInt) TClass(wxArrayInt) wxArrayInt_CreateCount(TArrayLen count);
TClass(wxArrayInt) wxArrayInt_Create();
void wxArrayInt_Delete(TSelf(wxArrayInt) pObject);
void wxArrayInt_Add(TSelf(wxArrayInt) pObject, int item);
TArrayLen wxArrayInt_GetCount(TSelf(wxArrayInt) pObject);
int wxArrayInt_Item(TSelf(wxArrayInt) pObject, TArrayLen index);
void wxArrayInt_Clear(TSelf(wxArrayInt) pObject);
TBool wxArrayInt_IsEmpty(TSelf(wxArrayInt) pObject);
// The rest of the wxBaseArray surface: preallocate, count, resolve, resize, locate, replace and
// release entries.
void wxArrayInt_Alloc(TSelf(wxArrayInt) pObject, TArrayLen count);
TArrayLen wxArrayInt_Count(TSelf(wxArrayInt) pObject);
void wxArrayInt_Empty(TSelf(wxArrayInt) pObject);
void wxArrayInt_Shrink(TSelf(wxArrayInt) pObject);
void wxArrayInt_Insert(TSelf(wxArrayInt) pObject, int item, TArrayLen index);
void wxArrayInt_RemoveAt(TSelf(wxArrayInt) pObject, TArrayLen index, TArrayLen count);
void wxArrayInt_Remove(TSelf(wxArrayInt) pObject, int item);
void wxArrayInt_SetCount(TSelf(wxArrayInt) pObject, TArrayLen count, int value);
int wxArrayInt_Last(TSelf(wxArrayInt) pObject);
// Returns the index or -1 when the item is not present (wxNOT_FOUND).
TArrayLen wxArrayInt_Index(TSelf(wxArrayInt) pObject, int item);

TClassDefExtend(wxArtProvider, wxObject) TBool PopProvider();
void PushProvider(TClass(wxArtProvider) provider);
TBool RemoveProvider(TClass(wxArtProvider) provider);

TClassDefExtend(wxAuiDefaultTabArt, wxAuiTabArt) TClass(wxAuiDefaultTabArt)
    wxAuiDefaultTabArt_Create();
TClass(wxAuiTabArt) wxAuiDefaultTabArt_Clone(TSelf(wxAuiDefaultTabArt) pObject);
void wxAuiDefaultTabArt_SetFlags(TSelf(wxAuiDefaultTabArt) pObject, int flags);
void wxAuiDefaultTabArt_SetSizingInfo(TSelf(wxAuiDefaultTabArt) pObject, TSize(width, height),
                                      size_t tabCount);
void wxAuiDefaultTabArt_SetNormalFont(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxFont) font);
void wxAuiDefaultTabArt_SetSelectedFont(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxFont) font);
void wxAuiDefaultTabArt_SetMeasuringFont(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxFont) font);
void wxAuiDefaultTabArt_SetColour(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxColour) colour);
void wxAuiDefaultTabArt_SetActiveColour(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxColour) colour);
void wxAuiDefaultTabArt_DrawBackground(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxDC) dc,
                                       TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiDefaultTabArt_DrawTab(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxDC) dc,
                                TClass(wxWindow) window, TClass(wxAuiNotebookPage) pane,
                                TClass(wxRect) inRect, int closeButtonState,
                                TClass(wxRect) outTabRect, TClass(wxRect) outButtonRect,
                                TIntOut xExtent);
void wxAuiDefaultTabArt_DrawButton(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxDC) dc,
                                   TClass(wxWindow) window, TClass(wxRect) inRect, int bitmapId,
                                   int buttonState, int orientation, TClass(wxRect) outRect);
int wxAuiDefaultTabArt_GetIndentSize(TSelf(wxAuiDefaultTabArt) pObject);
TClassOwned(wxSize)
    wxAuiDefaultTabArt_GetTabSize(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxDC) dc,
                                  TClass(wxWindow) window, TClass(wxString) caption,
                                  TClass(wxBitmap) bitmap, TBool active, int closeButtonState,
                                  TIntOut xExtent);
int wxAuiDefaultTabArt_ShowDropDown(TSelf(wxAuiDefaultTabArt) pObject, TClass(wxWindow) window,
                                    TClass(wxAuiNotebookPageArray) items, int activeIdx);
int wxAuiDefaultTabArt_GetBestTabCtrlSize(TSelf(wxAuiDefaultTabArt) pObject,
                                          TClass(wxWindow) window,
                                          TClass(wxAuiNotebookPageArray) pages,
                                          TSize(width, height));

TClassDefExtend(wxAuiToolBarEvent, wxNotifyEvent) TBool
    wxAuiToolBarEvent_IsDropDownClicked(TSelf(wxAuiToolBarEvent) pObject);
TClassOwned(wxPoint) wxAuiToolBarEvent_GetClickPoint(TSelf(wxAuiToolBarEvent) pObject);
TClassOwned(wxRect) wxAuiToolBarEvent_GetItemRect(TSelf(wxAuiToolBarEvent) pObject);
int wxAuiToolBarEvent_GetToolId(TSelf(wxAuiToolBarEvent) pObject);

TClassDef(wxAuiToolBarItem) TClass(wxAuiToolBarItem) wxAuiToolBarItem_CreateDefault();
TClass(wxAuiToolBarItem) wxAuiToolBarItem_Create(TClass(wxAuiToolBarItem) source);
void wxAuiToolBarItem_Delete(TSelf(wxAuiToolBarItem) pObject);
TClassOwned(wxAuiToolBarItem)
    wxAuiToolBarItem_Copy(TSelf(wxAuiToolBarItem) pObject, TClass(wxAuiToolBarItem) source);
void wxAuiToolBarItem_Assign(TSelf(wxAuiToolBarItem) pObject, TClass(wxAuiToolBarItem) source);
void wxAuiToolBarItem_SetWindow(TSelf(wxAuiToolBarItem) pObject, TClass(wxWindow) window);
TClass(wxWindow) wxAuiToolBarItem_GetWindow(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetId(TSelf(wxAuiToolBarItem) pObject, int new_id);
int wxAuiToolBarItem_GetId(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetKind(TSelf(wxAuiToolBarItem) pObject, int new_kind);
int wxAuiToolBarItem_GetKind(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetState(TSelf(wxAuiToolBarItem) pObject, int new_state);
int wxAuiToolBarItem_GetState(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetSizerItem(TSelf(wxAuiToolBarItem) pObject, TClass(wxSizerItem) sizerItem);
TClass(wxSizerItem) wxAuiToolBarItem_GetSizerItem(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetLabel(TSelf(wxAuiToolBarItem) pObject, TClass(wxString) label);
TClassOwned(wxString) wxAuiToolBarItem_GetLabel(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetBitmap(TSelf(wxAuiToolBarItem) pObject, TClass(wxBitmap) bitmap);
void wxAuiToolBarItem_GetBitmap(TSelf(wxAuiToolBarItem) pObject, TClassRef(wxBitmap) ref);
void wxAuiToolBarItem_SetDisabledBitmap(TSelf(wxAuiToolBarItem) pObject, TClass(wxBitmap) bitmap);
void wxAuiToolBarItem_GetDisabledBitmap(TSelf(wxAuiToolBarItem) pObject, TClassRef(wxBitmap) ref);
void wxAuiToolBarItem_SetHoverBitmap(TSelf(wxAuiToolBarItem) pObject, TClass(wxBitmap) bitmap);
void wxAuiToolBarItem_GetHoverBitmap(TSelf(wxAuiToolBarItem) pObject, TClassRef(wxBitmap) ref);
void wxAuiToolBarItem_SetShortHelp(TSelf(wxAuiToolBarItem) pObject, TClass(wxString) helpString);
TClassOwned(wxString) wxAuiToolBarItem_GetShortHelp(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetLongHelp(TSelf(wxAuiToolBarItem) pObject, TClass(wxString) helpString);
TClassOwned(wxString) wxAuiToolBarItem_GetLongHelp(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetMinSize(TSelf(wxAuiToolBarItem) pObject, TSize(width, height));
TClassOwned(wxSize) wxAuiToolBarItem_GetMinSize(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetSpacerPixels(TSelf(wxAuiToolBarItem) pObject, int spacerPixels);
int wxAuiToolBarItem_GetSpacerPixels(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetProportion(TSelf(wxAuiToolBarItem) pObject, int proportion);
int wxAuiToolBarItem_GetProportion(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetActive(TSelf(wxAuiToolBarItem) pObject, TBool enable);
TBool wxAuiToolBarItem_IsActive(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetHasDropDown(TSelf(wxAuiToolBarItem) pObject, TBool enable);
TBool wxAuiToolBarItem_HasDropDown(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetSticky(TSelf(wxAuiToolBarItem) pObject, TBool enable);
TBool wxAuiToolBarItem_IsSticky(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetUserData(TSelf(wxAuiToolBarItem) pObject, long userData);
long wxAuiToolBarItem_GetUserData(TSelf(wxAuiToolBarItem) pObject);
void wxAuiToolBarItem_SetAlignment(TSelf(wxAuiToolBarItem) pObject, int alignment);
int wxAuiToolBarItem_GetAlignment(TSelf(wxAuiToolBarItem) pObject);

TClassDef(wxAuiToolBarArt) TClass(wxAuiToolBarArt)
    wxAuiToolBarArt_Clone(TSelf(wxAuiToolBarArt) pObject);
void wxAuiToolBarArt_SetFlags(TSelf(wxAuiToolBarArt) pObject, int flags);
int wxAuiToolBarArt_GetFlags(TSelf(wxAuiToolBarArt) pObject);
void wxAuiToolBarArt_SetFont(TSelf(wxAuiToolBarArt) pObject, TClass(wxFont) font);
TClassOwned(wxFont) wxAuiToolBarArt_GetFont(TSelf(wxAuiToolBarArt) pObject);
void wxAuiToolBarArt_SetTextOrientation(TSelf(wxAuiToolBarArt) pObject, int orientation);
int wxAuiToolBarArt_GetTextOrientation(TSelf(wxAuiToolBarArt) pObject);
void wxAuiToolBarArt_DrawBackground(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                    TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiToolBarArt_DrawPlainBackground(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                         TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiToolBarArt_DrawLabel(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                               TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                               TClass(wxRect) rect);
void wxAuiToolBarArt_DrawButton(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                TClass(wxRect) rect);
void wxAuiToolBarArt_DrawDropDownButton(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                        TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                        TClass(wxRect) rect);
void wxAuiToolBarArt_DrawControlLabel(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                      TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                      TClass(wxRect) rect);
void wxAuiToolBarArt_DrawSeparator(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                   TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiToolBarArt_DrawGripper(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                 TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiToolBarArt_DrawOverflowButton(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                        TClass(wxWindow) window, TClass(wxRect) rect, int state);
TClassOwned(wxSize)
    wxAuiToolBarArt_GetLabelSize(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                 TClass(wxWindow) window, TClass(wxAuiToolBarItem) item);
TClassOwned(wxSize)
    wxAuiToolBarArt_GetToolSize(TSelf(wxAuiToolBarArt) pObject, TClass(wxDC) dc,
                                TClass(wxWindow) window, TClass(wxAuiToolBarItem) item);
int wxAuiToolBarArt_GetElementSize(TSelf(wxAuiToolBarArt) pObject, int element_id);
void wxAuiToolBarArt_SetElementSize(TSelf(wxAuiToolBarArt) pObject, int element_id, int size);
int wxAuiToolBarArt_ShowDropDown(TSelf(wxAuiToolBarArt) pObject, TClass(wxWindow) window,
                                 TClass(wxAuiToolBarItemArray) items);

TClassDefExtend(wxAuiDefaultToolBarArt, wxAuiToolBarArt) TClass(wxAuiDefaultToolBarArt)
    wxAuiDefaultToolBarArt_Create();
TClass(wxAuiToolBarArt) wxAuiDefaultToolBarArt_Clone(TSelf(wxAuiDefaultToolBarArt) pObject);
void wxAuiDefaultToolBarArt_SetFlags(TSelf(wxAuiDefaultToolBarArt) pObject, int flags);
int wxAuiDefaultToolBarArt_GetFlags(TSelf(wxAuiDefaultToolBarArt) pObject);
void wxAuiDefaultToolBarArt_SetFont(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxFont) font);
TClassOwned(wxFont) wxAuiDefaultToolBarArt_GetFont(TSelf(wxAuiDefaultToolBarArt) pObject);
void wxAuiDefaultToolBarArt_SetTextOrientation(TSelf(wxAuiDefaultToolBarArt) pObject,
                                               int orientation);
int wxAuiDefaultToolBarArt_GetTextOrientation(TSelf(wxAuiDefaultToolBarArt) pObject);
void wxAuiDefaultToolBarArt_DrawBackground(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                           TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawPlainBackground(TSelf(wxAuiDefaultToolBarArt) pObject,
                                                TClass(wxDC) dc, TClass(wxWindow) window,
                                                TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawLabel(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                      TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                      TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawButton(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                       TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                       TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawDropDownButton(TSelf(wxAuiDefaultToolBarArt) pObject,
                                               TClass(wxDC) dc, TClass(wxWindow) window,
                                               TClass(wxAuiToolBarItem) item, TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawControlLabel(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                             TClass(wxWindow) window, TClass(wxAuiToolBarItem) item,
                                             TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawSeparator(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                          TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawGripper(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                        TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiDefaultToolBarArt_DrawOverflowButton(TSelf(wxAuiDefaultToolBarArt) pObject,
                                               TClass(wxDC) dc, TClass(wxWindow) window,
                                               TClass(wxRect) rect, int state);
TClassOwned(wxSize)
    wxAuiDefaultToolBarArt_GetLabelSize(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                        TClass(wxWindow) window, TClass(wxAuiToolBarItem) item);
TClassOwned(wxSize)
    wxAuiDefaultToolBarArt_GetToolSize(TSelf(wxAuiDefaultToolBarArt) pObject, TClass(wxDC) dc,
                                       TClass(wxWindow) window, TClass(wxAuiToolBarItem) item);
int wxAuiDefaultToolBarArt_GetElementSize(TSelf(wxAuiDefaultToolBarArt) pObject, int element);
void wxAuiDefaultToolBarArt_SetElementSize(TSelf(wxAuiDefaultToolBarArt) pObject, int element_id,
                                           int size);
int wxAuiDefaultToolBarArt_ShowDropDown(TSelf(wxAuiDefaultToolBarArt) pObject,
                                        TClass(wxWindow) window,
                                        TClass(wxAuiToolBarItemArray) items);

TClassDefExtend(wxAuiToolBar, wxControl) TClass(wxAuiToolBar) wxAuiToolBar_CreateDefault();
TClass(wxAuiToolBar) wxAuiToolBar_Create(TClass(wxWindow) parent, int id, TPoint(x, y),
                                         TSize(width, height), long style);
TBool wxAuiToolBar_CreateFromDefault(TSelf(wxAuiToolBar) pObject, TClass(wxWindow) parent, int id,
                                     TPoint(x, y), TSize(width, height), long style);
void wxAuiToolBar_Delete(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetWindowStyleFlag(TSelf(wxAuiToolBar) pObject, long style);
long wxAuiToolBar_GetWindowStyleFlag(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetArtProvider(TSelf(wxAuiToolBar) pObject, TClass(wxAuiToolBarArt) artId);
TClass(wxAuiToolBarArt) wxAuiToolBar_GetArtProvider(TSelf(wxAuiToolBar) pObject);
TBool wxAuiToolBar_SetFont(TSelf(wxAuiToolBar) pObject, TClass(wxFont) font);
TClass(wxAuiToolBarItem)
    wxAuiToolBar_AddToolByLabel(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxString) label,
                                TClass(wxBitmap) bitmap, TClass(wxString) shortHelpString,
                                int kind);
TClass(wxAuiToolBarItem)
    wxAuiToolBar_AddTool(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxString) label,
                         TClass(wxBitmap) bitmap, TClass(wxBitmap) disabledBitmap, int kind,
                         TClass(wxString) shortHelpString, TClass(wxString) longHelpString,
                         TClass(wxObject) clientData);
TClass(wxAuiToolBarItem)
    wxAuiToolBar_AddToolByBitmap(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxBitmap) bitmap,
                                 TClass(wxBitmap) disabledBitmap, TBool toggle,
                                 TClass(wxObject) clientData, TClass(wxString) shortHelpString,
                                 TClass(wxString) longHelpString);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddLabel(TSelf(wxAuiToolBar) pObject, int tool_id,
                                               TClass(wxString) label, int width);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddControl(TSelf(wxAuiToolBar) pObject,
                                                 TClass(wxControl) control, TClass(wxString) label);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddSeparator(TSelf(wxAuiToolBar) pObject);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddSpacer(TSelf(wxAuiToolBar) pObject, int pixels);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddStretchSpacer(TSelf(wxAuiToolBar) pObject, int proportion);
TBool wxAuiToolBar_Realize(TSelf(wxAuiToolBar) pObject);
TClass(wxControl) wxAuiToolBar_FindControl(TSelf(wxAuiToolBar) pObject, int window_id);
TClass(wxAuiToolBarItem) wxAuiToolBar_FindToolByPosition(TSelf(wxAuiToolBar) pObject, int x, int y);
TClass(wxAuiToolBarItem) wxAuiToolBar_FindToolByIndex(TSelf(wxAuiToolBar) pObject, int idx);
TClass(wxAuiToolBarItem) wxAuiToolBar_FindTool(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_ClearTools(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_Clear(TSelf(wxAuiToolBar) pObject);
TBool wxAuiToolBar_DeleteTool(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_DeleteByIndex(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_DestroyTool(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_DestroyToolByIndex(TSelf(wxAuiToolBar) pObject, int idx);
TClass(wxObject) wxAuiToolBar_GetToolClientData(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolClientData(TSelf(wxAuiToolBar) pObject, int tool_id,
                                    TClass(wxObject) clientData);
size_t wxAuiToolBar_GetToolCount(TSelf(wxAuiToolBar) pObject);
int wxAuiToolBar_GetToolPos(TSelf(wxAuiToolBar) pObject, int tool_id);
int wxAuiToolBar_GetToolIndex(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_GetToolFits(TSelf(wxAuiToolBar) pObject, int tool_id);
TClassOwned(wxRect) wxAuiToolBar_GetToolRect(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_GetToolFitsByIndex(TSelf(wxAuiToolBar) pObject, int tool_id);
TBool wxAuiToolBar_GetToolBarFits(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetMargins(TSelf(wxAuiToolBar) pObject, TSize(width, height));
void wxAuiToolBar_SetMarginsXY(TSelf(wxAuiToolBar) pObject, int x, int y);
void wxAuiToolBar_SetMarginsDetailed(TSelf(wxAuiToolBar) pObject, int left, int right, int top,
                                     int bottom);
void wxAuiToolBar_SetToolBitmapSize(TSelf(wxAuiToolBar) pObject, TSize(width, height));
TClassOwned(wxSize) wxAuiToolBar_GetToolBitmapSize(TSelf(wxAuiToolBar) pObject);
TBool wxAuiToolBar_GetOverflowVisible(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetOverflowVisible(TSelf(wxAuiToolBar) pObject, TBool visible);
TBool wxAuiToolBar_GetGripperVisible(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetGripperVisible(TSelf(wxAuiToolBar) pObject, TBool visible);
void wxAuiToolBar_ToggleTool(TSelf(wxAuiToolBar) pObject, int tool_id, TBool state);
TBool wxAuiToolBar_GetToolToggled(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_EnableTool(TSelf(wxAuiToolBar) pObject, int tool_id, TBool state);
TBool wxAuiToolBar_GetToolEnabled(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolDropDown(TSelf(wxAuiToolBar) pObject, int tool_id, TBool dropdown);
TBool wxAuiToolBar_GetToolDropDown(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolBorderPadding(TSelf(wxAuiToolBar) pObject, int padding);
int wxAuiToolBar_GetToolBorderPadding(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetToolTextOrientation(TSelf(wxAuiToolBar) pObject, int orientation);
int wxAuiToolBar_GetToolTextOrientation(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetToolPacking(TSelf(wxAuiToolBar) pObject, int packing);
int wxAuiToolBar_GetToolPacking(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetToolProportion(TSelf(wxAuiToolBar) pObject, int tool_id, int proportion);
int wxAuiToolBar_GetToolProportion(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolSeparation(TSelf(wxAuiToolBar) pObject, int separation);
int wxAuiToolBar_GetToolSeparation(TSelf(wxAuiToolBar) pObject);
void wxAuiToolBar_SetToolSticky(TSelf(wxAuiToolBar) pObject, int tool_id, TBool sticky);
TBool wxAuiToolBar_GetToolSticky(TSelf(wxAuiToolBar) pObject, int tool_id);
TClassOwned(wxString) wxAuiToolBar_GetToolLabel(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolLabel(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxString) label);
void wxAuiToolBar_GetToolBitmap(TSelf(wxAuiToolBar) pObject, int tool_id,
                                TClassRef(wxBitmap) bitmap);
void wxAuiToolBar_SetToolBitmap(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxBitmap) bitmap);
TClass(wxString) wxAuiToolBar_GetToolShortHelp(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolShortHelp(TSelf(wxAuiToolBar) pObject, int tool_id,
                                   TClass(wxString) helpString);
TClass(wxString) wxAuiToolBar_GetToolLongHelp(TSelf(wxAuiToolBar) pObject, int tool_id);
void wxAuiToolBar_SetToolLongHelp(TSelf(wxAuiToolBar) pObject, int tool_id,
                                  TClass(wxString) helpString);
void wxAuiToolBar_SetCustomOverflowItems(TSelf(wxAuiToolBar) pObject,
                                         TClass(wxAuiToolBarItemArray) prepend,
                                         TClass(wxAuiToolBarItemArray) append);
TClassOwned(wxSize) wxAuiToolBar_GetHintSize(TSelf(wxAuiToolBar) pObject, int dock_direction);
TBool wxAuiToolBar_IsPaneValid(TSelf(wxAuiToolBar) pObject, TClass(wxAuiPaneInfo) pane);

TClass(wxAuiToolBarItem)
    wxAuiToolBar_AddToolByLabelBundle(TSelf(wxAuiToolBar) pObject, int tool_id,
                                      TClass(wxString) label, TClass(wxBitmapBundle) bitmap,
                                      TClass(wxString) shortHelpString, int kind);
TClass(wxAuiToolBarItem)
    wxAuiToolBar_AddToolBundle(TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxString) label,
                               TClass(wxBitmapBundle) bitmap, TClass(wxBitmapBundle) disabledBitmap,
                               int kind, TClass(wxString) shortHelpString,
                               TClass(wxString) longHelpString, TClass(wxObject) clientData);
TClass(wxAuiToolBarItem) wxAuiToolBar_AddToolByBitmapBundle(
    TSelf(wxAuiToolBar) pObject, int tool_id, TClass(wxBitmapBundle) bitmap,
    TClass(wxBitmapBundle) disabledBitmap, TBool toggle, TClass(wxObject) clientData,
    TClass(wxString) shortHelpString, TClass(wxString) longHelpString);
void wxAuiToolBar_SetToolBitmapBundle(TSelf(wxAuiToolBar) pObject, int tool_id,
                                      TClass(wxBitmapBundle) bitmap);

TClassDefExtend(wxAuiNotebook, wxBookCtrlBase) TClass(wxAuiNotebook) wxAuiNotebook_CreateDefault();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxAuiNotebook_GetActiveTabCtrl(TSelf(wxAuiNotebook) pObject);
void* wxAuiNotebook_GetMainTabCtrl(TSelf(wxAuiNotebook) pObject);
int wxAuiNotebook_GetPageKind(TSelf(wxAuiNotebook) pObject, int pageIdx);
int wxAuiNotebook_GetPagePosition(TSelf(wxAuiNotebook) pObject, int page);
void wxAuiNotebook_SetManagerFlags(TSelf(wxAuiNotebook) pObject, unsigned int flags);
TBool wxAuiNotebook_SetPageKind(TSelf(wxAuiNotebook) pObject, int pageIdx, int kind);
void wxAuiNotebook_SetWindowStyleFlag(TSelf(wxAuiNotebook) pObject, long style);
void wxAuiNotebook_UnsplitAll(TSelf(wxAuiNotebook) pObject);
TClass(wxAuiNotebook) wxAuiNotebook_Create(TClass(wxWindow) parent, int id, TPoint(x, y),
                                           TSize(width, height), long style);
TBool wxAuiNotebook_CreateFromDefault(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) parent, int id,
                                      TPoint(x, y), TSize(width, height), long style);
TBool wxAuiNotebook_AddPageWithBitmap(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) page,
                                      TClass(wxString) caption, TBool select,
                                      TClass(wxBitmap) bitmap);
TBool wxAuiNotebook_AddPage(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) page,
                            TClass(wxString) text, TBool select, int imageId);
void wxAuiNotebook_AdvanceSelection(TSelf(wxAuiNotebook) pObject, TBool forward);
int wxAuiNotebook_ChangeSelection(TSelf(wxAuiNotebook) pObject, int index);
TBool wxAuiNotebook_DeleteAllPages(TSelf(wxAuiNotebook) pObject);
TBool wxAuiNotebook_DeletePage(TSelf(wxAuiNotebook) pObject, int page);
TClass(wxAuiTabArt) wxAuiNotebook_GetArtProvider(TSelf(wxAuiNotebook) pObject);
TClass(wxWindow) wxAuiNotebook_GetCurrentPage(TSelf(wxAuiNotebook) pObject);
int wxAuiNotebook_GetHeightForPageHeight(TSelf(wxAuiNotebook) pObject, int pageHeight);
TClass(wxWindow) wxAuiNotebook_GetPage(TSelf(wxAuiNotebook) pObject, int page_idx);
void wxAuiNotebook_GetPageBitmap(TSelf(wxAuiNotebook) pObject, int page, TClassRef(wxBitmap) bmp);
int wxAuiNotebook_GetPageCount(TSelf(wxAuiNotebook) pObject);
int wxAuiNotebook_GetPageIndex(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) pageWnd);
TClassOwned(wxString) wxAuiNotebook_GetPageText(TSelf(wxAuiNotebook) pObject, int page);
TClassOwned(wxString) wxAuiNotebook_GetPageToolTip(TSelf(wxAuiNotebook) pObject, int pageIdx);
int wxAuiNotebook_GetSelection(TSelf(wxAuiNotebook) pObject);
int wxAuiNotebook_GetTabCtrlHeight(TSelf(wxAuiNotebook) pObject);
TBool wxAuiNotebook_InsertPageWithBitmap(TSelf(wxAuiNotebook) pObject, int page_idx,
                                         TClass(wxWindow) page, TClass(wxString) caption,
                                         TBool select, TClass(wxBitmap) bitmap);
TBool wxAuiNotebook_InsertPage(TSelf(wxAuiNotebook) pObject, int index, TClass(wxWindow) page,
                               TClass(wxString) text, TBool select, int imageId);
TBool wxAuiNotebook_RemovePage(TSelf(wxAuiNotebook) pObject, int page);
void wxAuiNotebook_SetArtProvider(TSelf(wxAuiNotebook) pObject, TClass(wxAuiTabArt) artId);
TBool wxAuiNotebook_SetFont(TSelf(wxAuiNotebook) pObject, TClass(wxFont) font);
void wxAuiNotebook_SetMeasuringFont(TSelf(wxAuiNotebook) pObject, TClass(wxFont) font);
void wxAuiNotebook_SetNormalFont(TSelf(wxAuiNotebook) pObject, TClass(wxFont) font);
TBool wxAuiNotebook_SetPageBitmap(TSelf(wxAuiNotebook) pObject, int page, TClass(wxBitmap) bitmap);
TBool wxAuiNotebook_SetPageImage(TSelf(wxAuiNotebook) pObject, int index, int imageId);
TBool wxAuiNotebook_SetPageText(TSelf(wxAuiNotebook) pObject, int page, TClass(wxString) text);
TBool wxAuiNotebook_SetPageToolTip(TSelf(wxAuiNotebook) pObject, int page, TClass(wxString) text);
void wxAuiNotebook_SetSelectedFont(TSelf(wxAuiNotebook) pObject, TClass(wxFont) font);
int wxAuiNotebook_SetSelection(TSelf(wxAuiNotebook) pObject, int new_page);
void wxAuiNotebook_SetTabCtrlHeight(TSelf(wxAuiNotebook) pObject, int height);
TBool wxAuiNotebook_ShowWindowMenu(TSelf(wxAuiNotebook) pObject);
void wxAuiNotebook_SetUniformBitmapSize(TSelf(wxAuiNotebook) pObject, TSize(width, height));
void wxAuiNotebook_Split(TSelf(wxAuiNotebook) pObject, int page, int direction);
int wxAuiNotebook_HitTest(TSelf(wxAuiNotebook) pObject, TPoint(point_x, point_y), TLongOut flags);
TClassOwned(wxAuiTabCtrlArray) wxAuiNotebook_GetAllTabCtrls(TSelf(wxAuiNotebook) pObject);
TClassOwned(wxArrayInt) wxAuiNotebook_GetPagesInDisplayOrder(TSelf(wxAuiNotebook) pObject,
                                                             TClass(wxAuiTabCtrl) tabCtrl);
void wxAuiNotebook_SaveLayout(TSelf(wxAuiNotebook) pObject, TClass(wxString) name,
                              TClass(kwxAuiSerializer) serializer);
void wxAuiNotebook_LoadLayout(TSelf(wxAuiNotebook) pObject, TClass(wxString) name,
                              TClass(kwxAuiDeserializer) deserializer);

TBool wxAuiNotebook_AddPageWithBundle(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) page,
                                      TClass(wxString) caption, TBool select,
                                      TClass(wxBitmapBundle) bitmap);
TBool wxAuiNotebook_InsertPageWithBundle(TSelf(wxAuiNotebook) pObject, int page_idx,
                                         TClass(wxWindow) page, TClass(wxString) caption,
                                         TBool select, TClass(wxBitmapBundle) bitmap);
TBool wxAuiNotebook_SetPageBitmapBundle(TSelf(wxAuiNotebook) pObject, int page,
                                        TClass(wxBitmapBundle) bitmap);
TClassOwned(wxSize) wxAuiNotebook_CalculateNewSplitSize(TSelf(wxAuiNotebook) pObject);
TClass(wxAuiTabCtrl) wxAuiNotebook_GetTabCtrlFromPoint(TSelf(wxAuiNotebook) pObject, TPoint(x, y));
// FindTab() split into two accessors so no pointer-out parameter is needed.
TClass(wxAuiTabCtrl) wxAuiNotebook_FindTabCtrl(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) page);
int wxAuiNotebook_FindTabIndex(TSelf(wxAuiNotebook) pObject, TClass(wxWindow) page);

TClassDef(wxAuiTabContainerButton) int wxAuiTabContainerButton_Id(TSelf(wxAuiTabContainerButton)
                                                                      pObject);
int wxAuiTabContainerButton_CurState(TSelf(wxAuiTabContainerButton) pObject);
int wxAuiTabContainerButton_Location(TSelf(wxAuiTabContainerButton) pObject);
void wxAuiTabContainerButton_Bitmap(TSelf(wxAuiTabContainerButton) pObject,
                                    TClassRef(wxBitmap) bitmap);
void wxAuiTabContainerButton_DisBitmap(TSelf(wxAuiTabContainerButton) pObject,
                                       TClassRef(wxBitmap) bitmap);
TClassOwned(wxRect) wxAuiTabContainerButton_Rect(TSelf(wxAuiTabContainerButton) pObject);

TClassDef(wxAuiTabContainer) TClass(wxAuiTabContainer) wxAuiTabContainer_Create();
void wxAuiTabContainer_SetArtProvider(TSelf(wxAuiTabContainer) pObject, TClass(wxAuiTabArt) artId);
TClass(wxAuiTabArt) wxAuiTabContainer_GetArtProvider(TSelf(wxAuiTabContainer) pObject);
void wxAuiTabContainer_SetFlags(TSelf(wxAuiTabContainer) pObject, int flags);
int wxAuiTabContainer_GetFlags(TSelf(wxAuiTabContainer) pObject);
TBool wxAuiTabContainer_AddPage(TSelf(wxAuiTabContainer) pObject, TClass(wxWindow) page,
                                TClass(wxAuiNotebookPage) info);
TBool wxAuiTabContainer_InsertPage(TSelf(wxAuiTabContainer) pObject, TClass(wxWindow) page,
                                   TClass(wxAuiNotebookPage) info, size_t idx);
TBool wxAuiTabContainer_MovePage(TSelf(wxAuiTabContainer) pObject, TClass(wxWindow) page,
                                 size_t newIdx);
TBool wxAuiTabContainer_RemovePage(TSelf(wxAuiTabContainer) pObject, TClass(wxWindow) page);
TBool wxAuiTabContainer_SetActivePageByWindow(TSelf(wxAuiTabContainer) pObject,
                                              TClass(wxWindow) page);
TBool wxAuiTabContainer_SetActivePage(TSelf(wxAuiTabContainer) pObject, size_t page);
void wxAuiTabContainer_SetNoneActive(TSelf(wxAuiTabContainer) pObject);
int wxAuiTabContainer_GetActivePage(TSelf(wxAuiTabContainer) pObject);
// TBool 	 wxAuiTabContainer_TabHitTest (TSelf(wxAuiTabContainer) pObject,
// int x, int y, TClassRef(wxWindow) hitResult ); TBool
// wxAuiTabContainer_ButtonHitTest (TSelf(wxAuiTabContainer) pObject, int x, int y,
// TClassRef(wxAuiTabContainerButton) hitResult );
TClass(wxWindow) wxAuiTabContainer_GetWindowFromIdx(TSelf(wxAuiTabContainer) pObject, size_t idx);
int wxAuiTabContainer_GetIdxFromWindow(TSelf(wxAuiTabContainer) pObject, TClass(wxWindow) page);
size_t wxAuiTabContainer_GetPageCount(TSelf(wxAuiTabContainer) pObject);
TClassOwned(wxAuiNotebookPage)
    wxAuiTabContainer_GetPage(TSelf(wxAuiTabContainer) pObject, size_t idx);
TClassOwned(wxAuiNotebookPageArray) wxAuiTabContainer_GetPages(TSelf(wxAuiTabContainer) pObject);
void wxAuiTabContainer_SetNormalFont(TSelf(wxAuiTabContainer) pObject, TClass(wxFont) normalFont);
void wxAuiTabContainer_SetSelectedFont(TSelf(wxAuiTabContainer) pObject,
                                       TClass(wxFont) selectedFont);
void wxAuiTabContainer_SetMeasuringFont(TSelf(wxAuiTabContainer) pObject,
                                        TClass(wxFont) measuringFont);
void wxAuiTabContainer_SetColour(TSelf(wxAuiTabContainer) pObject, TClass(wxColour) colour);
void wxAuiTabContainer_SetActiveColour(TSelf(wxAuiTabContainer) pObject, TClass(wxColour) colour);
void wxAuiTabContainer_DoShowHide(TSelf(wxAuiTabContainer) pObject);
void wxAuiTabContainer_SetRect(TSelf(wxAuiTabContainer) pObject, TClass(wxRect) rect);
void wxAuiTabContainer_RemoveButton(TSelf(wxAuiTabContainer) pObject, int id);
void wxAuiTabContainer_AddButton(TSelf(wxAuiTabContainer) pObject, int id, int location,
                                 TClass(wxBitmap) normalBitmap, TClass(wxBitmap) disabledBitmap);
size_t wxAuiTabContainer_GetTabOffset(TSelf(wxAuiTabContainer) pObject);
void wxAuiTabContainer_SetTabOffset(TSelf(wxAuiTabContainer) pObject, size_t offset);
TBool wxAuiTabContainer_IsTabVisible(TSelf(wxAuiTabContainer) pObject, int tabPage, int tabOffset,
                                     TClass(wxDC) dc, TClass(wxWindow) window);
void wxAuiTabContainer_MakeTabVisible(TSelf(wxAuiTabContainer) pObject, int tabPage,
                                      TClass(wxWindow) win);

TClassDefExtend(wxAuiTabCtrl,
                wxControl) void wxAuiTabCtrl_SetArtProvider(TSelf(wxAuiTabCtrl) pObject,
                                                            TClass(wxAuiTabArt) artId);
TClass(wxAuiTabArt) wxAuiTabCtrl_GetArtProvider(TSelf(wxAuiTabCtrl) pObject);
void wxAuiTabCtrl_SetFlags(TSelf(wxAuiTabCtrl) pObject, int flags);
int wxAuiTabCtrl_GetFlags(TSelf(wxAuiTabCtrl) pObject);
TBool wxAuiTabCtrl_AddPage(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page,
                           TClass(wxAuiNotebookPage) info);
TBool wxAuiTabCtrl_InsertPage(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page,
                              TClass(wxAuiNotebookPage) info, size_t idx);
TBool wxAuiTabCtrl_MovePage(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page, size_t newIdx);
TBool wxAuiTabCtrl_RemovePage(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page);
TBool wxAuiTabCtrl_SetActivePageByWindow(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page);
TBool wxAuiTabCtrl_SetActivePage(TSelf(wxAuiTabCtrl) pObject, size_t page);
void wxAuiTabCtrl_SetNoneActive(TSelf(wxAuiTabCtrl) pObject);
int wxAuiTabCtrl_GetActivePage(TSelf(wxAuiTabCtrl) pObject);
// TBool 	 wxAuiTabCtrl_TabHitTest (TSelf(wxAuiTabCtrl) pObject, int x, int
// y, TClassRef(wxWindow) hitResult ); TBool 	 wxAuiTabCtrl_ButtonHitTest
// (TSelf(wxAuiTabCtrl) pObject, int x, int y, TClassRef(wxAuiTabCtrlButton) hitResult
// );
TClass(wxWindow) wxAuiTabCtrl_GetWindowFromIdx(TSelf(wxAuiTabCtrl) pObject, size_t idx);
int wxAuiTabCtrl_GetIdxFromWindow(TSelf(wxAuiTabCtrl) pObject, TClass(wxWindow) page);
size_t wxAuiTabCtrl_GetPageCount(TSelf(wxAuiTabCtrl) pObject);
TClassOwned(wxAuiNotebookPage) wxAuiTabCtrl_GetPage(TSelf(wxAuiTabCtrl) pObject, size_t idx);
TClassOwned(wxAuiNotebookPageArray) wxAuiTabCtrl_GetPages(TSelf(wxAuiTabCtrl) pObject);
void wxAuiTabCtrl_SetNormalFont(TSelf(wxAuiTabCtrl) pObject, TClass(wxFont) normalFont);
void wxAuiTabCtrl_SetSelectedFont(TSelf(wxAuiTabCtrl) pObject, TClass(wxFont) selectedFont);
void wxAuiTabCtrl_SetMeasuringFont(TSelf(wxAuiTabCtrl) pObject, TClass(wxFont) measuringFont);
void wxAuiTabCtrl_SetColour(TSelf(wxAuiTabCtrl) pObject, TClass(wxColour) colour);
void wxAuiTabCtrl_SetActiveColour(TSelf(wxAuiTabCtrl) pObject, TClass(wxColour) colour);
void wxAuiTabCtrl_DoShowHide(TSelf(wxAuiTabCtrl) pObject);
void wxAuiTabCtrl_SetRect(TSelf(wxAuiTabCtrl) pObject, TClass(wxRect) rect);
void wxAuiTabCtrl_RemoveButton(TSelf(wxAuiTabCtrl) pObject, int id);
void wxAuiTabCtrl_AddButton(TSelf(wxAuiTabCtrl) pObject, int id, int location,
                            TClass(wxBitmap) normalBitmap, TClass(wxBitmap) disabledBitmap);
size_t wxAuiTabCtrl_GetTabOffset(TSelf(wxAuiTabCtrl) pObject);
void wxAuiTabCtrl_SetTabOffset(TSelf(wxAuiTabCtrl) pObject, size_t offset);
TBool wxAuiTabCtrl_IsTabVisible(TSelf(wxAuiTabCtrl) pObject, int tabPage, int tabOffset,
                                TClass(wxDC) dc, TClass(wxWindow) window);
void wxAuiTabCtrl_MakeTabVisible(TSelf(wxAuiTabCtrl) pObject, int tabPage, TClass(wxWindow) win);

TClassDef(wxAuiTabArt) TClass(wxAuiTabArt) wxAuiTabArt_Clone(TSelf(wxAuiTabArt) pObject);
void wxAuiTabArt_DrawBackground(TSelf(wxAuiTabArt) pObject, TClass(wxDC) dc,
                                TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiTabArt_DrawButton(TSelf(wxAuiTabArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                            TClass(wxRect) inRect, int bitmap_id, int button_state, int orientation,
                            TClass(wxRect) outRect);
void wxAuiTabArt_DrawTab(TSelf(wxAuiTabArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                         TClass(wxAuiNotebookPage) page, TClass(wxRect) rect,
                         int close_button_state, TClass(wxRect) outTabRect,
                         TClass(wxRect) outButtonRect, TIntOut x_extent);
int wxAuiTabArt_GetBestTabCtrlSize(TSelf(wxAuiTabArt) pObject, TClass(wxWindow) window,
                                   TClass(wxAuiNotebookPageArray) pages, TSize(width, height));
int wxAuiTabArt_GetIndentSize(TSelf(wxAuiTabArt) pObject);
TClassOwned(wxSize)
    wxAuiTabArt_GetTabSize(TSelf(wxAuiTabArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                           TClass(wxString) caption, TClass(wxBitmap) bitmap, TBool active,
                           int close_button_state, TIntOut x_extent);
void wxAuiTabArt_SetFlags(TSelf(wxAuiTabArt) pObject, int flags);
void wxAuiTabArt_SetMeasuringFont(TSelf(wxAuiTabArt) pObject, TClass(wxFont) font);
void wxAuiTabArt_SetNormalFont(TSelf(wxAuiTabArt) pObject, TClass(wxFont) font);
void wxAuiTabArt_SetSelectedFont(TSelf(wxAuiTabArt) pObject, TClass(wxFont) font);
void wxAuiTabArt_SetColour(TSelf(wxAuiTabArt) pObject, TClass(wxColour) colour);
void wxAuiTabArt_SetActiveColour(TSelf(wxAuiTabArt) pObject, TClass(wxColour) colour);
void wxAuiTabArt_SetSizingInfo(TSelf(wxAuiTabArt) pObject, TSize(width, height), size_t tab_count);

TClassDefExtend(wxAuiSimpleTabArt, wxAuiTabArt) TClass(wxAuiSimpleTabArt)
    wxAuiSimpleTabArt_Create();
TClass(wxAuiTabArt) wxAuiSimpleTabArt_Clone(TSelf(wxAuiSimpleTabArt) pObject);
void wxAuiSimpleTabArt_SetFlags(TSelf(wxAuiSimpleTabArt) pObject, int flags);
void wxAuiSimpleTabArt_SetSizingInfo(TSelf(wxAuiSimpleTabArt) pObject, TSize(width, height),
                                     size_t tabCount);
void wxAuiSimpleTabArt_SetNormalFont(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxFont) font);
void wxAuiSimpleTabArt_SetSelectedFont(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxFont) font);
void wxAuiSimpleTabArt_SetMeasuringFont(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxFont) font);
void wxAuiSimpleTabArt_SetColour(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxColour) colour);
void wxAuiSimpleTabArt_SetActiveColour(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxColour) colour);
void wxAuiSimpleTabArt_DrawBackground(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxDC) dc,
                                      TClass(wxWindow) window, TClass(wxRect) rect);
void wxAuiSimpleTabArt_DrawTab(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxDC) dc,
                               TClass(wxWindow) window, TClass(wxAuiNotebookPage) pane,
                               TClass(wxRect) inRect, int closeButtonState,
                               TClass(wxRect) outTabRect, TClass(wxRect) outButtonRect,
                               TIntOut xExtent);
void wxAuiSimpleTabArt_DrawButton(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxDC) dc,
                                  TClass(wxWindow) window, TClass(wxRect) inRect, int bitmapId,
                                  int buttonState, int orientation, TClass(wxRect) outRect);
int wxAuiSimpleTabArt_GetIndentSize(TSelf(wxAuiSimpleTabArt) pObject);
TClassOwned(wxSize) wxAuiSimpleTabArt_GetTabSize(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxDC) dc,
                                                 TClass(wxWindow) window, TClass(wxString) caption,
                                                 TClass(wxBitmap) bitmap, TBool active,
                                                 int closeButtonState, TIntOut xExtent);
int wxAuiSimpleTabArt_ShowDropDown(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxWindow) window,
                                   TClass(wxAuiNotebookPageArray) items, int activeIdx);
int wxAuiSimpleTabArt_GetBestTabCtrlSize(TSelf(wxAuiSimpleTabArt) pObject, TClass(wxWindow) window,
                                         TClass(wxAuiNotebookPageArray) pages,
                                         TSize(width, height));

TClassDefExtend(wxAuiFlatTabArt, wxAuiTabArt) TClass(wxAuiFlatTabArt) wxAuiFlatTabArt_Create();
TClass(wxAuiTabArt) wxAuiFlatTabArt_Clone(TSelf(wxAuiFlatTabArt) pObject);
void wxAuiFlatTabArt_SetColour(TSelf(wxAuiFlatTabArt) pObject, TClass(wxColour) colour);
void wxAuiFlatTabArt_SetActiveColour(TSelf(wxAuiFlatTabArt) pObject, TClass(wxColour) colour);

TClassDefExtend(wxAuiGenericTabArt, wxAuiTabArt) TClass(wxAuiGenericTabArt)
    wxAuiGenericTabArt_Create();
TClass(wxAuiTabArt) wxAuiGenericTabArt_Clone(TSelf(wxAuiGenericTabArt) pObject);
void wxAuiGenericTabArt_SetColour(TSelf(wxAuiGenericTabArt) pObject, TClass(wxColour) colour);
void wxAuiGenericTabArt_SetActiveColour(TSelf(wxAuiGenericTabArt) pObject, TClass(wxColour) colour);

TClassDefExtend(wxAuiNativeTabArt, wxAuiTabArt) TClass(wxAuiNativeTabArt)
    wxAuiNativeTabArt_Create();
TClass(wxAuiTabArt) wxAuiNativeTabArt_Clone(TSelf(wxAuiNativeTabArt) pObject);
void wxAuiNativeTabArt_SetColour(TSelf(wxAuiNativeTabArt) pObject, TClass(wxColour) colour);
void wxAuiNativeTabArt_SetActiveColour(TSelf(wxAuiNativeTabArt) pObject, TClass(wxColour) colour);

/* wxAuiManager - public member */
TClassDefExtend(wxAuiManager, wxEvtHandler) TClass(wxAuiManager)
    wxAuiManager_Create(TClass(wxWindow) managedWnd, int flags);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxAuiManager_AllowDocksForMinPanes(TSelf(wxAuiManager) pObject, int directions);
TBool wxAuiManager_AlwaysUsesLiveResize(void* window);
// Returns a borrowed pointer to the manager's pane, not a copy.
TClass(wxAuiPaneInfo) wxAuiManager_GetPane(TSelf(wxAuiManager) pObject, void* window);
void wxAuiManager_SetDocksForMinPanesStyle(TSelf(wxAuiManager) pObject, unsigned int style);
void wxAuiManager_Delete(TSelf(wxAuiManager) pObject);
TBool wxAuiManager_DetachPane(TSelf(wxAuiManager) pObject, TClass(wxWindow) window);
// Returns a borrowed pointer to the manager's pane array; its items are the live panes.
TClass(wxAuiPaneInfoArray) wxAuiManager_GetAllPanes(TSelf(wxAuiManager) pObject);
TClass(wxAuiDockArt) wxAuiManager_GetArtProvider(TSelf(wxAuiManager) pObject);
void wxAuiManager_GetDockSizeConstraint(TSelf(wxAuiManager) pObject,
                                        TSizeOutDouble(widthPct, heightPct));
int wxAuiManager_GetFlags(TSelf(wxAuiManager) pObject);
TClass(wxWindow) wxAuiManager_GetManagedWindow(TSelf(wxAuiManager) pObject);
void wxAuiManager_HideHint(TSelf(wxAuiManager) pObject);
TBool wxAuiManager_InsertPane(TSelf(wxAuiManager) pObject, TClass(wxWindow) window,
                              TClass(wxAuiPaneInfo) insertLocation, int insertLevel);
void wxAuiManager_LoadPaneInfo(TSelf(wxAuiManager) pObject, TClass(wxString) panePart,
                               TClass(wxAuiPaneInfo) pane);
TBool wxAuiManager_LoadPerspective(TSelf(wxAuiManager) pObject, TClass(wxString) perspective,
                                   TBool update);
TClassOwned(wxString)
    wxAuiManager_SavePaneInfo(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) pane);
TClassOwned(wxString) wxAuiManager_SavePerspective(TSelf(wxAuiManager) pObject);
void wxAuiManager_SaveLayout(TSelf(wxAuiManager) pObject, TClass(kwxAuiSerializer) serializer);
void wxAuiManager_LoadLayout(TSelf(wxAuiManager) pObject, TClass(kwxAuiDeserializer) deserializer);
void wxAuiManager_SetArtProvider(TSelf(wxAuiManager) pObject, TClass(wxAuiDockArt) artProvider);
void wxAuiManager_SetDockSizeConstraint(TSelf(wxAuiManager) pObject, double widthpct,
                                        double heightpct);
void wxAuiManager_SetFlags(TSelf(wxAuiManager) pObject, int flags);
void wxAuiManager_SetManagedWindow(TSelf(wxAuiManager) pObject, TClass(wxWindow) managedWnd);
void wxAuiManager_ShowHint(TSelf(wxAuiManager) pObject, TClass(wxRect) rect);
void wxAuiManager_UnInit(TSelf(wxAuiManager) pObject);
void wxAuiManager_Update(TSelf(wxAuiManager) pObject);
TBool wxAuiManager_AddPane(TSelf(wxAuiManager) pObject, TClass(wxWindow) window, int direction,
                           TClass(wxString) caption);
TBool wxAuiManager_AddPaneByPaneInfo(TSelf(wxAuiManager) pObject, TClass(wxWindow) window,
                                     TClass(wxAuiPaneInfo) paneInfo);
TBool wxAuiManager_AddPaneByPaneInfoAndDropPosition(TSelf(wxAuiManager) pObject,
                                                    TClass(wxWindow) window,
                                                    TClass(wxAuiPaneInfo) paneInfo, TPoint(x, y));
// Both return a borrowed pointer to the manager's pane, not a copy.
TClass(wxAuiPaneInfo)
    wxAuiManager_GetPaneByWindow(TSelf(wxAuiManager) pObject, TClass(wxWindow) window);
TClass(wxAuiPaneInfo)
    wxAuiManager_GetPaneByName(TSelf(wxAuiManager) pObject, TClass(wxString) name);
TClass(wxAuiManager) wxAuiManager_GetManager(TClass(wxWindow) window);

TBool wxAuiManager_CanDockPanel(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) pane);
TClassOwned(wxSize) wxAuiManager_CalculateNewSplitSize(TSelf(wxAuiManager) pObject);
TClassOwned(wxRect)
    wxAuiManager_CalculateHintRect(TSelf(wxAuiManager) pObject, TClass(wxWindow) paneWindow,
                                   TPoint(x, y), TPoint(offsetX, offsetY));
void wxAuiManager_ClosePane(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) paneInfo);
void wxAuiManager_DrawHintRect(TSelf(wxAuiManager) pObject, TClass(wxWindow) paneWindow,
                               TPoint(x, y), TPoint(offsetX, offsetY));
TBool wxAuiManager_HasLiveResize(TSelf(wxAuiManager) pObject);
void wxAuiManager_MaximizePane(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) paneInfo);
void wxAuiManager_MinimizePane(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) paneInfo);
void wxAuiManager_RestoreMaximizedPane(TSelf(wxAuiManager) pObject);
void wxAuiManager_RestorePane(TSelf(wxAuiManager) pObject, TClass(wxAuiPaneInfo) paneInfo);
TBool wxAuiManager_SplitPane(TSelf(wxAuiManager) pObject, TClass(wxWindow) window,
                             TClass(wxWindow) newWindow, int direction, TPoint(dropX, dropY));
void wxAuiManager_StartPaneDrag(TSelf(wxAuiManager) pObject, TClass(wxWindow) paneWindow,
                                TPoint(offsetX, offsetY));
void wxAuiManager_UpdateHint(TSelf(wxAuiManager) pObject, TClass(wxRect) rect);

TClassDef(wxAuiDockArt) void wxAuiDockArt_DrawBackground(TSelf(wxAuiDockArt) pObject,
                                                         TClass(wxDC) dc, TClass(wxWindow) window,
                                                         int orientation, TClass(wxRect) rect);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxColour) wxAuiDockArt_GetColor(TSelf(wxAuiDockArt) pObject, int id);
int wxAuiDockArt_GetMetricForWindow(TSelf(wxAuiDockArt) pObject, int id, void* window);
void wxAuiDockArt_SetColor(TSelf(wxAuiDockArt) pObject, int id, TClass(wxColour) color);
void wxAuiDockArt_DrawBorder(TSelf(wxAuiDockArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                             TClass(wxRect) rect, TClass(wxAuiPaneInfo) pane);
void wxAuiDockArt_DrawCaption(TSelf(wxAuiDockArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                              TClass(wxString) text, TClass(wxRect) rect,
                              TClass(wxAuiPaneInfo) pane);
void wxAuiDockArt_DrawGripper(TSelf(wxAuiDockArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                              TClass(wxRect) rect, TClass(wxAuiPaneInfo) pane);
void wxAuiDockArt_DrawPaneButton(TSelf(wxAuiDockArt) pObject, TClass(wxDC) dc,
                                 TClass(wxWindow) window, int button, int button_state,
                                 TClass(wxRect) rect, TClass(wxAuiPaneInfo) pane);
void wxAuiDockArt_DrawSash(TSelf(wxAuiDockArt) pObject, TClass(wxDC) dc, TClass(wxWindow) window,
                           int orientation, TClass(wxRect) rect);
TClassOwned(wxColour) wxAuiDockArt_GetColour(TSelf(wxAuiDockArt) pObject, int id);
TClassOwned(wxFont) wxAuiDockArt_GetFont(TSelf(wxAuiDockArt) pObject, int id);
int wxAuiDockArt_GetMetric(TSelf(wxAuiDockArt) pObject, int id);
void wxAuiDockArt_SetColour(TSelf(wxAuiDockArt) pObject, int id, TClass(wxColour) colour);
void wxAuiDockArt_SetFont(TSelf(wxAuiDockArt) pObject, int id, TClass(wxFont) font);
void wxAuiDockArt_SetMetric(TSelf(wxAuiDockArt) pObject, int id, int new_val);

TClassDefExtend(wxAuiPaneInfo, wxAuiDockCoords) TClass(wxAuiPaneInfo) wxAuiPaneInfo_CreateDefault();
void wxAuiPaneInfo_Delete(TSelf(wxAuiPaneInfo) pObject);
TClassOwned(wxString) wxAuiPaneInfo_GetName(TSelf(wxAuiPaneInfo) pObject);
TClassOwned(wxString) wxAuiPaneInfo_GetCaption(TSelf(wxAuiPaneInfo) pObject);
TClass(wxWindow) wxAuiPaneInfo_GetWindow(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockDirection(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockLayer(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockRow(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockPos(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockProportion(TSelf(wxAuiPaneInfo) pObject);
int wxAuiPaneInfo_GetDockSize(TSelf(wxAuiPaneInfo) pObject);
TClassOwned(wxPoint) wxAuiPaneInfo_GetFloatingPos(TSelf(wxAuiPaneInfo) pObject);
TClassOwned(wxSize) wxAuiPaneInfo_GetFloatingSize(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsMaximized(TSelf(wxAuiPaneInfo) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxAuiPaneInfo)
    wxAuiPaneInfo_FloatingClientSize(TSelf(wxAuiPaneInfo) pObject, TClass(wxSize) size);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_IconMin(TSelf(wxAuiPaneInfo) pObject, TClass(wxBitmapBundle) b);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Create(TClass(wxAuiPaneInfo) source);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Bottom(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_BottomDockable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Caption(TSelf(wxAuiPaneInfo) pObject, TClass(wxString) caption);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_CaptionVisible(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_CloseButton(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_DefaultPane(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_DestroyOnClose(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Direction(TSelf(wxAuiPaneInfo) pObject, int direction);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Dock(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_DockFixed(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Dockable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Fixed(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Float(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Floatable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Gripper(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_GripperTop(TSelf(wxAuiPaneInfo) pObject, TBool attop);
TBool wxAuiPaneInfo_HasBorder(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasCaption(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasCloseButton(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasFlag(TSelf(wxAuiPaneInfo) pObject, int flag);
TBool wxAuiPaneInfo_HasGripper(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasGripperTop(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasMaximizeButton(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasMinimizeButton(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_HasPinButton(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Hide(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Icon(TSelf(wxAuiPaneInfo) pObject, TClass(wxBitmap) bitmap);
TBool wxAuiPaneInfo_IsBottomDockable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsDockable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsDocked(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsFixed(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsFloatable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsFloating(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsLeftDockable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsMovable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsOk(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsResizable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsRightDockable(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsShown(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsToolbar(TSelf(wxAuiPaneInfo) pObject);
TBool wxAuiPaneInfo_IsTopDockable(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Layer(TSelf(wxAuiPaneInfo) pObject, int layer);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Left(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_LeftDockable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MaximizeButton(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MinimizeButton(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Movable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Name(TSelf(wxAuiPaneInfo) pObject, TClass(wxString) name);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_PaneBorder(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_PinButton(TSelf(wxAuiPaneInfo) pObject, TBool visible);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Position(TSelf(wxAuiPaneInfo) pObject, int pos);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Resizable(TSelf(wxAuiPaneInfo) pObject, TBool resizable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Right(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_RightDockable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Row(TSelf(wxAuiPaneInfo) pObject, int row);
void wxAuiPaneInfo_SafeSet(TSelf(wxAuiPaneInfo) pObject, TClass(wxAuiPaneInfo) source);
TClass(wxAuiPaneInfo)
    wxAuiPaneInfo_SetFlag(TSelf(wxAuiPaneInfo) pObject, int flag, TBool option_state);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Show(TSelf(wxAuiPaneInfo) pObject, TBool show);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_ToolbarPane(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Top(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_TopDockable(TSelf(wxAuiPaneInfo) pObject, TBool enable);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Window(TSelf(wxAuiPaneInfo) pObject, TClass(wxWindow) window);
TClass(wxAuiPaneInfo)
    wxAuiPaneInfo_Copy(TSelf(wxAuiPaneInfo) pObject, TClass(wxAuiPaneInfo) source);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_BestSize(TSelf(wxAuiPaneInfo) pObject, TSize(width, height));
TClass(wxAuiPaneInfo) wxAuiPaneInfo_BestSizeXY(TSelf(wxAuiPaneInfo) pObject, int x, int y);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Centre(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_Center(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_CentrePane(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_CenterPane(TSelf(wxAuiPaneInfo) pObject);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_FloatingPosition(TSelf(wxAuiPaneInfo) pObject, TPoint(x, y));
TClass(wxAuiPaneInfo) wxAuiPaneInfo_FloatingPositionXY(TSelf(wxAuiPaneInfo) pObject, int x, int y);
TClass(wxAuiPaneInfo)
    wxAuiPaneInfo_FloatingSize(TSelf(wxAuiPaneInfo) pObject, TSize(width, height));
TClass(wxAuiPaneInfo) wxAuiPaneInfo_FloatingSizeXY(TSelf(wxAuiPaneInfo) pObject, int x, int y);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MaxSize(TSelf(wxAuiPaneInfo) pObject, TSize(width, height));
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MaxSizeXY(TSelf(wxAuiPaneInfo) pObject, int x, int y);
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MinSize(TSelf(wxAuiPaneInfo) pObject, TSize(width, height));
TClass(wxAuiPaneInfo) wxAuiPaneInfo_MinSizeXY(TSelf(wxAuiPaneInfo) pObject, int x, int y);

TClass(wxAuiPaneInfo)
    wxAuiPaneInfo_IconBundle(TSelf(wxAuiPaneInfo) pObject, TClass(wxBitmapBundle) bitmap);

TClassDefExtend(wxAuiManagerEvent, wxEvent) TClass(wxAuiManagerEvent)
    wxAuiManagerEvent_Create(int type);
TBool wxAuiManagerEvent_CanVeto(TSelf(wxAuiManagerEvent) pObject);
int wxAuiManagerEvent_GetButton(TSelf(wxAuiManagerEvent) pObject);
TClass(wxDC) wxAuiManagerEvent_GetDC(TSelf(wxAuiManagerEvent) pObject);
TBool wxAuiManagerEvent_GetVeto(TSelf(wxAuiManagerEvent) pObject);
TClass(wxAuiManager) wxAuiManagerEvent_GetManager(TSelf(wxAuiManagerEvent) pObject);
TClass(wxAuiPaneInfo) wxAuiManagerEvent_GetPane(TSelf(wxAuiManagerEvent) pObject);
void wxAuiManagerEvent_SetButton(TSelf(wxAuiManagerEvent) pObject, int button);
void wxAuiManagerEvent_SetCanVeto(TSelf(wxAuiManagerEvent) pObject, TBool can_veto);
void wxAuiManagerEvent_SetDC(TSelf(wxAuiManagerEvent) pObject, TClass(wxDC) paintDC);
void wxAuiManagerEvent_SetManager(TSelf(wxAuiManagerEvent) pObject, TClass(wxAuiManager) manager);
void wxAuiManagerEvent_SetPane(TSelf(wxAuiManagerEvent) pObject, TClass(wxAuiPaneInfo) pane);
void wxAuiManagerEvent_Veto(TSelf(wxAuiManagerEvent) pObject, TBool veto);

TClassDefExtend(wxAuiNotebookEvent, wxBookCtrlEvent) TClass(wxAuiNotebookEvent)
    wxAuiNotebookEvent_Create(int command_type, int win_id);
TClass(wxAuiNotebook) wxAuiNotebookEvent_GetDragSource(TSelf(wxAuiNotebookEvent) pObject);
/* void SetDragSource(wxAuiNotebook* s) { m_dragSource = s; } */

TClassDefExtend(wxBookCtrlEvent, wxNotifyEvent) TClass(wxBookCtrlEvent)
    wxBookCtrlEvent_Create(int commandType, int winid, int nSel, int nOldSel);
int wxBookCtrlEvent_GetSelection(TSelf(wxBookCtrlEvent) pObject);
int wxBookCtrlEvent_GetOldSelection(TSelf(wxBookCtrlEvent) pObject);
/* void    wxBookCtrlEvent_SetSelection(int nSel); */
/* void    wxBookCtrlEvent_SetOldSelection(int nOldSel); */

TClassDefExtend(wxBookCtrlBase, wxControl) TBool
    wxBookCtrlBase_CreateFromDefault(TSelf(wxBookCtrlBase) pObject, TClass(wxWindow) parent,
                                     int winid, TPoint(x, y), TSize(width, height), long style,
                                     TClass(wxString) name);
void wxBookCtrlBase_SetPageSize(TSelf(wxBookCtrlBase) pObject, TSize(width, height));
int wxBookCtrlBase_HitTest(TSelf(wxBookCtrlBase) pObject, TPoint(x, y), TLongOut flags);
int wxBookCtrlBase_HitTestFlags(TSelf(wxBookCtrlBase) pObject, TPoint(x, y), TIntOut flags);
int wxBookCtrlBase_GetPageImage(TSelf(wxBookCtrlBase) pObject, int nPage);
TBool wxBookCtrlBase_SetPageImage(TSelf(wxBookCtrlBase) pObject, int page, int image);
TClass(wxString) wxBookCtrlBase_GetPageText(TSelf(wxBookCtrlBase) pObject, int nPage);
TBool wxBookCtrlBase_SetPageText(TSelf(wxBookCtrlBase) pObject, int page, TClass(wxString) text);
int wxBookCtrlBase_GetSelection(TSelf(wxBookCtrlBase) pObject);
TClass(wxWindow) wxBookCtrlBase_GetCurrentPage(TSelf(wxBookCtrlBase) pObject);
int wxBookCtrlBase_SetSelection(TSelf(wxBookCtrlBase) pObject, int page);
void wxBookCtrlBase_AdvanceSelection(TSelf(wxBookCtrlBase) pObject, TBool forward);
int wxBookCtrlBase_ChangeSelection(TSelf(wxBookCtrlBase) pObject, int page);
int wxBookCtrlBase_FindPage(TSelf(wxBookCtrlBase) pObject, TClass(wxWindow) page);
TBool wxBookCtrlBase_AddPage(TSelf(wxBookCtrlBase) pObject, TClass(wxWindow) page,
                             TClass(wxString) text, TBool select, int imageId);
TBool wxBookCtrlBase_DeleteAllPages(TSelf(wxBookCtrlBase) pObject);
TBool wxBookCtrlBase_DeletePage(TSelf(wxBookCtrlBase) pObject, int page);
TBool wxBookCtrlBase_InsertPage(TSelf(wxBookCtrlBase) pObject, int index, TClass(wxWindow) page,
                                TClass(wxString) text, TBool select, int imageId);
TBool wxBookCtrlBase_RemovePage(TSelf(wxBookCtrlBase) pObject, int page);
int wxBookCtrlBase_GetPageCount(TSelf(wxBookCtrlBase) pObject);
TClass(wxWindow) wxBookCtrlBase_GetPage(TSelf(wxBookCtrlBase) pObject, int page);
void wxBookCtrlBase_AssignImageList(TSelf(wxBookCtrlBase) pObject, TClass(wxImageList) imageList);
void wxBookCtrlBase_SetImageList(TSelf(wxBookCtrlBase) pObject, TClass(wxImageList) imageList);
TClass(wxImageList) wxBookCtrlBase_GetImageList(TSelf(wxBookCtrlBase) pObject);
void wxBookCtrlBase_SetImages(TSelf(wxBookCtrlBase) pObject, TClass(wxBitmapBundleArray) images);
int wxBookCtrlBase_GetImageCount(TSelf(wxBookCtrlBase) pObject);
TBool wxBookCtrlBase_HasImages(TSelf(wxBookCtrlBase) pObject);
TClassOwned(wxIcon) wxBookCtrlBase_GetImage(TSelf(wxBookCtrlBase) pObject, int iconIndex);

TClassDef(wxAuiNotebookPage) TClass(wxWindow)
    wxAuiNotebookPage_Window(TSelf(wxAuiNotebookPage) pObject);
TClassOwned(wxString) wxAuiNotebookPage_Caption(TSelf(wxAuiNotebookPage) pObject);
TClassOwned(wxString) wxAuiNotebookPage_Tooltip(TSelf(wxAuiNotebookPage) pObject);
TClassOwned(wxBitmapBundle) wxAuiNotebookPage_Bitmap(TSelf(wxAuiNotebookPage) pObject);
TClassOwned(wxRect) wxAuiNotebookPage_Rect(TSelf(wxAuiNotebookPage) pObject);
TBool wxAuiNotebookPage_Active(TSelf(wxAuiNotebookPage) pObject);

/** wxAuiNotebookPageArray **/
/** see wxWidgets dynarray.height for additional array functions **/
TClassDef(wxAuiNotebookPageArray) TClass(wxAuiNotebookPageArray) wxAuiNotebookPageArray_Create();
void wxAuiNotebookPageArray_Delete(TSelf(wxAuiNotebookPageArray) pObject);
int wxAuiNotebookPageArray_GetCount(TSelf(wxAuiNotebookPageArray) pObject);
TClassOwned(wxAuiNotebookPage)
    wxAuiNotebookPageArray_Item(TSelf(wxAuiNotebookPageArray) pObject, int index);
/** wxBitmapBundleArray **/
/** see wxWidgets dynarray.height for additional array functions **/
TClassDef(wxBitmapBundleArray) TClass(wxBitmapBundleArray) wxBitmapBundleArray_Create();
void wxBitmapBundleArray_Delete(TSelf(wxBitmapBundleArray) pObject);
int wxBitmapBundleArray_GetCount(TSelf(wxBitmapBundleArray) pObject);
void wxBitmapBundleArray_Add(TSelf(wxBitmapBundleArray) pObject, TClass(wxBitmapBundle) item);

/** wxBitmapVector **/
/** wxVector<wxBitmap>; used by wxBitmapBundle::FromBitmaps() **/
TClassDef(wxBitmapVector) TClass(wxBitmapVector) wxBitmapVector_Create();
void wxBitmapVector_Delete(TSelf(wxBitmapVector) pObject);
int wxBitmapVector_GetCount(TSelf(wxBitmapVector) pObject);
void wxBitmapVector_Add(TSelf(wxBitmapVector) pObject, TClass(wxBitmap) item);
TClassOwned(wxBitmap) wxBitmapVector_Item(TSelf(wxBitmapVector) pObject, int index);

/** wxAuiToolBarItemArray **/
/** see wxWidgets dynarray.height for additional array functions **/
TClassDef(wxAuiToolBarItemArray) TClass(wxAuiToolBarItemArray) wxAuiToolBarItemArray_Create();
void wxAuiToolBarItemArray_Delete(TSelf(wxAuiToolBarItemArray) pObject);
int wxAuiToolBarItemArray_GetCount(TSelf(wxAuiToolBarItemArray) pObject);
void wxAuiToolBarItemArray_Add(TSelf(wxAuiToolBarItemArray) pObject, TClass(wxAuiToolBarItem) item);
TClassOwned(wxAuiToolBarItem)
    wxAuiToolBarItemArray_Item(TSelf(wxAuiToolBarItemArray) pObject, int index);

/** wxAuiTabCtrlArray **/
TClassDef(wxAuiTabCtrlArray) TClass(wxAuiTabCtrlArray) wxAuiTabCtrlArray_Create();
void wxAuiTabCtrlArray_Delete(TSelf(wxAuiTabCtrlArray) pObject);
int wxAuiTabCtrlArray_GetCount(TSelf(wxAuiTabCtrlArray) pObject);
TClass(wxAuiTabCtrl) wxAuiTabCtrlArray_Item(TSelf(wxAuiTabCtrlArray) pObject, int index);

/** wxAuiPaneInfoArray **/
/** see wxWidgets dynarray.height for additional array functions **/
TClassDef(wxAuiPaneInfoArray) TClass(wxAuiPaneInfoArray) wxAuiPaneInfoArray_Create();
void wxAuiPaneInfoArray_Delete(TSelf(wxAuiPaneInfoArray) pObject);
int wxAuiPaneInfoArray_GetCount(TSelf(wxAuiPaneInfoArray) pObject);
// Returns a borrowed pointer to the element, not a copy, so it can be mutated in place.
TClass(wxAuiPaneInfo) wxAuiPaneInfoArray_Item(TSelf(wxAuiPaneInfoArray) pObject, int index);

TClassDefExtend(wxAutoBufferedPaintDC, wxDC) TClass(wxAutoBufferedPaintDC)
    wxAutoBufferedPaintDC_Create(TClass(wxWindow) window);
void wxAutoBufferedPaintDC_Delete(TSelf(wxAutoBufferedPaintDC) self);

TClassDefExtend(wxBitmap, wxGDIObject) void wxBitmap_AddHandler(TClass(wxImageHandler) handler);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxBitmap_CreateWithDIPSize(TSelf(wxBitmap) pObject, TClass(wxSize) sz, double scale,
                                 int depth);
void wxBitmap_CleanUpHandlers();
TClass(wxBitmap) wxBitmap_Create(void* data, int type, TSize(width, height), int depth);
TClass(wxBitmap) wxBitmap_CreateDefault();
TClass(wxBitmap) wxBitmap_CreateEmpty(TSize(width, height), int depth);
TClassOwned(wxBitmap) wxBitmap_CreateFromXPM(void* data);
// Raw .xpm text (a whole file, or the already-stripped lines a C array literal compiles
// to) -> wxBitmap. Mirrors wxIcon_CreateFromXPMString so a port never has to build a
// const char* const[] by hand. Null or empty input yields the null bitmap.
TClass(wxBitmap) wxBitmap_CreateFromXPMString(TString xpm);
TClass(wxBitmap) wxBitmap_CreateLoad(TClass(wxString) name, int type);
TClass(wxBitmap) wxBitmap_CreateFromData(TBytesIn data, size_t size, int bitmap_type);
TClass(wxBitmap) wxBitmap_CreateFromBase64(TBytesIn base64, size_t len, int bitmap_type);
TClass(wxBitmap) wxBitmap_CreateFromIcon(TClass(wxIcon) icon);
// wxBitmap(const char bits[], int width, int height, int depth = 1) — the only route from the
// packed 1bpp XBM bit array (an `#include "smile.xbm"` `smile_bits`) to a bitmap. On MSW a
// depth-1 bitmap is decoded as XBM, so the bits are the .xbm file's own bytes, one bit per
// pixel, rows padded to a byte. Not the same as wxBitmap_Create(..., wxBITMAP_TYPE_XBM_DATA).
TClass(wxBitmap) wxBitmap_CreateFromXBMData(void* bits, TSize(width, height));
void wxBitmap_Delete(TSelf(wxBitmap) pObject);
void* wxBitmap_FindHandlerByExtension(TSelf(wxBitmap) extension, int type);
void* wxBitmap_FindHandlerByName(TClass(wxString) name);
void* wxBitmap_FindHandlerByType(int type);
int wxBitmap_GetDepth(TSelf(wxBitmap) pObject);
int wxBitmap_GetHeight(TSelf(wxBitmap) pObject);
TClass(wxMask) wxBitmap_GetMask(TSelf(wxBitmap) pObject);
void wxBitmap_GetSubBitmap(TSelf(wxBitmap) pObject, TRect(x, y, width, height),
                           TClassRef(wxBitmap) ref);
int wxBitmap_GetWidth(TSelf(wxBitmap) pObject);
void wxBitmap_InitStandardHandlers();
void wxBitmap_InsertHandler(TClass(wxEvtHandler) handler);
int wxBitmap_LoadFile(TSelf(wxBitmap) pObject, TClass(wxString) name, int type);
TBool wxBitmap_IsOk(TSelf(wxBitmap) pObject);
TBool wxBitmap_RemoveHandler(TClass(wxString) name);
int wxBitmap_SaveFile(TSelf(wxBitmap) pObject, TClass(wxString) name, int type,
                      TClass(wxPalette) cmap);

void wxBitmap_SetMask(TSelf(wxBitmap) pObject, TClass(wxMask) mask);

TClassDefExtend(wxBitmapButton, wxButton) TClass(wxBitmapButton)
    wxBitmapButton_Create(TClass(wxWindow) parent, int id, TClass(wxBitmap) bitmap,
                          TRect(left, top, width, height), int style);
TClass(wxBitmapButton)
    wxBitmapButton_CreateWithBundle(TClass(wxWindow) parent, int id, TClass(wxBitmapBundle) bitmap,
                                    TRect(left, top, width, height), int style);
void wxBitmapButton_GetBitmapDisabled(TSelf(wxBitmapButton) pObject, TClassRef(wxBitmap) ref);
void wxBitmapButton_GetBitmapFocus(TSelf(wxBitmapButton) pObject, TClassRef(wxBitmap) ref);
void wxBitmapButton_GetBitmapLabel(TSelf(wxBitmapButton) pObject, TClassRef(wxBitmap) ref);
void wxBitmapButton_GetBitmapSelected(TSelf(wxBitmapButton) pObject, TClassRef(wxBitmap) ref);
int wxBitmapButton_GetMarginX(TSelf(wxBitmapButton) pObject);
int wxBitmapButton_GetMarginY(TSelf(wxBitmapButton) pObject);
void wxBitmapButton_SetBitmapDisabled(TSelf(wxBitmapButton) pObject, TClass(wxBitmap) disabled);
void wxBitmapButton_SetBitmapFocus(TSelf(wxBitmapButton) pObject, TClass(wxBitmap) focus);
void wxBitmapButton_SetBitmapLabel(TSelf(wxBitmapButton) pObject, TClass(wxBitmap) bitmap);
void wxBitmapButton_SetBitmapSelected(TSelf(wxBitmapButton) pObject, TClass(wxBitmap) sel);
// wxAnyButton::SetBitmapLabel() and friends take a wxBitmapBundle in wxWidgets 3.3.
// The bitmap forms above keep working (a wxBitmap converts implicitly); these take
// the bundle unchanged so multi-size bundles survive (DPI-correct bitmaps).
void wxBitmapButton_SetBitmapDisabledBundle(TSelf(wxBitmapButton) pObject,
                                            TClass(wxBitmapBundle) disabled);
void wxBitmapButton_SetBitmapFocusBundle(TSelf(wxBitmapButton) pObject,
                                         TClass(wxBitmapBundle) focus);
void wxBitmapButton_SetBitmapLabelBundle(TSelf(wxBitmapButton) pObject,
                                         TClass(wxBitmapBundle) bitmap);
void wxBitmapButton_SetBitmapSelectedBundle(TSelf(wxBitmapButton) pObject,
                                            TClass(wxBitmapBundle) sel);
void wxBitmapButton_SetMargins(TSelf(wxBitmapButton) pObject, TPoint(x, y));

TClassDefExtend(wxBitmapComboBox, wxComboBox) TClass(wxBitmapComboBox)
    wxBitmapComboBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) value,
                            TRect(x, y, width, height), TArrayString(n, str), int style);
void wxBitmapComboBox_Append(TSelf(wxBitmapComboBox) self, TClass(wxString) item,
                             TClass(wxBitmap) bitmap);
void wxBitmapComboBox_AppendWithClientData(TSelf(wxBitmapComboBox) self, TClass(wxString) item,
                                           TClass(wxBitmap) bitmap, void* data);
void wxBitmapComboBox_Insert(TSelf(wxBitmapComboBox) self, TClass(wxString) item,
                             TClass(wxBitmap) bitmap, int pos);
void wxBitmapComboBox_InsertWithClientData(TSelf(wxBitmapComboBox) self, TClass(wxString) item,
                                           TClass(wxBitmap) bitmap, int pos, void* data);
TClassOwned(wxBitmap) wxBitmapComboBox_GetItemBitmap(TSelf(wxBitmapComboBox) self, int index);
void wxBitmapComboBox_SetItemBitmap(TSelf(wxBitmapComboBox) self, int index,
                                    TClass(wxBitmap) bitmap);
TClassOwned(wxSize) wxBitmapComboBox_GetBitmapSize(TSelf(wxBitmapComboBox) self);

TClassDefExtend(wxBitmapToggleButton, wxToggleButton) TClass(wxBitmapToggleButton)
    wxBitmapToggleButton_Create(TClass(wxWindow) parent, int id, TClass(wxBitmap) bitmap,
                                TRect(x, y, width, height), int style);
TBool wxBitmapToggleButton_Enable(TSelf(wxBitmapToggleButton) pObject, TBool enable);
TBool wxBitmapToggleButton_GetValue(TSelf(wxBitmapToggleButton) pObject);
void wxBitmapToggleButton_SetValue(TSelf(wxBitmapToggleButton) pObject, TBool state);
void wxBitmapToggleButton_SetBitmapLabel(TSelf(wxBitmapToggleButton) pObject,
                                         TClass(wxBitmap) bitmap);

TClassDefExtend(wxBitmapDataObject, wxDataObjectSimple) TClass(wxBitmapDataObject)
    BitmapDataObject_Create(TClass(wxBitmap) bitmap);
TClass(wxBitmapDataObject) BitmapDataObject_CreateEmpty();
void BitmapDataObject_Delete(TSelf(wxBitmapDataObject) pObject);
void BitmapDataObject_GetBitmap(TSelf(wxBitmapDataObject) pObject, TClassRef(wxBitmap) bitmap);
void BitmapDataObject_SetBitmap(TSelf(wxBitmapDataObject) pObject, TClass(wxBitmap) bitmap);

// wxImageDataObject derives from wxCustomDataObject (itself a wxDataObjectSimple); the
// intermediate class is not individually wrapped, so the recorded parent is the same one
// wxBitmapDataObject above uses.
TClassDefExtend(wxImageDataObject, wxDataObjectSimple) TClass(wxImageDataObject)
    ImageDataObject_Create(TClass(wxImage) image);
TClass(wxImageDataObject) ImageDataObject_CreateEmpty();
void ImageDataObject_Delete(TSelf(wxImageDataObject) pObject);
void ImageDataObject_SetImage(TSelf(wxImageDataObject) pObject, TClass(wxImage) image);
TClassOwned(wxImage) ImageDataObject_GetImage(TSelf(wxImageDataObject) pObject);

TClassDefExtend(wxBitmapHandler, wxObject)

    TClassDef(wxBitmapBundle) void wxBitmapBundle_Delete(TSelf(wxBitmapBundle) self);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxBitmapBundle) wxBitmapBundle_FromResources(TClass(wxString) name);
TClassOwned(wxBitmapBundle) wxBitmapBundle_FromBitmaps(TClass(wxBitmapVector) bitmaps);
TClassOwned(wxBitmap) wxBitmapBundle_GetBitmap(TSelf(wxBitmapBundle) pObject, TSize(width, height));
TClassOwned(wxIcon) wxBitmapBundle_GetIcon(TSelf(wxBitmapBundle) pObject, TSize(width, height));
TClassOwned(wxSize) wxBitmapBundle_GetDefaultSize(TSelf(wxBitmapBundle) pObject);
TBool wxBitmapBundle_IsOk(TSelf(wxBitmapBundle) pObject);
TClass(wxBitmapBundle) wxBitmapBundle_CreateFromData(TBytesIn data, size_t size, int bitmap_type);
TClass(wxBitmapBundle) wxBitmapBundle_CreateDefault();
TClass(wxBitmapBundle)
    wxBitmapBundle_CreateFromBase64(TBytesIn base64, size_t len, int bitmap_type);
TClass(wxBitmapBundle)
    wxBitmapBundle_CreateFromSVGBase64(TBytesIn base64, size_t len, int default_w, int default_h);
TClassOwned(wxBitmapBundle) wxBitmapBundle_FromSVGFile(TClass(wxString) file, TSize(width, height));

TClassDef(wxBitmapBundleBuilder) TClass(wxBitmapBundleBuilder) wxBitmapBundleBuilder_Create();
void wxBitmapBundleBuilder_AddData(TSelf(wxBitmapBundleBuilder) builder, TBytesIn data, size_t size,
                                   int bitmap_type);
void wxBitmapBundleBuilder_AddBase64(TSelf(wxBitmapBundleBuilder) builder, TBytesIn base64,
                                     size_t len, int bitmap_type);
TClassOwned(wxBitmapBundle) wxBitmapBundleBuilder_Build(TSelf(wxBitmapBundleBuilder) builder);

TClassDefExtend(wxBoxSizer, wxSizer) TClassOwned(wxSize)
    wxBoxSizer_CalcMin(TSelf(wxBoxSizer) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxSizerItem) wxBoxSizer_AddSpacer(TSelf(wxBoxSizer) pObject, int size);
TClass(wxBoxSizer) wxBoxSizer_Create(int orient);
int wxBoxSizer_GetOrientation(TSelf(wxBoxSizer) pObject);
void wxBoxSizer_RecalcSizes(TSelf(wxBoxSizer) pObject);

TClassDefExtend(wxBrush, wxGDIObject) void wxBrush_Assign(TSelf(wxBrush) pObject,
                                                          TClass(wxBrush) brush);
TClass(wxBrush) wxBrush_CreateDefault();
TClass(wxBrush) wxBrush_CreateFromBitmap(TClass(wxBitmap) bitmap);
TClass(wxBrush) wxBrush_CreateFromColour(TClass(wxColour) col, int style);
// The result is a caller-owned heap copy; release it with wxBrush_Delete.  The
// id is one of the exported BRUSH_STOCK_* constants.
TClass(wxBrush) wxBrush_CreateFromStock(int id);
void wxBrush_Delete(TSelf(wxBrush) pObject);
void wxBrush_GetColour(TSelf(wxBrush) pObject, TClassRef(wxColour) ref);
void wxBrush_GetStipple(TSelf(wxBrush) pObject, TClassRef(wxBitmap) ref);
int wxBrush_GetStyle(TSelf(wxBrush) pObject);
TBool wxBrush_IsEqual(TSelf(wxBrush) pObject, TClass(wxBrush) brush);
TBool wxBrush_IsOk(TSelf(wxBrush) pObject);
void wxBrush_SetColour(TSelf(wxBrush) pObject, TClass(wxColour) col);
void wxBrush_SetColourSingle(TSelf(wxBrush) pObject, TChar red, TChar green, TChar blue);
void wxBrush_SetStipple(TSelf(wxBrush) pObject, TClass(wxBitmap) stipple);
void wxBrush_SetStyle(TSelf(wxBrush) pObject, int style);

TClassDefExtend(wxBufferedDC, wxMemoryDC) TClass(wxBufferedDC)
    wxBufferedDC_CreateByDCAndSize(TClass(wxDC) dc, TSize(width, height), int style);
TClass(wxBufferedDC)
    wxBufferedDC_CreateByDCAndBitmap(TClass(wxDC) dc, TClass(wxBitmap) bitmap, int style);
void wxBufferedDC_Delete(TSelf(wxBufferedDC) self);

// Parent is wxBufferedDC, not wxDC (wx/dcbuffer.h:147).
TClassDefExtend(wxBufferedPaintDC, wxBufferedDC) TClass(wxBufferedPaintDC)
    wxBufferedPaintDC_Create(TClass(wxWindow) window, int style);
TClass(wxBufferedPaintDC)
    wxBufferedPaintDC_CreateWithBitmap(TClass(wxWindow) window, TClass(wxBitmap) bitmap, int style);
void wxBufferedPaintDC_Delete(TSelf(wxBufferedPaintDC) self);

TClassDefExtend(wxBufferedInputStream, wxFilterInputStream)

    TClassDefExtend(wxBufferedOutputStream, wxFilterOutputStream)

        TClassDef(wxBusyCursor) TClass(wxBusyCursor) wxBusyCursor_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxBufferedOutputStream_SeekO(TSelf(wxBufferedOutputStream) pObject, int pos, int mode);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxBufferedInputStream_TellI(TSelf(wxBufferedInputStream) pObject);
void* wxBusyCursor_CreateWithCursor(TSelf(wxBusyCursor) cursor);
void wxBusyCursor_Delete(TSelf(wxBusyCursor) pObject);

TClassDef(wxBusyInfo) TClass(wxBusyInfo)
    wxBusyInfo_Create(TClass(wxString) text, TClass(wxWindow) parent);
TClass(wxBusyInfo) wxBusyInfo_CreateWithFlags(TClass(wxBusyInfoFlags) flags);
void wxBusyInfo_Delete(TSelf(wxBusyInfo) pObject);

TClassDef(wxBusyInfoFlags) TClass(wxBusyInfoFlags) wxBusyInfoFlags_Create();
void wxBusyInfoFlags_SetParent(TSelf(wxBusyInfoFlags) pObject, TClass(wxWindow) parent);
void wxBusyInfoFlags_SetIcon(TSelf(wxBusyInfoFlags) pObject, TClass(wxBitmapBundle) icon);
void wxBusyInfoFlags_SetTitle(TSelf(wxBusyInfoFlags) pObject, TClass(wxString) title);
void wxBusyInfoFlags_SetText(TSelf(wxBusyInfoFlags) pObject, TClass(wxString) text);
void wxBusyInfoFlags_SetForeground(TSelf(wxBusyInfoFlags) pObject, TClass(wxColour) colour);
void wxBusyInfoFlags_SetBackground(TSelf(wxBusyInfoFlags) pObject, TClass(wxColour) colour);
void wxBusyInfoFlags_SetTransparency(TSelf(wxBusyInfoFlags) pObject, TUInt8 alpha);
void wxBusyInfoFlags_Delete(TSelf(wxBusyInfoFlags) pObject);

TClassDefExtend(wxBannerWindow, wxWindow) TClass(wxBannerWindow)
    wxBannerWindow_Create(TClass(wxWindow) parent, int id, int dir, TRect(x, y, width, height),
                          int style);
void wxBannerWindow_SetBitmap(TSelf(wxBannerWindow) self, TClass(wxBitmap) bmp);
void wxBannerWindow_SetText(TSelf(wxBannerWindow) self, TClass(wxString) title,
                            TClass(wxString) message);
void wxBannerWindow_SetGradient(TSelf(wxBannerWindow) self, TClass(wxColour) start,
                                TClass(wxColour) end);

// wxButton : wxButtonBase : wxAnyButton (wx/msw/button.h:17, wx/button.h:25), so the modelled
// parent is wxAnyButton: the button bitmap/label API then resolves instead of reading as absent.
TClassDefExtend(wxButton, wxAnyButton) TClass(wxButton)
    wxButton_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                    TRect(left, top, width, height), int style);
TBool wxButton_SetBackgroundColour(TSelf(wxButton) pObject, TClass(wxColour) colour);
void wxButton_SetDefault(TSelf(wxButton) pObject);
void wxButton_SetAuthNeeded(TSelf(wxButton) pObject, TBool show);
TBool wxButton_GetAuthNeeded(TSelf(wxButton) pObject);
TClassDefExtend(wxCalculateLayoutEvent, wxEvent) TClass(wxCalculateLayoutEvent)
    wxCalculateLayoutEvent_Create(int id);
int wxCalculateLayoutEvent_GetFlags(TSelf(wxCalculateLayoutEvent) pObject);
TClassOwned(wxRect) wxCalculateLayoutEvent_GetRect(TSelf(wxCalculateLayoutEvent) pObject);
void wxCalculateLayoutEvent_SetFlags(TSelf(wxCalculateLayoutEvent) pObject, int flags);
void wxCalculateLayoutEvent_SetRect(TSelf(wxCalculateLayoutEvent) pObject,
                                    TRect(x, y, width, height));

// wxCalendarCtrlBase is abstract (SetDate/GetDate/Mark are pure virtual), so it has no
// Create wrapper. The native calendar and wxGenericCalendarCtrl both derive from it,
// which lets a language binding hold either one through the base type.
TClassDefExtend(wxCalendarCtrlBase, wxControl) TBool
    wxCalendarCtrlBase_AllowMonthChange(TSelf(wxCalendarCtrlBase) pObject);
void wxCalendarCtrlBase_EnableHolidayDisplay(TSelf(wxCalendarCtrlBase) pObject, int display);
void wxCalendarCtrlBase_EnableMonthChange(TSelf(wxCalendarCtrlBase) pObject, TBool enable);
void* wxCalendarCtrlBase_GetAttr(TSelf(wxCalendarCtrlBase) pObject, int day);
void wxCalendarCtrlBase_GetDate(TSelf(wxCalendarCtrlBase) pObject, void* date);
TBool wxCalendarCtrlBase_GetDateRange(TSelf(wxCalendarCtrlBase) pObject, void* lowerdate,
                                      void* upperdate);
void wxCalendarCtrlBase_GetHeaderColourBg(TSelf(wxCalendarCtrlBase) pObject,
                                          TClassRef(wxColour) ref);
void wxCalendarCtrlBase_GetHeaderColourFg(TSelf(wxCalendarCtrlBase) pObject,
                                          TClassRef(wxColour) ref);
void wxCalendarCtrlBase_GetHighlightColourBg(TSelf(wxCalendarCtrlBase) pObject,
                                             TClassRef(wxColour) ref);
void wxCalendarCtrlBase_GetHighlightColourFg(TSelf(wxCalendarCtrlBase) pObject,
                                             TClassRef(wxColour) ref);
void wxCalendarCtrlBase_GetHolidayColourBg(TSelf(wxCalendarCtrlBase) pObject,
                                           TClassRef(wxColour) ref);
void wxCalendarCtrlBase_GetHolidayColourFg(TSelf(wxCalendarCtrlBase) pObject,
                                           TClassRef(wxColour) ref);
int wxCalendarCtrlBase_HitTest(TSelf(wxCalendarCtrlBase) pObject, TPoint(x, y),
                               TClass(wxDateTime) date, TIntOut weekday);
void wxCalendarCtrlBase_Mark(TSelf(wxCalendarCtrlBase) pObject, int day, TBool mark);
void wxCalendarCtrlBase_ResetAttr(TSelf(wxCalendarCtrlBase) pObject, int day);
void wxCalendarCtrlBase_SetAttr(TSelf(wxCalendarCtrlBase) pObject, int day, void* attr);
void wxCalendarCtrlBase_SetDate(TSelf(wxCalendarCtrlBase) pObject, void* date);
TBool wxCalendarCtrlBase_SetDateRange(TSelf(wxCalendarCtrlBase) pObject, void* lowerdate,
                                      void* upperdate);
void wxCalendarCtrlBase_SetHeaderColours(TSelf(wxCalendarCtrlBase) pObject, void* colFg,
                                         void* colBg);
void wxCalendarCtrlBase_SetHighlightColours(TSelf(wxCalendarCtrlBase) pObject, void* colFg,
                                            void* colBg);
void wxCalendarCtrlBase_SetHoliday(TSelf(wxCalendarCtrlBase) pObject, int day);
void wxCalendarCtrlBase_SetHolidayColours(TSelf(wxCalendarCtrlBase) pObject, void* colFg,
                                          void* colBg);

TClassDefExtend(wxCalendarCtrl, wxCalendarCtrlBase) TClass(wxCalendarCtrl)
    wxCalendarCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxDateTime) date,
                          TRect(left, top, width, height), int style);
void wxCalendarCtrl_EnableHolidayDisplay(TSelf(wxCalendarCtrl) pObject, int display);
void wxCalendarCtrl_EnableMonthChange(TSelf(wxCalendarCtrl) pObject, TBool enable);
void* wxCalendarCtrl_GetAttr(TSelf(wxCalendarCtrl) pObject, int day);
void wxCalendarCtrl_GetDate(TSelf(wxCalendarCtrl) pObject, void* date);
TBool wxCalendarCtrl_GetDateRange(TSelf(wxCalendarCtrl) pObject, void* lowerdate, void* upperdate);
void wxCalendarCtrl_GetHeaderColourBg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
void wxCalendarCtrl_GetHeaderColourFg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
void wxCalendarCtrl_GetHighlightColourBg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
void wxCalendarCtrl_GetHighlightColourFg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
void wxCalendarCtrl_GetHolidayColourBg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
void wxCalendarCtrl_GetHolidayColourFg(TSelf(wxCalendarCtrl) pObject, TClassRef(wxColour) ref);
int wxCalendarCtrl_HitTest(TSelf(wxCalendarCtrl) pObject, TPoint(x, y), TClass(wxDateTime) date,
                           TIntOut weekday);
void wxCalendarCtrl_Mark(TSelf(wxCalendarCtrl) pObject, int day, TBool mark);
void wxCalendarCtrl_ResetAttr(TSelf(wxCalendarCtrl) pObject, int day);
void wxCalendarCtrl_SetAttr(TSelf(wxCalendarCtrl) pObject, int day, void* attr);
void wxCalendarCtrl_SetDate(TSelf(wxCalendarCtrl) pObject, void* date);
TBool wxCalendarCtrl_SetDateRange(TSelf(wxCalendarCtrl) pObject, void* lowerdate, void* upperdate);
void wxCalendarCtrl_SetHeaderColours(TSelf(wxCalendarCtrl) pObject, void* colFg, void* colBg);
void wxCalendarCtrl_SetHighlightColours(TSelf(wxCalendarCtrl) pObject, void* colFg, void* colBg);
void wxCalendarCtrl_SetHoliday(TSelf(wxCalendarCtrl) pObject, int day);
void wxCalendarCtrl_SetHolidayColours(TSelf(wxCalendarCtrl) pObject, void* colFg, void* colBg);

// wxGenericCalendarCtrl is always built (src/generic/calctrlg.cpp is part of the core
// library), including on platforms whose wxCalendarCtrl is the native control.
TClassDefExtend(wxGenericCalendarCtrl, wxCalendarCtrlBase) TClass(wxGenericCalendarCtrl)
    wxGenericCalendarCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxDateTime) date,
                                 TRect(left, top, width, height), int style);
void wxGenericCalendarCtrl_EnableYearChange(TSelf(wxGenericCalendarCtrl) pObject, TBool enable);
void wxGenericCalendarCtrl_GetLowerDateLimit(TSelf(wxGenericCalendarCtrl) pObject, void* date);
void wxGenericCalendarCtrl_GetUpperDateLimit(TSelf(wxGenericCalendarCtrl) pObject, void* date);
TBool wxGenericCalendarCtrl_SetLowerDateLimit(TSelf(wxGenericCalendarCtrl) pObject, void* date);
TBool wxGenericCalendarCtrl_SetUpperDateLimit(TSelf(wxGenericCalendarCtrl) pObject, void* date);

TClassDef(wxCalendarDateAttr) TClass(wxCalendarDateAttr)
    wxCalendarDateAttr_Create(void* textColour, void* backColour, void* borderColour, void* font,
                              int border);
TClass(wxCalendarDateAttr) wxCalendarDateAttr_CreateDefault();
// The (border, colBorder) constructor overload. Without it a binding can only reach that
// shape by CreateDefault + SetBorder + SetBorderColour, which leaves HasBorderColour() false
// until the colour is set.
TClass(wxCalendarDateAttr) wxCalendarDateAttr_CreateBorder(int border, TClass(wxColour) colBorder);
void wxCalendarDateAttr_Delete(TSelf(wxCalendarDateAttr) pObject);
void wxCalendarDateAttr_GetBackgroundColour(TSelf(wxCalendarDateAttr) pObject,
                                            TClassRef(wxColour) ref);
int wxCalendarDateAttr_GetBorder(TSelf(wxCalendarDateAttr) pObject);
void wxCalendarDateAttr_GetBorderColour(TSelf(wxCalendarDateAttr) pObject, TClassRef(wxColour) ref);
void wxCalendarDateAttr_GetFont(TSelf(wxCalendarDateAttr) pObject, TClassRef(wxFont) ref);
void wxCalendarDateAttr_GetTextColour(TSelf(wxCalendarDateAttr) pObject, TClassRef(wxColour) ref);
TBool wxCalendarDateAttr_HasBackgroundColour(TSelf(wxCalendarDateAttr) pObject);
TBool wxCalendarDateAttr_HasBorder(TSelf(wxCalendarDateAttr) pObject);
TBool wxCalendarDateAttr_HasBorderColour(TSelf(wxCalendarDateAttr) pObject);
TBool wxCalendarDateAttr_HasFont(TSelf(wxCalendarDateAttr) pObject);
TBool wxCalendarDateAttr_HasTextColour(TSelf(wxCalendarDateAttr) pObject);
TBool wxCalendarDateAttr_IsHoliday(TSelf(wxCalendarDateAttr) pObject);
void wxCalendarDateAttr_SetBackgroundColour(TSelf(wxCalendarDateAttr) pObject,
                                            TClass(wxColour) col);
void wxCalendarDateAttr_SetBorder(TSelf(wxCalendarDateAttr) pObject, int border);
void wxCalendarDateAttr_SetBorderColour(TSelf(wxCalendarDateAttr) pObject, TClass(wxColour) col);
void wxCalendarDateAttr_SetFont(TSelf(wxCalendarDateAttr) pObject, TClass(wxFont) font);
void wxCalendarDateAttr_SetHoliday(TSelf(wxCalendarDateAttr) pObject, int holiday);
void wxCalendarDateAttr_SetTextColour(TSelf(wxCalendarDateAttr) pObject, TClass(wxColour) col);

TClassDefExtend(wxCalendarEvent, wxCommandEvent) void wxCalendarEvent_GetDate(TSelf(wxCalendarEvent)
                                                                                  pObject,
                                                                              void* date);
int wxCalendarEvent_GetWeekDay(TSelf(wxCalendarEvent) pObject);

TClassDef(wxCaret) TClass(wxCaret) wxCaret_Create(TClass(wxWindow) window, int width, int height);
// Deletes a caret the caller created. A caret installed on a window is owned by that window --
// wxWindow::SetCaret() deletes the previously installed caret -- so pass null to SetCaret()
// instead of calling this for an installed caret.
void wxCaret_Delete(TSelf(wxCaret) pObject);
int wxCaret_GetBlinkTime();
// GetPosition()/GetSize() return caller-owned heap copies; release them with
// wxPoint_Delete / wxSize_Delete.  The caret itself stays owned by its window.
TClassOwned(wxPoint) wxCaret_GetPosition(TSelf(wxCaret) pObject);
TClassOwned(wxSize) wxCaret_GetSize(TSelf(wxCaret) pObject);
TClass(wxWindow) wxCaret_GetWindow(TSelf(wxCaret) pObject);
void wxCaret_Hide(TSelf(wxCaret) pObject);
TBool wxCaret_IsOk(TSelf(wxCaret) pObject);
TBool wxCaret_IsVisible(TSelf(wxCaret) pObject);
void wxCaret_Move(TSelf(wxCaret) pObject, TPoint(x, y));
void wxCaret_SetBlinkTime(int milliseconds);
void wxCaret_SetSize(TSelf(wxCaret) pObject, TSize(width, height));
void wxCaret_Show(TSelf(wxCaret) pObject);

TClassDef(wxCaretSuspend) TClass(wxCaretSuspend) wxCaretSuspend_Create(TClass(wxWindow) window);
void wxCaretSuspend_Delete(TSelf(wxCaretSuspend) pObject);

TClassDefExtend(wxCheckBox, wxControl) TClass(wxCheckBox)
    wxCheckBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                      TRect(left, top, width, height), int style);
TClass(wxCheckBox) wxCheckBox_CreateDefault();
TBool wxCheckBox_Create2(TSelf(wxCheckBox) pObject, TClass(wxWindow) parent, int id,
                         TClass(wxString) text, TRect(left, top, width, height), int style);
void wxCheckBox_Delete(TSelf(wxCheckBox) pObject);
TBool wxCheckBox_GetValue(TSelf(wxCheckBox) pObject);
TBool wxCheckBox_IsChecked(TSelf(wxCheckBox) pObject);
void wxCheckBox_SetValue(TSelf(wxCheckBox) pObject, TBoolInt value);
int wxCheckBox_Get3StateValue(TSelf(wxCheckBox) pObject);
TBool wxCheckBox_Is3State(TSelf(wxCheckBox) pObject);
void wxCheckBox_Set3StateValue(TSelf(wxCheckBox) pObject, int state);
TBool wxCheckBox_Is3rdStateAllowedForUser(TSelf(wxCheckBox) self);

TClassDefExtend(wxCheckListBox, wxListBox) void wxCheckListBox_Check(TSelf(wxCheckListBox) pObject,
                                                                     int item, TBool check);
TClass(wxCheckListBox)
    wxCheckListBox_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                          TArrayString(n, str), int style);
void wxCheckListBox_Delete(TSelf(wxCheckListBox) pObject);
int wxCheckListBox_GetCheckedItems(TSelf(wxCheckListBox) pObject, TIntArrayOut checkedItems,
                                   int allocated);
TBool wxCheckListBox_IsChecked(TSelf(wxCheckListBox) pObject, int item);

TClassDefExtend(wxChoice, wxControl) void wxChoice_Append(TSelf(wxChoice) pObject,
                                                          TClass(wxString) item);
// Append with untyped (void*) client data.  The pointer is stored, not copied, and is
// owned by the caller — wxWidgets does not delete it.
int wxChoice_AppendWithClientData(TSelf(wxChoice) pObject, TClass(wxString) item, void* clientData);
// Append with a wxClientData object; the control takes ownership of it.
int wxChoice_AppendWithClientObject(TSelf(wxChoice) pObject, TClass(wxString) item,
                                    TClass(wxClientData) clientData);
void wxChoice_Clear(TSelf(wxChoice) pObject);
TClass(wxChoice) wxChoice_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                                 TArrayString(n, str), int style);
void wxChoice_Delete(TSelf(wxChoice) pObject, int index);
int wxChoice_FindString(TSelf(wxChoice) pObject, TClass(wxString) str);
int wxChoice_GetCount(TSelf(wxChoice) pObject);
int wxChoice_GetSelection(TSelf(wxChoice) pObject);
TClass(wxString) wxChoice_GetString(TSelf(wxChoice) pObject, int index);
void wxChoice_SetSelection(TSelf(wxChoice) pObject, int index);
void wxChoice_SetString(TSelf(wxChoice) pObject, int index, TClass(wxString) str);
TBool wxChoice_SetStringSelection(TSelf(wxChoice) pObject, TClass(wxString) str);
void wxChoice_SetColumns(TSelf(wxChoice) pObject, int n);
int wxChoice_GetColumns(TSelf(wxChoice) pObject);
int wxChoice_GetCurrentSelection(TSelf(wxChoice) pObject);

TClassDef(wxClassInfo) void* wxClassInfo_CreateClassByName(TSelf(wxClassInfo) info);
void* wxClassInfo_GetClassName(TSelf(wxClassInfo) info);
TBool wxClassInfo_IsKindOf(TSelf(wxClassInfo) pObject, TClass(wxString) name);

TClassDefExtend(wxClient, wxClientBase)

    TClassDefExtend(wxClientBase, wxObject)

        TClassDefExtend(wxClientDC, wxWindowDC) TClass(wxClientDC)
            wxClientDC_Create(TClass(wxWindow) win);
void wxClientDC_Delete(TSelf(wxClientDC) pObject);

TClassDef(wxClientData) TClass(wxClientData) wxClientData_Create();
void wxClientData_Delete(TSelf(wxClientData) pObject);

TClassDef(wxClientDataContainer) TClass(wxClientDataContainer) wxClientDataContainer_Create();
void wxClientDataContainer_Delete(TSelf(wxClientDataContainer) pObject);
void wxClientDataContainer_SetClientObject(TSelf(wxClientDataContainer) pObject,
                                           TClass(wxClientData) data);
TClass(wxClientData) wxClientDataContainer_GetClientObject(TSelf(wxClientDataContainer) pObject);
void wxClientDataContainer_SetClientData(TSelf(wxClientDataContainer) pObject, void* data);
void* wxClientDataContainer_GetClientData(TSelf(wxClientDataContainer) pObject);

TClassDefExtend(wxClipboard, wxObject) TBool
    wxClipboard_AddData(TSelf(wxClipboard) pObject, TClass(wxDataObject) data);
void wxClipboard_Clear(TSelf(wxClipboard) pObject);
void wxClipboard_Close(TSelf(wxClipboard) pObject);
TClass(wxClipboard) wxClipboard_Create();
TBool wxClipboard_Flush(TSelf(wxClipboard) pObject);
TBool wxClipboard_GetData(TSelf(wxClipboard) pObject, TClass(wxDataObject) data);
TBool wxClipboard_IsOpened(TSelf(wxClipboard) pObject);
TBool wxClipboard_IsSupported(TSelf(wxClipboard) pObject, TClass(wxDataFormat) format);
TBool wxClipboard_Open(TSelf(wxClipboard) pObject);
TBool wxClipboard_SetData(TSelf(wxClipboard) pObject, TClass(wxDataObject) data);
void wxClipboard_UsePrimarySelection(TSelf(wxClipboard) pObject, TBool primary);

TClassDefExtend(wxCollapsibleHeaderCtrl, wxControl) TClass(wxCollapsibleHeaderCtrl)
    wxCollapsibleHeaderCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                                   TRect(x, y, width, height), int style);
TBool wxCollapsibleHeaderCtrl_IsCollapsed(TSelf(wxCollapsibleHeaderCtrl) pObject);
void wxCollapsibleHeaderCtrl_SetCollapsed(TSelf(wxCollapsibleHeaderCtrl) pObject, TBool collapsed);

TClassDefExtend(wxCollapsiblePane, wxControl) TClass(wxCollapsiblePane)
    wxCollapsiblePane_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                             TRect(x, y, width, height), int style);
void wxCollapsiblePane_Collapse(TSelf(wxCollapsiblePane) pObject, TBool collapse);
void wxCollapsiblePane_Expand(TSelf(wxCollapsiblePane) pObject);
TBool wxCollapsiblePane_IsCollapsed(TSelf(wxCollapsiblePane) pObject);
TBool wxCollapsiblePane_IsExpanded(TSelf(wxCollapsiblePane) pObject);
TClass(wxWindow) wxCollapsiblePane_GetPane(TSelf(wxCollapsiblePane) pObject);
TClass(wxString) wxCollapsiblePane_GetLabel(TSelf(wxCollapsiblePane) pObject);
void wxCollapsiblePane_SetLabel(TSelf(wxCollapsiblePane) pObject, TClass(wxString) label);

TClassDefExtend(wxCollapsiblePaneEvent, wxCommandEvent) TBool
    wxCollapsiblePaneEvent_GetCollapsed(TSelf(wxCollapsiblePaneEvent) pObject);
void wxCollapsiblePaneEvent_SetCollapsed(TSelf(wxCollapsiblePaneEvent) pObject, TBool collapsed);

TClassDefExtend(wxCloseEvent, wxEvent) TBool wxCloseEvent_CanVeto(TSelf(wxCloseEvent) pObject);
TBool wxCloseEvent_GetLoggingOff(TSelf(wxCloseEvent) pObject);
TBool wxCloseEvent_GetVeto(TSelf(wxCloseEvent) pObject);
void wxCloseEvent_SetCanVeto(TSelf(wxCloseEvent) pObject, TBool canVeto);
void wxCloseEvent_SetLoggingOff(TSelf(wxCloseEvent) pObject, TBool logOff);
void wxCloseEvent_Veto(TSelf(wxCloseEvent) pObject, TBool veto);

TClassDefExtend(wxClosure, wxObject) TClass(wxClosure)
    wxClosure_Create(TClosureFun fun, void* data);
// Creates a closure that frees itself when its last binding goes away: the
// null-event notification is delivered first, then the handle is deleted.
TClass(wxClosure) wxClosure_CreateOwned(TClosureFun fun, void* data);
void* wxClosure_GetData(TSelf(wxClosure) pObject);

// wxColourDatabase has no parent class and no factory: the only instance is the global
// wxTheColourDatabase, which is what wxColourDatabase_Get() returns. That result is
// borrowed -- never delete it. Find() returns a newly allocated wxColour, so the caller
// owns it and may test wxColour_IsOk() on the result. GetNameCount()/GetNameAt() stand
// in for the wxVector<wxString> that GetAllNames() returns (there is no marshalable
// vector type): every call rebuilds the vector, so read the count once and index into
// it. UseScheme() takes wxColourDatabase::Scheme as an int -- see the exported
// ColourDatabase_CSS and ColourDatabase_Traditional constants.
TClassDef(wxColourDatabase) TClass(wxColourDatabase) wxColourDatabase_Get();
void wxColourDatabase_AddColour(TSelf(wxColourDatabase) pObject, TClass(wxString) colourName,
                                TClass(wxColour) colour);
TClassOwned(wxColour)
    wxColourDatabase_Find(TSelf(wxColourDatabase) pObject, TClass(wxString) colourName);
TClassOwned(wxString)
    wxColourDatabase_FindName(TSelf(wxColourDatabase) pObject, TClass(wxColour) colour);
int wxColourDatabase_GetNameCount(TSelf(wxColourDatabase) pObject);
TClassOwned(wxString) wxColourDatabase_GetNameAt(TSelf(wxColourDatabase) pObject, int index);
void wxColourDatabase_UseScheme(TSelf(wxColourDatabase) pObject, int scheme);

TClassDefExtend(wxColour, wxObject) TUInt8 wxColour_Alpha(TSelf(wxColour) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxString) wxColour_GetAsString(TSelf(wxColour) pObject, long flags);
void wxColour_MakeDisabled(TByteOut r, TByteOut g, TByteOut b, unsigned char brightness);
void wxColour_Assign(TSelf(wxColour) pObject, void* other);
TUInt8 wxColour_Blue(TSelf(wxColour) pObject);
void wxColour_Copy(TSelf(wxColour) pObject, void* other);
TClass(wxColour) wxColour_CreateByName(TClass(wxString) name);
TClass(wxColour) wxColour_CreateEmpty();
// The result is a caller-owned heap copy; release it with wxColour_Delete.  The
// id is one of the exported COLOUR_STOCK_* constants.
TClass(wxColour) wxColour_CreateFromStock(int id);
TClass(wxColour) wxColour_CreateRGB(TUInt8 red, TUInt8 green, TUInt8 blue, TUInt8 alpha);
void wxColour_Delete(TSelf(wxColour) pObject);
TUInt8 wxColour_Green(TSelf(wxColour) pObject);
TBool wxColour_IsOk(TSelf(wxColour) pObject);
TUInt8 wxColour_Red(TSelf(wxColour) pObject);
void wxColour_Set(TSelf(wxColour) pObject, TUInt8 red, TUInt8 green, TUInt8 blue, TUInt8 alpha);
void wxColour_SetByName(TSelf(wxColour) pObject, TClass(wxString) name);
TBool wxColour_ValidName(TStringVoid name);

TClassDefExtend(wxColourData, wxObject) TClass(wxColourData) wxColourData_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxColourData_SetChooseAlpha(TSelf(wxColourData) pObject, TBool flag);
void wxColourData_Delete(TSelf(wxColourData) pObject);
TBool wxColourData_GetChooseFull(TSelf(wxColourData) pObject);
void wxColourData_GetColour(TSelf(wxColourData) pObject, TClassRef(wxColour) ref);
void wxColourData_GetCustomColour(TSelf(wxColourData) pObject, int index, TClassRef(wxColour) ref);
void wxColourData_SetChooseFull(TSelf(wxColourData) pObject, TBool flag);
void wxColourData_SetColour(TSelf(wxColourData) pObject, TClass(wxColour) colour);
void wxColourData_SetCustomColour(TSelf(wxColourData) pObject, int index, TClass(wxColour) colour);

TClassDefExtend(wxColourDialog, wxDialog) TClass(wxColourDialog)
    wxColourDialog_Create(TClass(wxWindow) parent, TClass(wxColourData) col);
void wxColourDialog_GetColourData(TSelf(wxColourDialog) pObject, TClassRef(wxColourData) ref);

TClassDefExtend(wxCommandLinkButton, wxButton) TClass(wxCommandLinkButton)
    wxCommandLinkButton_Create(TClass(wxWindow) parent, int id, TClass(wxString) mainLabel,
                               TClass(wxString) note, TRect(x, y, width, height), int style);
void wxCommandLinkButton_SetMainLabel(TSelf(wxCommandLinkButton) self, TClass(wxString) mainLabel);
void wxCommandLinkButton_SetNote(TSelf(wxCommandLinkButton) self, TClass(wxString) note);
TClass(wxString) wxCommandLinkButton_GetMainLabel(TSelf(wxCommandLinkButton) self);
TClass(wxString) wxCommandLinkButton_GetNote(TSelf(wxCommandLinkButton) self);
void wxCommandLinkButton_SetMainLabelAndNote(TSelf(wxCommandLinkButton) self,
                                             TClass(wxString) mainLabel, TClass(wxString) note);

TClassDefExtend(wxComboBox, wxChoice) void wxComboBox_Append(TSelf(wxComboBox) pObject,
                                                             TClass(wxString) item);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxComboBox_Dismiss(TSelf(wxComboBox) pObject);
TBool wxComboBox_IsListEmpty(TSelf(wxComboBox) pObject);
void wxComboBox_Popup(TSelf(wxComboBox) pObject);
void wxComboBox_AppendData(TSelf(wxComboBox) pObject, TClass(wxString) item, void* clientData);
void wxComboBox_Clear(TSelf(wxComboBox) pObject);
void wxComboBox_Copy(TSelf(wxComboBox) pObject);
TClass(wxComboBox)
    wxComboBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                      TRect(left, top, width, height), TArrayString(n, str), int style);
void wxComboBox_Cut(TSelf(wxComboBox) pObject);
void wxComboBox_Delete(TSelf(wxComboBox) pObject, int index);
int wxComboBox_FindString(TSelf(wxComboBox) pObject, TClass(wxString) str);
TClass(wxClientData) wxComboBox_GetClientData(TSelf(wxComboBox) pObject, int index);
int wxComboBox_GetCount(TSelf(wxComboBox) pObject);
int wxComboBox_GetInsertionPoint(TSelf(wxComboBox) pObject);
int wxComboBox_GetLastPosition(TSelf(wxComboBox) pObject);
int wxComboBox_GetSelection(TSelf(wxComboBox) pObject);
TClass(wxString) wxComboBox_GetString(TSelf(wxComboBox) pObject, int index);
TClass(wxString) wxComboBox_GetStringSelection(TSelf(wxComboBox) pObject);
TClass(wxString) wxComboBox_GetValue(TSelf(wxComboBox) pObject);
void wxComboBox_SetValue(TSelf(wxComboBox) pObject, TClass(wxString) value);
void wxComboBox_Paste(TSelf(wxComboBox) pObject);
void wxComboBox_Remove(TSelf(wxComboBox) pObject, int from, int toPos);
void wxComboBox_Replace(TSelf(wxComboBox) pObject, int from, int toPos, TClass(wxString) value);
void wxComboBox_SetClientData(TSelf(wxComboBox) pObject, int index,
                              TClass(wxClientData) clientData);
void wxComboBox_SetEditable(TSelf(wxComboBox) pObject, TBool editable);
void wxComboBox_SetInsertionPoint(TSelf(wxComboBox) pObject, int pos);
void wxComboBox_SetInsertionPointEnd(TSelf(wxComboBox) pObject);
void wxComboBox_SetSelection(TSelf(wxComboBox) pObject, int index);
void wxComboBox_SetString(TSelf(wxComboBox) pObject, int index, TClass(wxString) str);
void wxComboBox_SetTextSelection(TSelf(wxComboBox) pObject, int from, int toPos);

TClassDefExtend(wxCommand, wxObject)

    TClassDefExtend(wxCommandEvent, wxEvent) TClass(wxCommandEvent)
        wxCommandEvent_Create(int type, int id);
void wxCommandEvent_Delete(TSelf(wxCommandEvent) pObject);
TClass(wxClientData) wxCommandEvent_GetClientData(TSelf(wxCommandEvent) pObject);
TClass(wxClientData) wxCommandEvent_GetClientObject(TSelf(wxCommandEvent) pObject);
long wxCommandEvent_GetExtraLong(TSelf(wxCommandEvent) pObject);
int wxCommandEvent_GetInt(TSelf(wxCommandEvent) pObject);
int wxCommandEvent_GetSelection(TSelf(wxCommandEvent) pObject);
TClassOwned(wxString) wxCommandEvent_GetString(TSelf(wxCommandEvent) pObject);
TBool wxCommandEvent_IsChecked(TSelf(wxCommandEvent) pObject);
TBool wxCommandEvent_IsSelection(TSelf(wxCommandEvent) pObject);
void wxCommandEvent_SetClientData(TSelf(wxCommandEvent) pObject, TClass(wxClientData) clientData);
void wxCommandEvent_SetClientObject(TSelf(wxCommandEvent) pObject,
                                    TClass(wxClientData) clientObject);
void wxCommandEvent_SetExtraLong(TSelf(wxCommandEvent) pObject, long extraLong);
void wxCommandEvent_SetInt(TSelf(wxCommandEvent) pObject, int intValue);
void wxCommandEvent_SetString(TSelf(wxCommandEvent) pObject, TClass(wxString) str);

TClassDef(wxCommandLineParser)

    TClassDefExtend(wxCommandProcessor, wxObject) TBool
    wxCommandProcessor_CanRedo(TSelf(wxCommandProcessor) pObject);
TBool wxCommandProcessor_CanUndo(TSelf(wxCommandProcessor) pObject);
void wxCommandProcessor_ClearCommands(TSelf(wxCommandProcessor) pObject);
void wxCommandProcessor_Delete(TSelf(wxCommandProcessor) pObject);
int wxCommandProcessor_GetCommands(TSelf(wxCommandProcessor) pObject, void* ref);
void* wxCommandProcessor_GetEditMenu(TSelf(wxCommandProcessor) pObject);
int wxCommandProcessor_GetMaxCommands(TSelf(wxCommandProcessor) pObject);
void wxCommandProcessor_Initialize(TSelf(wxCommandProcessor) pObject);
int wxCommandProcessor_Redo(TSelf(wxCommandProcessor) pObject);
void wxCommandProcessor_SetEditMenu(TSelf(wxCommandProcessor) pObject, TClass(wxMenu) menu);
void wxCommandProcessor_SetMenuStrings(TSelf(wxCommandProcessor) pObject);
int wxCommandProcessor_Submit(TSelf(wxCommandProcessor) pObject, TClass(wxCommand) command,
                              int storeIt);
int wxCommandProcessor_Undo(TSelf(wxCommandProcessor) pObject);
void* wxCommandProcessor_wxCommandProcessor(int maxCommands);

TClassDef(wxCondition) void wxCondition_Broadcast(TSelf(wxCondition) pObject);
TClass(wxCondition) wxCondition_Create(void* mutex);
void wxCondition_Delete(TSelf(wxCondition) pObject);
void wxCondition_Signal(TSelf(wxCondition) pObject);
void wxCondition_Wait(TSelf(wxCondition) pObject);
int wxCondition_WaitFor(TSelf(wxCondition) pObject, int sec, int nsec);

TClassDef(wxConfigBase) TClass(wxConfigBase) wxConfigBase_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxConfigBase_Read(TSelf(wxConfigBase) pObject, TClass(wxString) key, void* pStr);
TBool wxConfigBase_Write(TSelf(wxConfigBase) pObject, TClass(wxString) key, TClass(wxString) value);
void wxConfigBase_Delete(TSelf(wxConfigBase) pObject);
TBool wxConfigBase_DeleteAll(TSelf(wxConfigBase) pObject);
TBool wxConfigBase_DeleteEntry(TSelf(wxConfigBase) pObject, TClass(wxString) key,
                               TBool bDeleteGroupIfEmpty);
TBool wxConfigBase_DeleteGroup(TSelf(wxConfigBase) pObject, TClass(wxString) key);
TBool wxConfigBase_Exists(TSelf(wxConfigBase) pObject, TClass(wxString) strName);
TClass(wxString) wxConfigBase_ExpandEnvVars(TSelf(wxConfigBase) pObject, TClass(wxString) str);
TBool wxConfigBase_Flush(TSelf(wxConfigBase) pObject, TBool bCurrentOnly);
TClass(wxString) wxConfigBase_GetAppName(TSelf(wxConfigBase) pObject);
int wxConfigBase_GetEntryType(TSelf(wxConfigBase) pObject, TClass(wxString) name);
TClass(wxString) wxConfigBase_GetFirstEntry(TSelf(wxConfigBase) pObject, void* lIndex);
TClass(wxString) wxConfigBase_GetFirstGroup(TSelf(wxConfigBase) pObject, void* lIndex);
TClass(wxString) wxConfigBase_GetNextEntry(TSelf(wxConfigBase) pObject, void* lIndex);
TClass(wxString) wxConfigBase_GetNextGroup(TSelf(wxConfigBase) pObject, void* lIndex);
int wxConfigBase_GetNumberOfEntries(TSelf(wxConfigBase) pObject, TBool bRecursive);
int wxConfigBase_GetNumberOfGroups(TSelf(wxConfigBase) pObject, TBool bRecursive);
TClass(wxString) wxConfigBase_GetPath(TSelf(wxConfigBase) pObject);
int wxConfigBase_GetStyle(TSelf(wxConfigBase) pObject);
TClass(wxString) wxConfigBase_GetVendorName(TSelf(wxConfigBase) pObject);
TBool wxConfigBase_HasEntry(TSelf(wxConfigBase) pObject, TClass(wxString) strName);
TBool wxConfigBase_HasGroup(TSelf(wxConfigBase) pObject, TClass(wxString) strName);
TBool wxConfigBase_IsExpandingEnvVars(TSelf(wxConfigBase) pObject);
TBool wxConfigBase_IsRecordingDefaults(TSelf(wxConfigBase) pObject);
TBool wxConfigBase_ReadBool(TSelf(wxConfigBase) pObject, TClass(wxString) key, TBool defVal);
double wxConfigBase_ReadDouble(TSelf(wxConfigBase) pObject, TClass(wxString) key, double defVal);
int wxConfigBase_ReadInteger(TSelf(wxConfigBase) pObject, TClass(wxString) key, int defVal);
TClass(wxString) wxConfigBase_ReadString(TSelf(wxConfigBase) pObject, TClass(wxString) key,
                                         TClass(wxString) defVal);
TBool wxConfigBase_RenameEntry(TSelf(wxConfigBase) pObject, TClass(wxString) oldName,
                               TClass(wxString) newName);
TBool wxConfigBase_RenameGroup(TSelf(wxConfigBase) pObject, TClass(wxString) oldName,
                               TClass(wxString) newName);
void wxConfigBase_SetAppName(TSelf(wxConfigBase) pObject, TClass(wxString) appName);
void wxConfigBase_SetExpandEnvVars(TSelf(wxConfigBase) pObject, TBool bDoIt);
void wxConfigBase_SetPath(TSelf(wxConfigBase) pObject, TClass(wxString) strPath);
void wxConfigBase_SetRecordDefaults(TSelf(wxConfigBase) pObject, TBool bDoIt);
void wxConfigBase_SetStyle(TSelf(wxConfigBase) pObject, int style);
void wxConfigBase_SetVendorName(TSelf(wxConfigBase) pObject, TClass(wxString) vendorName);
TBool wxConfigBase_WriteBool(TSelf(wxConfigBase) pObject, TClass(wxString) key, TBool value);
TBool wxConfigBase_WriteDouble(TSelf(wxConfigBase) pObject, TClass(wxString) key, double value);
TBool wxConfigBase_WriteInteger(TSelf(wxConfigBase) pObject, TClass(wxString) key, int value);
TBool wxConfigBase_WriteLong(TSelf(wxConfigBase) pObject, TClass(wxString) key, long value);
TBool wxConfigBase_WriteString(TSelf(wxConfigBase) pObject, TClass(wxString) key,
                               TClass(wxString) value);

TClassDefExtend(wxConnection, wxConnectionBase)

    TClassDefExtend(wxConnectionBase, wxObject)

        TClassDefExtend(wxContextHelp, wxObject) TBool
    wxContextHelp_BeginContextHelp(TSelf(wxContextHelp) pObject, TClass(wxWindow) win);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxConnectionBase_IsTextFormat(int format);
// ---- Phase 6 R5b: callable base implementations (plan section 6.2) ----
// The sample calls these through wxConnection, which the model links to
// wxConnectionBase, so the exports live on the declaring base and resolve on the
// receiver chain.  Disconnect/Request are pure on the base and dispatch to the
// concrete connection; OnPoke is qualified so a kwxConnection override is not re-entered.
EXPORT TBool wxConnectionBase_Disconnect(TSelf(wxConnectionBase) pObject);
EXPORT void* wxConnectionBase_Request(TSelf(wxConnectionBase) pObject, TClass(wxString) item,
                                      void* size, int format);
EXPORT TBool wxConnectionBase_OnPoke(TSelf(wxConnectionBase) pObject, TClass(wxString) topic,
                                     TClass(wxString) item, void* data, int size, int format);
TClass(wxContextHelp) wxContextHelp_Create(TClass(wxWindow) win, TBool beginHelp);
void wxContextHelp_Delete(TSelf(wxContextHelp) pObject);
TBool wxContextHelp_EndContextHelp(TSelf(wxContextHelp) pObject);

TClassDefExtend(wxContextHelpButton, wxBitmapButton) TClass(wxContextHelpButton)
    wxContextHelpButton_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                               long style);

TClassDefExtend(wxContextMenuEvent,
                wxCommandEvent) void wxContextMenuEvent_GetPosition(TSelf(wxContextMenuEvent)
                                                                        pObject,
                                                                    TPointOut(x, y));
void wxContextMenuEvent_SetPosition(TSelf(wxContextMenuEvent) pObject, TPoint(x, y));

TClassDefExtend(wxControl, wxWindow) TClass(wxControl)
    wxControl_Create(TClass(wxWindow) parent, int id, TRect(pos_x, pos_y, width, height),
                     long style);
void wxControl_Command(TSelf(wxControl) pObject, TClass(wxEvent) event);
TClass(wxString) wxControl_GetLabel(TSelf(wxControl) pObject);
void wxControl_SetLabel(TSelf(wxControl) pObject, TClass(wxString) text);
void wxControl_SetLabelText(TSelf(wxControl) pObject, TClass(wxString) text);
TClass(wxString) wxControl_GetLabelText(TSelf(wxControl) pObject);
TBool wxControl_SetLabelMarkup(TSelf(wxControl) pObject, TClass(wxString) markup);
int wxControl_GetAlignment(TSelf(wxControl) pObject);
void wxControl_GetSizeFromText(TSelf(wxControl) pObject, TClass(wxString) text,
                               TSizeOut(width, height));
void wxControl_GetSizeFromTextSize(TSelf(wxControl) pObject, int xlen, int ylen,
                                   TSizeOut(width, height));
// wxControl::GetSizeFromTextSize() as a size; pass -1 for ylen to get the C++ default.
TClassOwned(wxSize) wxControl_GetSizeFromTextSizeWH(TSelf(wxControl) pObject, int xlen, int ylen);
TClass(wxString) wxControl_RemoveMnemonics(TClass(wxString) str);
TClass(wxString) wxControl_Ellipsize(TClass(wxString) label, TClass(wxDC) dc, int mode,
                                     int max_width, int flags);
TClass(wxString) wxControl_EscapeMnemonics(TClass(wxString) str);

TClassDefExtend(wxCountingOutputStream, wxOutputStream)

    TClassDef(wxCriticalSection) TClass(wxCriticalSection) wxCriticalSection_Create();
void wxCriticalSection_Delete(TSelf(wxCriticalSection) pObject);
void wxCriticalSection_Enter(TSelf(wxCriticalSection) pObject);
void wxCriticalSection_Leave(TSelf(wxCriticalSection) pObject);

TClassDef(wxCriticalSectionLocker)

    TClassDefExtend(wxCursor, wxBitmap) TClass(wxCursor) Cursor_CreateFromStock(int id);
TClass(wxCursor) Cursor_CreateFromImage(TClass(wxImage) image);
TClass(wxCursor) Cursor_CreateLoad(TClass(wxString) name, long type, TSize(width, height));
// wxDROP_ICON(name) is wxCursor(name##_xpm): the cursor built from a compile-time XPM
// array. Accepts either the raw text of a .xpm file or the already-stripped lines such
// an array literal compiles to, exactly like wxIcon_CreateFromXPMString.
// The result is caller-owned (TClassOwned) and must be released with wxCursor_Delete; the
// three legacy Cursor_Create... siblings above still say TClass - a known, separate,
// swept-later issue.
TClassOwned(wxCursor) Cursor_CreateFromXPMString(TString xpm);

// bitmaps is a wxBitmapBundle -- build one with wxBitmapBundle_FromBitmaps over a
// wxBitmapVector. The hotspot is in default-size bitmap pixels; wxWidgets scales it for
// the other sizes. Both GetCursorFor* results are newly allocated wxCursor objects that
// the caller must delete.
TClassDef(wxCursorBundle) TClass(wxCursorBundle)
    wxCursorBundle_Create(TClass(wxBitmapBundle) bitmaps, TPoint(hotSpotX, hotSpotY));
TClass(wxCursorBundle) wxCursorBundle_CreateDefault();
void wxCursorBundle_Delete(TSelf(wxCursorBundle) pObject);
void wxCursorBundle_Clear(TSelf(wxCursorBundle) pObject);
TBool wxCursorBundle_IsOk(TSelf(wxCursorBundle) pObject);
TClassOwned(wxCursor)
    wxCursorBundle_GetCursorFor(TSelf(wxCursorBundle) pObject, TClass(wxWindow) window);
TClassOwned(wxCursor) wxCursorBundle_GetCursorForMainWindow(TSelf(wxCursorBundle) pObject);

TClassDefExtend(wxCustomDataObject, wxDataObjectSimple) TClass(wxCustomDataObject)
    wxCustomDataObject_Create(TClass(wxDataFormat) format);
void wxCustomDataObject_Delete(TSelf(wxCustomDataObject) pObject);
void wxCustomDataObject_TakeData(TSelf(wxCustomDataObject) pObject, size_t size, void* data);
void* wxCustomDataObject_Alloc(TSelf(wxCustomDataObject) pObject, size_t size);
void wxCustomDataObject_Free(TSelf(wxCustomDataObject) pObject);
size_t wxCustomDataObject_GetSize(TSelf(wxCustomDataObject) pObject);
void* wxCustomDataObject_GetData(TSelf(wxCustomDataObject) pObject);
TBool wxCustomDataObject_SetData(TSelf(wxCustomDataObject) pObject, size_t size, void* buffer);

TClassDefExtend(wxDC, wxObject) TBool
    wxDC_Blit(TSelf(wxDC) pObject, TRect(xdest, ydest, width, height), TClass(wxDC) source,
              TPoint(xsrc, ysrc), int rop, TBool useMask, TPoint(xsrcMask, ysrcMask));
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDC_CanUseTransformMatrix(TSelf(wxDC) pObject);
TBool wxDC_SetTransformMatrix(TSelf(wxDC) pObject, TClass(wxAffineMatrix2D) matrix);
void wxDC_CalcBoundingBox(TSelf(wxDC) pObject, TPoint(x, y));
TBool wxDC_CanDrawBitmap(TSelf(wxDC) pObject);
TBool wxDC_CanGetTextExtent(TSelf(wxDC) pObject);
void wxDC_Clear(TSelf(wxDC) pObject);
void wxDC_CrossHair(TSelf(wxDC) pObject, TPoint(x, y));
void wxDC_Delete(TSelf(wxDC) pObject);
void wxDC_DestroyClippingRegion(TSelf(wxDC) pObject);
int wxDC_DeviceToLogicalX(TSelf(wxDC) pObject, int x);
int wxDC_DeviceToLogicalXRel(TSelf(wxDC) pObject, int x);
int wxDC_DeviceToLogicalY(TSelf(wxDC) pObject, int y);
int wxDC_DeviceToLogicalYRel(TSelf(wxDC) pObject, int y);
void wxDC_DrawArc(TSelf(wxDC) pObject, TPoint(x1, y1), TPoint(x2, y2), TPoint(xc, yc));
void wxDC_DrawBitmap(TSelf(wxDC) pObject, TClass(wxBitmap) bmp, TPoint(x, y), TBool useMask);
void wxDC_DrawCheckMark(TSelf(wxDC) pObject, TRect(x, y, width, height));
void wxDC_DrawCircle(TSelf(wxDC) pObject, TPoint(x, y), int radius);
void wxDC_DrawEllipse(TSelf(wxDC) pObject, TRect(x, y, width, height));
void wxDC_DrawEllipticArc(TSelf(wxDC) pObject, TRect(x, y, width, height), double startAngle,
                          double endAngle);
void wxDC_DrawIcon(TSelf(wxDC) pObject, TClass(wxIcon) icon, TPoint(x, y));
void wxDC_DrawLabel(TSelf(wxDC) pObject, TClass(wxString) str, TRect(x, y, width, height),
                    int align, int indexAccel);
TClassOwned(wxRect)
    wxDC_DrawLabelBitmap(TSelf(wxDC) pObject, TClass(wxString) str, TClass(wxBitmap) bmp,
                         TRect(x, y, width, height), int align, int indexAccel);
void wxDC_DrawLine(TSelf(wxDC) pObject, TPoint(x1, y1), TPoint(x2, y2));
void wxDC_DrawLines(TSelf(wxDC) pObject, int count, void* x, void* y, TPoint(xoffset, yoffset));
void wxDC_DrawPoint(TSelf(wxDC) pObject, TPoint(x, y));
void wxDC_DrawPolygon(TSelf(wxDC) pObject, int count, void* x, void* y, TPoint(xoffset, yoffset),
                      int fillStyle);
void wxDC_DrawPolyPolygon(TSelf(wxDC) pObject, int numPolygons, void* count, void* x, void* y,
                          TPoint(xoffset, yoffset), int fillStyle);
void wxDC_DrawRectangle(TSelf(wxDC) pObject, TRect(x, y, width, height));
void wxDC_DrawRotatedText(TSelf(wxDC) pObject, TClass(wxString) text, TPoint(x, y), double angle);
void wxDC_DrawRoundedRectangle(TSelf(wxDC) pObject, TRect(x, y, width, height), double radius);
void wxDC_DrawText(TSelf(wxDC) pObject, TClass(wxString) text, TPoint(x, y));
void wxDC_EndDoc(TSelf(wxDC) pObject);
void wxDC_EndPage(TSelf(wxDC) pObject);
void wxDC_FloodFill(TSelf(wxDC) pObject, TPoint(x, y), TClass(wxColour) col, int style);
void wxDC_GetBackground(TSelf(wxDC) pObject, TClassRef(wxBrush) ref);
int wxDC_GetBackgroundMode(TSelf(wxDC) pObject);
void wxDC_GetBrush(TSelf(wxDC) pObject, TClassRef(wxBrush) ref);
int wxDC_GetCharHeight(TSelf(wxDC) pObject);
int wxDC_GetCharWidth(TSelf(wxDC) pObject);
void wxDC_GetClippingBox(TSelf(wxDC) pObject, TRectOutVoid(x, y, width, height));
int wxDC_GetDepth(TSelf(wxDC) pObject);
void wxDC_GetDeviceOrigin(TSelf(wxDC) pObject, TPointOutVoid(x, y));
void wxDC_GetFont(TSelf(wxDC) pObject, TClassRef(wxFont) ref);
int wxDC_GetLogicalFunction(TSelf(wxDC) pObject);
void wxDC_GetLogicalOrigin(TSelf(wxDC) pObject, TPointOutVoid(x, y));
void wxDC_GetLogicalScale(TSelf(wxDC) pObject, TSizeOutDouble(x, y));
int wxDC_GetMapMode(TSelf(wxDC) pObject);
TClassOwned(wxSize) wxDC_GetPPI(TSelf(wxDC) pObject);
void wxDC_GetPen(TSelf(wxDC) pObject, TClassRef(wxPen) ref);
TBool wxDC_GetPixel(TSelf(wxDC) pObject, TPoint(x, y), TClass(wxColour) col);
TClassOwned(wxSize) wxDC_GetSize(TSelf(wxDC) pObject);
TClassOwned(wxSize) wxDC_GetSizeMM(TSelf(wxDC) pObject);
void wxDC_GetTextBackground(TSelf(wxDC) pObject, TClassRef(wxColour) ref);
void wxDC_GetTextExtent(TSelf(wxDC) self, TClass(wxString) string, void* width, void* height,
                        void* descent, void* externalLeading, TClass(wxFont) theFont);
void wxDC_GetMultiLineTextExtent(TSelf(wxDC) self, TClass(wxString) string, void* width,
                                 void* height, void* heightLine, TClass(wxFont) theFont);
void wxDC_GetTextForeground(TSelf(wxDC) pObject, TClassRef(wxColour) ref);
void wxDC_GetUserScale(TSelf(wxDC) pObject, TSizeOutDouble(x, y));
int wxDC_LogicalToDeviceX(TSelf(wxDC) pObject, int x);
int wxDC_LogicalToDeviceXRel(TSelf(wxDC) pObject, int x);
int wxDC_LogicalToDeviceY(TSelf(wxDC) pObject, int y);
int wxDC_LogicalToDeviceYRel(TSelf(wxDC) pObject, int y);
int wxDC_MaxX(TSelf(wxDC) pObject);
int wxDC_MaxY(TSelf(wxDC) pObject);
int wxDC_MinX(TSelf(wxDC) pObject);
int wxDC_MinY(TSelf(wxDC) pObject);
TBool wxDC_IsOk(TSelf(wxDC) pObject);
void wxDC_ResetBoundingBox(TSelf(wxDC) pObject);
void wxDC_SetAxisOrientation(TSelf(wxDC) pObject, TBool xLeftRight, TBool yBottomUp);
void wxDC_SetBackground(TSelf(wxDC) pObject, TClass(wxBrush) brush);
void wxDC_SetBackgroundMode(TSelf(wxDC) pObject, int mode);
void wxDC_SetBrush(TSelf(wxDC) pObject, TClass(wxBrush) brush);
void wxDC_SetClippingRegion(TSelf(wxDC) pObject, TRect(x, y, width, height));
void wxDC_SetClippingRegionFromRegion(TSelf(wxDC) pObject, TClass(wxRegion) region);
void wxDC_SetDeviceClippingRegion(TSelf(wxDC) pObject, TClass(wxRegion) region);
void wxDC_SetDeviceOrigin(TSelf(wxDC) pObject, TPoint(x, y));
void wxDC_SetFont(TSelf(wxDC) pObject, TClass(wxFont) font);
void wxDC_SetLogicalFunction(TSelf(wxDC) pObject, int function);
void wxDC_SetLogicalOrigin(TSelf(wxDC) pObject, TPoint(x, y));
void wxDC_SetLogicalScale(TSelf(wxDC) pObject, double x, double y);
void wxDC_SetMapMode(TSelf(wxDC) pObject, int mode);
void wxDC_SetPalette(TSelf(wxDC) pObject, TClass(wxPalette) palette);
void wxDC_SetPen(TSelf(wxDC) pObject, TClass(wxPen) pen);
void wxDC_SetTextBackground(TSelf(wxDC) pObject, TClass(wxColour) colour);
void wxDC_SetTextForeground(TSelf(wxDC) pObject, TClass(wxColour) colour);
void wxDC_SetUserScale(TSelf(wxDC) pObject, double x, double y);
TBool wxDC_StartDoc(TSelf(wxDC) pObject, TClass(wxString) msg);
void wxDC_StartPage(TSelf(wxDC) pObject);

TClassDef(wxDCClipper) TClass(wxDCClipper)
    wxDCClipper_Create(TClass(wxDC) dc, int x, int y, int width, int height);
TClass(wxDCClipper) wxDCClipper_CreateFromRect(TClass(wxDC) dc, TClass(wxRect) rect);
TClass(wxDCClipper) wxDCClipper_CreateFromRegion(TClass(wxDC) dc, TClass(wxRegion) region);
void wxDCClipper_Delete(TSelf(wxDCClipper) pObject);

TClassDefExtend(wxDDEClient, wxClientBase)

    TClassDefExtend(wxDDEConnection, wxConnectionBase)

        TClassDefExtend(wxDDEServer, wxServerBase)

            TClassDef(wxDataFormat) TClass(wxDataFormat)
                wxDataFormat_CreateFromId(TClass(wxString) name);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDDEServer_Create(TSelf(wxDDEServer) pObject, TClass(wxString) server_name);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDDEConnection_StartAdvise(TSelf(wxDDEConnection) pObject, TClass(wxString) item);
TBool wxDDEConnection_StopAdvise(TSelf(wxDDEConnection) pObject, TClass(wxString) item);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxConnectionBase)
    wxDDEClient_MakeConnection(TSelf(wxDDEClient) pObject, TClass(wxString) host,
                               TClass(wxString) server, TClass(wxString) topic);
TClass(wxDataFormat) wxDataFormat_CreateFromType(int typ);
void wxDataFormat_Delete(TSelf(wxDataFormat) pObject);
TClass(wxString) wxDataFormat_GetId(TSelf(wxDataFormat) pObject);
int wxDataFormat_GetType(TSelf(wxDataFormat) pObject);
TBool wxDataFormat_IsEqual(TSelf(wxDataFormat) pObject, void* other);
void wxDataFormat_SetId(TSelf(wxDataFormat) pObject, void* id);
void wxDataFormat_SetType(TSelf(wxDataFormat) pObject, int typ);

TClassDef(wxDataInputStream)

    TClassDef(wxDataObject)

        TClassDefExtend(wxDataObjectComposite,
                        wxDataObject) void wxDataObjectComposite_Add(TSelf(wxDataObjectComposite)
                                                                         pObject,
                                                                     void* data, int preferred);
// owned copy: GetReceivedFormat() returns wxDataFormat by value in wx 3.3. Only
// meaningful after wxDropTarget_GetData() returned true. Compare it with
// wxDataFormat_IsEqual() against the sub-object's wxDataObjectSimple_GetFormat().
TClassOwned(wxDataFormat)
    wxDataObjectComposite_GetReceivedFormat(TSelf(wxDataObjectComposite) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TUInt16 wxDataInputStream_Read16(TSelf(wxDataInputStream) pObject);
double wxDataInputStream_ReadDouble(TSelf(wxDataInputStream) pObject);
TClass(wxString) wxDataInputStream_ReadString(TSelf(wxDataInputStream) pObject);
TClass(wxDataObjectComposite) wxDataObjectComposite_Create();
void wxDataObjectComposite_Delete(TSelf(wxDataObjectComposite) pObject);

TClassDefExtend(wxDataObjectSimple, wxDataObject) TClass(wxDataObjectSimple)
    wxDataObjectSimple_Create(TClass(wxDataFormat) format);
void wxDataObjectSimple_Delete(TSelf(wxDataObjectSimple) pObject);
TClassOwned(wxDataFormat) wxDataObjectSimple_GetFormat(TSelf(wxDataObjectSimple) pObject);
void wxDataObjectSimple_SetFormat(TSelf(wxDataObjectSimple) pObject, TClass(wxDataFormat) format);
size_t wxDataObjectSimple_GetDataSize(TSelf(wxDataObjectSimple) pObject);
TBool wxDataObjectSimple_GetDataHere(TSelf(wxDataObjectSimple) pObject, void* buffer);
TBool wxDataObjectSimple_SetData(TSelf(wxDataObjectSimple) pObject, size_t len, void* buffer);

// wxURLDataObject (wx/msw/ole/dataobj2.h, reached through <wx/dataobj.h>) carries a URL
// as text plus the MSW OLE uniform-data format. Create/CreateDefault return an object
// the caller owns and must delete.
TClassDefExtend(wxURLDataObject, wxDataObjectComposite) TClass(wxURLDataObject)
    wxURLDataObject_Create(TClass(wxString) url);
TClass(wxURLDataObject) wxURLDataObject_CreateDefault();
void wxURLDataObject_Delete(TSelf(wxURLDataObject) pObject);
TClassOwned(wxString) wxURLDataObject_GetURL(TSelf(wxURLDataObject) pObject);
void wxURLDataObject_SetURL(TSelf(wxURLDataObject) pObject, TClass(wxString) url);

TClassDef(wxDataOutputStream)

    TClassDef(wxDateTime) void wxDateTime_AddDate(TSelf(wxDateTime) pObject, void* diff,
                                                  TClassRef(wxDateTime) ref);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxDataOutputStream_Write16(TSelf(wxDataOutputStream) pObject, TUInt16 i);
void wxDataOutputStream_WriteDouble(TSelf(wxDataOutputStream) pObject, double d);
void wxDataOutputStream_WriteString(TSelf(wxDataOutputStream) pObject, TClass(wxString) string);
void wxDateTime_AddDateValues(TSelf(wxDateTime) pObject, int years, int month, int week, int day);
void wxDateTime_AddTime(TSelf(wxDateTime) pObject, void* diff, TClassRef(wxDateTime) ref);
void wxDateTime_AddTimeValues(TSelf(wxDateTime) pObject, int hours, int minVal, int seconds,
                              int milliseconds);
int wxDateTime_ConvertYearToBC(int year);
TClass(wxDateTime) wxDateTime_Create();
TClass(wxString) wxDateTime_Format(TSelf(wxDateTime) pObject, void* format, int timeZone);
TClass(wxString) wxDateTime_FormatDate(TSelf(wxDateTime) pObject);
TClass(wxString) wxDateTime_FormatISODate(TSelf(wxDateTime) pObject);
TClass(wxString) wxDateTime_FormatISOTime(TSelf(wxDateTime) pObject);
TClass(wxString) wxDateTime_FormatTime(TSelf(wxDateTime) pObject);
TClass(wxString) wxDateTime_GetAmString();
void wxDateTime_GetBeginDST(int year, int country, TClass(wxDateTime) dateTime);
int wxDateTime_GetCentury(int year);
int wxDateTime_GetCountry();
int wxDateTime_GetCurrentMonth(int cal);
int wxDateTime_GetCurrentYear(int cal);
int wxDateTime_GetDay(TSelf(wxDateTime) pObject, int timeZone);
int wxDateTime_GetDayOfYear(TSelf(wxDateTime) pObject, int timeZone);
void wxDateTime_GetEndDST(int year, int country, TClass(wxDateTime) dateTime);
int wxDateTime_GetHour(TSelf(wxDateTime) pObject, int timeZone);
void wxDateTime_GetLastMonthDay(TSelf(wxDateTime) pObject, int month, int year,
                                TClassRef(wxDateTime) ref);
void wxDateTime_GetLastWeekDay(TSelf(wxDateTime) pObject, int weekday, int month, int year,
                               TClassRef(wxDateTime) ref);
int wxDateTime_GetMillisecond(TSelf(wxDateTime) pObject, int timeZone);
int wxDateTime_GetMinute(TSelf(wxDateTime) pObject, int timeZone);
int wxDateTime_GetMonth(TSelf(wxDateTime) pObject, int timeZone);
TClass(wxString) wxDateTime_GetMonthName(int month, int flags);
void wxDateTime_GetNextWeekDay(TSelf(wxDateTime) pObject, int weekday, TClassRef(wxDateTime) ref);
int wxDateTime_GetNumberOfDays(int year, int cal);
int wxDateTime_GetNumberOfDaysMonth(int month, int year, int cal);
TClass(wxString) wxDateTime_GetPmString();
void wxDateTime_GetPrevWeekDay(TSelf(wxDateTime) pObject, int weekday, TClassRef(wxDateTime) ref);
int wxDateTime_GetSecond(TSelf(wxDateTime) pObject, int timeZone);
time_t wxDateTime_GetTicks(TSelf(wxDateTime) pObject);
int wxDateTime_GetTimeNow();
void wxDateTime_GetValue(TSelf(wxDateTime) pObject, void* hi_long, void* lo_long);
void wxDateTime_GetWeekDay(TSelf(wxDateTime) pObject, int weekday, int nthWeek, int month, int year,
                           TClassRef(wxDateTime) ref);
void wxDateTime_GetWeekDayInSameWeek(TSelf(wxDateTime) pObject, int weekday, int flags,
                                     TClassRef(wxDateTime) ref);
TClass(wxString) wxDateTime_GetWeekDayName(int weekday, int flags);
int wxDateTime_GetWeekDayTZ(TSelf(wxDateTime) pObject, int timeZone);
int wxDateTime_GetWeekOfMonth(TSelf(wxDateTime) pObject, int flags, int timeZone);
int wxDateTime_GetWeekOfYear(TSelf(wxDateTime) pObject, int flags, int timeZone);
int wxDateTime_GetYear(TSelf(wxDateTime) pObject, int timeZone);
TBool wxDateTime_IsBetween(TSelf(wxDateTime) pObject, TClass(wxDateTime) t1, TClass(wxDateTime) t2);
TBool wxDateTime_IsDST(TSelf(wxDateTime) pObject, int country);
TBool wxDateTime_IsDSTApplicable(int year, int country);
TBool wxDateTime_IsEarlierThan(TSelf(wxDateTime) pObject, void* datetime);
TBool wxDateTime_IsEqualTo(TSelf(wxDateTime) pObject, void* datetime);
TBool wxDateTime_IsEqualUpTo(TSelf(wxDateTime) pObject, TClass(wxDateTime) dateTime,
                             void* timeSpan);
TBool wxDateTime_IsLaterThan(TSelf(wxDateTime) pObject, void* datetime);
TBool wxDateTime_IsLeapYear(int year, int cal);
TBool wxDateTime_IsSameDate(TSelf(wxDateTime) pObject, TClass(wxDateTime) dateTime);
TBool wxDateTime_IsSameTime(TSelf(wxDateTime) pObject, TClass(wxDateTime) dateTime);
TBool wxDateTime_IsStrictlyBetween(TSelf(wxDateTime) pObject, TClass(wxDateTime) t1,
                                   TClass(wxDateTime) t2);
TBool wxDateTime_IsValid(TSelf(wxDateTime) pObject);
TBool wxDateTime_IsWestEuropeanCountry(int country);
TBool wxDateTime_IsWorkDay(TSelf(wxDateTime) pObject, int country);
void wxDateTime_MakeGMT(TSelf(wxDateTime) pObject, int noDST);
void wxDateTime_MakeTimezone(TSelf(wxDateTime) pObject, int timeZone, int noDST);
void wxDateTime_Now(TSelf(wxDateTime) dateTime);
// Reads UTF-8 date text from a buffer the caller owns -- this export only reads it and never
// frees it.  The unparsed remainder comes back as a caller-owned UTF-8 C string that the
// binding releases with wxCFree; a null result means the C++ parser rejected the text, and
// wxDateTime_IsValid reports whether the receiver got a value.
TChar* wxDateTime_ParseDate(TSelf(wxDateTime) pObject, TString date);
void* wxDateTime_ParseDateTime(TSelf(wxDateTime) pObject, void* datetime);
void* wxDateTime_ParseFormat(TSelf(wxDateTime) pObject, void* date, void* format, void* dateDef);
void* wxDateTime_ParseRfc822Date(TSelf(wxDateTime) pObject, void* date);
void* wxDateTime_ParseTime(TSelf(wxDateTime) pObject, TClass(wxString) time);
void wxDateTime_ResetTime(TSelf(wxDateTime) pObject);
void wxDateTime_Set(TSelf(wxDateTime) pObject, int day, int month, int year, int hour, int minute,
                    int second, int millisec);
void wxDateTime_SetCountry(int country);
void wxDateTime_SetDay(TSelf(wxDateTime) pObject, int day);
void wxDateTime_SetHour(TSelf(wxDateTime) pObject, int hour);
void wxDateTime_SetMillisecond(TSelf(wxDateTime) pObject, int millisecond);
void wxDateTime_SetMinute(TSelf(wxDateTime) pObject, int minute);
void wxDateTime_SetMonth(TSelf(wxDateTime) pObject, int month);
void wxDateTime_SetSecond(TSelf(wxDateTime) pObject, int second);
void wxDateTime_SetTime(TSelf(wxDateTime) pObject, int hour, int minute, int second, int millisec);
void wxDateTime_SetToCurrent(TSelf(wxDateTime) pObject);
void wxDateTime_SetToLastMonthDay(TSelf(wxDateTime) pObject, int month, int year);
TBool wxDateTime_SetToLastWeekDay(TSelf(wxDateTime) pObject, int weekday, int month, int year);
void wxDateTime_SetToNextWeekDay(TSelf(wxDateTime) pObject, int weekday);
void wxDateTime_SetToPrevWeekDay(TSelf(wxDateTime) pObject, int weekday);
TBool wxDateTime_SetToWeekDay(TSelf(wxDateTime) pObject, int weekday, int nthWeek, int month,
                              int year);
void wxDateTime_SetToWeekDayInSameWeek(TSelf(wxDateTime) pObject, int weekday, int flags);
void wxDateTime_SetYear(TSelf(wxDateTime) pObject, int year);
void wxDateTime_SubtractDate(TSelf(wxDateTime) pObject, void* diff, TClassRef(wxDateTime) ref);
void wxDateTime_SubtractTime(TSelf(wxDateTime) pObject, void* diff, TClassRef(wxDateTime) ref);
void wxDateTime_ToGMT(TSelf(wxDateTime) pObject, int noDST);
void wxDateTime_ToTimezone(TSelf(wxDateTime) pObject, int timeZone, int noDST);
void wxDateTime_Today(TSelf(wxDateTime) dateTime);
void wxDateTime_UNow(TSelf(wxDateTime) dateTime);
void* wxDateTime_wxDateTime(int hi_long, int lo_long);
// Julian day number (GetJDN) and modified Julian day number (GetMJD); the getters the
// Julian-day constructors and GetJulianDayNumber/GetModifiedJulianDayNumber pair with.
double wxDateTime_GetJDN(TSelf(wxDateTime) pObject);
double wxDateTime_GetMJD(TSelf(wxDateTime) pObject);
// Parse UTF-8 text without a format string and return the unparsed remainder as a dup'ed
// UTF-8 string (see docs/expressiveness.md §4: TString is released with wxCFree).  A null
// result means the C++ parser rejected the text; an empty string means all of it was
// consumed.  wxDateTime_IsValid reports whether the receiver got a value.
TString wxDateTime_ParseDateStr(TSelf(wxDateTime) pObject, TString date);
TString wxDateTime_ParseDateTimeStr(TSelf(wxDateTime) pObject, TString datetime);
TString wxDateTime_ParseRfc822DateStr(TSelf(wxDateTime) pObject, TString date);
TString wxDateTime_ParseTimeStr(TSelf(wxDateTime) pObject, TString time);
// Writes the localized AM and PM markers into the two borrowed, non-null wxString objects
// (wxDateTime::GetAmPmStrings).
void wxDateTime_GetAmPmStrings(TClass(wxString) am_string, TClass(wxString) pm_string);
// The static wxDateTime factory for an ISO week-date: `num_week` is the week number
// (wxDateTime_t) and `weekday` a wxDateTime::WeekDay value.  The caller owns the result.
TClassOwned(wxDateTime) wxDateTime_SetToWeekOfYear(int year, TUInt16 num_week, int weekday);

TClassDefExtend(wxDialog, wxTopLevelWindow) TClass(wxDialog)
    wxDialog_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                    TRect(left, top, width, height), int style);
void wxDialog_EndModal(TSelf(wxDialog) pObject, int retCode);
int wxDialog_GetReturnCode(TSelf(wxDialog) pObject);
TBool wxDialog_IsModal(TSelf(wxDialog) pObject);
void wxDialog_SetReturnCode(TSelf(wxDialog) pObject, int returnCode);
int wxDialog_ShowModal(TSelf(wxDialog) pObject);
void wxDialog_SetAffirmativeId(TSelf(wxDialog) pObject, int id);
int wxDialog_GetAffirmativeId(TSelf(wxDialog) pObject);
void wxDialog_SetEscapeId(TSelf(wxDialog) pObject, int id);
int wxDialog_GetEscapeId(TSelf(wxDialog) pObject);
TClass(wxSizer) wxDialog_CreateButtonSizer(TSelf(wxDialog) pObject, long flags);
TClass(wxSizer) wxDialog_CreateSeparatedButtonSizer(TSelf(wxDialog) pObject, long flags);
TClass(wxStdDialogButtonSizer)
    wxDialog_CreateStdDialogButtonSizer(TSelf(wxDialog) pObject, long flags);

TClassDefExtend(wxDirDialog, wxDialog) TClass(wxDirDialog)
    wxDirDialog_Create(TClass(wxWindow) parent, TClass(wxString) message,
                       TClass(wxString) directory, TPoint(left, top), int style);
TClass(wxString) wxDirDialog_GetMessage(TSelf(wxDirDialog) pObject);
TClass(wxString) wxDirDialog_GetPath(TSelf(wxDirDialog) pObject);
int wxDirDialog_GetStyle(TSelf(wxDirDialog) pObject);
// Fills at most capacity entries; the return value is the total available count.
TArrayLen wxDirDialog_GetPaths(TSelf(wxDirDialog) pObject, TArrayStringOutVoid paths, int capacity);
void wxDirDialog_SetMessage(TSelf(wxDirDialog) pObject, TClass(wxString) msg);
void wxDirDialog_SetPath(TSelf(wxDirDialog) pObject, TClass(wxString) pth);
void wxDirDialog_SetStyle(TSelf(wxDirDialog) pObject, int style);

TClassDefExtend(wxDocChildFrame, wxFrame) TClass(wxDocChildFrame)
    wxDocChildFrame_Create(TClass(wxDocument) doc, TClass(wxView) view, TClass(wxFrame) parent,
                           int id, TClass(wxString) title, TRect(x, y, width, height), int style);
TClass(wxDocument) wxDocChildFrame_GetDocument(TSelf(wxDocChildFrame) self);
TClass(wxView) wxDocChildFrame_GetView(TSelf(wxDocChildFrame) self);
void wxDocChildFrame_SetDocument(TSelf(wxDocChildFrame) self, TClass(wxDocument) doc);
void wxDocChildFrame_SetView(TSelf(wxDocChildFrame) self, TClass(wxView) view);

TClassDefExtend(wxDocMDIChildFrame, wxMDIChildFrame) TClass(wxDocMDIChildFrame)
    wxDocMDIChildFrame_Create(TClass(wxDocument) doc, TClass(wxView) view,
                              TClass(wxMDIParentFrame) parent, int id, TClass(wxString) title,
                              TRect(x, y, width, height), int style);
TClass(wxDocument) wxDocMDIChildFrame_GetDocument(TSelf(wxDocMDIChildFrame) self);
TClass(wxView) wxDocMDIChildFrame_GetView(TSelf(wxDocMDIChildFrame) self);
void wxDocMDIChildFrame_SetDocument(TSelf(wxDocMDIChildFrame) self, TClass(wxDocument) doc);
void wxDocMDIChildFrame_SetView(TSelf(wxDocMDIChildFrame) self, TClass(wxView) view);

TClassDefExtend(wxDocMDIParentFrame, wxMDIParentFrame) TClass(wxDocMDIParentFrame)
    wxDocMDIParentFrame_Create(TClass(wxDocManager) manager, TClass(wxFrame) parent, int id,
                               TClass(wxString) title, TRect(x, y, width, height), int style);
TClass(wxDocManager) wxDocMDIParentFrame_GetDocumentManager(TSelf(wxDocMDIParentFrame) self);

TClassDefExtend(wxAuiMDIParentFrame, wxFrame) TClass(wxAuiMDIParentFrame)
    wxAuiMDIParentFrame_Create(TClass(wxWindow) parent, int id, TClass(wxString) title,
                               TRect(x, y, width, height), int style);
TClass(wxAuiMDIChildFrame) wxAuiMDIParentFrame_GetActiveChild(TSelf(wxAuiMDIParentFrame) self);
void wxAuiMDIParentFrame_SetActiveChild(TSelf(wxAuiMDIParentFrame) self,
                                        TClass(wxAuiMDIChildFrame) child);
void wxAuiMDIParentFrame_ActivateNext(TSelf(wxAuiMDIParentFrame) self);
void wxAuiMDIParentFrame_ActivatePrevious(TSelf(wxAuiMDIParentFrame) self);
void wxAuiMDIParentFrame_Cascade(TSelf(wxAuiMDIParentFrame) self);
void wxAuiMDIParentFrame_Tile(TSelf(wxAuiMDIParentFrame) self, int orient);
TClass(wxMenuBar) wxAuiMDIParentFrame_GetMenuBar(TSelf(wxAuiMDIParentFrame) self);
void wxAuiMDIParentFrame_SetMenuBar(TSelf(wxAuiMDIParentFrame) self, TClass(wxMenuBar) menuBar);
TClass(wxStatusBar) wxAuiMDIParentFrame_GetStatusBar(TSelf(wxAuiMDIParentFrame) self);
TClass(wxStatusBar) wxAuiMDIParentFrame_CreateStatusBar(TSelf(wxAuiMDIParentFrame) self, int number,
                                                        int style, int id);
TClass(wxToolBar) wxAuiMDIParentFrame_GetToolBar(TSelf(wxAuiMDIParentFrame) self);
TClass(wxToolBar)
    wxAuiMDIParentFrame_CreateToolBar(TSelf(wxAuiMDIParentFrame) self, int style, int id);
TClass(wxAuiNotebook) wxAuiMDIParentFrame_GetNotebook(TSelf(wxAuiMDIParentFrame) self);

TClassDefExtend(wxAuiMDIChildFrame, wxFrame) TClass(wxAuiMDIChildFrame)
    wxAuiMDIChildFrame_Create(TClass(wxAuiMDIParentFrame) parent, int id, TClass(wxString) title,
                              TRect(x, y, width, height), int style);
void wxAuiMDIChildFrame_Activate(TSelf(wxAuiMDIChildFrame) self);
TClass(wxMenuBar) wxAuiMDIChildFrame_GetMenuBar(TSelf(wxAuiMDIChildFrame) self);
void wxAuiMDIChildFrame_SetMenuBar(TSelf(wxAuiMDIChildFrame) self, TClass(wxMenuBar) menuBar);
TClass(wxStatusBar) wxAuiMDIChildFrame_GetStatusBar(TSelf(wxAuiMDIChildFrame) self);
TClass(wxStatusBar) wxAuiMDIChildFrame_CreateStatusBar(TSelf(wxAuiMDIChildFrame) self, int number,
                                                       int style, int id);
TClass(wxToolBar) wxAuiMDIChildFrame_GetToolBar(TSelf(wxAuiMDIChildFrame) self);
TClass(wxToolBar)
    wxAuiMDIChildFrame_CreateToolBar(TSelf(wxAuiMDIChildFrame) self, long style, int id);
void wxAuiMDIChildFrame_SetTitle(TSelf(wxAuiMDIChildFrame) self, TClass(wxString) title);
TClass(wxString) wxAuiMDIChildFrame_GetTitle(TSelf(wxAuiMDIChildFrame) self);
void wxAuiMDIChildFrame_SetIcons(TSelf(wxAuiMDIChildFrame) self, TClass(wxIconBundle) icons);
TClassOwned(wxIconBundle) wxAuiMDIChildFrame_GetIcons(TSelf(wxAuiMDIChildFrame) self);
void wxAuiMDIChildFrame_SetIcon(TSelf(wxAuiMDIChildFrame) self, TClass(wxIcon) icon);
TClassOwned(wxIcon) wxAuiMDIChildFrame_GetIcon(TSelf(wxAuiMDIChildFrame) self);
TClass(wxWindow) wxAuiMDIChildFrame_GetMDIParent(TSelf(wxAuiMDIChildFrame) self);

TClassDefExtend(wxDocManager, wxEvtHandler) TClass(wxDocManager)
    wxDocManager_Create(int flags, TBool initialize);
TClass(wxDocManager) wxDocManager_CreateDefault();
void wxDocManager_Delete(TSelf(wxDocManager) pObject);

TClassDefExtend(wxDocParentFrame, wxFrame) TClass(wxDocParentFrame)
    wxDocParentFrame_Create(TClass(wxDocManager) manager, TClass(wxFrame) parent, int id,
                            TClass(wxString) title, TRect(x, y, width, height), int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxDocManager_AddDocument(TSelf(wxDocManager) pObject, TClass(wxDocument) doc);
void wxDocManager_AssociateTemplate(TSelf(wxDocManager) pObject, TClass(wxDocTemplate) docTemplate);
TBool wxDocManager_Clear(TSelf(wxDocManager) pObject, TBool force);
TBool wxDocManager_CloseDocuments(TSelf(wxDocManager) pObject, TBool force);
TClass(wxDocument)
    wxDocManager_CreateDocument(TSelf(wxDocManager) pObject, TClass(wxString) path, long flags);
TClass(wxDocument) wxDocManager_CreateNewDocument(TSelf(wxDocManager) pObject);
void wxDocManager_DisassociateTemplate(TSelf(wxDocManager) pObject,
                                       TClass(wxDocTemplate) docTemplate);
void wxDocManager_FileHistoryLoad(TSelf(wxDocManager) pObject, TClass(wxConfigBase) config);
void wxDocManager_FileHistorySave(TSelf(wxDocManager) pObject, TClass(wxConfigBase) config);
void wxDocManager_FileHistoryUseMenu(TSelf(wxDocManager) pObject, TClass(wxMenu) menu);
TClass(wxDocument) wxDocManager_GetCurrentDocument(TSelf(wxDocManager) pObject);
TClass(wxView) wxDocManager_GetCurrentView(TSelf(wxDocManager) pObject);
int wxDocManager_GetDocumentCount(TSelf(wxDocManager) pObject);
TClass(wxDocument) wxDocManager_GetDocumentAt(TSelf(wxDocManager) pObject, int pos);
TClass(wxDocManager) wxDocManager_GetDocumentManager();
int wxDocManager_GetMaxDocsOpen(TSelf(wxDocManager) pObject);
TClass(wxDocTemplate) wxDocManager_GetTemplateAt(TSelf(wxDocManager) pObject, int pos);
int wxDocManager_GetTemplateCount(TSelf(wxDocManager) pObject);
void wxDocManager_RemoveDocument(TSelf(wxDocManager) pObject, TClass(wxDocument) doc);
void wxDocManager_SetMaxDocsOpen(TSelf(wxDocManager) pObject, int n);
TClass(wxDocManager) wxDocParentFrame_GetDocumentManager(TSelf(wxDocParentFrame) self);

TClassDefExtend(wxDocTemplate, wxObject)
    // ---- wxDocTemplate: the base type is only inspectable here.  A template that can
    // ---- actually create documents and views is kwxDocTemplate (include/kwx_hook_exports.h),
    // ---- because creation needs a wxClassInfo that no language binding can supply.
    TClassOwned(wxString) wxDocTemplate_GetDescription(TSelf(wxDocTemplate) pObject);
TClassOwned(wxString) wxDocTemplate_GetFileFilter(TSelf(wxDocTemplate) pObject);
void wxDocTemplate_SetFileFilter(TSelf(wxDocTemplate) pObject, TClass(wxString) filter);
TClassOwned(wxString) wxDocTemplate_GetDefaultExtension(TSelf(wxDocTemplate) pObject);
TClassOwned(wxString) wxDocTemplate_GetDirectory(TSelf(wxDocTemplate) pObject);
void wxDocTemplate_SetDirectory(TSelf(wxDocTemplate) pObject, TClass(wxString) dir);
TClassOwned(wxString) wxDocTemplate_GetViewName(TSelf(wxDocTemplate) pObject);
TClassOwned(wxString) wxDocTemplate_GetDocumentName(TSelf(wxDocTemplate) pObject);
long wxDocTemplate_GetFlags(TSelf(wxDocTemplate) pObject);
TClass(wxDocManager) wxDocTemplate_GetDocumentManager(TSelf(wxDocTemplate) pObject);
TBool wxDocTemplate_FileMatchesTemplate(TSelf(wxDocTemplate) pObject, TClass(wxString) path);

TClassDefExtend(wxDocument, wxEvtHandler)

    TClassDefExtend(wxDragImage, wxObject)

        TClassDefExtend(wxDrawControl, wxControl) TClass(wxDrawControl)
            wxDrawControl_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                                 int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxDocument_DeleteContents(TSelf(wxDocument) pObject);
TClass(wxCommandProcessor) wxDocument_GetCommandProcessor(TSelf(wxDocument) pObject);
TClassOwned(wxString) wxDocument_GetFilename(TSelf(wxDocument) pObject);
TClass(wxView) wxDocument_GetFirstView(TSelf(wxDocument) pObject);
TBool wxDocument_IsModified(TSelf(wxDocument) pObject);
void wxDocument_SetFilename(TSelf(wxDocument) pObject, TClass(wxString) filename,
                            TBool notifyViews);
void wxDocument_UpdateAllViews(TSelf(wxDocument) pObject, void* sender, void* hint);
// Close() is the framework's own teardown: it asks the view(s) to close, deletes them
// child-first, then removes the document from the manager.  A port that closes a
// document any other way has to re-create that order itself.  Save/SaveAs/Revert and
// CanClose are the same family: Close() reaches them through OnSaveModified().
TBool wxDocument_Close(TSelf(wxDocument) pObject);
TBool wxDocument_Save(TSelf(wxDocument) pObject);
TBool wxDocument_SaveAs(TSelf(wxDocument) pObject);
TBool wxDocument_Revert(TSelf(wxDocument) pObject);
TBool wxDocument_AlreadySaved(TSelf(wxDocument) pObject);
TBool wxDocument_CanClose(TSelf(wxDocument) pObject);
// ---- Phase 6: override hooks for the pair's own base ----
// The homonymous spellings the portability matrix resolves an ovh row to.  The
// receiver is the kwxDocument helper object (include/kwx_helper_hooks.h).  The
// LoadObject / SaveObject pairs are not here: their signature takes an
// STL stream reference and is in the not-representable register.
EXPORT void wxDocument_SetOnDoOpenDocument(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnDoSaveDocument(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnGetClassInfo(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnIsModified(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnModify(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnOnCreate(TSelf(wxDocument) pObject, void* pFunction);
EXPORT void wxDocument_SetOnOnOpenDocument(TSelf(wxDocument) pObject, void* pFunction);
// ---- The same hooks in the library-wide uniform thunk shape ----
// void (*)(void* data, void* arg1, void* arg2) is the only shape a late-bound backend
// can install; the answer is published with the matching Set...Result export
// (include/kwx_hook_exports.h).
EXPORT void wxDocument_SetOnDoOpenDocumentWithData(TSelf(wxDocument) pObject, void* pFunction,
                                                   void* data);
EXPORT void wxDocument_SetDoOpenDocumentResult(TSelf(wxDocument) pObject, TBool result);
EXPORT void wxDocument_SetOnDoSaveDocumentWithData(TSelf(wxDocument) pObject, void* pFunction,
                                                   void* data);
EXPORT void wxDocument_SetDoSaveDocumentResult(TSelf(wxDocument) pObject, TBool result);
EXPORT void wxDocument_SetOnIsModifiedWithData(TSelf(wxDocument) pObject, void* pFunction,
                                               void* data);
EXPORT void wxDocument_SetIsModifiedResult(TSelf(wxDocument) pObject, TBool result);
EXPORT void wxDocument_SetOnModifyWithData(TSelf(wxDocument) pObject, void* pFunction, void* data);
EXPORT void wxDocument_SetOnOnCreateWithData(TSelf(wxDocument) pObject, void* pFunction,
                                             void* data);
EXPORT void wxDocument_SetOnCreateResult(TSelf(wxDocument) pObject, TBool result);
EXPORT void wxDocument_SetOnOnOpenDocumentWithData(TSelf(wxDocument) pObject, void* pFunction,
                                                   void* data);
EXPORT void wxDocument_SetOnOpenDocumentResult(TSelf(wxDocument) pObject, TBool result);
// LoadObject/SaveObject installers (Phase 6 R5b).  Installer name for the kwxDocument
// hook; the receiver is the same helper object.  The stream is arg1.
EXPORT void wxDocument_SetOnLoadObjectWithData(TSelf(wxDocument) pObject, void* pFunction,
                                               void* data);
EXPORT void wxDocument_SetOnSaveObjectWithData(TSelf(wxDocument) pObject, void* pFunction,
                                               void* data);
// Chaining exports: a hook replaced the base implementation, so a hook that must keep it
// calls these.  They are qualified calls; a plain virtual call would recurse.
EXPORT TBool wxDocument_OnCreateBase(TSelf(wxDocument) pObject, TClass(wxString) path, long flags);
EXPORT TBool wxDocument_OnOpenDocumentBase(TSelf(wxDocument) pObject, TClass(wxString) filename);
EXPORT TBool wxDocument_IsModifiedBase(TSelf(wxDocument) pObject);
EXPORT void wxDocument_ModifyBase(TSelf(wxDocument) pObject, TBool modified);
// A document built outside a template lives in its parent's child list, not the manager's.
EXPORT void* wxDocument_CreateWithParent(void* pObject, TClass(wxDocument) parent);
// ---- Phase 6 R5b: callable base implementations (plan section 6.2) ----
// The sample overrides these virtuals and calls the wxDocument implementation
// explicitly.  Each body uses a qualified call, so a kwxDocument override (and an
// installed hook) is bypassed instead of being re-entered.
EXPORT TBool wxDocument_OnCreate(TSelf(wxDocument) pObject, TClass(wxString) path, long flags);
EXPORT TBool wxDocument_OnOpenDocument(TSelf(wxDocument) pObject, TClass(wxString) filename);
EXPORT void wxDocument_Modify(TSelf(wxDocument) pObject, TBool modified);
// LoadObject/SaveObject take std::istream&/std::ostream& (wxUSE_STD_IOSTREAM is 1 in
// this build).  The stream address crosses as void*, because a stream reference has no
// C shape; the return is the same stream address.  A C++ host can pass a real stream.
EXPORT void* wxDocument_LoadObject(TSelf(wxDocument) pObject, void* stream);
EXPORT void* wxDocument_SaveObject(TSelf(wxDocument) pObject, void* stream);

TClassDefExtend(wxDrawWindow, wxWindow) TClass(wxDrawWindow)
    wxDrawWindow_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                        int style);

// wxDPIChangedEvent carries the DPI pairing that produced the event, so a difference of
// the two sizes is the scale change the window must apply.
TClassDefExtend(wxDPIChangedEvent, wxEvent) TClassOwned(wxSize)
    wxDPIChangedEvent_GetOldDPI(TSelf(wxDPIChangedEvent) pObject);
TClassOwned(wxSize) wxDPIChangedEvent_GetNewDPI(TSelf(wxDPIChangedEvent) pObject);

// wxDisplayChangedEvent has no methods of its own; the wrapper exists so a port can
// downcast the untyped event pointer and call the inherited wxEvent methods.
TClassDefExtend(wxDisplayChangedEvent, wxEvent)

    TClassDefExtend(wxDropFilesEvent, wxEvent) TClassOwned(wxPoint)
        wxDropFilesEvent_GetPosition(TSelf(wxDropFilesEvent) pObject);
int wxDropFilesEvent_GetNumberOfFiles(TSelf(wxDropFilesEvent) pObject);
TClass(wxString) wxDropFilesEvent_GetFile(TSelf(wxDropFilesEvent) pObject, int index);

TClassDef(wxDropSource) TClass(wxDropSource)
    DropSource_Create(TClass(wxDataObject) data, TClass(wxWindow) win, void* copy, void* move,
                      void* none);
// wxDropSource(data, win) with wxWidgets' default drag cursors
TClass(wxDropSource) DropSource_CreateDefault(TClass(wxDataObject) data, TClass(wxWindow) win);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxDropSource_DoDragDrop(TSelf(wxDropSource) pObject, int flags);
void DropSource_Delete(TSelf(wxDropSource) pObject);
// wx 3.3 has a single DoDragDrop(int flags) overload; wxDrag_CopyOnly=0 / wxDrag_AllowMove=1
// / wxDrag_DefaultMove=3. The pre-3.x bool-shaped DropSource_DoDragDrop duplicate is retired:
// it narrowed int flags to bool in C and shadowed this member in four backends.

TClassDef(wxDropTarget) TBool wxDropTarget_GetData(TSelf(wxDropTarget) pObject);
// borrowed: the target owns the data object it was given
TClass(wxDataObject) wxDropTarget_GetDataObject(TSelf(wxDropTarget) pObject);
void wxDropTarget_SetDataObject(TSelf(wxDropTarget) pObject, TClass(wxDataObject) dataObject);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// wxDropTarget::OnDrop has a real platform implementation; the qualified call keeps a
// kwxDropTarget override out of the path.
EXPORT TBool wxDropTarget_OnDrop(TSelf(wxDropTarget) pObject, int x_coord, int y_coord);

TClassDef(wxDynamicLibrary)

    TClassDefExtend(wxEncodingConverter,
                    wxObject) void wxEncodingConverter_Convert(TSelf(wxEncodingConverter) pObject,
                                                               void* input, void* output);
TClass(wxString)
    wxEncodingConverter_ConvertString(TSelf(wxEncodingConverter) pObject, TClass(wxString) input);
TClass(wxEncodingConverter) wxEncodingConverter_Create();
void wxEncodingConverter_Delete(TSelf(wxEncodingConverter) pObject);
int wxEncodingConverter_GetAllEquivalents(TSelf(wxEncodingConverter) pObject, int enc,
                                          TClass(wxList) list);
int wxEncodingConverter_GetPlatformEquivalents(TSelf(wxEncodingConverter) pObject, int enc,
                                               int platform, TClass(wxList) list);
int wxEncodingConverter_Init(TSelf(wxEncodingConverter) pObject, int input_enc, int output_enc,
                             int method);

TClassDefExtend(wxEraseEvent, wxEvent) TClass(wxDC) wxEraseEvent_GetDC(TSelf(wxEraseEvent) pObject);

TClassDefExtend(wxEvent, wxObject) TBool wxEvent_AltDown(TSelf(wxEvent) pObject);
TBool wxEvent_ControlDown(TSelf(wxEvent) pObject);
TClass(wxObject) wxEvent_GetEventObject(TSelf(wxEvent) pObject);
int wxEvent_GetEventType(TSelf(wxEvent) pObject);
int wxEvent_GetId(TSelf(wxEvent) pObject);
TBool wxEvent_GetSkipped(TSelf(wxEvent) pObject);
int wxEvent_GetTimestamp(TSelf(wxEvent) pObject);
TBool wxEvent_IsCommandEvent(TSelf(wxEvent) pObject);
TBool wxEvent_IsOfClass(TSelf(wxEvent) pObject, TString className);
TBool wxEvent_MetaDown(TSelf(wxEvent) pObject);
int wxEvent_NewEventType();
void wxEvent_SetEventObject(TSelf(wxEvent) pObject, TClass(wxObject) obj);
void wxEvent_SetEventType(TSelf(wxEvent) pObject, int typ);
void wxEvent_SetId(TSelf(wxEvent) pObject, int Id);
void wxEvent_SetTimestamp(TSelf(wxEvent) pObject, int timestamp);
TBool wxEvent_ShiftDown(TSelf(wxEvent) pObject);
void wxEvent_Skip(TSelf(wxEvent) pObject, TBool skip);
// wxPropagationDisabler is C++ RAII: StopPropagation() returns the previous level and
// ResumePropagation(old) restores it. Together they are the exact equivalent, needed
// when a forwarded event must not propagate back (see kwxFrame_SetOnTryBefore).
int wxEvent_StopPropagation(TSelf(wxEvent) pObject);
void wxEvent_ResumePropagation(TSelf(wxEvent) pObject, int propagationLevel);
// ---- Phase 6: override hook for the pair's own base ----
// wxEvent::Clone() is pure virtual (wx/event.h:1016), so the hook class
// kwxEvent supplies it.  The receiver is the kwxEvent helper object.
EXPORT void wxEvent_SetOnClone(TSelf(wxEvent) pObject, void* pFunction);

TClassDefExtend(wxEvtHandler, wxObject) void wxEvtHandler_AddPendingEvent(TSelf(wxEvtHandler)
                                                                              pObject,
                                                                          TClass(wxEvent) event);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxEvtHandler_CallAfter(TSelf(wxEvtHandler) pObject, TClass(wxClosure) closure);
TClass(wxClientData) wxEvtHandler_GetClientData(TSelf(wxEvtHandler) pObject);
int wxEvtHandler_Bind(TSelf(wxEvtHandler) pObject, int first, int last, int type,
                      TClass(wxClosure) closure);
// Same as wxEvtHandler_Bind()/wxEvtHandler_Connect(), but the closure takes the
// owned path: it delivers the null-event notification and then frees itself when
// its last binding is dropped, so a per-connection closure no longer leaks.
int wxEvtHandler_BindOwned(TSelf(wxEvtHandler) pObject, int first, int last, int type,
                           TClass(wxClosure) closure);
int wxEvtHandler_ConnectOwned(TSelf(wxEvtHandler) pObject, int first, int last, int type,
                              TClass(wxClosure) closure);
int wxEvtHandler_Connect(TSelf(wxEvtHandler) pObject, int first, int last, int type, void* data);
TClass(wxEvtHandler) wxEvtHandler_Create();
void wxEvtHandler_Delete(TSelf(wxEvtHandler) pObject);
int wxEvtHandler_Disconnect(TSelf(wxEvtHandler) pObject, int first, int last, int type, int id);
int wxEvtHandler_Unbind(TSelf(wxEvtHandler) pObject, int first, int last, int type);
// Removes the single handler wxEvtHandler_Bind() installed for this closure and
// id/type range.  wxEvtHandler_Unbind() above takes no closure, so it removes
// every bound handler that matches the range; this form leaves the others in
// place.  Returns non-zero when one handler was removed.
TBool wxEvtHandler_UnbindClosure(TSelf(wxEvtHandler) pObject, int first, int last, int type,
                                 TClass(wxClosure) closure);
TBool wxEvtHandler_GetEvtHandlerEnabled(TSelf(wxEvtHandler) pObject);
TClass(wxEvtHandler) wxEvtHandler_GetNextHandler(TSelf(wxEvtHandler) pObject);
TClass(wxEvtHandler) wxEvtHandler_GetPreviousHandler(TSelf(wxEvtHandler) pObject);
TBool wxEvtHandler_ProcessEvent(TSelf(wxEvtHandler) pObject, TClass(wxEvent) event);
void wxEvtHandler_ProcessPendingEvents(TSelf(wxEvtHandler) pObject);
void wxEvtHandler_SetEvtHandlerEnabled(TSelf(wxEvtHandler) pObject, TBool enabled);
void wxEvtHandler_SetNextHandler(TSelf(wxEvtHandler) pObject, TClass(wxEvtHandler) handler);
void wxEvtHandler_SetPreviousHandler(TSelf(wxEvtHandler) pObject, TClass(wxEvtHandler) handler);

TClassDef(wxFFile)

    TClassDefExtend(wxFFileInputStream, wxInputStream)

        TClassDefExtend(wxFFileOutputStream, wxOutputStream)

            TClassDefExtend(wxFSFile, wxObject)

                TClassDefExtend(wxFTP, wxProtocol)

                    TClassDefExtend(
                        wxFileDataObject,
                        wxDataObjectSimple) void FileDataObject_AddFile(TSelf(wxFileDataObject)
                                                                            pObject,
                                                                        TClass(wxString) files);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxFileDataObject_AddFile(TSelf(wxFileDataObject) pObject, TClass(wxString) filename);
TClass(wxFileDataObject) FileDataObject_Create(TArrayString(count, list));
void FileDataObject_Delete(TSelf(wxFileDataObject) pObject);
// Fills at most capacity entries; the return value is the total available count.
TArrayLen FileDataObject_GetFilenames(TSelf(wxFileDataObject) pObject, TArrayStringOutVoid list,
                                      int capacity);
// Fills an existing wxArrayString with the dropped file paths.
void wxFileDataObject_GetFilenamesArray(TSelf(wxFileDataObject) pObject,
                                        TClass(wxArrayString) filenames);
// wxVirtualFileDataObject (wx/msw/ole/dataobj2.h; wxUSE_OLE && wxUSE_STREAMS &&
// wxUSE_DATETIME) is the CFSTR_FILEDESCRIPTORW counterpart of wxFileDataObject: a
// drop source can hand over files that never exist on disk. Create() returns an
// object the caller owns and must delete. The items only exist after a successful
// drop (wxDropTarget_GetData() returned true), so the item and save functions must
// be called from inside the drop handler, exactly as the C++ sample does.
TClassDefExtend(wxVirtualFileDataObject, wxDataObjectSimple) TClass(wxVirtualFileDataObject)
    wxVirtualFileDataObject_Create();
void wxVirtualFileDataObject_Delete(TSelf(wxVirtualFileDataObject) pObject);
TArrayLen wxVirtualFileDataObject_GetCount(TSelf(wxVirtualFileDataObject) pObject);
// owned copy: GetName() returns wxString by value
TClassOwned(wxString)
    wxVirtualFileDataObject_GetName(TSelf(wxVirtualFileDataObject) pObject, TArrayLen index);
TBool wxVirtualFileDataObject_IsDir(TSelf(wxVirtualFileDataObject) pObject, TArrayLen index);
// wxFileOffset (int64); -1 (wxInvalidOffset) means "size unknown"
TInt64 wxVirtualFileDataObject_GetSize(TSelf(wxVirtualFileDataObject) pObject, TArrayLen index);
// owned copy; an invalid wxDateTime means "modification time unknown"
TClassOwned(wxDateTime)
    wxVirtualFileDataObject_GetModificationTime(TSelf(wxVirtualFileDataObject) pObject,
                                                TArrayLen index);
// owned stream, null when the item cannot be read (always the case for a directory)
TClassOwned(wxInputStream)
    wxVirtualFileDataObject_OpenStream(TSelf(wxVirtualFileDataObject) pObject, TArrayLen index);
TBool wxVirtualFileDataObject_SaveTo(TSelf(wxVirtualFileDataObject) pObject, TArrayLen index,
                                     TClass(wxString) path);
// fills the caller's array; returns false when no path came back (the C++ "empty
// vector on error" convention)
TBool wxVirtualFileDataObject_SaveAll(TSelf(wxVirtualFileDataObject) pObject, TClass(wxString) dir,
                                      TClass(wxArrayString) paths);
TBool wxVirtualFileDataObject_SaveAllToTempDir(TSelf(wxVirtualFileDataObject) pObject,
                                               TClass(wxArrayString) paths);
TBool wxVirtualFileDataObject_DeleteAllTempFiles(TSelf(wxVirtualFileDataObject) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxFFile_IsOpened(TSelf(wxFFile) pObject);
TBool wxFFile_ReadAll(TSelf(wxFFile) pObject, void* str, TClass(wxMBConv) conv);

TClassDefExtend(wxFileDialog, wxDialog) TClass(wxFileDialog)
    wxFileDialog_Create(TClass(wxWindow) parent, TClass(wxString) message,
                        TClass(wxString) directory, TClass(wxString) files,
                        TClass(wxString) weekday, TPoint(left, top), int style, TSize(sz_w, sz_h));
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxFileDialog_AddShortcut(TSelf(wxFileDialog) pObject, TClass(wxString) directory, int flags);
int wxFileDialog_GetCurrentlySelectedFilterIndex(TSelf(wxFileDialog) pObject);
TBool wxFileDialog_SetCustomizeHook(TSelf(wxFileDialog) pObject,
                                    TClass(wxFileDialogCustomizeHook) customizeHook);
TClass(wxString) wxFileDialog_GetDirectory(TSelf(wxFileDialog) pObject);
TClass(wxString) wxFileDialog_GetFilename(TSelf(wxFileDialog) pObject);
// Fills at most capacity entries; the return value is the total available count.
TArrayLen wxFileDialog_GetFilenames(TSelf(wxFileDialog) pObject, TArrayStringOutVoid paths,
                                    int capacity);
int wxFileDialog_GetFilterIndex(TSelf(wxFileDialog) pObject);
TClass(wxString) wxFileDialog_GetMessage(TSelf(wxFileDialog) pObject);
TClass(wxString) wxFileDialog_GetPath(TSelf(wxFileDialog) pObject);
// Fills at most capacity entries; the return value is the total available count.
TArrayLen wxFileDialog_GetPaths(TSelf(wxFileDialog) pObject, TArrayStringOutVoid paths,
                                int capacity);
int wxFileDialog_GetStyle(TSelf(wxFileDialog) pObject);
TClass(wxString) wxFileDialog_GetWildcard(TSelf(wxFileDialog) pObject);
void wxFileDialog_SetDirectory(TSelf(wxFileDialog) pObject, TClass(wxString) dir);
void wxFileDialog_SetFilename(TSelf(wxFileDialog) pObject, TClass(wxString) name);
void wxFileDialog_SetFilterIndex(TSelf(wxFileDialog) pObject, int filterIndex);
void wxFileDialog_SetMessage(TSelf(wxFileDialog) pObject, TClass(wxString) message);
void wxFileDialog_SetPath(TSelf(wxFileDialog) pObject, TClass(wxString) path);
void wxFileDialog_SetStyle(TSelf(wxFileDialog) pObject, int style);
void wxFileDialog_SetWildcard(TSelf(wxFileDialog) pObject, TClass(wxString) wildCard);
TClass(wxString) wxFileDialog_GetCurrentlySelectedFilename(TSelf(wxFileDialog) pObject);
TClass(wxWindow) wxFileDialog_GetExtraControl(TSelf(wxFileDialog) pObject);

TClassDefExtend(wxFileCtrl, wxControl) TClass(wxFileCtrl)
    wxFileCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) defaultDirectory,
                      TClass(wxString) defaultFilename, TClass(wxString) wildCard,
                      TRect(x, y, width, height), int style);
TClass(wxString) wxFileCtrl_GetDirectory(TSelf(wxFileCtrl) self);
TClass(wxString) wxFileCtrl_GetFilename(TSelf(wxFileCtrl) self);
void wxFileCtrl_GetFilenames(TSelf(wxFileCtrl) self, TClass(wxArrayString) filenames);
int wxFileCtrl_GetFilterIndex(TSelf(wxFileCtrl) self);
TClass(wxString) wxFileCtrl_GetPath(TSelf(wxFileCtrl) self);
void wxFileCtrl_GetPaths(TSelf(wxFileCtrl) self, TClass(wxArrayString) paths);
TClass(wxString) wxFileCtrl_GetWildcard(TSelf(wxFileCtrl) self);
TBool wxFileCtrl_SetDirectory(TSelf(wxFileCtrl) self, TClass(wxString) directory);
TBool wxFileCtrl_SetFilename(TSelf(wxFileCtrl) self, TClass(wxString) filename);
TBool wxFileCtrl_SetPath(TSelf(wxFileCtrl) self, TClass(wxString) path);
void wxFileCtrl_SetFilterIndex(TSelf(wxFileCtrl) self, int filterIndex);
void wxFileCtrl_SetWildcard(TSelf(wxFileCtrl) self, TClass(wxString) wildCard);
void wxFileCtrl_ShowHidden(TSelf(wxFileCtrl) self, TBool show);

TClassDefExtend(wxFileDropTarget, wxDropTarget)

    TClassDefExtend(wxFileHistory,
                    wxObject) void wxFileHistory_AddFileToHistory(TSelf(wxFileHistory) pObject,
                                                                  TClass(wxString) file);
void wxFileHistory_AddFilesToMenu(TSelf(wxFileHistory) pObject, TClass(wxMenu) menu);
TClass(wxFileHistory) wxFileHistory_Create(int maxFiles);
TClass(wxFileHistory) wxFileHistory_CreateEx(int maxFiles, int idBase);
void wxFileHistory_Delete(TSelf(wxFileHistory) pObject);
int wxFileHistory_GetBaseId(TSelf(wxFileHistory) pObject);
int wxFileHistory_GetCount(TSelf(wxFileHistory) pObject);
TClass(wxString) wxFileHistory_GetHistoryFile(TSelf(wxFileHistory) pObject, int index);
int wxFileHistory_GetMaxFiles(TSelf(wxFileHistory) pObject);
int wxFileHistory_GetMenuPathStyle(TSelf(wxFileHistory) pObject);
TArrayLen wxFileHistory_GetMenus(TSelf(wxFileHistory) pObject, TArrayObjectOutVoid(wxMenu) ref);
void wxFileHistory_Load(TSelf(wxFileHistory) pObject, TClass(wxConfigBase) config);
void wxFileHistory_RemoveFileFromHistory(TSelf(wxFileHistory) pObject, int index);
void wxFileHistory_RemoveMenu(TSelf(wxFileHistory) pObject, TClass(wxMenu) menu);
void wxFileHistory_Save(TSelf(wxFileHistory) pObject, TClass(wxConfigBase) config);
void wxFileHistory_SetBaseId(TSelf(wxFileHistory) pObject, int baseId);
void wxFileHistory_SetMenuPathStyle(TSelf(wxFileHistory) pObject, int style);
void wxFileHistory_UseMenu(TSelf(wxFileHistory) pObject, TClass(wxMenu) menu);

TClassDefExtend(wxFileInputStream, wxInputStream)

    TClassDefExtend(wxFileOutputStream, wxOutputStream)

        TClassDefExtend(wxFileSystem, wxObject)

            TClassDefExtend(wxFileSystemHandler, wxObject)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxFileSystemHandler helper object (include/kwx_helper_hooks.h).
    EXPORT
    void wxFileSystemHandler_SetOnCanOpen(TSelf(wxFileSystemHandler) pObject, void* pFunction);
EXPORT void wxFileSystemHandler_SetOnOpenFile(TSelf(wxFileSystemHandler) pObject, void* pFunction);

TClassDef(wxFileType) void wxFileType_Delete(TSelf(wxFileType) pObject);
// wxFileType::MessageParameters crosses in component form (filename, MIME type) here too.
TClassOwned(wxString)
    wxFileType_ExpandCommand(TSelf(wxFileType) pObject, void* command, TClass(wxString) filename,
                             TClass(wxString) mime_type);
TClass(wxString) wxFileType_GetDescription(TSelf(wxFileType) pObject);
int wxFileType_GetExtensions(TSelf(wxFileType) pObject, TClass(wxList) list);
int wxFileType_GetIcon(TSelf(wxFileType) pObject, TClass(wxIcon) icon);
TClass(wxString) wxFileType_GetMimeType(TSelf(wxFileType) pObject);
int wxFileType_GetMimeTypes(TSelf(wxFileType) pObject, TClass(wxList) list);
// GetOpenCommand/GetPrintCommand write the command into a new wxString the caller owns;
// an empty string means the file type has no such command. wxFileType::MessageParameters
// is a nested value class with no C shape, so — like wxFileType_GetExpandedCommand — it
// crosses in component form: the filename and the MIME type are separate parameters.
TClassOwned(wxString)
    wxFileType_GetOpenCommand(TSelf(wxFileType) pObject, TClass(wxString) filename,
                              TClass(wxString) mime_type);
TClassOwned(wxString)
    wxFileType_GetPrintCommand(TSelf(wxFileType) pObject, TClass(wxString) filename,
                               TClass(wxString) mime_type);

TClassDefExtend(wxFilterInputStream, wxInputStream)

    TClassDefExtend(wxFilterOutputStream, wxOutputStream)

        TClassDefExtend(wxFindDialogEvent, wxCommandEvent) TClass(wxString)
            wxFindDialogEvent_GetFindString(TSelf(wxFindDialogEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxFindReplaceDialog) wxFindDialogEvent_GetDialog(TSelf(wxFindDialogEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxFilterOutputStream_Close(TSelf(wxFilterOutputStream) pObject);
int wxFindDialogEvent_GetFlags(TSelf(wxFindDialogEvent) pObject);
TClass(wxString) wxFindDialogEvent_GetReplaceString(TSelf(wxFindDialogEvent) pObject);

TClassDefExtend(wxFindReplaceData, wxObject) TClass(wxFindReplaceData)
    wxFindReplaceData_Create(int flags);
TClass(wxFindReplaceData) wxFindReplaceData_CreateDefault();
void wxFindReplaceData_Delete(TSelf(wxFindReplaceData) pObject);
TClass(wxString) wxFindReplaceData_GetFindString(TSelf(wxFindReplaceData) pObject);
int wxFindReplaceData_GetFlags(TSelf(wxFindReplaceData) pObject);
TClass(wxString) wxFindReplaceData_GetReplaceString(TSelf(wxFindReplaceData) pObject);
void wxFindReplaceData_SetFindString(TSelf(wxFindReplaceData) pObject, TClass(wxString) str);
void wxFindReplaceData_SetFlags(TSelf(wxFindReplaceData) pObject, int flags);
void wxFindReplaceData_SetReplaceString(TSelf(wxFindReplaceData) pObject, TClass(wxString) str);

TClassDefExtend(wxFindReplaceDialog, wxDialog) TClass(wxFindReplaceDialog)
    wxFindReplaceDialog_Create(TClass(wxWindow) parent, TClass(wxFindReplaceData) data,
                               TClass(wxString) title, int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxFindReplaceDialog_Show(TSelf(wxFindReplaceDialog) pObject, TBool show);
TClass(wxFindReplaceData) wxFindReplaceDialog_GetData(TSelf(wxFindReplaceDialog) pObject);
void wxFindReplaceDialog_SetData(TSelf(wxFindReplaceDialog) pObject,
                                 TClass(wxFindReplaceData) data);

TClassDefExtend(wxFlexGridSizer,
                wxGridSizer) void wxFlexGridSizer_AddGrowableCol(TSelf(wxFlexGridSizer) pObject,
                                                                 size_t idx, int proportion);
void wxFlexGridSizer_AddGrowableRow(TSelf(wxFlexGridSizer) pObject, size_t idx, int proportion);
TClassOwned(wxSize) wxFlexGridSizer_CalcMin(TSelf(wxFlexGridSizer) pObject);
TClass(wxFlexGridSizer) wxFlexGridSizer_Create(int rows, int cols, int vgap, int hgap);
void wxFlexGridSizer_RecalcSizes(TSelf(wxFlexGridSizer) pObject);
void wxFlexGridSizer_RemoveGrowableCol(TSelf(wxFlexGridSizer) pObject, size_t idx);
void wxFlexGridSizer_RemoveGrowableRow(TSelf(wxFlexGridSizer) pObject, size_t idx);

TClassDefExtend(wxFocusEvent, wxEvent) TClass(wxFocusEvent)
    wxFocusEvent_Create(int type, int winid);
void wxFocusEvent_Delete(TSelf(wxFocusEvent) pObject);
TClass(wxWindow) wxFocusEvent_GetWindow(TSelf(wxFocusEvent) pObject);
void wxFocusEvent_SetWindow(TSelf(wxFocusEvent) pObject, TClass(wxWindow) win);

// wxFontInfo is the named-parameter helper wxWidgets uses to describe a font. Its fluent
// setters return a reference, which cannot be chained across the FFI boundary, so each one is
// exposed as a plain setter that mutates the handle in place.
TClassDef(wxFontInfo) TClass(wxFontInfo) wxFontInfo_Create(double pointSize);
TClass(wxFontInfo) wxFontInfo_CreateDefault();
void wxFontInfo_Delete(TSelf(wxFontInfo) pObject);
void wxFontInfo_SetFamily(TSelf(wxFontInfo) pObject, int family);
void wxFontInfo_SetFaceName(TSelf(wxFontInfo) pObject, TClass(wxString) faceName);
void wxFontInfo_SetWeight(TSelf(wxFontInfo) pObject, int weight);
void wxFontInfo_SetStyle(TSelf(wxFontInfo) pObject, int style);
void wxFontInfo_SetBold(TSelf(wxFontInfo) pObject, TBool bold);
void wxFontInfo_SetLight(TSelf(wxFontInfo) pObject, TBool light);
void wxFontInfo_SetItalic(TSelf(wxFontInfo) pObject, TBool italic);
void wxFontInfo_SetSlant(TSelf(wxFontInfo) pObject, TBool slant);
void wxFontInfo_SetUnderlined(TSelf(wxFontInfo) pObject, TBool underlined);
void wxFontInfo_SetStrikethrough(TSelf(wxFontInfo) pObject, TBool strikethrough);
void wxFontInfo_SetEncoding(TSelf(wxFontInfo) pObject, int encoding);
double wxFontInfo_GetFractionalPointSize(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetFamily(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetStyle(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetNumericWeight(TSelf(wxFontInfo) pObject);
int wxFontInfo_GetEncoding(TSelf(wxFontInfo) pObject);
TClass(wxString) wxFontInfo_GetFaceName(TSelf(wxFontInfo) pObject);
TBool wxFontInfo_IsUnderlined(TSelf(wxFontInfo) pObject);
TBool wxFontInfo_IsStrikethrough(TSelf(wxFontInfo) pObject);

TClassDefExtend(wxFont, wxGDIObject) TClass(wxFont)
    wxFont_Create(int pointSize, int family, int style, int weight, TBool underlined,
                  TClass(wxString) face, int enc);
// The result is a caller-owned heap copy; release it with wxFont_Delete.  The
// id is one of the exported FONT_STOCK_* constants.
TClass(wxFont) wxFont_CreateFromStock(int id);
TClass(wxFont) wxFont_CreateDefault();
TClass(wxFont) wxFont_CreateFromInfo(TClass(wxFontInfo) info);
TClass(wxFont) wxFont_CreateFromFont(TClass(wxFont) other);
void wxFont_Assign(TSelf(wxFont) pObject, TClass(wxFont) other);
void wxFont_Delete(TSelf(wxFont) pObject);
int wxFont_GetDefaultEncoding(TSelf(wxFont) pObject);
int wxFont_GetEncoding(TSelf(wxFont) pObject);
TClass(wxString) wxFont_GetFaceName(TSelf(wxFont) pObject);
int wxFont_GetFamily(TSelf(wxFont) pObject);
TClass(wxString) wxFont_GetFamilyString(TSelf(wxFont) pObject);
int wxFont_GetPointSize(TSelf(wxFont) pObject);
int wxFont_GetStyle(TSelf(wxFont) pObject);
TClass(wxString) wxFont_GetStyleString(TSelf(wxFont) pObject);
TBool wxFont_GetUnderlined(TSelf(wxFont) pObject);
int wxFont_GetWeight(TSelf(wxFont) pObject);
TClass(wxString) wxFont_GetWeightString(TSelf(wxFont) pObject);
TBool wxFont_IsOk(TSelf(wxFont) pObject);
void wxFont_SetDefaultEncoding(TSelf(wxFont) pObject, int encoding);
void wxFont_SetEncoding(TSelf(wxFont) pObject, int encoding);
// wxFontBase::SetFaceName() returns false when the face is rejected -- it leaves the font
// invalid (UnRef()), so a caller must not invent that answer from IsOk().
TBool wxFont_SetFaceName(TSelf(wxFont) pObject, TClass(wxString) faceName);
void wxFont_SetFamily(TSelf(wxFont) pObject, int family);
void wxFont_SetPointSize(TSelf(wxFont) pObject, int pointSize);
void wxFont_SetStyle(TSelf(wxFont) pObject, int style);
void wxFont_SetUnderlined(TSelf(wxFont) pObject, int underlined);
void wxFont_SetWeight(TSelf(wxFont) pObject, int weight);

TClassDefExtend(wxFontData, wxObject) TClass(wxFontData) wxFontData_Create();
void wxFontData_Delete(TSelf(wxFontData) pObject);
void wxFontData_EnableEffects(TSelf(wxFontData) pObject, TBool flag);
TBool wxFontData_GetAllowSymbols(TSelf(wxFontData) pObject);
void wxFontData_GetChosenFont(TSelf(wxFontData) pObject, TClassRef(wxFont) ref);
void wxFontData_GetColour(TSelf(wxFontData) pObject, TClassRef(wxColour) ref);
TBool wxFontData_GetEnableEffects(TSelf(wxFontData) pObject);
int wxFontData_GetEncoding(TSelf(wxFontData) pObject);
void wxFontData_GetInitialFont(TSelf(wxFontData) pObject, TClassRef(wxFont) ref);
int wxFontData_GetShowHelp(TSelf(wxFontData) pObject);
void wxFontData_SetAllowSymbols(TSelf(wxFontData) pObject, TBool flag);
void wxFontData_SetChosenFont(TSelf(wxFontData) pObject, TClass(wxFont) font);
void wxFontData_SetColour(TSelf(wxFontData) pObject, TClass(wxColour) colour);
void wxFontData_SetEncoding(TSelf(wxFontData) pObject, int encoding);
void wxFontData_SetInitialFont(TSelf(wxFontData) pObject, TClass(wxFont) font);
void wxFontData_SetRange(TSelf(wxFontData) pObject, int minRange, int maxRange);
void wxFontData_SetShowHelp(TSelf(wxFontData) pObject, TBool flag);

TClassDefExtend(wxFontDialog, wxDialog) TClass(wxFontDialog)
    wxFontDialog_Create(TClass(wxWindow) parent, TClass(wxFontData) fnt);
void wxFontDialog_GetFontData(TSelf(wxFontDialog) pObject, TClassRef(wxFontData) ref);

TClassDef(wxFontEnumerator) TClass(wxFontEnumerator)
    wxFontEnumerator_Create(void* pObject, void* pFunction);
void wxFontEnumerator_Delete(TSelf(wxFontEnumerator) pObject);
// wxFontEnumerator has exactly two overridable virtuals and both return bool: false stops
// the enumeration. Text arguments are UTF-8 and valid only for the duration of the call.
//   OnFacename:     int (*)(void* pObject, void* facename)
//   OnFontEncoding: int (*)(void* pObject, void* facename, void* encoding)
void wxFontEnumerator_SetOnFacename(TSelf(wxFontEnumerator) pObject, void* pFunction);
void wxFontEnumerator_SetOnFontEncoding(TSelf(wxFontEnumerator) pObject, void* pFunction);
// Uniform form for a runtime with one fixed three-pointer thunk (TypeScript):
//   void (*)(void* data, void* first, void* second)
// OnFacename passes (data, facename, NULL), OnFontEncoding passes (data, facename,
// encoding). The "keep enumerating" answer is read from SetHookResult, which resets to
// non-zero before every call.
void wxFontEnumerator_SetOnFacenameWithData(TSelf(wxFontEnumerator) pObject, void* pFunction,
                                            void* data);
void wxFontEnumerator_SetOnFontEncodingWithData(TSelf(wxFontEnumerator) pObject, void* pFunction,
                                                void* data);
void wxFontEnumerator_SetHookResult(TSelf(wxFontEnumerator) pObject, TBool keepGoing);
TBool wxFontEnumerator_EnumerateEncodings(TSelf(wxFontEnumerator) pObject,
                                          TClass(wxString) facename);
TBool wxFontEnumerator_EnumerateFacenames(TSelf(wxFontEnumerator) pObject, int encoding,
                                          int fixedWidthOnly);
TClass(wxFontEnumerator) wxFontEnumerator_CreateDefault();
int wxFontEnumerator_EnumerateFacenamesToArray(TSelf(wxFontEnumerator) pObject, int encoding,
                                               TBool fixedWidthOnly, TClass(wxArrayString) out);
int wxFontEnumerator_EnumerateEncodingsToArray(TSelf(wxFontEnumerator) pObject,
                                               TClass(wxString) facename,
                                               TClass(wxArrayString) out);

TClassDef(wxFontMapper) TClass(wxFontMapper) wxFontMapper_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxFontMapper_CharsetToEncoding(TSelf(wxFontMapper) pObject, TClass(wxString) charset,
                                   TBool interactive);
TClass(wxFontMapper) wxFontMapper_Get();
int wxFontMapper_GetEncoding(size_t n);
TClass(wxString) wxFontMapper_GetEncodingDescription(int encoding);
TClass(wxString) wxFontMapper_GetEncodingName(int encoding);
size_t wxFontMapper_GetSupportedEncodingsCount();
TBool wxFontMapper_GetAltForEncoding(TSelf(wxFontMapper) pObject, int encoding, void* alt_encoding,
                                     TClass(wxString) buffer);
// wxFontMapper::GetAltForEncoding(encoding, &alt, facename = "", interactive = true). The
// declaration above pins interactive to false; this one exposes the C++ flag, which the
// sample's two-argument call relies on.
TBool wxFontMapper_GetAltForEncodingInteractive(TSelf(wxFontMapper) pObject, int encoding,
                                                TIntOut alt_encoding, TClass(wxString) facename,
                                                TBool interactive);
TBool wxFontMapper_IsEncodingAvailable(TSelf(wxFontMapper) pObject, int encoding,
                                       TClass(wxString) buffer);

TClassDefExtend(wxFrame, wxTopLevelWindow) TClass(wxFrame)
    wxFrame_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                   TRect(left, top, width, height), int style);
// Creates the frame with backgroundStyle already in effect. wxWindowBase::SetBackgroundStyle()
// rejects wxBG_STYLE_TRANSPARENT once the native window exists ("wxBG_STYLE_TRANSPARENT style can
// only be set before Create()-ing the window."), and a frame constructor creates the native window,
// so wxFrame_Create followed by SetBackgroundStyle(wxBG_STYLE_TRANSPARENT) trips that check and
// leaves the default wxBG_STYLE_ERASE. This factory does the two-step construction:
// wxFrame() + SetBackgroundStyle() + Create(). IsTransparentBackgroundSupported() still has to be
// checked first by the caller.
TClass(wxFrame)
    wxFrame_CreateWithBackgroundStyle(TClass(wxWindow) parent, int id, TClass(wxString) text,
                                      TRect(left, top, width, height), int style,
                                      int backgroundStyle);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxFrame_MSWGetTaskBarButton(TSelf(wxFrame) pObject);
TClass(wxMenu) wxFrame_MSWGetSystemMenu(TSelf(wxFrame) pObject);
TClass(wxStatusBar) wxFrame_CreateStatusBar(TSelf(wxFrame) pObject, int number, int style, int id);
TClass(wxToolBar) wxFrame_CreateToolBar(TSelf(wxFrame) pObject, long style, int id);
int wxFrame_GetClientAreaOrigin_left(TSelf(wxFrame) pObject);
int wxFrame_GetClientAreaOrigin_top(TSelf(wxFrame) pObject);
TClass(wxMenuBar) wxFrame_GetMenuBar(TSelf(wxFrame) pObject);
TClass(wxStatusBar) wxFrame_GetStatusBar(TSelf(wxFrame) pObject);
TClass(wxToolBar) wxFrame_GetToolBar(TSelf(wxFrame) pObject);
void wxFrame_Restore(TSelf(wxFrame) pObject);
void wxFrame_SetMenuBar(TSelf(wxFrame) pObject, TClass(wxMenuBar) menubar);
void wxFrame_SetStatusBar(TSelf(wxFrame) pObject, TClass(wxStatusBar) statBar);
void wxFrame_SetStatusText(TSelf(wxFrame) pObject, TClass(wxString) text, int number);
void wxFrame_SetStatusWidths(TSelf(wxFrame) pObject, int count, void* widths);
void wxFrame_SetToolBar(TSelf(wxFrame) pObject, TClass(wxToolBar) toolbar);
TClass(wxMenuItem) wxFrame_FindItemInMenuBar(TSelf(wxFrame) pObject, int menuId);
void wxFrame_ProcessCommand(TSelf(wxFrame) pObject, int id);
void wxFrame_SetStatusBarPane(TSelf(wxFrame) pObject, int n);
int wxFrame_GetStatusBarPane(TSelf(wxFrame) pObject);
void wxFrame_PushStatusText(TSelf(wxFrame) pObject, TClass(wxString) text, int field);
void wxFrame_PopStatusText(TSelf(wxFrame) pObject, int field);

TClassDefExtend(wxGDIObject, wxObject)

    TClassDefExtend(wxGLCanvas, wxScrolledWindow)

        TClassDefExtend(wxGauge, wxControl) TClass(wxGauge)
            wxGauge_Create(TClass(wxWindow) parent, int id, int range,
                           TRect(left, top, width, height), int style);
int wxGauge_GetRange(TSelf(wxGauge) pObject);
int wxGauge_GetValue(TSelf(wxGauge) pObject);
void wxGauge_SetRange(TSelf(wxGauge) pObject, int range);
void wxGauge_SetValue(TSelf(wxGauge) pObject, int pos);
void wxGauge_Pulse(TSelf(wxGauge) self);
TBool wxGauge_IsVertical(TSelf(wxGauge) self);

TClassDefExtend(wxGenericDirCtrl, wxControl) TClass(wxString)
    wxGenericDirCtrl_GetPathForItem(TSelf(wxGenericDirCtrl) pObject, TClass(wxTreeItemId) item);

TClassDefExtend(wxGenericHyperlinkCtrl, wxControl) TClass(wxGenericHyperlinkCtrl)
    wxGenericHyperlinkCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                                  TClass(wxString) url, int x, int y, int width, int height,
                                  int style);
TClassOwned(wxColour) wxGenericHyperlinkCtrl_GetHoverColour(TSelf(wxGenericHyperlinkCtrl) pObject);
TClassOwned(wxColour) wxGenericHyperlinkCtrl_GetNormalColour(TSelf(wxGenericHyperlinkCtrl) pObject);
TClass(wxString) wxGenericHyperlinkCtrl_GetURL(TSelf(wxGenericHyperlinkCtrl) pObject);
TBool wxGenericHyperlinkCtrl_GetVisited(TSelf(wxGenericHyperlinkCtrl) pObject);
TClassOwned(wxColour)
    wxGenericHyperlinkCtrl_GetVisitedColour(TSelf(wxGenericHyperlinkCtrl) pObject);
void wxGenericHyperlinkCtrl_SetHoverColour(TSelf(wxGenericHyperlinkCtrl) pObject,
                                           TClass(wxColour) colour);
void wxGenericHyperlinkCtrl_SetNormalColour(TSelf(wxGenericHyperlinkCtrl) pObject,
                                            TClass(wxColour) colour);
void wxGenericHyperlinkCtrl_SetURL(TSelf(wxGenericHyperlinkCtrl) pObject, TClass(wxString) url);
void wxGenericHyperlinkCtrl_SetVisited(TSelf(wxGenericHyperlinkCtrl) pObject, TBool visited);
void wxGenericHyperlinkCtrl_SetVisitedColour(TSelf(wxGenericHyperlinkCtrl) pObject,
                                             TClass(wxColour) colour);

TClassDefExtend(wxGenericStaticBitmap, wxControl) TClass(wxGenericStaticBitmap)
    wxGenericStaticBitmap_Create(TClass(wxWindow) parent, int id, TClass(wxBitmap) bitmap,
                                 TRect(left, top, width, height), int style);
void wxGenericStaticBitmap_Delete(TSelf(wxGenericStaticBitmap) pObject);
void wxGenericStaticBitmap_GetBitmap(TSelf(wxGenericStaticBitmap) pObject, TClassRef(wxBitmap) ref);
void wxGenericStaticBitmap_GetIcon(TSelf(wxGenericStaticBitmap) pObject, TClassRef(wxIcon) ref);
void wxGenericStaticBitmap_SetBitmap(TSelf(wxGenericStaticBitmap) pObject, TClass(wxBitmap) bitmap);
void wxGenericStaticBitmap_SetIcon(TSelf(wxGenericStaticBitmap) pObject, TClass(wxIcon) icon);
void wxGenericStaticBitmap_SetScaleMode(TSelf(wxGenericStaticBitmap) pObject, int scale_mode);
int wxGenericStaticBitmap_GetScaleMode(TSelf(wxGenericStaticBitmap) pObject);

TClassDefExtend(wxGenericStaticText, wxControl) TClass(wxGenericStaticText)
    wxGenericStaticText_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                               TRect(left, top, width, height), int style);
void wxGenericStaticText_Wrap(TSelf(wxGenericStaticText) pObject, int width);

TClassDefExtend(wxGenericValidator, wxValidator) TClass(wxGenericValidator)
    // Every wxGenericValidator constructor RETAINS the pointer and writes through it from
    // TransferFromWindow (wx/valgen.h:35-56 — there are no value or reference constructors).
    // The caller must keep the pointee alive for the validator's whole life, so the retained
    // pointer forms other than int/bool are spelled `void*` on purpose: a type an emitter turns
    // into a temporary it frees after the call (TClass(wxString) did exactly that in Go and
    // Julia) is a dangling pointer here.  Pass the address of a live wxString / wxArrayInt /
    // wxDateTime / wxFileName / float / double / wxColour / wxCheckBoxState object.
    wxGenericValidator_CreateInt(TIntIn value);
TClass(wxGenericValidator) wxGenericValidator_CreateBool(TBoolIn value);
// The storage is a bool: TransferFromWindow writes one byte through it, so this is the form
// for a real bool variable (CreateBool keeps the int-backed adapter for the TBool C surface).
// Spelled void* like the retained-pointer forms below, because a bare `bool` does not parse in
// the C preamble cgo emits; pass the address of a live bool.
TClass(wxGenericValidator) wxGenericValidator_CreateBoolPointer(void* value);    // bool*
TClass(wxGenericValidator) wxGenericValidator_CreateString(void* value);         // wxString*
TClass(wxGenericValidator) wxGenericValidator_CreateArrayInt(void* value);       // wxArrayInt*
TClass(wxGenericValidator) wxGenericValidator_CreateDateTime(void* value);       // wxDateTime*
TClass(wxGenericValidator) wxGenericValidator_CreateFileName(void* value);       // wxFileName*
TClass(wxGenericValidator) wxGenericValidator_CreateFloat(void* value);          // float*
TClass(wxGenericValidator) wxGenericValidator_CreateDouble(void* value);         // double*
TClass(wxGenericValidator) wxGenericValidator_CreateColour(void* value);         // wxColour*
TClass(wxGenericValidator) wxGenericValidator_CreateCheckBoxState(void* value);  // wxCheckBoxState*
void wxGenericValidator_Delete(TSelf(wxGenericValidator) pObject);

TClassDefExtend(wxGrid, wxScrolledWindow) TBool
    wxGrid_AppendCols(TSelf(wxGrid) pObject, int numCols, TBool updateLabels);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxGrid_HideRowLabels(TSelf(wxGrid) pObject);
void wxGrid_SetColFormatDate(TSelf(wxGrid) pObject, int col, TClass(wxString) format);
TBool wxGrid_AppendRows(TSelf(wxGrid) pObject, int numRows, TBool updateLabels);
void wxGrid_AutoSize(TSelf(wxGrid) pObject);
void wxGrid_AutoSizeColumn(TSelf(wxGrid) pObject, int col, TBoolInt setAsMin);
void wxGrid_AutoSizeColumns(TSelf(wxGrid) pObject, TBoolInt setAsMin);
void wxGrid_AutoSizeRow(TSelf(wxGrid) pObject, int row, TBoolInt setAsMin);
void wxGrid_AutoSizeRows(TSelf(wxGrid) pObject, TBoolInt setAsMin);
void wxGrid_BeginBatch(TSelf(wxGrid) pObject);
TClassOwned(wxRect)
    wxGrid_BlockToDeviceRect(TSelf(wxGrid) pObject, int top, int left, int bottom, int right);
TBool wxGrid_CanDragColSize(TSelf(wxGrid) pObject, int col);
TBool wxGrid_CanDragGridSize(TSelf(wxGrid) pObject);
TBool wxGrid_CanDragRowSize(TSelf(wxGrid) pObject, int row);
TBool wxGrid_CanEnableCellControl(TSelf(wxGrid) pObject);
TClassOwned(wxRect) wxGrid_CellToRect(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_ClearGrid(TSelf(wxGrid) pObject);
void wxGrid_ClearSelection(TSelf(wxGrid) pObject);
TClass(wxGrid)
    wxGrid_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
void wxGrid_CreateGrid(TSelf(wxGrid) pObject, int rows, int cols, int selmode);
TBool wxGrid_DeleteCols(TSelf(wxGrid) pObject, int pos, int numCols, TBool updateLabels);
TBool wxGrid_DeleteRows(TSelf(wxGrid) pObject, int pos, int numRows, TBool updateLabels);
void wxGrid_DisableCellEditControl(TSelf(wxGrid) pObject);
void wxGrid_DisableDragColSize(TSelf(wxGrid) pObject);
void wxGrid_DisableDragGridSize(TSelf(wxGrid) pObject);
void wxGrid_DisableDragRowSize(TSelf(wxGrid) pObject);
// DrawAllGridLines() takes no arguments (wx/generic/grid.h:1696); the dc/region form is
// DrawAllGridWindowLines(), a different member.
void wxGrid_DrawAllGridLines(TSelf(wxGrid) pObject);
void wxGrid_DrawCell(TSelf(wxGrid) pObject, TClass(wxDC) dc, int row, int col);
void wxGrid_DrawCellBorder(TSelf(wxGrid) pObject, TClass(wxDC) dc, int row, int col);
void wxGrid_DrawCellHighlight(TSelf(wxGrid) pObject, TClass(wxDC) dc, TClass(wxGridCellAttr) attr);
void wxGrid_DrawColLabel(TSelf(wxGrid) pObject, TClass(wxDC) dc, int col);
void wxGrid_DrawColLabels(TSelf(wxGrid) pObject, TClass(wxDC) dc);
// wxGrid::DrawGridSpace() takes the grid window it paints (wx/generic/grid.h:1694).
// wxGridWindow is only forward-declared by the public header, so it crosses as the
// wxWindow pointer wxGrid_GetGridWindow() returns.
void wxGrid_DrawGridSpace(TSelf(wxGrid) pObject, TClass(wxDC) dc, TClass(wxWindow) gridWindow);
void wxGrid_DrawRowLabel(TSelf(wxGrid) pObject, TClass(wxDC) dc, int row);
void wxGrid_DrawRowLabels(TSelf(wxGrid) pObject, TClass(wxDC) dc);
void wxGrid_DrawTextRectangle(TSelf(wxGrid) pObject, TClass(wxDC) dc, TClass(wxString) txt,
                              TRect(x, y, width, height), int horizontalAlignment,
                              int verticalAlignment);
void wxGrid_EnableCellEditControl(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragColSize(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragGridSize(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragRowSize(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableEditing(TSelf(wxGrid) pObject, TBoolInt edit);
void wxGrid_EnableGridLines(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EndBatch(TSelf(wxGrid) pObject);
int wxGrid_GetBatchCount(TSelf(wxGrid) pObject);
void wxGrid_GetCellAlignment(TSelf(wxGrid) pObject, int row, int col, TSizeOut(horiz, vert));
void wxGrid_GetCellBackgroundColour(TSelf(wxGrid) pObject, int row, int col,
                                    TClass(wxColour) colour);
TClass(wxGridCellEditor) wxGrid_GetCellEditor(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_GetCellFont(TSelf(wxGrid) pObject, int row, int col, TClass(wxFont) font);
void wxGrid_GetCellHighlightColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
TClass(wxGridCellRenderer) wxGrid_GetCellRenderer(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_GetCellTextColour(TSelf(wxGrid) pObject, int row, int col, TClass(wxColour) colour);
TClass(wxString) wxGrid_GetCellValue(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_GetColLabelAlignment(TSelf(wxGrid) pObject, TSizeOut(horiz, vert));
int wxGrid_GetColLabelSize(TSelf(wxGrid) pObject);
TClass(wxString) wxGrid_GetColLabelValue(TSelf(wxGrid) pObject, int col);
int wxGrid_GetColSize(TSelf(wxGrid) pObject, int col);
void wxGrid_GetDefaultCellAlignment(TSelf(wxGrid) pObject, TSizeOut(horiz, vert));
void wxGrid_GetDefaultCellBackgroundColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
void wxGrid_GetDefaultCellFont(TSelf(wxGrid) pObject, TClassRef(wxFont) ref);
void wxGrid_GetDefaultCellTextColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
int wxGrid_GetDefaultColLabelSize(TSelf(wxGrid) pObject);
int wxGrid_GetDefaultColSize(TSelf(wxGrid) pObject);
TClass(wxGridCellEditor) wxGrid_GetDefaultEditor(TSelf(wxGrid) pObject);
TClass(wxGridCellEditor) wxGrid_GetDefaultEditorForCell(TSelf(wxGrid) pObject, int row, int col);
TClass(wxGridCellEditor)
    wxGrid_GetDefaultEditorForType(TSelf(wxGrid) pObject, TClass(wxString) typeName);
TClass(wxGridCellRenderer) wxGrid_GetDefaultRenderer(TSelf(wxGrid) pObject);
TClass(wxGridCellRenderer)
    wxGrid_GetDefaultRendererForCell(TSelf(wxGrid) pObject, int row, int col);
TClass(wxGridCellRenderer)
    wxGrid_GetDefaultRendererForType(TSelf(wxGrid) pObject, TClass(wxString) typeName);
int wxGrid_GetDefaultRowLabelSize(TSelf(wxGrid) pObject);
int wxGrid_GetDefaultRowSize(TSelf(wxGrid) pObject);
int wxGrid_GetGridCursorCol(TSelf(wxGrid) pObject);
int wxGrid_GetGridCursorRow(TSelf(wxGrid) pObject);
void wxGrid_GetGridLineColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
void wxGrid_GetLabelBackgroundColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
void wxGrid_GetLabelFont(TSelf(wxGrid) pObject, TClassRef(wxFont) ref);
void wxGrid_GetLabelTextColour(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
int wxGrid_GetNumberCols(TSelf(wxGrid) pObject);
int wxGrid_GetNumberRows(TSelf(wxGrid) pObject);
void wxGrid_GetRowLabelAlignment(TSelf(wxGrid) pObject, TSizeOut(horiz, vert));
int wxGrid_GetRowLabelSize(TSelf(wxGrid) pObject);
TClass(wxString) wxGrid_GetRowLabelValue(TSelf(wxGrid) pObject, int row);
int wxGrid_GetRowSize(TSelf(wxGrid) pObject, int row);
void wxGrid_GetSelectionBackground(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
void wxGrid_GetSelectionForeground(TSelf(wxGrid) pObject, TClassRef(wxColour) ref);
TClass(wxGridTableBase) wxGrid_GetTable(TSelf(wxGrid) pObject);
void wxGrid_GetTextBoxSize(TSelf(wxGrid) pObject, TClass(wxDC) dc, TArrayString(count, lines),
                           TSizeOutVoid(width, height));
int wxGrid_GridLinesEnabled(TSelf(wxGrid) pObject);
void wxGrid_HideCellEditControl(TSelf(wxGrid) pObject);
TBool wxGrid_InsertCols(TSelf(wxGrid) pObject, int pos, int numCols, TBool updateLabels);
TBool wxGrid_InsertRows(TSelf(wxGrid) pObject, int pos, int numRows, TBool updateLabels);
TBool wxGrid_IsCellEditControlEnabled(TSelf(wxGrid) pObject);
TBool wxGrid_IsCellEditControlShown(TSelf(wxGrid) pObject);
TBool wxGrid_IsCurrentCellReadOnly(TSelf(wxGrid) pObject);
TBool wxGrid_IsEditable(TSelf(wxGrid) pObject);
TBool wxGrid_IsInSelection(TSelf(wxGrid) pObject, int row, int col);
TBool wxGrid_IsReadOnly(TSelf(wxGrid) pObject, int row, int col);
TBool wxGrid_IsSelection(TSelf(wxGrid) pObject);
TBool wxGrid_IsVisible(TSelf(wxGrid) pObject, int row, int col, TBool wholeCellVisible);
void wxGrid_MakeCellVisible(TSelf(wxGrid) pObject, int row, int col);
TBool wxGrid_MoveCursorDown(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorDownBlock(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorLeft(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorLeftBlock(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorRight(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorRightBlock(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorUp(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MoveCursorUpBlock(TSelf(wxGrid) pObject, TBool expandSelection);
TBool wxGrid_MovePageDown(TSelf(wxGrid) pObject);
TBool wxGrid_MovePageUp(TSelf(wxGrid) pObject);
TBool wxGrid_ProcessTableMessage(TSelf(wxGrid) pObject, TClass(wxEvent) evt);
void wxGrid_RegisterDataType(TSelf(wxGrid) pObject, TClass(wxString) typeName,
                             TClass(wxGridCellRenderer) renderer, TClass(wxGridCellEditor) editor);
void wxGrid_SaveEditControlValue(TSelf(wxGrid) pObject);
void wxGrid_SelectAll(TSelf(wxGrid) pObject);
void wxGrid_SelectBlock(TSelf(wxGrid) pObject, int topRow, int leftCol, int bottomRow, int rightCol,
                        TBoolInt addToSelected);
void wxGrid_SelectCol(TSelf(wxGrid) pObject, int col, TBoolInt addToSelected);
void wxGrid_SelectRow(TSelf(wxGrid) pObject, int row, TBoolInt addToSelected);
void wxGrid_SetCellAlignment(TSelf(wxGrid) pObject, int row, int col, int horiz, int vert);
void wxGrid_SetCellBackgroundColour(TSelf(wxGrid) pObject, int row, int col,
                                    TClass(wxColour) colour);
void wxGrid_SetCellEditor(TSelf(wxGrid) pObject, int row, int col, TClass(wxGridCellEditor) editor);
void wxGrid_SetCellFont(TSelf(wxGrid) pObject, int row, int col, TClass(wxFont) font);
void wxGrid_SetCellHighlightColour(TSelf(wxGrid) pObject, TClass(wxColour) col);
void wxGrid_SetCellRenderer(TSelf(wxGrid) pObject, int row, int col,
                            TClass(wxGridCellRenderer) renderer);
void wxGrid_SetCellTextColour(TSelf(wxGrid) pObject, int row, int col, TClass(wxColour) colour);
void wxGrid_SetCellValue(TSelf(wxGrid) pObject, int row, int col, TClass(wxString) str);
void wxGrid_SetColAttr(TSelf(wxGrid) pObject, int col, TClass(wxGridCellAttr) attr);
void wxGrid_SetColFormatBool(TSelf(wxGrid) pObject, int col);
void wxGrid_SetColFormatCustom(TSelf(wxGrid) pObject, int col, TClass(wxString) typeName);
void wxGrid_SetColFormatFloat(TSelf(wxGrid) pObject, int col, int width, int precision);
void wxGrid_SetColFormatNumber(TSelf(wxGrid) pObject, int col);
void wxGrid_SetColLabelAlignment(TSelf(wxGrid) pObject, int horiz, int vert);
void wxGrid_SetColLabelSize(TSelf(wxGrid) pObject, int height);
void wxGrid_SetColLabelValue(TSelf(wxGrid) pObject, int col, TClass(wxString) label);
void wxGrid_SetColMinimalWidth(TSelf(wxGrid) pObject, int col, int width);
void wxGrid_SetColSize(TSelf(wxGrid) pObject, int col, int width);
void wxGrid_SetDefaultCellAlignment(TSelf(wxGrid) pObject, int horiz, int vert);
void wxGrid_SetDefaultCellBackgroundColour(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetDefaultCellFont(TSelf(wxGrid) pObject, TClass(wxFont) font);
void wxGrid_SetDefaultCellTextColour(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetDefaultColSize(TSelf(wxGrid) pObject, int width, TBoolInt resizeExistingCols);
void wxGrid_SetDefaultEditor(TSelf(wxGrid) pObject, TClass(wxGridCellEditor) editor);
void wxGrid_SetDefaultRenderer(TSelf(wxGrid) pObject, TClass(wxGridCellRenderer) renderer);
void wxGrid_SetDefaultRowSize(TSelf(wxGrid) pObject, int height, TBoolInt resizeExistingRows);
void wxGrid_SetGridCursor(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_SetGridLineColour(TSelf(wxGrid) pObject, TClass(wxColour) col);
void wxGrid_SetLabelBackgroundColour(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetLabelFont(TSelf(wxGrid) pObject, TClass(wxFont) font);
void wxGrid_SetLabelTextColour(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetMargins(TSelf(wxGrid) pObject, int extraWidth, int extraHeight);
void wxGrid_SetReadOnly(TSelf(wxGrid) pObject, int row, int col, TBool isReadOnly);
void wxGrid_SetRowAttr(TSelf(wxGrid) pObject, int row, TClass(wxGridCellAttr) attr);
void wxGrid_SetRowLabelAlignment(TSelf(wxGrid) pObject, int horiz, int vert);
void wxGrid_SetRowLabelSize(TSelf(wxGrid) pObject, int width);
void wxGrid_SetRowLabelValue(TSelf(wxGrid) pObject, int row, TClass(wxString) label);
void wxGrid_SetRowMinimalHeight(TSelf(wxGrid) pObject, int row, int width);
void wxGrid_SetRowSize(TSelf(wxGrid) pObject, int row, int height);
void wxGrid_SetSelectionBackground(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetSelectionForeground(TSelf(wxGrid) pObject, TClass(wxColour) colour);
void wxGrid_SetSelectionMode(TSelf(wxGrid) pObject, int selmode);
TBool wxGrid_SetTable(TSelf(wxGrid) pObject, TClass(wxGridTableBase) table, TBool takeOwnership,
                      int selmode);
void wxGrid_ShowCellEditControl(TSelf(wxGrid) pObject);
int wxGrid_StringToLines(TSelf(wxGrid) pObject, TClass(wxString) value, void* lines);
int wxGrid_XToCol(TSelf(wxGrid) pObject, int x, TBool clipToMinMax);
int wxGrid_XToEdgeOfCol(TSelf(wxGrid) pObject, int x);
void wxGrid_XYToCell(TSelf(wxGrid) pObject, TPoint(x, y), TPointOut(row, col));
int wxGrid_YToEdgeOfRow(TSelf(wxGrid) pObject, int y);
int wxGrid_YToRow(TSelf(wxGrid) pObject, int y, TBool clipToMinMax);
void wxGrid_GetSelectedCells(TSelf(wxGrid) pObject, TClassRef(wxGridCellCoordsArray) array);
void wxGrid_GetSelectionBlockTopLeft(TSelf(wxGrid) pObject, TClassRef(wxGridCellCoordsArray) array);
void wxGrid_GetSelectionBlockBottomRight(TSelf(wxGrid) pObject,
                                         TClassRef(wxGridCellCoordsArray) array);
void wxGrid_GetSelectedBlocks(TSelf(wxGrid) pObject, TClassRef(wxGridBlockCoordsArray) array);
TArrayLen wxGrid_GetSelectedRows(TSelf(wxGrid) pObject, TArrayIntOutVoid array);
TArrayLen wxGrid_GetSelectedCols(TSelf(wxGrid) pObject, TArrayIntOutVoid array);
void wxGrid_GetCellSize(TSelf(wxGrid) pObject, int row, int col, TSizeOut(srow, scol));
void wxGrid_SetCellSize(TSelf(wxGrid) pObject, int row, int col, TSize(srow, scol));
// ---- methods used by the grid sample's menus (wx/generic/grid.h) ----
TBool wxGrid_FreezeTo(TSelf(wxGrid) pObject, int row, int col);
TBool wxGrid_IsFrozen(TSelf(wxGrid) pObject);
void wxGrid_SetGridFrozenBorderColour(TSelf(wxGrid) pObject, TClass(wxColour) col);
TBool wxGrid_UseNativeColHeader(TSelf(wxGrid) pObject, TBool native);
void wxGrid_SetUseNativeColLabels(TSelf(wxGrid) pObject, TBool native);
TBool wxGrid_EnableHidingColumns(TSelf(wxGrid) pObject, TBool enable);
TBool wxGrid_CanHideColumns(TSelf(wxGrid) pObject);
TBool wxGrid_EnableDragRowMove(TSelf(wxGrid) pObject, TBool enable);
TBool wxGrid_EnableDragColMove(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragCell(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragRowLabelSize(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_EnableDragColLabelSize(TSelf(wxGrid) pObject, TBool enable);
void wxGrid_SetTabBehaviour(TSelf(wxGrid) pObject, int behaviour);
void wxGrid_SetCellOverflow(TSelf(wxGrid) pObject, int row, int col, TBool allow);
void wxGrid_SetDefaultCellOverflow(TSelf(wxGrid) pObject, TBool allow);
void wxGrid_SetCellFitMode(TSelf(wxGrid) pObject, int row, int col, TClass(wxGridFitMode) fitMode);
void wxGrid_SetDefaultCellFitMode(TSelf(wxGrid) pObject, TClass(wxGridFitMode) fitMode);
void wxGrid_GetCornerLabelAlignment(TSelf(wxGrid) pObject, TSizeOut(horiz, vert));
void wxGrid_SetCornerLabelAlignment(TSelf(wxGrid) pObject, int horiz, int vert);
int wxGrid_GetCornerLabelTextOrientation(TSelf(wxGrid) pObject);
void wxGrid_SetCornerLabelTextOrientation(TSelf(wxGrid) pObject, int textOrientation);
int wxGrid_GetCellHighlightPenWidth(TSelf(wxGrid) pObject);
void wxGrid_SetCellHighlightPenWidth(TSelf(wxGrid) pObject, int width);
int wxGrid_GetCellHighlightROPenWidth(TSelf(wxGrid) pObject);
void wxGrid_SetCellHighlightROPenWidth(TSelf(wxGrid) pObject, int width);
void wxGrid_DeselectCell(TSelf(wxGrid) pObject, int row, int col);
void wxGrid_DeselectCol(TSelf(wxGrid) pObject, int col);
void wxGrid_DeselectRow(TSelf(wxGrid) pObject, int row);
void wxGrid_DisableOverlaySelection(TSelf(wxGrid) pObject);
void wxGrid_ForceRefresh(TSelf(wxGrid) pObject);
void wxGrid_AutoSizeRowLabelSize(TSelf(wxGrid) pObject, int row);
void wxGrid_AutoSizeColLabelSize(TSelf(wxGrid) pObject, int col);
void wxGrid_DisableRowResize(TSelf(wxGrid) pObject, int row);
void wxGrid_HideCol(TSelf(wxGrid) pObject, int col);
void wxGrid_ShowCol(TSelf(wxGrid) pObject, int col);
void wxGrid_HideRow(TSelf(wxGrid) pObject, int row);
void wxGrid_ShowRow(TSelf(wxGrid) pObject, int row);
void wxGrid_SetAttr(TSelf(wxGrid) pObject, int row, int col, TClass(wxGridCellAttr) attr);
void wxGrid_AssignTable(TSelf(wxGrid) pObject, TClass(wxGridTableBase) table, int selmode);
int wxGrid_GetRowPos(TSelf(wxGrid) pObject, int idx);
int wxGrid_GetColPos(TSelf(wxGrid) pObject, int idx);
int wxGrid_GetRowAt(TSelf(wxGrid) pObject, int pos);
int wxGrid_GetColAt(TSelf(wxGrid) pObject, int pos);
void wxGrid_SetColPos(TSelf(wxGrid) pObject, int idx, int pos);
void wxGrid_ResetColPos(TSelf(wxGrid) pObject);
int wxGrid_GetSelectionMode(TSelf(wxGrid) pObject);
int wxGrid_GetSortingColumn(TSelf(wxGrid) pObject);
TBool wxGrid_IsSortingBy(TSelf(wxGrid) pObject, int col);
TBool wxGrid_IsSortOrderAscending(TSelf(wxGrid) pObject);
void wxGrid_SetSortingColumn(TSelf(wxGrid) pObject, int col, TBool ascending);
void wxGrid_Render(TSelf(wxGrid) pObject, TClass(wxDC) dc, TPoint(x, y), TSize(width, height),
                   TPoint(topLeftRow, topLeftCol), TPoint(bottomRightRow, bottomRightCol),
                   int style);

// wxGridFitMode is a small value class; the sample needs the three static
// factories and the setter calls they feed.  Kept opaque like every other
// value type in this header set.
TClassDef(wxGridFitMode) TClass(wxGridFitMode) wxGridFitMode_Create();
TClass(wxGridFitMode) wxGridFitMode_CreateClip();
TClass(wxGridFitMode) wxGridFitMode_CreateOverflow();
TClass(wxGridFitMode) wxGridFitMode_CreateEllipsize(int ellipsizeMode);
void wxGridFitMode_Delete(TSelf(wxGridFitMode) pObject);

TClassDef(wxGridCellAttr) TClass(wxGridCellAttr) wxGridCellAttr_Ctor();
TClass(wxGridCellAttr) wxGridCellAttr_Clone(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_DecRef(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_GetAlignment(TSelf(wxGridCellAttr) pObject, TSizeOut(hAlign, vAlign));
void wxGridCellAttr_GetBackgroundColour(TSelf(wxGridCellAttr) pObject, TClassRef(wxColour) ref);
TClass(wxGridCellEditor)
    wxGridCellAttr_GetEditor(TSelf(wxGridCellAttr) pObject, TClass(wxGrid) grid, int row, int col);
void wxGridCellAttr_GetFont(TSelf(wxGridCellAttr) pObject, TClassRef(wxFont) ref);
TClass(wxGridCellRenderer) wxGridCellAttr_GetRenderer(TSelf(wxGridCellAttr) pObject,
                                                      TClass(wxGrid) grid, int row, int col);
void wxGridCellAttr_GetTextColour(TSelf(wxGridCellAttr) pObject, TClassRef(wxColour) ref);
TBool wxGridCellAttr_HasAlignment(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasBackgroundColour(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasEditor(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasFont(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasRenderer(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_HasTextColour(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_IncRef(TSelf(wxGridCellAttr) pObject);
TBool wxGridCellAttr_IsReadOnly(TSelf(wxGridCellAttr) pObject);
void wxGridCellAttr_SetAlignment(TSelf(wxGridCellAttr) pObject, int hAlign, int vAlign);
void wxGridCellAttr_SetBackgroundColour(TSelf(wxGridCellAttr) pObject, TClass(wxColour) colBack);
void wxGridCellAttr_SetDefAttr(TSelf(wxGridCellAttr) pObject, TClass(wxGridCellAttr) defAttr);
void wxGridCellAttr_SetEditor(TSelf(wxGridCellAttr) pObject, TClass(wxGridCellEditor) editor);
void wxGridCellAttr_SetFont(TSelf(wxGridCellAttr) pObject, TClass(wxFont) font);
void wxGridCellAttr_SetReadOnly(TSelf(wxGridCellAttr) pObject, TBool isReadOnly);
void wxGridCellAttr_SetRenderer(TSelf(wxGridCellAttr) pObject, TClass(wxGridCellRenderer) renderer);
void wxGridCellAttr_SetTextColour(TSelf(wxGridCellAttr) pObject, TClass(wxColour) colText);

TClassDefExtend(wxGridCellBoolEditor, wxGridCellEditor) TClass(wxGridCellBoolEditor)
    wxGridCellBoolEditor_Ctor();

TClassDefExtend(wxGridCellBoolRenderer, wxGridCellRenderer) TClass(wxGridCellBoolRenderer)
    wxGridCellBoolRenderer_Ctor();

TClassDefExtend(wxGridCellChoiceEditor, wxGridCellEditor) TClass(wxGridCellChoiceEditor)
    wxGridCellChoiceEditor_Ctor(TArrayString(count, choices), TBoolInt allowOthers);

TClassDef(wxGridCellCoordsArray) TClass(wxGridCellCoordsArray) wxGridCellCoordsArray_Create();
void wxGridCellCoordsArray_Delete(TSelf(wxGridCellCoordsArray) pObject);
int wxGridCellCoordsArray_GetCount(TSelf(wxGridCellCoordsArray) pObject);
void wxGridCellCoordsArray_Item(TSelf(wxGridCellCoordsArray) pObject, int index,
                                TPointOut(col, row));

TClassDefExtend(wxGridCellEditor,
                wxGridCellWorker) void wxGridCellEditor_BeginEdit(TSelf(wxGridCellEditor) pObject,
                                                                  int row, int col,
                                                                  TClass(wxGrid) grid);
void wxGridCellEditor_Create(TSelf(wxGridCellEditor) pObject, TClass(wxWindow) parent, int id,
                             TClass(wxEvtHandler) evtHandler);
void wxGridCellEditor_Destroy(TSelf(wxGridCellEditor) pObject);
int wxGridCellEditor_EndEdit(TSelf(wxGridCellEditor) pObject, int row, int col, TClass(wxGrid) grid,
                             TClass(wxString) oldStr, TClass(wxString) newStr);
TClass(wxControl) wxGridCellEditor_GetControl(TSelf(wxGridCellEditor) pObject);
void wxGridCellEditor_HandleReturn(TSelf(wxGridCellEditor) pObject, TClass(wxEvent) event);
TBool wxGridCellEditor_IsAcceptedKey(TSelf(wxGridCellEditor) pObject, TClass(wxEvent) event);
TBool wxGridCellEditor_IsCreated(TSelf(wxGridCellEditor) pObject);
void wxGridCellEditor_PaintBackground(TSelf(wxGridCellEditor) pObject, TClass(wxDC) dc,
                                      TRect(x, y, width, height), TClass(wxGridCellAttr) attr);
void wxGridCellEditor_Reset(TSelf(wxGridCellEditor) pObject);
void wxGridCellEditor_SetControl(TSelf(wxGridCellEditor) pObject, TClass(wxControl) control);
void wxGridCellEditor_SetParameters(TSelf(wxGridCellEditor) pObject, TClass(wxString) params);
void wxGridCellEditor_SetSize(TSelf(wxGridCellEditor) pObject, TRect(x, y, width, height));
void wxGridCellEditor_Show(TSelf(wxGridCellEditor) pObject, TBoolInt show,
                           TClass(wxGridCellAttr) attr);
void wxGridCellEditor_StartingClick(TSelf(wxGridCellEditor) pObject);
void wxGridCellEditor_StartingKey(TSelf(wxGridCellEditor) pObject, TClass(wxEvent) event);

TClassDefExtend(wxGridCellFloatEditor, wxGridCellTextEditor) TClass(wxGridCellFloatEditor)
    wxGridCellFloatEditor_Ctor(int width, int precision);

TClassDefExtend(wxGridCellFloatRenderer, wxGridCellStringRenderer)

    TClassDefExtend(wxGridCellNumberEditor, wxGridCellTextEditor) TClass(wxGridCellNumberEditor)
        wxGridCellNumberEditor_Ctor(int min, int max);

TClassDefExtend(wxGridCellNumberRenderer, wxGridCellStringRenderer) TClass(wxGridCellNumberRenderer)
    wxGridCellNumberRenderer_Ctor();

TClassDefExtend(wxGridCellAutoWrapStringRenderer, wxGridCellStringRenderer)
    TClass(wxGridCellAutoWrapStringRenderer) wxGridCellAutoWrapStringRenderer_Ctor();

TClassDefExtend(wxGridCellRenderer, wxGridCellWorker)

    TClassDefExtend(wxGridCellStringRenderer, wxGridCellRenderer)

        TClassDefExtend(wxGridCellTextEditor, wxGridCellEditor) TClass(wxGridCellTextEditor)
            wxGridCellTextEditor_Ctor();

TClassDef(wxGridCellWorker)

    TClassDefExtend(wxGridEditorCreatedEvent, wxCommandEvent) int wxGridEditorCreatedEvent_GetCol(
        TSelf(wxGridEditorCreatedEvent) pObject);
TClass(wxControl) wxGridEditorCreatedEvent_GetControl(TSelf(wxGridEditorCreatedEvent) pObject);
int wxGridEditorCreatedEvent_GetRow(TSelf(wxGridEditorCreatedEvent) pObject);
void wxGridEditorCreatedEvent_SetCol(TSelf(wxGridEditorCreatedEvent) pObject, int col);
void wxGridEditorCreatedEvent_SetControl(TSelf(wxGridEditorCreatedEvent) pObject,
                                         TClass(wxControl) ctrl);
void wxGridEditorCreatedEvent_SetRow(TSelf(wxGridEditorCreatedEvent) pObject, int row);

TClassDefExtend(wxGridEvent, wxNotifyEvent) TBool wxGridEvent_AltDown(TSelf(wxGridEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxGridEvent_GetNewCol(TSelf(wxGridEvent) pObject);
int wxGridEvent_GetNewRow(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_ControlDown(TSelf(wxGridEvent) pObject);
int wxGridEvent_GetCol(TSelf(wxGridEvent) pObject);
TClassOwned(wxPoint) wxGridEvent_GetPosition(TSelf(wxGridEvent) pObject);
int wxGridEvent_GetRow(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_MetaDown(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_Selecting(TSelf(wxGridEvent) pObject);
TBool wxGridEvent_ShiftDown(TSelf(wxGridEvent) pObject);

TClassDefExtend(wxGridRangeSelectEvent, wxNotifyEvent) void wxGridRangeSelectEvent_GetTopLeftCoords(
    TSelf(wxGridRangeSelectEvent) pObject, TPointOutVoid(col, row));
void wxGridRangeSelectEvent_GetBottomRightCoords(TSelf(wxGridRangeSelectEvent) pObject,
                                                 TPointOutVoid(col, row));
int wxGridRangeSelectEvent_GetTopRow(TSelf(wxGridRangeSelectEvent) pObject);
int wxGridRangeSelectEvent_GetBottomRow(TSelf(wxGridRangeSelectEvent) pObject);
int wxGridRangeSelectEvent_GetLeftCol(TSelf(wxGridRangeSelectEvent) pObject);
int wxGridRangeSelectEvent_GetRightCol(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_Selecting(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_ControlDown(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_MetaDown(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_ShiftDown(TSelf(wxGridRangeSelectEvent) pObject);
TBool wxGridRangeSelectEvent_AltDown(TSelf(wxGridRangeSelectEvent) pObject);

TClassDefExtend(wxGridSizeEvent,
                wxNotifyEvent) int wxGridSizeEvent_GetRowOrCol(TSelf(wxGridSizeEvent) pObject);
TClassOwned(wxPoint) wxGridSizeEvent_GetPosition(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_ControlDown(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_MetaDown(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_ShiftDown(TSelf(wxGridSizeEvent) pObject);
TBool wxGridSizeEvent_AltDown(TSelf(wxGridSizeEvent) pObject);

TClassDefExtend(wxGridSizer, wxSizer) TClassOwned(wxSize)
    wxGridSizer_CalcMin(TSelf(wxGridSizer) pObject);
TClass(wxGridSizer) wxGridSizer_Create(int rows, int cols, int vgap, int hgap);
int wxGridSizer_GetCols(TSelf(wxGridSizer) pObject);
int wxGridSizer_GetHGap(TSelf(wxGridSizer) pObject);
int wxGridSizer_GetRows(TSelf(wxGridSizer) pObject);
int wxGridSizer_GetVGap(TSelf(wxGridSizer) pObject);
void wxGridSizer_RecalcSizes(TSelf(wxGridSizer) pObject);
void wxGridSizer_SetCols(TSelf(wxGridSizer) pObject, int cols);
void wxGridSizer_SetHGap(TSelf(wxGridSizer) pObject, int gap);
void wxGridSizer_SetRows(TSelf(wxGridSizer) pObject, int rows);
void wxGridSizer_SetVGap(TSelf(wxGridSizer) pObject, int gap);

TClassDefExtend(wxGridBagSizer, wxFlexGridSizer) TClass(wxGridBagSizer)
    wxGridBagSizer_Create(int vgap, int hgap);
TClass(wxSizerItem) wxGridBagSizer_AddWindow(TSelf(wxGridBagSizer) pObject, TClass(wxWindow) window,
                                             int row, int col, int rowspan, int colspan, int flag,
                                             int border, void* userData);
TClass(wxSizerItem)
    wxGridBagSizer_AddSizer(TSelf(wxGridBagSizer) pObject, TClass(wxSizer) sizer, int row, int col,
                            int rowspan, int colspan, int flag, int border, void* userData);
TClass(wxSizerItem)
    wxGridBagSizer_AddSpacer(TSelf(wxGridBagSizer) pObject, int width, int height, int row, int col,
                             int rowspan, int colspan, int flag, int border, void* userData);
void wxGridBagSizer_GetItemPosition(TSelf(wxGridBagSizer) pObject, TClass(wxWindow) window,
                                    TPointOut(row, col));
void wxGridBagSizer_GetItemPositionSizer(TSelf(wxGridBagSizer) pObject, TClass(wxSizer) sizer,
                                         TPointOut(row, col));
void wxGridBagSizer_GetItemPositionIndex(TSelf(wxGridBagSizer) pObject, size_t index,
                                         TPointOut(row, col));
TBool wxGridBagSizer_SetItemPosition(TSelf(wxGridBagSizer) pObject, TClass(wxWindow) window,
                                     int row, int col);
TBool wxGridBagSizer_SetItemPositionSizer(TSelf(wxGridBagSizer) pObject, TClass(wxSizer) sizer,
                                          int row, int col);
TBool wxGridBagSizer_SetItemPositionIndex(TSelf(wxGridBagSizer) pObject, size_t index, int row,
                                          int col);
void wxGridBagSizer_GetItemSpan(TSelf(wxGridBagSizer) pObject, TClass(wxWindow) window,
                                TSizeOut(rowspan, colspan));
void wxGridBagSizer_GetItemSpanSizer(TSelf(wxGridBagSizer) pObject, TClass(wxSizer) sizer,
                                     TSizeOut(rowspan, colspan));
void wxGridBagSizer_GetItemSpanIndex(TSelf(wxGridBagSizer) pObject, size_t index,
                                     TSizeOut(rowspan, colspan));
TBool wxGridBagSizer_SetItemSpan(TSelf(wxGridBagSizer) pObject, TClass(wxWindow) window,
                                 int rowspan, int colspan);
TBool wxGridBagSizer_SetItemSpanSizer(TSelf(wxGridBagSizer) pObject, TClass(wxSizer) sizer,
                                      int rowspan, int colspan);
TBool wxGridBagSizer_SetItemSpanIndex(TSelf(wxGridBagSizer) pObject, size_t index, int rowspan,
                                      int colspan);
TClass(wxSizerItem)
    wxGridBagSizer_FindItemAtPosition(TSelf(wxGridBagSizer) pObject, int row, int col);
TBool wxGridBagSizer_CheckForIntersection(TSelf(wxGridBagSizer) pObject, TClass(wxGBSizerItem) item,
                                          TClass(wxGBSizerItem) excludeItem);
TBool wxGridBagSizer_CheckForIntersectionPos(TSelf(wxGridBagSizer) pObject, int row, int col,
                                             int rowspan, int colspan,
                                             TClass(wxGBSizerItem) excludeItem);
void wxGridBagSizer_GetEmptyCellSize(TSelf(wxGridBagSizer) pObject, TSizeOut(width, height));
void wxGridBagSizer_SetEmptyCellSize(TSelf(wxGridBagSizer) pObject, int width, int height);

TClassDefExtend(wxGridTableBase, wxObject)

    TClassDefExtend(wxHTTP, wxProtocol)

        TClassDef(wxHashMap)

            TClassDefExtend(wxHelpController, wxHelpControllerBase)

                TClassDefExtend(wxHelpControllerBase, wxObject)

                    TClassDefExtend(wxHelpControllerHelpProvider, wxSimpleHelpProvider)
                        TClass(wxHelpControllerHelpProvider)
                            wxHelpControllerHelpProvider_Create(TClass(wxHelpControllerBase) ctr);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxHelpControllerBase_DisplayContents(TSelf(wxHelpControllerBase) pObject);
TBool wxHelpControllerBase_DisplaySection(TSelf(wxHelpControllerBase) pObject, int sectionNo);
TBool wxHelpControllerBase_KeywordSearch(TSelf(wxHelpControllerBase) pObject, TClass(wxString) k,
                                         int mode);
TClass(wxHelpControllerBase)
    wxHelpControllerHelpProvider_GetHelpController(TSelf(wxHelpControllerHelpProvider) pObject);
void wxHelpControllerHelpProvider_SetHelpController(TSelf(wxHelpControllerHelpProvider) pObject,
                                                    TClass(wxHelpController) helpController);

TClassDefExtend(wxHelpEvent, wxCommandEvent) TClass(wxString)
    wxHelpEvent_GetLink(TSelf(wxHelpEvent) pObject);
TClassOwned(wxPoint) wxHelpEvent_GetPosition(TSelf(wxHelpEvent) pObject);
TClass(wxString) wxHelpEvent_GetTarget(TSelf(wxHelpEvent) pObject);
void wxHelpEvent_SetLink(TSelf(wxHelpEvent) pObject, TClass(wxString) link);
void wxHelpEvent_SetPosition(TSelf(wxHelpEvent) pObject, TPoint(x, y));
void wxHelpEvent_SetTarget(TSelf(wxHelpEvent) pObject, TClass(wxString) target);

TClassDef(wxHelpProvider) void wxHelpProvider_AddHelp(TSelf(wxHelpProvider) pObject,
                                                      TClass(wxWindow) window,
                                                      TClass(wxString) text);
void wxHelpProvider_AddHelpById(TSelf(wxHelpProvider) pObject, int id, TClass(wxString) text);
void wxHelpProvider_Delete(TSelf(wxHelpProvider) pObject);
TSelf(wxHelpProvider) wxHelpProvider_Get();
TClass(wxString) wxHelpProvider_GetHelp(TSelf(wxHelpProvider) pObject, TClass(wxWindow) window);
void wxHelpProvider_RemoveHelp(TSelf(wxHelpProvider) pObject, TClass(wxWindow) window);
TSelf(wxHelpProvider) wxHelpProvider_Set(TSelf(wxHelpProvider) helpProvider);
TBool wxHelpProvider_ShowHelp(TSelf(wxHelpProvider) pObject, TClass(wxWindow) window);

TClassDefExtend(wxHtmlCell, wxObject)

    TClassDefExtend(wxHtmlColourCell, wxHtmlCell)

        TClassDefExtend(wxHtmlContainerCell, wxHtmlCell)

            TClassDefExtend(wxHtmlDCRenderer, wxObject) TClass(wxHtmlDCRenderer)
                wxHtmlDCRenderer_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxHtmlContainerCell_InsertCell(TSelf(wxHtmlContainerCell) pObject, void* cell);
void wxHtmlDCRenderer_Delete(TSelf(wxHtmlDCRenderer) pObject);
void wxHtmlDCRenderer_SetDC(TSelf(wxHtmlDCRenderer) pObject, TClass(wxDC) dc, double pixelScale,
                            double fontScale);
void wxHtmlDCRenderer_SetSize(TSelf(wxHtmlDCRenderer) pObject, int width, int height);
void wxHtmlDCRenderer_SetHtmlText(TSelf(wxHtmlDCRenderer) pObject, TClass(wxString) html,
                                  TClass(wxString) basepath, TBool isdir);
void wxHtmlDCRenderer_SetStandardFonts(TSelf(wxHtmlDCRenderer) pObject, int size,
                                       TClass(wxString) normalFace, TClass(wxString) fixedFace);
int wxHtmlDCRenderer_FindNextPageBreak(TSelf(wxHtmlDCRenderer) pObject, int pos);
void wxHtmlDCRenderer_Render(TSelf(wxHtmlDCRenderer) pObject, int x, int y, int from, int to);
int wxHtmlDCRenderer_GetTotalHeight(TSelf(wxHtmlDCRenderer) pObject);

TClassDefExtend(wxHtmlEasyPrinting, wxObject)

    TClassDefExtend(wxHtmlFilter, wxObject)

        TClassDefExtend(wxHtmlHelpController, wxHelpControllerBase) TBool
    wxHtmlHelpController_AddBook(TSelf(wxHtmlHelpController) pObject, void* book,
                                 int show_wait_msg);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxHtmlHelpController_SetShouldPreventAppExit(TSelf(wxHtmlHelpController) pObject,
                                                  TBool enable);
TClass(wxHtmlHelpController) wxHtmlHelpController_Create(int style, TClass(wxWindow) parentWindow);
void wxHtmlHelpController_Delete(TSelf(wxHtmlHelpController) pObject);
int wxHtmlHelpController_Display(TSelf(wxHtmlHelpController) pObject, void* x);
TBool wxHtmlHelpController_DisplayBlock(TSelf(wxHtmlHelpController) pObject, int blockNo);
TBool wxHtmlHelpController_DisplayContents(TSelf(wxHtmlHelpController) pObject);
int wxHtmlHelpController_DisplayIndex(TSelf(wxHtmlHelpController) pObject);
int wxHtmlHelpController_DisplayNumber(TSelf(wxHtmlHelpController) pObject, int id);
TBool wxHtmlHelpController_DisplaySection(TSelf(wxHtmlHelpController) pObject,
                                          TClass(wxString) section);
TBool wxHtmlHelpController_DisplaySectionNumber(TSelf(wxHtmlHelpController) pObject, int sectionNo);
TClass(wxFrame) wxHtmlHelpController_GetFrame(TSelf(wxHtmlHelpController) pObject);
void* wxHtmlHelpController_GetFrameParameters(TSelf(wxHtmlHelpController) pObject, void* title,
                                              TIntOut width, TIntOut height, TIntOut pos_x,
                                              TIntOut pos_y, TIntOut newFrameEachTime);
TBool wxHtmlHelpController_Initialize(TSelf(wxHtmlHelpController) pObject, TClass(wxString) file);
TBool wxHtmlHelpController_KeywordSearch(TSelf(wxHtmlHelpController) pObject,
                                         TClass(wxString) keyword, int mode);
TBool wxHtmlHelpController_LoadFile(TSelf(wxHtmlHelpController) pObject, TClass(wxString) file);
TBool wxHtmlHelpController_Quit(TSelf(wxHtmlHelpController) pObject);
void wxHtmlHelpController_ReadCustomization(TSelf(wxHtmlHelpController) pObject,
                                            TClass(wxConfigBase) cfg, TClass(wxString) path);
void wxHtmlHelpController_SetFrameParameters(TSelf(wxHtmlHelpController) pObject, void* title,
                                             TSize(width, height), int pos_x, int pos_y,
                                             TBool newFrameEachTime);
void wxHtmlHelpController_SetTempDir(TSelf(wxHtmlHelpController) pObject, TClass(wxString) path);
void wxHtmlHelpController_SetTitleFormat(TSelf(wxHtmlHelpController) pObject, void* format);
void wxHtmlHelpController_SetViewer(TSelf(wxHtmlHelpController) pObject, TClass(wxString) viewer,
                                    int flags);
void wxHtmlHelpController_UseConfig(TSelf(wxHtmlHelpController) pObject,
                                    TClass(wxConfigBase) config, TClass(wxString) rootpath);
void wxHtmlHelpController_WriteCustomization(TSelf(wxHtmlHelpController) pObject,
                                             TClass(wxConfigBase) cfg, TClass(wxString) path);

TClassDefExtend(wxHtmlHelpData, wxObject)

    TClassDefExtend(wxHtmlHelpFrame, wxFrame)

        TClassDefExtend(wxHtmlLinkInfo, wxObject) TClass(wxHtmlLinkInfo) wxHtmlLinkInfo_Create();
TClass(wxHtmlLinkInfo)
    wxHtmlLinkInfo_CreateWithHref(TClass(wxString) href, TClass(wxString) target);
void wxHtmlLinkInfo_Delete(TSelf(wxHtmlLinkInfo) pObject);
TClass(wxString) wxHtmlLinkInfo_GetHref(TSelf(wxHtmlLinkInfo) pObject);
TClass(wxString) wxHtmlLinkInfo_GetTarget(TSelf(wxHtmlLinkInfo) pObject);
TClass(wxMouseEvent) wxHtmlLinkInfo_GetEvent(TSelf(wxHtmlLinkInfo) pObject);
void wxHtmlLinkInfo_SetEvent(TSelf(wxHtmlLinkInfo) pObject, TClass(wxMouseEvent) event);
TClass(wxHtmlCell) wxHtmlLinkInfo_GetHtmlCell(TSelf(wxHtmlLinkInfo) pObject);

TClassDefExtend(wxHtmlParser, wxObject)

    TClassDefExtend(wxHtmlPrintout, wxPrintout)

        TClassDefExtend(wxHtmlTag, wxObject)

            TClassDefExtend(wxHtmlTagHandler, wxObject)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxHtmlTagHandler helper object (include/kwx_helper_hooks.h).
    EXPORT
    void wxHtmlTagHandler_SetOnGetSupportedTags(TSelf(wxHtmlTagHandler) pObject, void* pFunction);
EXPORT void wxHtmlTagHandler_SetOnHandleTag(TSelf(wxHtmlTagHandler) pObject, void* pFunction);

TClassDefExtend(wxHtmlTagsModule, wxModule)
    // ---- Phase 6: override hook for the pair's own base ----
    // FillHandlersTable() is the only virtual of wxHtmlTagsModule's own that the
    // samples override (GetClassInfo is served by kwxObject_SetOnGetClassInfo).
    EXPORT
    void wxHtmlTagsModule_SetOnFillHandlersTable(TSelf(wxHtmlTagsModule) pObject, void* pFunction);

TClassDefExtend(wxHtmlWidgetCell, wxHtmlCell)

    TClassDefExtend(wxHtmlWinParser, wxHtmlParser)

        TClassDefExtend(wxHtmlWinTagHandler, wxHtmlTagHandler)

            TClassDefExtend(wxHtmlWindow, wxScrolledWindow)

                TClassDefExtend(wxIPV4address, wxSockAddress)

                    TClassDefExtend(wxIcon, wxBitmap) void wxIcon_Assign(TSelf(wxIcon) pObject,
                                                                         void* other);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxHtmlContainerCell) wxHtmlWinParser_GetContainer(TSelf(wxHtmlWinParser) pObject);
TClass(wxHtmlWindowInterface) wxHtmlWinParser_GetWindowInterface(TSelf(wxHtmlWinParser) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxString)
    wxHtmlTag_GetParam(TSelf(wxHtmlTag) pObject, TClass(wxString) par, TBool with_quotes);
TBool wxHtmlTag_HasParam(TSelf(wxHtmlTag) pObject, TClass(wxString) par);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxHtmlParser_AddTagHandler(TSelf(wxHtmlParser) pObject, void* handler);
void wxIcon_CopyFromBitmap(TSelf(wxIcon) pObject, TClass(wxBitmap) bmp);
TClass(wxIcon) wxIcon_CreateDefault();
TClass(wxIcon) wxIcon_CreateLoad(TClass(wxString) name, long type, TSize(width, height));
void wxIcon_Delete(TSelf(wxIcon) pObject);
TClass(wxIcon) wxIcon_FromRaw(TSelf(wxIcon) data, TSize(width, height));
TClass(wxIcon) wxIcon_FromXPM(TSelf(wxIcon) data);
TClass(wxIcon) wxIcon_CreateFromXPMData(void* xpm);
TClass(wxIcon) wxIcon_CreateFromXPMString(TString xpm);
int wxIcon_GetDepth(TSelf(wxIcon) pObject);
int wxIcon_GetHeight(TSelf(wxIcon) pObject);
int wxIcon_GetWidth(TSelf(wxIcon) pObject);
TBool wxIcon_IsEqual(TSelf(wxIcon) pObject, TSelf(wxIcon) other);
int wxIcon_Load(TSelf(wxIcon) pObject, TClass(wxString) name, long type, TSize(width, height));
TBool wxIcon_IsOk(TSelf(wxIcon) pObject);

TClassDef(wxIconBundle) void wxIconBundle_AddIcon(TSelf(wxIconBundle) pObject, TClass(wxIcon) icon);
void wxIconBundle_AddIconFromFile(TSelf(wxIconBundle) pObject, TClass(wxString) file, int type);
void wxIconBundle_Assign(TSelf(wxIconBundle) pObject, TClassRef(wxIconBundle) ref);
TClass(wxIconBundle) wxIconBundle_CreateDefault();
TClass(wxIconBundle) wxIconBundle_CreateFromFile(TClass(wxString) file, int type);
TClass(wxIconBundle) wxIconBundle_CreateFromIcon(TClass(wxIcon) icon);
TClass(wxIconBundle) wxIconBundle_CreateFromData(TBytesIn data, size_t size, int bitmap_type);
TClass(wxIconBundle) wxIconBundle_CreateFromBase64(TBytesIn base64, size_t len, int bitmap_type);
void wxIconBundle_Delete(TSelf(wxIconBundle) pObject);
void wxIconBundle_GetIcon(TSelf(wxIconBundle) pObject, TSize(width, height), int flags,
                          TClassRef(wxIcon) ref);
void wxIconBundle_AddIconFromData(TSelf(wxIconBundle) pObject, TBytesIn data, size_t size,
                                  int bitmap_type);
void wxIconBundle_AddIconFromBase64(TSelf(wxIconBundle) pObject, TBytesIn base64, size_t len,
                                    int bitmap_type);

TClassDefExtend(wxIconizeEvent, wxEvent) TClass(wxIconizeEvent)
    wxIconizeEvent_Create(int winid, TBool iconized);
void wxIconizeEvent_Delete(TSelf(wxIconizeEvent) pObject);
TBool wxIconizeEvent_IsIconized(TSelf(wxIconizeEvent) pObject);

TClassDefExtend(wxIdleEvent, wxEvent) TBool wxIdleEvent_MoreRequested(TSelf(wxIdleEvent) pObject);
void wxIdleEvent_RequestMore(TSelf(wxIdleEvent) pObject, TBool needMore);

TClassDefExtend(wxImage, wxObject) TBool wxImage_CanRead(TClass(wxString) name);
void wxImage_ConvertToBitmap(TSelf(wxImage) pObject, TClassRef(wxBitmap) bitmap);
TByteStringLen wxImage_ConvertToByteString(TSelf(wxImage) pObject, int type, TBytesOut data);
TByteStringLen wxImage_ConvertToLazyByteString(TSelf(wxImage) pObject, int type, TBytesOut data);
int wxImage_CountColours(TSelf(wxImage) pObject, int stopafter);
void wxImage_Copy(TSelf(wxImage) pObject, TClassRef(wxImage) image);
TClass(wxImage) wxImage_CreateDefault();
TClass(wxImage) wxImage_CreateFromBitmap(TClass(wxBitmap) bitmap);
// TClass(wxImage) wxImage_CreateFromByteString( TByteString(data,length), int
// type );
TClass(wxImage) wxImage_CreateFromByteString(TSize(width, height), TBytesIn data);
// TClass(wxImage) wxImage_CreateFromLazyByteString(
// TByteStringLazy(data,length), int type );
TClass(wxImage) wxImage_CreateFromLazyByteString(TSize(width, height), TBytesIn data);
TClass(wxImage) wxImage_CreateFromData(TSize(width, height), void* data);
TClass(wxImage) wxImage_CreateFromFile(TClass(wxString) name);
TClass(wxImage) wxImage_CreateFromDataEncoded(TBytesIn data, size_t size, int bitmap_type);
TClass(wxImage) wxImage_CreateFromBase64(TBytesIn base64, size_t len, int bitmap_type);
TClass(wxImage) wxImage_CreateSized(TSize(width, height));
void wxImage_Destroy(TSelf(wxImage) pObject);
TChar wxImage_GetBlue(TSelf(wxImage) pObject, TPoint(x, y));
void* wxImage_GetData(TSelf(wxImage) pObject);
TChar wxImage_GetGreen(TSelf(wxImage) pObject, TPoint(x, y));
int wxImage_GetHeight(TSelf(wxImage) pObject);
TChar wxImage_GetMaskBlue(TSelf(wxImage) pObject);
TChar wxImage_GetMaskGreen(TSelf(wxImage) pObject);
TChar wxImage_GetMaskRed(TSelf(wxImage) pObject);
TChar wxImage_GetRed(TSelf(wxImage) pObject, TPoint(x, y));
void wxImage_GetSubImage(TSelf(wxImage) pObject, TRect(x, y, width, height),
                         TClassRef(wxImage) image);
int wxImage_GetType(TSelf(wxImage) pObject);
void wxImage_SetType(TSelf(wxImage) pObject, int type);
int wxImage_GetWidth(TSelf(wxImage) pObject);
TBool wxImage_HasMask(TSelf(wxImage) pObject);
TClass(wxString) wxImage_GetOption(TSelf(wxImage) pObject, TClass(wxString) name);
int wxImage_GetOptionInt(TSelf(wxImage) pObject, TClass(wxString) name);
TBool wxImage_HasOption(TSelf(wxImage) pObject, TClass(wxString) name);
// wxImage::HSVValue / wxImage::RGBValue are nested value structs with no C equivalent, so both
// conversions cross as plain components: hue/saturation/value are doubles, red/green/blue are
// bytes. HSVtoRGB is what drawing.cpp:1387 uses to build the hue wheel; RGBtoHSV is its inverse.
void wxImage_HSVtoRGB(double hue, double saturation, double value, TDoubleOut red, TDoubleOut green,
                      TDoubleOut blue);
void wxImage_RGBtoHSV(int red, int green, int blue, TDoubleOut hue, TDoubleOut saturation,
                      TDoubleOut value);
void wxImage_Initialize(TSelf(wxImage) pObject, TSize(width, height), TBool clear);
void wxImage_InitializeFromData(TSelf(wxImage) pObject, TSize(width, height), void* data);
TBool wxImage_LoadFile(TSelf(wxImage) pObject, TClass(wxString) name, int type, int index);
TBool wxImage_LoadStream(TSelf(wxImage) pObject, TClass(wxInputStream) name, int type, int index);
void wxImage_Mirror(TSelf(wxImage) pObject, TBoolInt horizontally, TClassRef(wxImage) image);
TBool wxImage_IsOk(TSelf(wxImage) pObject);
// wxImage::Ok() is the historic spelling of IsOk(); both are public in wx 3.3 and a port that
// follows the C++ header should find the name it calls.
TBool wxImage_Ok(TSelf(wxImage) pObject);
void wxImage_Paste(TSelf(wxImage) pObject, TClass(wxImage) image, TPoint(x, y), int alphaBlend);
void wxImage_Replace(TSelf(wxImage) pObject, TColorRGB(r1, g1, b1), TColorRGB(r2, g2, b2));
void wxImage_Rescale(TSelf(wxImage) pObject, TSize(width, height));
void wxImage_RescaleEx(TSelf(wxImage) pObject, TSize(width, height), int quality);
void wxImage_Rotate(TSelf(wxImage) pObject, double angle, TPoint(c_x, c_y), TBoolInt interpolating,
                    void* offset_after_rotation, TClassRef(wxImage) image);
void wxImage_Rotate90(TSelf(wxImage) pObject, TBoolInt clockwise, TClassRef(wxImage) image);
TBool wxImage_SaveFile(TSelf(wxImage) pObject, TClass(wxString) name, int type);
TBool wxImage_SaveStream(TSelf(wxImage) pObject, TClass(wxOutputStream) stream, int type);
void wxImage_ScaleEx(TSelf(wxImage) pObject, TSize(width, height), int quality,
                     TClassRef(wxImage) image);
void wxImage_Scale(TSelf(wxImage) pObject, TSize(width, height), TClassRef(wxImage) image);
void wxImage_SetData(TSelf(wxImage) pObject, void* data, TBool static_data);
void wxImage_SetDataAndSize(TSelf(wxImage) pObject, void* data, TSize(new_width, new_height),
                            TBool static_data);
void wxImage_SetMask(TSelf(wxImage) pObject, int mask);
void wxImage_SetMaskColour(TSelf(wxImage) pObject, TColorRGB(r, g, b));
void wxImage_SetOption(TSelf(wxImage) pObject, TClass(wxString) name, TClass(wxString) value);
void wxImage_SetOptionInt(TSelf(wxImage) pObject, TClass(wxString) name, int value);
void wxImage_SetRGB(TSelf(wxImage) pObject, TPoint(x, y), TColorRGB(r, g, b));

// wxVersionInfo is a value class (wx/versioninfo.h). GetName/GetDescription/GetCopyright
// return `const wxString&` into a member, so they are BORROWED; GetVersionString,
// GetNumericVersionString and ToString return wxString by value and are OWNED.
TClassDef(wxVersionInfo) TClass(wxVersionInfo) wxVersionInfo_Create();
TClass(wxVersionInfo)
    wxVersionInfo_CreateFromVersion(TClass(wxString) name, int major, int minor, int micro,
                                    int revision, TClass(wxString) description,
                                    TClass(wxString) copyright);
void wxVersionInfo_Copy(TSelf(wxVersionInfo) pObject, TClass(wxVersionInfo) other);
void wxVersionInfo_Delete(TSelf(wxVersionInfo) pObject);
TBool wxVersionInfo_AtLeast(TSelf(wxVersionInfo) pObject, int major, int minor, int micro);
TBool wxVersionInfo_IsOk(TSelf(wxVersionInfo) pObject);
TBool wxVersionInfo_HasDescription(TSelf(wxVersionInfo) pObject);
TBool wxVersionInfo_HasCopyright(TSelf(wxVersionInfo) pObject);
TClass(wxString) wxVersionInfo_GetName(TSelf(wxVersionInfo) pObject);
int wxVersionInfo_GetMajor(TSelf(wxVersionInfo) pObject);
int wxVersionInfo_GetMinor(TSelf(wxVersionInfo) pObject);
int wxVersionInfo_GetMicro(TSelf(wxVersionInfo) pObject);
int wxVersionInfo_GetRevision(TSelf(wxVersionInfo) pObject);
TClass(wxString) wxVersionInfo_GetDescription(TSelf(wxVersionInfo) pObject);
TClass(wxString) wxVersionInfo_GetCopyright(TSelf(wxVersionInfo) pObject);
TClassOwned(wxString) wxVersionInfo_GetVersionString(TSelf(wxVersionInfo) pObject);
TClassOwned(wxString) wxVersionInfo_GetNumericVersionString(TSelf(wxVersionInfo) pObject);
TClassOwned(wxString) wxVersionInfo_ToString(TSelf(wxVersionInfo) pObject);

TClassDefExtend(wxImageHandler, wxObject) TClass(wxString)
    wxImageHandler_GetName(TSelf(wxImageHandler) pObject);
void wxImageHandler_SetName(TSelf(wxImageHandler) pObject, TClass(wxString) name);
TClass(wxString) wxImageHandler_GetExtension(TSelf(wxImageHandler) pObject);
void wxImageHandler_SetExtension(TSelf(wxImageHandler) pObject, TClass(wxString) ext);
TClass(wxString) wxImageHandler_GetMimeType(TSelf(wxImageHandler) pObject);
void wxImageHandler_SetMimeType(TSelf(wxImageHandler) pObject, TClass(wxString) mime);
int wxImageHandler_GetType(TSelf(wxImageHandler) pObject);
void wxImageHandler_SetType(TSelf(wxImageHandler) pObject, int type);
int wxImageHandler_GetImageCount(TSelf(wxImageHandler) pObject, TClass(wxInputStream) stream);
TBool wxImageHandler_CanReadStream(TSelf(wxImageHandler) pObject, TClass(wxInputStream) stream);
TBool wxImageHandler_CanReadFile(TSelf(wxImageHandler) pObject, TClass(wxString) name);
TBool wxImageHandler_LoadFile(TSelf(wxImageHandler) pObject, TClass(wxImage) image,
                              TClass(wxInputStream) stream, TBool verbose, int index);
TBool wxImageHandler_SaveFile(TSelf(wxImageHandler) pObject, TClass(wxImage) image,
                              TClass(wxOutputStream) stream, TBool verbose);

// Concrete image handler factories. The handler classes only exist when their
// wxWidgets feature is compiled in, but these declarations must stay unguarded:
// kwxgen skips preprocessor lines and every binding has to see the symbols. The
// implementations return nullptr when the format is not available.
TClassDefExtend(wxPNGHandler, wxImageHandler) TClass(wxImageHandler) wxPNGHandler_Create();
TClassOwned(wxVersionInfo) wxPNGHandler_GetLibraryVersionInfo();
TClassDefExtend(wxJPEGHandler, wxImageHandler) TClass(wxImageHandler) wxJPEGHandler_Create();
TClassOwned(wxVersionInfo) wxJPEGHandler_GetLibraryVersionInfo();
TClassDefExtend(wxGIFHandler, wxImageHandler) TClass(wxImageHandler) wxGIFHandler_Create();

TClassDefExtend(wxTIFFHandler, wxImageHandler) TClass(wxImageHandler) wxTIFFHandler_Create();
TClassOwned(wxVersionInfo) wxTIFFHandler_GetLibraryVersionInfo();

TClassDefExtend(wxWEBPHandler, wxImageHandler) TClass(wxImageHandler) wxWEBPHandler_Create();
TClassOwned(wxVersionInfo) wxWEBPHandler_GetLibraryVersionInfo();

TClassDefExtend(wxImageList, wxObject) int wxImageList_AddBitmap(TSelf(wxImageList) pObject,
                                                                 TClass(wxBitmap) bitmap,
                                                                 TClass(wxBitmap) mask);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxImageList_Add(TSelf(wxImageList) pObject, TClass(wxBitmap) bitmap, TClass(wxBitmap) mask);
int wxImageList_AddIcon(TSelf(wxImageList) pObject, TClass(wxIcon) icon);
int wxImageList_AddMasked(TSelf(wxImageList) pObject, TClass(wxBitmap) bitmap,
                          TClass(wxColour) maskColour);
TClass(wxImageList) wxImageList_Create(TSize(width, height), TBoolInt mask, int initialCount);
void wxImageList_Delete(TSelf(wxImageList) pObject);
TBool wxImageList_Draw(TSelf(wxImageList) pObject, int index, TClass(wxDC) dc, TPoint(x, y),
                       int flags, TBool solidBackground);
int wxImageList_GetImageCount(TSelf(wxImageList) pObject);
void wxImageList_GetSize(TSelf(wxImageList) pObject, int index, TSizeOut(width, height));
TBool wxImageList_Remove(TSelf(wxImageList) pObject, int index);
TBool wxImageList_RemoveAll(TSelf(wxImageList) pObject);
TBool wxImageList_Replace(TSelf(wxImageList) pObject, int index, TClass(wxBitmap) bitmap,
                          TClass(wxBitmap) mask);
TBool wxImageList_ReplaceIcon(TSelf(wxImageList) pObject, int index, TClass(wxIcon) icon);

TClassDefExtend(wxInfoBar, wxControl) TClass(wxInfoBar)
    wxInfoBar_Create(TClass(wxWindow) parent, int id);
TClass(wxInfoBar) wxInfoBar_CreateEx(TClass(wxWindow) parent, int id, int style);
void wxInfoBar_AddButton(TSelf(wxInfoBar) self, int btnid, TClass(wxString) label);
void wxInfoBar_Dismiss(TSelf(wxInfoBar) self);
size_t wxInfoBar_GetButtonCount(TSelf(wxInfoBar) self);
int wxInfoBar_GetButtonId(TSelf(wxInfoBar) self, int idx);
int wxInfoBar_GetEffectDuration(TSelf(wxInfoBar) self);
int wxInfoBar_GetShowEffect(TSelf(wxInfoBar) self);
int wxInfoBar_GetHideEffect(TSelf(wxInfoBar) self);
TBool wxInfoBar_HasFlag(TSelf(wxInfoBar) self, int flag);
void wxInfoBar_RemoveButton(TSelf(wxInfoBar) self, int btnid);
void wxInfoBar_SetEffectDuration(TSelf(wxInfoBar) self, int duration);
void wxInfoBar_SetShowHideEffects(TSelf(wxInfoBar) self, int showEffect, int hideEffect);
void wxInfoBar_ShowMessage(TSelf(wxInfoBar) self, TClass(wxString) msg, int flags);
void wxInfoBar_ShowCheckBox(TSelf(wxInfoBar) pObject, TClass(wxString) checkBoxText, TBool checked);
TBool wxInfoBar_IsCheckBoxChecked(TSelf(wxInfoBar) pObject);
void wxInfoBar_ShowMessageFor(TSelf(wxInfoBar) pObject, TClass(wxString) msg, int timeoutInSeconds,
                              int flags);
void wxInfoBar_RemoveAllButtons(TSelf(wxInfoBar) pObject);
void wxInfoBar_ShowCloseButton(TSelf(wxInfoBar) pObject, int show);

TClassDefExtend(wxInitDialogEvent, wxEvent) TClass(wxInitDialogEvent)
    wxInitDialogEvent_Create(int id);
void wxInitDialogEvent_Delete(TSelf(wxInitDialogEvent) pObject);

TClassDefExtend(wxInputStream,
                wxStreamBase) void wxInputStream_Delete(TSelf(wxInputStream) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxInputStream_TellI(TSelf(wxInputStream) pObject);
TBool wxInputStream_Eof(TSelf(wxInputStream) pObject);
TChar wxInputStream_GetC(TSelf(wxInputStream) pObject);
int wxInputStream_LastRead(TSelf(wxInputStream) pObject);
TChar wxInputStream_Peek(TSelf(wxInputStream) pObject);
void wxInputStream_Read(TSelf(wxInputStream) pObject, void* buffer, int size);
int wxInputStream_SeekI(TSelf(wxInputStream) pObject, int pos, int mode);
int wxInputStream_Tell(TSelf(wxInputStream) pObject);
int wxInputStream_UngetBuffer(TSelf(wxInputStream) pObject, void* buffer, int size);
int wxInputStream_Ungetch(TSelf(wxInputStream) pObject, TChar character);

/* wxItemContainer (mixin — works with wxListBox, wxChoice, wxComboBox, wxCheckListBox, etc.) */
TClassDef(wxItemContainer) unsigned int wxItemContainer_GetCount(TClass(wxItemContainer) self);
TBool wxItemContainer_IsEmpty(TClass(wxItemContainer) self);
TClass(wxString) wxItemContainer_GetString(TClass(wxItemContainer) self, unsigned int n);
void wxItemContainer_SetString(TClass(wxItemContainer) self, unsigned int n, TClass(wxString) s);
int wxItemContainer_FindString(TClass(wxItemContainer) self, TClass(wxString) s,
                               TBool caseSensitive);
void wxItemContainer_SetSelection(TClass(wxItemContainer) self, int n);
int wxItemContainer_GetSelection(TClass(wxItemContainer) self);
TBool wxItemContainer_SetStringSelection(TClass(wxItemContainer) self, TClass(wxString) s);
TClass(wxString) wxItemContainer_GetStringSelection(TClass(wxItemContainer) self);
void wxItemContainer_Select(TClass(wxItemContainer) self, int n);
int wxItemContainer_Append(TClass(wxItemContainer) self, TClass(wxString) item);
int wxItemContainer_AppendItems(TClass(wxItemContainer) self, int count, void* items);
// Bulk append with a parallel client-data array: `data` points to `count` void* entries that
// stay owned by the caller (wxItemContainer::Append(items, void**)).
int wxItemContainer_AppendItemsWithData(TClass(wxItemContainer) self, int count, void* items,
                                        void* data);
// Bulk append with a parallel client-object array: `clientObjects` points to `count`
// wxClientData* entries, and the control takes ownership of each object
// (wxItemContainer::Append(items, wxClientData**)).
int wxItemContainer_AppendItemsWithClientObject(TClass(wxItemContainer) self, int count,
                                                void* items, void* clientObjects);
int wxItemContainer_Insert(TClass(wxItemContainer) self, TClass(wxString) item, unsigned int pos);
int wxItemContainer_InsertItems(TClass(wxItemContainer) self, int count, void* items,
                                unsigned int pos);
// Explicit string-array entry points, declared with TArrayString so a backend can marshal
// its native string array instead of a caller-built char** table.
void wxItemContainer_InsertStrings(TClass(wxItemContainer) self, TArrayString(count, items),
                                   unsigned int pos);
void wxItemContainer_Set(TClass(wxItemContainer) self, int count, void* items);
void wxItemContainer_SetStrings(TClass(wxItemContainer) self, TArrayString(count, items));
void wxItemContainer_Clear(TClass(wxItemContainer) self);
void wxItemContainer_Delete(TClass(wxItemContainer) self, unsigned int pos);
TBool wxItemContainer_IsSorted(TClass(wxItemContainer) self);
void wxItemContainer_SetClientData(TClass(wxItemContainer) self, unsigned int n, void* clientData);
void* wxItemContainer_GetClientData(TClass(wxItemContainer) self, unsigned int n);
TBool wxItemContainer_HasClientData(TClass(wxItemContainer) self);

TClassDefExtend(wxJoystick, wxObject) TClass(wxJoystick) wxJoystick_Create(int joystick);
void wxJoystick_Delete(TSelf(wxJoystick) pObject);
int wxJoystick_GetButtonState(TSelf(wxJoystick) pObject);
int wxJoystick_GetManufacturerId(TSelf(wxJoystick) pObject);
int wxJoystick_GetMaxAxes(TSelf(wxJoystick) pObject);
int wxJoystick_GetMaxButtons(TSelf(wxJoystick) pObject);
int wxJoystick_GetMovementThreshold(TSelf(wxJoystick) pObject);
int wxJoystick_GetNumberAxes(TSelf(wxJoystick) pObject);
int wxJoystick_GetNumberButtons(TSelf(wxJoystick) pObject);
int wxJoystick_GetNumberJoysticks(TSelf(wxJoystick) pObject);
int wxJoystick_GetPOVCTSPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetPOVPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetPollingMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetPollingMin(TSelf(wxJoystick) pObject);
TClassOwned(wxPoint) wxJoystick_GetPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetProductId(TSelf(wxJoystick) pObject);
TClass(wxString) wxJoystick_GetProductName(TSelf(wxJoystick) pObject);
int wxJoystick_GetRudderMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetRudderMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetRudderPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetUMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetUMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetUPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetVMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetVMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetVPosition(TSelf(wxJoystick) pObject);
int wxJoystick_GetXMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetXMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetYMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetYMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetZMax(TSelf(wxJoystick) pObject);
int wxJoystick_GetZMin(TSelf(wxJoystick) pObject);
int wxJoystick_GetZPosition(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasPOV(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasPOV4Dir(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasPOVCTS(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasRudder(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasU(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasV(TSelf(wxJoystick) pObject);
TBool wxJoystick_HasZ(TSelf(wxJoystick) pObject);
TBool wxJoystick_IsOk(TSelf(wxJoystick) pObject);
int wxJoystick_ReleaseCapture(TSelf(wxJoystick) pObject);
int wxJoystick_SetCapture(TSelf(wxJoystick) pObject, TClass(wxWindow) win, int pollingFreq);
void wxJoystick_SetMovementThreshold(TSelf(wxJoystick) pObject, int threshold);

TClassDefExtend(wxJoystickEvent, wxEvent) TBool
    wxJoystickEvent_ButtonDown(TSelf(wxJoystickEvent) pObject, int but);
TBool wxJoystickEvent_ButtonIsDown(TSelf(wxJoystickEvent) pObject, int but);
TBool wxJoystickEvent_ButtonUp(TSelf(wxJoystickEvent) pObject, int but);
int wxJoystickEvent_GetButtonChange(TSelf(wxJoystickEvent) pObject);
int wxJoystickEvent_GetButtonState(TSelf(wxJoystickEvent) pObject);
int wxJoystickEvent_GetJoystick(TSelf(wxJoystickEvent) pObject);
TClassOwned(wxPoint) wxJoystickEvent_GetPosition(TSelf(wxJoystickEvent) pObject);
int wxJoystickEvent_GetZPosition(TSelf(wxJoystickEvent) pObject);
TBool wxJoystickEvent_IsButton(TSelf(wxJoystickEvent) pObject);
TBool wxJoystickEvent_IsMove(TSelf(wxJoystickEvent) pObject);
TBool wxJoystickEvent_IsZMove(TSelf(wxJoystickEvent) pObject);
void wxJoystickEvent_SetButtonChange(TSelf(wxJoystickEvent) pObject, int change);
void wxJoystickEvent_SetButtonState(TSelf(wxJoystickEvent) pObject, int state);
void wxJoystickEvent_SetJoystick(TSelf(wxJoystickEvent) pObject, int stick);
void wxJoystickEvent_SetPosition(TSelf(wxJoystickEvent) pObject, TPoint(x, y));
void wxJoystickEvent_SetZPosition(TSelf(wxJoystickEvent) pObject, int zPos);

TClassDefExtend(wxKeyEvent, wxEvent) TBool wxKeyEvent_AltDown(TSelf(wxKeyEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TUInt32 wxKeyEvent_GetRawKeyCode(TSelf(wxKeyEvent) pObject);
TUInt32 wxKeyEvent_GetRawKeyFlags(TSelf(wxKeyEvent) pObject);
int wxKeyEvent_GetUnicodeChar(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_IsAutoRepeat(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_IsKeyInCategory(TSelf(wxKeyEvent) pObject, int category);
TBool wxKeyEvent_ControlDown(TSelf(wxKeyEvent) pObject);
int wxKeyEvent_GetKeyCode(TSelf(wxKeyEvent) pObject);
TClassOwned(wxPoint) wxKeyEvent_GetPosition(TSelf(wxKeyEvent) pObject);
int wxKeyEvent_GetX(TSelf(wxKeyEvent) pObject);
int wxKeyEvent_GetY(TSelf(wxKeyEvent) pObject);
int wxKeyEvent_GetModifiers(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_HasModifiers(TSelf(wxKeyEvent) pObject);
TBool wxKeyEvent_MetaDown(TSelf(wxKeyEvent) pObject);
void wxKeyEvent_SetKeyCode(TSelf(wxKeyEvent) pObject, int code);
TBool wxKeyEvent_ShiftDown(TSelf(wxKeyEvent) pObject);

TClassDefExtend(wxLayoutAlgorithm, wxObject) TClass(wxLayoutAlgorithm) wxLayoutAlgorithm_Create();
void wxLayoutAlgorithm_Delete(TSelf(wxLayoutAlgorithm) pObject);
TBool wxLayoutAlgorithm_LayoutFrame(TSelf(wxLayoutAlgorithm) pObject, TClass(wxFrame) frame,
                                    void* mainWindow);
TBool wxLayoutAlgorithm_LayoutMDIFrame(TSelf(wxLayoutAlgorithm) pObject, TClass(wxFrame) frame,
                                       TRect(x, y, width, height), int use);
TBool wxLayoutAlgorithm_LayoutWindow(TSelf(wxLayoutAlgorithm) pObject, TClass(wxFrame) frame,
                                     void* mainWindow);

TClassDefExtend(wxList, wxObject)

    TClassDefExtend(wxListBox, wxControl) void wxListBox_Append(TSelf(wxListBox) pObject,
                                                                TClass(wxString) item);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxOwnerDrawn) wxListBox_GetItem(TSelf(wxListBox) pObject, size_t n);
TBool wxListBox_SetFont(TSelf(wxListBox) pObject, TClass(wxFont) font);
void wxListBox_AppendData(TSelf(wxListBox) pObject, TClass(wxString) item, void* data);
void wxListBox_Clear(TSelf(wxListBox) pObject);
TClass(wxListBox) wxListBox_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                                   TArrayString(n, str), int style);
void wxListBox_Delete(TSelf(wxListBox) pObject, int index);
int wxListBox_FindString(TSelf(wxListBox) pObject, TClass(wxString) str);
TClass(wxClientData) wxListBox_GetClientData(TSelf(wxListBox) pObject, int index);
int wxListBox_GetCount(TSelf(wxListBox) pObject);
int wxListBox_GetSelection(TSelf(wxListBox) pObject);
int wxListBox_GetSelections(TSelf(wxListBox) pObject, TIntArrayOut aSelections, int allocated);
TClass(wxString) wxListBox_GetString(TSelf(wxListBox) pObject, int index);
void wxListBox_InsertItems(TSelf(wxListBox) pObject, void* items, int pos, int count);
TBool wxListBox_IsSelected(TSelf(wxListBox) pObject, int index);
void wxListBox_SetClientData(TSelf(wxListBox) pObject, int index, TClass(wxClientData) clientData);
void wxListBox_SetFirstItem(TSelf(wxListBox) pObject, int index);
void wxListBox_SetSelection(TSelf(wxListBox) pObject, int index, TBoolInt select);
void wxListBox_SetString(TSelf(wxListBox) pObject, int index, TClass(wxString) str);
void wxListBox_SetStringSelection(TSelf(wxListBox) pObject, TClass(wxString) str, TBool sel);
void wxListBox_EnsureVisible(TSelf(wxListBox) pObject, int index);
int wxListBox_HitTest(TSelf(wxListBox) pObject, TPoint(x, y));
int wxListBox_GetTopItem(TSelf(wxListBox) pObject);
int wxListBox_GetCountPerPage(TSelf(wxListBox) pObject);

// wxWidgets gives wxListBox neither Sort() nor SetStrings(), yet a port that toggles sorting
// or replaces the whole list at runtime needs both.  Sort reorders the live control; Set and
// SetStrings replace every item (wxLB_SORT is a creation-time style only).
void wxListBox_Sort(TSelf(wxListBox) pObject);
void wxListBox_SetStrings(TSelf(wxListBox) pObject, TClass(wxArrayString) strings);
void wxListBox_Set(TSelf(wxListBox) pObject, TClass(wxArrayString) items);

TClassDefExtend(wxListCtrl, wxControl) TBool
    wxListCtrl_Arrange(TSelf(wxListCtrl) pObject, int flag);
void wxListCtrl_ClearAll(TSelf(wxListCtrl) pObject);
TClass(wxListCtrl)
    wxListCtrl_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
TBool wxListCtrl_DeleteAllColumns(TSelf(wxListCtrl) pObject);
TBool wxListCtrl_DeleteAllItems(TSelf(wxListCtrl) pObject);
TBool wxListCtrl_DeleteColumn(TSelf(wxListCtrl) pObject, int col);
TBool wxListCtrl_DeleteItem(TSelf(wxListCtrl) pObject, int item);
void wxListCtrl_EditLabel(TSelf(wxListCtrl) pObject, int item);
TBool wxListCtrl_EndEditLabel(TSelf(wxListCtrl) pObject, int cancel);
TBool wxListCtrl_EnsureVisible(TSelf(wxListCtrl) pObject, int item);
int wxListCtrl_FindItem(TSelf(wxListCtrl) pObject, int start, TClass(wxString) str, TBool partial);
int wxListCtrl_FindItemByData(TSelf(wxListCtrl) pObject, int start, int data);
int wxListCtrl_FindItemByPosition(TSelf(wxListCtrl) pObject, int start, TPoint(x, y),
                                  int direction);
TBool wxListCtrl_GetColumn(TSelf(wxListCtrl) pObject, int col, TClass(wxListItem) item);
int wxListCtrl_GetColumnCount(TSelf(wxListCtrl) pObject);
int wxListCtrl_GetColumnWidth(TSelf(wxListCtrl) pObject, int col);
int wxListCtrl_GetCountPerPage(TSelf(wxListCtrl) pObject);
TClass(wxTextCtrl) wxListCtrl_GetEditControl(TSelf(wxListCtrl) pObject);
TClass(wxImageList) wxListCtrl_GetImageList(TSelf(wxListCtrl) pObject, int which);
TBool wxListCtrl_GetItem(TSelf(wxListCtrl) pObject, TClass(wxListItem) info);
int wxListCtrl_GetItemCount(TSelf(wxListCtrl) pObject);
int wxListCtrl_GetItemData(TSelf(wxListCtrl) pObject, int item);
TClassOwned(wxFont) wxListCtrl_GetItemFont(TSelf(wxListCtrl) pObject, long item);
TClassOwned(wxPoint) wxListCtrl_GetItemPosition(TSelf(wxListCtrl) pObject, int item);
TClassOwned(wxRect) wxListCtrl_GetItemRect(TSelf(wxListCtrl) pObject, int item, int code);
TClassOwned(wxSize) wxListCtrl_GetItemSpacing(TSelf(wxListCtrl) pObject, TBool isSmall);
int wxListCtrl_GetItemState(TSelf(wxListCtrl) pObject, int item, int stateMask);
TClass(wxString) wxListCtrl_GetItemText(TSelf(wxListCtrl) pObject, int item, int col);
int wxListCtrl_GetNextItem(TSelf(wxListCtrl) pObject, int item, int geometry, int state);
int wxListCtrl_GetSelectedItemCount(TSelf(wxListCtrl) pObject);
void wxListCtrl_GetTextColour(TSelf(wxListCtrl) pObject, TClassRef(wxColour) ref);
int wxListCtrl_GetTopItem(TSelf(wxListCtrl) pObject);
int wxListCtrl_HitTest(TSelf(wxListCtrl) pObject, TPoint(x, y), void* flags, TLongOut pSubItem);
int wxListCtrl_InsertColumn(TSelf(wxListCtrl) pObject, int col, TClass(wxString) heading,
                            int format, int width);
int wxListCtrl_InsertColumnFromInfo(TSelf(wxListCtrl) pObject, int col, TClass(wxListItem) info);
int wxListCtrl_InsertItem(TSelf(wxListCtrl) pObject, TClass(wxListItem) info);
int wxListCtrl_InsertItemWithData(TSelf(wxListCtrl) pObject, int index, TClass(wxString) label);
int wxListCtrl_InsertItemWithImage(TSelf(wxListCtrl) pObject, int index, int imageIndex);
int wxListCtrl_InsertItemWithLabel(TSelf(wxListCtrl) pObject, int index, TClass(wxString) label,
                                   int imageIndex);
TBool wxListCtrl_IsVirtual(TSelf(wxListCtrl) pObject);
void wxListCtrl_RefreshItem(TSelf(wxListCtrl) pObject, long item);
TBool wxListCtrl_ScrollList(TSelf(wxListCtrl) pObject, TVector(dx, dy));
TBool wxListCtrl_SetBackgroundColour(TSelf(wxListCtrl) pObject, TClass(wxColour) col);
TBool wxListCtrl_SetColumn(TSelf(wxListCtrl) pObject, int col, TClass(wxListItem) item);
TBool wxListCtrl_SetColumnWidth(TSelf(wxListCtrl) pObject, int col, int width);
int wxListCtrl_SetForegroundColour(TSelf(wxListCtrl) pObject, TClass(wxColour) col);
void wxListCtrl_SetImageList(TSelf(wxListCtrl) pObject, TClass(wxImageList) imageList, int which);
TBool wxListCtrl_SetItem(TSelf(wxListCtrl) pObject, int index, int col, TClass(wxString) label,
                         int imageId);
TBool wxListCtrl_SetItemData(TSelf(wxListCtrl) pObject, int item, int data);
TBool wxListCtrl_SetItemFromInfo(TSelf(wxListCtrl) pObject, TClass(wxListItem) info);
TBool wxListCtrl_SetItemImage(TSelf(wxListCtrl) pObject, int item, int image, int selImage);
TBool wxListCtrl_SetItemPosition(TSelf(wxListCtrl) pObject, int item, TPoint(x, y));
TBool wxListCtrl_SetItemState(TSelf(wxListCtrl) pObject, int item, int state, int stateMask);
void wxListCtrl_SetItemText(TSelf(wxListCtrl) pObject, int item, TClass(wxString) str);
void wxListCtrl_SetSingleStyle(TSelf(wxListCtrl) pObject, int style, TBool add);
void wxListCtrl_SetTextColour(TSelf(wxListCtrl) pObject, TClass(wxColour) col);
void wxListCtrl_SetWindowStyleFlag(TSelf(wxListCtrl) pObject, int style);
TBool wxListCtrl_SortItems(TSelf(wxListCtrl) pObject, void* compareFunc, void* obj);
TBool wxListCtrl_GetSubItemRect(TSelf(wxListCtrl) pObject, long item, long subItem,
                                TRectOut(x, y, width, height), int code);
void wxListCtrl_GetViewRect(TSelf(wxListCtrl) pObject, TRectOut(x, y, width, height));
TBool wxListCtrl_HasCheckBoxes(TSelf(wxListCtrl) pObject);
TBool wxListCtrl_EnableCheckBoxes(TSelf(wxListCtrl) pObject, TBool enable);
TBool wxListCtrl_IsItemChecked(TSelf(wxListCtrl) pObject, long item);
void wxListCtrl_CheckItem(TSelf(wxListCtrl) pObject, long item, TBool check);
void wxListCtrl_ShowSortIndicator(TSelf(wxListCtrl) pObject, int col, TBool ascending);
int wxListCtrl_GetSortIndicator(TSelf(wxListCtrl) pObject);
TBool wxListCtrl_IsAscendingSortIndicator(TSelf(wxListCtrl) pObject);
TBool wxListCtrl_IsVisible(TSelf(wxListCtrl) pObject, long item);
void wxListCtrl_SetItemCount(TSelf(wxListCtrl) pObject, long count);
TBool wxListCtrl_SetHeaderAttr(TSelf(wxListCtrl) pObject, TClass(wxItemAttr) attr);

TClassDefExtend(wxListEvent, wxNotifyEvent) TBool wxListEvent_Cancelled(TSelf(wxListEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxListEvent_GetKeyCode(TSelf(wxListEvent) pObject);
TBool wxListEvent_IsEditCancelled(TSelf(wxListEvent) pObject);
int wxListEvent_GetCode(TSelf(wxListEvent) pObject);
int wxListEvent_GetColumn(TSelf(wxListEvent) pObject);
uintptr_t wxListEvent_GetData(TSelf(wxListEvent) pObject);
int wxListEvent_GetImage(TSelf(wxListEvent) pObject);
int wxListEvent_GetIndex(TSelf(wxListEvent) pObject);
void wxListEvent_GetItem(TSelf(wxListEvent) pObject, TClassRef(wxListItem) ref);
TClass(wxString) wxListEvent_GetLabel(TSelf(wxListEvent) pObject);
int wxListEvent_GetMask(TSelf(wxListEvent) pObject);
/*
int        wxListEvent_GetOldIndex( TSelf(wxListEvent) pObject );
int        wxListEvent_GetOldItem( TSelf(wxListEvent) pObject );
*/
TClassOwned(wxPoint) wxListEvent_GetPoint(TSelf(wxListEvent) pObject);
TClass(wxString) wxListEvent_GetText(TSelf(wxListEvent) pObject);

TClassDefExtend(wxListItem, wxObject) void wxListItem_Clear(TSelf(wxListItem) pObject);
void wxListItem_ClearAttributes(TSelf(wxListItem) pObject);
TClass(wxListItem) wxListItem_Create();
void wxListItem_Delete(TSelf(wxListItem) pObject);
int wxListItem_GetAlign(TSelf(wxListItem) pObject);
void* wxListItem_GetAttributes(TSelf(wxListItem) pObject);
void wxListItem_GetBackgroundColour(TSelf(wxListItem) pObject, TClassRef(wxColour) ref);
int wxListItem_GetColumn(TSelf(wxListItem) pObject);
int wxListItem_GetData(TSelf(wxListItem) pObject);
void wxListItem_GetFont(TSelf(wxListItem) pObject, TClassRef(wxFont) ref);
int wxListItem_GetId(TSelf(wxListItem) pObject);
int wxListItem_GetImage(TSelf(wxListItem) pObject);
int wxListItem_GetMask(TSelf(wxListItem) pObject);
int wxListItem_GetState(TSelf(wxListItem) pObject);
TClass(wxString) wxListItem_GetText(TSelf(wxListItem) pObject);
void wxListItem_GetTextColour(TSelf(wxListItem) pObject, TClassRef(wxColour) ref);
int wxListItem_GetWidth(TSelf(wxListItem) pObject);
TBool wxListItem_HasAttributes(TSelf(wxListItem) pObject);
void wxListItem_SetAlign(TSelf(wxListItem) pObject, int align);
void wxListItem_SetBackgroundColour(TSelf(wxListItem) pObject, TClass(wxColour) colBack);
void wxListItem_SetColumn(TSelf(wxListItem) pObject, int col);
void wxListItem_SetData(TSelf(wxListItem) pObject, int data);
void wxListItem_SetDataPointer(TSelf(wxListItem) pObject, void* data);
void wxListItem_SetFont(TSelf(wxListItem) pObject, TClass(wxFont) font);
void wxListItem_SetId(TSelf(wxListItem) pObject, int id);
void wxListItem_SetImage(TSelf(wxListItem) pObject, int image);
void wxListItem_SetMask(TSelf(wxListItem) pObject, int mask);
void wxListItem_SetState(TSelf(wxListItem) pObject, int state);
void wxListItem_SetStateMask(TSelf(wxListItem) pObject, int stateMask);
void wxListItem_SetText(TSelf(wxListItem) pObject, TClass(wxString) text);
void wxListItem_SetTextColour(TSelf(wxListItem) pObject, TClass(wxColour) colText);
void wxListItem_SetWidth(TSelf(wxListItem) pObject, int width);

TClassDefExtend(wxListView, wxListCtrl) TClass(wxListView)
    wxListView_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
void wxListView_ClearColumnImage(TSelf(wxListView) self, int col);
void wxListView_Focus(TSelf(wxListView) self, long index);
long wxListView_GetFirstSelected(TSelf(wxListView) self);
long wxListView_GetFocusedItem(TSelf(wxListView) self);
long wxListView_GetNextSelected(TSelf(wxListView) self, long item);
TBool wxListView_IsSelected(TSelf(wxListView) self, long index);
void wxListView_Select(TSelf(wxListView) self, long index, TBool select);
void wxListView_SetColumnImage(TSelf(wxListView) self, int col, int image);

TClassDef(wxLocale) int wxLocale_AddCatalog(TSelf(wxLocale) pObject, TClass(wxString) szDomain,
                                            int msgIdLanguage);
void wxLocale_AddCatalogLookupPathPrefix(TSelf(wxLocale) pObject, TClass(wxString) prefix);
TClass(wxLocale) wxLocale_Create(int name, int flags);
void wxLocale_Delete(TSelf(wxLocale) pObject);
TClass(wxLocale) wxLocale_GetLocale(TSelf(wxLocale) pObject);
TClass(wxString) wxLocale_GetName(TSelf(wxLocale) pObject);
TString wxLocale_GetString(TSelf(wxLocale) pObject, TClass(wxString) szOrigString,
                           TClass(wxString) szDomain);
TBool wxLocale_IsLoaded(TSelf(wxLocale) pObject, TClass(wxString) szDomain);
TBool wxLocale_IsOk(TSelf(wxLocale) pObject);

TClassDef(wxNumberFormatter) TString wxNumberFormatter_GetDecimalSeparator();
TString wxNumberFormatter_GetThousandsSeparator();
TString wxNumberFormatter_ToStringDouble(double value, int precision, int style);
TString wxNumberFormatter_ToStringLongLong(TInt64 value, int style);

TClassDef(wxUILocale) TString wxUILocale_GetInfo(int index, int category);
TBool wxUILocale_IsSet();
TBool wxUILocale_UseDefault();

TClassDef(wxLog)

    TClassDefExtend(wxLogChain, wxLog) TClass(wxLogChain) wxLogChain_Create(TClass(wxLog) logger);
void wxLogChain_Delete(TSelf(wxLogChain) pObject);
TClass(wxLog) wxLogChain_GetOldLog(TSelf(wxLogChain) pObject);
TBool wxLogChain_IsPassingMessages(TSelf(wxLogChain) pObject);
void wxLogChain_PassMessages(TSelf(wxLogChain) pObject, TBool bDoPass);
void wxLogChain_SetLog(TSelf(wxLogChain) pObject, TClass(wxLog) logger);

TClassDefExtend(wxLogGui, wxLog)

    TClassDefExtend(wxLogNull, wxLog)

        TClassDefExtend(wxLogStderr, wxLog)

            TClassDefExtend(wxLogStream, wxLog)

                TClassDefExtend(wxLogTextCtrl, wxLog)

                    TClassDefExtend(wxLogWindow, wxLogInterposer)

                        TClassDefExtend(wxMDIChildFrame, wxFrame) void wxMDIChildFrame_Activate(
                            TSelf(wxMDIChildFrame) pObject);
TClass(wxMDIChildFrame)
    wxMDIChildFrame_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                           TRect(left, top, width, height), int style);
TClass(wxMDIParentFrame) wxMDIChildFrame_GetMDIParent(TSelf(wxMDIChildFrame) pObject);

TClassDefExtend(wxMDIClientWindow, wxWindow)

    TClassDefExtend(wxMDIParentFrame,
                    wxFrame) void wxMDIParentFrame_ActivateNext(TSelf(wxMDIParentFrame) pObject);
void wxMDIParentFrame_ActivatePrevious(TSelf(wxMDIParentFrame) pObject);
void wxMDIParentFrame_ArrangeIcons(TSelf(wxMDIParentFrame) pObject);
void wxMDIParentFrame_Cascade(TSelf(wxMDIParentFrame) pObject);
TClass(wxMDIParentFrame)
    wxMDIParentFrame_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                            TRect(left, top, width, height), int style);
TClass(wxMDIChildFrame) wxMDIParentFrame_GetActiveChild(TSelf(wxMDIParentFrame) pObject);
TClass(wxMDIClientWindow) wxMDIParentFrame_GetClientWindow(TSelf(wxMDIParentFrame) pObject);
TClass(wxMenu) wxMDIParentFrame_GetWindowMenu(TSelf(wxMDIParentFrame) pObject);
TClass(wxMDIClientWindow) wxMDIParentFrame_OnCreateClient(TSelf(wxMDIParentFrame) pObject);
void wxMDIParentFrame_SetWindowMenu(TSelf(wxMDIParentFrame) pObject, TClass(wxMenu) menu);
void wxMDIParentFrame_Tile(TSelf(wxMDIParentFrame) pObject, int orient);

TClassDefExtend(wxMask, wxObject) TClass(wxMask) wxMask_Create(TClass(wxBitmap) bitmap);
void* wxMask_CreateColoured(TClass(wxBitmap) bitmap, TClass(wxColour) colour);

TClassDefExtend(wxMaximizeEvent, wxEvent) TClass(wxMaximizeEvent) wxMaximizeEvent_Create(int winid);
void wxMaximizeEvent_Delete(TSelf(wxMaximizeEvent) pObject);

TClassDefExtend(wxMemoryDC, wxDC) TClass(wxMemoryDC) wxMemoryDC_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxMemoryDC_SelectObjectAsSource(TSelf(wxMemoryDC) pObject, TClass(wxBitmap) bmp);
TClass(wxMemoryDC) wxMemoryDC_CreateCompatible(TClass(wxDC) dc);
TClass(wxMemoryDC) wxMemoryDC_CreateWithBitmap(TClass(wxBitmap) bitmap);
void wxMemoryDC_Delete(TSelf(wxMemoryDC) pObject);
void wxMemoryDC_SelectObject(TSelf(wxMemoryDC) pObject, TClass(wxBitmap) bitmap);

TClassDefExtend(wxMemoryFSHandler,
                wxFileSystemHandler) void wxMemoryFSHandler_AddFile(TClass(wxString) filename,
                                                                    TClass(wxString) textdata);
TClass(wxMemoryFSHandler) wxMemoryFSHandler_Create();
void wxMemoryFSHandler_AddFileBinary(TClass(wxString) filename, void* binarydata, size_t size);
void wxMemoryFSHandler_AddFileWithMimeType(TClass(wxString) filename, TClass(wxString) textdata,
                                           TClass(wxString) mimetype);
void wxMemoryFSHandler_AddFileWithMimeTypeBinary(TClass(wxString) filename, void* binarydata,
                                                 size_t size, TClass(wxString) mimetype);
void wxMemoryFSHandler_AddFileImage(TClass(wxString) filename, TClass(wxImage) image, int type);
void wxMemoryFSHandler_AddFileBitmap(TClass(wxString) filename, TClass(wxBitmap) bitmap, int type);
void wxMemoryFSHandler_RemoveFile(TClass(wxString) filename);

TClassDefExtend(wxMemoryInputStream, wxInputStream)

    TClassDefExtend(wxMemoryOutputStream, wxOutputStream)

        TClassDefExtend(wxMenu, wxEvtHandler) void wxMenu_Append(TSelf(wxMenu) pObject, int id,
                                                                 TClass(wxString) text,
                                                                 TClass(wxString) help,
                                                                 TBool isCheckable);
void wxMenu_AppendById(TSelf(wxMenu) pObject, int id);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxMenu_Destroy(TSelf(wxMenu) pObject, int itemid);
void wxMenu_AppendItem(TSelf(wxMenu) pObject, TClass(wxMenuItem) item);
void wxMenu_AppendSeparator(TSelf(wxMenu) pObject);
void wxMenu_AppendSub(TSelf(wxMenu) pObject, int id, TClass(wxString) text, TClass(wxMenu) submenu,
                      TClass(wxString) help);
void wxMenu_Break(TSelf(wxMenu) pObject);
void wxMenu_Check(TSelf(wxMenu) pObject, int id, TBool check);
TClass(wxMenu) wxMenu_Create(TClass(wxString) title, long style);
TClass(wxMenu) wxMenu_CreateDefault();
void wxMenu_DeleteById(TSelf(wxMenu) pObject, int id);
void wxMenu_DeleteByItem(TSelf(wxMenu) pObject, TClass(wxMenuItem) item);
void wxMenu_DeletePointer(TSelf(wxMenu) pObject);
void wxMenu_DestroyById(TSelf(wxMenu) pObject, int id);
void wxMenu_DestroyByItem(TSelf(wxMenu) pObject, TClass(wxMenuItem) item);
void wxMenu_Enable(TSelf(wxMenu) pObject, int id, TBool enable);
TClass(wxMenuItem) wxMenu_FindItem(TSelf(wxMenu) pObject, int id);
int wxMenu_FindItemByLabel(TSelf(wxMenu) pObject, TClass(wxString) itemString);
TClass(wxClientData) wxMenu_GetClientData(TSelf(wxMenu) pObject);
TClass(wxString) wxMenu_GetHelpString(TSelf(wxMenu) pObject, int id);
TClass(wxWindow) wxMenu_GetInvokingWindow(TSelf(wxMenu) pObject);
// TClass(wxString) wxMenu_GetLabel( TSelf(wxMenu) pObject, int id );
TClass(wxString) wxMenu_GetLabelText(TSelf(wxMenu) pObject, int id);
size_t wxMenu_GetMenuItemCount(TSelf(wxMenu) pObject);
int wxMenu_GetMenuItems(TSelf(wxMenu) pObject, TClass(wxList) list);
TClass(wxMenu) wxMenu_GetParent(TSelf(wxMenu) pObject);
int wxMenu_GetStyle(TSelf(wxMenu) pObject);
TClass(wxString) wxMenu_GetTitle(TSelf(wxMenu) pObject);
void wxMenu_Insert(TSelf(wxMenu) pObject, size_t pos, int id, TClass(wxString) text,
                   TClass(wxString) help, TBool isCheckable);
void wxMenu_InsertItem(TSelf(wxMenu) pObject, size_t pos, TClass(wxMenuItem) item);
void wxMenu_InsertSub(TSelf(wxMenu) pObject, size_t pos, int id, TClass(wxString) text,
                      TClass(wxMenu) submenu, TClass(wxString) help);
TBool wxMenu_IsAttached(TSelf(wxMenu) pObject);
TBool wxMenu_IsChecked(TSelf(wxMenu) pObject, int id);
TBool wxMenu_IsEnabled(TSelf(wxMenu) pObject, int id);
void wxMenu_Prepend(TSelf(wxMenu) pObject, int id, TClass(wxString) text, TClass(wxString) help,
                    TBool isCheckable);
void wxMenu_PrependItem(TSelf(wxMenu) pObject, TClass(wxMenuItem) item);
void wxMenu_PrependSub(TSelf(wxMenu) pObject, int id, TClass(wxString) text, TClass(wxMenu) submenu,
                       TClass(wxString) help);
void wxMenu_RemoveByItem(TSelf(wxMenu) pObject, void* item);
void wxMenu_SetClientData(TSelf(wxMenu) pObject, TClass(wxClientData) clientData);
void wxMenu_SetEventHandler(TSelf(wxMenu) pObject, TClass(wxEvtHandler) handler);
void wxMenu_SetHelpString(TSelf(wxMenu) pObject, int id, TClass(wxString) helpString);
void wxMenu_SetInvokingWindow(TSelf(wxMenu) pObject, TClass(wxWindow) win);
void wxMenu_SetLabel(TSelf(wxMenu) pObject, int id, TClass(wxString) label);
void wxMenu_SetParent(TSelf(wxMenu) pObject, TClass(wxWindow) parent);
void wxMenu_SetTitle(TSelf(wxMenu) pObject, TClass(wxString) title);
void wxMenu_UpdateUI(TSelf(wxMenu) pObject, void* source);
void wxMenu_AppendCheckItem(TSelf(wxMenu) pObject, int id, TClass(wxString) text,
                            TClass(wxString) help);
void wxMenu_AppendRadioItem(TSelf(wxMenu) pObject, int id, TClass(wxString) text,
                            TClass(wxString) help);
void wxMenu_InsertSeparator(TSelf(wxMenu) pObject, size_t pos);
void wxMenu_InsertCheckItem(TSelf(wxMenu) pObject, size_t pos, int id, TClass(wxString) text,
                            TClass(wxString) help);
void wxMenu_InsertRadioItem(TSelf(wxMenu) pObject, size_t pos, int id, TClass(wxString) text,
                            TClass(wxString) help);
void wxMenu_PrependSeparator(TSelf(wxMenu) pObject);
void wxMenu_PrependCheckItem(TSelf(wxMenu) pObject, int id, TClass(wxString) text,
                             TClass(wxString) help);
void wxMenu_PrependRadioItem(TSelf(wxMenu) pObject, int id, TClass(wxString) text,
                             TClass(wxString) help);
TClass(wxMenuItem) wxMenu_FindItemByPosition(TSelf(wxMenu) pObject, size_t pos);
TClass(wxEvtHandler) wxMenu_GetEventHandler(TSelf(wxMenu) pObject);

TClassDefExtend(wxMenuBar, wxWindow) int wxMenuBar_Append(TSelf(wxMenuBar) pObject,
                                                          TClass(wxMenu) menu,
                                                          TClass(wxString) title);
void wxMenuBar_Check(TSelf(wxMenuBar) pObject, int id, TBool check);
TClass(wxMenuBar) wxMenuBar_Create(int style);
void wxMenuBar_DeletePointer(TSelf(wxMenuBar) pObject);
TBool wxMenuBar_Enable(TSelf(wxMenuBar) pObject, TBool enable);
void wxMenuBar_EnableItem(TSelf(wxMenuBar) pObject, int id, TBool enable);
void wxMenuBar_EnableTop(TSelf(wxMenuBar) pObject, int pos, TBool enable);
TClass(wxMenuItem) wxMenuBar_FindItem(TSelf(wxMenuBar) pObject, int id);
int wxMenuBar_FindMenu(TSelf(wxMenuBar) pObject, TClass(wxString) title);
int wxMenuBar_FindMenuItem(TSelf(wxMenuBar) pObject, TClass(wxString) menuString,
                           TClass(wxString) itemString);
TClass(wxString) wxMenuBar_GetHelpString(TSelf(wxMenuBar) pObject, int id);
TClass(wxString) wxMenuBar_GetLabel(TSelf(wxMenuBar) pObject, int id);
// TClass(wxString) wxMenuBar_GetLabelTop( TSelf(wxMenuBar) pObject, int pos );
TClass(wxString) wxMenuBar_GetMenuLabel(TSelf(wxMenuBar) pObject, int pos);
TClass(wxMenu) wxMenuBar_GetMenu(TSelf(wxMenuBar) pObject, int pos);
int wxMenuBar_GetMenuCount(TSelf(wxMenuBar) pObject);
int wxMenuBar_Insert(TSelf(wxMenuBar) pObject, int pos, TClass(wxMenu) menu,
                     TClass(wxString) title);
TBool wxMenuBar_IsChecked(TSelf(wxMenuBar) pObject, int id);
TBool wxMenuBar_IsEnabled(TSelf(wxMenuBar) pObject, int id);
TClass(wxMenu) wxMenuBar_Remove(TSelf(wxMenuBar) pObject, int pos);
TClass(wxMenu) wxMenuBar_Replace(TSelf(wxMenuBar) pObject, int pos, TClass(wxMenu) menu,
                                 TClass(wxString) title);
void wxMenuBar_SetHelpString(TSelf(wxMenuBar) pObject, int id, TClass(wxString) helpString);
void wxMenuBar_SetItemLabel(TSelf(wxMenuBar) pObject, int id, TClass(wxString) label);
void wxMenuBar_SetLabel(TSelf(wxMenuBar) pObject, TClass(wxString) str);
// void       wxMenuBar_SetLabelTop( TSelf(wxMenuBar) pObject, int pos,
// TClass(wxString) label );
void wxMenuBar_SetMenuLabel(TSelf(wxMenuBar) pObject, int pos, TClass(wxString) label);
TBool wxMenuBar_IsEnabledTop(TSelf(wxMenuBar) pObject, int pos);
TClass(wxString) wxMenuBar_GetMenuLabelText(TSelf(wxMenuBar) pObject, int pos);
void wxMenuBar_UpdateMenus(TSelf(wxMenuBar) pObject);

TClassDefExtend(wxMenuEvent, wxEvent) int wxMenuEvent_GetMenuId(TSelf(wxMenuEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxMenuEvent_GetMenu(TSelf(wxMenuEvent) pObject);
TBool wxMenuEvent_IsPopup(TSelf(wxMenuEvent) pObject);

TClassDefExtend(wxMenuItem, wxObject) void wxMenuItem_Check(TSelf(wxMenuItem) pObject, TBool check);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxMenuItem_SetBitmaps(TSelf(wxMenuItem) pObject, TClass(wxBitmapBundle) bmpChecked,
                           TClass(wxBitmapBundle) bmpUnchecked);
void wxMenuItem_SetDisabledBitmap(TSelf(wxMenuItem) pObject, TClass(wxBitmapBundle) bmpDisabled);
TClass(wxMenuItem) wxMenuItem_Create();
void wxMenuItem_Delete(TSelf(wxMenuItem) pObject);
void wxMenuItem_Enable(TSelf(wxMenuItem) pObject, TBool enable);
TClass(wxString) wxMenuItem_GetHelp(TSelf(wxMenuItem) pObject);
int wxMenuItem_GetId(TSelf(wxMenuItem) pObject);
// TClass(wxString) wxMenuItem_GetLabel( TSelf(wxMenuItem) pObject );
TClass(wxString) wxMenuItem_GetItemLabelText(TSelf(wxMenuItem) pObject);
// TClass(wxString) wxMenuItem_GetLabelFromText( TStringVoid text );
TClass(wxString) wxMenuItem_GetLabelText(TStringVoid text);
TClass(wxMenu) wxMenuItem_GetMenu(TSelf(wxMenuItem) pObject);
TClass(wxMenu) wxMenuItem_GetSubMenu(TSelf(wxMenuItem) pObject);
// TClass(wxString) wxMenuItem_GetText( TSelf(wxMenuItem) pObject );
TClass(wxString) wxMenuItem_GetItemLabel(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsCheckable(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsChecked(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsEnabled(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsSeparator(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsSubMenu(TSelf(wxMenuItem) pObject);
void wxMenuItem_SetCheckable(TSelf(wxMenuItem) pObject, TBool checkable);
void wxMenuItem_SetHelp(TSelf(wxMenuItem) pObject, TClass(wxString) str);
void wxMenuItem_SetId(TSelf(wxMenuItem) pObject, int id);
void wxMenuItem_SetSubMenu(TSelf(wxMenuItem) pObject, TClass(wxMenu) menu);
// void       wxMenuItem_SetText( TSelf(wxMenuItem) pObject, TClass(wxString) str
// );
void wxMenuItem_SetItemLabel(TSelf(wxMenuItem) pObject, TClass(wxString) str);
int wxMenuItem_GetKind(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsCheck(TSelf(wxMenuItem) pObject);
TBool wxMenuItem_IsRadio(TSelf(wxMenuItem) pObject);
void wxMenuItem_Toggle(TSelf(wxMenuItem) pObject);
void wxMenuItem_SetBitmap(TSelf(wxMenuItem) pObject, TClass(wxBitmapBundle) bmp);
TClassOwned(wxBitmap) wxMenuItem_GetBitmap(TSelf(wxMenuItem) pObject);
TClass(wxAcceleratorEntry) wxMenuItem_GetAccel(TSelf(wxMenuItem) pObject);

TClassDefExtend(wxMessageDialog, wxDialog) TClass(wxMessageDialog)
    wxMessageDialog_Create(TClass(wxWindow) parent, TClass(wxString) message,
                           TClass(wxString) caption, int style);
void wxMessageDialog_Delete(TSelf(wxMessageDialog) pObject);
int wxMessageDialog_ShowModal(TSelf(wxMessageDialog) pObject);
void wxMessageDialog_SetMessage(TSelf(wxMessageDialog) pObject, TClass(wxString) message);
TClass(wxString) wxMessageDialog_GetMessage(TSelf(wxMessageDialog) pObject);
void wxMessageDialog_SetExtendedMessage(TSelf(wxMessageDialog) pObject, TClass(wxString) message);
TClass(wxString) wxMessageDialog_GetExtendedMessage(TSelf(wxMessageDialog) pObject);
TBool wxMessageDialog_SetOKLabel(TSelf(wxMessageDialog) pObject, TClass(wxString) label);
TBool wxMessageDialog_SetOKCancelLabels(TSelf(wxMessageDialog) pObject, TClass(wxString) ok,
                                        TClass(wxString) cancel);
TBool wxMessageDialog_SetYesNoLabels(TSelf(wxMessageDialog) pObject, TClass(wxString) yes,
                                     TClass(wxString) no);
TBool wxMessageDialog_SetYesNoCancelLabels(TSelf(wxMessageDialog) pObject, TClass(wxString) yes,
                                           TClass(wxString) no, TClass(wxString) cancel);
TBool wxMessageDialog_SetHelpLabel(TSelf(wxMessageDialog) pObject, TClass(wxString) label);
// ButtonLabel(int stockId): the C++ setters take either a stock id or a string. These
// reproduce the exact translation wxWidgets performs (wxGetStockLabel(id, wxSTOCK_FOR_BUTTON)),
// so a C++ call such as dlg.SetOKCancelLabels(wxID_COPY, wxID_OK) is expressible verbatim.
// The string overloads above are unchanged.
TBool wxMessageDialog_SetOKLabelId(TSelf(wxMessageDialog) pObject, int labelId);
TBool wxMessageDialog_SetOKCancelLabelsId(TSelf(wxMessageDialog) pObject, int okId, int cancelId);
TBool wxMessageDialog_SetYesNoLabelsId(TSelf(wxMessageDialog) pObject, int yesId, int noId);
TBool wxMessageDialog_SetYesNoCancelLabelsId(TSelf(wxMessageDialog) pObject, int yesId, int noId,
                                             int cancelId);
TBool wxMessageDialog_SetHelpLabelId(TSelf(wxMessageDialog) pObject, int labelId);
int kwxMessageBox(TClass(wxString) message, TClass(wxString) caption, int style,
                  TClass(wxWindow) parent, int x, int y);

TClassDefExtend(wxMetafile, wxObject) TClass(wxMetafile)
    wxMetafile_Create(TClass(wxString) filePath);
void wxMetafile_Delete(TSelf(wxMetafile) pObject);
TBool wxMetafile_IsOk(TSelf(wxMetafile) pObject);
TBool wxMetafile_Play(TSelf(wxMetafile) pObject, TClass(wxDC) dc);
TBool wxMetafile_SetClipboard(TSelf(wxMetafile) pObject, TSize(width, height));
// GetWidth/GetHeight/GetSize dereference the metafile, so check IsOk() first,
// exactly as samples/dnd/dnd.cpp does.
int wxMetafile_GetWidth(TSelf(wxMetafile) pObject);
int wxMetafile_GetHeight(TSelf(wxMetafile) pObject);
TClassOwned(wxSize) wxMetafile_GetSize(TSelf(wxMetafile) pObject);

// wxMetafileDataObject is the wxDataObjectSimple holding one metafile
// (wx/msw/metafile.h); <wx/metafile.h> also spells it wxMetaFileDataObject.
TClassDefExtend(wxMetafileDataObject, wxDataObjectSimple) TClass(wxMetafileDataObject)
    wxMetafileDataObject_CreateDefault();
TClass(wxMetafileDataObject) wxMetafileDataObject_Create(TClass(wxMetafile) metafile);
void wxMetafileDataObject_Delete(TSelf(wxMetafileDataObject) pObject);
// owned copy (wxMetafile GetMetafile() returns by value)
TClassOwned(wxMetafile) wxMetafileDataObject_GetMetafile(TSelf(wxMetafileDataObject) pObject);
void wxMetafileDataObject_SetMetafile(TSelf(wxMetafileDataObject) pObject,
                                      TClass(wxMetafile) metafile);

// Close() returns a wxMetafile the caller owns and must delete.
TClassDefExtend(wxMetafileDC, wxDC) TClassOwned(wxMetafile)
    wxMetafileDC_Close(TSelf(wxMetafileDC) pObject);
TClass(wxMetafileDC) wxMetafileDC_Create(TClass(wxString) filePath);
// wxMetafileDC() — the default constructor, which is what drawing.cpp:2836 uses for
// "Copy to clipboard": draw into it, Close() it, wxMetafile_SetClipboard, delete the
// returned metafile.
TClass(wxMetafileDC) wxMetafileDC_CreateDefault();
// The sized form: wx 3.3 WM_METAFILE is wxMetafileDC(const wxString& file, int xext,
// int yext, int xorg, int yorg). Pass a null/empty filePath for an in-memory metafile.
TClass(wxMetafileDC) wxMetafileDC_CreateWithExtent(TClass(wxString) filePath, int xext, int yext,
                                                   int xorg, int yorg);
void wxMetafileDC_Delete(TSelf(wxMetafileDC) pObject);

TClassDef(wxMimeTypesManager) void wxMimeTypesManager_AddFallbacks(TSelf(wxMimeTypesManager)
                                                                       pObject,
                                                                   void* types);
TClass(wxMimeTypesManager) wxMimeTypesManager_Create();
int wxMimeTypesManager_EnumAllFileTypes(TSelf(wxMimeTypesManager) pObject, TClass(wxList) list);
TClass(wxFileType) wxMimeTypesManager_GetFileTypeFromExtension(TSelf(wxMimeTypesManager) pObject,
                                                               TClass(wxString) extension);
TClass(wxFileType) wxMimeTypesManager_GetFileTypeFromMimeType(TSelf(wxMimeTypesManager) pObject,
                                                              TClass(wxString) name);
TBool wxMimeTypesManager_IsOfType(TSelf(wxMimeTypesManager) pObject, TClass(wxString) type,
                                  TClass(wxString) wildcard);

TClassDefExtend(wxMiniFrame, wxFrame) TClass(wxMiniFrame)
    wxMiniFrame_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                       TRect(left, top, width, height), int style);

TClassDefExtend(wxMirrorDC, wxDC) TClass(wxMirrorDC)
    wxMirrorDC_Create(TClass(wxDC) dc, TBool mirror);
void wxMirrorDC_Delete(TSelf(wxMemoryDC) pObject);

TClassDefExtend(wxModule, wxObject)

    TClassDefExtend(wxMouseCaptureChangedEvent, wxEvent) TClass(wxMouseCaptureChangedEvent)
        wxMouseCaptureChangedEvent_Create(int winid, TClass(wxWindow) gainedCapture);
void wxMouseCaptureChangedEvent_Delete(TSelf(wxMouseCaptureChangedEvent) pObject);
TClass(wxWindow)
    wxMouseCaptureChangedEvent_GetCapturedWindow(TSelf(wxMouseCaptureChangedEvent) pObject);

TClassDefExtend(wxMouseEvent, wxEvent) TBool wxMouseEvent_AltDown(TSelf(wxMouseEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxMouseEvent_Aux1DClick(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux1Down(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux1IsDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux1Up(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux2DClick(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux2Down(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux2IsDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Aux2Up(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetModifiers(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetWheelAxis(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_IsWheelInverted(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Button(TSelf(wxMouseEvent) pObject, int but);
TBool wxMouseEvent_ButtonDClick(TSelf(wxMouseEvent) pObject, int but);
TBool wxMouseEvent_ButtonDown(TSelf(wxMouseEvent) pObject, int but);
TBool wxMouseEvent_ButtonIsDown(TSelf(wxMouseEvent) pObject, int but);
TBool wxMouseEvent_ButtonUp(TSelf(wxMouseEvent) pObject, int but);
TBool wxMouseEvent_ControlDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Dragging(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Entering(TSelf(wxMouseEvent) pObject);
TClassOwned(wxPoint) wxMouseEvent_GetLogicalPosition(TSelf(wxMouseEvent) pObject, TClass(wxDC) dc);
TClassOwned(wxPoint) wxMouseEvent_GetPosition(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetX(TSelf(wxMouseEvent) pObject);
int wxMouseEvent_GetY(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_IsButton(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Leaving(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_LeftDClick(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_LeftDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_LeftIsDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_LeftUp(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_MetaDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_MiddleDClick(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_MiddleDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_MiddleIsDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_MiddleUp(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_Moving(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_RightDClick(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_RightDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_RightIsDown(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_RightUp(TSelf(wxMouseEvent) pObject);
TBool wxMouseEvent_ShiftDown(TSelf(wxMouseEvent) pObject);

TClassDefExtend(wxMoveEvent, wxEvent) TClassOwned(wxPoint)
    wxMoveEvent_GetPosition(TSelf(wxMoveEvent) pObject);

TClassDef(wxMutex) TClass(wxMutex) wxMutex_Create();
void wxMutex_Delete(TSelf(wxMutex) pObject);
int wxMutex_Lock(TSelf(wxMutex) pObject);
int wxMutex_TryLock(TSelf(wxMutex) pObject);
int wxMutex_Unlock(TSelf(wxMutex) pObject);

TClassDef(wxMutexLocker)

    TClassDefExtend(wxNavigationKeyEvent,
                    wxEvent) void* wxNavigationKeyEvent_GetCurrentFocus(TSelf(wxNavigationKeyEvent)
                                                                            pObject);
TBool wxNavigationKeyEvent_GetDirection(TSelf(wxNavigationKeyEvent) pObject);
TBool wxNavigationKeyEvent_IsWindowChange(TSelf(wxNavigationKeyEvent) pObject);
void wxNavigationKeyEvent_SetCurrentFocus(TSelf(wxNavigationKeyEvent) pObject,
                                          TClass(wxWindow) win);
void wxNavigationKeyEvent_SetDirection(TSelf(wxNavigationKeyEvent) pObject, TBool bForward);
/* void       wxNavigationKeyEvent_SetPropagate( TSelf(wxNavigationKeyEvent)
 * pObject, int bDoIt );*/
void wxNavigationKeyEvent_SetWindowChange(TSelf(wxNavigationKeyEvent) pObject, TBool bIs);
int wxNavigationKeyEvent_ShouldPropagate(TSelf(wxNavigationKeyEvent) pObject);

TClassDef(wxNodeBase)

    TClassDefExtend(wxNativeWindow, wxWindow) TClass(wxNativeWindow)
        wxNativeWindow_Create(TClass(wxWindow) parent, int id, void* handle);
void wxNativeWindow_Disown(TSelf(wxNativeWindow) pObject);

TClassDefExtend(wxNotebook, wxBookCtrlBase) TBool
    wxNotebook_AddPage(TSelf(wxNotebook) pObject, TClass(wxWindow) pPage, TClass(wxString) strText,
                       TBool bSelect, int imageId);
void wxNotebook_AdvanceSelection(TSelf(wxNotebook) pObject, TBool bForward);
TClass(wxNotebook)
    wxNotebook_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
TBool wxNotebook_DeleteAllPages(TSelf(wxNotebook) pObject);
TBool wxNotebook_DeletePage(TSelf(wxNotebook) pObject, int nPage);
TClass(wxImageList) wxNotebook_GetImageList(TSelf(wxNotebook) pObject);
TClass(wxWindow) wxNotebook_GetPage(TSelf(wxNotebook) pObject, int nPage);
int wxNotebook_GetPageCount(TSelf(wxNotebook) pObject);
int wxNotebook_GetPageImage(TSelf(wxNotebook) pObject, int nPage);
TClass(wxString) wxNotebook_GetPageText(TSelf(wxNotebook) pObject, int nPage);
int wxNotebook_GetRowCount(TSelf(wxNotebook) pObject);
int wxNotebook_GetSelection(TSelf(wxNotebook) pObject);
int wxNotebook_HitTest(TSelf(wxNotebook) pObject, TPoint(x, y), TLongOut flags);
TBool wxNotebook_InsertPage(TSelf(wxNotebook) pObject, int nPage, TClass(wxWindow) pPage,
                            TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxNotebook_RemovePage(TSelf(wxNotebook) pObject, int nPage);
void wxNotebook_SetImageList(TSelf(wxNotebook) pObject, TClass(wxImageList) imageList);
void wxNotebook_SetPadding(TSelf(wxNotebook) pObject, TSize(width, height));
TBool wxNotebook_SetPageImage(TSelf(wxNotebook) pObject, int nPage, int nImage);
void wxNotebook_SetPageSize(TSelf(wxNotebook) pObject, TSize(width, height));
TBool wxNotebook_SetPageText(TSelf(wxNotebook) pObject, int nPage, TClass(wxString) strText);
int wxNotebook_SetSelection(TSelf(wxNotebook) pObject, int nPage);

int expNB_DEFAULT();
int expNB_NOPAGETHEME();
int expNB_TOP();
int expNB_BOTTOM();
int expNB_LEFT();
int expNB_RIGHT();

int expBK_DEFAULT();
int expBK_HITTEST_NOWHERE();
int expBK_HITTEST_ONICON();
int expBK_HITTEST_ONLABEL();
int expBK_HITTEST_ONITEM();
int expBK_HITTEST_ONPAGE();

// wxGTK only: silences wxNotebook destruction diagnostics. Implemented as a no-op on the
// other platforms so the exported symbol always exists.
void GTKAllowDiagnosticsControl();

TClassDefExtend(wxChoicebook, wxBookCtrlBase) TBool
    wxChoicebook_AddPage(TSelf(wxChoicebook) pObject, TClass(wxWindow) pPage,
                         TClass(wxString) strText, TBool bSelect, int imageId);
void wxChoicebook_AdvanceSelection(TSelf(wxChoicebook) pObject, TBool bForward);
TClass(wxChoicebook)
    wxChoicebook_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TBool wxChoicebook_DeleteAllPages(TSelf(wxChoicebook) pObject);
TBool wxChoicebook_DeletePage(TSelf(wxChoicebook) pObject, int nPage);
TClass(wxChoice) wxChoicebook_GetChoiceCtrl(TSelf(wxChoicebook) pObject);
TClass(wxImageList) wxChoicebook_GetImageList(TSelf(wxChoicebook) pObject);
TClass(wxWindow) wxChoicebook_GetPage(TSelf(wxChoicebook) pObject, int nPage);
int wxChoicebook_GetPageCount(TSelf(wxChoicebook) pObject);
int wxChoicebook_GetPageImage(TSelf(wxChoicebook) pObject, int nPage);
TClass(wxString) wxChoicebook_GetPageText(TSelf(wxChoicebook) pObject, int nPage);
int wxChoicebook_GetSelection(TSelf(wxChoicebook) pObject);
int wxChoicebook_HitTest(TSelf(wxChoicebook) pObject, TPoint(x, y), TLongOut flags);
TBool wxChoicebook_InsertPage(TSelf(wxChoicebook) pObject, int nPage, TClass(wxWindow) pPage,
                              TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxChoicebook_RemovePage(TSelf(wxChoicebook) pObject, int nPage);
void wxChoicebook_SetImageList(TSelf(wxChoicebook) pObject, TClass(wxImageList) imageList);
TBool wxChoicebook_SetPageImage(TSelf(wxChoicebook) pObject, int nPage, int nImage);
TBool wxChoicebook_SetPageText(TSelf(wxChoicebook) pObject, int nPage, TClass(wxString) strText);
int wxChoicebook_SetSelection(TSelf(wxChoicebook) pObject, int nPage);

int expCHB_DEFAULT();
int expCHB_TOP();
int expCHB_BOTTOM();
int expCHB_LEFT();
int expCHB_RIGHT();

TClassDefExtend(wxListbook, wxBookCtrlBase) TBool
    wxListbook_AddPage(TSelf(wxListbook) pObject, TClass(wxWindow) pPage, TClass(wxString) strText,
                       TBool bSelect, int imageId);
void wxListbook_AdvanceSelection(TSelf(wxListbook) pObject, TBool bForward);
TClass(wxListbook)
    wxListbook_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TBool wxListbook_DeleteAllPages(TSelf(wxListbook) pObject);
TBool wxListbook_DeletePage(TSelf(wxListbook) pObject, int nPage);
TClass(wxImageList) wxListbook_GetImageList(TSelf(wxListbook) pObject);
TClass(wxListView) wxListbook_GetListView(TSelf(wxListbook) pObject);
TClass(wxWindow) wxListbook_GetPage(TSelf(wxListbook) pObject, int nPage);
int wxListbook_GetPageCount(TSelf(wxListbook) pObject);
int wxListbook_GetPageImage(TSelf(wxListbook) pObject, int nPage);
TClass(wxString) wxListbook_GetPageText(TSelf(wxListbook) pObject, int nPage);
int wxListbook_GetSelection(TSelf(wxListbook) pObject);
int wxListbook_HitTest(TSelf(wxListbook) pObject, TPoint(x, y), TLongOut flags);
TBool wxListbook_InsertPage(TSelf(wxListbook) pObject, int nPage, TClass(wxWindow) pPage,
                            TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxListbook_RemovePage(TSelf(wxListbook) pObject, int nPage);
void wxListbook_SetImageList(TSelf(wxListbook) pObject, TClass(wxImageList) imageList);
TBool wxListbook_SetPageImage(TSelf(wxListbook) pObject, int nPage, int nImage);
TBool wxListbook_SetPageText(TSelf(wxListbook) pObject, int nPage, TClass(wxString) strText);
int wxListbook_SetSelection(TSelf(wxListbook) pObject, int nPage);

int expLB_DEFAULT();
int expLB_TOP();
int expLB_BOTTOM();
int expLB_LEFT();
int expLB_RIGHT();

TClassDefExtend(wxSimplebook, wxBookCtrlBase) TBool
    wxSimplebook_AddPage(TSelf(wxSimplebook) pObject, TClass(wxWindow) pPage,
                         TClass(wxString) strText, TBool bSelect, int imageId);
int wxSimplebook_ChangeSelection(TSelf(wxSimplebook) pObject, int nPage);
TClass(wxSimplebook)
    wxSimplebook_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TBool wxSimplebook_DeleteAllPages(TSelf(wxSimplebook) pObject);
TBool wxSimplebook_DeletePage(TSelf(wxSimplebook) pObject, int nPage);
TClass(wxImageList) wxSimplebook_GetImageList(TSelf(wxSimplebook) pObject);
TClass(wxWindow) wxSimplebook_GetPage(TSelf(wxSimplebook) pObject, int nPage);
int wxSimplebook_GetPageCount(TSelf(wxSimplebook) pObject);
int wxSimplebook_GetPageImage(TSelf(wxSimplebook) pObject, int nPage);
TClass(wxString) wxSimplebook_GetPageText(TSelf(wxSimplebook) pObject, int nPage);
int wxSimplebook_GetSelection(TSelf(wxSimplebook) pObject);
TBool wxSimplebook_InsertPage(TSelf(wxSimplebook) pObject, int nPage, TClass(wxWindow) pPage,
                              TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxSimplebook_RemovePage(TSelf(wxSimplebook) pObject, int nPage);
void wxSimplebook_SetImageList(TSelf(wxSimplebook) pObject, TClass(wxImageList) imageList);
TBool wxSimplebook_SetPageImage(TSelf(wxSimplebook) pObject, int nPage, int nImage);
TBool wxSimplebook_SetPageText(TSelf(wxSimplebook) pObject, int nPage, TClass(wxString) strText);
int wxSimplebook_SetSelection(TSelf(wxSimplebook) pObject, int nPage);
void wxSimplebook_ShowNewPage(TSelf(wxSimplebook) pObject, TClass(wxWindow) page);
void wxSimplebook_SetEffect(TSelf(wxSimplebook) pObject, int effect);
void wxSimplebook_SetEffectTimeout(TSelf(wxSimplebook) pObject, unsigned int timeout);

TClassDefExtend(wxToolbook, wxBookCtrlBase) TBool
    wxToolbook_AddPage(TSelf(wxToolbook) pObject, TClass(wxWindow) pPage, TClass(wxString) strText,
                       TBool bSelect, int imageId);
void wxToolbook_AdvanceSelection(TSelf(wxToolbook) pObject, TBool bForward);
TClass(wxToolbook)
    wxToolbook_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TBool wxToolbook_DeleteAllPages(TSelf(wxToolbook) pObject);
TBool wxToolbook_DeletePage(TSelf(wxToolbook) pObject, int nPage);
TClass(wxImageList) wxToolbook_GetImageList(TSelf(wxToolbook) pObject);
TClass(wxWindow) wxToolbook_GetPage(TSelf(wxToolbook) pObject, int nPage);
int wxToolbook_GetPageCount(TSelf(wxToolbook) pObject);
int wxToolbook_GetPageImage(TSelf(wxToolbook) pObject, int nPage);
TClass(wxString) wxToolbook_GetPageText(TSelf(wxToolbook) pObject, int nPage);
int wxToolbook_GetSelection(TSelf(wxToolbook) pObject);
TClass(wxToolBarBase) wxToolbook_GetToolBar(TSelf(wxToolbook) pObject);
int wxToolbook_HitTest(TSelf(wxToolbook) pObject, TPoint(x, y), TLongOut flags);
TBool wxToolbook_InsertPage(TSelf(wxToolbook) pObject, int nPage, TClass(wxWindow) pPage,
                            TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxToolbook_RemovePage(TSelf(wxToolbook) pObject, int nPage);
void wxToolbook_SetImageList(TSelf(wxToolbook) pObject, TClass(wxImageList) imageList);
TBool wxToolbook_SetPageImage(TSelf(wxToolbook) pObject, int nPage, int nImage);
TBool wxToolbook_SetPageText(TSelf(wxToolbook) pObject, int nPage, TClass(wxString) strText);
int wxToolbook_SetSelection(TSelf(wxToolbook) pObject, int nPage);

int expTBK_BUTTONBAR();
int expTBK_HORZ_LAYOUT();

TClassDefExtend(wxTreebook, wxBookCtrlBase) TBool
    wxTreebook_AddPage(TSelf(wxTreebook) pObject, TClass(wxWindow) pPage, TClass(wxString) strText,
                       TBool bSelect, int imageId);
TBool wxTreebook_AddSubPage(TSelf(wxTreebook) pObject, TClass(wxWindow) pPage,
                            TClass(wxString) strText, TBool bSelect, int imageId);
void wxTreebook_AdvanceSelection(TSelf(wxTreebook) pObject, TBool bForward);
TClass(wxTreebook)
    wxTreebook_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TBool wxTreebook_DeleteAllPages(TSelf(wxTreebook) pObject);
TBool wxTreebook_DeletePage(TSelf(wxTreebook) pObject, int nPage);
void wxTreebook_ExpandNode(TSelf(wxTreebook) pObject, int nPage, TBool expand);
TClass(wxImageList) wxTreebook_GetImageList(TSelf(wxTreebook) pObject);
TClass(wxWindow) wxTreebook_GetPage(TSelf(wxTreebook) pObject, int nPage);
int wxTreebook_GetPageCount(TSelf(wxTreebook) pObject);
int wxTreebook_GetPageImage(TSelf(wxTreebook) pObject, int nPage);
int wxTreebook_GetPageParent(TSelf(wxTreebook) pObject, int nPage);
TClass(wxString) wxTreebook_GetPageText(TSelf(wxTreebook) pObject, int nPage);
int wxTreebook_GetSelection(TSelf(wxTreebook) pObject);
TClass(wxTreeCtrl) wxTreebook_GetTreeCtrl(TSelf(wxTreebook) pObject);
int wxTreebook_HitTest(TSelf(wxTreebook) pObject, TPoint(x, y), TLongOut flags);
TBool wxTreebook_InsertPage(TSelf(wxTreebook) pObject, int nPage, TClass(wxWindow) pPage,
                            TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxTreebook_InsertSubPage(TSelf(wxTreebook) pObject, int nPage, TClass(wxWindow) pPage,
                               TClass(wxString) strText, TBool bSelect, int imageId);
TBool wxTreebook_IsNodeExpanded(TSelf(wxTreebook) pObject, int nPage);
TBool wxTreebook_CollapseNode(TSelf(wxTreebook) pObject, int nPage);
TBool wxTreebook_RemovePage(TSelf(wxTreebook) pObject, int nPage);
void wxTreebook_SetImageList(TSelf(wxTreebook) pObject, TClass(wxImageList) imageList);
TBool wxTreebook_SetPageImage(TSelf(wxTreebook) pObject, int nPage, int nImage);
TBool wxTreebook_SetPageText(TSelf(wxTreebook) pObject, int nPage, TClass(wxString) strText);
int wxTreebook_SetSelection(TSelf(wxTreebook) pObject, int nPage);

TClass(wxDataViewCtrl) wxDataViewCtrl_Create(TClass(wxWindow) parent, int id, int x, int y,
                                             int width, int height, int style);
TBool wxDataViewCtrl_AssociateModel(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewModel) model);
TClass(wxDataViewModel) wxDataViewCtrl_GetModel(TSelf(wxDataViewCtrl) pObject);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendTextColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                    unsigned int model_column, int mode, int width, int align,
                                    int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendToggleColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                      unsigned int model_column, int mode, int width, int align,
                                      int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendProgressColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                        unsigned int model_column, int mode, int width, int align,
                                        int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendBitmapColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                      unsigned int model_column, int mode, int width, int align,
                                      int flags);
TBool wxDataViewCtrl_AppendColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewColumn) col);
TBool wxDataViewCtrl_PrependColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewColumn) col);
TBool wxDataViewCtrl_InsertColumn(TSelf(wxDataViewCtrl) pObject, unsigned int pos,
                                  TClass(wxDataViewColumn) col);
unsigned int wxDataViewCtrl_GetColumnCount(TSelf(wxDataViewCtrl) pObject);
TClass(wxDataViewColumn) wxDataViewCtrl_GetColumn(TSelf(wxDataViewCtrl) pObject, unsigned int pos);
int wxDataViewCtrl_GetColumnPosition(TSelf(wxDataViewCtrl) pObject,
                                     TClass(wxDataViewColumn) column);
TBool wxDataViewCtrl_DeleteColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewColumn) column);
TBool wxDataViewCtrl_ClearColumns(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_SetExpanderColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewColumn) col);
TClass(wxDataViewColumn) wxDataViewCtrl_GetExpanderColumn(TSelf(wxDataViewCtrl) pObject);
TClass(wxDataViewColumn) wxDataViewCtrl_GetSortingColumn(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_SetIndent(TSelf(wxDataViewCtrl) pObject, int indent);
int wxDataViewCtrl_GetIndent(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_GetCurrentItem(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_SetCurrentItem(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
TClass(wxDataViewColumn) wxDataViewCtrl_GetCurrentColumn(TSelf(wxDataViewCtrl) pObject);
int wxDataViewCtrl_GetSelectedItemsCount(TSelf(wxDataViewCtrl) pObject);
TBool wxDataViewCtrl_HasSelection(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_GetSelection(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
int wxDataViewCtrl_GetSelections(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItemArray) sel);
void wxDataViewCtrl_SetSelections(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItemArray) sel);
void wxDataViewCtrl_Select(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_Unselect(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
TBool wxDataViewCtrl_IsSelected(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_SelectAll(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_UnselectAll(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_Expand(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_Collapse(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
TBool wxDataViewCtrl_IsExpanded(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_EnsureVisible(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item,
                                  TClass(wxDataViewColumn) column);
void wxDataViewCtrl_HitTest(TSelf(wxDataViewCtrl) pObject, int x, int y,
                            TClass(wxDataViewItem) item, TClass(wxDataViewColumn) * col);
void wxDataViewCtrl_GetItemRect(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item,
                                TClass(wxDataViewColumn) column, TRectOut(x, y, width, height));
void wxDataViewCtrl_EditItem(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item,
                             TClass(wxDataViewColumn) column);
int wxDataViewCtrl_GetCountPerPage(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_GetTopItem(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_ExpandChildren(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewCtrl_ExpandAncestors(TSelf(wxDataViewCtrl) pObject, TClass(wxDataViewItem) item);
TBool wxDataViewCtrl_AllowMultiColumnSort(TSelf(wxDataViewCtrl) pObject, TBool allow);
TBool wxDataViewCtrl_IsMultiColumnSortAllowed(TSelf(wxDataViewCtrl) pObject);
void wxDataViewCtrl_ToggleSortByColumn(TSelf(wxDataViewCtrl) pObject, int column);
TBool wxDataViewCtrl_SetRowHeight(TSelf(wxDataViewCtrl) pObject, int rowHeight);
TBool wxDataViewCtrl_SetAlternateRowColour(TSelf(wxDataViewCtrl) pObject, TClass(wxColour) colour);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendIconTextColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                        unsigned int model_column, int mode, int width, int align,
                                        int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_AppendDateColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                    unsigned int model_column, int mode, int width, int align,
                                    int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependTextColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                     unsigned int model_column, int mode, int width, int align,
                                     int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependIconTextColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                         unsigned int model_column, int mode, int width, int align,
                                         int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependToggleColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                       unsigned int model_column, int mode, int width, int align,
                                       int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependProgressColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                         unsigned int model_column, int mode, int width, int align,
                                         int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependDateColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                     unsigned int model_column, int mode, int width, int align,
                                     int flags);
TClass(wxDataViewColumn)
    wxDataViewCtrl_PrependBitmapColumn(TSelf(wxDataViewCtrl) pObject, TClass(wxString) label,
                                       unsigned int model_column, int mode, int width, int align,
                                       int flags);
TClass(wxDataViewItem) wxDataViewItem_Create(void* id);
void wxDataViewItem_Delete(TClass(wxDataViewItem) item);
// The handle's accessors name the receiver TSelf so every emitter emits them as
// instance methods (the wxVariant_IsNull shape).  TSelf and TClass are both void*
// in C, so this changes no exported symbol or signature.
void* wxDataViewItem_GetID(TSelf(wxDataViewItem) item);
TBool wxDataViewItem_IsOk(TSelf(wxDataViewItem) item);
TClass(wxDataViewItemArray) wxDataViewItemArray_Create();
void wxDataViewItemArray_Delete(TClass(wxDataViewItemArray) arr);
size_t wxDataViewItemArray_GetCount(TClass(wxDataViewItemArray) arr);
void wxDataViewItemArray_Item(TClass(wxDataViewItemArray) arr, size_t index,
                              TClass(wxDataViewItem) item);
void wxDataViewItemArray_Add(TClass(wxDataViewItemArray) arr, TClass(wxDataViewItem) item);
void wxDataViewItemArray_Clear(TClass(wxDataViewItemArray) arr);

TClass(wxDataViewListCtrl) wxDataViewListCtrl_Create(TClass(wxWindow) parent, int id, int x, int y,
                                                     int width, int height, int style);
TClass(wxDataViewListStore) wxDataViewListCtrl_GetStore(TSelf(wxDataViewListCtrl) pObject);
TClass(wxDataViewColumn)
    wxDataViewListCtrl_AppendTextColumn(TSelf(wxDataViewListCtrl) pObject, TClass(wxString) label,
                                        int mode, int width, int align, int flags);
TClass(wxDataViewColumn)
    wxDataViewListCtrl_AppendToggleColumn(TSelf(wxDataViewListCtrl) pObject, TClass(wxString) label,
                                          int mode, int width, int align, int flags);
TClass(wxDataViewColumn) wxDataViewListCtrl_AppendProgressColumn(TSelf(wxDataViewListCtrl) pObject,
                                                                 TClass(wxString) label, int mode,
                                                                 int width, int align, int flags);
TClass(wxDataViewColumn) wxDataViewListCtrl_AppendIconTextColumn(TSelf(wxDataViewListCtrl) pObject,
                                                                 TClass(wxString) label, int mode,
                                                                 int width, int align, int flags);
int wxDataViewListCtrl_ItemToRow(TSelf(wxDataViewListCtrl) pObject, TClass(wxDataViewItem) item);
void wxDataViewListCtrl_RowToItem(TSelf(wxDataViewListCtrl) pObject, int row,
                                  TClass(wxDataViewItem) item);
int wxDataViewListCtrl_GetSelectedRow(TSelf(wxDataViewListCtrl) pObject);
void wxDataViewListCtrl_SelectRow(TSelf(wxDataViewListCtrl) pObject, unsigned int row);
void wxDataViewListCtrl_UnselectRow(TSelf(wxDataViewListCtrl) pObject, unsigned int row);
void wxDataViewListCtrl_AppendItem(TSelf(wxDataViewListCtrl) pObject, void* values, uintptr_t data);
void wxDataViewListCtrl_PrependItem(TSelf(wxDataViewListCtrl) pObject, void* values,
                                    uintptr_t data);
void wxDataViewListCtrl_InsertItem(TSelf(wxDataViewListCtrl) pObject, unsigned int row,
                                   void* values, uintptr_t data);
void wxDataViewListCtrl_DeleteItem(TSelf(wxDataViewListCtrl) pObject, unsigned int row);
void wxDataViewListCtrl_DeleteAllItems(TSelf(wxDataViewListCtrl) pObject);
void wxDataViewListCtrl_SetValue(TSelf(wxDataViewListCtrl) pObject, TClass(wxVariant) value,
                                 unsigned int row, unsigned int col);
void wxDataViewListCtrl_GetValue(TSelf(wxDataViewListCtrl) pObject, TClass(wxVariant) value,
                                 unsigned int row, unsigned int col);
void wxDataViewListCtrl_SetTextValue(TSelf(wxDataViewListCtrl) pObject, TClass(wxString) value,
                                     unsigned int row, unsigned int col);
TClass(wxString) wxDataViewListCtrl_GetTextValue(TSelf(wxDataViewListCtrl) pObject,
                                                 unsigned int row, unsigned int col);
void wxDataViewListCtrl_SetToggleValue(TSelf(wxDataViewListCtrl) pObject, TBool value,
                                       unsigned int row, unsigned int col);
TBool wxDataViewListCtrl_GetToggleValue(TSelf(wxDataViewListCtrl) pObject, unsigned int row,
                                        unsigned int col);
void wxDataViewListCtrl_SetItemData(TSelf(wxDataViewListCtrl) pObject, TClass(wxDataViewItem) item,
                                    uintptr_t data);
uintptr_t wxDataViewListCtrl_GetItemData(TSelf(wxDataViewListCtrl) pObject,
                                         TClass(wxDataViewItem) item);
int wxDataViewListCtrl_GetItemCount(TSelf(wxDataViewListCtrl) pObject);
TBool wxDataViewListCtrl_IsRowSelected(TSelf(wxDataViewListCtrl) pObject, unsigned row);
void* wxVariantVector_Create();
void wxVariantVector_Delete(void* vec);
void wxVariantVector_Add(void* vec, TClass(wxVariant) value);
void wxVariantVector_AddString(void* vec, TClass(wxString) value);
void wxVariantVector_AddLong(void* vec, long value);
void wxVariantVector_AddBool(void* vec, TBool value);
size_t wxVariantVector_GetCount(void* vec);
void wxVariantVector_Clear(void* vec);

// wxDatePickerCtrl derives from wxControl through the native
// wxDateTimePickerCtrl/wxDatePickerCtrlBase chain, which is not wrapped, so
// wxControl is the nearest wrapped ancestor.
TClassDefExtend(wxDatePickerCtrl, wxControl) TClass(wxDatePickerCtrl)
    wxDatePickerCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxDateTime) date, int x, int y,
                            int width, int height, long style);
void wxDatePickerCtrl_SetValue(TSelf(wxDatePickerCtrl) pObject, TClass(wxDateTime) dateTime);
void wxDatePickerCtrl_GetValue(TSelf(wxDatePickerCtrl) pObject, TClass(wxDateTime) dateTime);
void wxDatePickerCtrl_SetRange(TSelf(wxDatePickerCtrl) pObject, TClass(wxDateTime) dt1,
                               TClass(wxDateTime) dt2);
TBool wxDatePickerCtrl_GetRange(TSelf(wxDatePickerCtrl) pObject, TClass(wxDateTime) dt1,
                                TClass(wxDateTime) dt2);
void wxDatePickerCtrl_SetNullText(TSelf(wxDatePickerCtrl) pObject, TClass(wxString) text);

// The three pickers derive from wxPickerBase, which is wrapped in
// include/kwx_spec_residual.h, so they carry a parent edge and no longer need
// wrapWxWindow() in the samples.
TClassDefExtend(wxDirPickerCtrl, wxPickerBase) TClass(wxDirPickerCtrl)
    wxDirPickerCtrl_Create(TClass(wxWindow) parent, int id, int x, int y, int width, int height,
                           TClass(wxString) path, TClass(wxString) message, long style);
TClass(wxString) wxDirPickerCtrl_GetPath(TSelf(wxDirPickerCtrl) pObject);
void wxDirPickerCtrl_SetPath(TSelf(wxDirPickerCtrl) pObject, TClass(wxString) path);
void wxDirPickerCtrl_SetInitialDirectory(TSelf(wxDirPickerCtrl) pObject, TClass(wxString) dir);
void wxDirPickerCtrl_SetDirName(TSelf(wxDirPickerCtrl) pObject, TClass(wxString) dirname);
TClass(wxString) wxDirPickerCtrl_GetDirName(TSelf(wxDirPickerCtrl) pObject);

TClassDefExtend(wxFilePickerCtrl, wxPickerBase) TClass(wxFilePickerCtrl)
    wxFilePickerCtrl_Create(TClass(wxWindow) parent, int id, int x, int y, int width, int height,
                            TClass(wxString) path, TClass(wxString) message,
                            TClass(wxString) wildcard, long style);
TClass(wxString) wxFilePickerCtrl_GetPath(TSelf(wxFilePickerCtrl) pObject);
void wxFilePickerCtrl_SetPath(TSelf(wxFilePickerCtrl) pObject, TClass(wxString) path);
void wxFilePickerCtrl_SetInitialDirectory(TSelf(wxFilePickerCtrl) pObject, TClass(wxString) dir);
void wxFilePickerCtrl_SetFileName(TSelf(wxFilePickerCtrl) pObject, TClass(wxString) filename);
TClass(wxString) wxFilePickerCtrl_GetFileName(TSelf(wxFilePickerCtrl) pObject);

TClassDefExtend(wxFontPickerCtrl, wxPickerBase) TClass(wxFontPickerCtrl)
    wxFontPickerCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxFont) initial, int x, int y,
                            int width, int height, long style);
TClassOwned(wxFont) wxFontPickerCtrl_GetSelectedFont(TSelf(wxFontPickerCtrl) pObject);
void wxFontPickerCtrl_SetSelectedFont(TSelf(wxFontPickerCtrl) pObject, TClass(wxFont) font);
int wxFontPickerCtrl_GetMaxPointSize(TSelf(wxFontPickerCtrl) pObject);
void wxFontPickerCtrl_SetMaxPointSize(TSelf(wxFontPickerCtrl) pObject, int maxSize);

// wxTimePickerCtrl derives from wxControl through the native
// wxDateTimePickerCtrl/wxTimePickerCtrlBase chain, which is not wrapped, so
// wxControl is the nearest wrapped ancestor.
TClassDefExtend(wxTimePickerCtrl, wxControl) TClass(wxTimePickerCtrl)
    wxTimePickerCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxDateTime) date, int x, int y,
                            int width, int height, long style);
void wxTimePickerCtrl_SetValue(TSelf(wxTimePickerCtrl) pObject, TClass(wxDateTime) dateTime);
void wxTimePickerCtrl_GetValue(TSelf(wxTimePickerCtrl) pObject, TClass(wxDateTime) dateTime);
void wxTimePickerCtrl_SetTime(TSelf(wxTimePickerCtrl) pObject, int hour, int min, int sec);
TBool wxTimePickerCtrl_GetTime(TSelf(wxTimePickerCtrl) pObject, TIntOut hour, TIntOut min,
                               TIntOut sec);

TClassDefExtend(wxNotebookEvent, wxNotifyEvent)

    /* wxNotebookSizer */
    /* Class removed from wxWidgets >= 2.8 */

    TClassDefExtend(wxNotifyEvent,
                    wxCommandEvent) void wxNotifyEvent_Allow(TSelf(wxNotifyEvent) pObject);
TBool wxNotifyEvent_IsAllowed(TSelf(wxNotifyEvent) pObject);
void wxNotifyEvent_Veto(TSelf(wxNotifyEvent) pObject);

TClassDef(wxObject)

    TClassDef(wxObjectRefData)

        TClassDefExtend(wxOutputStream,
                        wxStreamBase) void wxOutputStream_Delete(TSelf(wxOutputStream) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxOutputStream_SeekO(TSelf(wxOutputStream) pObject, int pos, int mode);
int wxOutputStream_LastWrite(TSelf(wxOutputStream) pObject);
void wxOutputStream_PutC(TSelf(wxOutputStream) pObject, TChar character);
int wxOutputStream_Seek(TSelf(wxOutputStream) pObject, int pos, int mode);
void wxOutputStream_Sync(TSelf(wxOutputStream) pObject);
int wxOutputStream_Tell(TSelf(wxOutputStream) pObject);
void wxOutputStream_Write(TSelf(wxOutputStream) pObject, void* buffer, int size);

TClassDefExtend(wxPageSetupDialog, wxObject) TClass(wxPageSetupDialog)
    wxPageSetupDialog_Create(TClass(wxWindow) parent, TClass(wxPageSetupDialogData) data);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxPageSetupDialogData)
    wxPageSetupDialog_GetPageSetupDialogData(TSelf(wxPageSetupDialog) pObject);
void wxPageSetupDialog_GetPageSetupData(TSelf(wxPageSetupDialog) pObject,
                                        TClassRef(wxPageSetupDialogData) ref);
int wxPageSetupDialog_ShowModal(TSelf(wxPageSetupDialog) pObject);

TClassDefExtend(wxPageSetupDialogData,
                wxObject) void wxPageSetupDialogData_Assign(TSelf(wxPageSetupDialogData) pObject,
                                                            TClassRef(wxPageSetupDialogData) data);
void wxPageSetupDialogData_AssignData(TSelf(wxPageSetupDialogData) pObject,
                                      TClass(wxPrintData) printData);
void wxPageSetupDialogData_CalculateIdFromPaperSize(TSelf(wxPageSetupDialogData) pObject);
void wxPageSetupDialogData_CalculatePaperSizeFromId(TSelf(wxPageSetupDialogData) pObject);
TClass(wxPageSetupDialogData) wxPageSetupDialogData_Create();
TClass(wxPageSetupDialogData) wxPageSetupDialogData_CreateFromData(TClass(wxPrintData) printData);
void wxPageSetupDialogData_Delete(TSelf(wxPageSetupDialogData) pObject);
void wxPageSetupDialogData_EnableHelp(TSelf(wxPageSetupDialogData) pObject, TBool flag);
void wxPageSetupDialogData_EnableMargins(TSelf(wxPageSetupDialogData) pObject, TBool flag);
void wxPageSetupDialogData_EnableOrientation(TSelf(wxPageSetupDialogData) pObject, TBool flag);
void wxPageSetupDialogData_EnablePaper(TSelf(wxPageSetupDialogData) pObject, TBool flag);
void wxPageSetupDialogData_EnablePrinter(TSelf(wxPageSetupDialogData) pObject, TBool flag);
TBool wxPageSetupDialogData_GetDefaultInfo(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetDefaultMinMargins(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetEnableHelp(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetEnableMargins(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetEnableOrientation(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetEnablePaper(TSelf(wxPageSetupDialogData) pObject);
TBool wxPageSetupDialogData_GetEnablePrinter(TSelf(wxPageSetupDialogData) pObject);
TClassOwned(wxPoint)
    wxPageSetupDialogData_GetMarginBottomRight(TSelf(wxPageSetupDialogData) pObject);
TClassOwned(wxPoint) wxPageSetupDialogData_GetMarginTopLeft(TSelf(wxPageSetupDialogData) pObject);
TClassOwned(wxPoint)
    wxPageSetupDialogData_GetMinMarginBottomRight(TSelf(wxPageSetupDialogData) pObject);
TClassOwned(wxPoint)
    wxPageSetupDialogData_GetMinMarginTopLeft(TSelf(wxPageSetupDialogData) pObject);
int wxPageSetupDialogData_GetPaperId(TSelf(wxPageSetupDialogData) pObject);
TClassOwned(wxSize) wxPageSetupDialogData_GetPaperSize(TSelf(wxPageSetupDialogData) pObject);
void wxPageSetupDialogData_GetPrintData(TSelf(wxPageSetupDialogData) pObject,
                                        TClassRef(wxPrintData) ref);
void wxPageSetupDialogData_SetDefaultInfo(TSelf(wxPageSetupDialogData) pObject, TBool flag);
void wxPageSetupDialogData_SetDefaultMinMargins(TSelf(wxPageSetupDialogData) pObject, int flag);
void wxPageSetupDialogData_SetMarginBottomRight(TSelf(wxPageSetupDialogData) pObject, TPoint(x, y));
void wxPageSetupDialogData_SetMarginTopLeft(TSelf(wxPageSetupDialogData) pObject, TPoint(x, y));
void wxPageSetupDialogData_SetMinMarginBottomRight(TSelf(wxPageSetupDialogData) pObject,
                                                   TPoint(x, y));
void wxPageSetupDialogData_SetMinMarginTopLeft(TSelf(wxPageSetupDialogData) pObject, TPoint(x, y));
void wxPageSetupDialogData_SetPaperId(TSelf(wxPageSetupDialogData) pObject, void* id);
void wxPageSetupDialogData_SetPaperSize(TSelf(wxPageSetupDialogData) pObject, TSize(width, height));
void wxPageSetupDialogData_SetPaperSizeId(TSelf(wxPageSetupDialogData) pObject, int id);
void wxPageSetupDialogData_SetPrintData(TSelf(wxPageSetupDialogData) pObject,
                                        TClass(wxPrintData) printData);

TClassDefExtend(wxPaintDC, wxWindowDC) TClass(wxPaintDC) wxPaintDC_Create(TClass(wxWindow) win);
void wxPaintDC_Delete(TSelf(wxPaintDC) pObject);

TClassDefExtend(wxPaintEvent, wxEvent)

    TClassDefExtend(wxPalette, wxGDIObject) void wxPalette_Assign(TSelf(wxPalette) pObject,
                                                                  TClass(wxPalette) palette);
TClass(wxPalette) wxPalette_CreateDefault();
TClass(wxPalette) wxPalette_CreateRGB(int count, void* red, void* green, void* blue);
void wxPalette_Delete(TSelf(wxPalette) pObject);
int wxPalette_GetPixel(TSelf(wxPalette) pObject, TColorRGB(red, green, blue));
TBool wxPalette_GetRGB(TSelf(wxPalette) pObject, int pixel, void* red, void* green, void* blue);
TBool wxPalette_IsEqual(TSelf(wxPalette) pObject, TClass(wxPalette) palette);
TBool wxPalette_IsOk(TSelf(wxPalette) pObject);

TClassDefExtend(wxPaletteChangedEvent,
                wxEvent) void* wxPaletteChangedEvent_GetChangedWindow(TSelf(wxPaletteChangedEvent)
                                                                          pObject);
void wxPaletteChangedEvent_SetChangedWindow(TSelf(wxPaletteChangedEvent) pObject,
                                            TClass(wxWindow) win);

TClassDefExtend(wxPanel, wxWindow) TClass(wxPanel)
    wxPanel_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
void wxPanel_InitDialog(TSelf(wxPanel) pObject);
void wxPanel_SetFocus(TSelf(wxPanel) pObject);
void wxPanel_SetFocusIgnoringChildren(TSelf(wxPanel) pObject);
// Phase 5: the <Base>_SetOn spellings the portability matrix resolves an ovh
// row to.  The kwxPanel_* helper functions are declared in the kwxPanel block in
// include/kwx_helper_hooks.h.
EXPORT void wxPanel_SetOnTransferDataFromWindow(TSelf(wxPanel) pObject, void* pFunction);
EXPORT void wxPanel_SetOnTransferDataToWindow(TSelf(wxPanel) pObject, void* pFunction);
EXPORT void wxPanel_SetOnDoGetBestClientSize(TSelf(wxPanel) pObject, void* pFunction);
EXPORT void wxPanel_SetOnScrollWindow(TSelf(wxPanel) pObject, void* pFunction);

TClassDefExtend(wxPathList, wxArrayString)

    TClassDefExtend(wxPen, wxGDIObject) void wxPen_Assign(TSelf(wxPen) pObject, TClass(wxPen) pen);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxPathList_Add(TSelf(wxPathList) pObject, TClass(wxString) path);
TClass(wxString) wxPathList_FindValidPath(TSelf(wxPathList) pObject, TClass(wxString) filename);
TClass(wxPathList) wxPathList_Create();
void wxPathList_Delete(TSelf(wxPathList) pObject);
TClass(wxPen) wxPen_CreateDefault();
TClass(wxPen) wxPen_CreateFromBitmap(TClass(wxBitmap) stipple, int width);
TClass(wxPen) wxPen_CreateFromColour(TClass(wxColour) col, int width, int style);
// The result is a caller-owned heap copy; release it with wxPen_Delete.  The id
// is one of the exported PEN_STOCK_* constants.
TClass(wxPen) wxPen_CreateFromStock(int id);
void wxPen_Delete(TSelf(wxPen) pObject);
int wxPen_GetCap(TSelf(wxPen) pObject);
void wxPen_GetColour(TSelf(wxPen) pObject, TClassRef(wxColour) ref);
int wxPen_GetDashes(TSelf(wxPen) pObject, void* ptr);
int wxPen_GetJoin(TSelf(wxPen) pObject);
void wxPen_GetStipple(TSelf(wxPen) pObject, TClassRef(wxBitmap) ref);
int wxPen_GetStyle(TSelf(wxPen) pObject);
int wxPen_GetWidth(TSelf(wxPen) pObject);
TBool wxPen_IsEqual(TSelf(wxPen) pObject, TClass(wxPen) pen);
TBool wxPen_IsOk(TSelf(wxPen) pObject);
void wxPen_SetCap(TSelf(wxPen) pObject, int cap);
void wxPen_SetColour(TSelf(wxPen) pObject, TClass(wxColour) col);
void wxPen_SetColourSingle(TSelf(wxPen) pObject, TChar red, TChar green, TChar blue);
void wxPen_SetDashes(TSelf(wxPen) pObject, int nb_dashes, void* dash);
void wxPen_SetJoin(TSelf(wxPen) pObject, int join);
void wxPen_SetStipple(TSelf(wxPen) pObject, TClass(wxBitmap) stipple);
void wxPen_SetStyle(TSelf(wxPen) pObject, int style);
void wxPen_SetWidth(TSelf(wxPen) pObject, int width);

TClassDef(wxPoint) TClassOwned(wxPoint) wxPoint_Create(TPoint(xx, yy));
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxPoint_IsFullySpecified(TSelf(wxPoint) pObject);
void wxPoint_Delete(TSelf(wxPoint) pObject);
int wxPoint_GetX(TSelf(wxPoint) pObject);
int wxPoint_GetY(TSelf(wxPoint) pObject);
void wxPoint_SetX(TSelf(wxPoint) pObject, int width);
void wxPoint_SetY(TSelf(wxPoint) pObject, int height);

TClassDefExtend(wxPopupTransientWindow, wxPopupWindow)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxPopupTransientWindow helper (include/kwx_helper_hooks.h).
    EXPORT
    void wxPopupTransientWindow_SetOnPopup(TSelf(wxPopupTransientWindow) pObject, void* pFunction);
EXPORT void wxPopupTransientWindow_SetOnShow(TSelf(wxPopupTransientWindow) pObject,
                                             void* pFunction);
EXPORT void wxPopupTransientWindow_SetOnProcessLeftDown(TSelf(wxPopupTransientWindow) pObject,
                                                        void* pFunction);
EXPORT void wxPopupTransientWindow_SetOnOnDismiss(TSelf(wxPopupTransientWindow) pObject,
                                                  void* pFunction);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// Qualified, so a kwxPopupTransientWindow override is bypassed on a base call.
EXPORT TBool wxPopupTransientWindow_ProcessLeftDown(TSelf(wxPopupTransientWindow) pObject,
                                                    TClass(wxMouseEvent) event);

TClassDefExtend(wxPopupWindow, wxNonOwnedWindow)

    TClassDefExtend(wxPostScriptDC, wxDC) TClass(wxPostScriptDC)
        wxPostScriptDC_Create(TClass(wxPrintData) data);
void wxPostScriptDC_Delete(TSelf(wxPostScriptDC) self);
void wxPostScriptDC_SetResolution(TSelf(wxPostScriptDC) self, int ppi);
int wxPostScriptDC_GetResolution(TSelf(wxPostScriptDC) self);

TClassDefExtend(wxPreviewCanvas, wxScrolledWindow) TClass(wxPreviewCanvas)
    wxPreviewCanvas_Create(TClass(wxPrintPreview) preview, TClass(wxWindow) parent,
                           TRect(x, y, width, height), int style);

TClassDefExtend(wxPreviewControlBar, wxPanel) TClass(wxPreviewControlBar)
    wxPreviewControlBar_Create(void* preview, int buttons, TClass(wxWindow) parent, int x, int y,
                               int width, int height, int style);
void wxPreviewControlBar_Delete(TSelf(wxPreviewControlBar) pObject);
void wxPreviewControlBar_CreateButtons(TSelf(wxPreviewControlBar) pObject);
void wxPreviewControlBar_SetPageInfo(TSelf(wxPreviewControlBar) pObject, int minPage, int maxPage);
void wxPreviewControlBar_SetZoomControl(TSelf(wxPreviewControlBar) pObject, int zoom);
int wxPreviewControlBar_GetZoomControl(TSelf(wxPreviewControlBar) pObject);
void* wxPreviewControlBar_GetPrintPreview(TSelf(wxPreviewControlBar) pObject);

TClassDefExtend(wxPreviewFrame, wxFrame)

    TClassDefExtend(wxPrintData, wxObject) void wxPrintData_Assign(TSelf(wxPrintData) pObject,
                                                                   TClass(wxPrintData) data);
TClass(wxPrintData) wxPrintData_Create();
void wxPrintData_Delete(TSelf(wxPrintData) pObject);
TBool wxPrintData_GetCollate(TSelf(wxPrintData) pObject);
TBool wxPrintData_GetColour(TSelf(wxPrintData) pObject);
int wxPrintData_GetDuplex(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetFilename(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetFontMetricPath(TSelf(wxPrintData) pObject);
int wxPrintData_GetNoCopies(TSelf(wxPrintData) pObject);
int wxPrintData_GetOrientation(TSelf(wxPrintData) pObject);
int wxPrintData_GetPaperId(TSelf(wxPrintData) pObject);
TClassOwned(wxSize) wxPrintData_GetPaperSize(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetPreviewCommand(TSelf(wxPrintData) pObject);
int wxPrintData_GetPrintMode(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetPrinterCommand(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetPrinterName(TSelf(wxPrintData) pObject);
TClass(wxString) wxPrintData_GetPrinterOptions(TSelf(wxPrintData) pObject);
double wxPrintData_GetPrinterScaleX(TSelf(wxPrintData) pObject);
double wxPrintData_GetPrinterScaleY(TSelf(wxPrintData) pObject);
int wxPrintData_GetPrinterTranslateX(TSelf(wxPrintData) pObject);
int wxPrintData_GetPrinterTranslateY(TSelf(wxPrintData) pObject);
int wxPrintData_GetQuality(TSelf(wxPrintData) pObject);
void wxPrintData_SetCollate(TSelf(wxPrintData) pObject, TBoolInt flag);
void wxPrintData_SetColour(TSelf(wxPrintData) pObject, TBoolInt colour);
void wxPrintData_SetDuplex(TSelf(wxPrintData) pObject, int duplex);
void wxPrintData_SetFilename(TSelf(wxPrintData) pObject, TClass(wxString) filename);
void wxPrintData_SetFontMetricPath(TSelf(wxPrintData) pObject, TClass(wxString) path);
void wxPrintData_SetNoCopies(TSelf(wxPrintData) pObject, int value);
// void       wxPrintData_SetOrientation( TSelf(wxPrintData) pObject,
// wxPrintOrientation orient );
void wxPrintData_SetOrientation(TSelf(wxPrintData) pObject, int orient);
void wxPrintData_SetPaperId(TSelf(wxPrintData) pObject, int sizeId);
void wxPrintData_SetPaperSize(TSelf(wxPrintData) pObject, TSize(width, height));
void wxPrintData_SetPreviewCommand(TSelf(wxPrintData) pObject, TClass(wxCommand) command);
void wxPrintData_SetPrintMode(TSelf(wxPrintData) pObject, int printMode);
void wxPrintData_SetPrinterCommand(TSelf(wxPrintData) pObject, TClass(wxCommand) command);
void wxPrintData_SetPrinterName(TSelf(wxPrintData) pObject, TClass(wxString) name);
void wxPrintData_SetPrinterOptions(TSelf(wxPrintData) pObject, TClass(wxString) options);
void wxPrintData_SetPrinterScaleX(TSelf(wxPrintData) pObject, double x);
void wxPrintData_SetPrinterScaleY(TSelf(wxPrintData) pObject, double y);
void wxPrintData_SetPrinterScaling(TSelf(wxPrintData) pObject, double x, double y);
void wxPrintData_SetPrinterTranslateX(TSelf(wxPrintData) pObject, int x);
void wxPrintData_SetPrinterTranslateY(TSelf(wxPrintData) pObject, int y);
void wxPrintData_SetPrinterTranslation(TSelf(wxPrintData) pObject, TPoint(x, y));
void wxPrintData_SetQuality(TSelf(wxPrintData) pObject, int quality);

TClassDefExtend(wxPostScriptPrintNativeData, wxObject) TClass(wxPostScriptPrintNativeData)
    wxPostScriptPrintNativeData_Create();
void wxPostScriptPrintNativeData_Delete(TSelf(wxPostScriptPrintNativeData) pObject);

TClassDefExtend(wxPrintDialog, wxDialog) TClass(wxPrintDialog)
    wxPrintDialog_Create(TClass(wxWindow) parent, TClass(wxPrintDialogData) data);
TClass(wxDC) wxPrintDialog_GetPrintDC(TSelf(wxPrintDialog) pObject);
void wxPrintDialog_GetPrintData(TSelf(wxPrintDialog) pObject, TClassRef(wxPrintData) ref);
TClass(wxPrintDialogData) wxPrintDialog_GetPrintDialogData(TSelf(wxPrintDialog) pObject);

TClassDefExtend(wxPrintDialogData,
                wxObject) void wxPrintDialogData_Assign(TSelf(wxPrintDialogData) pObject,
                                                        TClass(wxPrintDialogData) data);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxPrintDialogData_EnableCurrentPage(TSelf(wxPrintDialogData) pObject, TBool flag);
TBool wxPrintDialogData_GetCurrentPage(TSelf(wxPrintDialogData) pObject);
void wxPrintDialogData_AssignData(TSelf(wxPrintDialogData) pObject, TClass(wxPrintData) data);
TClass(wxPrintDialogData) wxPrintDialogData_CreateDefault();
TClass(wxPrintDialogData) wxPrintDialogData_CreateFromData(TClass(wxPrintData) printData);
void wxPrintDialogData_Delete(TSelf(wxPrintDialogData) pObject);
void wxPrintDialogData_EnableHelp(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_EnablePageNumbers(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_EnablePrintToFile(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_EnableSelection(TSelf(wxPrintDialogData) pObject, TBool flag);
int wxPrintDialogData_GetAllPages(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetCollate(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetEnableHelp(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetEnablePageNumbers(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetEnablePrintToFile(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetEnableSelection(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetFromPage(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetMaxPage(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetMinPage(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetNoCopies(TSelf(wxPrintDialogData) pObject);
void wxPrintDialogData_GetPrintData(TSelf(wxPrintDialogData) pObject, TClassRef(wxPrintData) ref);
TBool wxPrintDialogData_GetPrintToFile(TSelf(wxPrintDialogData) pObject);
TBool wxPrintDialogData_GetSelection(TSelf(wxPrintDialogData) pObject);
int wxPrintDialogData_GetToPage(TSelf(wxPrintDialogData) pObject);
void wxPrintDialogData_SetAllPages(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_SetCollate(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_SetFromPage(TSelf(wxPrintDialogData) pObject, int value);
void wxPrintDialogData_SetMaxPage(TSelf(wxPrintDialogData) pObject, int value);
void wxPrintDialogData_SetMinPage(TSelf(wxPrintDialogData) pObject, int value);
void wxPrintDialogData_SetNoCopies(TSelf(wxPrintDialogData) pObject, int value);
void wxPrintDialogData_SetPrintData(TSelf(wxPrintDialogData) pObject,
                                    TClass(wxPrintData) printData);
void wxPrintDialogData_SetPrintToFile(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_SetSelection(TSelf(wxPrintDialogData) pObject, TBool flag);
void wxPrintDialogData_SetToPage(TSelf(wxPrintDialogData) pObject, int value);

TClassDefExtend(wxPrintPreview, wxObject) TClass(wxPrintPreview)
    wxPrintPreview_CreateFromData(TClass(wxPrintout) printout,
                                  TClass(wxPrintout) printoutForPrinting, TClass(wxPrintData) data);
TClass(wxPrintPreview) wxPrintPreview_CreateFromDialogData(TClass(wxPrintout) printout,
                                                           TClass(wxPrintout) printoutForPrinting,
                                                           TClass(wxPrintDialogData) data);
void wxPrintPreview_Delete(TSelf(wxPrintPreview) pObject);
void wxPrintPreview_DetermineScaling(TSelf(wxPrintPreview) pObject);
TBool wxPrintPreview_DrawBlankPage(TSelf(wxPrintPreview) pObject, TClass(wxPreviewCanvas) canvas,
                                   TClass(wxDC) dc);
TClass(wxPreviewCanvas) wxPrintPreview_GetCanvas(TSelf(wxPrintPreview) pObject);
int wxPrintPreview_GetCurrentPage(TSelf(wxPrintPreview) pObject);
TClass(wxFrame) wxPrintPreview_GetFrame(TSelf(wxPrintPreview) pObject);
int wxPrintPreview_GetMaxPage(TSelf(wxPrintPreview) pObject);
int wxPrintPreview_GetMinPage(TSelf(wxPrintPreview) pObject);
void wxPrintPreview_GetPrintDialogData(TSelf(wxPrintPreview) pObject,
                                       TClassRef(wxPrintDialogData) ref);
TClass(wxPrintout) wxPrintPreview_GetPrintout(TSelf(wxPrintPreview) pObject);
TClass(wxPrintout) wxPrintPreview_GetPrintoutForPrinting(TSelf(wxPrintPreview) pObject);
int wxPrintPreview_GetZoom(TSelf(wxPrintPreview) pObject);
TBool wxPrintPreview_IsOk(TSelf(wxPrintPreview) pObject);
TBool wxPrintPreview_PaintPage(TSelf(wxPrintPreview) pObject, TClass(wxPrintPreview) canvas,
                               TClass(wxDC) dc);
TBool wxPrintPreview_Print(TSelf(wxPrintPreview) pObject, TBool interactive);
TBool wxPrintPreview_RenderPage(TSelf(wxPrintPreview) pObject, int pageNum);
void wxPrintPreview_SetCanvas(TSelf(wxPrintPreview) pObject, TClass(wxPreviewCanvas) canvas);
TBool wxPrintPreview_SetCurrentPage(TSelf(wxPrintPreview) pObject, int pageNum);
void wxPrintPreview_SetFrame(TSelf(wxPrintPreview) pObject, TClass(wxFrame) frame);
void wxPrintPreview_SetOk(TSelf(wxPrintPreview) pObject, TBool isOk);
void wxPrintPreview_SetPrintout(TSelf(wxPrintPreview) pObject, TClass(wxPrintout) printout);
void wxPrintPreview_SetZoom(TSelf(wxPrintPreview) pObject, int percent);

TClassDefExtend(wxPrinter, wxObject) TClass(wxPrinter)
    wxPrinter_Create(TClass(wxPrintDialogData) data);
TClass(wxWindow) wxPrinter_CreateAbortWindow(TSelf(wxPrinter) pObject, TClass(wxWindow) parent,
                                             TClass(wxPrintout) printout);
void wxPrinter_Delete(TSelf(wxPrinter) pObject);
TBool wxPrinter_GetAbort(TSelf(wxPrinter) pObject);
int wxPrinter_GetLastError(TSelf(wxPrinter) pObject);
void wxPrinter_GetPrintDialogData(TSelf(wxPrinter) pObject, TClassRef(wxPrintDialogData) ref);
TBool wxPrinter_Print(TSelf(wxPrinter) pObject, TClass(wxWindow) parent,
                      TClass(wxPrintout) printout, TBool prompt);
TClass(wxDC) wxPrinter_PrintDialog(TSelf(wxPrinter) pObject, TClass(wxWindow) parent);
void wxPrinter_ReportError(TSelf(wxPrinter) pObject, TClass(wxWindow) parent,
                           TClass(wxPrintout) printout, TClass(wxString) message);
TBool wxPrinter_Setup(TSelf(wxPrinter) pObject, TClass(wxWindow) parent);

TClassDefExtend(wxPrinterDC, wxDC) TClass(wxPrinterDC) wxPrinterDC_Create(TClass(wxPrintData) data);
void wxPrinterDC_Delete(TSelf(wxPrinterDC) self);
TClassOwned(wxRect) wxPrinterDC_GetPaperRect(TSelf(wxPrinterDC) self);

TClassDefExtend(wxPrintout, wxObject)

    TClassDefExtend(wxPrivateDropTarget, wxDropTarget)

        TClassDefExtend(wxProcess,
                        wxEvtHandler) void wxProcess_CloseOutput(TSelf(wxProcess) pObject);
TClass(wxProcess) wxProcess_CreateDefault(TClass(wxEvtHandler) parent, int id);
TClass(wxProcess) wxProcess_CreateRedirect(TClass(wxEvtHandler) parent, TBool redirect);
void wxProcess_Delete(TSelf(wxProcess) pObject);
void wxProcess_Detach(TSelf(wxProcess) pObject);
TClass(wxInputStream) wxProcess_GetErrorStream(TSelf(wxProcess) pObject);
TClass(wxInputStream) wxProcess_GetInputStream(TSelf(wxProcess) pObject);
TClass(wxOutputStream) wxProcess_GetOutputStream(TSelf(wxProcess) pObject);
TBool wxProcess_IsRedirected(TSelf(wxProcess) pObject);
void wxProcess_Redirect(TSelf(wxProcess) pObject);

TClassDefExtend(wxProcessEvent,
                wxEvent) int wxProcessEvent_GetExitCode(TSelf(wxProcessEvent) pObject);
int wxProcessEvent_GetPid(TSelf(wxProcessEvent) pObject);

TClassDefExtend(wxPropertyGridManager, wxPanel) TClass(wxPropertyGridManager)
    wxPropertyGridManager_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                                 int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
int wxPropertyGridManager_GetColumnCount(TSelf(wxPropertyGridManager) pObject, int page);
void wxPropertyGridManager_SetColumnCount(TSelf(wxPropertyGridManager) pObject, int colCount,
                                          int page);
void wxPropertyGridManager_SetColumnTitle(TSelf(wxPropertyGridManager) pObject, int idx,
                                          TClass(wxString) title);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_AddPage(TSelf(wxPropertyGridManager) pObject, TClass(wxString) label,
                                  TClass(wxBitmapBundle) bmp);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_InsertPage(TSelf(wxPropertyGridManager) pObject, int index,
                                     TClass(wxString) label, TClass(wxBitmapBundle) bmp);
TBool wxPropertyGridManager_RemovePage(TSelf(wxPropertyGridManager) pObject, int page);
void wxPropertyGridManager_ClearPage(TSelf(wxPropertyGridManager) pObject, int page);
int wxPropertyGridManager_GetPageCount(TSelf(wxPropertyGridManager) pObject);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_GetPage(TSelf(wxPropertyGridManager) pObject, unsigned int index);
int wxPropertyGridManager_GetPageByName(TSelf(wxPropertyGridManager) pObject,
                                        TClass(wxString) name);
TClass(wxString) wxPropertyGridManager_GetPageName(TSelf(wxPropertyGridManager) pObject, int index);
int wxPropertyGridManager_GetSelectedPage(TSelf(wxPropertyGridManager) pObject);
void wxPropertyGridManager_SelectPage(TSelf(wxPropertyGridManager) pObject, int index);
void wxPropertyGridManager_SelectPageByLabel(TSelf(wxPropertyGridManager) pObject,
                                             TClass(wxString) label);
TClass(wxPropertyGrid) wxPropertyGridManager_GetGrid(TSelf(wxPropertyGridManager) pObject);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_GetCurrentPage(TSelf(wxPropertyGridManager) pObject);
TClass(wxToolBar) wxPropertyGridManager_GetToolBar(TSelf(wxPropertyGridManager) pObject);
void wxPropertyGridManager_SetDescBoxHeight(TSelf(wxPropertyGridManager) pObject, int descBoxHeight,
                                            TBool refresh);
int wxPropertyGridManager_GetDescBoxHeight(TSelf(wxPropertyGridManager) pObject);
void wxPropertyGridManager_ShowHeader(TSelf(wxPropertyGridManager) pObject, TBool show);
TBool wxPropertyGridManager_IsAnyModified(TSelf(wxPropertyGridManager) pObject);
TBool wxPropertyGridManager_IsPageModified(TSelf(wxPropertyGridManager) pObject, size_t index);
void wxPropertyGridManager_Clear(TSelf(wxPropertyGridManager) pObject);

TClassDefExtend(wxPropertyGridPage,
                wxEvtHandler) void wxPropertyGridPage_Clear(TSelf(wxPropertyGridPage) pObject);
int wxPropertyGridPage_GetIndex(TSelf(wxPropertyGridPage) pObject);
TClass(wxPGProperty) wxPropertyGridPage_GetRoot(TSelf(wxPropertyGridPage) pObject);
int wxPropertyGridPage_GetSplitterPosition(TSelf(wxPropertyGridPage) pObject, int col);
void wxPropertyGridPage_SetSplitterPosition(TSelf(wxPropertyGridPage) pObject, int splitterPos,
                                            int col);

TClassDefExtend(wxPropertySheetDialog, wxDialog) TClass(wxPropertySheetDialog)
    wxPropertySheetDialog_Create(TClass(wxWindow) parent, int id, TClass(wxString) title, int x,
                                 int y, int width, int height, int style);
TClass(wxPropertySheetDialog) wxPropertySheetDialog_CreateDefault();
TBool wxPropertySheetDialog_CreateEx(TSelf(wxPropertySheetDialog) pObject, TClass(wxWindow) parent,
                                     int id, TClass(wxString) title, TPoint(x, y),
                                     TSize(width, height), int style);
void wxPropertySheetDialog_CreateButtons(TSelf(wxPropertySheetDialog) pObject, int flags);
TClass(wxBookCtrlBase) wxPropertySheetDialog_GetBookCtrl(TSelf(wxPropertySheetDialog) pObject);
TClass(wxSizer) wxPropertySheetDialog_GetInnerSizer(TSelf(wxPropertySheetDialog) pObject);
void wxPropertySheetDialog_SetInnerSizer(TSelf(wxPropertySheetDialog) pObject,
                                         TClass(wxSizer) sizer);
void wxPropertySheetDialog_LayoutDialog(TSelf(wxPropertySheetDialog) pObject, int centreFlags);
int wxPropertySheetDialog_GetSheetStyle(TSelf(wxPropertySheetDialog) pObject);
void wxPropertySheetDialog_SetSheetStyle(TSelf(wxPropertySheetDialog) pObject, int style);
int wxPropertySheetDialog_GetSheetOuterBorder(TSelf(wxPropertySheetDialog) pObject);
void wxPropertySheetDialog_SetSheetOuterBorder(TSelf(wxPropertySheetDialog) pObject, int border);
int wxPropertySheetDialog_GetSheetInnerBorder(TSelf(wxPropertySheetDialog) pObject);
void wxPropertySheetDialog_SetSheetInnerBorder(TSelf(wxPropertySheetDialog) pObject, int border);

// Style constants
int expPROPSHEET_DEFAULT();
int expPROPSHEET_NOTEBOOK();
int expPROPSHEET_TOOLBOOK();
int expPROPSHEET_CHOICEBOOK();
int expPROPSHEET_LISTBOOK();
int expPROPSHEET_BUTTONTOOLBOOK();
int expPROPSHEET_TREEBOOK();
int expPROPSHEET_SHRINKTOFIT();

TClassDefExtend(wxProgressDialog, wxDialog)

    TClassDefExtend(wxProtocol, wxSocketClient)

        TClassDefExtend(wxQuantize, wxObject) TClass(wxQuantize) wxQuantize_Create();
void wxQuantize_Delete(TSelf(wxQuantize) pObject);
TBool wxQuantize_Quantize(TClass(wxImage) src, TClass(wxImage) dest, int desiredNoColours,
                          int flags);

TClassDefExtend(wxQueryCol, wxObject)

    TClassDefExtend(wxQueryField, wxObject)

        TClassDefExtend(wxQueryLayoutInfoEvent, wxEvent) TClass(wxQueryLayoutInfoEvent)
            wxQueryLayoutInfoEvent_Create(int id);
int wxQueryLayoutInfoEvent_GetAlignment(TSelf(wxQueryLayoutInfoEvent) pObject);
int wxQueryLayoutInfoEvent_GetFlags(TSelf(wxQueryLayoutInfoEvent) pObject);
int wxQueryLayoutInfoEvent_GetOrientation(TSelf(wxQueryLayoutInfoEvent) pObject);
int wxQueryLayoutInfoEvent_GetRequestedLength(TSelf(wxQueryLayoutInfoEvent) pObject);
TClassOwned(wxSize) wxQueryLayoutInfoEvent_GetSize(TSelf(wxQueryLayoutInfoEvent) pObject);
void wxQueryLayoutInfoEvent_SetAlignment(TSelf(wxQueryLayoutInfoEvent) pObject, int align);
void wxQueryLayoutInfoEvent_SetFlags(TSelf(wxQueryLayoutInfoEvent) pObject, int flags);
void wxQueryLayoutInfoEvent_SetOrientation(TSelf(wxQueryLayoutInfoEvent) pObject, int orient);
void wxQueryLayoutInfoEvent_SetRequestedLength(TSelf(wxQueryLayoutInfoEvent) pObject, int length);
void wxQueryLayoutInfoEvent_SetSize(TSelf(wxQueryLayoutInfoEvent) pObject, TSize(width, height));

TClassDefExtend(wxQueryNewPaletteEvent, wxEvent) TBool
    wxQueryNewPaletteEvent_GetPaletteRealized(TSelf(wxQueryNewPaletteEvent) pObject);
void wxQueryNewPaletteEvent_SetPaletteRealized(TSelf(wxQueryNewPaletteEvent) pObject,
                                               TBool realized);

TClassDefExtend(wxRadioBox, wxControl) TClass(wxRadioBox)
    wxRadioBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                      TRect(left, top, width, height), TArrayString(n, strings), int dimension,
                      int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxRadioBox_Enable(TSelf(wxRadioBox) pObject, unsigned int n, TBool enable);
TBool wxRadioBox_Show(TSelf(wxRadioBox) pObject, unsigned int n, TBool show);
void wxRadioBox_EnableItem(TSelf(wxRadioBox) pObject, int item, TBool enable);
int wxRadioBox_FindString(TSelf(wxRadioBox) pObject, TClass(wxString) str);
TClass(wxString) wxRadioBox_GetItemLabel(TSelf(wxRadioBox) pObject, int item);
int wxRadioBox_GetNumberOfRowsOrCols(TSelf(wxRadioBox) pObject);
int wxRadioBox_GetSelection(TSelf(wxRadioBox) pObject);
TClass(wxString) wxRadioBox_GetStringSelection(TSelf(wxRadioBox) pObject);
int wxRadioBox_Number(TSelf(wxRadioBox) pObject);
void wxRadioBox_SetItemLabel(TSelf(wxRadioBox) pObject, int item, TClass(wxString) label);
void wxRadioBox_SetNumberOfRowsOrCols(TSelf(wxRadioBox) pObject, int count);
void wxRadioBox_SetSelection(TSelf(wxRadioBox) pObject, int selection);
void wxRadioBox_SetStringSelection(TSelf(wxRadioBox) pObject, TClass(wxString) str);
void wxRadioBox_ShowItem(TSelf(wxRadioBox) pObject, int item, TBool show);
int wxRadioBox_GetColumnCount(TSelf(wxRadioBox) pObject);
int wxRadioBox_GetRowCount(TSelf(wxRadioBox) pObject);
TBool wxRadioBox_IsItemEnabled(TSelf(wxRadioBox) pObject, int item);
TBool wxRadioBox_IsItemShown(TSelf(wxRadioBox) pObject, int item);
int wxRadioBox_GetCount(TSelf(wxRadioBox) pObject);

// wxRadioBox's own name for SetItemLabel() is SetString() (wx/radiobox.h).  The bound export
// is wxRadioBox_SetItemLabel, so this companion makes the documented name reachable.
void wxRadioBox_SetString(TSelf(wxRadioBox) pObject, int item, TClass(wxString) label);

TClassDefExtend(wxRadioButton, wxControl) TClass(wxRadioButton)
    wxRadioButton_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                         TRect(left, top, width, height), int style);
TBool wxRadioButton_GetValue(TSelf(wxRadioButton) pObject);
void wxRadioButton_SetValue(TSelf(wxRadioButton) pObject, TBool value);

TClassDefExtend(wxRearrangeCtrl, wxPanel) TClass(wxRearrangeCtrl)
    wxRearrangeCtrl_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                           TClass(wxArrayInt) order, TClass(wxArrayString) items, int style);
TClassOwned(wxArrayInt) wxRearrangeCtrl_GetCurrentOrder(TSelf(wxRearrangeCtrl) self);
TClass(wxRearrangeList) wxRearrangeCtrl_GetList(TSelf(wxRearrangeCtrl) self);
TBool wxRearrangeCtrl_CanMoveCurrentUp(TSelf(wxRearrangeCtrl) self);
TBool wxRearrangeCtrl_CanMoveCurrentDown(TSelf(wxRearrangeCtrl) self);
TBool wxRearrangeCtrl_MoveCurrentUp(TSelf(wxRearrangeCtrl) self);
TBool wxRearrangeCtrl_MoveCurrentDown(TSelf(wxRearrangeCtrl) self);

TClassDefExtend(wxRibbonBar, wxRibbonControl) TClass(wxRibbonBar)
    wxRibbonBar_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxRibbonBar_AddPageHighlight(TSelf(wxRibbonBar) pObject, size_t page, TBool highlight);
TBool wxRibbonBar_ArePanelsShown(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_HidePage(TSelf(wxRibbonBar) pObject, size_t page);
void wxRibbonBar_SetHelpButtonKeyTip(TSelf(wxRibbonBar) pObject, TClass(wxString) keytip);
void wxRibbonBar_SetPageKeyTip(TSelf(wxRibbonBar) pObject, size_t page, TClass(wxString) keytip);
void wxRibbonBar_SetTabCtrlMargins(TSelf(wxRibbonBar) pObject, int left, int right);
void wxRibbonBar_SetToggleButtonKeyTip(TSelf(wxRibbonBar) pObject, TClass(wxString) keytip);
void wxRibbonBar_ShowPage(TSelf(wxRibbonBar) pObject, size_t page, TBool show);
void wxRibbonBar_ShowPanels(TSelf(wxRibbonBar) pObject, int mode);
void wxRibbonBar_DismissExpandedPanel(TSelf(wxRibbonBar) self);
TClass(wxRibbonPage) wxRibbonBar_GetPage(TSelf(wxRibbonBar) self, int index);
size_t wxRibbonBar_GetPageCount(TSelf(wxRibbonBar) self);
TBool wxRibbonBar_DeletePage(TSelf(wxRibbonBar) self, size_t index);
void wxRibbonBar_ClearPages(TSelf(wxRibbonBar) self);
int wxRibbonBar_GetActivePage(TSelf(wxRibbonBar) self);
void wxRibbonBar_SetActivePage_ByIndex(TSelf(wxRibbonBar) self, size_t page);
void wxRibbonBar_SetActivePage_ByPtr(TSelf(wxRibbonBar) self, TClass(wxRibbonPage) page);
TBool wxRibbonBar_Realize(TSelf(wxRibbonBar) self);
void wxRibbonBar_SetArtProvider(TSelf(wxRibbonBar) self, TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonBar_GetArtProvider(TSelf(wxRibbonBar) self);

TClassDefExtend(wxRibbonPage, wxRibbonControl) TClass(wxRibbonPage)
    wxRibbonPage_Create(TClass(wxRibbonBar) parent, int id, TClass(wxString) label,
                        TClass(wxBitmap) icon, int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxRibbonPage_GetPanel(TSelf(wxRibbonPage) pObject, int n);
size_t wxRibbonPage_GetPanelCount(TSelf(wxRibbonPage) pObject);
void wxRibbonPage_SetSizeWithScrollButtonAdjustment(TSelf(wxRibbonPage) pObject, int x, int y,
                                                    int width, int height);
void wxRibbonPage_DismissExpandedPanel(TSelf(wxRibbonPage) self);
TBool wxRibbonPage_ScrollLines(TSelf(wxRibbonPage) self, int lines);
TBool wxRibbonPage_ScrollPixels(TSelf(wxRibbonPage) self, int pixels);
TClass(wxString) wxRibbonPage_GetLabel(TSelf(wxRibbonPage) self);
TBool wxRibbonPage_Realize(TSelf(wxRibbonPage) self);
TClassOwned(wxSize) wxRibbonPage_GetMinSize(TSelf(wxRibbonPage) self);
void wxRibbonPage_SetArtProvider(TSelf(wxRibbonPage) self, TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonPage_GetArtProvider(TSelf(wxRibbonPage) self);

TClassDefExtend(wxRibbonPanel, wxRibbonControl) TClass(wxRibbonPanel)
    wxRibbonPanel_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                         TClass(wxBitmap) icon, TRect(x, y, width, height), int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxRibbonPanel_SetExtButtonKeyTip(TSelf(wxRibbonPanel) pObject, TClass(wxString) keytip);
TClass(wxString) wxRibbonPanel_GetLabel(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_IsMinimised(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_IsMinimised_AtSize(TSelf(wxRibbonPanel) self, int width, int height);
TBool wxRibbonPanel_IsHovered(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_IsExtButtonHovered(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_CanAutoMinimise(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_ShowExpanded(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_HideExpanded(TSelf(wxRibbonPanel) self);
TBool wxRibbonPanel_Realize(TSelf(wxRibbonPanel) self);
TClassOwned(wxSize) wxRibbonPanel_GetMinSize(TSelf(wxRibbonPanel) self);
void wxRibbonPanel_SetArtProvider(TSelf(wxRibbonPanel) self, TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonPanel_GetArtProvider(TSelf(wxRibbonPanel) self);

TClassDefExtend(wxRibbonButtonBar, wxRibbonControl) TClass(wxRibbonButtonBar)
    wxRibbonButtonBar_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                             int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxRibbonButtonBar_SetButtonTextMinWidth(TSelf(wxRibbonButtonBar) pObject, int button_id,
                                             int min_width_medium, int min_width_large);
void wxRibbonButtonBar_SetDropdownKeyTip(TSelf(wxRibbonButtonBar) pObject, int button_id,
                                         TClass(wxString) keytip);
void wxRibbonButtonBar_SetKeyTip(TSelf(wxRibbonButtonBar) pObject, int button_id,
                                 TClass(wxString) keytip);
void wxRibbonButtonBar_ToggleButton(TSelf(wxRibbonButtonBar) pObject, int button_id, TBool checked);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_AddButton(TSelf(wxRibbonButtonBar) self, int button_id,
                                TClass(wxString) label, TClass(wxBitmap) bitmap,
                                TClass(wxString) help_string, int kind,
                                TClass(wxBitmap) bitmap_small, TClass(wxBitmap) bitmap_disabled,
                                TClass(wxBitmap) bitmap_small_disabled);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_AddDropdownButton(TSelf(wxRibbonButtonBar) self, int button_id,
                                        TClass(wxString) label, TClass(wxBitmap) bitmap,
                                        TClass(wxString) help_string);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_AddHybridButton(TSelf(wxRibbonButtonBar) self, int button_id,
                                      TClass(wxString) label, TClass(wxBitmap) bitmap,
                                      TClass(wxString) help_string);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_AddToggleButton(TSelf(wxRibbonButtonBar) self, int button_id,
                                      TClass(wxString) label, TClass(wxBitmap) bitmap,
                                      TClass(wxString) help_string);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_InsertButton(TSelf(wxRibbonButtonBar) self, size_t pos, int button_id,
                                   TClass(wxString) label, TClass(wxBitmap) bitmap,
                                   TClass(wxString) help_string, int kind,
                                   TClass(wxBitmap) bitmap_small, TClass(wxBitmap) bitmap_disabled,
                                   TClass(wxBitmap) bitmap_small_disabled);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_InsertDropdownButton(TSelf(wxRibbonButtonBar) self, size_t pos, int button_id,
                                           TClass(wxString) label, TClass(wxBitmap) bitmap,
                                           TClass(wxString) help_string);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_InsertHybridButton(TSelf(wxRibbonButtonBar) self, size_t pos, int button_id,
                                         TClass(wxString) label, TClass(wxBitmap) bitmap,
                                         TClass(wxString) help_string);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_InsertToggleButton(TSelf(wxRibbonButtonBar) self, size_t pos, int button_id,
                                         TClass(wxString) label, TClass(wxBitmap) bitmap,
                                         TClass(wxString) help_string);
void wxRibbonButtonBar_ClearButtons(TSelf(wxRibbonButtonBar) self);
TBool wxRibbonButtonBar_DeleteButton(TSelf(wxRibbonButtonBar) self, int button_id);
void wxRibbonButtonBar_EnableButton(TSelf(wxRibbonButtonBar) self, int button_id, TBool enable);
void wxRibbonButtonBar_SetButtonIcon(TSelf(wxRibbonButtonBar) self, int button_id,
                                     TClass(wxBitmap) bitmap, TClass(wxBitmap) bitmap_small,
                                     TClass(wxBitmap) bitmap_disabled,
                                     TClass(wxBitmap) bitmap_small_disabled);
void wxRibbonButtonBar_SetButtonText(TSelf(wxRibbonButtonBar) self, int button_id,
                                     TClass(wxString) label);
void wxRibbonButtonBar_SetButtonTextMinWidth_Int(TSelf(wxRibbonButtonBar) self, int button_id,
                                                 int min_width_medium, int min_width_large);
void wxRibbonButtonBar_SetButtonTextMinWidth_String(TSelf(wxRibbonButtonBar) self, int button_id,
                                                    TClass(wxString) label);
void wxRibbonButtonBar_SetButtonMinSizeClass(TSelf(wxRibbonButtonBar) self, int button_id,
                                             int min_class);
void wxRibbonButtonBar_SetButtonMaxSizeClass(TSelf(wxRibbonButtonBar) self, int button_id,
                                             int max_class);
size_t wxRibbonButtonBar_GetButtonCount(TSelf(wxRibbonButtonBar) self);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_GetItem(TSelf(wxRibbonButtonBar) self, size_t index);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBar_GetItemById(TSelf(wxRibbonButtonBar) self, int button_id);
int wxRibbonButtonBar_GetItemId(TSelf(wxRibbonButtonBar) self,
                                TClass(wxRibbonButtonBarButtonBase) button);
void wxRibbonButtonBar_GetItemRect(TSelf(wxRibbonButtonBar) self, int button_id,
                                   TRectOut(x, y, width, height));
TClass(wxRibbonButtonBarButtonBase) wxRibbonButtonBar_GetActiveItem(TSelf(wxRibbonButtonBar) self);
TClass(wxRibbonButtonBarButtonBase) wxRibbonButtonBar_GetHoveredItem(TSelf(wxRibbonButtonBar) self);
void wxRibbonButtonBar_SetItemClientData(TSelf(wxRibbonButtonBar) self,
                                         TClass(wxRibbonButtonBarButtonBase) item, void* data);
void* wxRibbonButtonBar_GetItemClientData(TSelf(wxRibbonButtonBar) self,
                                          TClass(wxRibbonButtonBarButtonBase) item);
void wxRibbonButtonBar_SetShowToolTipsForDisabled(TSelf(wxRibbonButtonBar) self, TBool show);
TBool wxRibbonButtonBar_GetShowToolTipsForDisabled(TSelf(wxRibbonButtonBar) self);
TBool wxRibbonButtonBar_Realize(TSelf(wxRibbonButtonBar) self);
void wxRibbonButtonBar_SetArtProvider(TSelf(wxRibbonButtonBar) self,
                                      TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonButtonBar_GetArtProvider(TSelf(wxRibbonButtonBar) self);

TClassDefExtend(wxRibbonGallery, wxRibbonControl) TClass(wxRibbonGallery)
    wxRibbonGallery_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxRibbonGallery_GetItemClientObject(TSelf(wxRibbonGallery) pObject, void* item);
void wxRibbonGallery_SetItemClientObject(TSelf(wxRibbonGallery) pObject, void* item, void* data);
void wxRibbonGallery_SetKeyTip(TSelf(wxRibbonGallery) pObject, TClass(wxString) keytip);
TClass(wxRibbonGalleryItem)
    wxRibbonGallery_Append(TSelf(wxRibbonGallery) self, TClass(wxBitmap) bitmap, int id);
TClass(wxRibbonGalleryItem)
    wxRibbonGallery_Append_WithClientData(TSelf(wxRibbonGallery) self, TClass(wxBitmap) bitmap,
                                          int id, void* clientData);
void wxRibbonGallery_Clear(TSelf(wxRibbonGallery) self);
TBool wxRibbonGallery_IsEmpty(TSelf(wxRibbonGallery) self);
unsigned int wxRibbonGallery_GetCount(TSelf(wxRibbonGallery) self);
TClass(wxRibbonGalleryItem)
    wxRibbonGallery_GetItem(TSelf(wxRibbonGallery) self, unsigned int index);
void wxRibbonGallery_SetSelection(TSelf(wxRibbonGallery) self, TClass(wxRibbonGalleryItem) item);
TClass(wxRibbonGalleryItem) wxRibbonGallery_GetSelection(TSelf(wxRibbonGallery) self);
TClass(wxRibbonGalleryItem) wxRibbonGallery_GetHoveredItem(TSelf(wxRibbonGallery) self);
TClass(wxRibbonGalleryItem) wxRibbonGallery_GetActiveItem(TSelf(wxRibbonGallery) self);
void wxRibbonGallery_SetItemClientData(TSelf(wxRibbonGallery) self,
                                       TClass(wxRibbonGalleryItem) item, void* data);
void* wxRibbonGallery_GetItemClientData(TSelf(wxRibbonGallery) self,
                                        TClass(wxRibbonGalleryItem) item);
TBool wxRibbonGallery_ScrollLines(TSelf(wxRibbonGallery) self, int lines);
TBool wxRibbonGallery_ScrollPixels(TSelf(wxRibbonGallery) self, int pixels);
void wxRibbonGallery_EnsureVisible(TSelf(wxRibbonGallery) self, TClass(wxRibbonGalleryItem) item);
int wxRibbonGallery_GetUpButtonState(TSelf(wxRibbonGallery) self);
int wxRibbonGallery_GetDownButtonState(TSelf(wxRibbonGallery) self);
int wxRibbonGallery_GetExtensionButtonState(TSelf(wxRibbonGallery) self);
TBool wxRibbonGallery_IsHovered(TSelf(wxRibbonGallery) self);
TBool wxRibbonGallery_IsSizingContinuous(TSelf(wxRibbonGallery) self);
void wxRibbonGallery_SetArtProvider(TSelf(wxRibbonGallery) self, TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonGallery_GetArtProvider(TSelf(wxRibbonGallery) self);

TClassDefExtend(wxRibbonToolBar, wxRibbonControl) TClass(wxRibbonToolBar)
    wxRibbonToolBar_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxRibbonToolBar_SetDropdownKeyTip(TSelf(wxRibbonToolBar) pObject, int tool_id,
                                       TClass(wxString) keytip);
void wxRibbonToolBar_SetKeyTip(TSelf(wxRibbonToolBar) pObject, int tool_id,
                               TClass(wxString) keytip);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_AddTool(TSelf(wxRibbonToolBar) self, int tool_id, TClass(wxBitmap) bitmap,
                            TClass(wxString) help_string, int kind,
                            TClass(wxBitmap) bitmap_disabled, void* client_data);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_AddDropdownTool(TSelf(wxRibbonToolBar) self, int tool_id,
                                    TClass(wxBitmap) bitmap, TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_AddHybridTool(TSelf(wxRibbonToolBar) self, int tool_id, TClass(wxBitmap) bitmap,
                                  TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_AddToggleTool(TSelf(wxRibbonToolBar) self, int tool_id, TClass(wxBitmap) bitmap,
                                  TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase) wxRibbonToolBar_AddSeparator(TSelf(wxRibbonToolBar) self);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_InsertTool(TSelf(wxRibbonToolBar) self, size_t pos, int tool_id,
                               TClass(wxBitmap) bitmap, TClass(wxString) help_string, int kind,
                               TClass(wxBitmap) bitmap_disabled, void* client_data);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_InsertDropdownTool(TSelf(wxRibbonToolBar) self, size_t pos, int tool_id,
                                       TClass(wxBitmap) bitmap, TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_InsertHybridTool(TSelf(wxRibbonToolBar) self, size_t pos, int tool_id,
                                     TClass(wxBitmap) bitmap, TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_InsertToggleTool(TSelf(wxRibbonToolBar) self, size_t pos, int tool_id,
                                     TClass(wxBitmap) bitmap, TClass(wxString) help_string);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_InsertSeparator(TSelf(wxRibbonToolBar) self, size_t pos);
void wxRibbonToolBar_ClearTools(TSelf(wxRibbonToolBar) self);
TBool wxRibbonToolBar_DeleteTool(TSelf(wxRibbonToolBar) self, int tool_id);
TBool wxRibbonToolBar_DeleteToolByPos(TSelf(wxRibbonToolBar) self, size_t pos);
TClass(wxRibbonToolBarToolBase) wxRibbonToolBar_FindById(TSelf(wxRibbonToolBar) self, int tool_id);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_GetToolByPos(TSelf(wxRibbonToolBar) self, size_t pos);
TClass(wxRibbonToolBarToolBase)
    wxRibbonToolBar_GetToolByPos_Coords(TSelf(wxRibbonToolBar) self, int x, int y);
size_t wxRibbonToolBar_GetToolCount(TSelf(wxRibbonToolBar) self);
int wxRibbonToolBar_GetToolId(TSelf(wxRibbonToolBar) self, TClass(wxRibbonToolBarToolBase) tool);
TClass(wxRibbonToolBarToolBase) wxRibbonToolBar_GetActiveTool(TSelf(wxRibbonToolBar) self);
int wxRibbonToolBar_GetToolPos(TSelf(wxRibbonToolBar) self, int tool_id);
void wxRibbonToolBar_GetToolRect(TSelf(wxRibbonToolBar) self, int tool_id,
                                 TRectOut(x, y, width, height));
void wxRibbonToolBar_EnableTool(TSelf(wxRibbonToolBar) self, int tool_id, TBool enable);
TBool wxRibbonToolBar_GetToolEnabled(TSelf(wxRibbonToolBar) self, int tool_id);
TClass(wxString) wxRibbonToolBar_GetToolHelpString(TSelf(wxRibbonToolBar) self, int tool_id);
void wxRibbonToolBar_SetToolHelpString(TSelf(wxRibbonToolBar) self, int tool_id,
                                       TClass(wxString) help_string);
int wxRibbonToolBar_GetToolKind(TSelf(wxRibbonToolBar) self, int tool_id);
TBool wxRibbonToolBar_GetToolState(TSelf(wxRibbonToolBar) self, int tool_id);
void wxRibbonToolBar_SetToolNormalBitmap(TSelf(wxRibbonToolBar) self, int tool_id,
                                         TClass(wxBitmap) bitmap);
void wxRibbonToolBar_SetToolDisabledBitmap(TSelf(wxRibbonToolBar) self, int tool_id,
                                           TClass(wxBitmap) bitmap);
void wxRibbonToolBar_SetToolClientData(TSelf(wxRibbonToolBar) self, int tool_id,
                                       TClass(wxObject) clientData);
TClass(wxObject) wxRibbonToolBar_GetToolClientData(TSelf(wxRibbonToolBar) self, int tool_id);
void wxRibbonToolBar_SetRows(TSelf(wxRibbonToolBar) self, int nMin, int nMax);
TBool wxRibbonToolBar_Realize(TSelf(wxRibbonToolBar) self);
void wxRibbonToolBar_SetArtProvider(TSelf(wxRibbonToolBar) self, TClass(wxRibbonArtProvider) art);
TClass(wxRibbonArtProvider) wxRibbonToolBar_GetArtProvider(TSelf(wxRibbonToolBar) self);

TClassDefExtend(wxRichTextCtrl, wxControl) TClass(wxRichTextCtrl)
    wxRichTextCtrl_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
TClass(wxString) wxRichTextCtrl_GetValue(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetValue(TSelf(wxRichTextCtrl) self, TClass(wxString) value);
TClass(wxString) wxRichTextCtrl_GetRange(TSelf(wxRichTextCtrl) self, long from, long toPos);
int wxRichTextCtrl_GetLineLength(TSelf(wxRichTextCtrl) self, long lineNo);
TClass(wxString) wxRichTextCtrl_GetLineText(TSelf(wxRichTextCtrl) self, long lineNo);
int wxRichTextCtrl_GetNumberOfLines(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsModified(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_MarkDirty(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_DiscardEdits(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsEditable(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetEditable(TSelf(wxRichTextCtrl) self, TBool editable);
void wxRichTextCtrl_GetSelection(TSelf(wxRichTextCtrl) self, TLongOut from, TLongOut to);
void wxRichTextCtrl_SetSelection(TSelf(wxRichTextCtrl) self, long from, long toPos);
void wxRichTextCtrl_SelectAll(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SelectNone(TSelf(wxRichTextCtrl) self);
TClass(wxString) wxRichTextCtrl_GetStringSelection(TSelf(wxRichTextCtrl) self);
long wxRichTextCtrl_GetInsertionPoint(TSelf(wxRichTextCtrl) self);
long wxRichTextCtrl_GetLastPosition(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetInsertionPoint(TSelf(wxRichTextCtrl) self, long pos);
void wxRichTextCtrl_SetInsertionPointEnd(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_WriteText(TSelf(wxRichTextCtrl) self, TClass(wxString) text);
void wxRichTextCtrl_AppendText(TSelf(wxRichTextCtrl) self, TClass(wxString) text);
void wxRichTextCtrl_Clear(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Replace(TSelf(wxRichTextCtrl) self, long from, long toPos,
                            TClass(wxString) value);
void wxRichTextCtrl_Remove(TSelf(wxRichTextCtrl) self, long from, long toPos);
TBool wxRichTextCtrl_LoadFile(TSelf(wxRichTextCtrl) self, TClass(wxString) file, int type);
TBool wxRichTextCtrl_SaveFile(TSelf(wxRichTextCtrl) self, TClass(wxString) file, int type);
TClass(wxString) wxRichTextCtrl_GetFilename(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetFilename(TSelf(wxRichTextCtrl) self, TClass(wxString) filename);
void wxRichTextCtrl_Undo(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Redo(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanUndo(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanRedo(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Copy(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Cut(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Paste(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_DeleteSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanCopy(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanCut(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanPaste(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_CanDeleteSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_SetStyle(TSelf(wxRichTextCtrl) self, long start, long end,
                              TClass(wxTextAttr) style);
TBool wxRichTextCtrl_GetStyle(TSelf(wxRichTextCtrl) self, long position,
                              TClass(wxRichTextAttr) style);
TBool wxRichTextCtrl_SetDefaultStyle(TSelf(wxRichTextCtrl) self, TClass(wxTextAttr) style);
TClassOwned(wxTextAttr) wxRichTextCtrl_GetDefaultStyle(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_SetFont(TSelf(wxRichTextCtrl) self, TClass(wxFont) font);
TBool wxRichTextCtrl_SetFontStyle(TSelf(wxRichTextCtrl) self, long start, long end,
                                  TClass(wxFont) font);
long wxRichTextCtrl_XYToPosition(TSelf(wxRichTextCtrl) self, long x, long y);
TBool wxRichTextCtrl_PositionToXY(TSelf(wxRichTextCtrl) self, long pos, TPointOutLong(x, y));
void wxRichTextCtrl_ShowPosition(TSelf(wxRichTextCtrl) self, long position);
void wxRichTextCtrl_SetReadOnly(TSelf(wxRichTextCtrl) self, TBool readOnly);
TBool wxRichTextCtrl_IsReadOnly(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_LayoutContent(TSelf(wxRichTextCtrl) self, TBool onlyVisibleRect);
void wxRichTextCtrl_ForceDelayedLayout(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_ScrollIntoView(TSelf(wxRichTextCtrl) self, long position, int keyCode);
void wxRichTextCtrl_BeginBold(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EndBold(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_BeginItalic(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EndItalic(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_BeginUnderline(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EndUnderline(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginFontSize(TSelf(wxRichTextCtrl) self, int pointSize);
TBool wxRichTextCtrl_EndFontSize(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginFont(TSelf(wxRichTextCtrl) self, TClass(wxFont) font);
TBool wxRichTextCtrl_EndFont(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginTextColour(TSelf(wxRichTextCtrl) self, TClass(wxColour) colour);
TBool wxRichTextCtrl_EndTextColour(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginAlignment(TSelf(wxRichTextCtrl) self, int alignment);
TBool wxRichTextCtrl_EndAlignment(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginLeftIndent(TSelf(wxRichTextCtrl) self, int leftIndent, int leftSubIndent);
TBool wxRichTextCtrl_EndLeftIndent(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginRightIndent(TSelf(wxRichTextCtrl) self, int rightIndent);
TBool wxRichTextCtrl_EndRightIndent(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginParagraphSpacing(TSelf(wxRichTextCtrl) self, int before, int after);
TBool wxRichTextCtrl_EndParagraphSpacing(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginLineSpacing(TSelf(wxRichTextCtrl) self, int lineSpacing);
TBool wxRichTextCtrl_EndLineSpacing(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginNumberedBullet(TSelf(wxRichTextCtrl) self, int bulletNumber,
                                         int leftIndent, int leftSubIndent, int bulletStyle);
TBool wxRichTextCtrl_EndNumberedBullet(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginSymbolBullet(TSelf(wxRichTextCtrl) self, TClass(wxString) symbol,
                                       int leftIndent, int leftSubIndent, int bulletStyle);
TBool wxRichTextCtrl_EndSymbolBullet(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginStandardBullet(TSelf(wxRichTextCtrl) self, TClass(wxString) bulletName,
                                         int leftIndent, int leftSubIndent, int bulletStyle);
TBool wxRichTextCtrl_EndStandardBullet(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginURL(TSelf(wxRichTextCtrl) self, TClass(wxString) url,
                              TClass(wxString) characterStyle);
TBool wxRichTextCtrl_EndURL(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_WriteImage(TSelf(wxRichTextCtrl) self, TClass(wxImage) image, int bitmapType,
                                TClass(wxRichTextAttr) textAttr);
TBool wxRichTextCtrl_WriteImageFile(TSelf(wxRichTextCtrl) self, TClass(wxString) filename,
                                    int bitmapType, TClass(wxRichTextAttr) textAttr);
TBool wxRichTextCtrl_Newline(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_LineBreak(TSelf(wxRichTextCtrl) self);

TClassDefExtend(wxSimpleHtmlListBox, wxHtmlListBox) TClass(wxSimpleHtmlListBox)
    wxSimpleHtmlListBox_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                               int style);
void wxSimpleHtmlListBox_Clear(TSelf(wxSimpleHtmlListBox) self);
void wxSimpleHtmlListBox_Delete(TSelf(wxSimpleHtmlListBox) self, int index);
int wxSimpleHtmlListBox_GetCount(TSelf(wxSimpleHtmlListBox) self);
TClass(wxString) wxSimpleHtmlListBox_GetString(TSelf(wxSimpleHtmlListBox) self, int index);
void wxSimpleHtmlListBox_SetString(TSelf(wxSimpleHtmlListBox) self, int index,
                                   TClass(wxString) str);
int wxSimpleHtmlListBox_GetSelection(TSelf(wxSimpleHtmlListBox) self);
void wxSimpleHtmlListBox_SetSelection(TSelf(wxSimpleHtmlListBox) self, int index);
int wxSimpleHtmlListBox_Append(TSelf(wxSimpleHtmlListBox) self, TClass(wxString) item);
int wxSimpleHtmlListBox_AppendData(TSelf(wxSimpleHtmlListBox) self, TClass(wxString) item,
                                   void* data);
int wxSimpleHtmlListBox_Insert(TSelf(wxSimpleHtmlListBox) self, TClass(wxString) item, int pos);
int wxSimpleHtmlListBox_InsertData(TSelf(wxSimpleHtmlListBox) self, TClass(wxString) item, int pos,
                                   void* data);
int wxSimpleHtmlListBox_FindString(TSelf(wxSimpleHtmlListBox) self, TClass(wxString) str,
                                   TBool caseSensitive);
void* wxSimpleHtmlListBox_GetClientData(TSelf(wxSimpleHtmlListBox) self, int index);
void wxSimpleHtmlListBox_SetClientData(TSelf(wxSimpleHtmlListBox) self, int index, void* data);
TBool wxSimpleHtmlListBox_IsEmpty(TSelf(wxSimpleHtmlListBox) self);
size_t wxSimpleHtmlListBox_GetItemCount(TSelf(wxSimpleHtmlListBox) self);

TClassDef(wxRealPoint) TClass(wxRealPoint) wxRealPoint_Create(double x, double y);
TClass(wxRealPoint) wxRealPoint_CreateFromPoint(TClass(wxPoint) point);
void wxRealPoint_Delete(TSelf(wxRealPoint) pObject);
double wxRealPoint_GetX(TSelf(wxRealPoint) pObject);
double wxRealPoint_GetY(TSelf(wxRealPoint) pObject);
void wxRealPoint_SetX(TSelf(wxRealPoint) pObject, double x);
void wxRealPoint_SetY(TSelf(wxRealPoint) pObject, double y);

TClassDefExtend(wxRecordSet, wxObject)

    TClassDef(wxRect)

        TClassDef(wxRegEx)

            TClassDefExtend(wxRegion, wxGDIObject) void wxRegion_Assign(TSelf(wxRegion) pObject,
                                                                        TClass(wxRegion) region);
void wxRegion_Clear(TSelf(wxRegion) pObject);
TBool wxRegion_ContainsPoint(TSelf(wxRegion) pObject, TPoint(x, y));
TBool wxRegion_ContainsRect(TSelf(wxRegion) pObject, TRect(x, y, width, height));
TClassOwned(wxRegion) wxRegion_CreateDefault();
TClassOwned(wxRegion) wxRegion_CreateFromRect(TRect(x, y, width, height));
// wxRegion(bmp, transp, tolerance): the region covers every pixel that differs from `transp`.
TClassOwned(wxRegion)
    wxRegion_CreateFromBitmap(TClass(wxBitmap) bmp, TClass(wxColour) transColour, int tolerance);
// wxRegion(bmp): the region covers the bitmap's non-transparent pixels (its mask or alpha
// channel). Use the colour form above when the bitmap has no mask.
TClassOwned(wxRegion) wxRegion_CreateFromBitmapMask(TClass(wxBitmap) bmp);
void wxRegion_Delete(TSelf(wxRegion) pObject);
TBool wxRegion_IsEmpty(TSelf(wxRegion) pObject);
TBool wxRegion_Offset(TSelf(wxRegion) pObject, TPoint(x, y));
void wxRegion_GetBox(TSelf(wxRegion) pObject, TRectOutVoid(x, y, width, height));
TBool wxRegion_IntersectRect(TSelf(wxRegion) pObject, TRect(x, y, width, height));
TBool wxRegion_IntersectRegion(TSelf(wxRegion) pObject, TClass(wxRegion) region);
TBool wxRegion_SubtractRect(TSelf(wxRegion) pObject, TRect(x, y, width, height));
TBool wxRegion_SubtractRegion(TSelf(wxRegion) pObject, TClass(wxRegion) region);
TBool wxRegion_UnionRect(TSelf(wxRegion) pObject, TRect(x, y, width, height));
TBool wxRegion_UnionRegion(TSelf(wxRegion) pObject, TClass(wxRegion) region);
TBool wxRegion_XorRect(TSelf(wxRegion) pObject, TRect(x, y, width, height));
TBool wxRegion_XorRegion(TSelf(wxRegion) pObject, TClass(wxRegion) region);

TClassDefExtend(wxRegionIterator, wxObject) TClass(wxRegionIterator) wxRegionIterator_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxRect) wxRegionIterator_GetRect(TSelf(wxRegionIterator) pObject);
TClass(wxRegionIterator) wxRegionIterator_CreateFromRegion(TClass(wxRegion) region);
void wxRegionIterator_Delete(TSelf(wxRegionIterator) pObject);
int wxRegionIterator_GetHeight(TSelf(wxRegionIterator) pObject);
int wxRegionIterator_GetWidth(TSelf(wxRegionIterator) pObject);
int wxRegionIterator_GetX(TSelf(wxRegionIterator) pObject);
int wxRegionIterator_GetY(TSelf(wxRegionIterator) pObject);
TBool wxRegionIterator_HaveRects(TSelf(wxRegionIterator) pObject);
void wxRegionIterator_Next(TSelf(wxRegionIterator) pObject);
void wxRegionIterator_Reset(TSelf(wxRegionIterator) pObject);
void wxRegionIterator_ResetToRegion(TSelf(wxRegionIterator) pObject, TClass(wxRegion) region);

// ---- wxSVGAttributes: role/ARIA attributes for accessible SVG groups ----
TClassDef(wxSVGAttributes) TClass(wxSVGAttributes) wxSVGAttributes_Create();
void wxSVGAttributes_Delete(TSelf(wxSVGAttributes) pObject);
void wxSVGAttributes_SetRole(TSelf(wxSVGAttributes) pObject, TClass(wxString) role);
void wxSVGAttributes_SetAriaLabel(TSelf(wxSVGAttributes) pObject, TClass(wxString) label);
void wxSVGAttributes_SetAriaLabelledBy(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_SetAriaDescribedBy(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_SetAriaHidden(TSelf(wxSVGAttributes) pObject, TBool hidden);
void wxSVGAttributes_SetAriaDetails(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_SetAriaRoleDescription(TSelf(wxSVGAttributes) pObject,
                                            TClass(wxString) description);
void wxSVGAttributes_SetId(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_SetClass(TSelf(wxSVGAttributes) pObject, TClass(wxString) className);
void wxSVGAttributes_Add(TSelf(wxSVGAttributes) pObject, TClass(wxString) name,
                         TClass(wxString) value);
TClass(wxString)
    wxSVGAttributes_GetAttribute(TSelf(wxSVGAttributes) pObject, TClass(wxString) name);
TClass(wxString) wxSVGAttributes_GetAsString(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetRole(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetAriaLabel(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetAriaLabelledBy(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetAriaDescribedBy(TSelf(wxSVGAttributes) pObject);
TBool wxSVGAttributes_IsAriaHidden(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetAriaDetails(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetAriaRoleDescription(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetId(TSelf(wxSVGAttributes) pObject);
TClass(wxString) wxSVGAttributes_GetClass(TSelf(wxSVGAttributes) pObject);
TBool wxSVGAttributes_IsEmpty(TSelf(wxSVGAttributes) pObject);

// ---- SVG bitmap handler factory (the handler is owned by the DC/GC after SetBitmapHandler) ----
void* wxCreateSVGBitmapEmbedHandler();

// ---- wxSVGFileDC: accessible groups, layers, save/document access, size+title ctors ----
TClassDefExtend(wxSVGFileDC, wxDC) TClass(wxSVGFileDC)
    wxSVGFileDC_Create(TClass(wxString) fileName);
void wxSVGFileDC_BeginAccessibleGroup(TSelf(wxSVGFileDC) pObject,
                                      TClass(wxSVGAttributes) attributes, TClass(wxString) title,
                                      TClass(wxString) desc);
void wxSVGFileDC_EndAccessibleGroup(TSelf(wxSVGFileDC) pObject);
void wxSVGFileDC_BeginLayer(TSelf(wxSVGFileDC) pObject, double opacity);
void wxSVGFileDC_EndLayer(TSelf(wxSVGFileDC) pObject);
TBool wxSVGFileDC_Save(TSelf(wxSVGFileDC) pObject);
TClass(wxString) wxSVGFileDC_GetSVGDocument(TSelf(wxSVGFileDC) pObject);
void wxSVGFileDC_SetShapeRenderingMode(TSelf(wxSVGFileDC) pObject, int mode);
void wxSVGFileDC_SetBitmapHandler(TSelf(wxSVGFileDC) pObject, void* handler);
TClass(wxSVGFileDC) wxSVGFileDC_CreateWithSize(TClass(wxString) fileName, TSize(width, height));
TClass(wxSVGFileDC) wxSVGFileDC_CreateWithSizeAndResolution(TClass(wxString) fileName,
                                                            TSize(width, height), float a_dpi);
TClass(wxSVGFileDC) wxSVGFileDC_CreateWithTitle(TClass(wxString) fileName, TClass(wxString) title);
TClass(wxSVGFileDC)
    wxSVGFileDC_CreateWithSizeAndTitle(TClass(wxString) fileName, TSize(width, height),
                                       TClass(wxString) title);
TClass(wxSVGFileDC)
    wxSVGFileDC_CreateWithSizeResolutionAndTitle(TClass(wxString) fileName, TSize(width, height),
                                                 float a_dpi, TClass(wxString) title);
TClass(wxSVGFileDC) wxSVGFileDC_CreateFromSize(TSize(width, height));
TClass(wxSVGFileDC)
    wxSVGFileDC_CreateFromSizeWithFileAndTitle(TSize(width, height), TClass(wxString) fileName,
                                               TClass(wxString) title);
TClass(wxSVGFileDC)
    wxSVGFileDC_CreateFromSizeWithFileTitleAndResolution(TSize(width, height),
                                                         TClass(wxString) fileName,
                                                         TClass(wxString) title, float a_dpi);
void wxSVGFileDC_Delete(TSelf(wxSVGFileDC) obj);

// ---- wxSVGGraphicsContext: graphics context that writes straight into the SVG document ----
TClassDefExtend(wxSVGGraphicsContext, wxGraphicsContext) TClass(wxSVGGraphicsContext)
    wxSVGGraphicsContext_Create(TClass(wxSVGFileDC) dc);
TClass(wxSVGGraphicsContext)
    wxSVGGraphicsContext_CreateFromFile(TClass(wxString) fileName, int width, int height,
                                        float a_dpi, TClass(wxString) title);
TClass(wxSVGGraphicsContext)
    wxSVGGraphicsContext_CreateFromSize(TSize(width, height), TClass(wxString) fileName,
                                        TClass(wxString) title);
TClass(wxString) wxSVGGraphicsContext_GetSVGDocument(TSelf(wxSVGGraphicsContext) pObject);
TBool wxSVGGraphicsContext_Save(TSelf(wxSVGGraphicsContext) pObject);
void wxSVGGraphicsContext_SetBitmapHandler(TSelf(wxSVGGraphicsContext) pObject, void* handler);
void wxSVGGraphicsContext_Delete(TSelf(wxSVGGraphicsContext) pObject);

TClassDefExtend(wxSashEvent, wxCommandEvent) TClass(wxSashEvent)
    wxSashEvent_Create(int id, int edge);
TClassOwned(wxRect) wxSashEvent_GetDragRect(TSelf(wxSashEvent) pObject);
int wxSashEvent_GetDragStatus(TSelf(wxSashEvent) pObject);
int wxSashEvent_GetEdge(TSelf(wxSashEvent) pObject);
void wxSashEvent_SetDragRect(TSelf(wxSashEvent) pObject, TRect(x, y, width, height));
void wxSashEvent_SetDragStatus(TSelf(wxSashEvent) pObject, int status);
void wxSashEvent_SetEdge(TSelf(wxSashEvent) pObject, int edge);

TClassDefExtend(wxSashLayoutWindow, wxSashWindow) TClass(wxSashLayoutWindow)
    wxSashLayoutWindow_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                              int style);
int wxSashLayoutWindow_GetAlignment(TSelf(wxSashLayoutWindow) pObject);
int wxSashLayoutWindow_GetOrientation(TSelf(wxSashLayoutWindow) pObject);
void wxSashLayoutWindow_SetAlignment(TSelf(wxSashLayoutWindow) pObject, int align);
void wxSashLayoutWindow_SetDefaultSize(TSelf(wxSashLayoutWindow) pObject, TSize(width, height));
void wxSashLayoutWindow_SetOrientation(TSelf(wxSashLayoutWindow) pObject, int orient);

TClassDefExtend(wxSashWindow, wxWindow) TClass(wxSashWindow)
    wxSashWindow_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
int wxSashWindow_GetDefaultBorderSize(TSelf(wxSashWindow) pObject);
int wxSashWindow_GetEdgeMargin(TSelf(wxSashWindow) pObject, int edge);
int wxSashWindow_GetExtraBorderSize(TSelf(wxSashWindow) pObject);
int wxSashWindow_GetMaximumSizeX(TSelf(wxSashWindow) pObject);
int wxSashWindow_GetMaximumSizeY(TSelf(wxSashWindow) pObject);
int wxSashWindow_GetMinimumSizeX(TSelf(wxSashWindow) pObject);
int wxSashWindow_GetMinimumSizeY(TSelf(wxSashWindow) pObject);
TBool wxSashWindow_GetSashVisible(TSelf(wxSashWindow) pObject, int edge);
TBool wxSashWindow_HasBorder(TSelf(wxSashWindow) pObject, int edge);
void wxSashWindow_SetDefaultBorderSize(TSelf(wxSashWindow) pObject, int width);
void wxSashWindow_SetExtraBorderSize(TSelf(wxSashWindow) pObject, int width);
void wxSashWindow_SetMaximumSizeX(TSelf(wxSashWindow) pObject, int max);
void wxSashWindow_SetMaximumSizeY(TSelf(wxSashWindow) pObject, int max);
void wxSashWindow_SetMinimumSizeX(TSelf(wxSashWindow) pObject, int min);
void wxSashWindow_SetMinimumSizeY(TSelf(wxSashWindow) pObject, int min);
void wxSashWindow_SetSashBorder(TSelf(wxSashWindow) pObject, int edge, TBool border);
void wxSashWindow_SetSashVisible(TSelf(wxSashWindow) pObject, int edge, TBool sash);

TClassDefExtend(wxScreenDC, wxDC) TClass(wxScreenDC) wxScreenDC_Create();
void wxScreenDC_Delete(TSelf(wxScreenDC) pObject);

TClassDefExtend(wxScrollBar, wxControl) TClass(wxScrollBar)
    wxScrollBar_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
int wxScrollBar_GetPageSize(TSelf(wxScrollBar) pObject);
int wxScrollBar_GetRange(TSelf(wxScrollBar) pObject);
int wxScrollBar_GetThumbPosition(TSelf(wxScrollBar) pObject);
int wxScrollBar_GetThumbSize(TSelf(wxScrollBar) pObject);
void wxScrollBar_SetScrollbar(TSelf(wxScrollBar) pObject, int position, int thumbSize, int range,
                              int pageSize, TBool refresh);
void wxScrollBar_SetThumbPosition(TSelf(wxScrollBar) pObject, int viewStart);

TClassDefExtend(wxScrollEvent,
                wxCommandEvent) int wxScrollEvent_GetOrientation(TSelf(wxScrollEvent) pObject);
int wxScrollEvent_GetPosition(TSelf(wxScrollEvent) pObject);

TClassDefExtend(wxScrollWinEvent,
                wxEvent) int wxScrollWinEvent_GetOrientation(TSelf(wxScrollWinEvent) pObject);
int wxScrollWinEvent_GetPosition(TSelf(wxScrollWinEvent) pObject);
void wxScrollWinEvent_SetOrientation(TSelf(wxScrollWinEvent) pObject, int orient);
void wxScrollWinEvent_SetPosition(TSelf(wxScrollWinEvent) pObject, int pos);

TClassDefExtend(wxScrolledWindow,
                wxPanel) void wxScrolledWindow_AdjustScrollbars(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_CalcScrolledPosition(TSelf(wxScrolledWindow) pObject, TPoint(x, y),
                                           TPointOutVoid(xx, yy));
void wxScrolledWindow_CalcUnscrolledPosition(TSelf(wxScrolledWindow) pObject, TPoint(x, y),
                                             TPointOutVoid(xx, yy));
TClass(wxScrolledWindow) wxScrolledWindow_Create(TClass(wxWindow) parent, int id,
                                                 TRect(left, top, width, height), int style);
void wxScrolledWindow_EnableScrolling(TSelf(wxScrolledWindow) pObject, TBool x_scrolling,
                                      TBool y_scrolling);
double wxScrolledWindow_GetScaleX(TSelf(wxScrolledWindow) pObject);
double wxScrolledWindow_GetScaleY(TSelf(wxScrolledWindow) pObject);
int wxScrolledWindow_GetScrollPageSize(TSelf(wxScrolledWindow) pObject, int orient);
void wxScrolledWindow_GetScrollPixelsPerUnit(TSelf(wxScrolledWindow) pObject, TPointOutVoid(x, y));
TClass(wxWindow) wxScrolledWindow_GetTargetWindow(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_GetViewStart(TSelf(wxScrolledWindow) pObject, TPointOutVoid(x, y));
void wxScrolledWindow_GetVirtualSize(TSelf(wxScrolledWindow) pObject, TSizeOutVoid(x, y));
void wxScrolledWindow_OnDraw(TSelf(wxScrolledWindow) pObject, TClass(wxDC) dc);
void wxScrolledWindow_PrepareDC(TSelf(wxScrolledWindow) pObject, TClass(wxDC) dc);
void wxScrolledWindow_Scroll(TSelf(wxScrolledWindow) pObject, TPoint(x_pos, y_pos));
void wxScrolledWindow_SetScale(TSelf(wxScrolledWindow) pObject, double xScale, double yScale);
void wxScrolledWindow_SetScrollPageSize(TSelf(wxScrolledWindow) pObject, int orient, int pageSize);
void wxScrolledWindow_SetScrollbars(TSelf(wxScrolledWindow) pObject, int pixelsPerUnitX,
                                    int pixelsPerUnitY, int noUnitsX, int noUnitsY, int xPos,
                                    int yPos, TBool noRefresh);
void wxScrolledWindow_ShowScrollbars(TSelf(wxScrolledWindow) pObject, int showh, int showv);
void wxScrolledWindow_SetTargetWindow(TSelf(wxScrolledWindow) pObject, TClass(wxWindow) target);
void wxScrolledWindow_ViewStart(TSelf(wxScrolledWindow) pObject, TPointOutVoid(x, y));
int wxScrolledWindow_GetScrollLines(TSelf(wxScrolledWindow) pObject, int orient);
TBool wxScrolledWindow_IsScrollbarShown(TSelf(wxScrolledWindow) pObject, int orient);
void wxScrolledWindow_DisableKeyboardScrolling(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_GetViewStartPixels(TSelf(wxScrolledWindow) pObject, TPointOut(x, y));
// wxWidgets 3.3.2 autoscroll region control (wxScrollHelper, wx/scrolwin.h).
void wxScrolledWindow_EnableAutoScrollInside(TSelf(wxScrolledWindow) pObject, int insideWidth);
void wxScrolledWindow_DisableAutoScrollOutside(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_EnableAutoscrollWithoutCapture(TSelf(wxScrolledWindow) pObject);
void wxScrolledWindow_DisableAutoscrollWithoutCapture(TSelf(wxScrolledWindow) pObject);

TClassDefExtend(wxSearchCtrl, wxControl) TClass(wxSearchCtrl)
    wxSearchCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) value,
                        TRect(x, y, width, height), int style);
void wxSearchCtrl_SetMenu(TSelf(wxSearchCtrl) self, TClass(wxMenu) menu);
TClass(wxMenu) wxSearchCtrl_GetMenu(TSelf(wxSearchCtrl) self);
void wxSearchCtrl_ShowSearchButton(TSelf(wxSearchCtrl) self, TBool show);
TBool wxSearchCtrl_IsSearchButtonVisible(TSelf(wxSearchCtrl) self);
void wxSearchCtrl_ShowCancelButton(TSelf(wxSearchCtrl) self, TBool show);
TBool wxSearchCtrl_IsCancelButtonVisible(TSelf(wxSearchCtrl) self);
void wxSearchCtrl_SetDescriptiveText(TSelf(wxSearchCtrl) self, TClass(wxString) text);
TClass(wxString) wxSearchCtrl_GetDescriptiveText(TSelf(wxSearchCtrl) self);

TClassDef(wxSemaphore)

    TClassDefExtend(wxServer, wxServerBase)

        TClassDefExtend(wxServerBase, wxObject)

            TClassDefExtend(wxSetCursorEvent, wxEvent) TClassOwned(wxCursor)
                wxSetCursorEvent_GetCursor(TSelf(wxSetCursorEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxPoint) wxSetCursorEvent_GetPosition(TSelf(wxSetCursorEvent) pObject);
int wxSetCursorEvent_GetX(TSelf(wxSetCursorEvent) pObject);
int wxSetCursorEvent_GetY(TSelf(wxSetCursorEvent) pObject);
TBool wxSetCursorEvent_HasCursor(TSelf(wxSetCursorEvent) pObject);
void wxSetCursorEvent_SetCursor(TSelf(wxSetCursorEvent) pObject, TClass(wxCursor) cursor);

TClassDefExtend(wxShowEvent, wxEvent) TBool wxShowEvent_IsShown(TSelf(wxShowEvent) pObject);
void wxShowEvent_SetShow(TSelf(wxShowEvent) pObject, TBool show);

TClassDefExtend(wxSimpleHelpProvider, wxHelpProvider) TClass(wxSimpleHelpProvider)
    wxSimpleHelpProvider_Create();

TClassDefExtend(wxSingleChoiceDialog, wxDialog)

    TClassDef(wxSingleInstanceChecker) TBool
    wxSingleInstanceChecker_Create(TSelf(wxSingleInstanceChecker) pObject, TClass(wxString) name,
                                   TClass(wxString) path);
TClass(wxSingleInstanceChecker) wxSingleInstanceChecker_CreateDefault();
void wxSingleInstanceChecker_Delete(TSelf(wxSingleInstanceChecker) pObject);
TBool wxSingleInstanceChecker_IsAnotherRunning(TSelf(wxSingleInstanceChecker) pObject);

TClassDef(wxSize) TClassOwned(wxSize) wxSize_Create(TSize(width, height));
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxSize_IncBy(TSelf(wxSize) pObject, int dx, int dy);
void wxSize_IncTo(TSelf(wxSize) pObject, TClass(wxSize) sz);
TBool wxSize_IsFullySpecified(TSelf(wxSize) pObject);
TClassOwned(wxSize) wxSize_Scale(TSelf(wxSize) pObject, double xscale, double yscale);
void wxSize_Delete(TSelf(wxSize) pObject);
int wxSize_GetHeight(TSelf(wxSize) pObject);
int wxSize_GetWidth(TSelf(wxSize) pObject);
void wxSize_SetHeight(TSelf(wxSize) pObject, int height);
void wxSize_SetWidth(TSelf(wxSize) pObject, int width);

TClassDefExtend(wxSizeEvent, wxEvent) TClassOwned(wxSize)
    wxSizeEvent_GetSize(TSelf(wxSizeEvent) pObject);

TClassDefExtend(wxSizer, wxObject) void wxSizer_Add(TSelf(wxSizer) pObject, TSize(width, height),
                                                    int option, int flag, int border,
                                                    void* userData);
void wxSizer_AddSizer(TSelf(wxSizer) pObject, TClass(wxSizer) sizer, int option, int flag,
                      int border, void* userData);
void wxSizer_AddWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window, int option, int flag,
                       int border, void* userData);
TClassOwned(wxSize) wxSizer_CalcMin(TSelf(wxSizer) pObject);
void wxSizer_Fit(TSelf(wxSizer) pObject, TClass(wxWindow) window);
int wxSizer_GetChildren(TSelf(wxSizer) pObject, void* result, int count);
TClassOwned(wxSize) wxSizer_GetMinSize(TSelf(wxSizer) pObject);

TClassOwned(wxPoint) wxSizer_GetPosition(TSelf(wxSizer) pObject);

TClassOwned(wxSize) wxSizer_GetSize(TSelf(wxSizer) pObject);
void wxSizer_Insert(TSelf(wxSizer) pObject, int before, TSize(width, height), int option, int flag,
                    int border, void* userData);
void wxSizer_InsertSizer(TSelf(wxSizer) pObject, int before, TClass(wxSizer) sizer, int option,
                         int flag, int border, void* userData);
void wxSizer_InsertWindow(TSelf(wxSizer) pObject, int before, TClass(wxWindow) window, int option,
                          int flag, int border, void* userData);
void wxSizer_Layout(TSelf(wxSizer) pObject);
void wxSizer_Prepend(TSelf(wxSizer) pObject, TSize(width, height), int option, int flag, int border,
                     void* userData);
void wxSizer_PrependSizer(TSelf(wxSizer) pObject, TClass(wxSizer) sizer, int option, int flag,
                          int border, void* userData);
void wxSizer_PrependWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window, int option, int flag,
                           int border, void* userData);
void wxSizer_RecalcSizes(TSelf(wxSizer) pObject);
void wxSizer_SetDimension(TSelf(wxSizer) pObject, TRect(x, y, width, height));
void wxSizer_SetItemMinSize(TSelf(wxSizer) pObject, int pos, TSize(width, height));
void wxSizer_SetItemMinSizeSizer(TSelf(wxSizer) pObject, TClass(wxSizer) sizer,
                                 TSize(width, height));
void wxSizer_SetItemMinSizeWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window,
                                  TSize(width, height));
void wxSizer_SetMinSize(TSelf(wxSizer) pObject, TSize(width, height));
void wxSizer_SetSizeHints(TSelf(wxSizer) pObject, TClass(wxWindow) window);
TClass(wxSizerItem) wxSizer_AddSpacer(TSelf(wxSizer) pObject, int size);
void wxSizer_AddStretchSpacer(TSelf(wxSizer) pObject, int size);
void wxSizer_Clear(TSelf(wxSizer) pObject, TBool delete_windows);
TBool wxSizer_DetachWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window);
TBool wxSizer_DetachSizer(TSelf(wxSizer) pObject, TClass(wxSizer) sizer);
TBool wxSizer_Detach(TSelf(wxSizer) pObject, int index);
void wxSizer_FitInside(TSelf(wxSizer) pObject, TClass(wxWindow) window);
TClass(wxWindow) wxSizer_GetContainingWindow(TSelf(wxSizer) pObject);
TClass(wxSizerItem)
    wxSizer_GetItemWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window, TBool recursive);
TClass(wxSizerItem)
    wxSizer_GetItemSizer(TSelf(wxSizer) pObject, TClass(wxSizer) window, TBool recursive);
TClass(wxSizerItem) wxSizer_GetItem(TSelf(wxSizer) pObject, int index);
void wxSizer_AddWindowFlags(TSelf(wxSizer) pObject, TClass(wxWindow) window,
                            TClass(wxSizerFlags) flags);
void wxSizer_AddSizerFlags(TSelf(wxSizer) pObject, TClass(wxSizer) sizer,
                           TClass(wxSizerFlags) flags);
void wxSizer_InsertWindowFlags(TSelf(wxSizer) pObject, int before, TClass(wxWindow) window,
                               TClass(wxSizerFlags) flags);
void wxSizer_InsertSizerFlags(TSelf(wxSizer) pObject, int before, TClass(wxSizer) sizer,
                              TClass(wxSizerFlags) flags);
TBool wxSizer_HideWindow(TSelf(wxWindow) pObject, TClass(wxWindow) window);
TBool wxSizer_HideSizer(TSelf(wxWindow) pObject, TClass(wxSizer) sizer);
TBool wxSizer_Hide(TSelf(wxWindow) pObject, int index);
TClass(wxSizerItem) wxSizer_InsertSpacer(TSelf(wxSizer) pObject, int index, int size);
TClass(wxSizerItem) wxSizer_InsertStretchSpacer(TSelf(wxSizer) pObject, int index, int prop);
TBool wxSizer_IsShownWindow(TSelf(wxSizer) pObject, TClass(wxWindow) * window);
TBool wxSizer_IsShownSizer(TSelf(wxSizer) pObject, TClass(wxSizer) * sizer);
TBool wxSizer_IsShown(TSelf(wxSizer) pObject, int index);
TClass(wxSizerItem) wxSizer_PrependSpacer(TSelf(wxSizer) pObject, int size);
TClass(wxSizerItem) wxSizer_PrependStretchSpacer(TSelf(wxSizer) pObject, int prop);
TBool wxSizer_ReplaceWindow(TSelf(wxSizer) pObject, TClass(wxWindow) oldwin,
                            TClass(wxWindow) newwin, TBool recursive);
TBool wxSizer_ReplaceSizer(TSelf(wxSizer) pObject, TClass(wxSizer) oldsz, TClass(wxSizer) newsz,
                           TBool recursive);
TBool wxSizer_Replace(TSelf(wxSizer) pObject, int oldindex, TClass(wxSizerItem) newitem);
// The following is replaced with wxSizer_FitInside
// void       wxSizer_SetVirtualSizeHints( TSelf(wxSizer) pObject, TClass(wxWindow)
// window );
TBool wxSizer_ShowWindow(TSelf(wxSizer) pObject, TClass(wxWindow) window, TBool show,
                         TBool recursive);
TBool wxSizer_ShowSizer(TSelf(wxSizer) pObject, TClass(wxSizer) sizer, TBool show, TBool recursive);
// wxSizer::Show() has three overloads; the window and sizer forms are ShowWindow/
// ShowSizer, so this is the Show(size_t index, bool show) form (wx/sizer.h:724).
TBool wxSizer_Show(TSelf(wxSizer) pObject, int index, TBool show);

/** wxSizerFlags **/
TClassDef(wxSizerFlags) TClass(wxSizerFlags) wxSizerFlags_Create(int proportion);
void wxSizerFlags_Delete(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Proportion(TSelf(wxSizerFlags) pObject, int proportion);
void wxSizerFlags_Expand(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Align(TSelf(wxSizerFlags) pObject, int alignment);
void wxSizerFlags_Border(TSelf(wxSizerFlags) pObject, int direction);
void wxSizerFlags_BorderSize(TSelf(wxSizerFlags) pObject, int direction, int borderInPixels);
void wxSizerFlags_DoubleBorder(TSelf(wxSizerFlags) pObject, int direction);
void wxSizerFlags_TripleBorder(TSelf(wxSizerFlags) pObject, int direction);
void wxSizerFlags_HorzBorder(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_DoubleHorzBorder(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Center(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_CenterHorizontal(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_CenterVertical(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Left(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Right(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Top(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Bottom(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_Shaped(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_FixedMinSize(TSelf(wxSizerFlags) pObject);
void wxSizerFlags_ReserveSpaceEvenIfHidden(TSelf(wxSizerFlags) pObject);
// Exact: replaces every flag bit wxSizerFlags can hold, preserving the
// proportion and the border width in pixels.
void wxSizerFlags_Flag(TSelf(wxSizerFlags) pObject, int flag);
int wxSizerFlags_GetProportion(TSelf(wxSizerFlags) pObject);
int wxSizerFlags_GetFlags(TSelf(wxSizerFlags) pObject);
int wxSizerFlags_GetBorderInPixels(TSelf(wxSizerFlags) pObject);
// Fractional, DPI-scaled default border width: multiply by N and pass the
// result to wxSizerFlags_BorderSize to get N times the default border.
double wxSizerFlags_GetDefaultBorderFractional();
// Integer form of the border width wxSizerFlags::Border() adds.
int wxSizerFlags_GetDefaultBorder();
void wxSizerFlags_DisableConsistencyChecks();

TClassOwned(wxPoint) kwxGetMousePositionPoint();
void* kwxSetActiveLogTarget(void* pLogger);

TClassDefExtend(wxSizerItem, wxObject) TClassOwned(wxSize)
    wxSizerItem_CalcMin(TSelf(wxSizerItem) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxSizerItem_SetMinSize(TSelf(wxSizerItem) pObject, TClass(wxSize) size);
TClass(wxSizerItem)
    wxSizerItem_Create(TSize(width, height), int option, int flag, int border, void* userData);
void* wxSizerItem_CreateInSizer(TClass(wxSizer) sizer, int option, int flag, int border,
                                void* userData);
void* wxSizerItem_CreateInWindow(TClass(wxWindow) window, int option, int flag, int border,
                                 void* userData);
int wxSizerItem_GetBorder(TSelf(wxSizerItem) pObject);
int wxSizerItem_GetFlag(TSelf(wxSizerItem) pObject);
TClassOwned(wxSize) wxSizerItem_GetMinSize(TSelf(wxSizerItem) pObject);
TClassOwned(wxPoint) wxSizerItem_GetPosition(TSelf(wxSizerItem) pObject);
float wxSizerItem_GetRatio(TSelf(wxSizerItem) pObject);
TClassOwned(wxSize) wxSizerItem_GetSize(TSelf(wxSizerItem) pObject);
TClass(wxSizer) wxSizerItem_GetSizer(TSelf(wxSizerItem) pObject);
void* wxSizerItem_GetUserData(TSelf(wxSizerItem) pObject);
TClass(wxWindow) wxSizerItem_GetWindow(TSelf(wxSizerItem) pObject);
TBool wxSizerItem_IsSizer(TSelf(wxSizerItem) pObject);
TBool wxSizerItem_IsSpacer(TSelf(wxSizerItem) pObject);
TBool wxSizerItem_IsWindow(TSelf(wxSizerItem) pObject);
void wxSizerItem_SetBorder(TSelf(wxSizerItem) pObject, int border);
void wxSizerItem_SetDimension(TSelf(wxSizerItem) pObject, TRect(x, y, width, height));
void wxSizerItem_SetFlag(TSelf(wxSizerItem) pObject, int flag);
void wxSizerItem_SetFloatRatio(TSelf(wxSizerItem) pObject, float ratio);
void wxSizerItem_SetInitSize(TSelf(wxSizerItem) pObject, TPoint(x, y));
void wxSizerItem_SetRatio(TSelf(wxSizerItem) pObject, TSize(width, height));
// void       wxSizerItem_SetSizer( TSelf(wxSizerItem) pObject, TClass(wxSizer)
// sizer );
void wxSizerItem_AssignSizer(TSelf(wxSizerItem) pObject, TClass(wxSizer) sizer);
// void       wxSizerItem_SetWindow( TSelf(wxSizerItem) pObject, TClass(wxWindow)
// window );
void wxSizerItem_AssignWindow(TSelf(wxSizerItem) pObject, TClass(wxWindow) window);
void wxSizerItem_Delete(TSelf(wxSizerItem) pObject);
void wxSizerItem_DeleteWindows(TSelf(wxSizerItem) pObject);
void wxSizerItem_DetachSizer(TSelf(wxSizerItem) pObject);
int wxSizerItem_GetProportion(TSelf(wxSizerItem) pObject);
TClassOwned(wxRect) wxSizerItem_GetRect(TSelf(wxSizerItem) pObject);
TClassOwned(wxSize) wxSizerItem_GetSpacer(TSelf(wxSizerItem) pObject);
int wxSizerItem_IsShown(TSelf(wxSizerItem) pObject);
void wxSizerItem_SetProportion(TSelf(wxSizerItem) pObject, int proportion);
// void       wxSizerItem_SetSpacer( TSelf(wxSizerItem) pObject,
// TSize(width,height) );
void wxSizerItem_AssignSpacer(TSelf(wxSizerItem) pObject, TSize(width, height));
void wxSizerItem_Show(TSelf(wxSizerItem) pObject, int show);

TClassDefExtend(wxSlider, wxControl) void wxSlider_ClearSel(TSelf(wxSlider) pObject);
void wxSlider_ClearTicks(TSelf(wxSlider) pObject);
TClass(wxSlider) wxSlider_Create(TClass(wxWindow) parent, int id, int init, int minVal, int maxVal,
                                 TRect(left, top, width, height), long style);
int wxSlider_GetLineSize(TSelf(wxSlider) pObject);
int wxSlider_GetMax(TSelf(wxSlider) pObject);
int wxSlider_GetMin(TSelf(wxSlider) pObject);
int wxSlider_GetPageSize(TSelf(wxSlider) pObject);
int wxSlider_GetSelEnd(TSelf(wxSlider) pObject);
int wxSlider_GetSelStart(TSelf(wxSlider) pObject);
int wxSlider_GetThumbLength(TSelf(wxSlider) pObject);
int wxSlider_GetTickFreq(TSelf(wxSlider) pObject);
int wxSlider_GetValue(TSelf(wxSlider) pObject);
void wxSlider_SetLineSize(TSelf(wxSlider) pObject, int lineSize);
void wxSlider_SetPageSize(TSelf(wxSlider) pObject, int pageSize);
void wxSlider_SetRange(TSelf(wxSlider) pObject, int minValue, int maxValue);
void wxSlider_SetSelection(TSelf(wxSlider) pObject, int minPos, int maxPos);
void wxSlider_SetThumbLength(TSelf(wxSlider) pObject, int len);
void wxSlider_SetTick(TSelf(wxSlider) pObject, int tickPos);
void wxSlider_SetTickFreq(TSelf(wxSlider) pObject, int freq);
void wxSlider_SetValue(TSelf(wxSlider) pObject, int value);

TClassDefExtend(wxSockAddress, wxObject)

    TClassDefExtend(wxSocketBase, wxObject)

        TClassDefExtend(wxSocketClient, wxSocketBase)

            TClassDefExtend(wxSocketEvent, wxEvent)

                TClassDefExtend(wxSocketInputStream, wxInputStream)

                    TClassDefExtend(wxSocketOutputStream, wxOutputStream)

                        TClassDefExtend(wxSocketServer, wxSocketBase)

                            TClassDefExtend(wxSpinButton, wxControl) TClass(wxSpinButton)
                                wxSpinButton_Create(TClass(wxWindow) parent, int id,
                                                    TRect(left, top, width, height), long style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxSpinButton_SetIncrement(TSelf(wxSpinButton) pObject, int value);
int wxSpinButton_GetMax(TSelf(wxSpinButton) pObject);
int wxSpinButton_GetMin(TSelf(wxSpinButton) pObject);
int wxSpinButton_GetValue(TSelf(wxSpinButton) pObject);
void wxSpinButton_SetRange(TSelf(wxSpinButton) pObject, int minVal, int maxVal);
void wxSpinButton_SetValue(TSelf(wxSpinButton) pObject, int val);

TClassDefExtend(wxSpinCtrl, wxControl) TClass(wxSpinCtrl)
    wxSpinCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                      TRect(left, top, width, height), long style, int minVal, int maxVal,
                      int init);
int wxSpinCtrl_GetBase(TSelf(wxSpinCtrl) pObject);
TBool wxSpinCtrl_SetBase(TSelf(wxSpinCtrl) pObject, int base);
int wxSpinCtrl_GetMax(TSelf(wxSpinCtrl) pObject);
int wxSpinCtrl_GetMin(TSelf(wxSpinCtrl) pObject);
int wxSpinCtrl_GetValue(TSelf(wxSpinCtrl) pObject);
void wxSpinCtrl_SetRange(TSelf(wxSpinCtrl) pObject, int min_val, int max_val);
void wxSpinCtrl_SetValue(TSelf(wxSpinCtrl) pObject, int val);
void wxSpinCtrl_SetIncrement(TSelf(wxSpinCtrl) pObject, int inc);
void wxSpinCtrl_SetValueString(TSelf(wxSpinCtrl) pObject, TClass(wxString) value);

TClassDefExtend(wxSpinCtrlDouble, wxControl) TClass(wxSpinCtrlDouble)
    wxSpinCtrlDouble_Create(TClass(wxWindow) parent, int id, TClass(wxString) value,
                            TRect(x, y, width, height), int style, double min, double max,
                            double initial, double inc);
double wxSpinCtrlDouble_GetValue(TSelf(wxSpinCtrlDouble) self);
void wxSpinCtrlDouble_SetValue(TSelf(wxSpinCtrlDouble) self, double value);
void wxSpinCtrlDouble_SetValueString(TSelf(wxSpinCtrlDouble) self, TClass(wxString) value);
void wxSpinCtrlDouble_SetRange(TSelf(wxSpinCtrlDouble) self, double minVal, double maxVal);
double wxSpinCtrlDouble_GetMin(TSelf(wxSpinCtrlDouble) self);
double wxSpinCtrlDouble_GetMax(TSelf(wxSpinCtrlDouble) self);
void wxSpinCtrlDouble_SetIncrement(TSelf(wxSpinCtrlDouble) self, double inc);
double wxSpinCtrlDouble_GetIncrement(TSelf(wxSpinCtrlDouble) self);
void wxSpinCtrlDouble_SetDigits(TSelf(wxSpinCtrlDouble) self, unsigned int digits);
unsigned int wxSpinCtrlDouble_GetDigits(TSelf(wxSpinCtrlDouble) self);

TClassDefExtend(wxSpinEvent, wxNotifyEvent) int wxSpinEvent_GetPosition(TSelf(wxSpinEvent) pObject);
void wxSpinEvent_SetPosition(TSelf(wxSpinEvent) pObject, int pos);

TClassDefExtend(wxSplashScreen, wxFrame) TClass(wxSplashScreen)
    wxSplashScreen_Create(TClass(wxBitmap) bitmap, long splashStyle, int milliseconds,
                          TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                          long style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxSplashScreen_GetSplashWindow(TSelf(wxSplashScreen) pObject);

long wxSplashScreen_GetSplashStyle(TSelf(wxSplashScreen) pObject);
int wxSplashScreen_GetTimeout(TSelf(wxSplashScreen) pObject);

TClassDefExtend(wxSplitterEvent, wxNotifyEvent)

    TClassDefExtend(wxSplitterWindow, wxWindow) TClass(wxSplitterWindow)
        wxSplitterWindow_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                                int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxSplitterWindow_SashHitTest(TSelf(wxSplitterWindow) pObject, int x, int y);
void wxSplitterWindow_SizeWindows(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetBorderSize(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetMinimumPaneSize(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetSashPosition(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetSashSize(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetSplitMode(TSelf(wxSplitterWindow) pObject);
TClass(wxWindow) wxSplitterWindow_GetWindow1(TSelf(wxSplitterWindow) pObject);
TClass(wxWindow) wxSplitterWindow_GetWindow2(TSelf(wxSplitterWindow) pObject);
void wxSplitterWindow_Initialize(TSelf(wxSplitterWindow) pObject, TClass(wxWindow) window);
TBool wxSplitterWindow_IsSplit(TSelf(wxSplitterWindow) pObject);
TBool wxSplitterWindow_ReplaceWindow(TSelf(wxSplitterWindow) pObject, TClass(wxWindow) winOld,
                                     TClass(wxWindow) winNew);
void wxSplitterWindow_SetBorderSize(TSelf(wxSplitterWindow) pObject, int width);
// wx 3.3 declares SetSashSize() as a deprecated inline no-op (wx/generic/splitter.h:232),
// the same shape as SetBorderSize() above, but GUI builders still emit the call for the
// sash-size property. Binding it keeps generated source compatible in every backend; the
// call has no effect, exactly as it has none in C++.
void wxSplitterWindow_SetSashSize(TSelf(wxSplitterWindow) pObject, int width);
void wxSplitterWindow_SetMinimumPaneSize(TSelf(wxSplitterWindow) pObject, int min);
void wxSplitterWindow_SetSashPosition(TSelf(wxSplitterWindow) pObject, int position, TBool redraw);
void wxSplitterWindow_SetSplitMode(TSelf(wxSplitterWindow) pObject, int mode);
TBool wxSplitterWindow_SplitHorizontally(TSelf(wxSplitterWindow) pObject, TClass(wxWindow) window1,
                                         TClass(wxWindow) window2, int sashPosition);
TBool wxSplitterWindow_SplitVertically(TSelf(wxSplitterWindow) pObject, TClass(wxWindow) window1,
                                       TClass(wxWindow) window2, int sashPosition);
TBool wxSplitterWindow_Unsplit(TSelf(wxSplitterWindow) pObject, TClass(wxWindow) toRemove);
double wxSplitterWindow_GetSashGravity(TSelf(wxSplitterWindow) pObject);
void wxSplitterWindow_SetSashGravity(TSelf(wxSplitterWindow) pObject, double gravity);
void wxSplitterWindow_UpdateSize(TSelf(wxSplitterWindow) pObject);
void wxSplitterWindow_SetSashInvisible(TSelf(wxSplitterWindow) pObject, TBool invisible);
TBool wxSplitterWindow_IsSashInvisible(TSelf(wxSplitterWindow) pObject);
int wxSplitterWindow_GetDefaultSashSize(TSelf(wxSplitterWindow) pObject);

TClassDefExtend(wxStaticBitmap, wxControl) TClass(wxStaticBitmap)
    wxStaticBitmap_Create(TClass(wxWindow) parent, int id, TClass(wxBitmap) bitmap,
                          TRect(left, top, width, height), int style);
// The wxBitmapBundle overload of the constructor (wxSamples/src/animate/anitest.cpp:211
// constructs a wxStaticBitmap from a default, empty bundle).  A bundle is not a wxBitmap,
// so it needs its own export rather than a cast at the call site.
TClass(wxStaticBitmap)
    wxStaticBitmap_CreateWithBundle(TClass(wxWindow) parent, int id, TClass(wxBitmapBundle) bitmap,
                                    TRect(left, top, width, height), int style);
void wxStaticBitmap_Delete(TSelf(wxStaticBitmap) pObject);
void wxStaticBitmap_GetBitmap(TSelf(wxStaticBitmap) pObject, TClassRef(wxBitmap) ref);
void wxStaticBitmap_GetIcon(TSelf(wxStaticBitmap) pObject, TClassRef(wxIcon) ref);
void wxStaticBitmap_SetBitmap(TSelf(wxStaticBitmap) pObject, TClass(wxBitmap) bitmap);
void wxStaticBitmap_SetIcon(TSelf(wxStaticBitmap) pObject, TClass(wxIcon) icon);
void wxStaticBitmap_SetScaleMode(TSelf(wxStaticBitmap) pObject, int scale_mode);
int wxStaticBitmap_GetScaleMode(TSelf(wxStaticBitmap) pObject);

TClassDefExtend(wxStaticBox, wxControl) TClass(wxStaticBox)
    wxStaticBox_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                       TRect(left, top, width, height), int style);
TClass(wxStaticBox)
    wxStaticBox_CreateWithLabelWindow(TClass(wxWindow) parent, int id, TClass(wxWindow) label,
                                      TRect(left, top, width, height), int style);
void wxStaticBox_GetBordersForSizer(TSelf(wxStaticBox) self, TIntOut borderTop,
                                    TIntOut borderOther);

TClassDefExtend(wxStaticBoxSizer, wxBoxSizer) TClassOwned(wxSize)
    wxStaticBoxSizer_CalcMin(TSelf(wxStaticBoxSizer) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxStaticBoxSizer_Detach(TSelf(wxStaticBoxSizer) pObject, void* window);
TClass(wxStaticBoxSizer) wxStaticBoxSizer_Create(TClass(wxStaticBox) box, int orient);
TClass(wxStaticBox) wxStaticBoxSizer_GetStaticBox(TSelf(wxStaticBoxSizer) pObject);
void wxStaticBoxSizer_RecalcSizes(TSelf(wxStaticBoxSizer) pObject);

TClassDefExtend(wxStdDialogButtonSizer, wxBoxSizer) TClass(wxStdDialogButtonSizer)
    wxStdDialogButtonSizer_Create();
void wxStdDialogButtonSizer_AddButton(TSelf(wxStdDialogButtonSizer) pObject,
                                      TClass(wxButton) button);
void wxStdDialogButtonSizer_SetAffirmativeButton(TSelf(wxStdDialogButtonSizer) pObject,
                                                 TClass(wxButton) button);
void wxStdDialogButtonSizer_SetNegativeButton(TSelf(wxStdDialogButtonSizer) pObject,
                                              TClass(wxButton) button);
void wxStdDialogButtonSizer_SetCancelButton(TSelf(wxStdDialogButtonSizer) pObject,
                                            TClass(wxButton) button);
void wxStdDialogButtonSizer_Realize(TSelf(wxStdDialogButtonSizer) pObject);
TClass(wxButton) wxStdDialogButtonSizer_GetAffirmativeButton(TSelf(wxStdDialogButtonSizer) pObject);
TClass(wxButton) wxStdDialogButtonSizer_GetApplyButton(TSelf(wxStdDialogButtonSizer) pObject);
TClass(wxButton) wxStdDialogButtonSizer_GetNegativeButton(TSelf(wxStdDialogButtonSizer) pObject);
TClass(wxButton) wxStdDialogButtonSizer_GetCancelButton(TSelf(wxStdDialogButtonSizer) pObject);
TClass(wxButton) wxStdDialogButtonSizer_GetHelpButton(TSelf(wxStdDialogButtonSizer) pObject);

TClassDefExtend(wxStaticLine, wxControl) TClass(wxStaticLine)
    wxStaticLine_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height),
                        int style);
int wxStaticLine_GetDefaultSize(TSelf(wxStaticLine) pObject);
TBool wxStaticLine_IsVertical(TSelf(wxStaticLine) pObject);

TClassDefExtend(wxStaticText, wxControl) TClass(wxStaticText)
    wxStaticText_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                        TRect(left, top, width, height), int style);
void wxStaticText_Wrap(TSelf(wxStaticText) self, int width);
TBool wxStaticText_IsEllipsized(TSelf(wxStaticText) self);

TClassDefExtend(wxStatusBar, wxControl) TClass(wxStatusBar)
    wxStatusBar_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
int wxStatusBar_GetBorderX(TSelf(wxStatusBar) pObject);
int wxStatusBar_GetBorderY(TSelf(wxStatusBar) pObject);
int wxStatusBar_GetFieldsCount(TSelf(wxStatusBar) pObject);
TClass(wxString) wxStatusBar_GetStatusText(TSelf(wxStatusBar) pObject, int number);
void wxStatusBar_SetFieldsCount(TSelf(wxStatusBar) pObject, TArrayInt(number, widths));
void wxStatusBar_SetMinHeight(TSelf(wxStatusBar) pObject, int height);
void wxStatusBar_SetStatusText(TSelf(wxStatusBar) pObject, TClass(wxString) text, int number);
void wxStatusBar_SetStatusWidths(TSelf(wxStatusBar) pObject, TArrayInt(count, widths));
TBool wxStatusBar_GetFieldRect(TSelf(wxStatusBar) pObject, int i, TRectOut(x, y, w, h));
void wxStatusBar_SetStatusStyles(TSelf(wxStatusBar) pObject, int n, TIntArrayIn styles);
void wxStatusBar_PushStatusText(TSelf(wxStatusBar) pObject, TClass(wxString) text, int field);
void wxStatusBar_PopStatusText(TSelf(wxStatusBar) pObject, int field);
int wxStatusBar_GetStatusWidth(TSelf(wxStatusBar) pObject, int n);
int wxStatusBar_GetStatusStyle(TSelf(wxStatusBar) pObject, int n);

TClassDef(wxStopWatch) TClass(wxStopWatch) wxStopWatch_Create();
void wxStopWatch_Delete(TSelf(wxStopWatch) pObject);
void wxStopWatch_Start(TSelf(wxStopWatch) pObject, int msec);
void wxStopWatch_Pause(TSelf(wxStopWatch) pObject);
void wxStopWatch_Resume(TSelf(wxStopWatch) pObject);
int wxStopWatch_Time(TSelf(wxStopWatch) pObject);

TClassDef(wxStreamBase) int wxStreamBase_GetLastError(TSelf(wxStreamBase) pObject);
int wxStreamBase_GetSize(TSelf(wxStreamBase) pObject);
TBool wxStreamBase_IsOk(TSelf(wxStreamBase) pObject);

TClassDef(wxStreamBuffer)

    TClassDef(wxStreamToTextRedirector) TClass(wxStreamToTextRedirector)
        wxStreamToTextRedirector_Create(TClass(wxTextCtrl) textctrl);
void wxStreamToTextRedirector_Delete(TSelf(wxStreamToTextRedirector) pObject);
// The redirector keeps the ostream it redirected private and exposes no accessor, so this
// export writes through the stream the redirector installed.  It is a no-op once the
// redirector has been deleted, so a stale handle cannot reach the console.
void wxStreamToTextRedirector_WriteString(TSelf(wxStreamToTextRedirector) pObject, TString buffer,
                                          int len);

// wxString_Create and wxString_CreateLen interpret their bytes in the current locale.
// wxString_CreateUTF8 treats them as UTF-8; the Julia binding uses it.  wxString_GetString
// writes the UTF-8 bytes plus a terminating NUL and returns the byte count.
TClassDef(wxString) TClass(wxString) wxString_Create(TString buffer);
TClass(wxString) wxString_CreateUTF8(TString buffer);
TClass(wxString) wxString_CreateLen(TString buffer, int len);
void wxString_Delete(TSelf(wxString) pObject);
int wxString_GetString(TSelf(wxString) pObject, TStringOut buffer);
size_t wxString_Length(TSelf(wxString) pObject);
// wxString -> number conversions.  Each returns 1 and stores the value when the
// whole string converts, 0 otherwise.  Base 10, matching the C++ default argument.
TBool wxString_ToLong(TSelf(wxString) pObject, TLongOut value);
TBool wxString_ToLongLong(TSelf(wxString) pObject, TInt64Out value);
TBool wxString_ToDouble(TSelf(wxString) pObject, TDoubleOut value);

// ---- Phase 6 / W0: the wxString surface (docs/expressiveness.md) ----
// Ownership and string shape follow docs/expressiveness.md and plan §6.3: a TString return is
// UTF-8 bytes dup'ed by the wrapper and released with wxCFree; a TClass(wxString) parameter is
// borrowed and non-null; TClassOwned is an allocating non-constructor method; a character is an
// int carrying a Unicode code point.  An in-place mutator returns void; the receiver is mutated.
// A parameter documented nullable is tested for null in the body.
//
// Constructors: one export per distinct C signature.
TClass(wxString) wxString_CreateDefault();
TClass(wxString) wxString_CreateFromChar(int ch, int count);
TClass(wxString) wxString_CreateCopy(TClass(wxString) str);
TClass(wxString) wxString_CreateCopyLen(TClass(wxString) str, int len);
TClass(wxString) wxString_CreateCopySub(TClass(wxString) str, int pos, int len);
TClass(wxString) wxString_CreateRange(TString first, TString last);
TClass(wxString) wxString_CreateRepeat(int count, int ch);
// State, length and capacity.
size_t wxString_Len(TSelf(wxString) pObject);
TBool wxString_IsEmpty(TSelf(wxString) pObject);
TBool wxString_IsNull(TSelf(wxString) pObject);
TBool wxString_IsAscii(TSelf(wxString) pObject);
TBool wxString_IsNumber(TSelf(wxString) pObject);
TBool wxString_IsWord(TSelf(wxString) pObject);
void wxString_Clear(TSelf(wxString) pObject);
void wxString_Empty(TSelf(wxString) pObject);
TBool wxString_Alloc(TSelf(wxString) pObject, int len);
TBool wxString_Shrink(TSelf(wxString) pObject);
void wxString_Truncate(TSelf(wxString) pObject, int len);
// Extraction.  wxString_Mid takes a negative count to mean "to the end".
TString wxString_Mid(TSelf(wxString) pObject, int first, int count);
TString wxString_Left(TSelf(wxString) pObject, int count);
TString wxString_Right(TSelf(wxString) pObject, int count);
TString wxString_SubString(TSelf(wxString) pObject, int from, int to);
// wxString_Strip: 1 = leading, 2 = trailing (the C++ default), 3 = both.
TString wxString_Strip(TSelf(wxString) pObject, int where);
TClassOwned(wxString) wxString_Clone(TSelf(wxString) pObject);
// Search and predicates.  The Find/First/Last family returns -1 when not found (wxNOT_FOUND).
int wxString_Find(TSelf(wxString) pObject, TClass(wxString) other);
int wxString_FindStr(TSelf(wxString) pObject, TString pattern);
int wxString_FindChar(TSelf(wxString) pObject, int ch, TBool from_end);
int wxString_First(TSelf(wxString) pObject, int ch);
int wxString_FirstStr(TSelf(wxString) pObject, TClass(wxString) str);
int wxString_Last(TSelf(wxString) pObject, int ch);
int wxString_LastChar(TSelf(wxString) pObject);
int wxString_Index(TSelf(wxString) pObject, int ch);
int wxString_Freq(TSelf(wxString) pObject, int ch);
TBool wxString_Contains(TSelf(wxString) pObject, TClass(wxString) str);
// `rest` is nullable: pass NULL when only the boolean result is wanted.
TBool wxString_StartsWith(TSelf(wxString) pObject, TClass(wxString) prefix, TClass(wxString) rest);
TBool wxString_EndsWith(TSelf(wxString) pObject, TClass(wxString) suffix, TClass(wxString) rest);
TBool wxString_Matches(TSelf(wxString) pObject, TClass(wxString) mask);
TString wxString_After(TSelf(wxString) pObject, int ch);
TString wxString_AfterFirst(TSelf(wxString) pObject, int ch);
TString wxString_AfterLast(TSelf(wxString) pObject, int ch);
TString wxString_Before(TSelf(wxString) pObject, int ch);
// `rest` is nullable (the C++ signature defaults it to nullptr).
TString wxString_BeforeFirst(TSelf(wxString) pObject, int ch, TClass(wxString) rest);
TString wxString_BeforeLast(TSelf(wxString) pObject, int ch, TClass(wxString) rest);
int wxString_GetChar(TSelf(wxString) pObject, int index);
void wxString_SetChar(TSelf(wxString) pObject, int index, int ch);
// Comparison.
int wxString_Cmp(TSelf(wxString) pObject, TClass(wxString) other);
int wxString_CmpStr(TSelf(wxString) pObject, TString text);
int wxString_CmpNoCase(TSelf(wxString) pObject, TClass(wxString) other);
TBool wxString_IsSameAs(TSelf(wxString) pObject, TClass(wxString) str, TBool compare_with_case);
TBool wxString_IsSameAsStr(TSelf(wxString) pObject, TString str, TBool compare_with_case);
TBool wxString_IsSameAsChar(TSelf(wxString) pObject, int ch, TBool compare_with_case);
// Case and whitespace.
TString wxString_Upper(TSelf(wxString) pObject);
TString wxString_Lower(TSelf(wxString) pObject);
TString wxString_Capitalize(TSelf(wxString) pObject);
void wxString_MakeUpper(TSelf(wxString) pObject);
void wxString_MakeLower(TSelf(wxString) pObject);
void wxString_MakeCapitalized(TSelf(wxString) pObject);
void wxString_UpperCase(TSelf(wxString) pObject);
void wxString_LowerCase(TSelf(wxString) pObject);
void wxString_Trim(TSelf(wxString) pObject, TBool from_right);
void wxString_Pad(TSelf(wxString) pObject, int count, int ch_pad, TBool from_right);
// In-place mutation.
void wxString_Append(TSelf(wxString) pObject, TClass(wxString) str);
void wxString_AppendStr(TSelf(wxString) pObject, TString text);
void wxString_AppendStrLen(TSelf(wxString) pObject, TString text, int len);
void wxString_AppendChar(TSelf(wxString) pObject, int ch, int count);
void wxString_Prepend(TSelf(wxString) pObject, TClass(wxString) str);
int wxString_Replace(TSelf(wxString) pObject, TClass(wxString) old_text, TClass(wxString) new_text,
                     TBool replace_all);
void wxString_Remove(TSelf(wxString) pObject, int pos);
void wxString_RemoveRange(TSelf(wxString) pObject, int start, int len);
void wxString_RemoveLast(TSelf(wxString) pObject, int count);
// A negative `len` means the whole UTF-8 string.
void wxString_AssignFromUTF8(TSelf(wxString) pObject, TString utf8, int len);
void wxString_AssignFromUTF8Unchecked(TSelf(wxString) pObject, TString utf8, int len);
// Numeric conversion.  Base 10, matching the C++ default argument; 1 = converted, 0 = not.
TBool wxString_ToInt(TSelf(wxString) pObject, TIntOut value);
TBool wxString_ToUInt(TSelf(wxString) pObject, TUIntOut value);
TBool wxString_ToULong(TSelf(wxString) pObject, TULongInOut value);
// The bit pattern is written as a signed 64-bit value; a result above INT64_MAX reads negative.
TBool wxString_ToULongLong(TSelf(wxString) pObject, TInt64Out value);
TBool wxString_ToCLong(TSelf(wxString) pObject, TLongOut value);
TBool wxString_ToCULong(TSelf(wxString) pObject, TULongInOut value);
TBool wxString_ToCDouble(TSelf(wxString) pObject, TDoubleOut value);
TString wxString_ToAscii(TSelf(wxString) pObject, int replace_with);
TString wxString_To8BitData(TSelf(wxString) pObject);
TString wxString_ToUTF8(TSelf(wxString) pObject);
// Factories.  A negative `len` means the whole C string.
TClass(wxString) wxString_From8BitData(TString data);
TClass(wxString) wxString_From8BitDataLen(TString data, int len);
TClass(wxString) wxString_FromAscii(int ascii);
TClass(wxString) wxString_FromAsciiStr(TString ascii);
TClass(wxString) wxString_FromAsciiStrLen(TString ascii, int len);
TClass(wxString) wxString_FromDouble(double value);
TClass(wxString) wxString_FromDoublePrecision(double value, int precision);
TClass(wxString) wxString_FromCDouble(double value);
TClass(wxString) wxString_FromCDoublePrecision(double value, int precision);
TClass(wxString) wxString_FromUTF8(TString utf8);
TClass(wxString) wxString_FromUTF8Len(TString utf8, int len);
TClass(wxString) wxString_FromUTF8Unchecked(TString utf8);
TClass(wxString) wxString_FromUTF8UncheckedLen(TString utf8, int len);

TClassDefExtend(wxStringClientData, wxClientData) TClass(wxStringClientData)
    wxStringClientData_Create();
TClass(wxStringClientData) wxStringClientData_CreateWithData(TClass(wxString) data);
void wxStringClientData_Delete(TSelf(wxStringClientData) pObject);
TClassOwned(wxString) wxStringClientData_GetData(TSelf(wxStringClientData) pObject);
void wxStringClientData_SetData(TSelf(wxStringClientData) pObject, TClass(wxString) data);
// Downcast for the wxClientData a control or event hands back. Returns NULL when `data`
// does not really point at a wxStringClientData, exactly like a C++ dynamic_cast, so a
// binding can reach wxStringClientData_GetData without an unchecked cast.
TClass(wxStringClientData) wxStringClientData_FromClientData(TClass(wxClientData) data);

TClassDefExtend(wxStringTokenizer, wxObject)

    TClassDefExtend(wxSysColourChangedEvent, wxEvent) TClass(wxSysColourChangedEvent)
        wxSysColourChangedEvent_Create();
void wxSysColourChangedEvent_Delete(TSelf(wxSysColourChangedEvent) pObject);

TClassDefExtend(wxSysMetricChangedEvent, wxEvent) TClass(wxSysMetricChangedEvent)
    wxSysMetricChangedEvent_Create();
void wxSysMetricChangedEvent_Delete(TSelf(wxSysMetricChangedEvent) pObject);
int wxSysMetricChangedEvent_GetMetric(TSelf(wxSysMetricChangedEvent) pObject);

TClassDefExtend(wxSystemOptions, wxObject)

    TClassDefExtend(wxSystemSettings,
                    wxObject) void wxSystemSettings_GetColour(int index, TClassRef(wxColour) ref);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxSystemAppearance) wxSystemSettings_GetAppearance();
void wxSystemSettings_GetFont(int index, TClassRef(wxFont) ref);
int wxSystemSettings_GetMetric(int index);
int wxSystemSettings_GetScreenType();
// SetScreenType() overrides the screen design wxWidgets would otherwise guess from the
// display; the ms_screen static it assigns is an internal cache, not a port value.
void wxSystemSettings_SetScreenType(int screen);
TClassOwned(wxColour)
    wxSystemSettings_SelectLightDark(TClass(wxColour) colForLight, TClass(wxColour) colForDark);

TClassDef(wxSystemAppearance) TBool wxSystemAppearance_IsDark(TSelf(wxSystemAppearance) pObject);
TBool wxSystemAppearance_IsSystemDark(TSelf(wxSystemAppearance) pObject);
TBool wxSystemAppearance_AreAppsDark(TSelf(wxSystemAppearance) pObject);
TBool wxSystemAppearance_IsUsingDarkBackground(TSelf(wxSystemAppearance) pObject);
TClass(wxString) wxSystemAppearance_GetName(TSelf(wxSystemAppearance) pObject);
void wxSystemAppearance_Delete(TSelf(wxSystemAppearance) pObject);

TClassDefExtend(wxTabCtrl, wxControl)

    TClassDefExtend(wxTabEvent, wxCommandEvent)

        TClassDefExtend(wxTablesInUse, wxObject)

            TClassDefExtend(wxTaskBarIcon, wxEvtHandler) TClass(wxTaskBarIcon)
                wxTaskBarIcon_Create();
void wxTaskBarIcon_Delete(TSelf(wxTaskBarIcon) pObject);
/* TClass(wxMenu)  wxTaskBarIcon_CreatePopupMenu( TSelf(wxTaskBarIcon) pObject );
 */
TBool wxTaskBarIcon_IsIconInstalled(TSelf(wxTaskBarIcon) pObject);
TBool wxTaskBarIcon_IsOk(TSelf(wxTaskBarIcon) pObject);
TBool wxTaskBarIcon_PopupMenu(TSelf(wxTaskBarIcon) pObject, TClass(wxMenu) menu);
TBool wxTaskBarIcon_RemoveIcon(TSelf(wxTaskBarIcon) pObject);
TBool wxTaskBarIcon_SetIcon(TSelf(wxTaskBarIcon) pObject, TClass(wxIcon) icon,
                            TClass(wxString) text);

TClassDef(wxTempFile)

    TClassDef(wxTextAttr)

        TClassDefExtend(wxTextCtrl, wxControl) void wxTextCtrl_AppendText(TSelf(wxTextCtrl) pObject,
                                                                          TClass(wxString) text);
TBool wxTextCtrl_CanCopy(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_CanCut(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_CanPaste(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_CanRedo(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_CanUndo(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_ChangeValue(TSelf(wxTextCtrl) pObject, TClass(wxString) text);
void wxTextCtrl_Clear(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_Copy(TSelf(wxTextCtrl) pObject);
TClass(wxTextCtrl) wxTextCtrl_Create(TClass(wxWindow) parent, int id, TClass(wxString) text,
                                     TRect(left, top, width, height), long style);
void wxTextCtrl_Cut(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_DiscardEdits(TSelf(wxTextCtrl) pObject);
long wxTextCtrl_GetInsertionPoint(TSelf(wxTextCtrl) pObject);
long wxTextCtrl_GetLastPosition(TSelf(wxTextCtrl) pObject);
int wxTextCtrl_GetLineLength(TSelf(wxTextCtrl) pObject, long lineNo);
TClass(wxString) wxTextCtrl_GetLineText(TSelf(wxTextCtrl) pObject, long lineNo);
int wxTextCtrl_GetNumberOfLines(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_GetSelection(TSelf(wxTextCtrl) pObject, void* from, void* toPos);
TClass(wxString) wxTextCtrl_GetValue(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_IsEditable(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_IsModified(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_LoadFile(TSelf(wxTextCtrl) pObject, TClass(wxString) file, int fileType);
void wxTextCtrl_Paste(TSelf(wxTextCtrl) pObject);
int wxTextCtrl_PositionToXY(TSelf(wxTextCtrl) pObject, long pos, TPointOutLong(x, y));
void wxTextCtrl_Redo(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_Remove(TSelf(wxTextCtrl) pObject, long from, long toPos);
void wxTextCtrl_Replace(TSelf(wxTextCtrl) pObject, long from, long toPos, TClass(wxString) value);
TBool wxTextCtrl_SaveFile(TSelf(wxTextCtrl) pObject, TClass(wxString) file, int fileType);
void wxTextCtrl_SetEditable(TSelf(wxTextCtrl) pObject, TBool editable);
void wxTextCtrl_MarkDirty(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_IsSingleLine(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_IsMultiLine(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_SetModified(TSelf(wxTextCtrl) pObject, TBool modified);
void wxTextCtrl_EmptyUndoBuffer(TSelf(wxTextCtrl) pObject);
TClass(wxTextAttr) wxTextCtrl_GetDefaultStyle(TSelf(wxTextCtrl) pObject);
TBool wxTextCtrl_GetStyle(TSelf(wxTextCtrl) pObject, long position, TClass(wxTextAttr) style);
TBool wxTextCtrl_SetDefaultStyle(TSelf(wxTextCtrl) pObject, TClass(wxTextAttr) style);
void wxTextCtrl_SetMaxLength(TSelf(wxTextCtrl) pObject, long len);
TBool wxTextCtrl_SetStyle(TSelf(wxTextCtrl) pObject, long start, long end,
                          TClass(wxTextAttr) style);
void wxTextCtrl_SetInsertionPoint(TSelf(wxTextCtrl) pObject, long pos);
void wxTextCtrl_SetInsertionPointEnd(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_SetSelection(TSelf(wxTextCtrl) pObject, long from, long toPos);
void wxTextCtrl_SetValue(TSelf(wxTextCtrl) pObject, TClass(wxString) value);
void wxTextCtrl_ShowPosition(TSelf(wxTextCtrl) pObject, long pos);
void wxTextCtrl_Undo(TSelf(wxTextCtrl) pObject);
void wxTextCtrl_WriteText(TSelf(wxTextCtrl) pObject, TClass(wxString) text);
long wxTextCtrl_XYToPosition(TSelf(wxTextCtrl) pObject, TPointLong(x, y));

TClassDefExtend(wxTextDataObject, wxDataObjectSimple) TClass(wxTextDataObject)
    TextDataObject_Create(TClass(wxString) text);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxString) wxTextDataObject_GetText(TSelf(wxTextDataObject) pObject);
void wxTextDataObject_SetText(TSelf(wxTextDataObject) pObject, TClass(wxString) text);
void TextDataObject_Delete(TSelf(wxTextDataObject) pObject);
TClass(wxString) TextDataObject_GetText(TSelf(wxTextDataObject) pObject);
void TextDataObject_SetText(TSelf(wxTextDataObject) pObject, TClass(wxString) text);

TClassDefExtend(wxTextDropTarget, wxDropTarget)

    /* wxTextEntry (mixin — works with wxTextCtrl, wxComboBox, wxSearchCtrl, wxSpinCtrl, etc.) */
    TClassDef(wxTextEntry) void wxTextEntry_SetValue(TClass(wxTextEntry) self,
                                                     TClass(wxString) value);
void wxTextEntry_ChangeValue(TClass(wxTextEntry) self, TClass(wxString) value);
TClass(wxString) wxTextEntry_GetValue(TClass(wxTextEntry) self);
TClass(wxString) wxTextEntry_GetRange(TClass(wxTextEntry) self, long from, long to);
TBool wxTextEntry_IsEmpty(TClass(wxTextEntry) self);
void wxTextEntry_WriteText(TClass(wxTextEntry) self, TClass(wxString) text);
void wxTextEntry_AppendText(TClass(wxTextEntry) self, TClass(wxString) text);
void wxTextEntry_Replace(TClass(wxTextEntry) self, long from, long to, TClass(wxString) value);
void wxTextEntry_Remove(TClass(wxTextEntry) self, long from, long to);
void wxTextEntry_Clear(TClass(wxTextEntry) self);
void wxTextEntry_RemoveSelection(TClass(wxTextEntry) self);
void wxTextEntry_Copy(TClass(wxTextEntry) self);
void wxTextEntry_Cut(TClass(wxTextEntry) self);
void wxTextEntry_Paste(TClass(wxTextEntry) self);
TBool wxTextEntry_CanCopy(TClass(wxTextEntry) self);
TBool wxTextEntry_CanCut(TClass(wxTextEntry) self);
TBool wxTextEntry_CanPaste(TClass(wxTextEntry) self);
void wxTextEntry_Undo(TClass(wxTextEntry) self);
void wxTextEntry_Redo(TClass(wxTextEntry) self);
TBool wxTextEntry_CanUndo(TClass(wxTextEntry) self);
TBool wxTextEntry_CanRedo(TClass(wxTextEntry) self);
void wxTextEntry_SetInsertionPoint(TClass(wxTextEntry) self, long pos);
void wxTextEntry_SetInsertionPointEnd(TClass(wxTextEntry) self);
long wxTextEntry_GetInsertionPoint(TClass(wxTextEntry) self);
long wxTextEntry_GetLastPosition(TClass(wxTextEntry) self);
void wxTextEntry_SetSelection(TClass(wxTextEntry) self, long from, long to);
void wxTextEntry_SelectAll(TClass(wxTextEntry) self);
void wxTextEntry_SelectNone(TClass(wxTextEntry) self);
void wxTextEntry_GetSelection(TClass(wxTextEntry) self, TLongOut from, TLongOut to);
TBool wxTextEntry_HasSelection(TClass(wxTextEntry) self);
TClass(wxString) wxTextEntry_GetStringSelection(TClass(wxTextEntry) self);
TBool wxTextEntry_IsEditable(TClass(wxTextEntry) self);
void wxTextEntry_SetEditable(TClass(wxTextEntry) self, TBool editable);
void wxTextEntry_SetMaxLength(TClass(wxTextEntry) self, unsigned long len);
void wxTextEntry_ForceUpper(TClass(wxTextEntry) self);
TBool wxTextEntry_SetHint(TClass(wxTextEntry) self, TClass(wxString) hint);
TClass(wxString) wxTextEntry_GetHint(TClass(wxTextEntry) self);
TBool wxTextEntry_SetMargins(TClass(wxTextEntry) self, int left, int top);
void wxTextEntry_GetMargins(TClass(wxTextEntry) self, TPointOut(left, top));
TBool wxTextEntry_AutoComplete(TClass(wxTextEntry) self, int count, void* items);
// Fixed-list auto-completion from a wxArrayString. Preferred over
// wxTextEntry_AutoComplete, which needs a hand-built `const char**` array.
TBool wxTextEntry_AutoCompleteStrings(TClass(wxTextEntry) self, TClass(wxArrayString) items);
TBool wxTextEntry_AutoCompleteFileNames(TClass(wxTextEntry) self);
TBool wxTextEntry_AutoCompleteDirectories(TClass(wxTextEntry) self);
// Installs a user-defined completer; the control takes ownership of it and deletes it.
// Pass a null completer to disable auto-completion.
TBool wxTextEntry_AutoCompleteCompleter(TClass(wxTextEntry) self,
                                        TClass(wxTextCompleterSimple) completer);
// SetCompleter is the name callers use for installing a completer.  wxWidgets
// spells the same operation AutoComplete(wxTextCompleter*), so this export
// forwards to it and discards the "auto-completion supported" result; use
// wxTextEntry_AutoCompleteCompleter when that result is needed.  As with
// AutoComplete, the control takes ownership of the completer and deletes it.
void wxTextEntry_SetCompleter(TClass(wxTextEntry) self, TClass(wxTextCompleterSimple) completer);

TClassDefExtend(wxTextEntryDialog, wxDialog) TClass(wxTextEntryDialog)
    wxTextEntryDialog_Create(TClass(wxWindow) parent, TClass(wxString) message,
                             TClass(wxString) caption, TClass(wxString) value, long style, int x,
                             int y, TSize(sz_w, sz_h));
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTextEntryDialog_SetHint(TSelf(wxTextEntryDialog) pObject, TClass(wxString) hint);
TClass(wxString) wxTextEntryDialog_GetValue(TSelf(wxTextEntryDialog) pObject);
void wxTextEntryDialog_SetValue(TSelf(wxTextEntryDialog) pObject, TClass(wxString) value);

TClassDefExtend(wxPasswordEntryDialog, wxTextEntryDialog) TClass(wxPasswordEntryDialog)
    // Mirrors the wxWidgets constructor exactly: wxPasswordEntryDialog takes a position but no
    // size, unlike wxTextEntryDialog.  Call wxWindow_SetSize* on the result for a custom size.
    wxPasswordEntryDialog_Create(TClass(wxWindow) parent, TClass(wxString) message,
                                 TClass(wxString) caption, TClass(wxString) value, long style,
                                 int x, int y);

TClassDefExtend(wxTextValidator, wxValidator) TClass(wxTextValidator)
    // wxTextValidator RETAINS the wxString* passed as `val` and reads and writes it from
    // TransferToWindow/TransferFromWindow, so the caller must keep it alive for the
    // validator's whole life.  A null val is legal and disables the transfer.
    wxTextValidator_Create(int style, void* val);  // wxString*
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTextValidator_AddCharIncludes(TSelf(wxTextValidator) pObject, TClass(wxString) chars);
TClass(wxString) wxTextValidator_GetCharExcludes(TSelf(wxTextValidator) pObject);
TClass(wxString) wxTextValidator_GetCharIncludes(TSelf(wxTextValidator) pObject);
void wxTextValidator_SetCharExcludes(TSelf(wxTextValidator) pObject, TClass(wxString) chars);
void wxTextValidator_SetCharIncludes(TSelf(wxTextValidator) pObject, TClass(wxString) chars);
// Returns a newly allocated array of strings; the caller owns it and must free each
// entry and the array itself.  count receives the number of entries.
void* wxTextValidator_GetExcludes(TSelf(wxTextValidator) pObject, TIntOut count);
void* wxTextValidator_GetIncludes(TSelf(wxTextValidator) pObject, TIntOut count);
void wxTextValidator_SetExcludes(TSelf(wxTextValidator) pObject, TStringVoid list, int count);
void wxTextValidator_SetIncludes(TSelf(wxTextValidator) pObject, TStringVoid list, int count);
TClass(wxValidator) wxTextValidator_Clone(TSelf(wxTextValidator) pObject);
TBool wxTextValidator_TransferToWindow(TSelf(wxTextValidator) pObject);
TBool wxTextValidator_TransferFromWindow(TSelf(wxTextValidator) pObject);
int wxTextValidator_GetStyle(TSelf(wxTextValidator) pObject);
void wxTextValidator_OnChar(TSelf(wxTextValidator) pObject, TClass(wxEvent) event);
void wxTextValidator_SetStyle(TSelf(wxTextValidator) pObject, int style);

TClassDef(wxThread)

    TClassDef(wxTimeSpan)

        TClassDefExtend(wxTimer, wxEvtHandler) TClass(wxTimer)
            wxTimer_Create(TClass(wxWindow) parent, int id);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTimer_SetOwner(TSelf(wxTimer) pObject, void* owner, int timerid);
TBool wxTimer_StartOnce(TSelf(wxTimer) pObject, int milliseconds);
void wxTimer_Delete(TSelf(wxTimer) pObject);
int wxTimer_GetInterval(TSelf(wxTimer) pObject);
TBool wxTimer_IsOneShot(TSelf(wxTimer) pObject);
TBool wxTimer_IsRunning(TSelf(wxTimer) pObject);
TBool wxTimer_Start(TSelf(wxTimer) pObject, int interval, TBool oneShot);
void wxTimer_Stop(TSelf(wxTimer) pObject);
// Phase 5: the <Base>_SetOn spelling the portability matrix resolves an ovh row
// to.  The kwxTimer_* helper function is declared in the kwxTimer block in
// include/kwx_helper_hooks.h; this takes the same kwxTimer object.
EXPORT void wxTimer_SetOnNotify(TSelf(wxTimer) pObject, void* pFunction);

TClassDefExtend(wxTimerBase, wxObject)

    TClassDefExtend(wxTimerEvent,
                    wxEvent) int wxTimerEvent_GetInterval(TSelf(wxTimerEvent) pObject);

TClassDefExtend(wxTimerEx, wxTimer)

    TClassDef(wxTimerRunner)

        TClassDefExtend(wxTipWindow,
                        wxPopupTransientWindow) void wxTipWindow_Close(TSelf(wxTipWindow) pObject);
TClass(wxTipWindow)
    wxTipWindow_Create(TClass(wxWindow) parent, TClass(wxString) text, int maxLength);
void wxTipWindow_SetBoundingRect(TSelf(wxTipWindow) pObject, TRect(x, y, width, height));
void wxTipWindow_SetTipWindowPtr(TSelf(wxTipWindow) pObject, void* windowPtr);

// wxToggleButton : wxToggleButtonBase : wxAnyButton (wx/msw/tglbtn.h:17, wx/tglbtn.h:29), so the
// modelled parent is wxAnyButton.
TClassDefExtend(wxToggleButton, wxAnyButton) TClass(wxToggleButton)
    wxToggleButton_Create(TClass(wxWindow) parent, int id, TClass(wxString) label,
                          TRect(x, y, width, height), int style);
TBool wxToggleButton_Enable(TSelf(wxToggleButton) pObject, TBool enable);
TBool wxToggleButton_GetValue(TSelf(wxToggleButton) pObject);
void wxToggleButton_SetLabel(TSelf(wxToggleButton) pObject, TClass(wxString) label);
void wxToggleButton_SetValue(TSelf(wxToggleButton) pObject, TBool state);

// Signature change: wxToolBar_AddControl now returns the created tool and takes the control's
// toolbar label, so both reach the binding. Pass an empty label for none.
TClassDefExtend(wxToolBar, wxToolBarBase) TClass(wxToolBarToolBase)
    wxToolBar_AddControl(TSelf(wxToolBar) pObject, TClass(wxControl) ctrl, TClass(wxString) label);
TClass(wxToolBarToolBase) wxToolBar_AddSeparator(TSelf(wxToolBar) pObject);
// wxToolBar::AddTool(const wxBitmap&). `kind` is forwarded unchanged, so a dropdown, check or
// radio tool keeps the kind it was given instead of becoming a normal tool.
TClass(wxToolBarToolBase)
    wxToolBar_AddTool(TSelf(wxToolBar) pObject, int toolid, TClass(wxString) label,
                      TClass(wxBitmap) bitmap, TClass(wxBitmap) bmpDisabled, int kind,
                      TClass(wxString) shortHelp, TClass(wxString) longHelp, TClass(wxObject) data);
// wxToolBar::AddTool(const wxBitmapBundle&): the bundle picks the 1x/2x variant for the current
// bitmap size and DPI. `kind` is forwarded unchanged.
TClass(wxToolBarToolBase)
    wxToolBar_AddToolBundle(TSelf(wxToolBar) pObject, int toolid, TClass(wxString) label,
                            TClass(wxBitmapBundle) bitmap, TClass(wxBitmapBundle) bmpDisabled,
                            int kind, TClass(wxString) shortHelp, TClass(wxString) longHelp,
                            TClass(wxObject) data);
TClass(wxToolBar)
    wxToolBar_Create(TClass(wxWindow) parent, int id, TRect(left, top, width, height), int style);
void wxToolBar_Delete(TSelf(wxToolBar) pObject);
TBool wxToolBar_DeleteTool(TSelf(wxToolBar) pObject, int id);
// Frees a tool detached by wxToolBar_RemoveTool. A tool still attached to a toolbar is owned by
// that toolbar, so this is a no-op for it.
void wxToolBar_DeleteDetachedTool(TSelf(wxToolBar) pObject, TClass(wxToolBarToolBase) tool);
TBool wxToolBar_DeleteToolByPos(TSelf(wxToolBar) pObject, int pos);
void wxToolBar_EnableTool(TSelf(wxToolBar) pObject, int id, TBool enable);
TClassOwned(wxSize) wxToolBar_GetMargins(TSelf(wxToolBar) pObject);
TClassOwned(wxSize) wxToolBar_GetToolBitmapSize(TSelf(wxToolBar) pObject);
TClass(wxObject) wxToolBar_GetToolClientData(TSelf(wxToolBar) pObject, int id);
TBool wxToolBar_GetToolEnabled(TSelf(wxToolBar) pObject, int id);
TClass(wxString) wxToolBar_GetToolLongHelp(TSelf(wxToolBar) pObject, int id);
int wxToolBar_GetToolPacking(TSelf(wxToolBar) pObject);
TClass(wxString) wxToolBar_GetToolShortHelp(TSelf(wxToolBar) pObject, int id);
TClassOwned(wxSize) wxToolBar_GetToolSize(TSelf(wxToolBar) pObject);
TBool wxToolBar_GetToolState(TSelf(wxToolBar) pObject, int id);
void wxToolBar_InsertControl(TSelf(wxToolBar) pObject, int pos, TClass(wxControl) ctrl);
void wxToolBar_InsertSeparator(TSelf(wxToolBar) pObject, int pos);
TBool wxToolBar_Realize(TSelf(wxToolBar) pObject);
TClass(wxToolBarToolBase) wxToolBar_RemoveTool(TSelf(wxToolBar) pObject, int id);
// Re-attaches a tool detached by wxToolBar_RemoveTool.
TClass(wxToolBarToolBase)
    wxToolBar_AddDetachedTool(TSelf(wxToolBar) pObject, TClass(wxToolBarToolBase) tool);
void wxToolBar_SetMargins(TSelf(wxToolBar) pObject, TPoint(x, y));
void wxToolBar_SetToolBitmapSize(TSelf(wxToolBar) pObject, TSize(x, y));
void wxToolBar_SetToolClientData(TSelf(wxToolBar) pObject, int id, TClass(wxObject) data);
void wxToolBar_SetToolLongHelp(TSelf(wxToolBar) pObject, int id, TClass(wxString) str);
void wxToolBar_SetToolPacking(TSelf(wxToolBar) pObject, int packing);
void wxToolBar_SetToolSeparation(TSelf(wxToolBar) pObject, int separation);
void wxToolBar_SetToolShortHelp(TSelf(wxToolBar) pObject, int id, TClass(wxString) str);
void wxToolBar_ToggleTool(TSelf(wxToolBar) pObject, int id, TBool toggle);
void wxToolBar_AddCheckTool(TSelf(wxToolBar) pObject, int toolid, TClass(wxString) label,
                            TClass(wxBitmap) bitmap, TClass(wxBitmap) bmpDisabled,
                            TClass(wxString) shortHelp, TClass(wxString) longHelp);
void wxToolBar_AddRadioTool(TSelf(wxToolBar) pObject, int toolid, TClass(wxString) label,
                            TClass(wxBitmap) bitmap, TClass(wxBitmap) bmpDisabled,
                            TClass(wxString) shortHelp, TClass(wxString) longHelp);
TClass(wxToolBarToolBase) wxToolBar_AddStretchableSpace(TSelf(wxToolBar) pObject);
TClass(wxToolBarToolBase) wxToolBar_InsertStretchableSpace(TSelf(wxToolBar) pObject, size_t pos);
void wxToolBar_InsertTool(TSelf(wxToolBar) pObject, size_t pos, int toolid, TClass(wxString) label,
                          TClass(wxBitmap) bitmap, TClass(wxBitmap) bmpDisabled, int kind,
                          TClass(wxString) shortHelp, TClass(wxString) longHelp);
void wxToolBar_ClearTools(TSelf(wxToolBar) pObject);
TClass(wxControl) wxToolBar_FindControl(TSelf(wxToolBar) pObject, int id);
void* wxToolBar_FindToolForPosition(TSelf(wxToolBar) pObject, int x, int y);
TClass(wxToolBarToolBase) wxToolBar_FindById(TSelf(wxToolBar) pObject, int id);
int wxToolBar_GetToolPos(TSelf(wxToolBar) pObject, int id);
int wxToolBar_GetToolSeparation(TSelf(wxToolBar) pObject);
size_t wxToolBar_GetToolsCount(TSelf(wxToolBar) pObject);
TBool wxToolBar_IsVertical(TSelf(wxToolBar) pObject);
void wxToolBar_SetToolNormalBitmap(TSelf(wxToolBar) pObject, int id, TClass(wxBitmap) bitmap);
void wxToolBar_SetToolDisabledBitmap(TSelf(wxToolBar) pObject, int id, TClass(wxBitmap) bitmap);
TBool wxToolBar_SetDropdownMenu(TSelf(wxToolBar) pObject, int id, TClass(wxMenu) menu);
void wxToolBar_SetToggle(TSelf(wxToolBar) pObject, int id, TBool toggle);

TClassDefExtend(wxToolBarBase, wxControl)

    TClassDefExtend(wxToolTip, wxObject)

    // wxTopLevelWindowBase : public wxNonOwnedWindow : public wxNonOwnedWindowBase : public
    // wxWindow (wx/toplevel.h:139, wx/msw/nonownedwnd.h:19, wx/nonownedwnd.h:24).  SetShape and
    // SetPathShape are members of wxNonOwnedWindow, so every top-level class (wxFrame, wxDialog,
    // wxMiniFrame, wxSplashScreen, wxPopupWindow) reaches them through this chain; never re-declare
    // them per class.
    TClassDefExtend(wxTopLevelWindow, wxNonOwnedWindow) TBool
    wxTopLevelWindow_EnableCloseButton(TSelf(wxTopLevelWindow) pObject, TBool enable);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTopLevelWindow_CentreOnScreen(TSelf(wxTopLevelWindow) pObject, int dir);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxToolBarToolBase)
    wxToolBarBase_AddCheckTool(TSelf(wxToolBarBase) pObject, int toolid, TClass(wxString) label,
                               TClass(wxBitmapBundle) bitmap, TClass(wxBitmapBundle) bmpDisabled,
                               TClass(wxString) shortHelp, TClass(wxString) longHelp,
                               void* clientData);
// Matches wx/tbarbase.h:370 and the derived wxToolBar_AddControl: returns the created tool and
// takes the control's toolbar label, so the base and the override share one signature.
TClass(wxToolBarToolBase)
    wxToolBarBase_AddControl(TSelf(wxToolBarBase) pObject, TClass(wxControl) control,
                             TClass(wxString) label);
TClass(wxToolBarToolBase)
    wxToolBarBase_AddRadioTool(TSelf(wxToolBarBase) pObject, int toolid, TClass(wxString) label,
                               TClass(wxBitmapBundle) bitmap, TClass(wxBitmapBundle) bmpDisabled,
                               TClass(wxString) shortHelp, TClass(wxString) longHelp,
                               void* clientData);
TClass(wxToolBarToolBase) wxToolBarBase_AddSeparator(TSelf(wxToolBarBase) pObject);
TClass(wxToolBarToolBase) wxToolBarBase_AddStretchableSpace(TSelf(wxToolBarBase) pObject);
TClass(wxToolBarToolBase)
    wxToolBarBase_AddTool(TSelf(wxToolBarBase) pObject, int toolid, TClass(wxString) label,
                          TClass(wxBitmapBundle) bitmap, TClass(wxBitmapBundle) bmpDisabled,
                          int kind, TClass(wxString) shortHelp, TClass(wxString) longHelp,
                          void* clientData);
TBool wxToolBarBase_DeleteTool(TSelf(wxToolBarBase) pObject, int toolid);
void wxToolBarBase_EnableTool(TSelf(wxToolBarBase) pObject, int toolid, TBool enable);
TBool wxToolBarBase_GetToolEnabled(TSelf(wxToolBarBase) pObject, int toolid);
int wxToolBarBase_GetToolPacking(TSelf(wxToolBarBase) pObject);
TBool wxToolBarBase_GetToolState(TSelf(wxToolBarBase) pObject, int toolid);
size_t wxToolBarBase_GetToolsCount(TSelf(wxToolBarBase) pObject);
TClass(wxToolBarToolBase)
    wxToolBarBase_InsertTool(TSelf(wxToolBarBase) pObject, size_t pos, int toolid,
                             TClass(wxString) label, TClass(wxBitmapBundle) bitmap,
                             TClass(wxBitmapBundle) bmpDisabled, int kind,
                             TClass(wxString) shortHelp, TClass(wxString) longHelp,
                             void* clientData);
TBool wxToolBarBase_IsVertical(TSelf(wxToolBarBase) pObject);
TBool wxToolBarBase_Realize(TSelf(wxToolBarBase) pObject);
TClass(wxToolBarToolBase) wxToolBarBase_RemoveTool(TSelf(wxToolBarBase) pObject, int toolid);
TBool wxToolBarBase_SetDropdownMenu(TSelf(wxToolBarBase) pObject, int toolid, void* menu);
void wxToolBarBase_SetMargins(TSelf(wxToolBarBase) pObject, int x, int y);
void wxToolBarBase_SetRows(TSelf(wxToolBarBase) pObject, int nRows);
void wxToolBarBase_SetToolBitmapSize(TSelf(wxToolBarBase) pObject, TClass(wxSize) size);
void wxToolBarBase_SetToolSeparation(TSelf(wxToolBarBase) pObject, int separation);
void wxToolBarBase_SetToolShortHelp(TSelf(wxToolBarBase) pObject, int toolid,
                                    TClass(wxString) helpString);
void wxToolBarBase_ToggleTool(TSelf(wxToolBarBase) pObject, int toolid, TBool toggle);
TClass(wxButton) wxTopLevelWindow_GetDefaultButton(TSelf(wxTopLevelWindow) pObject);
TClass(wxWindow) wxTopLevelWindow_GetDefaultItem(TSelf(wxTopLevelWindow) pObject);
TClass(wxIcon) wxTopLevelWindow_GetIcon(TSelf(wxTopLevelWindow) pObject);
TClass(wxString) wxTopLevelWindow_GetTitle(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_Iconize(TSelf(wxTopLevelWindow) pObject, TBool iconize);
TBool wxTopLevelWindow_IsActive(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_IsIconized(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_IsMaximized(TSelf(wxTopLevelWindow) pObject);
void wxTopLevelWindow_Maximize(TSelf(wxTopLevelWindow) pObject, TBool maximize);
void wxTopLevelWindow_RequestUserAttention(TSelf(wxTopLevelWindow) pObject, int flags);
void wxTopLevelWindow_SetDefaultButton(TSelf(wxTopLevelWindow) pObject, TClass(wxButton) pBut);
void wxTopLevelWindow_SetDefaultItem(TSelf(wxTopLevelWindow) pObject, TClass(wxWindow) pBut);
void wxTopLevelWindow_SetIcon(TSelf(wxTopLevelWindow) pObject, TClass(wxIcon) pIcon);
void wxTopLevelWindow_SetIcons(TSelf(wxTopLevelWindow) pObject, TClass(wxIconBundle) icons);
void wxTopLevelWindow_SetMaxSize(TSelf(wxTopLevelWindow) pObject, TSize(width, height));
void wxTopLevelWindow_SetMinSize(TSelf(wxTopLevelWindow) pObject, TSize(width, height));
void wxTopLevelWindow_CenterOnScreen(TSelf(wxTopLevelWindow) pObject, int direction);
void wxTopLevelWindow_SetTitle(TSelf(wxTopLevelWindow) pObject, TClass(wxString) pString);
void wxTopLevelWindow_Restore(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_ShowFullScreen(TSelf(wxTopLevelWindow) pObject, TBool show, long style);
TBool wxTopLevelWindow_IsFullScreen(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_EnableMaximizeButton(TSelf(wxTopLevelWindow) pObject, TBool enable);
TBool wxTopLevelWindow_EnableMinimizeButton(TSelf(wxTopLevelWindow) pObject, TBool enable);
void wxTopLevelWindow_ShowWithoutActivating(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_ShouldPreventAppExit(TSelf(wxTopLevelWindow) pObject);
TBool wxTopLevelWindow_SetContentProtection(TSelf(wxTopLevelWindow) pObject, int contentProtection);
void wxTopLevelWindow_OSXSetModified(TSelf(wxTopLevelWindow) pObject, TBool modified);
TBool wxTopLevelWindow_OSXIsModified(TSelf(wxTopLevelWindow) pObject);
void wxTopLevelWindow_SetRepresentedFilename(TSelf(wxTopLevelWindow) pObject,
                                             TClass(wxString) filename);

TClassDefExtend(wxTreeCtrl, wxControl) void wxTreeCtrl_AddRoot(TSelf(wxTreeCtrl) pObject,
                                                               TClass(wxString) text, int image,
                                                               int selectedImage,
                                                               TClass(wxTreeItemData) data,
                                                               TClassRef(wxTreeItemId) item);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTreeCtrl_AssignButtonsImageList(TSelf(wxTreeCtrl) pObject, void* imageList);
void wxTreeCtrl_SetButtonsImageList(TSelf(wxTreeCtrl) pObject, void* imageList);
void wxTreeCtrl_AppendItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent,
                           TClass(wxString) text, int image, int selectedImage,
                           TClass(wxTreeItemData) data, TClassRef(wxTreeItemId) item);
void wxTreeCtrl_Collapse(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_CollapseAndReset(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TClass(wxTreeCtrl) wxTreeCtrl_Create(void* pObject, void* compareFunc, TClass(wxWindow) parent,
                                     int id, TRect(left, top, width, height), int style);
void wxTreeCtrl_Delete(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_DeleteAllItems(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_DeleteChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_EditLabel(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_EndEditLabel(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                             TBool discardChanges);
void wxTreeCtrl_EnsureVisible(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_Expand(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TClassOwned(wxRect) wxTreeCtrl_GetBoundingRect(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                               TBool textOnly);
int wxTreeCtrl_GetChildrenCount(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                TBool recursively);
int wxTreeCtrl_GetCount(TSelf(wxTreeCtrl) pObject);
TClass(wxTextCtrl) wxTreeCtrl_GetEditControl(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_GetFirstChild(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                              TCookie cookie, TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetFirstVisibleItem(TSelf(wxTreeCtrl) pObject, TClassRef(wxTreeItemId) result);
TClass(wxImageList) wxTreeCtrl_GetImageList(TSelf(wxTreeCtrl) pObject);
int wxTreeCtrl_GetIndent(TSelf(wxTreeCtrl) pObject);
void* wxTreeCtrl_GetItemData(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
int wxTreeCtrl_GetItemImage(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, int which);
TClass(wxString) wxTreeCtrl_GetItemText(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_GetLastChild(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                             TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetNextChild(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                             TCookie cookie, TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetNextSibling(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                               TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetNextVisible(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                               TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetParent(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                          TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetPrevSibling(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                               TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetPrevVisible(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) inputItem,
                               TClassRef(wxTreeItemId) result);
void wxTreeCtrl_GetRootItem(TSelf(wxTreeCtrl) pObject, TClassRef(wxTreeItemId) item);
void wxTreeCtrl_GetSelection(TSelf(wxTreeCtrl) pObject, TClassRef(wxTreeItemId) item);
TArrayLen wxTreeCtrl_GetSelections(TSelf(wxTreeCtrl) pObject, TArrayIntPtrOutVoid selections);
int wxTreeCtrl_GetSpacing(TSelf(wxTreeCtrl) pObject);
TClass(wxImageList) wxTreeCtrl_GetStateImageList(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_HitTest(TSelf(wxTreeCtrl) pObject, TPoint(x, y), TIntOut flags,
                        TClassRef(wxTreeItemId) item);
void wxTreeCtrl_InsertItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent,
                           TClass(wxTreeItemId) idPrevious, TClass(wxString) text, int image,
                           int selectedImage, void* data, TClassRef(wxTreeItemId) item);
void wxTreeCtrl_InsertItemByIndex(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent, int index,
                                  TClass(wxString) text, int image, int selectedImage, void* data,
                                  TClassRef(wxTreeItemId) item);
TBool wxTreeCtrl_IsBold(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TBool wxTreeCtrl_IsExpanded(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TBool wxTreeCtrl_IsSelected(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TBool wxTreeCtrl_IsVisible(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
int wxTreeCtrl_ItemHasChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
int wxTreeCtrl_OnCompareItems(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item1,
                              TClass(wxTreeItemId) item2);
void wxTreeCtrl_PrependItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent,
                            TClass(wxString) text, int image, int selectedImage, void* data,
                            TClassRef(wxTreeItemId) item);
void wxTreeCtrl_ScrollTo(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_SelectItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_SelectItem2(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, TBool select);
void wxTreeCtrl_SetImageList(TSelf(wxTreeCtrl) pObject, TClass(wxImageList) imageList);
void wxTreeCtrl_SetImages(TSelf(wxTreeCtrl) pObject, TClass(wxBitmapBundleArray) images);
void wxTreeCtrl_SetStateImages(TSelf(wxTreeCtrl) pObject, TClass(wxBitmapBundleArray) images);
void wxTreeCtrl_SetIndent(TSelf(wxTreeCtrl) pObject, int indent);
void wxTreeCtrl_SetItemBackgroundColour(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                        TClass(wxColour) col);
void wxTreeCtrl_SetItemBold(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, TBool bold);
void wxTreeCtrl_SetItemData(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, void* data);
void wxTreeCtrl_SetItemDropHighlight(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                     TBool highlight);
void wxTreeCtrl_SetItemFont(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                            TClass(wxFont) font);
void wxTreeCtrl_SetItemHasChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                   TBool hasChildren);
void wxTreeCtrl_SetItemImage(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, int image,
                             int which);
void wxTreeCtrl_SetItemText(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                            TClass(wxString) text);
void wxTreeCtrl_SetItemTextColour(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item,
                                  TClass(wxColour) col);
void wxTreeCtrl_SetSpacing(TSelf(wxTreeCtrl) pObject, int spacing);
void wxTreeCtrl_SetStateImageList(TSelf(wxTreeCtrl) pObject, TClass(wxImageList) imageList);
void wxTreeCtrl_SortChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_Toggle(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_Unselect(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_UnselectAll(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_GetFocusedItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_ClearFocusedItem(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_SetFocusedItem(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_SelectChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) parent);
void wxTreeCtrl_ExpandAllChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_ExpandAll(TSelf(wxTreeCtrl) pObject);
void wxTreeCtrl_CollapseAllChildren(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_CollapseAll(TSelf(wxTreeCtrl) pObject);
int wxTreeCtrl_GetItemState(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
void wxTreeCtrl_SetItemState(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item, int state);
TClassOwned(wxColour)
    wxTreeCtrl_GetItemTextColour(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TClassOwned(wxColour)
    wxTreeCtrl_GetItemBackgroundColour(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);
TClassOwned(wxFont) wxTreeCtrl_GetItemFont(TSelf(wxTreeCtrl) pObject, TClass(wxTreeItemId) item);

TClassDefExtend(wxTreeEvent, wxNotifyEvent) int wxTreeEvent_GetCode(TSelf(wxTreeEvent) pObject);
void wxTreeEvent_GetItem(TSelf(wxTreeEvent) pObject, TClassRef(wxTreeItemId) ref);
TClass(wxString) wxTreeEvent_GetLabel(TSelf(wxTreeEvent) pObject);
void wxTreeEvent_GetOldItem(TSelf(wxTreeEvent) pObject, TClassRef(wxTreeItemId) ref);
TClassOwned(wxPoint) wxTreeEvent_GetPoint(TSelf(wxTreeEvent) pObject);

TClassDefExtend(wxTreeItemData, wxClientData) TClass(wxTreeItemData) wxTreeItemData_Create();
void wxTreeItemData_Delete(TSelf(wxTreeItemData) pObject);
TClassOwned(wxTreeItemId) wxTreeItemData_GetId(TSelf(wxTreeItemData) pObject);
void wxTreeItemData_SetId(TSelf(wxTreeItemData) pObject, TClass(wxTreeItemId) id);

TClassDef(wxTreeItemId) TClass(wxTreeItemId) wxTreeItemId_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxTreeItemId_Unset(TSelf(wxTreeItemId) pObject);
void wxTreeItemId_Delete(TSelf(wxTreeItemId) pObject);
TBool wxTreeItemId_IsOk(TSelf(wxTreeItemId) pObject);

TClassDef(wxTreeListItem) TClass(wxTreeListItem) wxTreeListItem_Create();
void wxTreeListItem_Delete(TSelf(wxTreeListItem) pObject);
TBool wxTreeListItem_IsOk(TSelf(wxTreeListItem) pObject);
TClass(wxTreeListItem) wxTreeListItem_Clone(TSelf(wxTreeListItem) pObject);

// wxTreeListItems is `wxVector<wxTreeListItem>` (wx/treelist.h:75).  It crosses as an
// opaque handle the caller creates, fills and deletes, the same shape as
// wxDataViewItemArray.  Item() copies into a caller-allocated wxTreeListItem handle; the
// vector never owns the node the item names.
TClassDef(wxTreeListItems) TClass(wxTreeListItems) wxTreeListItems_Create();
void wxTreeListItems_Delete(TSelf(wxTreeListItems) pObject);
int wxTreeListItems_GetCount(TSelf(wxTreeListItems) pObject);
void wxTreeListItems_Item(TSelf(wxTreeListItems) pObject, int index,
                          TClassRef(wxTreeListItem) item);

TClassDefExtend(wxTreeListCtrl, wxWindow) TClass(wxTreeListCtrl)
    wxTreeListCtrl_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);

// Column methods
int wxTreeListCtrl_AppendColumn(TSelf(wxTreeListCtrl) pObject, TClass(wxString) title, int width,
                                int align, int flags);
unsigned wxTreeListCtrl_GetColumnCount(TSelf(wxTreeListCtrl) pObject);
TBool wxTreeListCtrl_DeleteColumn(TSelf(wxTreeListCtrl) pObject, unsigned col);
void wxTreeListCtrl_ClearColumns(TSelf(wxTreeListCtrl) pObject);
void wxTreeListCtrl_SetColumnWidth(TSelf(wxTreeListCtrl) pObject, unsigned col, int width);
int wxTreeListCtrl_GetColumnWidth(TSelf(wxTreeListCtrl) pObject, unsigned col);
int wxTreeListCtrl_WidthFor(TSelf(wxTreeListCtrl) pObject, TClass(wxString) text);

// Item methods
void wxTreeListCtrl_AppendItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) parent,
                               TClass(wxString) text, int imageClosed, int imageOpened,
                               TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_InsertItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) parent,
                               TClass(wxTreeListItem) previous, TClass(wxString) text,
                               int imageClosed, int imageOpened, TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_PrependItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) parent,
                                TClass(wxString) text, int imageClosed, int imageOpened,
                                TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_DeleteItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
void wxTreeListCtrl_DeleteAllItems(TSelf(wxTreeListCtrl) pObject);

// Tree navigation
void wxTreeListCtrl_GetRootItem(TSelf(wxTreeListCtrl) pObject, TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_GetItemParent(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                  TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_GetFirstChild(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                  TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_GetNextSibling(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                   TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_GetFirstItem(TSelf(wxTreeListCtrl) pObject, TClassRef(wxTreeListItem) result);
void wxTreeListCtrl_GetNextItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                TClassRef(wxTreeListItem) result);

// Item attributes
TClass(wxString) wxTreeListCtrl_GetItemText(TSelf(wxTreeListCtrl) pObject,
                                            TClass(wxTreeListItem) item, unsigned col);
void wxTreeListCtrl_SetItemText(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                unsigned col, TClass(wxString) text);
void wxTreeListCtrl_SetItemImage(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                 int closed, int opened);
// Image list: wxTreeListCtrl inherits wxWithImages, so item image indices refer to a
// wxImageList attached here.  SetImageList keeps ownership with the caller (delete the
// list yourself); AssignImageList hands ownership to the control, which deletes it with
// the control.  A null list clears the images.  Both are the wxWithImages members the
// control re-exports.
void wxTreeListCtrl_SetImageList(TSelf(wxTreeListCtrl) pObject, TClass(wxImageList) imageList);
void wxTreeListCtrl_AssignImageList(TSelf(wxTreeListCtrl) pObject, TClass(wxImageList) imageList);

// Expanding and collapsing
void wxTreeListCtrl_Expand(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
void wxTreeListCtrl_Collapse(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
TBool wxTreeListCtrl_IsExpanded(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);

// Selection handling
void wxTreeListCtrl_GetSelection(TSelf(wxTreeListCtrl) pObject, TClassRef(wxTreeListItem) result);
// Fills `selections` (its previous contents are destroyed) and returns the count.  Valid in
// both single- and multi-selection modes.
unsigned wxTreeListCtrl_GetSelections(TSelf(wxTreeListCtrl) pObject,
                                      TClass(wxTreeListItems) selections);
void wxTreeListCtrl_Select(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
void wxTreeListCtrl_Unselect(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
TBool wxTreeListCtrl_IsSelected(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
void wxTreeListCtrl_SelectAll(TSelf(wxTreeListCtrl) pObject);
void wxTreeListCtrl_UnselectAll(TSelf(wxTreeListCtrl) pObject);
void wxTreeListCtrl_EnsureVisible(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);

// Checkbox handling
void wxTreeListCtrl_CheckItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                              int state);
void wxTreeListCtrl_UncheckItem(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
void wxTreeListCtrl_CheckItemRecursively(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item,
                                         int state);
void wxTreeListCtrl_UpdateItemParentStateRecursively(TSelf(wxTreeListCtrl) pObject,
                                                     TClass(wxTreeListItem) item);
int wxTreeListCtrl_GetCheckedState(TSelf(wxTreeListCtrl) pObject, TClass(wxTreeListItem) item);
TBool wxTreeListCtrl_AreAllChildrenInState(TSelf(wxTreeListCtrl) pObject,
                                           TClass(wxTreeListItem) item, int state);

// Sorting
void wxTreeListCtrl_SetSortColumn(TSelf(wxTreeListCtrl) pObject, unsigned col,
                                  TBool ascendingOrder);
TBool wxTreeListCtrl_GetSortColumn(TSelf(wxTreeListCtrl) pObject, TUIntOut col,
                                   TBoolOut ascendingOrder);

// View window
TClass(wxWindow) wxTreeListCtrl_GetView(TSelf(wxTreeListCtrl) pObject);
TClass(wxDataViewCtrl) wxTreeListCtrl_GetDataView(TSelf(wxTreeListCtrl) pObject);

TClassDefExtend(wxTreeListEvent,
                wxNotifyEvent) void wxTreeListEvent_GetItem(TSelf(wxTreeListEvent) pObject,
                                                            TClassRef(wxTreeListItem) result);
int wxTreeListEvent_GetOldCheckedState(TSelf(wxTreeListEvent) pObject);
unsigned wxTreeListEvent_GetColumn(TSelf(wxTreeListEvent) pObject);
void wxTreeListEvent_Veto(TSelf(wxTreeListEvent) pObject);
void wxTreeListEvent_Allow(TSelf(wxTreeListEvent) pObject);
TBool wxTreeListEvent_IsAllowed(TSelf(wxTreeListEvent) pObject);

// Style constants
int expTL_MULTIPLE();
int expTL_CHECKBOX();
int expTL_3STATE();
int expTL_USER_3STATE();
int expTL_DEFAULT_STYLE();

TClassDefExtend(wxTreeLayout, wxObject)

    TClassDefExtend(wxTreeLayoutStored, wxTreeLayout)

        TClassDefExtend(wxURL, wxURI)

            TClassDefExtend(wxUpdateUIEvent,
                            wxCommandEvent) void wxUpdateUIEvent_Check(TSelf(wxUpdateUIEvent)
                                                                           pObject,
                                                                       TBool check);
void wxUpdateUIEvent_Enable(TSelf(wxUpdateUIEvent) pObject, TBool enable);
TBool wxUpdateUIEvent_GetChecked(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetEnabled(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetSetChecked(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetSetEnabled(TSelf(wxUpdateUIEvent) pObject);
TBool wxUpdateUIEvent_GetSetText(TSelf(wxUpdateUIEvent) pObject);
TClass(wxString) wxUpdateUIEvent_GetText(TSelf(wxUpdateUIEvent) pObject);
void wxUpdateUIEvent_SetText(TSelf(wxUpdateUIEvent) pObject, TClass(wxString) text);

TClassDefExtend(wxValidator, wxEvtHandler) TClass(wxValidator) wxValidator_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxValidator_IsSilent();
void wxValidator_Delete(TSelf(wxValidator) pObject);
TClass(wxWindow) wxValidator_GetWindow(TSelf(wxValidator) pObject);
void wxValidator_SuppressBellOnError(TBool doIt);
void wxValidator_SetWindow(TSelf(wxValidator) pObject, TClass(wxWindow) win);
TBool wxValidator_TransferFromWindow(TSelf(wxValidator) pObject);
TBool wxValidator_TransferToWindow(TSelf(wxValidator) pObject);
TBool wxValidator_Validate(TSelf(wxValidator) pObject, TClass(wxWindow) parent);
// Phase 5: the <Base>_SetOn spellings the portability matrix resolves an ovh
// row to.  The kwxValidator_* helper functions are declared in the kwxValidator
// block in include/kwx_helper_hooks.h; these take the same helper object.
EXPORT void wxValidator_SetOnClone(TSelf(wxValidator) pObject, void* pFunction);
EXPORT void wxValidator_SetOnValidate(TSelf(wxValidator) pObject, void* pFunction);
EXPORT void wxValidator_SetOnTransferFromWindow(TSelf(wxValidator) pObject, void* pFunction);
EXPORT void wxValidator_SetOnTransferToWindow(TSelf(wxValidator) pObject, void* pFunction);

TClassDefExtend(wxVariant, wxObject)

    TClassDefExtend(wxVariantData, wxObject)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxVariantData helper object (include/kwx_helper_hooks.h).
    EXPORT void wxVariantData_SetOnEq(TSelf(wxVariantData) pObject, void* pFunction);
EXPORT void wxVariantData_SetOnGetType(TSelf(wxVariantData) pObject, void* pFunction);

TClassDefExtend(wxView, wxEvtHandler)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxView helper object (include/kwx_helper_hooks.h).
    EXPORT void wxView_SetOnOnDraw(TSelf(wxView) pObject, void* pFunction);
EXPORT void wxView_SetOnOnClose(TSelf(wxView) pObject, void* pFunction);
EXPORT void wxView_SetOnOnCreate(TSelf(wxView) pObject, void* pFunction);
EXPORT void wxView_SetOnOnUpdate(TSelf(wxView) pObject, void* pFunction);
// OnDraw and OnUpdate are already void-shaped with <= 3 arguments, so only the two
// bool-returning hooks need the uniform WithData form.
EXPORT void wxView_SetOnOnCreateWithData(TSelf(wxView) pObject, void* pFunction, void* data);
EXPORT void wxView_SetOnCreateResult(TSelf(wxView) pObject, TBool result);
EXPORT void wxView_SetOnOnCloseWithData(TSelf(wxView) pObject, void* pFunction, void* data);
EXPORT void wxView_SetOnCloseResult(TSelf(wxView) pObject, TBool result);
// ---- Phase 6 R5b: callable base implementations (plan section 6.2) ----
// The sample overrides OnClose/OnUpdate and calls the wxView implementation.  Both
// are qualified, so a kwxView override (and its hook) is bypassed.
EXPORT TBool wxView_OnClose(TSelf(wxView) pObject, TBool deleteWindow);
EXPORT TBool wxView_OnCreate(TSelf(wxView) pObject, TClass(wxDocument) document, long flags);
EXPORT void wxView_OnUpdate(TSelf(wxView) pObject, TClass(wxView) sender, TClass(wxObject) hint);

TClassDefExtend(wxSound, wxEvtHandler)

    TClassDefExtend(wxWebView, wxControl) TClass(wxWebView)
        wxWebView_New(TClass(wxWindow) parent, int id, TClass(wxString) url,
                      TRect(x, y, width, height), TClass(wxString) backend, int style);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxWebView_AddScriptMessageHandler(TSelf(wxWebView) pObject, TClass(wxString) name);
TBool wxWebView_AddUserScript(TSelf(wxWebView) pObject, TClass(wxString) javascript,
                              int injectionTime);
TBool wxWebView_AreBrowserAcceleratorKeysEnabled(TSelf(wxWebView) pObject);
TBool wxWebView_CanRedo(TSelf(wxWebView) pObject);
TBool wxWebView_CanSetZoomType(TSelf(wxWebView) pObject, int type);
TBool wxWebView_CanUndo(TSelf(wxWebView) pObject);
void wxWebView_ClearBrowsingData(TSelf(wxWebView) pObject);
void wxWebView_ClearHistory(TSelf(wxWebView) pObject);
void wxWebView_DeleteSelection(TSelf(wxWebView) pObject);
void wxWebView_EnableHistory(TSelf(wxWebView) pObject, TBool enable);
TClass(wxString) wxWebView_GetUserAgent(TSelf(wxWebView) pObject);
TClassOwned(wxWebViewConfiguration) wxWebView_NewConfiguration(TClass(wxString) backend);
void wxWebView_Redo(TSelf(wxWebView) pObject);
void wxWebView_SelectAll(TSelf(wxWebView) pObject);
TBool wxWebView_SetProxy(TSelf(wxWebView) pObject, TClass(wxString) proxy);
TBool wxWebView_SetUserAgent(TSelf(wxWebView) pObject, TClass(wxString) userAgent);
TBool wxWebView_ShowDevTools(TSelf(wxWebView) pObject);
void wxWebView_Undo(TSelf(wxWebView) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxView_Activate(TSelf(wxView) pObject, TBool activate);
TClass(wxDocument) wxView_GetDocument(TSelf(wxView) pObject);
TClass(wxWindow) wxView_GetFrame(TSelf(wxView) pObject);
void wxView_SetDocument(TSelf(wxView) pObject, TClass(wxDocument) doc);
void wxView_SetFrame(TSelf(wxView) pObject, void* frame);
// wxView::Close(bool deleteWindow = true) is what the framework calls to tear a view
// down; the well-known C++ default gets its own companion (X_CloseDefault convention).
TBool wxView_Close(TSelf(wxView) pObject, TBool deleteWindow);
TBool wxView_CloseDefault(TSelf(wxView) pObject);
void wxWebView_LoadURL(TSelf(wxWebView) pObject, TClass(wxString) url);
void wxWebView_GoBack(TSelf(wxWebView) pObject);
void wxWebView_GoForward(TSelf(wxWebView) pObject);
void wxWebView_Stop(TSelf(wxWebView) pObject);
void wxWebView_Reload(TSelf(wxWebView) pObject, int flags);
TBool wxWebView_CanGoBack(TSelf(wxWebView) pObject);
TBool wxWebView_CanGoForward(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetCurrentURL(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetCurrentTitle(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetPageSource(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetPageText(TSelf(wxWebView) pObject);
TBool wxWebView_IsBusy(TSelf(wxWebView) pObject);
void wxWebView_SetPage(TSelf(wxWebView) pObject, TClass(wxString) html, TClass(wxString) baseUrl);
TBool wxWebView_RunScript(TSelf(wxWebView) pObject, TClass(wxString) javascript,
                          TClass(wxString) output);
void wxWebView_SetZoom(TSelf(wxWebView) pObject, int zoom);
int wxWebView_GetZoom(TSelf(wxWebView) pObject);
void wxWebView_SetZoomType(TSelf(wxWebView) pObject, int zoomType);
int wxWebView_GetZoomType(TSelf(wxWebView) pObject);
float wxWebView_GetZoomFactor(TSelf(wxWebView) pObject);
void wxWebView_SetZoomFactor(TSelf(wxWebView) pObject, float zoom);
void wxWebView_EnableContextMenu(TSelf(wxWebView) pObject, TBool enable);
TBool wxWebView_IsContextMenuEnabled(TSelf(wxWebView) pObject);
TBool wxWebView_CanCut(TSelf(wxWebView) pObject);
TBool wxWebView_CanCopy(TSelf(wxWebView) pObject);
TBool wxWebView_CanPaste(TSelf(wxWebView) pObject);
void wxWebView_Cut(TSelf(wxWebView) pObject);
void wxWebView_Copy(TSelf(wxWebView) pObject);
void wxWebView_Paste(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetSelectedText(TSelf(wxWebView) pObject);
TClass(wxString) wxWebView_GetSelectedSource(TSelf(wxWebView) pObject);
void wxWebView_ClearSelection(TSelf(wxWebView) pObject);
TBool wxWebView_HasSelection(TSelf(wxWebView) pObject);
long wxWebView_Find(TSelf(wxWebView) pObject, TClass(wxString) text, int flags);
void wxWebView_Print(TSelf(wxWebView) pObject);
TBool wxWebView_IsAccessToDevToolsEnabled(TSelf(wxWebView) pObject);
void wxWebView_EnableAccessToDevTools(TSelf(wxWebView) pObject, TBool enable);
TBool wxWebView_IsBackendAvailable(TClass(wxString) backend);
void wxWebView_SetEditable(TSelf(wxWebView) pObject, TBool enable);
TBool wxWebView_IsEditable(TSelf(wxWebView) pObject);

TClassDefExtend(wxWebViewEvent, wxNotifyEvent) TClass(wxString)
    wxWebViewEvent_GetURL(TSelf(wxWebViewEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxString) wxWebViewEvent_GetMessageHandler(TSelf(wxWebViewEvent) pObject);
void* wxWebViewEvent_GetTargetWindowFeatures(TSelf(wxWebViewEvent) pObject);
TBool wxWebViewEvent_IsError(TSelf(wxWebViewEvent) pObject);
TBool wxWebViewEvent_IsTargetMainFrame(TSelf(wxWebViewEvent) pObject);
TClass(wxString) wxWebViewEvent_GetTarget(TSelf(wxWebViewEvent) pObject);
int wxWebViewEvent_GetNavigationAction(TSelf(wxWebViewEvent) pObject);
int wxWebViewEvent_GetInt(TSelf(wxWebViewEvent) pObject);
TClass(wxString) wxWebViewEvent_GetString(TSelf(wxWebViewEvent) pObject);

// Zoom constants
int expWEBVIEW_ZOOM_TINY();
int expWEBVIEW_ZOOM_SMALL();
int expWEBVIEW_ZOOM_MEDIUM();
int expWEBVIEW_ZOOM_LARGE();
int expWEBVIEW_ZOOM_LARGEST();
int expWEBVIEW_ZOOM_TYPE_LAYOUT();
int expWEBVIEW_ZOOM_TYPE_TEXT();

// Find flags
int expWEBVIEW_FIND_WRAP();
int expWEBVIEW_FIND_ENTIRE_WORD();
int expWEBVIEW_FIND_MATCH_CASE();
int expWEBVIEW_FIND_HIGHLIGHT_RESULT();
int expWEBVIEW_FIND_BACKWARDS();
int expWEBVIEW_FIND_DEFAULT();

// Navigation error constants
int expWEBVIEW_NAV_ERR_CONNECTION();
int expWEBVIEW_NAV_ERR_CERTIFICATE();
int expWEBVIEW_NAV_ERR_AUTH();
int expWEBVIEW_NAV_ERR_SECURITY();
int expWEBVIEW_NAV_ERR_NOT_FOUND();
int expWEBVIEW_NAV_ERR_REQUEST();
int expWEBVIEW_NAV_ERR_USER_CANCELLED();
int expWEBVIEW_NAV_ERR_OTHER();

// Navigation action flags
int expWEBVIEW_NAV_ACTION_USER();

TClassDefExtend(wxWindow, wxEvtHandler) void wxWindow_AddChild(TSelf(wxWindow) pObject,
                                                               TClass(wxWindow) child);
void wxWindow_CaptureMouse(TSelf(wxWindow) pObject);
void wxWindow_Center(TSelf(wxWindow) pObject, int direction);
void wxWindow_CenterOnParent(TSelf(wxWindow) pObject, int dir);
void wxWindow_ClearBackground(TSelf(wxWindow) pObject);
TClassOwned(wxPoint) wxWindow_ClientToScreen(TSelf(wxWindow) pObject, TPoint(x, y));
TBool wxWindow_Close(TSelf(wxWindow) pObject, TBool force);
// wxWindow::ConvertDialogToPixels()/ConvertPixelsToDialog() convert a wxPoint
// (wx/window.h:1101-1102), never nothing; the *Ex spellings in kwx_classes_sync.h are
// the same conversion under their own names.
TClassOwned(wxPoint) wxWindow_ConvertDialogToPixels(TSelf(wxWindow) pObject, int x, int y);
TClassOwned(wxPoint) wxWindow_ConvertPixelsToDialog(TSelf(wxWindow) pObject, int x, int y);
TClass(wxWindow)
    wxWindow_Create(TClass(wxWindow) parent, int id, TRect(x, y, width, height), int style);
// Creates the window with backgroundStyle already in effect. wxWindowBase::SetBackgroundStyle()
// rejects wxBG_STYLE_TRANSPARENT once the native window exists ("wxBG_STYLE_TRANSPARENT style can
// only be set before Create()-ing the window."), and MSW turns the style into WS_EX_TRANSPARENT
// while the window is being created, so wxWindow_Create followed by
// SetBackgroundStyle(wxBG_STYLE_TRANSPARENT) silently keeps the default wxBG_STYLE_ERASE. Use this
// factory for a transparent child window; IsTransparentBackgroundSupported() still has to be
// checked first by the caller.
TClass(wxWindow)
    wxWindow_CreateWithBackgroundStyle(TClass(wxWindow) parent, int id, TRect(x, y, width, height),
                                       int style, int backgroundStyle);
TBool wxWindow_Destroy(TSelf(wxWindow) pObject);
TBool wxWindow_DestroyChildren(TSelf(wxWindow) pObject);
TBool wxWindow_Disable(TSelf(wxWindow) pObject);
TBool wxWindow_Enable(TSelf(wxWindow) pObject, TBool enable);
TClass(wxWindow) wxWindow_FindFocus(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_FindWindow(TSelf(wxWindow) pObject, TClass(wxString) name);
TClass(wxWindow) wxWindow_FindWindowByIdSelf(TSelf(wxWindow) pObject, int id);
void wxWindow_Fit(TSelf(wxWindow) pObject);
void wxWindow_FitInside(TSelf(wxWindow) pObject);
void wxWindow_Freeze(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetEffectiveMinSize(TSelf(wxWindow) pObject);
int wxWindow_GetAutoLayout(TSelf(wxWindow) pObject);
void wxWindow_GetBackgroundColour(TSelf(wxWindow) pObject, TClassRef(wxColour) ref);
TClassOwned(wxSize) wxWindow_GetBestSize(TSelf(wxWindow) pObject);
TClass(wxCaret) wxWindow_GetCaret(TSelf(wxWindow) pObject);
int wxWindow_GetCharHeight(TSelf(wxWindow) pObject);
int wxWindow_GetCharWidth(TSelf(wxWindow) pObject);
int wxWindow_GetChildren(TSelf(wxWindow) pObject, void* result, int count);
TClass(wxClientData) wxWindow_GetClientData(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetClientSize(TSelf(wxWindow) pObject);
TClassOwned(wxCursor) wxWindow_GetCursor(TSelf(wxWindow) pObject);
TClass(wxDropTarget) wxWindow_GetDropTarget(TSelf(wxWindow) pObject);
TClass(wxEvtHandler) wxWindow_GetEventHandler(TSelf(wxWindow) pObject);
void wxWindow_GetFont(TSelf(wxWindow) pObject, TClassRef(wxFont) ref);
void wxWindow_GetForegroundColour(TSelf(wxWindow) pObject, TClassRef(wxColour) ref);
void* wxWindow_GetHandle(TSelf(wxWindow) pObject);
int wxWindow_GetId(TSelf(wxWindow) pObject);
TClass(wxString) wxWindow_GetLabel(TSelf(wxWindow) pObject);
int wxWindow_GetLabelEmpty(TSelf(wxWindow) pObject);
int wxWindow_GetMaxHeight(TSelf(wxWindow) pObject);
int wxWindow_GetMaxWidth(TSelf(wxWindow) pObject);
int wxWindow_GetMinHeight(TSelf(wxWindow) pObject);
int wxWindow_GetMinWidth(TSelf(wxWindow) pObject);
TClass(wxString) wxWindow_GetName(TSelf(wxWindow) pObject);
TClass(wxWindow) wxWindow_GetParent(TSelf(wxWindow) pObject);
TClassOwned(wxPoint) wxWindow_GetPosition(TSelf(wxWindow) pObject);
TClassOwned(wxRect) wxWindow_GetRect(TSelf(wxWindow) pObject);
int wxWindow_GetScrollPos(TSelf(wxWindow) pObject, int orient);
int wxWindow_GetScrollRange(TSelf(wxWindow) pObject, int orient);
int wxWindow_GetScrollThumb(TSelf(wxWindow) pObject, int orient);
TClassOwned(wxSize) wxWindow_GetSize(TSelf(wxWindow) pObject);
TClass(wxSizer) wxWindow_GetSizer(TSelf(wxWindow) pObject);
void wxWindow_GetTextExtent(TSelf(wxWindow) pObject, TClass(wxString) string, TIntOut x, TIntOut y,
                            TIntOut descent, TIntOut externalLeading, TClass(wxFont) theFont);
// wxWindow::GetTextExtent() as a size, mirroring wxDC_GetTextExtentSize, so a caller needs
// no out-pointer. theFont may be NULL.
TClassOwned(wxSize) wxWindow_GetTextExtentSize(TSelf(wxWindow) pObject, TClass(wxString) string,
                                               TClass(wxFont) theFont);
TClass(wxString) wxWindow_GetToolTip(TSelf(wxWindow) pObject);
TClass(wxRegion) wxWindow_GetUpdateRegion(TSelf(wxWindow) pObject);
TClass(wxValidator) wxWindow_GetValidator(TSelf(wxWindow) pObject);
TClassOwned(wxSize) wxWindow_GetVirtualSize(TSelf(wxWindow) pObject);
long wxWindow_GetWindowStyleFlag(TSelf(wxWindow) pObject);
TBool wxWindow_HasFlag(TSelf(wxWindow) pObject, int flag);
TBool wxWindow_HasFocus(TSelf(wxWindow) pObject);
TBool wxWindow_Hide(TSelf(wxWindow) pObject);
void wxWindow_InitDialog(TSelf(wxWindow) pObject);
TBool wxWindow_IsBeingDeleted(TSelf(wxWindow) pObject);
TBool wxWindow_IsEnabled(TSelf(wxWindow) pObject);
TBool wxWindow_IsExposed(TSelf(wxWindow) pObject, TRect(x, y, width, height));
TBool wxWindow_IsShown(TSelf(wxWindow) pObject);
TBool wxWindow_IsTopLevel(TSelf(wxWindow) pObject);
int wxWindow_Layout(TSelf(wxWindow) pObject);
void wxWindow_Lower(TSelf(wxWindow) pObject);
void wxWindow_Move(TSelf(wxWindow) pObject, TPoint(x, y), int flags);
void* wxWindow_PopEventHandler(TSelf(wxWindow) pObject, TBool deleteHandler);
int wxWindow_PopupMenu(TSelf(wxWindow) pObject, TClass(wxMenu) menu, TPoint(x, y));
void wxWindow_PrepareDC(TSelf(wxWindow) pObject, TClass(wxDC) dc);
void wxWindow_PushEventHandler(TSelf(wxWindow) pObject, TClass(wxEvtHandler) handler);
void wxWindow_Raise(TSelf(wxWindow) pObject);
void wxWindow_Refresh(TSelf(wxWindow) pObject, TBool eraseBackground);
void wxWindow_RefreshRect(TSelf(wxWindow) pObject, TBool eraseBackground,
                          TRect(x, y, width, height));
void wxWindow_ReleaseMouse(TSelf(wxWindow) pObject);
void wxWindow_RemoveChild(TSelf(wxWindow) pObject, TClass(wxWindow) child);
int wxWindow_Reparent(TSelf(wxWindow) pObject, TClass(wxWindow) parent);
TClassOwned(wxPoint) wxWindow_ScreenToClient(TSelf(wxWindow) pObject, TPoint(x, y));
void wxWindow_ScrollWindow(TSelf(wxWindow) pObject, TVector(dx, dy));
void wxWindow_ScrollWindowRect(TSelf(wxWindow) pObject, TVector(dx, dy),
                               TRect(x, y, width, height));
// The <Base>_SetOn spelling of the kwxWindow hook; the kwxWindow_* helpers are
// declared in the kwxWindow block of include/kwx_hook_exports.h.  Valid only on an
// object created by kwxWindow_Create -- a plain wxWindow has no hook storage.
EXPORT void wxWindow_SetOnDoGetBestClientSize(TSelf(wxWindow) pObject, void* pFunction);
void wxWindow_SetAcceleratorTable(TSelf(wxWindow) pObject, TClass(wxAcceleratorTable) accel);
void wxWindow_SetAutoLayout(TSelf(wxWindow) pObject, TBool autoLayout);
TBool wxWindow_SetBackgroundColour(TSelf(wxWindow) pObject, TClass(wxColour) colour);
void wxWindow_SetCaret(TSelf(wxWindow) pObject, TClass(wxCaret) caret);
void wxWindow_SetClientData(TSelf(wxWindow) pObject, TClass(wxClientData) data);
void wxWindow_SetClientObject(TSelf(wxWindow) pObject, TClass(wxClientData) data);
void wxWindow_SetClientSize(TSelf(wxWindow) pObject, TSize(width, height));
int wxWindow_SetCursor(TSelf(wxWindow) pObject, TClass(wxCursor) cursor);
void wxWindow_SetCursorBundle(TSelf(wxWindow) pObject, TClass(wxCursorBundle) bundle);
void wxWindow_SetDropTarget(TSelf(wxWindow) pObject, TClass(wxDropTarget) dropTarget);
void wxWindow_SetExtraStyle(TSelf(wxWindow) pObject, long exStyle);
void wxWindow_SetFocus(TSelf(wxWindow) pObject);
TBool wxWindow_SetFont(TSelf(wxWindow) pObject, TClass(wxFont) font);
int wxWindow_SetForegroundColour(TSelf(wxWindow) pObject, TClass(wxColour) colour);
void wxWindow_SetId(TSelf(wxWindow) pObject, int id);
void wxWindow_SetLabel(TSelf(wxWindow) pObject, TClass(wxString) title);
void wxWindow_SetName(TSelf(wxWindow) pObject, TClass(wxString) name);
void wxWindow_SetScrollPos(TSelf(wxWindow) pObject, int orient, int pos, TBool refresh);
void wxWindow_SetScrollbar(TSelf(wxWindow) pObject, int orient, int pos, int thumbVisible,
                           int range, TBool refresh);
void wxWindow_SetSize(TSelf(wxWindow) pObject, TRect(x, y, width, height), int sizeFlags);
void wxWindow_SetSizeHints(TSelf(wxWindow) pObject, int minW, int minH, int maxW, int maxH,
                           int incW, int incH);
void wxWindow_SetMinSize(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_SetMaxSize(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_SetSizer(TSelf(wxWindow) pObject, TClass(wxSizer) sizer, TBool deleteOld);
void wxWindow_SetSizerAndFit(TSelf(wxWindow) pObject, TClass(wxSizer) sizer, TBool deleteOld);
void wxWindow_SetToolTip(TSelf(wxWindow) pObject, TClass(wxString) tip);
void wxWindow_SetValidator(TSelf(wxWindow) pObject, TClass(wxValidator) validator);
void wxWindow_SetWindowStyleFlag(TSelf(wxWindow) pObject, long style);
TBool wxWindow_Show(TSelf(wxWindow) pObject);
void wxWindow_Thaw(TSelf(wxWindow) pObject);
TBool wxWindow_TransferDataFromWindow(TSelf(wxWindow) pObject);
TBool wxWindow_TransferDataToWindow(TSelf(wxWindow) pObject);
void wxWindow_Update(TSelf(wxWindow) pObject);
void wxWindow_UpdateWindowUI(TSelf(wxWindow) pObject, long flags);
TBool wxWindow_Validate(TSelf(wxWindow) pObject);
void wxWindow_SetVirtualSize(TSelf(wxWindow) pObject, TSize(width, height));
void wxWindow_WarpPointer(TSelf(wxWindow) pObject, TPoint(x, y));

TClassDefExtend(wxWindowCreateEvent, wxCommandEvent) TClass(wxWindow)
    wxWindowCreateEvent_GetWindow(TSelf(wxWindowCreateEvent) pObject);

TClassDefExtend(wxWindowDC, wxDC) TClass(wxWindowDC) wxWindowDC_Create(TClass(wxWindow) win);
void wxWindowDC_Delete(TSelf(wxWindowDC) pObject);

TClassDefExtend(wxWindowDestroyEvent, wxCommandEvent) TClass(wxWindow)
    wxWindowDestroyEvent_GetWindow(TSelf(wxWindowDestroyEvent) pObject);

TClassDef(wxWindowUpdateLocker) TClass(wxWindowUpdateLocker)
    wxWindowUpdateLocker_Create(TClass(wxWindow) win);
void wxWindowUpdateLocker_Delete(TSelf(wxWindowUpdateLocker) pObject);

TClassDef(wxWindowDisabler)

    TClassDefExtend(wxWrapSizer, wxBoxSizer) TClass(wxWrapSizer)
        wxWrapSizer_Create(int orient, int flags);
int wxWrapSizer_GetOrientation(TSelf(wxWrapSizer) pObject);
void wxWrapSizer_SetOrientation(TSelf(wxWrapSizer) pObject, int orient);
TBool wxWrapSizer_InformFirstDirection(TSelf(wxWrapSizer) pObject, int direction, int size,
                                       int availableOtherDir);

TClassDefExtend(wxWizard, wxDialog) void wxWizard_Chain(TClass(wxWizardPageSimple) first,
                                                        TClass(wxWizardPageSimple) second);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxWizard_SetBitmapPlacement(TSelf(wxWizard) pObject, int placement);
TBool wxWizard_ShowPage(TSelf(wxWizard) pObject, void* page, TBool goingForward);
TClass(wxWizard)
    wxWizard_Create(TClass(wxWindow) parent, int id, TClass(wxString) text, TClass(wxBitmap) bitmap,
                    TRect(left, top, width, height), long style);
TClass(wxWizardPage) wxWizard_GetCurrentPage(TSelf(wxWizard) pObject);
TClassOwned(wxSize) wxWizard_GetPageSize(TSelf(wxWizard) pObject);
int wxWizard_RunWizard(TSelf(wxWizard) pObject, TClass(wxWizardPage) firstPage);
void wxWizard_SetPageSize(TSelf(wxWizard) pObject, TSize(width, height));
TClass(wxSizer) wxWizard_GetPageAreaSizer(TSelf(wxWizard) pObject);
void wxWizard_SetBorder(TSelf(wxWizard) pObject, int border);
void wxWizard_FitToPage(TSelf(wxWizard) pObject, TClass(wxWizardPage) firstPage);
TBool wxWizard_HasNextPage(TSelf(wxWizard) pObject, TClass(wxWizardPage) page);
TBool wxWizard_HasPrevPage(TSelf(wxWizard) pObject, TClass(wxWizardPage) page);
void wxWizard_GetBitmap(TSelf(wxWizard) pObject, TClassRef(wxBitmap) ref);
TClass(wxWizard) wxWizard_CreateDefault();
TBool wxWizard_Create2(TSelf(wxWizard) pObject, TClass(wxWindow) parent, int id,
                       TClass(wxString) text, TClass(wxBitmapBundle) bitmap, TPoint(x, y),
                       long style);
void wxWizard_SetBitmap(TSelf(wxWizard) pObject, TClass(wxBitmapBundle) bitmap);
int wxWizard_GetBitmapPlacement(TSelf(wxWizard) pObject);
TBool wxWizard_IsRunning(TSelf(wxWizard) pObject);
void wxWizard_SetBitmapBackgroundColour(TSelf(wxWizard) pObject, TClass(wxColour) colour);
void wxWizard_GetBitmapBackgroundColour(TSelf(wxWizard) pObject, TClassRef(wxColour) ref);
void wxWizard_SetMinimumBitmapWidth(TSelf(wxWizard) pObject, int width);
int wxWizard_GetMinimumBitmapWidth(TSelf(wxWizard) pObject);
TBool wxWizard_TileBitmap(TRect(left, top, width, height), TClass(wxDC) dc,
                          TClass(wxBitmap) bitmap);

TClassDefExtend(wxWizardEvent,
                wxNotifyEvent) int wxWizardEvent_GetDirection(TSelf(wxWizardEvent) pObject);
TClass(wxWizardPage) wxWizardEvent_GetPage(TSelf(wxWizardEvent) pObject);

TClassDefExtend(wxWizardPage, wxPanel)
    // ---- Phase 6: override hooks for the pair's own base ----
    // The homonymous spellings the portability matrix resolves an ovh row to.  The
    // receiver is the kwxWizardPage helper object (include/kwx_helper_hooks.h) and
    // nothing else: the cast to that helper is undefined behaviour on any other
    // page.  wxWizardPage has no SetNext()/SetPrev()/Chain(), so a page that must
    // keep the chain uses kwxWizardPageSimple_SetOn* from
    // include/kwx_hook_exports.h instead.
    EXPORT void wxWizardPage_SetOnGetNext(TSelf(wxWizardPage) pObject, void* pFunction);
EXPORT void wxWizardPage_SetOnGetPrev(TSelf(wxWizardPage) pObject, void* pFunction);
// The two-step Create(), so a derived page can be built after the wizard
// object exists, plus the transfer hooks kwxPanel already exposes.
EXPORT TBool wxWizardPage_Create2(TSelf(wxWizardPage) pObject, TClass(wxWizard) parent,
                                  TClass(wxBitmapBundle) bitmap);
EXPORT void wxWizardPage_SetOnTransferDataFromWindow(TSelf(wxWizardPage) pObject, void* pFunction);
EXPORT void wxWizardPage_SetOnTransferDataToWindow(TSelf(wxWizardPage) pObject, void* pFunction);
// Out-parameter spellings of the same hooks, for runtimes whose native thunk
// cannot return a value: the callback writes the page pointer / result instead.
EXPORT void wxWizardPage_SetOnGetNextOut(TSelf(wxWizardPage) pObject, void* pFunction);
EXPORT void wxWizardPage_SetOnGetPrevOut(TSelf(wxWizardPage) pObject, void* pFunction);
EXPORT void wxWizardPage_SetOnTransferDataFromWindowOut(TSelf(wxWizardPage) pObject,
                                                        void* pFunction);
EXPORT void wxWizardPage_SetOnTransferDataToWindowOut(TSelf(wxWizardPage) pObject, void* pFunction);

TClassDefExtend(wxWizardPageSimple, wxWizardPage) TClass(wxWizardPageSimple)
    wxWizardPageSimple_Create(TClass(wxWizard) parent, TClass(wxWizardPage) prev,
                              TClass(wxWizardPage) next, TClass(wxBitmap) bitmap);
TClassOwned(wxBitmap) wxWizardPageSimple_GetBitmap(TSelf(wxWizardPageSimple) pObject);
TClass(wxWizardPage) wxWizardPageSimple_GetNext(TSelf(wxWizardPageSimple) pObject);
TClass(wxWizardPage) wxWizardPageSimple_GetPrev(TSelf(wxWizardPageSimple) pObject);
void wxWizardPageSimple_SetNext(TSelf(wxWizardPageSimple) pObject, TClass(wxWizardPage) next);
void wxWizardPageSimple_SetPrev(TSelf(wxWizardPageSimple) pObject, TClass(wxWizardPage) prev);
TClass(wxWizardPageSimple)
    wxWizardPageSimple_Chain(TSelf(wxWizardPageSimple) pObject, TClass(wxWizardPageSimple) next);
TClass(wxWizardPageSimple)
    wxWizardPageSimple_CreateWithBundle(TClass(wxWizard) parent, TClass(wxWizardPage) prev,
                                        TClass(wxWizardPage) next, TClass(wxBitmapBundle) bitmap);

TClassDefExtend(wxXmlResource, wxObject) void wxXmlResource_AddHandler(TSelf(wxXmlResource) pObject,
                                                                       TClass(wxXmlResourceHandler)
                                                                           handler);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxXmlResource_LoadAllFiles(TSelf(wxXmlResource) pObject, TClass(wxString) dirname);
TClass(wxObject)
    wxXmlResource_LoadObjectRecursively(TSelf(wxXmlResource) pObject, void* parent,
                                        TClass(wxString) name, TClass(wxString) classname);
void wxXmlResource_AddSubclassFactory(TSelf(wxXmlResource) pObject, void* factory);
TBool wxXmlResource_AttachUnknownControl(TSelf(wxXmlResource) pObject, TClass(wxString) name,
                                         TClass(wxWindow) control, TClass(wxWindow) parent);
void wxXmlResource_ClearHandlers(TSelf(wxXmlResource) pObject);
int wxXmlResource_CompareVersion(TSelf(wxXmlResource) pObject, int major, int minor, int release,
                                 int revision);
TClass(wxXmlResource) wxXmlResource_Create(int flags);
TClass(wxXmlResource) wxXmlResource_CreateFromFile(TClass(wxString) filemask, int flags);
void wxXmlResource_Delete(TSelf(wxXmlResource) pObject);
TClass(wxXmlResource) wxXmlResource_Get();
TClass(wxString) wxXmlResource_GetDomain(TSelf(wxXmlResource) pObject);
int wxXmlResource_GetFlags(TSelf(wxXmlResource) pObject);
long wxXmlResource_GetVersion(TSelf(wxXmlResource) pObject);
int wxXmlResource_GetXRCID(TSelf(wxXmlResource) pObject, TClass(wxString) str_id,
                           int value_if_not_found);
void wxXmlResource_InitAllHandlers(TSelf(wxXmlResource) pObject);
void wxXmlResource_InsertHandler(TSelf(wxXmlResource) pObject,
                                 TClass(wxXmlResourceHandler) handler);
TBool wxXmlResource_Load(TSelf(wxXmlResource) pObject, TClass(wxString) filemask);
void wxXmlResource_LoadBitmap(TSelf(wxXmlResource) pObject, TClass(wxString) name,
                              TClassRef(wxBitmap) ref);
TClass(wxDialog) wxXmlResource_LoadDialog(TSelf(wxXmlResource) pObject, TClass(wxWindow) parent,
                                          TClass(wxString) name);
TClass(wxFrame) wxXmlResource_LoadFrame(TSelf(wxXmlResource) pObject, TClass(wxWindow) parent,
                                        TClass(wxString) name);
void wxXmlResource_LoadIcon(TSelf(wxXmlResource) pObject, TClass(wxString) name,
                            TClassRef(wxIcon) ref);
TClass(wxMenu) wxXmlResource_LoadMenu(TSelf(wxXmlResource) pObject, TClass(wxString) name);
TClass(wxMenuBar) wxXmlResource_LoadMenuBar(TSelf(wxXmlResource) pObject, TClass(wxWindow) parent,
                                            TClass(wxString) name);
TClass(wxPanel) wxXmlResource_LoadPanel(TSelf(wxXmlResource) pObject, TClass(wxWindow) parent,
                                        TClass(wxString) name);
TClass(wxToolBar) wxXmlResource_LoadToolBar(TSelf(wxXmlResource) pObject, TClass(wxWindow) parent,
                                            TClass(wxString) name);
TClass(wxSizer) wxXmlResource_GetSizer(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxBoxSizer) wxXmlResource_GetBoxSizer(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxStaticBoxSizer)
    wxXmlResource_GetStaticBoxSizer(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxGridSizer) wxXmlResource_GetGridSizer(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxFlexGridSizer)
    wxXmlResource_GetFlexGridSizer(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxBitmapButton)
    wxXmlResource_GetBitmapButton(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxButton) wxXmlResource_GetButton(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxCalendarCtrl)
    wxXmlResource_GetCalendarCtrl(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxCheckBox) wxXmlResource_GetCheckBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxCheckListBox)
    wxXmlResource_GetCheckListBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxChoice) wxXmlResource_GetChoice(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxComboBox) wxXmlResource_GetComboBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxGauge) wxXmlResource_GetGauge(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxGrid) wxXmlResource_GetGrid(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxHtmlWindow) wxXmlResource_GetHtmlWindow(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxListBox) wxXmlResource_GetListBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxListCtrl) wxXmlResource_GetListCtrl(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxMDIChildFrame)
    wxXmlResource_GetMDIChildFrame(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxMDIParentFrame)
    wxXmlResource_GetMDIParentFrame(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxMenu) wxXmlResource_GetMenu(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxMenuBar) wxXmlResource_GetMenuBar(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxMenuItem) wxXmlResource_GetMenuItem(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxNotebook) wxXmlResource_GetNotebook(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxPanel) wxXmlResource_GetPanel(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxRadioButton)
    wxXmlResource_GetRadioButton(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxRadioBox) wxXmlResource_GetRadioBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxScrollBar) wxXmlResource_GetScrollBar(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxScrolledWindow)
    wxXmlResource_GetScrolledWindow(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxSlider) wxXmlResource_GetSlider(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxSpinButton) wxXmlResource_GetSpinButton(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxSpinCtrl) wxXmlResource_GetSpinCtrl(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxSplitterWindow)
    wxXmlResource_GetSplitterWindow(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxStaticBitmap)
    wxXmlResource_GetStaticBitmap(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxStaticBox) wxXmlResource_GetStaticBox(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxStaticLine) wxXmlResource_GetStaticLine(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxStaticText) wxXmlResource_GetStaticText(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxTextCtrl) wxXmlResource_GetTextCtrl(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TClass(wxTreeCtrl) wxXmlResource_GetTreeCtrl(TSelf(wxWindow) pObject, TClass(wxString) str_id);
TBool wxXmlResource_Unload(TSelf(wxXmlResource) pObject, TClass(wxString) filemask);
TClass(wxXmlResource) wxXmlResource_Set(TSelf(wxXmlResource) pObject, TSelf(wxXmlResource) res);
void wxXmlResource_SetDomain(TSelf(wxXmlResource) pObject, TClass(wxString) domain);
void wxXmlResource_SetFlags(TSelf(wxXmlResource) pObject, int flags);

TClassDefExtend(wxXmlResourceHandler, wxObject)

    TClassDefExtend(wxZipInputStream, wxArchiveInputStream)

        TClassDefExtend(wxZlibInputStream, wxFilterInputStream)

            TClassDefExtend(wxZlibOutputStream, wxFilterOutputStream)

                TClassDefExtend(wxPropertyGrid, wxControl) TClass(wxPGProperty)
                    wxPropertyGrid_Append(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) prop);
TClass(wxPropertyGrid) wxPropertyGrid_Create(TClass(wxWindow) parent, int id,
                                             TRect(left, top, width, height), int style);
TBool wxPropertyGrid_DisableProperty(TSelf(wxPropertyGrid) pObject, TClass(wxString) propName);

TClassDefExtend(wxPropertyGridEvent, wxCommandEvent) TBool
    wxPropertyGridEvent_HasProperty(TSelf(wxPropertyGridEvent) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxPropertyGridEvent_CanVeto(TSelf(wxPropertyGridEvent) pObject);
unsigned int wxPropertyGridEvent_GetColumn(TSelf(wxPropertyGridEvent) pObject);
TClassOwned(wxVariant) wxPropertyGridEvent_GetValue(TSelf(wxPropertyGridEvent) pObject);
void wxPropertyGridEvent_Veto(TSelf(wxPropertyGridEvent) pObject, TBool veto);
TClass(wxPGProperty) wxPropertyGridEvent_GetProperty(TSelf(wxPropertyGridEvent) pObject);

TClassDefExtend(wxPGProperty, wxObject) TClass(wxString)
    wxPGProperty_GetLabel(TSelf(wxPGProperty) pObject);
TClass(wxString) wxPGProperty_GetName(TSelf(wxPGProperty) pObject);
TClass(wxString) wxPGProperty_GetValueAsString(TSelf(wxPGProperty) pObject);
TClass(wxString) wxPGProperty_GetValueType(TSelf(wxPGProperty) pObject);
void wxPGProperty_SetHelpString(TSelf(wxPGProperty) pObject, TClass(wxString) helpString);

TClassDefExtend(wxStringProperty, wxPGProperty) TClass(wxStringProperty)
    wxStringProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxString) value);

TClassDefExtend(wxIntProperty, wxPGProperty) TClass(wxIntProperty)
    wxIntProperty_Create(TClass(wxString) label, TClass(wxString) name, int value);

TClassDefExtend(wxBoolProperty, wxPGProperty) TClass(wxBoolProperty)
    wxBoolProperty_Create(TClass(wxString) label, TClass(wxString) name, TBool value);

TClassDefExtend(wxFloatProperty, wxPGProperty) TClass(wxFloatProperty)
    wxFloatProperty_Create(TClass(wxString) label, TClass(wxString) name, float value);

TClassDefExtend(wxDateProperty, wxPGProperty) TClass(wxDateProperty)
    wxDateProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxDateTime) value);

TClassDefExtend(wxFileProperty, wxEditorDialogProperty) TClass(wxFileProperty)
    wxFileProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxString) value);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxFileProperty_GetClassValidator();

TClassDefExtend(wxPropertyCategory, wxPGProperty) TClass(wxPropertyCategory)
    wxPropertyCategory_Create(TClass(wxString) label);

// ---- Phase 6 residual R8b: GDI / graphics / DC / validator families ----------------------
// Included last on purpose: member-inventory pairs one export per declared C signature in
// declaration order, so a new overload of an existing member (wxSize::IncBy,
// wxColour::MakeDisabled) must be declared after the existing export of the same name.
#include "kwx_residual_gdi_extra.h"
// ---- Phase 6 residual R8c: scrolled/list controls, events, toolbar, aui, sockets/IPC/DnD,
// webview/webrequest, file dialogs and notifications.  Included last for the same reason as
// the R8b block above: new overloads must follow the exports already declared for a member.
#include "kwx_residual_ctrl_extra.h"
// ---- Phase 6 residual R8d part 1: type system, serialization, streams, files, value types.
// Included last for the same reason as the R8b and R8c blocks above.
#include "kwx_residual_value_extra.h"
// ---- Phase 6 residual R8d part 2: graphics/GL/bitmaps, dialogs, renderers, misc widgets.
// Included last for the same reason as the R8b, R8c and R8d part 1 blocks above.
#include "kwx_residual_misc_extra.h"
