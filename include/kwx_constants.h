#pragma once

#include "kwx_types.h"
// WXFFI_EXPORT is used by the constant declarations further down.
#include "kwx_def.h"
// The integer constants `kwxgen surface-gen` emits from the wx headers (plan Phase 4).
// Generated -- never edit by hand.
#include "gen/kwx_defs_gen.h"

TClass(wxAcceleratorTable) Null_AcceleratorTable();
TClass(wxBitmap) Null_Bitmap();
TClass(wxBrush) Null_Brush();
TClass(wxColour) Null_Colour();
TClass(wxCursor) Null_Cursor();
TClass(wxFont) Null_Font();
TClass(wxIcon) Null_Icon();
TClass(wxPalette) Null_Palette();
TClass(wxPen) Null_Pen();

int kwxSysErrorCode();
// Diagnostics for the closure bookkeeping: the number of idle closures parked
// in KwxClosureRegistry and the number of live kwxBoundRecord entries.  Both
// names carry no underscore after `kwxDebug`, so kwxgen's class parser reads
// them as free functions rather than methods of a class it would invent.
int kwxDebug_GetParkedClosureCount();
int kwxDebug_GetBoundRecordCount();
void* kwxSysErrorMsg(int nErrCode);
void LogErrorMsg(TClass(wxString) message);
void LogFatalErrorMsg(TClass(wxString) message);
void LogMessageMsg(TClass(wxString) message);
void LogWarningMsg(TClass(wxString) message);
void expSetDefaultAssertHandler();
TBool Quantize(TClass(wxImage) src, TClass(wxImage) dest, int desiredNoColours, void* eightBitData,
               int flags);
TBool QuantizePalette(TClass(wxImage) src, TClass(wxImage) dest, void* pPalette,
                      int desiredNoColours, void* eightBitData, int flags);
void wxCFree(void* pointer);
TClass(wxLocale) wxGetkwxLocale();
void* wxGetkwxTranslation(TStringVoid text);
void wxMutexGui_Enter();
void wxMutexGui_Leave();

// UTF-8 buffer helper — wraps a wxString's UTF-8 content for safe extraction.
// Usage: buf = kwxUtf8Buffer_Create(str); data = kwxUtf8Buffer_Data(buf);
// kwxUtf8Buffer_Delete(buf);
void* kwxUtf8Buffer_Create(TClass(wxString) str);
TString kwxUtf8Buffer_Data(void* buf);
void kwxUtf8Buffer_Delete(void* buf);

// wxGrid::TabBehaviour values, passed to wxGrid_SetTabBehaviour().  They are
// exported from src/kwx_defs.cpp; the declarations live here because this is
// the header the constant table scans for WXFFI_EXPORT entries.
WXFFI_EXPORT(int, expTab_Stop)();
WXFFI_EXPORT(int, expTab_Wrap)();
WXFFI_EXPORT(int, expTab_Leave)();

// wxGridActivationSource::Origin and wxGridActivationResult::Action values.
// The TryActivate callback installed by
// kwxGridCellActivatableEditorHook_SetOnTryActivate receives the origin and
// reports the action with these values.
WXFFI_EXPORT(int, expGridActivationProgram)();
WXFFI_EXPORT(int, expGridActivationKey)();
WXFFI_EXPORT(int, expGridActivationMouse)();
WXFFI_EXPORT(int, expGridActivationIgnore)();
WXFFI_EXPORT(int, expGridActivationChange)();
WXFFI_EXPORT(int, expGridActivationShowEditor)();

// wxHelpSearchMode values (wx/helpbase.h:26-30), the `mode` argument of
// wxHelpController_KeywordSearch. The enum sits behind `#if wxUSE_HELP`, so it is exported
// from src/kwx_defs.cpp instead of generated; the declarations live here because this is the
// header the constant table scans for WXFFI_EXPORT entries.
WXFFI_EXPORT(int, expwxHELP_SEARCH_INDEX)();
WXFFI_EXPORT(int, expwxHELP_SEARCH_ALL)();

// ---------------------------------------------------------------------------
// System information
// ---------------------------------------------------------------------------

TClass(wxString) wxGetOsDescription();
int wxGetOsVersion(TIntOut major, TIntOut minor, TIntOut micro);
TBool wxCheckOsVersion(int major, int minor, int micro);
TBool wxIsPlatformLittleEndian();
TBool wxIsPlatform64Bit();
TClass(wxString) wxGetCpuArchitectureName();
TClass(wxString) wxGetNativeCpuArchitectureName();
TClass(wxString) wxNow();
TClass(wxString) wxGetInstallPrefix();
TClass(wxString) wxGetDataDir();
TInt64 wxGetFreeMemory();
TBool wxHandleFatalExceptions(TBool doit);

// ---------------------------------------------------------------------------
// GUI and system helpers
// ---------------------------------------------------------------------------

TBool wxGetKeyState(int key);
TBool wxSetDetectableAutoRepeat(TBool flag);
void wxGetMousePosition(TPointOut(x, y));
void wxInfoMessageBox(TClass(wxWindow) parent);
void wxRegisterId(int id);
int wxGetCurrentId();
int wxNewId();
int wxHexToDec(TClass(wxString) buf);
TClass(wxString) wxDecToHex(int dec);
void wxSecureZeroMemory(void* data, unsigned count);

// ---------------------------------------------------------------------------
// Environment variables
// ---------------------------------------------------------------------------

TBool wxGetEnv(TClass(wxString) var, TClass(wxString) value);
// wxGetEnv()'s wxString* value out-parameter cannot be handed back through the flat ABI:
// every binding marshals a TClass(wxString) parameter as an input string.  This returns the
// variable's value as a newly allocated wxString (the caller owns it), or NULL when the
// variable is not set, so each port reads the environment with one call and one return value.
TClass(wxString) wxGetEnvValue(TClass(wxString) var);
TBool wxSetEnv(TClass(wxString) var, TClass(wxString) value);
TBool wxUnsetEnv(TClass(wxString) var);
TBool wxGetEnvMap(TClass(wxArrayString) env_map);

// ---------------------------------------------------------------------------
// User, network and disk information
// ---------------------------------------------------------------------------

TClass(wxString) wxGetEmailAddress();
TClass(wxString) wxGetHostName();
TClass(wxString) wxGetFullHostName();
TClass(wxString) wxGetUserId();
TClass(wxString) wxGetUserName();
TClass(wxString) wxGetHomeDir();
TClass(wxString) wxGetUserHome(TClass(wxString) user);
TBool wxGetDiskSpace(TClass(wxString) path, TInt64Out total_bytes, TInt64Out free_bytes);

// ---------------------------------------------------------------------------
// Process management
// ---------------------------------------------------------------------------

long wxExecute(TClass(wxString) command, int flags, TClass(wxProcess) process,
               TClass(wxExecuteEnv) execute_env);
long wxExecuteWithOutput(TClass(wxString) command, TClass(wxArrayString) output, int flags,
                         TClass(wxExecuteEnv) execute_env);
long wxExecuteWithOutputAndError(TClass(wxString) command, TClass(wxArrayString) output,
                                 TClass(wxArrayString) errors, int flags,
                                 TClass(wxExecuteEnv) execute_env);
long wxExecuteArgv(TArrayString(n, argv), int flags, TClass(wxProcess) process,
                   TClass(wxExecuteEnv) execute_env);
TBool wxExecuteDDE(TClass(wxString) server, TClass(wxString) topic, TClass(wxString) command);
TBool wxShutdown(int flags);
int wxKill(long pid, int sig, TIntOut rc, int flags);
TBool wxShell(TClass(wxString) command);
TBool wxShellWithOutput(TClass(wxString) command, TClass(wxArrayString) output);
void wxSleep(int seconds);
void wxMilliSleep(unsigned long milliseconds);
void wxMicroSleep(unsigned long microseconds);
unsigned long wxGetProcessId();

// ---------------------------------------------------------------------------
// GUI helpers
// ---------------------------------------------------------------------------

TBool wxLaunchDefaultBrowser(TClass(wxString) url, int flags);
TBool wxLaunchDefaultApplication(TClass(wxString) path, int flags);
TClass(wxString) wxStripMenuCodes(TClass(wxString) text, int flags);
int wxFindMenuItemId(TClass(wxFrame) frame, TClass(wxString) menu_string,
                     TClass(wxString) item_string);
TClass(wxWindow) wxGenericFindWindowAtPoint(int x, int y);
TClass(wxWindow) wxFindWindowAtPoint(int x, int y);
TClass(wxWindow) wxFindWindowByLabel(TClass(wxString) title, TClass(wxWindow) parent);
TClass(wxWindow) wxFindWindowByName(TClass(wxString) name, TClass(wxWindow) parent);
TBool wxSafeYield(TClass(wxWindow) window, TBool only_if_needed);
void wxEnableTopLevelWindows(TBool enable);
TBool wxCheckForInterrupt(TClass(wxWindow) window);
void wxFlushEvents();
TBool wxYield();
TBool wxYieldIfNeeded();
TBool wxMSWIsOnSecureScreen();

// ---------------------------------------------------------------------------
// File selectors and stock items (wxFunctions surface)
// ---------------------------------------------------------------------------

TClass(wxString)
    wxFileSelector(TClass(wxString) message, TClass(wxString) default_path,
                   TClass(wxString) default_filename, TClass(wxString) default_extension,
                   TClass(wxString) wildcard, int flags, TClass(wxWindow) parent, int x, int y);
TClass(wxString)
    wxFileSelectorEx(TClass(wxString) message, TClass(wxString) default_path,
                     TClass(wxString) default_filename, TIntInOut index_default_extension,
                     TClass(wxString) wildcard, int flags, TClass(wxWindow) parent, int x, int y);
TClass(wxString) wxLoadFileSelector(TClass(wxString) what, TClass(wxString) extension,
                                    TClass(wxString) default_name, TClass(wxWindow) parent);
TClass(wxString) wxSaveFileSelector(TClass(wxString) what, TClass(wxString) extension,
                                    TClass(wxString) default_name, TClass(wxWindow) parent);
TBool wxIsStockID(int id);
TBool wxIsStockLabel(int id, TClass(wxString) label);
TClass(wxString) wxGetStockLabel(int id, long flags);
TClassOwned(wxAcceleratorEntry) wxGetStockAccelerator(int id);
TClass(wxString) wxGetStockHelpString(int id, int client);

// ---------------------------------------------------------------------------
// Persistence (wx/persist.h). RegisterAndRestore is a template, so each
// concrete control type gets its own C entry point; `NoName` omits the name
// argument. Implementations live in src/kwx_extra.cpp.
// ---------------------------------------------------------------------------

TBool wxPersistentRegisterAndRestore(TClass(wxFrame) frame, TClass(wxString) name);
TBool wxPersistentRegisterAndRestoreNoName(TClass(wxFrame) frame);
TBool wxPersistentRegisterAndRestoreTreebook(TClass(wxTreebook) book, TClass(wxString) name);
TBool wxPersistentRegisterAndRestoreTreebookNoName(TClass(wxTreebook) book);

WXFFI_EXPORT(int, expRIBBON_BAR_DEFAULT_STYLE)();
WXFFI_EXPORT(int, expRIBBON_BAR_FOLDBAR_STYLE)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_PAGE_LABELS)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_PAGE_ICONS)();
WXFFI_EXPORT(int, expRIBBON_BAR_FLOW_HORIZONTAL)();
WXFFI_EXPORT(int, expRIBBON_BAR_FLOW_VERTICAL)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_PANEL_EXT_BUTTONS)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_PANEL_MINIMISE_BUTTONS)();
WXFFI_EXPORT(int, expRIBBON_BAR_ALWAYS_SHOW_TABS)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_TOGGLE_BUTTON)();
WXFFI_EXPORT(int, expRIBBON_BAR_SHOW_HELP_BUTTON)();
// wxRibbonDisplayMode (wx/ribbon/bar.h:57) -- the argument wxRibbonBar_ShowPanels takes.
// Declared here because the generated corpus only covers the surface-gen class list.
WXFFI_EXPORT(int, expRIBBON_BAR_PINNED)();
WXFFI_EXPORT(int, expRIBBON_BAR_MINIMIZED)();
WXFFI_EXPORT(int, expRIBBON_BAR_EXPANDED)();
// Backstage enum classes (wx/ribbon/backstagecontrols.h:32,39; backstage.h:37). `enum class`
// values carry no generated constant, so a port had to hardcode 0/1/2 and 0/1.
WXFFI_EXPORT(int, expwxBACKSTAGE_BUTTON_TILE)();
WXFFI_EXPORT(int, expwxBACKSTAGE_BUTTON_WIDE)();
WXFFI_EXPORT(int, expwxBACKSTAGE_BUTTON_CARD)();
WXFFI_EXPORT(int, expwxBACKSTAGE_HEADING_TITLE)();
WXFFI_EXPORT(int, expwxBACKSTAGE_HEADING_SECTION)();
WXFFI_EXPORT(int, expwxBACKSTAGE_HIGHLIGHT_FLAT)();
WXFFI_EXPORT(int, expwxBACKSTAGE_HIGHLIGHT_GLOSSY)();
WXFFI_EXPORT(int, expRIBBON_PANEL_DEFAULT_STYLE)();
WXFFI_EXPORT(int, expRIBBON_PANEL_NO_AUTO_MINIMISE)();
WXFFI_EXPORT(int, expRIBBON_PANEL_EXT_BUTTON)();
WXFFI_EXPORT(int, expRIBBON_PANEL_MINIMISE_BUTTON)();
WXFFI_EXPORT(int, expRIBBON_PANEL_STRETCH)();
WXFFI_EXPORT(int, expRIBBON_PANEL_FLEXIBLE)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTON_NORMAL)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTON_DROPDOWN)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTON_HYBRID)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTON_TOGGLE)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTONBAR_BUTTON_SMALL)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTONBAR_BUTTON_MEDIUM)();
WXFFI_EXPORT(int, expwxRIBBON_BUTTONBAR_BUTTON_LARGE)();
WXFFI_EXPORT(int, expwxRIBBON_GALLERY_BUTTON_NORMAL)();
WXFFI_EXPORT(int, expwxRIBBON_GALLERY_BUTTON_HOVERED)();
WXFFI_EXPORT(int, expwxRIBBON_GALLERY_BUTTON_ACTIVE)();
WXFFI_EXPORT(int, expwxRIBBON_GALLERY_BUTTON_DISABLED)();

// wxAnimationType values (wx/animate.h)
WXFFI_EXPORT(int, expwxANIMATION_TYPE_INVALID)();
WXFFI_EXPORT(int, expwxANIMATION_TYPE_GIF)();
WXFFI_EXPORT(int, expwxANIMATION_TYPE_ANI)();
WXFFI_EXPORT(int, expwxANIMATION_TYPE_WEBP)();
WXFFI_EXPORT(int, expwxANIMATION_TYPE_ANY)();

// Control style / enumeration constants whose exported accessors use the legacy `exp`
// spelling (wx/collpane.h, wx/propgrid/manager.h, wx/treelist.h, wx/webview.h).
WXFFI_EXPORT(int, expCP_DEFAULT_STYLE)();
WXFFI_EXPORT(int, expCP_NO_TLW_RESIZE)();
WXFFI_EXPORT(int, expPGMAN_DEFAULT_STYLE)();
WXFFI_EXPORT(int, expTL_SINGLE)();
WXFFI_EXPORT(int, expTL_NO_HEADER)();
WXFFI_EXPORT(int, expWEBVIEW_NAV_ACTION_NONE)();
WXFFI_EXPORT(int, expWEBVIEW_NAV_ACTION_OTHER)();
WXFFI_EXPORT(int, expWEBVIEW_RELOAD_DEFAULT)();
WXFFI_EXPORT(int, expWEBVIEW_RELOAD_NO_CACHE)();

// wxTimePickerCtrl default style (wx/timectrl.h).  wxTP_DEFAULT is an enumerator declared
// inside `#if wxUSE_TIMEPICKCTRL`, so surface-gen cannot emit it; the accessor is hand-written
// so a binding can name the mandatory style argument instead of passing the literal 0.
WXFFI_EXPORT(int, expwxTP_DEFAULT)();

// wxPopupWindow style flag (wx/popupwin.h:23).  Popup samples OR it with
// wxBORDER_NONE so the controls inside the popup receive mouse input.
WXFFI_EXPORT(int, expPU_CONTAINS_CONTROLS)();

// wxLogLevelValues enumerators (wx/log.h:98-111).  A DoLogRecord / DoLogTextAtLevel
// hook receives the record's level as an int, so these values must be reachable to
// tell a trace record from a message.  Exported by hand (`exp` + the surface name,
// like expTab_Stop) because wxLog is declared in include/kwx_classes.h instead of
// being generated, so `surface-gen` never reads wx/log.h and never emits them.
WXFFI_EXPORT(int, expLOG_FatalError)();
WXFFI_EXPORT(int, expLOG_Error)();
WXFFI_EXPORT(int, expLOG_Warning)();
WXFFI_EXPORT(int, expLOG_Message)();
WXFFI_EXPORT(int, expLOG_Status)();
WXFFI_EXPORT(int, expLOG_Info)();
WXFFI_EXPORT(int, expLOG_Debug)();
WXFFI_EXPORT(int, expLOG_Trace)();
WXFFI_EXPORT(int, expLOG_Progress)();
WXFFI_EXPORT(int, expLOG_User)();
WXFFI_EXPORT(int, expLOG_Max)();

// Legacy wxLog free functions (Phase 13); implementations live in src/kwx_extra.cpp.
void LogError(TClass(wxString) message);
void LogFatalError(TClass(wxString) message);
void LogWarning(TClass(wxString) message);
void LogMessage(TClass(wxString) message);
void LogInfo(TClass(wxString) message);
void LogVerbose(TClass(wxString) message);
void LogStatus(TClass(wxString) message);
// wxLogStatus(frame, ...): routes the message to frame's status bar instead of the
// application's top window.
void LogStatusWindow(TClass(wxFrame) frame, TClass(wxString) message);
void LogSysError(TClass(wxString) message);
void LogDebug(TClass(wxString) message);
void LogTrace(TClass(wxString) mask, TClass(wxString) message);

// ---------------------------------------------------------------------------
// Leaf free functions (Phase 2: .private/port/fix_worklist.json)
//
// Implementations live in src/wx_utils.cpp. Pointer arguments are opaque, so a
// wxObject*/wxClassInfo* pair crosses the boundary as two TClass slots; strings
// are handed over as TClass(wxString) and values returned by wx are copied into
// a caller-owned TClass(wxString).
// ---------------------------------------------------------------------------

void* wxCheckDynamicCast(TClass(wxObject) obj, TClass(wxClassInfo) class_info);
void* wxCheckCast(TClass(wxObject) obj, TClass(wxClassInfo) class_info);
// wxDynamicCast(obj, TYPE) as a callable: resolves the class by name and returns obj when
// it is an instance of it, else null.  The C++ macro has no C form, and a binding cannot
// build the wxClassInfo* the check above needs from a type name.
TClass(wxObject) wxDynamicCast(TClass(wxObject) obj, TString class_name);
void* wxGetApp();
void wxInitAllImageHandlers();
void wxUnusedVar(void* value);
int wxGetSingleChoiceIndex(TClass(wxString) message, TClass(wxString) caption,
                           TArrayString(count, choices), TClass(wxWindow) parent);
// wxGetSingleChoiceIndex() with a wxArrayString of choices and every remaining
// argument at its C++ default.  wxGetSingleChoiceIndexEx takes the ten-argument
// form; this is the four-argument one the wxWidgets sample uses.
int wxGetSingleChoiceIndexArray(TClass(wxString) message, TClass(wxString) caption,
                                TClass(wxArrayString) choices, TClass(wxWindow) parent);
int wxGetSingleChoiceIndexEx(TClass(wxString) message, TClass(wxString) caption, int n,
                             TClass(wxArrayString) choices, TClass(wxWindow) parent, int x, int y,
                             TBool centre, int width, int height, int initialSelection);
void wxBeginBusyCursor();
void wxEndBusyCursor();
TClass(wxString) wxJoin(TClass(wxArrayString) array, int separator);
int wxAtoi(TClass(wxString) str);
TClassOwned(wxSize) wxGetDisplaySize();
TClass(wxWindow) wxGetTopLevelParent(TClass(wxWindow) window);
TBool wxIsprint(int character);
int wxRound(double value);
void wxWakeUpIdle();
void wxBell();
double wxDegToRad(double degrees);
// Reads one record into `buffer`, which the caller owns and which must hold at least `size`
// bytes: an output buffer, so it is declared TStringOut and not TString.  `size` is the
// capacity including the terminator, exactly like fgets().  Returns `buffer` (borrowed -- the
// callee does not allocate it and the caller must not free the result) or null at end of
// file.  `stream` is a FILE* from kwxStdin()/kwxStdout()/kwxStderr() (include/kwx_console.h).
TString wxFgets(TStringOut buffer, int size, void* stream);
// fputs() equivalent for a wx stream handle: writes `str` with no added newline and
// returns a non-negative value on success.  `stream` is a FILE* from kwxStdin/
// kwxStdout/kwxStderr (include/kwx_console.h) or from wxFgets's stream argument.
int wxFputs(TClass(wxString) str, void* stream);
TClass(wxString) wxGetCwd();
TBool wxIsMainThread();
int wxNewEventType();
void wxQueueEvent(TClass(wxEvtHandler) dest, TClass(wxEvent) event);
void wxSetCursor(TClass(wxCursor) cursors);
TClassOwned(wxArrayString) wxSplit(TClass(wxString) str, int separator);
int wxStrcmp(TClass(wxString) first, TClass(wxString) second);
void wxSwap(void* first, void* second, size_t size);
void* wxUIntToPtr(size_t value);
void* wxCreateFileTipProvider(TClass(wxString) filename, int current_tip);
TClass(wxString) wxDirSelector(TClass(wxString) message, TClass(wxString) default_path, long style,
                               int x, int y, TClass(wxWindow) parent);
TBool wxFileExists(TClass(wxString) filename);
TClass(wxWindow) wxFindFocusDescendant(TClass(wxWindow) ancestor);
int wxGetBatteryState();
TClassOwned(wxRect) wxGetClientDisplayRect();
long wxGetLocalTime();
int wxGetPowerType();
int wxGetSelectedChoices(void* selections, TArrayString(count, choices), TClass(wxString) message,
                         TClass(wxString) caption, TClass(wxWindow) parent);
int wxGetSelectedChoicesEx(void* selections, TClass(wxString) message, TClass(wxString) caption,
                           int n, TClass(wxArrayString) choices, TClass(wxWindow) parent, int x,
                           int y, TBool centre, int width, int height);
TClass(wxString) wxGetSingleChoice(TClass(wxString) message, TClass(wxString) caption,
                                   TArrayString(count, choices), TClass(wxWindow) parent);
void* wxGetSingleChoiceData(TClass(wxString) message, TClass(wxString) caption,
                            TArrayString(count, choices), void* client_data,
                            TClass(wxWindow) parent);
void* wxGetSingleChoiceDataEx(TClass(wxString) message, TClass(wxString) caption, int n,
                              TClass(wxArrayString) choices, void* client_data,
                              TClass(wxWindow) parent, int x, int y, TBool centre, int width,
                              int height, int initialSelection);
TClass(wxString) wxGetTranslation(TClass(wxString) str);
// The two remaining global wxGetTranslation() overloads: the context form (wxGETTEXT_IN_CONTEXT)
// and the plural form (wxPLURAL / wxGETTEXT_IN_CONTEXT_PLURAL).  `str1` is the singular msgid,
// `str2` the plural one and `n` the count; both fall back to str1/str2 when no catalog answers.
// Like wxGetTranslation(str) above, the result is a caller-owned copy.
TClass(wxString) wxGetTranslationInContext(TClass(wxString) str, TClass(wxString) domain,
                                           TClass(wxString) context);
TClass(wxString) wxGetTranslationPlural(TClass(wxString) str1, TClass(wxString) str2, int n,
                                        TClass(wxString) domain, TClass(wxString) context);
// The C runtime's current LC_ALL name -- setlocale(LC_ALL, nullptr) -- as a caller-owned
// UTF-8 copy (release it with wxCFree).  The C++ internat sample prints it next to the UI
// locale name; a process that never called setlocale() answers "C".  Never null.
TString kwxGetCLocaleName();
TClass(wxString) wxGetZlibVersionInfo();
void* wxGet_wxConvLibc();
void* wxGet_wxConvLocal();
void* wxGet_wxConvUTF8();
TBool wxIsalnum(int character);
TBool wxIsdigit(int character);
TBool wxIslower(int character);
// wxFloatingPointValidator<T> is a template, so it is created by a factory and then
// addressed as an opaque wxValidator handle. The two-argument factory mirrors the
// (value, style) constructor and uses the maximal precision for wxDouble;
// WithPrecision mirrors (precision, value, style), i.e. the number of digits kept
// after the decimal point. `value` is the address of a caller-owned scalar: the
// validator retains that pointer and reads and writes it from TransferToWindow and
// TransferFromWindow, so the pointee must outlive the validator.
//
// TClassOwned is load-bearing here, not decoration: wxWindowBase::SetValidator
// clones the validator it is handed (src/common/wincmn.cpp:1944), so the object
// returned here is never the object the window owns. Attach it with
// wxWindow_SetValidator, then release this original with wxValidator_Delete; a
// borrowed return would make a binding's Delete() a no-op and leak one validator
// per dialog open. The double accessors below accept only a pointer returned by one of
// these two factories; the Float_* accessors take a pointer from
// wxFloatingPointValidatorFloat_Create.
TClassOwned(wxValidator) wxMakeFloatingPointValidator(TDoubleInOut value, int style);
TClassOwned(wxValidator)
    wxMakeFloatingPointValidatorWithPrecision(int precision, TDoubleInOut value, int style);
void wxFloatingPointValidator_SetPrecision(void* validator, int precision);
void wxFloatingPointValidator_SetFactor(void* validator, double factor);
void wxFloatingPointValidator_SetStyle(void* validator, int style);
void wxFloatingPointValidator_SetMin(void* validator, double min);
double wxFloatingPointValidator_GetMin(void* validator);
void wxFloatingPointValidator_SetMax(void* validator, double max);
double wxFloatingPointValidator_GetMax(void* validator);
void wxFloatingPointValidator_SetRange(void* validator, double min, double max);
// wxFloatingPointValidator<float> — the float instantiation of the same template. `value` is
// the address of a caller-owned float that the validator reads and writes; the accessors are
// separate from the double ones because a float handle must not be cast to
// wxFloatingPointValidator<double>. Like the double factory, the return is caller-owned and
// has to be released with wxValidator_Delete once the window took its clone.
TClassOwned(wxValidator) wxFloatingPointValidatorFloat_Create(float* value, int style);
void wxFloatingPointValidatorFloat_SetPrecision(void* validator, int precision);
void wxFloatingPointValidatorFloat_SetFactor(void* validator, double factor);
void wxMutexGuiEnter();
void wxMutexGuiLeave();
TBool wxPlatformIs(int platform);
void* wxPointRefFromVariant(TClass(wxVariant) variant);
void wxPostEvent(TClass(wxEvtHandler) dest, TClass(wxEvent) event);
size_t wxPtrToUInt(void* pointer);
int wxPuts(TClass(wxString) str);
TBool wxRemoveFile(TClass(wxString) file);
TBool wxRenameFile(TClass(wxString) old_path, TClass(wxString) new_path, TBool overwrite);
TBool wxShowTip(TClass(wxWindow) parent, void* tip_provider);
void* wxSizeRefFromVariant(TClass(wxVariant) variant);
TString wxStrdup(TClass(wxString) str);
// strlen() for a UTF-8 C string; returns 0 for null.
size_t wxStrlen(TString str);
double wxStrtod(TClass(wxString) nptr);
long wxStrtol(TClass(wxString) nptr, int base);
