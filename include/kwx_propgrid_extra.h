#pragma once

// PropertyGrid additions that are absent from include/kwx_classes.h.
//
// Declarations for wxPropertyGrid and wxPropertyGridPage extend the blocks in
// kwx_classes.h; kwxgen merges repeated TClassDef/TClassDefExtend blocks by
// class name.

// ---------------------------------------------------------------------------
// wxPGEditor
// ---------------------------------------------------------------------------

TClassDefExtend(wxPGEditor, wxObject) TClass(wxString)
    wxPGEditor_GetName(TSelf(wxPGEditor) pObject);
TBool wxPGEditor_CanContainCustomImage(TSelf(wxPGEditor) pObject);

// ---------------------------------------------------------------------------
// wxPGMultiButton
// ---------------------------------------------------------------------------

TClassDefExtend(wxPGMultiButton, wxWindow) TClass(wxPGMultiButton)
    wxPGMultiButton_Create(TClass(wxPropertyGrid) propgrid, TSize(width, height));
void wxPGMultiButton_Delete(TSelf(wxPGMultiButton) pObject);
TClass(wxWindow) wxPGMultiButton_GetButton(TSelf(wxPGMultiButton) pObject, unsigned int index);
int wxPGMultiButton_GetButtonId(TSelf(wxPGMultiButton) pObject, unsigned int index);
int wxPGMultiButton_GetCount(TSelf(wxPGMultiButton) pObject);
void wxPGMultiButton_Add(TSelf(wxPGMultiButton) pObject, TClass(wxString) label, int id);
void wxPGMultiButton_AddBitmap(TSelf(wxPGMultiButton) pObject, TClass(wxBitmapBundle) bitmap,
                               int id);
TClassOwned(wxSize) wxPGMultiButton_GetPrimarySize(TSelf(wxPGMultiButton) pObject);
void wxPGMultiButton_Finalize(TSelf(wxPGMultiButton) pObject, TClass(wxPropertyGrid) propgrid,
                              TPoint(x, y));

// ---------------------------------------------------------------------------
// wxPGCell
// ---------------------------------------------------------------------------

TClassDef(wxPGCell) TClass(wxPGCell) wxPGCell_Create();
TClass(wxPGCell) wxPGCell_CreateWithText(TClass(wxString) text);
void wxPGCell_Delete(TSelf(wxPGCell) pObject);
TBool wxPGCell_HasText(TSelf(wxPGCell) pObject);
TBool wxPGCell_IsInvalid(TSelf(wxPGCell) pObject);
void wxPGCell_SetEmptyData(TSelf(wxPGCell) pObject);
void wxPGCell_MergeFrom(TSelf(wxPGCell) pObject, TClass(wxPGCell) srcCell);
void wxPGCell_SetText(TSelf(wxPGCell) pObject, TClass(wxString) text);
void wxPGCell_SetBitmap(TSelf(wxPGCell) pObject, TClass(wxBitmapBundle) bitmap);
void wxPGCell_SetFgCol(TSelf(wxPGCell) pObject, TClass(wxColour) colour);
void wxPGCell_SetBgCol(TSelf(wxPGCell) pObject, TClass(wxColour) colour);
void wxPGCell_SetFont(TSelf(wxPGCell) pObject, TClass(wxFont) font);
TClass(wxString) wxPGCell_GetText(TSelf(wxPGCell) pObject);
TClassOwned(wxBitmapBundle) wxPGCell_GetBitmap(TSelf(wxPGCell) pObject);
TClassOwned(wxColour) wxPGCell_GetFgCol(TSelf(wxPGCell) pObject);
TClassOwned(wxColour) wxPGCell_GetBgCol(TSelf(wxPGCell) pObject);
TClassOwned(wxFont) wxPGCell_GetFont(TSelf(wxPGCell) pObject);

// ---------------------------------------------------------------------------
// wxNumericPropertyValidator
// ---------------------------------------------------------------------------

TClassDefExtend(wxNumericPropertyValidator, wxTextValidator) TClass(wxNumericPropertyValidator)
    wxNumericPropertyValidator_Create(int numeric_type, int base);
void wxNumericPropertyValidator_Delete(TSelf(wxNumericPropertyValidator) pObject);
TBool wxNumericPropertyValidator_Validate(TSelf(wxNumericPropertyValidator) pObject,
                                          TClass(wxWindow) parent);

// ---------------------------------------------------------------------------
// wxPGArrayEditorDialog
// ---------------------------------------------------------------------------

TClassDefExtend(wxPGArrayEditorDialog, wxDialog)
    // wxPGArrayEditorDialog is abstract (pure virtual ArrayGet, ArrayGetCount,
    // ArrayInsert, ArraySet, ArrayRemoveAt and ArraySwap) and no public factory is
    // exposed by the wrapped API, so it has no Create/Delete wrapper.
    void wxPGArrayEditorDialog_SetDialogValue(TSelf(wxPGArrayEditorDialog) pObject,
                                              TClass(wxVariant) value);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxPGArrayEditorDialog_Init(TSelf(wxPGArrayEditorDialog) pObject);
TClassOwned(wxVariant) wxPGArrayEditorDialog_GetDialogValue(TSelf(wxPGArrayEditorDialog) pObject);
void wxPGArrayEditorDialog_EnableCustomNewAction(TSelf(wxPGArrayEditorDialog) pObject);
void wxPGArrayEditorDialog_SetNewButtonText(TSelf(wxPGArrayEditorDialog) pObject,
                                            TClass(wxString) text);
TBool wxPGArrayEditorDialog_IsModified(TSelf(wxPGArrayEditorDialog) pObject);
int wxPGArrayEditorDialog_GetSelection(TSelf(wxPGArrayEditorDialog) pObject);

// ---------------------------------------------------------------------------
// wxPGValidationInfo
// ---------------------------------------------------------------------------

TClassDef(wxPGValidationInfo) TClass(wxPGValidationInfo) wxPGValidationInfo_Create();
void wxPGValidationInfo_Delete(TSelf(wxPGValidationInfo) pObject);
int wxPGValidationInfo_GetFailureBehavior(TSelf(wxPGValidationInfo) pObject);
void wxPGValidationInfo_SetFailureBehavior(TSelf(wxPGValidationInfo) pObject, int failure_behavior);
TClass(wxString) wxPGValidationInfo_GetFailureMessage(TSelf(wxPGValidationInfo) pObject);
void wxPGValidationInfo_SetFailureMessage(TSelf(wxPGValidationInfo) pObject,
                                          TClass(wxString) message);
TClassOwned(wxVariant) wxPGValidationInfo_GetValue(TSelf(wxPGValidationInfo) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridPageState
// ---------------------------------------------------------------------------

TClassDef(wxPropertyGridPageState) TClass(wxPropertyGridPageState) wxPropertyGridPageState_Create();
void wxPropertyGridPageState_Delete(TSelf(wxPropertyGridPageState) pObject);
TClass(wxPropertyGrid) wxPropertyGridPageState_GetGrid(TSelf(wxPropertyGridPageState) pObject);
int wxPropertyGridPageState_GetColumnCount(TSelf(wxPropertyGridPageState) pObject);
int wxPropertyGridPageState_GetColumnMinWidth(TSelf(wxPropertyGridPageState) pObject, int column);
int wxPropertyGridPageState_GetColumnWidth(TSelf(wxPropertyGridPageState) pObject,
                                           unsigned int column);
int wxPropertyGridPageState_GetColumnFullWidth(TSelf(wxPropertyGridPageState) pObject,
                                               TClass(wxPGProperty) property, unsigned int column);
int wxPropertyGridPageState_GetVirtualWidth(TSelf(wxPropertyGridPageState) pObject);
int wxPropertyGridPageState_GetVirtualHeight(TSelf(wxPropertyGridPageState) pObject);
int wxPropertyGridPageState_GetActualVirtualHeight(TSelf(wxPropertyGridPageState) pObject);
TClass(wxPGProperty)
    wxPropertyGridPageState_GetLastItem(TSelf(wxPropertyGridPageState) pObject, int flags);
TClass(wxPGProperty) wxPropertyGridPageState_GetSelection(TSelf(wxPropertyGridPageState) pObject);
TBool wxPropertyGridPageState_EnableCategories(TSelf(wxPropertyGridPageState) pObject,
                                               TBool enable);
TBool wxPropertyGridPageState_IsDisplayed(TSelf(wxPropertyGridPageState) pObject);
TBool wxPropertyGridPageState_IsInNonCatMode(TSelf(wxPropertyGridPageState) pObject);
void wxPropertyGridPageState_CheckColumnWidths(TSelf(wxPropertyGridPageState) pObject,
                                               int width_change);
void wxPropertyGridPageState_VirtualHeightChanged(TSelf(wxPropertyGridPageState) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridInterface
// ---------------------------------------------------------------------------

// wxPropertyGridInterface is a mixin over wxPropertyGrid, wxPropertyGridManager
// and wxPropertyGridPage; kwxgen passes the concrete object pointer, so the
// implementations cast through wxObject before calling the interface methods.
TClassDef(wxPropertyGridInterface) TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyByName(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxString) name);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void* wxPropertyGridInterface_GetProperty(TSelf(wxPropertyGridInterface) pObject,
                                          TClass(wxString) name);
void wxPropertyGridInterface_RegisterAdditionalEditors();
void wxPropertyGridInterface_SetPropertyAttributeAll(TSelf(wxPropertyGridInterface) pObject,
                                                     TClass(wxString) attrName,
                                                     TClass(wxVariant) value);
TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyByName2(TSelf(wxPropertyGridInterface) pObject,
                                               TClass(wxString) name, TClass(wxString) subname);
TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyByLabel(TSelf(wxPropertyGridInterface) pObject,
                                               TClass(wxString) label);
TClass(wxString) wxPropertyGridInterface_GetPropertyName(TSelf(wxPropertyGridInterface) pObject,
                                                         TClass(wxPGProperty) property);
TClass(wxString) wxPropertyGridInterface_GetPropertyLabel(TSelf(wxPropertyGridInterface) pObject,
                                                          TClass(wxPGProperty) id);
TClass(wxString)
    wxPropertyGridInterface_GetPropertyHelpString(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id);
TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyParent(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id);
TClass(wxPropertyCategory)
    wxPropertyGridInterface_GetPropertyCategory(TSelf(wxPropertyGridInterface) pObject,
                                                TClass(wxPGProperty) id);
TClass(wxPGEditor) wxPropertyGridInterface_GetPropertyEditor(TSelf(wxPropertyGridInterface) pObject,
                                                             TClass(wxPGProperty) id);
TClass(wxBitmap) wxPropertyGridInterface_GetPropertyImage(TSelf(wxPropertyGridInterface) pObject,
                                                          TClass(wxPGProperty) id);
TClass(wxPGProperty) wxPropertyGridInterface_GetFirstChild(TSelf(wxPropertyGridInterface) pObject,
                                                           TClass(wxPGProperty) id);
TClass(wxPGProperty)
    wxPropertyGridInterface_GetFirst(TSelf(wxPropertyGridInterface) pObject, int flags);
TClass(wxPGProperty) wxPropertyGridInterface_GetSelection(TSelf(wxPropertyGridInterface) pObject);
TClass(wxPropertyGridPageState)
    wxPropertyGridInterface_GetState(TSelf(wxPropertyGridInterface) pObject);
TClass(wxPGProperty) wxPropertyGridInterface_Append(TSelf(wxPropertyGridInterface) pObject,
                                                    TClass(wxPGProperty) property);
TClass(wxPGProperty)
    wxPropertyGridInterface_AppendIn(TSelf(wxPropertyGridInterface) pObject,
                                     TClass(wxPGProperty) id, TClass(wxPGProperty) property);
TClass(wxPGProperty)
    wxPropertyGridInterface_Insert(TSelf(wxPropertyGridInterface) pObject,
                                   TClass(wxPGProperty) prior_this, TClass(wxPGProperty) property);
TClass(wxPGProperty) wxPropertyGridInterface_Insert2(TSelf(wxPropertyGridInterface) pObject,
                                                     TClass(wxPGProperty) parent, int index,
                                                     TClass(wxPGProperty) property);
TClass(wxPGProperty)
    wxPropertyGridInterface_ReplaceProperty(TSelf(wxPropertyGridInterface) pObject,
                                            TClass(wxPGProperty) id, TClass(wxPGProperty) property);
TClass(wxPGProperty) wxPropertyGridInterface_RemoveProperty(TSelf(wxPropertyGridInterface) pObject,
                                                            TClass(wxPGProperty) id);
void wxPropertyGridInterface_DeleteProperty(TSelf(wxPropertyGridInterface) pObject,
                                            TClass(wxPGProperty) id);
void wxPropertyGridInterface_Clear(TSelf(wxPropertyGridInterface) pObject);
TBool wxPropertyGridInterface_ClearSelection(TSelf(wxPropertyGridInterface) pObject,
                                             TBool validation);
void wxPropertyGridInterface_ClearModifiedStatus(TSelf(wxPropertyGridInterface) pObject);
TBool wxPropertyGridInterface_EditorValidate(TSelf(wxPropertyGridInterface) pObject);
TBool wxPropertyGridInterface_Collapse(TSelf(wxPropertyGridInterface) pObject,
                                       TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_CollapseAll(TSelf(wxPropertyGridInterface) pObject);
TBool wxPropertyGridInterface_Expand(TSelf(wxPropertyGridInterface) pObject,
                                     TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_ExpandAll(TSelf(wxPropertyGridInterface) pObject, TBool expand);
TBool wxPropertyGridInterface_DisableProperty(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_EnableProperty(TSelf(wxPropertyGridInterface) pObject,
                                             TClass(wxPGProperty) id, TBool enable);
TBool wxPropertyGridInterface_HideProperty(TSelf(wxPropertyGridInterface) pObject,
                                           TClass(wxPGProperty) id, TBool hide, int flags);
void wxPropertyGridInterface_LimitPropertyEditing(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id, TBool limit);
void wxPropertyGridInterface_RefreshGrid(TSelf(wxPropertyGridInterface) pObject,
                                         TClass(wxPropertyGridPageState) state);
void wxPropertyGridInterface_RefreshProperty(TSelf(wxPropertyGridInterface) pObject,
                                             TClass(wxPGProperty) property);
TClassOwned(wxVariant)
    wxPropertyGridInterface_GetPropertyValue(TSelf(wxPropertyGridInterface) pObject,
                                             TClass(wxPGProperty) id);
TClass(wxString)
    wxPropertyGridInterface_GetPropertyValueAsString(TSelf(wxPropertyGridInterface) pObject,
                                                     TClass(wxPGProperty) id);
long wxPropertyGridInterface_GetPropertyValueAsLong(TSelf(wxPropertyGridInterface) pObject,
                                                    TClass(wxPGProperty) id);
int wxPropertyGridInterface_GetPropertyValueAsInt(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_GetPropertyValueAsBool(TSelf(wxPropertyGridInterface) pObject,
                                                     TClass(wxPGProperty) id);
double wxPropertyGridInterface_GetPropertyValueAsDouble(TSelf(wxPropertyGridInterface) pObject,
                                                        TClass(wxPGProperty) id);
void wxPropertyGridInterface_SetPropertyValue(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id, TClass(wxVariant) value);
void wxPropertyGridInterface_SetPropertyValueString(TSelf(wxPropertyGridInterface) pObject,
                                                    TClass(wxPGProperty) id,
                                                    TClass(wxString) value);
void wxPropertyGridInterface_SetPropertyValueLong(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id, long value);
void wxPropertyGridInterface_SetPropertyValueInt(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id, int value);
void wxPropertyGridInterface_SetPropertyValueDouble(TSelf(wxPropertyGridInterface) pObject,
                                                    TClass(wxPGProperty) id, double value);
void wxPropertyGridInterface_SetPropertyValueBool(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id, TBool value);
void wxPropertyGridInterface_SetPropertyValueUnspecified(TSelf(wxPropertyGridInterface) pObject,
                                                         TClass(wxPGProperty) id);
void wxPropertyGridInterface_SetPropertyLabel(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id, TClass(wxString) label);
void wxPropertyGridInterface_SetPropertyName(TSelf(wxPropertyGridInterface) pObject,
                                             TClass(wxPGProperty) id, TClass(wxString) name);
void wxPropertyGridInterface_SetPropertyHelpString(TSelf(wxPropertyGridInterface) pObject,
                                                   TClass(wxPGProperty) id, TClass(wxString) text);
void wxPropertyGridInterface_SetPropertyReadOnly(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id, TBool read_only,
                                                 int flags);
void wxPropertyGridInterface_SetPropertyEditor(TSelf(wxPropertyGridInterface) pObject,
                                               TClass(wxPGProperty) id, TClass(wxPGEditor) editor);
void wxPropertyGridInterface_SetPropertyEditorByName(TSelf(wxPropertyGridInterface) pObject,
                                                     TClass(wxPGProperty) id,
                                                     TClass(wxString) name);
void wxPropertyGridInterface_SetPropertyImage(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id,
                                              TClass(wxBitmapBundle) bitmap);
void wxPropertyGridInterface_SetPropertyCell(TSelf(wxPropertyGridInterface) pObject,
                                             TClass(wxPGProperty) id, int column,
                                             TClass(wxString) text, TClass(wxBitmapBundle) bitmap,
                                             TClass(wxColour) fg_col, TClass(wxColour) bg_col);
TBool wxPropertyGridInterface_IsPropertyCategory(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertyEnabled(TSelf(wxPropertyGridInterface) pObject,
                                                TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertyExpanded(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertyModified(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertySelected(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertyShown(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_IsPropertyValueUnspecified(TSelf(wxPropertyGridInterface) pObject,
                                                         TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_SetColumnProportion(TSelf(wxPropertyGridInterface) pObject,
                                                  unsigned int column, int proportion);
int wxPropertyGridInterface_GetColumnProportion(TSelf(wxPropertyGridInterface) pObject,
                                                unsigned int column);
TClass(wxString) wxPropertyGridInterface_SaveEditableState(TSelf(wxPropertyGridInterface) pObject,
                                                           int included_states);
TBool wxPropertyGridInterface_RestoreEditableState(TSelf(wxPropertyGridInterface) pObject,
                                                   TClass(wxString) src, int restore_states);
void wxPropertyGridInterface_Sort(TSelf(wxPropertyGridInterface) pObject, int flags);
void wxPropertyGridInterface_SortChildren(TSelf(wxPropertyGridInterface) pObject,
                                          TClass(wxPGProperty) id, int flags);
void wxPropertyGridInterface_BeginAddChildren(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxPGProperty) id);
void wxPropertyGridInterface_EndAddChildren(TSelf(wxPropertyGridInterface) pObject,
                                            TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_ChangePropertyValue(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id, TClass(wxVariant) value);
TClassOwned(wxVariant)
    wxPropertyGridInterface_GetPropertyAttribute(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id,
                                                 TClass(wxString) attrName);
void wxPropertyGridInterface_SetPropertyAttribute(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id,
                                                  TClass(wxString) attrName,
                                                  TClass(wxVariant) value, int flags);
void* wxPropertyGridInterface_GetPropertyClientData(TSelf(wxPropertyGridInterface) pObject,
                                                    TClass(wxPGProperty) id);
void wxPropertyGridInterface_SetPropertyClientData(TSelf(wxPropertyGridInterface) pObject,
                                                   TClass(wxPGProperty) id, void* clientData);
TClass(wxValidator)
    wxPropertyGridInterface_GetPropertyValidator(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxPGProperty) id);
void wxPropertyGridInterface_SetPropertyValidator(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id,
                                                  TClass(wxValidator) validator);
TClassOwned(wxVariant)
    wxPropertyGridInterface_GetPropertyValues(TSelf(wxPropertyGridInterface) pObject,
                                              TClass(wxString) listname,
                                              TClass(wxPGProperty) baseparent, int flags);
void wxPropertyGridInterface_SetPropertyValues(TSelf(wxPropertyGridInterface) pObject,
                                               TClass(wxVariant) list,
                                               TClass(wxPGProperty) baseparent);
void wxPropertyGridInterface_SetPropertyBackgroundColour(TSelf(wxPropertyGridInterface) pObject,
                                                         TClass(wxPGProperty) id,
                                                         TClass(wxColour) colour, int flags);
void wxPropertyGridInterface_SetPropertyTextColour(TSelf(wxPropertyGridInterface) pObject,
                                                   TClass(wxPGProperty) id, TClass(wxColour) colour,
                                                   int flags);
void wxPropertyGridInterface_SetPropertyColoursToDefault(TSelf(wxPropertyGridInterface) pObject,
                                                         TClass(wxPGProperty) id, int flags);
TClassOwned(wxColour)
    wxPropertyGridInterface_GetPropertyBackgroundColour(TSelf(wxPropertyGridInterface) pObject,
                                                        TClass(wxPGProperty) id);
TClassOwned(wxColour)
    wxPropertyGridInterface_GetPropertyTextColour(TSelf(wxPropertyGridInterface) pObject,
                                                  TClass(wxPGProperty) id);
TBool wxPropertyGridInterface_SetPropertyMaxLength(TSelf(wxPropertyGridInterface) pObject,
                                                   TClass(wxPGProperty) id, int maxLen);
void wxPropertyGridInterface_SetValidationFailureBehavior(TSelf(wxPropertyGridInterface) pObject,
                                                          int flags);
unsigned long wxPropertyGridInterface_GetPropertyValueAsULong(TSelf(wxPropertyGridInterface)
                                                                  pObject,
                                                              TClass(wxPGProperty) id);
TInt64 wxPropertyGridInterface_GetPropertyValueAsLongLong(TSelf(wxPropertyGridInterface) pObject,
                                                          TClass(wxPGProperty) id);
TClassOwned(wxArrayString)
    wxPropertyGridInterface_GetPropertyValueAsArrayString(TSelf(wxPropertyGridInterface) pObject,
                                                          TClass(wxPGProperty) id);
TClassOwned(wxArrayInt)
    wxPropertyGridInterface_GetPropertyValueAsArrayInt(TSelf(wxPropertyGridInterface) pObject,
                                                       TClass(wxPGProperty) id);
TClassOwned(wxDateTime)
    wxPropertyGridInterface_GetPropertyValueAsDateTime(TSelf(wxPropertyGridInterface) pObject,
                                                       TClass(wxPGProperty) id);
TClass(wxPGEditor) wxPropertyGridInterface_GetEditorByName(TClass(wxString) name);
void wxPropertyGridInterface_InitAllTypeHandlers();
void wxPropertyGridInterface_SetBoolChoices(TClass(wxString) trueChoice,
                                            TClass(wxString) falseChoice);

// ---------------------------------------------------------------------------
// wxPropertyGrid (extends TClassDefExtend(wxPropertyGrid, wxControl))
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGrid,
                wxControl) int wxPropertyGrid_GetColumnCount(TSelf(wxPropertyGrid) pObject);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClassOwned(wxPoint) wxPropertyGrid_GetGoodEditorDialogPosition(TSelf(wxPropertyGrid) pObject,
                                                                void* p, TClass(wxSize) sz);
void* wxPropertyGrid_RegisterEditorClass(void* editor, TBool noDefCheck);
int wxPropertyGrid_GetRowHeight(TSelf(wxPropertyGrid) pObject);
int wxPropertyGrid_GetFontHeight(TSelf(wxPropertyGrid) pObject);
int wxPropertyGrid_GetMarginWidth(TSelf(wxPropertyGrid) pObject);
int wxPropertyGrid_GetVerticalSpacing(TSelf(wxPropertyGrid) pObject);
int wxPropertyGrid_GetSpacingY(TSelf(wxPropertyGrid) pObject);
TClass(wxWindow) wxPropertyGrid_GetPanel(TSelf(wxPropertyGrid) pObject);
TClass(wxPropertyGrid) wxPropertyGrid_GetGrid(TSelf(wxPropertyGrid) pObject);
TClass(wxPGProperty) wxPropertyGrid_GetRoot(TSelf(wxPropertyGrid) pObject);
TClass(wxPGProperty) wxPropertyGrid_GetLastItem(TSelf(wxPropertyGrid) pObject, int flags);
TClass(wxPGProperty) wxPropertyGrid_GetSelectedProperty(TSelf(wxPropertyGrid) pObject);
TClass(wxPGProperty) wxPropertyGrid_GetSelection(TSelf(wxPropertyGrid) pObject);
TClass(wxTextCtrl) wxPropertyGrid_GetEditorTextCtrl(TSelf(wxPropertyGrid) pObject);
TClass(wxWindow) wxPropertyGrid_GetEditorControl(TSelf(wxPropertyGrid) pObject);
TClass(wxWindow) wxPropertyGrid_GetEditorControlSecondary(TSelf(wxPropertyGrid) pObject);
TClass(wxTextCtrl) wxPropertyGrid_GetLabelEditor(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxPGValidationInfo) wxPropertyGrid_GetValidationInfo(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxSize) wxPropertyGrid_GetImageSize(TSelf(wxPropertyGrid) pObject,
                                                TClass(wxPGProperty) property, int item);
TClassOwned(wxRect) wxPropertyGrid_GetImageRect(TSelf(wxPropertyGrid) pObject,
                                                TClass(wxPGProperty) property, int item);
TClassOwned(wxRect)
    wxPropertyGrid_GetPropertyRect(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) first,
                                   TClass(wxPGProperty) last);
TClassOwned(wxSize) wxPropertyGrid_FitColumns(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxFont) wxPropertyGrid_GetCaptionFont(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetCaptionBackgroundColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetCaptionForegroundColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetCellBackgroundColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetCellDisabledTextColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetCellTextColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetEmptySpaceColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetLineColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetMarginColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetSelectionBackgroundColour(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxColour) wxPropertyGrid_GetSelectionForegroundColour(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_SetCaptionBackgroundColour(TSelf(wxPropertyGrid) pObject,
                                               TClass(wxColour) colour);
void wxPropertyGrid_SetCaptionTextColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetCellBackgroundColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetCellDisabledTextColour(TSelf(wxPropertyGrid) pObject,
                                              TClass(wxColour) colour);
void wxPropertyGrid_SetCellTextColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetEmptySpaceColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetLineColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetMarginColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
void wxPropertyGrid_SetSelectionBackgroundColour(TSelf(wxPropertyGrid) pObject,
                                                 TClass(wxColour) colour);
void wxPropertyGrid_SetSelectionTextColour(TSelf(wxPropertyGrid) pObject, TClass(wxColour) colour);
TClassOwned(wxPGCell) wxPropertyGrid_GetPropertyDefaultCell(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxPGCell) wxPropertyGrid_GetCategoryDefaultCell(TSelf(wxPropertyGrid) pObject);
TClassOwned(wxPGCell) wxPropertyGrid_GetUnspecifiedValueAppearance(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_SetUnspecifiedValueAppearance(TSelf(wxPropertyGrid) pObject,
                                                  TClass(wxPGCell) cell);
void wxPropertyGrid_SetColumnCount(TSelf(wxPropertyGrid) pObject, int column_count);
void wxPropertyGrid_SetSplitterPosition(TSelf(wxPropertyGrid) pObject, int position, int column);
int wxPropertyGrid_GetSplitterPosition(TSelf(wxPropertyGrid) pObject, unsigned int splitter_index);
void wxPropertyGrid_SetSplitterLeft(TSelf(wxPropertyGrid) pObject, TBool private_children_too);
void wxPropertyGrid_SetVirtualWidth(TSelf(wxPropertyGrid) pObject, int width);
TBool wxPropertyGrid_HasVirtualWidth(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_CenterSplitter(TSelf(wxPropertyGrid) pObject, TBool enable_auto_resizing);
void wxPropertyGrid_ResetColumnSizes(TSelf(wxPropertyGrid) pObject, TBool enable_auto_resizing);
void wxPropertyGrid_ResetColours(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_MakeColumnEditable(TSelf(wxPropertyGrid) pObject, unsigned int column,
                                       TBool editable);
void wxPropertyGrid_SetVerticalSpacing(TSelf(wxPropertyGrid) pObject, int spacing);
TBool wxPropertyGrid_SelectProperty(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) id,
                                    TBool focus);
TBool wxPropertyGrid_AddToSelection(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) id);
TBool wxPropertyGrid_RemoveFromSelection(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) id);
TBool wxPropertyGrid_EnsureVisible(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) id);
TBool wxPropertyGrid_EnableCategories(TSelf(wxPropertyGrid) pObject, TBool enable);
TBool wxPropertyGrid_CommitChangesFromEditor(TSelf(wxPropertyGrid) pObject, int flags);
void wxPropertyGrid_BeginLabelEdit(TSelf(wxPropertyGrid) pObject, unsigned int column);
void wxPropertyGrid_EndLabelEdit(TSelf(wxPropertyGrid) pObject, TBool commit);
TBool wxPropertyGrid_IsAnyModified(TSelf(wxPropertyGrid) pObject);
TBool wxPropertyGrid_IsEditorFocused(TSelf(wxPropertyGrid) pObject);
TBool wxPropertyGrid_IsEditorsValueModified(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_EditorsValueWasModified(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_EditorsValueWasNotModified(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_RefreshEditor(TSelf(wxPropertyGrid) pObject);
TBool wxPropertyGrid_UnfocusEditor(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_RefreshProperty(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) property);
void wxPropertyGrid_SetCurrentCategory(TSelf(wxPropertyGrid) pObject, TClass(wxPGProperty) id);
void wxPropertyGrid_DedicateKey(TSelf(wxPropertyGrid) pObject, int keycode);
void wxPropertyGrid_AddActionTrigger(TSelf(wxPropertyGrid) pObject, int action, int keycode,
                                     int modifiers);
void wxPropertyGrid_ClearActionTriggers(TSelf(wxPropertyGrid) pObject, int action);
TBool wxPropertyGrid_SetFont(TSelf(wxPropertyGrid) pObject, TClass(wxFont) font);

// ---------------------------------------------------------------------------
// wxPropertyGridPage (extends TClassDefExtend(wxPropertyGridPage, wxEvtHandler))
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGridPage, wxEvtHandler) TClassOwned(wxSize)
    wxPropertyGridPage_FitColumns(TSelf(wxPropertyGridPage) pObject);
TClass(wxPropertyGridPageState) wxPropertyGridPage_GetStatePtr(TSelf(wxPropertyGridPage) pObject);
int wxPropertyGridPage_GetToolId(TSelf(wxPropertyGridPage) pObject);
// A page passed to the manager is owned by the manager; the caller must not
// delete it afterwards.
TClass(wxPropertyGridPage) wxPropertyGridPage_Create();
void wxPropertyGridPage_Delete(TSelf(wxPropertyGridPage) pObject);
void wxPropertyGridPage_Init(TSelf(wxPropertyGridPage) pObject);
TBool wxPropertyGridPage_IsHandlingAllEvents(TSelf(wxPropertyGridPage) pObject);
void wxPropertyGridPage_OnShow(TSelf(wxPropertyGridPage) pObject);
void wxPropertyGridPage_RefreshProperty(TSelf(wxPropertyGridPage) pObject,
                                        TClass(wxPGProperty) property);

// ---------------------------------------------------------------------------
// Typed property classes (the Wx::PG "wxPGProperties" group)
// ---------------------------------------------------------------------------

void wxStringProperty_Delete(TSelf(wxStringProperty) pObject);
void wxIntProperty_Delete(TSelf(wxIntProperty) pObject);
void wxBoolProperty_Delete(TSelf(wxBoolProperty) pObject);
void wxFloatProperty_Delete(TSelf(wxFloatProperty) pObject);
void wxDateProperty_Delete(TSelf(wxDateProperty) pObject);
void wxFileProperty_Delete(TSelf(wxFileProperty) pObject);
void wxPropertyCategory_Delete(TSelf(wxPropertyCategory) pObject);

// The initial value is a full 64-bit unsigned quantity: wxUIntProperty has a dedicated
// wxULongLong constructor, so a value above ULONG_MAX must not be narrowed at the boundary.
TClassDefExtend(wxUIntProperty, wxPGProperty) TClass(wxUIntProperty)
    wxUIntProperty_Create(TClass(wxString) label, TClass(wxString) name, TUInt64 value);
void wxUIntProperty_Delete(TSelf(wxUIntProperty) pObject);

TClassDefExtend(wxLongStringProperty, wxEditorDialogProperty) TClass(wxLongStringProperty)
    wxLongStringProperty_Create(TClass(wxString) label, TClass(wxString) name,
                                TClass(wxString) value);
void wxLongStringProperty_Delete(TSelf(wxLongStringProperty) pObject);

TClassDefExtend(wxDirProperty, wxEditorDialogProperty) TClass(wxDirProperty)
    wxDirProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxString) value);
void wxDirProperty_Delete(TSelf(wxDirProperty) pObject);

TClassDefExtend(wxArrayStringProperty, wxEditorDialogProperty) TClass(wxArrayStringProperty)
    wxArrayStringProperty_Create(TClass(wxString) label, TClass(wxString) name,
                                 TArrayString(count, values));
void wxArrayStringProperty_Delete(TSelf(wxArrayStringProperty) pObject);

// `value` is nullable: the C++ third argument defaults to a default-constructed wxFont, so
// NULL selects that default instead of being dereferenced.
TClassDefExtend(wxFontProperty, wxEditorDialogProperty) TClass(wxFontProperty)
    wxFontProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxFont) value);
void wxFontProperty_Delete(TSelf(wxFontProperty) pObject);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// ChildChanged is a const virtual returning wxVariant by value; the result is owned.
// The qualified call in src/wx_propgrid.cpp bypasses the sample's override.
TClassOwned(wxVariant)
    wxFontProperty_ChildChanged(TSelf(wxFontProperty) pObject, TClass(wxVariant) thisValue,
                                int childIndex, TClass(wxVariant) childValue);

TClassDefExtend(wxColourProperty, wxSystemColourProperty) TClass(wxColourProperty)
    wxColourProperty_Create(TClass(wxString) label, TClass(wxString) name, TClass(wxColour) value);
void wxColourProperty_Delete(TSelf(wxColourProperty) pObject);

TClassDefExtend(wxMultiChoiceProperty, wxEditorDialogProperty) TClass(wxMultiChoiceProperty)
    wxMultiChoiceProperty_Create(TClass(wxString) label, TClass(wxString) name,
                                 TArrayString(count, values));
void wxMultiChoiceProperty_Delete(TSelf(wxMultiChoiceProperty) pObject);

TClassDefExtend(wxEnumProperty, wxPGProperty) TClass(wxEnumProperty)
    wxEnumProperty_Create(TClass(wxString) label, TClass(wxString) name,
                          TArrayString(label_count, labels), TArrayInt(value_count, values),
                          int value);
void wxEnumProperty_Delete(TSelf(wxEnumProperty) pObject);

TClassDefExtend(wxEditEnumProperty, wxEnumProperty) TClass(wxEditEnumProperty)
    wxEditEnumProperty_Create(TClass(wxString) label, TClass(wxString) name,
                              TArrayString(label_count, labels), TArrayInt(value_count, values),
                              TClass(wxString) value);
void wxEditEnumProperty_Delete(TSelf(wxEditEnumProperty) pObject);

TClassDefExtend(wxFlagsProperty, wxPGProperty) TClass(wxFlagsProperty)
    wxFlagsProperty_Create(TClass(wxString) label, TClass(wxString) name,
                           TArrayString(label_count, labels), TArrayInt(value_count, values),
                           int value);
void wxFlagsProperty_Delete(TSelf(wxFlagsProperty) pObject);

TClassDefExtend(wxImageFileProperty, wxFileProperty) TClass(wxImageFileProperty)
    wxImageFileProperty_Create(TClass(wxString) label, TClass(wxString) name,
                               TClass(wxString) value);
void wxImageFileProperty_Delete(TSelf(wxImageFileProperty) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridManager page objects
// (extends TClassDefExtend(wxPropertyGridManager, wxPanel))
// ---------------------------------------------------------------------------

// The manager takes ownership of a page object passed to these methods.
TClassDefExtend(wxPropertyGridManager, wxPanel) TClass(wxPropertyGridPage)
    wxPropertyGridManager_AddPageObject(TSelf(wxPropertyGridManager) pObject,
                                        TClass(wxString) label, TClass(wxBitmapBundle) bitmap,
                                        TClass(wxPropertyGridPage) page);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_InsertPageObject(TSelf(wxPropertyGridManager) pObject, int index,
                                           TClass(wxString) label, TClass(wxBitmapBundle) bitmap,
                                           TClass(wxPropertyGridPage) page);

// ---------------------------------------------------------------------------
// wxColourPropertyValue (wx/propgrid/advprops.h)
// ---------------------------------------------------------------------------

TClassDefExtend(wxColourPropertyValue, wxObject) TClass(wxColourPropertyValue)
    wxColourPropertyValue_Create();
TClass(wxColourPropertyValue)
    wxColourPropertyValue_CreateWithType(unsigned int type, TClass(wxColour) colour);
TClass(wxColourPropertyValue) wxColourPropertyValue_CreateFromColour(TClass(wxColour) colour);
void wxColourPropertyValue_Delete(TSelf(wxColourPropertyValue) pObject);
void wxColourPropertyValue_Init(TSelf(wxColourPropertyValue) pObject, unsigned int type,
                                TClass(wxColour) colour);
unsigned int wxColourPropertyValue_GetType(TSelf(wxColourPropertyValue) pObject);
void wxColourPropertyValue_SetType(TSelf(wxColourPropertyValue) pObject, unsigned int type);
TClassOwned(wxColour) wxColourPropertyValue_GetColour(TSelf(wxColourPropertyValue) pObject);
void wxColourPropertyValue_SetColour(TSelf(wxColourPropertyValue) pObject, TClass(wxColour) colour);

// Extracts a wxColourPropertyValue from a variant of that type; returns null for
// any other variant type.
TClassOwned(wxColourPropertyValue) wxVariant_GetColourPropertyValue(TClass(wxVariant) variant);

// ---------------------------------------------------------------------------
// wxPropertyGridXmlHandler (wx/xrc/xh_propgrid.h)
// ---------------------------------------------------------------------------

// Create one of these and pass it to wxXmlResource_AddHandler() before
// wxXmlResource_Load() so that <wxPropertyGrid> XRC nodes can be loaded.
TClassDefExtend(wxPropertyGridXmlHandler, wxXmlResourceHandler) TClass(wxPropertyGridXmlHandler)
    wxPropertyGridXmlHandler_Create();
void wxPropertyGridXmlHandler_Delete(TSelf(wxPropertyGridXmlHandler) pObject);

// ---------------------------------------------------------------------------
// wxPGChoices / wxPGChoiceEntry (wx/propgrid/property.h)
// ---------------------------------------------------------------------------

// wxPGChoices is a reference-counted value type with no wxObject base, so the
// FFI handle owns a heap copy that Delete() releases.  Item()/Add()/AddAsSorted()
// return a reference to an entry owned by the choices object: the returned
// handle is borrowed and stays valid only while the choices object lives.
TClassDef(wxPGChoices) TClass(wxPGChoices) wxPGChoices_Create();
void wxPGChoices_Delete(TSelf(wxPGChoices) pObject);
unsigned int wxPGChoices_GetCount(TSelf(wxPGChoices) pObject);
TClass(wxString) wxPGChoices_GetLabel(TSelf(wxPGChoices) pObject, unsigned int index);
int wxPGChoices_GetValue(TSelf(wxPGChoices) pObject, unsigned int index);
TClass(wxPGChoiceEntry) wxPGChoices_Item(TSelf(wxPGChoices) pObject, unsigned int index);
TClass(wxPGChoiceEntry)
    wxPGChoices_Add(TSelf(wxPGChoices) pObject, TClass(wxString) label, int value);
TClass(wxPGChoiceEntry)
    wxPGChoices_AddAsSorted(TSelf(wxPGChoices) pObject, TClass(wxString) label, int value);
void wxPGChoices_AddStrings(TSelf(wxPGChoices) pObject, TClass(wxArrayString) labels,
                            TClass(wxArrayInt) values);
void wxPGChoices_Set(TSelf(wxPGChoices) pObject, TClass(wxArrayString) labels,
                     TClass(wxArrayInt) values);
void wxPGChoices_RemoveAt(TSelf(wxPGChoices) pObject, unsigned int index, unsigned int count);
int wxPGChoices_Index(TSelf(wxPGChoices) pObject, TClass(wxString) label);
int wxPGChoices_IndexValue(TSelf(wxPGChoices) pObject, int value);
void wxPGChoices_Clear(TSelf(wxPGChoices) pObject);
TBool wxPGChoices_IsOk(TSelf(wxPGChoices) pObject);
TClass(wxPGChoices) wxPGChoices_Copy(TSelf(wxPGChoices) pObject);

// A choice entry is a wxPGCell carrying an int value; the wxPGCell_* wrappers
// (SetText, SetFgCol, SetBgCol, SetBitmap, SetFont) apply to it as well because
// the generated bindings derive the entry type from wxPGCell.
TClassDefExtend(wxPGChoiceEntry,
                wxPGCell) void wxPGChoiceEntry_SetValue(TSelf(wxPGChoiceEntry) pObject, int value);
int wxPGChoiceEntry_GetValue(TSelf(wxPGChoiceEntry) pObject);

// ---------------------------------------------------------------------------
// Choices on a property, and the choices-taking property constructors
// ---------------------------------------------------------------------------

// GetChoices() returns a new copy the caller must delete.  SetChoices() returns
// 0 when choices is null.
TBool wxPGProperty_SetChoices(TSelf(wxPGProperty) pObject, TClass(wxPGChoices) choices);
TClassOwned(wxPGChoices) wxPGProperty_GetChoices(TSelf(wxPGProperty) pObject);

TClass(wxEnumProperty)
    wxEnumProperty_CreateWithChoices(TClass(wxString) label, TClass(wxString) name,
                                     TClass(wxPGChoices) choices, int value);
TClass(wxEditEnumProperty)
    wxEditEnumProperty_CreateWithChoices(TClass(wxString) label, TClass(wxString) name,
                                         TClass(wxPGChoices) choices, TClass(wxString) value);
TClass(wxFlagsProperty)
    wxFlagsProperty_CreateWithChoices(TClass(wxString) label, TClass(wxString) name,
                                      TClass(wxPGChoices) choices, long value);
TClass(wxArrayStringProperty)
    wxArrayStringProperty_CreateFromArray(TClass(wxString) label, TClass(wxString) name,
                                          TClass(wxArrayString) value);
TClass(wxMultiChoiceProperty)
    wxMultiChoiceProperty_CreateFromArray(TClass(wxString) label, TClass(wxString) name,
                                          TClass(wxArrayString) value);
TClass(wxMultiChoiceProperty)
    wxMultiChoiceProperty_CreateWithChoices(TClass(wxString) label, TClass(wxString) name,
                                            TClass(wxPGChoices) choices,
                                            TClass(wxArrayString) value);

// ---------------------------------------------------------------------------
// wxSystemColourProperty / wxCursorProperty (wx/propgrid/advprops.h)
// ---------------------------------------------------------------------------

TClassDefExtend(wxSystemColourProperty, wxEnumProperty) TClass(wxSystemColourProperty)
    wxSystemColourProperty_Create(TClass(wxString) label, TClass(wxString) name,
                                  TClass(wxColourPropertyValue) value);
void wxSystemColourProperty_Delete(TSelf(wxSystemColourProperty) pObject);
TClassOwned(wxColourPropertyValue)
    wxSystemColourProperty_GetVal(TSelf(wxSystemColourProperty) pObject);
TClassOwned(wxColour)
    wxSystemColourProperty_GetColour(TSelf(wxSystemColourProperty) pObject, int index);
int wxSystemColourProperty_ColToInd(TSelf(wxSystemColourProperty) pObject, TClass(wxColour) colour);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// Declared on wxSystemColourProperty and reached through wxColourProperty's chain.
// const virtual returning wxString by value; the result is owned.
TClassOwned(wxString)
    wxSystemColourProperty_ColourToString(TSelf(wxSystemColourProperty) pObject,
                                          TClass(wxColour) colour, int index, int flags);

TClassDefExtend(wxCursorProperty, wxEnumProperty) TClass(wxCursorProperty)
    wxCursorProperty_Create(TClass(wxString) label, TClass(wxString) name, int value);
void wxCursorProperty_Delete(TSelf(wxCursorProperty) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridEvent validation feedback (extends the block in kwx_classes.h)
// ---------------------------------------------------------------------------

// Only meaningful for wxEVT_PG_CHANGING.  The flag values are the wxPG_VFB_*
// constants exported from src/kwx_defs.cpp.
TClassDefExtend(
    wxPropertyGridEvent,
    wxNotifyEvent) void wxPropertyGridEvent_SetValidationFailureBehavior(TSelf(wxPropertyGridEvent)
                                                                             pObject,
                                                                         int flags);
void wxPropertyGridEvent_SetValidationFailureMessage(TSelf(wxPropertyGridEvent) pObject,
                                                     TClass(wxString) message);
int wxPropertyGridEvent_GetValidationFailureBehavior(TSelf(wxPropertyGridEvent) pObject);

// ---------------------------------------------------------------------------
// W3 propgrid family (round 3a)
//
// Every block below extends a class that include/kwx_classes.h or this file
// already declares; kwxgen merges repeated TClassDef/TClassDefExtend blocks by
// class name.  Members that are missing on purpose are listed in
// include/gen/kwx_exclusions.tsv with the reason and the export a port uses
// instead.
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// wxPGProperty — the rest of the property model
// ---------------------------------------------------------------------------

TClassDefExtend(wxPGProperty,
                wxObject) void wxPGProperty_DeleteChildren(TSelf(wxPGProperty) pObject);
void wxPGProperty_FixIndicesOfChildren(TSelf(wxPGProperty) pObject, unsigned int start_here);
TClass(wxString) wxPGProperty_GenerateComposedValue(TSelf(wxPGProperty) pObject);
TClassOwned(wxVariant)
    wxPGProperty_GetAttribute(TSelf(wxPGProperty) pObject, TClass(wxString) name);
TClass(wxString) wxPGProperty_GetAttributeStr(TSelf(wxPGProperty) pObject, TClass(wxString) name,
                                              TClass(wxString) default_value);
double wxPGProperty_GetAttributeAsDouble(TSelf(wxPGProperty) pObject, TClass(wxString) name,
                                         double default_value);
long wxPGProperty_GetAttributeAsLong(TSelf(wxPGProperty) pObject, TClass(wxString) name,
                                     long default_value);
TClassOwned(wxVariant) wxPGProperty_GetAttributesAsList(TSelf(wxPGProperty) pObject);
int wxPGProperty_GetChildrenHeight(TSelf(wxPGProperty) pObject, int line_height, int max_children);
void* wxPGProperty_GetClientData(TSelf(wxPGProperty) pObject);
TClass(wxPGEditor) wxPGProperty_GetColumnEditor(TSelf(wxPGProperty) pObject, int column);
int wxPGProperty_GetCommonValue(TSelf(wxPGProperty) pObject);
TClassOwned(wxVariant) wxPGProperty_GetDefaultValue(TSelf(wxPGProperty) pObject);
unsigned int wxPGProperty_GetDepth(TSelf(wxPGProperty) pObject);
TClass(wxPGEditor) wxPGProperty_GetEditorClass(TSelf(wxPGProperty) pObject);
TClass(wxString) wxPGProperty_GetHelpString(TSelf(wxPGProperty) pObject);
int wxPGProperty_GetImageOffset(TSelf(wxPGProperty) pObject, int image_width);
TClass(wxPGProperty) wxPGProperty_GetItemAtY(TSelf(wxPGProperty) pObject, unsigned int y);
TClass(wxPGProperty)
    wxPGProperty_GetItemAtYWithLineHeight(TSelf(wxPGProperty) pObject, unsigned int y,
                                          unsigned int line_height, TUIntOut next_item_y);
TClass(wxPGProperty) wxPGProperty_GetLastVisibleSubItem(TSelf(wxPGProperty) pObject);
int wxPGProperty_GetMaxLength(TSelf(wxPGProperty) pObject);
TClass(wxPGCell) wxPGProperty_GetOrCreateCell(TSelf(wxPGProperty) pObject, unsigned int column);
TClass(wxPropertyGridPageState) wxPGProperty_GetParentState(TSelf(wxPGProperty) pObject);
TClass(wxPGProperty)
    wxPGProperty_GetPropertyByName(TSelf(wxPGProperty) pObject, TClass(wxString) name);
TClass(wxValidator) wxPGProperty_GetValidator(TSelf(wxPGProperty) pObject);
TClass(wxBitmap) wxPGProperty_GetValueImage(TSelf(wxPGProperty) pObject);
TClassOwned(wxVariant) wxPGProperty_GetValuePlain(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_HasVisibleChildren(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_IsRoot(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_IsSubProperty(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_IsTextEditable(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_IsVisible(TSelf(wxPGProperty) pObject);
TClass(wxPGProperty) wxPGProperty_Last(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_RecreateEditor(TSelf(wxPGProperty) pObject);
void wxPGProperty_SetCommonValue(TSelf(wxPGProperty) pObject, int common_value);
void wxPGProperty_SetEditor(TSelf(wxPGProperty) pObject, TClass(wxString) editor_name);
void wxPGProperty_SetFlagsFromString(TSelf(wxPGProperty) pObject, TClass(wxString) flags);
TBool wxPGProperty_SetMaxLength(TSelf(wxPGProperty) pObject, int max_length);
void wxPGProperty_SetModifiedStatus(TSelf(wxPGProperty) pObject, TBool modified);
void wxPGProperty_SetValueToUnspecified(TSelf(wxPGProperty) pObject);
void wxPGProperty_SetWasModified(TSelf(wxPGProperty) pObject, TBool was_modified);
TClass(wxPGProperty) wxPGProperty_UpdateParentValues(TSelf(wxPGProperty) pObject);
TBool wxPGProperty_UsesAutoUnspecified(TSelf(wxPGProperty) pObject);

// ---------------------------------------------------------------------------
// wxPGChoices — identity and label list
// ---------------------------------------------------------------------------

TClassDef(wxPGChoices) void* wxPGChoices_GetId(TSelf(wxPGChoices) pObject);
TClassOwned(wxArrayString) wxPGChoices_GetLabels(TSelf(wxPGChoices) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGrid — common values, theme, static string helpers
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGrid, wxControl)
    // The two static helpers take and return wxString by reference; the wrapper
    // builds the destination string itself and returns a copy.
    void wxPropertyGrid_AutoGetTranslation(TBool enable);
TClass(wxString)
    wxPropertyGrid_ExpandEscapeSequences(TClass(wxString) dest, TClass(wxString) source);
TBool wxPropertyGrid_IsSmallScreen();
void wxPropertyGrid_EnableSystemTheme(TSelf(wxPropertyGrid) pObject, TBool enable);
TBool wxPropertyGrid_IsSystemThemeDisabled(TSelf(wxPropertyGrid) pObject);
unsigned int wxPropertyGrid_GetCommonValueCount(TSelf(wxPropertyGrid) pObject);
TClass(wxString)
    wxPropertyGrid_GetCommonValueLabel(TSelf(wxPropertyGrid) pObject, unsigned int index);
TClass(wxPGProperty) wxPropertyGrid_GetItemAtY(TSelf(wxPropertyGrid) pObject, int y);
TClass(wxWindow) wxPropertyGrid_GetPrimaryEditor(TSelf(wxPropertyGrid) pObject);
int wxPropertyGrid_GetUnspecifiedCommonValue(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_SetUnspecifiedCommonValue(TSelf(wxPropertyGrid) pObject, int index);
void wxPropertyGrid_SetCurControlBoldFont(TSelf(wxPropertyGrid) pObject);
void wxPropertyGrid_SetupTextCtrlValue(TSelf(wxPropertyGrid) pObject, TClass(wxString) text);
TBool wxPropertyGrid_WasValueChangedInEvent(TSelf(wxPropertyGrid) pObject);
TClass(wxStatusBar) wxPropertyGrid_GetStatusBar(TSelf(wxPropertyGrid) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridManager — page lookup and splitter/description control
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGridManager, wxPanel) TBool
    wxPropertyGridManager_EnableCategories(TSelf(wxPropertyGridManager) pObject, TBool enable);
TClass(wxPropertyGridPage)
    wxPropertyGridManager_GetPageByLabel(TSelf(wxPropertyGridManager) pObject,
                                         TClass(wxString) name);
TClass(wxPGProperty)
    wxPropertyGridManager_GetPageRoot(TSelf(wxPropertyGridManager) pObject, int index);
TClass(wxPGProperty)
    wxPropertyGridManager_GetSelectedProperty(TSelf(wxPropertyGridManager) pObject);
void wxPropertyGridManager_SetDescription(TSelf(wxPropertyGridManager) pObject,
                                          TClass(wxString) label, TClass(wxString) content);
void wxPropertyGridManager_SetPageSplitterLeft(TSelf(wxPropertyGridManager) pObject, int page,
                                               TBool sub_props);
void wxPropertyGridManager_SetPageSplitterPosition(TSelf(wxPropertyGridManager) pObject, int page,
                                                   int position, int column);
void wxPropertyGridManager_SetSplitterLeft(TSelf(wxPropertyGridManager) pObject, TBool sub_props,
                                           TBool all_pages);
void wxPropertyGridManager_SetSplitterPosition(TSelf(wxPropertyGridManager) pObject, int position,
                                               int column);

// ---------------------------------------------------------------------------
// wxPropertyGridPage — the wxPropertyGridPageState half of the page.
//
// wxPropertyGridPage derives wxPropertyGridPageState as a non-primary base, so
// these wrappers cast the page handle to that base before calling the member.
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGridPage,
                wxEvtHandler) void wxPropertyGridPage_CheckColumnWidths(TSelf(wxPropertyGridPage)
                                                                            pObject,
                                                                        int width_change);
TBool wxPropertyGridPage_EnableCategories(TSelf(wxPropertyGridPage) pObject, TBool enable);
void wxPropertyGridPage_EnsureVirtualHeight(TSelf(wxPropertyGridPage) pObject);
unsigned int wxPropertyGridPage_GetActualVirtualHeight(TSelf(wxPropertyGridPage) pObject);
unsigned int wxPropertyGridPage_GetColumnCount(TSelf(wxPropertyGridPage) pObject);
int wxPropertyGridPage_GetColumnMinWidth(TSelf(wxPropertyGridPage) pObject, int column);
int wxPropertyGridPage_GetColumnWidth(TSelf(wxPropertyGridPage) pObject, unsigned int column);
TClass(wxPropertyGrid) wxPropertyGridPage_GetGrid(TSelf(wxPropertyGridPage) pObject);
TClass(wxPGProperty) wxPropertyGridPage_GetLastItem(TSelf(wxPropertyGridPage) pObject, int flags);
unsigned int wxPropertyGridPage_GetVirtualHeight(TSelf(wxPropertyGridPage) pObject);
int wxPropertyGridPage_GetVirtualWidth(TSelf(wxPropertyGridPage) pObject);
TBool wxPropertyGridPage_IsDisplayed(TSelf(wxPropertyGridPage) pObject);
TBool wxPropertyGridPage_IsInNonCatMode(TSelf(wxPropertyGridPage) pObject);
void wxPropertyGridPage_VirtualHeightChanged(TSelf(wxPropertyGridPage) pObject);
// ---- Phase 6 R5b: callable base implementation (plan section 6.2) ----
// DoInsert is declared on wxPropertyGridPageState, the non-primary base the model
// flattens onto wxPropertyGridPage (see the block comment above).  The qualified call
// in src/wx_propgrid.cpp casts to PageState and bypasses the sample's override.
TClass(wxPGProperty)
    wxPropertyGridPage_DoInsert(TSelf(wxPropertyGridPage) pObject, TClass(wxPGProperty) parent,
                                int index, TClass(wxPGProperty) property);

// ---------------------------------------------------------------------------
// wxPropertyGridPageState
// ---------------------------------------------------------------------------

TClassDef(wxPropertyGridPageState) void wxPropertyGridPageState_EnsureVirtualHeight(
    TSelf(wxPropertyGridPageState) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridInterface — the two remaining name lookups.
//
// GetPropertyByNameSub is the two-argument GetPropertyByName overload: the
// `2`-suffixed export wxPropertyGridInterface_GetPropertyByName2 cannot be
// attributed to that overload by kwxgen (a digit suffix is not a word), so the
// same body is also exported under a name the inventory can attribute.
// ---------------------------------------------------------------------------

TClassDef(wxPropertyGridInterface) TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyByNameSub(TSelf(wxPropertyGridInterface) pObject,
                                                 TClass(wxString) name, TClass(wxString) subname);
TClass(wxPGProperty)
    wxPropertyGridInterface_GetPropertyByNameA(TSelf(wxPropertyGridInterface) pObject,
                                               TClass(wxString) name);
// GetVIterator is declared by wxPropertyGridInterface, so this export serves the
// grid, the manager and the page through the same cross-cast; wxPGVIterator is a
// refcounted value type owned by the caller.
TClassOwned(wxPGVIterator)
    wxPropertyGridInterface_GetVIterator(TSelf(wxPropertyGridInterface) pObject, int flags);

// ---------------------------------------------------------------------------
// wxPropertyGridEvent — payload accessors
// ---------------------------------------------------------------------------

TClassDefExtend(wxPropertyGridEvent, wxCommandEvent) TClass(wxPGProperty)
    wxPropertyGridEvent_GetMainParent(TSelf(wxPropertyGridEvent) pObject);
TClass(wxString) wxPropertyGridEvent_GetPropertyName(TSelf(wxPropertyGridEvent) pObject);
TClassOwned(wxVariant) wxPropertyGridEvent_GetPropertyValue(TSelf(wxPropertyGridEvent) pObject);
// Borrowed: the validation info belongs to the event and is live, so setting the
// failure message through it reaches the grid's validation handler.
TClass(wxPGValidationInfo)
    wxPropertyGridEvent_GetValidationInfo(TSelf(wxPropertyGridEvent) pObject);
void wxPropertyGridEvent_SetCanVeto(TSelf(wxPropertyGridEvent) pObject, TBool can_veto);
void wxPropertyGridEvent_SetColumn(TSelf(wxPropertyGridEvent) pObject, unsigned int column);
TBool wxPropertyGridEvent_WasVetoed(TSelf(wxPropertyGridEvent) pObject);

// ---------------------------------------------------------------------------
// wxPropertyGridXmlHandler — style registration
// ---------------------------------------------------------------------------

TClassDefExtend(
    wxPropertyGridXmlHandler,
    wxXmlResourceHandler) void wxPropertyGridXmlHandler_AddStyle(TSelf(wxPropertyGridXmlHandler)
                                                                     pObject,
                                                                 TClass(wxString) name, int value);
void wxPropertyGridXmlHandler_AddWindowStyles(TSelf(wxPropertyGridXmlHandler) pObject);

// ---------------------------------------------------------------------------
// W3 propgrid family (round 3b) — concrete property / value classes
//
// These blocks extend the TClassDefExtend declarations of the same name above
// and in kwx_classes.h; kwxgen merges repeated blocks by class name.
//
// Parent hierarchy mirrors the wx 3.3 headers: wxColourProperty derives from
// wxSystemColourProperty, and wxFileProperty/wxLongStringProperty/wxDirProperty/
// wxArrayStringProperty/wxFontProperty/wxMultiChoiceProperty derive from
// wxEditorDialogProperty (wx/propgrid/advprops.h, props.h).  Their inherited
// GetEditorDialog (exported once as wxEditorDialogProperty_GetEditorDialog) and
// DoSetAttribute now resolve through the chain instead of being re-exported per
// concrete class.
// ---------------------------------------------------------------------------

TClassDefExtend(wxColourProperty, wxSystemColourProperty) TClassOwned(wxColour)
    wxColourProperty_GetColour(TSelf(wxColourProperty) pObject, int index);
int wxColourProperty_GetCustomColourIndex(TSelf(wxColourProperty) pObject);
int wxColourProperty_GetIndexForValue(TSelf(wxColourProperty) pObject, int value);
size_t wxColourProperty_GetItemCount(TSelf(wxColourProperty) pObject);

TClassDefExtend(
    wxSystemColourProperty,
    wxEnumProperty) int wxSystemColourProperty_GetCustomColourIndex(TSelf(wxSystemColourProperty)
                                                                        pObject);

TClassDefExtend(wxEnumProperty,
                wxPGProperty) int wxEnumProperty_GetIndexForValue(TSelf(wxEnumProperty) pObject,
                                                                  int value);
size_t wxEnumProperty_GetItemCount(TSelf(wxEnumProperty) pObject);

TClassDefExtend(wxFlagsProperty, wxPGProperty) size_t
    wxFlagsProperty_GetItemCount(TSelf(wxFlagsProperty) pObject);
TClass(wxString) wxFlagsProperty_GetLabel(TSelf(wxFlagsProperty) pObject, size_t index);

TClassDefExtend(wxDateProperty,
                wxPGProperty) long wxDateProperty_GetDatePickerStyle(TSelf(wxDateProperty) pObject);
TClassOwned(wxDateTime) wxDateProperty_GetDateValue(TSelf(wxDateProperty) pObject);
TClass(wxString) wxDateProperty_GetFormat(TSelf(wxDateProperty) pObject);
void wxDateProperty_SetFormat(TSelf(wxDateProperty) pObject, TClass(wxString) format);

TClassDefExtend(wxFileProperty, wxEditorDialogProperty) TClassOwned(wxFileName)
    wxFileProperty_GetFileName(TSelf(wxFileProperty) pObject);

// AddSpinStepValue returns the value after one spin step, so a port previews
// the increment without touching the property.  GetClassValidator allocates a
// new wxNumericPropertyValidator: the caller owns it and releases it with
// wxValidator_Delete.
TClassDefExtend(wxIntProperty, wxPGProperty) TClassOwned(wxVariant)
    wxIntProperty_AddSpinStepValue(TSelf(wxIntProperty) pObject, long step_scale);
TClassOwned(wxValidator) wxIntProperty_GetClassValidator();
TBool wxIntProperty_UseSpinMotion(TSelf(wxIntProperty) pObject);

TClassDefExtend(wxUIntProperty, wxPGProperty) TClassOwned(wxVariant)
    wxUIntProperty_AddSpinStepValue(TSelf(wxUIntProperty) pObject, long step_scale);
TBool wxUIntProperty_UseSpinMotion(TSelf(wxUIntProperty) pObject);

TClassDefExtend(wxFloatProperty, wxPGProperty) TClassOwned(wxVariant)
    wxFloatProperty_AddSpinStepValue(TSelf(wxFloatProperty) pObject, long step_scale);
TClassOwned(wxValidator) wxFloatProperty_GetClassValidator();
TBool wxFloatProperty_UseSpinMotion(TSelf(wxFloatProperty) pObject);

// The selected choice values as integers (the choice index when the property
// carries no value list).  wxArrayInt uses the copy-out convention of this file.
TClassDefExtend(wxMultiChoiceProperty, wxEditorDialogProperty) TClassOwned(wxArrayInt)
    wxMultiChoiceProperty_GetValueAsArrayInt(TSelf(wxMultiChoiceProperty) pObject);

// wxPropertyCategory_Create (kwx_classes.h) passes the default wxPG_LABEL name;
// the real constructor takes a name, so the two-argument form is exported too.
TClassDefExtend(wxPropertyCategory, wxPGProperty) TClass(wxPropertyCategory)
    wxPropertyCategory_CreateWithName(TClass(wxString) label, TClass(wxString) name);
