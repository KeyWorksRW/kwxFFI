#pragma once

// Ribbon event classes, the ribbon art provider and control base class, the AUI floating
// frame and MDI client window, and the WebView scheme handler.
//
// kwxgen merges repeated TClassDef/TClassDefExtend blocks by class name, so the blocks here
// extend the wxRibbonBar/wxAui*/wxWebView blocks in kwx_classes.h rather than replacing them.

// Tool and item handles that appear in the ribbon signatures below but have no wrapper
// block of their own.
// clang-format off
TClassDef(wxRibbonButtonBarButtonBase)
TClassDef(wxRibbonGalleryItem)
TClassDef(wxRibbonToolBarToolBase)

// wxRibbonBarEvent

TClassDefExtend(wxRibbonBarEvent, wxNotifyEvent) TClass(wxRibbonPage)
    wxRibbonBarEvent_GetPage(TSelf(wxRibbonBarEvent) pObject);
// clang-format on
void wxRibbonBarEvent_SetPage(TSelf(wxRibbonBarEvent) pObject, TClass(wxRibbonPage) page);

// wxRibbonButtonBarEvent

TClassDefExtend(wxRibbonButtonBarEvent, wxCommandEvent) TClass(wxRibbonButtonBar)
    wxRibbonButtonBarEvent_GetBar(TSelf(wxRibbonButtonBarEvent) pObject);
TClass(wxRibbonButtonBarButtonBase)
    wxRibbonButtonBarEvent_GetButton(TSelf(wxRibbonButtonBarEvent) pObject);
TBool wxRibbonButtonBarEvent_PopupMenu(TSelf(wxRibbonButtonBarEvent) pObject, TClass(wxMenu) menu);
void wxRibbonButtonBarEvent_SetBar(TSelf(wxRibbonButtonBarEvent) pObject,
                                   TClass(wxRibbonButtonBar) bar);
void wxRibbonButtonBarEvent_SetButton(TSelf(wxRibbonButtonBarEvent) pObject,
                                      TClass(wxRibbonButtonBarButtonBase) button);

// wxRibbonGalleryEvent

TClassDefExtend(wxRibbonGalleryEvent, wxCommandEvent) TClass(wxRibbonGallery)
    wxRibbonGalleryEvent_GetGallery(TSelf(wxRibbonGalleryEvent) pObject);
TClass(wxRibbonGalleryItem)
    wxRibbonGalleryEvent_GetGalleryItem(TSelf(wxRibbonGalleryEvent) pObject);
void wxRibbonGalleryEvent_SetGallery(TSelf(wxRibbonGalleryEvent) pObject,
                                     TClass(wxRibbonGallery) gallery);
void wxRibbonGalleryEvent_SetGalleryItem(TSelf(wxRibbonGalleryEvent) pObject,
                                         TClass(wxRibbonGalleryItem) item);

// wxRibbonPanelEvent

TClassDefExtend(wxRibbonPanelEvent, wxCommandEvent) TClass(wxRibbonPanel)
    wxRibbonPanelEvent_GetPanel(TSelf(wxRibbonPanelEvent) pObject);
void wxRibbonPanelEvent_SetPanel(TSelf(wxRibbonPanelEvent) pObject, TClass(wxRibbonPanel) panel);

// wxRibbonToolBarEvent

TClassDefExtend(wxRibbonToolBarEvent, wxCommandEvent) TClass(wxRibbonToolBar)
    wxRibbonToolBarEvent_GetBar(TSelf(wxRibbonToolBarEvent) pObject);
TBool wxRibbonToolBarEvent_PopupMenu(TSelf(wxRibbonToolBarEvent) pObject, TClass(wxMenu) menu);
void wxRibbonToolBarEvent_SetBar(TSelf(wxRibbonToolBarEvent) pObject, TClass(wxRibbonToolBar) bar);

// wxRibbonArtProvider

TClassDef(wxRibbonArtProvider) TClass(wxRibbonArtProvider)
    wxRibbonArtProvider_Clone(TSelf(wxRibbonArtProvider) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxColour) wxRibbonArtProvider_GetColor(TSelf(wxRibbonArtProvider) pObject, int id);
void wxRibbonArtProvider_GetColourScheme(TSelf(wxRibbonArtProvider) pObject, void* primary,
                                         void* secondary, void* tertiary);
void wxRibbonArtProvider_SetColor(TSelf(wxRibbonArtProvider) pObject, int id,
                                  TClass(wxColour) color);
void wxRibbonArtProvider_SetColourScheme(TSelf(wxRibbonArtProvider) pObject,
                                         TClass(wxColour) primary, TClass(wxColour) secondary,
                                         TClass(wxColour) tertiary);
void wxRibbonArtProvider_Delete(TSelf(wxRibbonArtProvider) pObject);
TClassOwned(wxColour) wxRibbonArtProvider_GetColour(TSelf(wxRibbonArtProvider) pObject, int id);
TClassOwned(wxFont) wxRibbonArtProvider_GetFont(TSelf(wxRibbonArtProvider) pObject, int id);
void wxRibbonArtProvider_SetColour(TSelf(wxRibbonArtProvider) pObject, int id,
                                   TClass(wxColour) colour);
void wxRibbonArtProvider_SetFont(TSelf(wxRibbonArtProvider) pObject, int id, TClass(wxFont) font);

// wxRibbonControl

TClassDefExtend(wxRibbonControl, wxControl) TClass(wxRibbonArtProvider)
    wxRibbonControl_GetArtProvider(TSelf(wxRibbonControl) pObject);
void wxRibbonControl_SetArtProvider(TSelf(wxRibbonControl) pObject,
                                    TClass(wxRibbonArtProvider) art);
void wxRibbonControl_DismissKeyTips(TSelf(wxRibbonControl) pObject);
TClass(wxRibbonBar) wxRibbonControl_GetAncestorRibbonBar(TSelf(wxRibbonControl) pObject);
TClassOwned(wxSize)
    wxRibbonControl_GetBestSizeForParentSize(TSelf(wxRibbonControl) pObject, TSize(width, height));
TClassOwned(wxSize)
    wxRibbonControl_GetNextLargerSize(TSelf(wxRibbonControl) pObject, int direction);
TClassOwned(wxSize) wxRibbonControl_GetNextLargerSize_Relative(TSelf(wxRibbonControl) pObject,
                                                               int direction, TSize(width, height));
TClassOwned(wxSize)
    wxRibbonControl_GetNextSmallerSize(TSelf(wxRibbonControl) pObject, int direction);
TClassOwned(wxSize)
    wxRibbonControl_GetNextSmallerSize_Relative(TSelf(wxRibbonControl) pObject, int direction,
                                                TSize(width, height));
TBool wxRibbonControl_IsSizingContinuous(TSelf(wxRibbonControl) pObject);
TBool wxRibbonControl_Realize(TSelf(wxRibbonControl) pObject);
TBool wxRibbonControl_Realise(TSelf(wxRibbonControl) pObject);

// wxAuiFloatingFrame

TClassDefExtend(wxAuiFloatingFrame, wxFrame) TClass(wxAuiFloatingFrame)
    wxAuiFloatingFrame_Create(TClass(wxWindow) parent, TClass(wxAuiManager) ownerMgr,
                              TClass(wxAuiPaneInfo) pane, int id, int style);
void wxAuiFloatingFrame_Delete(TSelf(wxAuiFloatingFrame) pObject);
TClass(wxAuiManager) wxAuiFloatingFrame_GetOwnerManager(TSelf(wxAuiFloatingFrame) pObject);

// wxAuiMDIClientWindow

TClassDefExtend(wxAuiMDIClientWindow, wxAuiNotebook) TClass(wxAuiMDIChildFrame)
    wxAuiMDIClientWindow_GetActiveChild(TSelf(wxAuiMDIClientWindow) pObject);
TBool wxAuiMDIClientWindow_CreateClient(TSelf(wxAuiMDIClientWindow) pObject,
                                        TClass(wxAuiMDIParentFrame) parent, int style);
void wxAuiMDIClientWindow_Delete(TSelf(wxAuiMDIClientWindow) pObject);
void wxAuiMDIClientWindow_SetActiveChild(TSelf(wxAuiMDIClientWindow) pObject,
                                         TClass(wxAuiMDIChildFrame) child);
int wxAuiMDIClientWindow_SetSelection(TSelf(wxAuiMDIClientWindow) pObject, size_t page);

// wxWebViewHandler

TClassDef(wxWebViewHandler) TClass(wxWebViewHandler)
    wxWebViewHandler_Create(TClass(wxString) scheme);
void wxWebViewHandler_Delete(TSelf(wxWebViewHandler) pObject);
TClass(wxFSFile) wxWebViewHandler_GetFile(TSelf(wxWebViewHandler) pObject, TClass(wxString) uri);
TClass(wxString) wxWebViewHandler_GetName(TSelf(wxWebViewHandler) pObject);

// wxWebView handler registration (extends the wxWebView block in kwx_classes.h).
// The handler is owned by the web view after registration, matching the wxWidgets contract.

TClassDefExtend(wxWebView, wxControl) void wxWebView_RegisterHandler(TSelf(wxWebView) pObject,
                                                                     TClass(wxWebViewHandler)
                                                                         handler);

// ---------------------------------------------------------------------------
// W3 ribbon family (round 7) — the remaining public members of the six ribbon
// controls, the art-provider metric surface and the XRC ribbon handler.
// The keyboard-navigation virtuals are wxRibbonControl's, overridden by the
// controls that hold focusable items (wxRibbonButtonBar, wxRibbonGallery,
// wxRibbonPanel, wxRibbonToolBar); wxRibbonPage inherits the base defaults.
// ---------------------------------------------------------------------------
TClassDefExtend(wxRibbonBar, wxRibbonControl) TBool
    wxRibbonBar_AreKeyTipsShown(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_ShowKeyTips(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_HideKeyTips(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_SetKeyTipsTriggerKey(TSelf(wxRibbonBar) pObject, int key_code, int modifiers);
void wxRibbonBar_AddKeyTipsTriggerKey(TSelf(wxRibbonBar) pObject, int key_code, int modifiers);
void wxRibbonBar_ClearKeyTipsTriggerKeys(TSelf(wxRibbonBar) pObject);
int wxRibbonBar_GetDisplayMode(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_HidePanels(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_IsPageShown(TSelf(wxRibbonBar) pObject, size_t page);
TBool wxRibbonBar_IsPageHighlighted(TSelf(wxRibbonBar) pObject, size_t page);
void wxRibbonBar_RemovePageHighlight(TSelf(wxRibbonBar) pObject, size_t page);
// Additive alias for the existing wxRibbonBar_SetActivePage_ByIndex: kwxgen's inventory pairs an
// export with a declaration only when the suffix starts in upper case, so this spelling is what
// makes the size_t overload visible as wrapped. Both export names stay; neither signature moves.
TBool wxRibbonBar_SetActivePageIndex(TSelf(wxRibbonBar) pObject, size_t page);
void wxRibbonBar_ShowBackstage(TSelf(wxRibbonBar) pObject, TBool show);
TBool wxRibbonBar_IsBackstageShown(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_StyleBackstageTab(TSelf(wxRibbonBar) pObject, TBool style);
TBool wxRibbonBar_IsBackstageTabStyled(TSelf(wxRibbonBar) pObject);
TClassOwned(wxColour) wxRibbonBar_GetBackstageTabColour(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_UpdateBackstageColours(TSelf(wxRibbonBar) pObject);
TClass(wxRibbonPage) wxRibbonBar_GetBackstagePage(TSelf(wxRibbonBar) pObject);
// Both parameters of SetBackstage and the page of SetBackstagePage are modelled classes, so the
// pointers cross as TClass handles even though the inventory's C-shape heuristic calls a
// pointer-to-class parameter non-portable.
void wxRibbonBar_SetBackstagePage(TSelf(wxRibbonBar) pObject, TClass(wxRibbonPage) page);
void wxRibbonBar_SetBackstage(TSelf(wxRibbonBar) pObject, TClass(wxBackstage) backstage,
                              TClass(wxWindow) content);
TBool wxRibbonBar_IsToggleButtonHovered(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_IsHelpButtonHovered(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_IsTabRowFocused(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_HideIfExpanded(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_HasFocusableItems(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_FocusFirstItem(TSelf(wxRibbonBar) pObject);
TBool wxRibbonBar_FocusLastItem(TSelf(wxRibbonBar) pObject);
void wxRibbonBar_ClearFocusedItem(TSelf(wxRibbonBar) pObject);

TClassDefExtend(wxRibbonPage, wxRibbonControl) TClassOwned(wxBitmap)
    wxRibbonPage_GetIcon(TSelf(wxRibbonPage) pObject);
TClassOwned(wxBitmapBundle) wxRibbonPage_GetIconBundle(TSelf(wxRibbonPage) pObject);
int wxRibbonPage_GetMajorAxis(TSelf(wxRibbonPage) pObject);
TBool wxRibbonPage_ScrollSections(TSelf(wxRibbonPage) pObject, int sections);
void wxRibbonPage_HideIfExpanded(TSelf(wxRibbonPage) pObject);
TBool wxRibbonPage_HasFocusableItems(TSelf(wxRibbonPage) pObject);
TBool wxRibbonPage_FocusFirstItem(TSelf(wxRibbonPage) pObject);
TBool wxRibbonPage_FocusLastItem(TSelf(wxRibbonPage) pObject);
void wxRibbonPage_ClearFocusedItem(TSelf(wxRibbonPage) pObject);

TClassDefExtend(wxRibbonPanel, wxRibbonControl) TClass(wxRibbonPanel)
    wxRibbonPanel_GetExpandedDummy(TSelf(wxRibbonPanel) pObject);
TClass(wxRibbonPanel) wxRibbonPanel_GetExpandedPanel(TSelf(wxRibbonPanel) pObject);
long wxRibbonPanel_GetFlags(TSelf(wxRibbonPanel) pObject);
void wxRibbonPanel_HideIfExpanded(TSelf(wxRibbonPanel) pObject);
TBool wxRibbonPanel_HasExtButton(TSelf(wxRibbonPanel) pObject);
void wxRibbonPanel_SetKeyTip(TSelf(wxRibbonPanel) pObject, TClass(wxString) keytip);
TString wxRibbonPanel_GetKeyTip(TSelf(wxRibbonPanel) pObject);
TString wxRibbonPanel_GetExtButtonKeyTip(TSelf(wxRibbonPanel) pObject);
void wxRibbonPanel_GetExtButtonRect(TSelf(wxRibbonPanel) pObject, TRectOut(x, y, width, height));
TClassOwned(wxBitmap) wxRibbonPanel_GetMinimisedIcon(TSelf(wxRibbonPanel) pObject);
TClassOwned(wxBitmapBundle) wxRibbonPanel_GetMinimisedIconBundle(TSelf(wxRibbonPanel) pObject);
TBool wxRibbonPanel_HasFocusableItems(TSelf(wxRibbonPanel) pObject);
TBool wxRibbonPanel_FocusFirstItem(TSelf(wxRibbonPanel) pObject);
TBool wxRibbonPanel_FocusLastItem(TSelf(wxRibbonPanel) pObject);
void wxRibbonPanel_ClearFocusedItem(TSelf(wxRibbonPanel) pObject);
void wxRibbonPanel_ActivateFocusedItem(TSelf(wxRibbonPanel) pObject, TBool dropdown);

TClassDefExtend(wxRibbonGallery, wxRibbonControl) TString
    wxRibbonGallery_GetKeyTip(TSelf(wxRibbonGallery) pObject);
TBool wxRibbonGallery_HasFocusableItems(TSelf(wxRibbonGallery) pObject);
TBool wxRibbonGallery_FocusFirstItem(TSelf(wxRibbonGallery) pObject);
TBool wxRibbonGallery_FocusLastItem(TSelf(wxRibbonGallery) pObject);
TBool wxRibbonGallery_FocusNextItem(TSelf(wxRibbonGallery) pObject, TBool forward);
void wxRibbonGallery_ClearFocusedItem(TSelf(wxRibbonGallery) pObject);
void wxRibbonGallery_ActivateFocusedItem(TSelf(wxRibbonGallery) pObject, TBool dropdown);

TClassDefExtend(wxRibbonButtonBar, wxRibbonControl) TClassOwned(wxBitmap)
    wxRibbonButtonBar_GetButtonBitmap(TSelf(wxRibbonButtonBar) pObject, int image_index,
                                      TBool large);
TBool wxRibbonButtonBar_GetButtonEnabled(TSelf(wxRibbonButtonBar) pObject, int button_id);
void wxRibbonButtonBar_GetItemDropdownRect(TSelf(wxRibbonButtonBar) pObject, int button_id,
                                           TRectOut(x, y, width, height));
// Additive alias for the existing wxRibbonButtonBar_SetButtonTextMinWidth_String: the suffix the
// inventory pairs with must start in upper case. Both export names stay.
void wxRibbonButtonBar_SetButtonTextMinWidthLabel(TSelf(wxRibbonButtonBar) pObject, int button_id,
                                                  TClass(wxString) label);
TBool wxRibbonButtonBar_HasFocusableItems(TSelf(wxRibbonButtonBar) pObject);
TBool wxRibbonButtonBar_FocusFirstItem(TSelf(wxRibbonButtonBar) pObject);
TBool wxRibbonButtonBar_FocusLastItem(TSelf(wxRibbonButtonBar) pObject);
TBool wxRibbonButtonBar_FocusNextItem(TSelf(wxRibbonButtonBar) pObject, TBool forward);
void wxRibbonButtonBar_ClearFocusedItem(TSelf(wxRibbonButtonBar) pObject);
void wxRibbonButtonBar_ActivateFocusedItem(TSelf(wxRibbonButtonBar) pObject, TBool dropdown);

TClassDefExtend(wxRibbonToolBar,
                wxRibbonControl) void wxRibbonToolBar_ToggleTool(TSelf(wxRibbonToolBar) pObject,
                                                                 int tool_id, TBool checked);
void wxRibbonToolBar_GetToolDropdownRect(TSelf(wxRibbonToolBar) pObject, int tool_id,
                                         TRectOut(x, y, width, height));
TBool wxRibbonToolBar_HasFocusableItems(TSelf(wxRibbonToolBar) pObject);
TBool wxRibbonToolBar_FocusFirstItem(TSelf(wxRibbonToolBar) pObject);
TBool wxRibbonToolBar_FocusLastItem(TSelf(wxRibbonToolBar) pObject);
TBool wxRibbonToolBar_FocusNextItem(TSelf(wxRibbonToolBar) pObject, TBool forward);
void wxRibbonToolBar_ClearFocusedItem(TSelf(wxRibbonToolBar) pObject);
void wxRibbonToolBar_ActivateFocusedItem(TSelf(wxRibbonToolBar) pObject, TBool dropdown);

// The art-provider metric surface: pure virtual in the base, but every installed provider answers
// it through the vtable, so a port can read and adjust the metrics a control draws with.
TClassDef(wxRibbonArtProvider) long wxRibbonArtProvider_GetFlags(TSelf(wxRibbonArtProvider)
                                                                     pObject);
int wxRibbonArtProvider_GetMetric(TSelf(wxRibbonArtProvider) pObject, int id);
void wxRibbonArtProvider_SetFlags(TSelf(wxRibbonArtProvider) pObject, long flags);
void wxRibbonArtProvider_SetMetric(TSelf(wxRibbonArtProvider) pObject, int id, int new_value);
void wxRibbonArtProvider_UpdateColoursFromSystem(TSelf(wxRibbonArtProvider) pObject);

TClassDef(wxRibbonXmlHandler) void wxRibbonXmlHandler_AddStyle(TSelf(wxRibbonXmlHandler) pObject,
                                                               TClass(wxString) name, int value);
void wxRibbonXmlHandler_AddWindowStyles(TSelf(wxRibbonXmlHandler) pObject);

// ---------------------------------------------------------------------------
// Gallery item labels. wxRibbonGalleryItem has no public header -- it is defined
// privately in src/ribbon/gallery.cpp -- so the item crosses as an opaque handle
// (the TClassDef(wxRibbonGalleryItem) above). Its label is therefore reachable only
// through the gallery, exactly as SetItemLabel/GetItemLabel declare it. Both were
// classified `non-portable` by member-inventory (a pointer-to-class parameter); the
// item is in fact a modelled handle, so they are bindable.
// ---------------------------------------------------------------------------
TClassDefExtend(wxRibbonGallery, wxRibbonControl) TClass(wxRibbonGalleryItem)
    wxRibbonGallery_AppendWithLabel(TSelf(wxRibbonGallery) self, TClass(wxBitmap) bitmap, int id,
                                    TClass(wxString) label);
// The by-value wxString return allocates, so the caller owns it (TClassOwned).
TClassOwned(wxString)
    wxRibbonGallery_GetItemLabel(TSelf(wxRibbonGallery) self, TClass(wxRibbonGalleryItem) item);
void wxRibbonGallery_SetItemLabel(TSelf(wxRibbonGallery) self, TClass(wxRibbonGalleryItem) item,
                                  TClass(wxString) label);

// ---------------------------------------------------------------------------
// Ribbon event constructors. Each event class declares a real constructor
// (type, win_id, and the object it names), so a port can build and post the same
// event the controls themselves raise -- for example a wxEVT_RIBBONGALLERY_SELECTED
// from a simulated selection. Create is a constructor (no receiver) and is owned by
// the caller; Delete releases it, matching wxCommandEvent_Create/_Delete.
// ---------------------------------------------------------------------------
TClassDefExtend(wxRibbonBarEvent, wxNotifyEvent) TClass(wxRibbonBarEvent)
    wxRibbonBarEvent_Create(int command_type, int win_id, TClass(wxRibbonPage) page);
void wxRibbonBarEvent_Delete(TSelf(wxRibbonBarEvent) pObject);

TClassDefExtend(wxRibbonButtonBarEvent, wxCommandEvent) TClass(wxRibbonButtonBarEvent)
    wxRibbonButtonBarEvent_Create(int command_type, int win_id, TClass(wxRibbonButtonBar) bar,
                                  TClass(wxRibbonButtonBarButtonBase) button);
void wxRibbonButtonBarEvent_Delete(TSelf(wxRibbonButtonBarEvent) pObject);

TClassDefExtend(wxRibbonGalleryEvent, wxCommandEvent) TClass(wxRibbonGalleryEvent)
    wxRibbonGalleryEvent_Create(int command_type, int win_id, TClass(wxRibbonGallery) gallery,
                                TClass(wxRibbonGalleryItem) item);
void wxRibbonGalleryEvent_Delete(TSelf(wxRibbonGalleryEvent) pObject);

TClassDefExtend(wxRibbonPanelEvent, wxCommandEvent) TClass(wxRibbonPanelEvent)
    wxRibbonPanelEvent_Create(int command_type, int win_id, TClass(wxRibbonPanel) panel);
void wxRibbonPanelEvent_Delete(TSelf(wxRibbonPanelEvent) pObject);

TClassDefExtend(wxRibbonToolBarEvent, wxCommandEvent) TClass(wxRibbonToolBarEvent)
    wxRibbonToolBarEvent_Create(int command_type, int win_id, TClass(wxRibbonToolBar) bar);
void wxRibbonToolBarEvent_Delete(TSelf(wxRibbonToolBarEvent) pObject);
