#pragma once

#include "kwx_bitmap_bundle_impl.h"

// Phase 6, residual wave R8d part 2 (plan section 6.1) -- the last absent members of the
// graphics/GL/bitmap, dialog, renderer and miscellaneous-widget classes: wxAboutDialogInfo,
// the animation bundle/control base, wxAppProgressIndicator, wxArtProvider, wxAutomationObject,
// wxBitmapBundle(wxBitmapBundleImpl), wxCaret, the generic date/time pickers,
// wxDelegateRendererNative, wxDialUpEvent, wxDisplay, the drag images, wxDropSource,
// wxFileSystemWatcherEvent, wxFileType, wxFindReplaceDialog, the image handlers, the GL
// attribute/context/canvas trio, the generic dialogs and static text, wxGridSizer,
// wxIdleEvent, the MDI frames, wxMetafile, wxMimeTypesManager, wxOverlay, wxPreferencesPage,
// wxRendererNative, the sash windows, wxSound, wxTextCompleterSimple, wxToolbook,
// wxWindowModalDialogEvent and wxWizard.
//
// Shapes follow docs/expressiveness.md:
//   - a value returned by value is TClassOwned (the caller owns the copy);
//   - a class returned by reference is a borrowed TClass, valid while the owner lives;
//   - a wxString result is TString (dup'ed UTF-8, released with wxCFree);
//   - an in-place mutator returns void;
//   - a bool result is TBool and an enumeration crosses as int.
//
// Members that cannot cross are recorded in include/gen/kwx_exclusions.tsv instead of being
// declared here: the process-wide decoder/vector accessors, the raw OpenGL entry-point loader,
// the public GL flags that only exist under wxHAS_GLX/wxHAS_EGL, the plain-Win16 metafile
// accessors (wxUSE_WIN_METAFILES_ALWAYS is 0 in this build, so wxMetafile is a typedef for
// wxEnhMetaFile), the abstract-page/completer constructors and their pure virtuals, and the
// protected Do* implementations.
//
// This file is included last from kwx_classes.h on purpose: member-inventory pairs one export
// per declared C signature in declaration order, so a new overload of an existing member must
// be declared after the export of the same name that is already there.

// ---------------------------------------------------------------------------
// wxAboutDialogInfo (wx/aboutdlg.h)
// ---------------------------------------------------------------------------

// Borrowed: the arrays live in the info object and stay valid while it does.
TClass(wxArrayString) wxAboutDialogInfo_GetArtists(TSelf(wxAboutDialogInfo) pObject);
TString wxAboutDialogInfo_GetCopyrightToDisplay(TSelf(wxAboutDialogInfo) pObject);
TString wxAboutDialogInfo_GetDescriptionAndCredits(TSelf(wxAboutDialogInfo) pObject);
TClass(wxArrayString) wxAboutDialogInfo_GetDevelopers(TSelf(wxAboutDialogInfo) pObject);
TClass(wxArrayString) wxAboutDialogInfo_GetDocWriters(TSelf(wxAboutDialogInfo) pObject);
TClass(wxArrayString) wxAboutDialogInfo_GetTranslators(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasCopyright(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasDescription(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_HasVersion(TSelf(wxAboutDialogInfo) pObject);
TBool wxAboutDialogInfo_IsSimple(TSelf(wxAboutDialogInfo) pObject);

// ---------------------------------------------------------------------------
// wxAnimation / wxAnimationCtrlBase (wx/animate.h)
// ---------------------------------------------------------------------------

// Process-wide animation decoder registry: the handlers are created on demand by wxWidgets.
void wxAnimation_CleanUpHandlers();
void wxAnimation_InitStandardHandlers();

// The instance factories CreateAnimation()/CreateCompatibleAnimation() are exported by the
// generated surface as constructor-named factories; see include/gen/kwx_exclusions.tsv.

// ---------------------------------------------------------------------------
// wxAppProgressIndicator (wx/appprogress.h)
// ---------------------------------------------------------------------------

// Virtual call: the MSW implementation resets the taskbar button to its neutral state.
void wxAppProgressIndicator_Reset(TSelf(wxAppProgressIndicator) pObject);

// ---------------------------------------------------------------------------
// wxArtProvider (wx/artprov.h)
// ---------------------------------------------------------------------------

// Owned: wxIcon is returned by value. GetMessageBoxIconId returns the wxArtID (a wxString).
TClassOwned(wxIcon) wxArtProvider_GetMessageBoxIcon(int flags);
TString wxArtProvider_GetMessageBoxIconId(int flags);

// ---------------------------------------------------------------------------
// wxAutomationObject (wx/msw/ole/automtn.h)
// ---------------------------------------------------------------------------

// The file-construction path (CreateInstance) is exported by the generated surface as
// wxAutomationObject_CreateInstance; bound automation members cover the rest.

// ---------------------------------------------------------------------------
// wxBitmapBundle (wx/bmpbndl.h)
// ---------------------------------------------------------------------------

void wxBitmapBundle_Clear(TSelf(wxBitmapBundle) pObject);
// Owned: both FromFiles overloads return a wxBitmapBundle by value.
TClassOwned(wxBitmapBundle) wxBitmapBundle_FromFiles(TClass(wxString) fullpathname);
TClassOwned(wxBitmapBundle)
    wxBitmapBundle_FromFilesPath(TClass(wxString) path, TClass(wxString) filename,
                                 TClass(wxString) extension);
// Borrowed: the implementation object is reference-counted and owned by the bundle (and by any
// other bundle sharing it); release it with wxBitmapBundleImpl_DecRef only if you IncRef'ed it.
TClass(wxBitmapBundleImpl) wxBitmapBundle_GetImpl(TSelf(wxBitmapBundle) pObject);
// Owned: the C++ call returns wxSize by value.
TClassOwned(wxSize)
    wxBitmapBundle_GetPreferredBitmapSizeAtScale(TSelf(wxBitmapBundle) pObject, double scale);
TClassOwned(wxBitmapBundle) wxBitmapBundle_MakeDisabled(TSelf(wxBitmapBundle) pObject);

// wxBitmapBundleImpl is a wxRefCounter, so it gets IncRef/DecRef and never a _Delete.
void wxBitmapBundleImpl_DecRef(TSelf(wxBitmapBundleImpl) pObject);
int wxBitmapBundleImpl_GetRefCount(TSelf(wxBitmapBundleImpl) pObject);
void wxBitmapBundleImpl_IncRef(TSelf(wxBitmapBundleImpl) pObject);

// The callback table the factory takes -- its layout, the ownership of userData and the
// destroy contract -- is declared in kwx_bitmap_bundle_impl.h.
//
// Builder for runtimes that cannot mirror a C struct: the handle is a
// wxBitmapBundleImplCallbacks* and is accepted by the factory exactly like a mirrored table.
// Each Set* stores the function pointer as-is, so the typedef in kwx_bitmap_bundle_impl.h
// describes the signature the pointer must have.  A field left unset stays NULL.  Release the
// handle with wxBitmapBundleImplCallbacks_Delete once the factory has copied it -- the copy
// lives in the implementation, so the handle is not needed afterwards.
TClassDef(wxBitmapBundleImplCallbacks) TClass(wxBitmapBundleImplCallbacks)
    wxBitmapBundleImplCallbacks_Create();
void wxBitmapBundleImplCallbacks_Delete(TSelf(wxBitmapBundleImplCallbacks) pObject);
void wxBitmapBundleImplCallbacks_SetGetDefaultSize(TSelf(wxBitmapBundleImplCallbacks) pObject,
                                                   void* pFunction);
void wxBitmapBundleImplCallbacks_SetGetPreferredSize(TSelf(wxBitmapBundleImplCallbacks) pObject,
                                                     void* pFunction);
void wxBitmapBundleImplCallbacks_SetGetBitmap(TSelf(wxBitmapBundleImplCallbacks) pObject,
                                              void* pFunction);
void wxBitmapBundleImplCallbacks_SetDestroy(TSelf(wxBitmapBundleImplCallbacks) pObject,
                                            void* pFunction);

// Returns a new bundle backed by `callbacks` (a mirrored table or a handle from
// wxBitmapBundleImplCallbacks_Create), or NULL when callbacks is NULL or one of the three
// required entries is NULL.
TClass(wxBitmapBundle)
    wxBitmapBundle_FromImplFactory(TClass(wxBitmapBundleImplCallbacks) callbacks, void* userData);

// ---------------------------------------------------------------------------
// wxCalendarDateAttr / wxCaret (wx/calctrl.h, wx/caret.h)
// ---------------------------------------------------------------------------

// Borrowed: the mark attribute is a process-wide static shared by every calendar that uses it.
TClass(wxCalendarDateAttr) wxCalendarDateAttr_GetMark();

// Owned: both accessors return a small value type by value. The out-parameter spellings of the
// same members already own wxCaret_GetPosition/wxCaret_GetSize, so the value forms carry the
// shape suffix the overload table in plan section 4.3 prescribes.
TClassOwned(wxPoint) wxCaret_GetPositionPoint(TSelf(wxCaret) pObject);
TClassOwned(wxSize) wxCaret_GetSizeValue(TSelf(wxCaret) pObject);
// The focus notifications the owning window would send; the base implementations are empty.
void wxCaret_OnKillFocus(TSelf(wxCaret) pObject);
void wxCaret_OnSetFocus(TSelf(wxCaret) pObject);

// ---------------------------------------------------------------------------
// Generic date and time pickers (wx/generic/datectrl.h, wx/generic/timectrl.h)
// ---------------------------------------------------------------------------

void wxDatePickerCtrlGeneric_Delete(TSelf(wxDatePickerCtrlGeneric) pObject);
void wxDatePickerCtrlGeneric_SetFocus(TSelf(wxDatePickerCtrlGeneric) pObject);

// wxTimePickerCtrlGeneric lives in wx/generic/timectrl.h but is not part of the MSW build (the
// native wxTimePickerCtrl in wx/msw/timectrl.h is what wxWidgets compiles and links), so every
// member is recorded as platform-absent in include/gen/kwx_exclusions.tsv.

// ---------------------------------------------------------------------------
// wxDelegateRendererNative / wxRendererNative (wx/renderer.h)
// ---------------------------------------------------------------------------

// Delegates every call to the generic renderer until SetRendererNative() replaces it.
TClass(wxDelegateRendererNative) wxDelegateRendererNative_Create();
// Owned: the C++ call returns wxRendererVersion by value.
TClassOwned(wxRendererVersion) wxRendererNative_GetVersion(TSelf(wxRendererNative) pObject);

// wxRendererVersion is a `{version, age}` pair (wx/renderer.h:143-171) whose two fields are
// `const int` data members with no accessors. A port reads them to log or compare an installed
// renderer against the compile-time Current_Version / Current_Age, which surface-gen exports as
// expwxRendererVersion_Current_Version / _Current_Age on wxRendererVersion_Create / _Delete.
int wxRendererVersion_GetVersion(TSelf(wxRendererVersion) pObject);
int wxRendererVersion_GetAge(TSelf(wxRendererVersion) pObject);

// ---------------------------------------------------------------------------
// wxHeaderButtonParams (wx/renderer.h)
// ---------------------------------------------------------------------------

// A plain data bag -- `wx/renderer.h:119-132` is seven public fields and a default constructor.
// `surface-gen` emits the constructor and the destructor; the fields cross through these
// accessors, the "standalone value class with field accessors" shape in docs/non_goals.md
// §"C++-only value types with no ABI" (the same shape wxPrintPageRange uses). A port builds one
// object, fills the fields it needs, passes the handle to wxRendererNative_DrawHeaderButton, and
// releases it with wxHeaderButtonParams_Delete.

// Borrowed in, owned copy out (`TClassOwned`), matching wxAnyButtonBase_GetBitmapLabel.
void wxHeaderButtonParams_SetLabelText(TSelf(wxHeaderButtonParams) pObject, TClass(wxString) text);
TClass(wxString) wxHeaderButtonParams_GetLabelText(TSelf(wxHeaderButtonParams) pObject);
void wxHeaderButtonParams_SetLabelBitmap(TSelf(wxHeaderButtonParams) pObject,
                                         TClass(wxBitmap) bitmap);
TClassOwned(wxBitmap) wxHeaderButtonParams_GetLabelBitmap(TSelf(wxHeaderButtonParams) pObject);
// wxALIGN_LEFT / wxALIGN_CENTRE / wxALIGN_RIGHT control where the label sits in the button.
void wxHeaderButtonParams_SetLabelAlignment(TSelf(wxHeaderButtonParams) pObject, int alignment);
int wxHeaderButtonParams_GetLabelAlignment(TSelf(wxHeaderButtonParams) pObject);
void wxHeaderButtonParams_SetLabelFont(TSelf(wxHeaderButtonParams) pObject, TClass(wxFont) font);
TClassOwned(wxFont) wxHeaderButtonParams_GetLabelFont(TSelf(wxHeaderButtonParams) pObject);
void wxHeaderButtonParams_SetLabelColour(TSelf(wxHeaderButtonParams) pObject,
                                         TClass(wxColour) colour);
TClassOwned(wxColour) wxHeaderButtonParams_GetLabelColour(TSelf(wxHeaderButtonParams) pObject);
// The sort-arrow and pressed/selected fill colours; left unset, the renderer's defaults apply.
void wxHeaderButtonParams_SetArrowColour(TSelf(wxHeaderButtonParams) pObject,
                                         TClass(wxColour) colour);
TClassOwned(wxColour) wxHeaderButtonParams_GetArrowColour(TSelf(wxHeaderButtonParams) pObject);
void wxHeaderButtonParams_SetSelectionColour(TSelf(wxHeaderButtonParams) pObject,
                                             TClass(wxColour) colour);
TClassOwned(wxColour) wxHeaderButtonParams_GetSelectionColour(TSelf(wxHeaderButtonParams) pObject);

// ---------------------------------------------------------------------------
// wxDialUpEvent (wx/dialup.h)
// ---------------------------------------------------------------------------

TClass(wxDialUpEvent) wxDialUpEvent_Create(TBool isConnected, TBool isOwnEvent);
void wxDialUpEvent_Delete(TSelf(wxDialUpEvent) pObject);

// ---------------------------------------------------------------------------
// wxDisplay (wx/display.h)
// ---------------------------------------------------------------------------

TBool wxDisplay_IsConnected(TSelf(wxDisplay) pObject);
// Owned: GetStdPPI returns wxSize by value; GetStdPPIValue is the scalar form.
TClassOwned(wxSize) wxDisplay_GetStdPPI();
int wxDisplay_GetStdPPIValue();
// Clears the display cache after a [dis]connection.
void wxDisplay_InvalidateCache();

// ---------------------------------------------------------------------------
// wxDragImage / wxGenericDragImage (wx/msw/dragimag.h, wx/generic/dragimgg.h)
// ---------------------------------------------------------------------------

// Borrowed: the native image-list handles owned by the drag image.
void* wxDragImage_GetCursorHIMAGELIST(TSelf(wxDragImage) pObject);
void* wxDragImage_GetHIMAGELIST(TSelf(wxDragImage) pObject);

TBool wxGenericDragImage_EndDrag(TSelf(wxGenericDragImage) pObject);
TBool wxGenericDragImage_Hide(TSelf(wxGenericDragImage) pObject);
TBool wxGenericDragImage_Show(TSelf(wxGenericDragImage) pObject);

// ---------------------------------------------------------------------------
// wxDropSource / wxFileSystemWatcherEvent (wx/dnd.h, wx/fswatcher.h)
// ---------------------------------------------------------------------------

// Borrowed: the data object belongs to the drop source.
TClass(wxDataObject) wxDropSource_GetDataObject(TSelf(wxDropSource) pObject);

TClass(wxFileSystemWatcherEvent) wxFileSystemWatcherEvent_Create(int changeType, int watchid);
void wxFileSystemWatcherEvent_Delete(TSelf(wxFileSystemWatcherEvent) pObject);

// ---------------------------------------------------------------------------
// wxFileType (wx/mimetype.h)
// ---------------------------------------------------------------------------

TBool wxFileType_SetCommand(TSelf(wxFileType) pObject, TClass(wxString) cmd, TClass(wxString) verb,
                            TBool overwriteprompt);
TBool wxFileType_SetDefaultIcon(TSelf(wxFileType) pObject, TClass(wxString) cmd, int index);
TBool wxFileType_Unassociate(TSelf(wxFileType) pObject);

// ---------------------------------------------------------------------------
// wxImageHandler (wx/image.h) -- GetAltExtensions is inherited by every handler below
// ---------------------------------------------------------------------------

// Borrowed: the array is a member of the handler, which wxWidgets owns.
TClass(wxArrayString) wxImageHandler_GetAltExtensions(TSelf(wxImageHandler) pObject);

// ---------------------------------------------------------------------------
// wxGLAttributes / wxGLContextAttrs (wx/glcanvas.h) -- the wxGLAttribsBase members
// ---------------------------------------------------------------------------

void wxGLAttributes_AddAttribBits(TSelf(wxGLAttributes) pObject, int searchVal, int combineVal);
void wxGLAttributes_AddAttribute(TSelf(wxGLAttributes) pObject, int attribute);
// Borrowed: the attribute array the context creation reads; null when the list is empty.
const int* wxGLAttributes_GetGLAttrs(TSelf(wxGLAttributes) pObject);
int wxGLAttributes_GetSize(TSelf(wxGLAttributes) pObject);
TBool wxGLAttributes_NeedsARB(TSelf(wxGLAttributes) pObject);
void wxGLAttributes_Reset(TSelf(wxGLAttributes) pObject);
void wxGLAttributes_SetNeedsARB(TSelf(wxGLAttributes) pObject, TBool needsARB);

void wxGLContextAttrs_AddAttribBits(TSelf(wxGLContextAttrs) pObject, int searchVal, int combineVal);
void wxGLContextAttrs_AddAttribute(TSelf(wxGLContextAttrs) pObject, int attribute);
const int* wxGLContextAttrs_GetGLAttrs(TSelf(wxGLContextAttrs) pObject);
int wxGLContextAttrs_GetSize(TSelf(wxGLContextAttrs) pObject);
TBool wxGLContextAttrs_NeedsARB(TSelf(wxGLContextAttrs) pObject);
void wxGLContextAttrs_Reset(TSelf(wxGLContextAttrs) pObject);
void wxGLContextAttrs_SetNeedsARB(TSelf(wxGLContextAttrs) pObject, TBool needsARB);

// ---------------------------------------------------------------------------
// wxGLCanvas / wxGLContext (wx/glcanvas.h)
// ---------------------------------------------------------------------------

// Borrowed: the context attributes belong to the canvas.
TClass(wxGLContextAttrs) wxGLCanvas_GetGLCTXAttrs(TSelf(wxGLCanvas) pObject);
// Borrowed: the device context of the canvas window (MSW).
void* wxGLCanvas_GetHDC(TSelf(wxGLCanvas) pObject);
// Static helper: are both names present in the space-separated extension list?
TBool wxGLCanvas_IsExtensionInList(TString list, TString extension);
// CreateDefaultPalette() is a Create-named virtual, so kwxgen classifies it as a constructor and
// it cannot pair with an export; see include/gen/kwx_exclusions.tsv.

// Owned: deleting the context releases the native GL context.
void wxGLContext_Delete(TSelf(wxGLContext) pObject);
// Borrowed: the native rendering context (MSW).
void* wxGLContext_GetGLRC(TSelf(wxGLContext) pObject);
void wxGLContext_UnShare(TSelf(wxGLContext) pObject);
// Unsets the current context of the calling thread.
void wxGLContext_ClearCurrent();

// ---------------------------------------------------------------------------
// wxGenericAnimationCtrl / wxGenericDirDialog (wx/generic/animate.h, dirdlg.h)
// ---------------------------------------------------------------------------

// Owned: the child text control is borrowed; the animation factories CreateAnimation() and
// CreateCompatibleAnimation() are exported by the generated surface as constructor-named
// factories (see include/gen/kwx_exclusions.tsv).
// Borrowed: the text control is a child of the dialog.
TClass(wxTextCtrl) wxGenericDirDialog_GetInputCtrl(TSelf(wxGenericDirDialog) pObject);

// ---------------------------------------------------------------------------
// wxGenericHyperlinkCtrl / wxGenericStaticText (wx/generic/hyperlink.h, stattextg.h)
// ---------------------------------------------------------------------------

// Fires the wxEVT_HYPERLINK event, exactly as a click does.
void wxGenericHyperlinkCtrl_SendEvent(TSelf(wxGenericHyperlinkCtrl) pObject);
TBool wxGenericStaticText_IsEllipsized(TSelf(wxGenericStaticText) pObject);

// ---------------------------------------------------------------------------
// wxGridSizer (wx/gbsizer.h)
// ---------------------------------------------------------------------------

// The (rows, cols, vgap, hgap) constructor: the 3-argument form already owns wxGridSizer_Create,
// so this second constructor signature is exported as the next Create export.
TClass(wxGridSizer) wxGridSizer_Create2(int rows, int cols, int vgap, int hgap);

// ---------------------------------------------------------------------------
// wxIdleEvent (wx/event.h)
// ---------------------------------------------------------------------------

TClass(wxIdleEvent) wxIdleEvent_Create();
void wxIdleEvent_Delete(TSelf(wxIdleEvent) pObject);
// Static: the mode is process-wide.
int wxIdleEvent_GetMode();

// ---------------------------------------------------------------------------
// MDI frames (wx/mdi.h, wx/msw/mdi.h)
// ---------------------------------------------------------------------------

// Borrowed: the parent frame owns the child.
TClass(wxMDIParentFrame) wxMDIChildFrame_GetMDIParentFrame(TSelf(wxMDIChildFrame) pObject);
TString wxMDIParentFrame_MSWGetCurrentWindowMenuLabel(TSelf(wxMDIParentFrame) pObject);
// Static: false on MSW, whose MDI children are real child windows (not TDI tabs).
TBool wxMDIParentFrame_IsTDI();

// ---------------------------------------------------------------------------
// wxMetafile (wx/msw/metafile.h; in this build wxMetafile is wxEnhMetaFile)
// ---------------------------------------------------------------------------

// The inherited wxGDIObject predicates and the resource hooks; IsNull/Ok are also available
// through the wxGDIObject exports, and these spellings keep them on the demanded class.
TBool wxMetafile_IsNull(TSelf(wxMetafile) pObject);
TBool wxMetafile_Ok(TSelf(wxMetafile) pObject);
TBool wxMetafile_IsFree(TSelf(wxMetafile) pObject);
TBool wxMetafile_RealizeResource(TSelf(wxMetafile) pObject);
void* wxMetafile_GetResourceHandle(TSelf(wxMetafile) pObject);

// ---------------------------------------------------------------------------
// wxMimeTypesManager (wx/mimetype.h)
// ---------------------------------------------------------------------------

// The C++ destructor is not virtual, but the object is only ever created by
// wxMimeTypesManager_Create.
void wxMimeTypesManager_Delete(TSelf(wxMimeTypesManager) pObject);
void wxMimeTypesManager_ClearData(TSelf(wxMimeTypesManager) pObject);
void wxMimeTypesManager_Initialize(TSelf(wxMimeTypesManager) pObject, int mailcapStyle,
                                   TClass(wxString) extraDir);

// ---------------------------------------------------------------------------
// wxOverlay / wxPreferencesPage (wx/overlay.h, wx/preferences.h)
// ---------------------------------------------------------------------------

TBool wxOverlay_IsNative(TSelf(wxOverlay) pObject);

// Owned: the C++ calls return the bundle/bitmap by value. GetName is pure virtual and is
// recorded in the exclusion ledger.
TClassOwned(wxBitmapBundle) wxPreferencesPage_GetIcon(TSelf(wxPreferencesPage) pObject);
TClassOwned(wxBitmap) wxPreferencesPage_GetLargeIcon(TSelf(wxPreferencesPage) pObject);

// ---------------------------------------------------------------------------
// Sash windows (wx/generic/sashwin.h) -- the members wxSashLayoutWindow inherits
// ---------------------------------------------------------------------------

int wxSashWindow_SashHitTest(TSelf(wxSashWindow) pObject, int x, int y, int tolerance);
void wxSashWindow_SizeWindows(TSelf(wxSashWindow) pObject);
void wxSashWindow_InitColours(TSelf(wxSashWindow) pObject);

// ---------------------------------------------------------------------------
// wxTextCompleterSimple / wxToolbook (wx/textcompleter.h, wx/toolbook.h)
// ---------------------------------------------------------------------------

// Virtual calls: they dispatch to whatever completer a C++ application installed.
TBool wxTextCompleterSimple_Start(TSelf(wxTextCompleterSimple) pObject, TClass(wxString) prefix);
TString wxTextCompleterSimple_GetNext(TSelf(wxTextCompleterSimple) pObject);

TBool wxToolbook_EnablePage(TSelf(wxToolbook) pObject, size_t page, TBool enable);
void wxToolbook_Realize(TSelf(wxToolbook) pObject);
void wxToolbook_SetFocusIgnoringChildren(TSelf(wxToolbook) pObject);

// ---------------------------------------------------------------------------
// wxWindowModalDialogEvent (wx/dialog.h)
// ---------------------------------------------------------------------------

int wxWindowModalDialogEvent_GetReturnCode(TSelf(wxWindowModalDialogEvent) pObject);
