#pragma once

// Wx::RTC declarations (Phase 5).
// Implementations live in:
//   src/wx_richtext.cpp        - object hierarchy, buffer operations, file handlers
//   src/wx_richtextctrl.cpp    - wxRichTextCtrl additions and wxRichTextEvent
//   src/wx_richtextdlg.cpp     - symbol picker, formatting dialog, style organiser
//   src/wx_richtextprint.cpp   - header/footer data and printing
//   src/wx_richtextstyles.cpp  - style list box and buffer data object
// kwxgen merges these blocks with the existing wxRichTextCtrl block in kwx_classes.h.

// Attribute and style classes that appear in the rich-text signatures below but have no
// wrapper block of their own.
// clang-format off
TClassDefExtend(wxRichTextAttr, wxTextAttr)
TClassDefExtend(wxRichTextProperties, wxObject)
TClassDefExtend(wxRichTextStyleDefinition, wxObject)
TClassDefExtend(wxRichTextStyleSheet, wxObject)

// wxRichTextAttr must be constructible: it is the real argument type of the rich-text
// attribute methods (BeginStyle, WriteTextBox, GetBasicStyle, ...). Without a constructor
// the bindings only exposed wxTextAttr, and passing one where a wxRichTextAttr is expected
// is undefined behaviour (heap corruption) instead of a compile-time type error.
TClass(wxRichTextAttr) wxRichTextAttr_Create();
TClass(wxRichTextAttr) wxRichTextAttr_CreateFromTextAttr(TClass(wxTextAttr) attr);
TClass(wxRichTextAttr) wxRichTextAttr_CreateCopy(TClass(wxRichTextAttr) attr);
void wxRichTextAttr_Delete(TSelf(wxRichTextAttr) self);
void wxRichTextAttr_Copy(TSelf(wxRichTextAttr) self, TClass(wxRichTextAttr) attr);
TClass(wxTextBoxAttr) wxRichTextAttr_GetTextBoxAttr(TSelf(wxRichTextAttr) self);
void wxRichTextAttr_SetTextBoxAttr(TSelf(wxRichTextAttr) self, TClass(wxTextBoxAttr) attr);
TBool wxRichTextAttr_HasTextBoxAttr(TSelf(wxRichTextAttr) self);
// wxRichTextAttr derives from wxTextAttr in C++, but the binding models it as a
// standalone class, so the inherited colour accessors are otherwise unreachable.
void wxRichTextAttr_SetBackgroundColour(TSelf(wxRichTextAttr) self, TClass(wxColour) colour);
// wxRichTextAttr derives from wxTextAttr in C++; these inherited paragraph setters are
// declared only for wxTextAttr, which the standalone wxRichTextAttr model cannot reach.
void wxRichTextAttr_SetParagraphSpacingAfter(TSelf(wxRichTextAttr) self, int spacing);
void wxRichTextAttr_SetLineSpacing(TSelf(wxRichTextAttr) self, int spacing);

// ---- wxRichTextProperties ----
TClass(wxRichTextProperties) wxRichTextProperties_Create();
TClass(wxRichTextProperties) wxRichTextProperties_CreateCopy(TClass(wxRichTextProperties) props);
void wxRichTextProperties_Delete(TSelf(wxRichTextProperties) self);
void wxRichTextProperties_Copy(TSelf(wxRichTextProperties) self, TClass(wxRichTextProperties) props);
void wxRichTextProperties_Clear(TSelf(wxRichTextProperties) self);
size_t wxRichTextProperties_GetCount(TSelf(wxRichTextProperties) self);
TBool wxRichTextProperties_HasProperty(TSelf(wxRichTextProperties) self, TClass(wxString) name);
int wxRichTextProperties_Find(TSelf(wxRichTextProperties) self, TClass(wxString) name);
TBool wxRichTextProperties_Remove(TSelf(wxRichTextProperties) self, TClass(wxString) name);
TClass(wxString) wxRichTextProperties_GetPropertyString(TSelf(wxRichTextProperties) self,
                                                      TClass(wxString) name);
long wxRichTextProperties_GetPropertyLong(TSelf(wxRichTextProperties) self,
                                          TClass(wxString) name);
TBool wxRichTextProperties_GetPropertyBool(TSelf(wxRichTextProperties) self,
                                           TClass(wxString) name);
double wxRichTextProperties_GetPropertyDouble(TSelf(wxRichTextProperties) self,
                                              TClass(wxString) name);
void wxRichTextProperties_SetPropertyString(TSelf(wxRichTextProperties) self,
                                            TClass(wxString) name, TClass(wxString) value);
void wxRichTextProperties_SetPropertyLong(TSelf(wxRichTextProperties) self, TClass(wxString) name,
                                          long value);
void wxRichTextProperties_SetPropertyBool(TSelf(wxRichTextProperties) self, TClass(wxString) name,
                                          TBool value);
void wxRichTextProperties_SetPropertyDouble(TSelf(wxRichTextProperties) self,
                                            TClass(wxString) name, double value);
TClassOwned(wxArrayString) wxRichTextProperties_GetPropertyNames(TSelf(wxRichTextProperties) self);
void wxRichTextProperties_RemoveProperties(TSelf(wxRichTextProperties) self,
                                           TClass(wxRichTextProperties) props);
void wxRichTextProperties_MergeProperties(TSelf(wxRichTextProperties) self,
                                          TClass(wxRichTextProperties) props);

// Text-box attribute classes. Every TClass return is a borrowed subobject of the
// object it was obtained from -- callers must never delete it.
TClassDef(wxTextAttrDimension)
void wxTextAttrDimension_Reset(TSelf(wxTextAttrDimension) self);
int wxTextAttrDimension_GetValue(TSelf(wxTextAttrDimension) self);
void wxTextAttrDimension_SetValue(TSelf(wxTextAttrDimension) self, int value);
void wxTextAttrDimension_SetValueWithUnits(TSelf(wxTextAttrDimension) self, int value, int units);
int wxTextAttrDimension_GetUnits(TSelf(wxTextAttrDimension) self);
void wxTextAttrDimension_SetUnits(TSelf(wxTextAttrDimension) self, int units);
TBool wxTextAttrDimension_IsValid(TSelf(wxTextAttrDimension) self);

TClassDef(wxTextAttrDimensions)
void wxTextAttrDimensions_Reset(TSelf(wxTextAttrDimensions) self);
TClass(wxTextAttrDimension) wxTextAttrDimensions_GetLeft(TSelf(wxTextAttrDimensions) self);
TClass(wxTextAttrDimension) wxTextAttrDimensions_GetTop(TSelf(wxTextAttrDimensions) self);
TClass(wxTextAttrDimension) wxTextAttrDimensions_GetRight(TSelf(wxTextAttrDimensions) self);
TClass(wxTextAttrDimension) wxTextAttrDimensions_GetBottom(TSelf(wxTextAttrDimensions) self);
TBool wxTextAttrDimensions_IsValid(TSelf(wxTextAttrDimensions) self);

TClassDef(wxTextAttrBorder)
void wxTextAttrBorder_Reset(TSelf(wxTextAttrBorder) self);
void wxTextAttrBorder_SetStyle(TSelf(wxTextAttrBorder) self, int style);
int wxTextAttrBorder_GetStyle(TSelf(wxTextAttrBorder) self);
void wxTextAttrBorder_SetColour(TSelf(wxTextAttrBorder) self, TClass(wxColour) colour);
void wxTextAttrBorder_GetColour(TSelf(wxTextAttrBorder) self, TClass(wxColour) colour);
void wxTextAttrBorder_SetColourLong(TSelf(wxTextAttrBorder) self, unsigned long colour);
unsigned long wxTextAttrBorder_GetColourLong(TSelf(wxTextAttrBorder) self);
void wxTextAttrBorder_SetWidth(TSelf(wxTextAttrBorder) self, int value, int units);
TClass(wxTextAttrDimension) wxTextAttrBorder_GetWidth(TSelf(wxTextAttrBorder) self);
TBool wxTextAttrBorder_HasStyle(TSelf(wxTextAttrBorder) self);
TBool wxTextAttrBorder_HasColour(TSelf(wxTextAttrBorder) self);
TBool wxTextAttrBorder_HasWidth(TSelf(wxTextAttrBorder) self);
TBool wxTextAttrBorder_IsDefault(TSelf(wxTextAttrBorder) self);

TClassDef(wxTextAttrBorders)
void wxTextAttrBorders_Reset(TSelf(wxTextAttrBorders) self);
void wxTextAttrBorders_SetStyle(TSelf(wxTextAttrBorders) self, int style);
void wxTextAttrBorders_SetColour(TSelf(wxTextAttrBorders) self, TClass(wxColour) colour);
void wxTextAttrBorders_SetColourLong(TSelf(wxTextAttrBorders) self, unsigned long colour);
void wxTextAttrBorders_SetWidth(TSelf(wxTextAttrBorders) self, int value, int units);
TClass(wxTextAttrBorder) wxTextAttrBorders_GetLeft(TSelf(wxTextAttrBorders) self);
TClass(wxTextAttrBorder) wxTextAttrBorders_GetTop(TSelf(wxTextAttrBorders) self);
TClass(wxTextAttrBorder) wxTextAttrBorders_GetRight(TSelf(wxTextAttrBorders) self);
TClass(wxTextAttrBorder) wxTextAttrBorders_GetBottom(TSelf(wxTextAttrBorders) self);
TBool wxTextAttrBorders_IsValid(TSelf(wxTextAttrBorders) self);
TBool wxTextAttrBorders_IsDefault(TSelf(wxTextAttrBorders) self);

TClassDef(wxTextBoxAttr)
void wxTextBoxAttr_Reset(TSelf(wxTextBoxAttr) self);
TBool wxTextBoxAttr_IsDefault(TSelf(wxTextBoxAttr) self);
void wxTextBoxAttr_SetFlags(TSelf(wxTextBoxAttr) self, int flags);
int wxTextBoxAttr_GetFlags(TSelf(wxTextBoxAttr) self);
TBool wxTextBoxAttr_HasFlag(TSelf(wxTextBoxAttr) self, int flag);
void wxTextBoxAttr_AddFlag(TSelf(wxTextBoxAttr) self, int flag);
void wxTextBoxAttr_RemoveFlag(TSelf(wxTextBoxAttr) self, int flag);
void wxTextBoxAttr_SetFloatMode(TSelf(wxTextBoxAttr) self, int mode);
int wxTextBoxAttr_GetFloatMode(TSelf(wxTextBoxAttr) self);
TBool wxTextBoxAttr_IsFloating(TSelf(wxTextBoxAttr) self);
void wxTextBoxAttr_SetClearMode(TSelf(wxTextBoxAttr) self, int mode);
int wxTextBoxAttr_GetClearMode(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimensions) wxTextBoxAttr_GetMargins(TSelf(wxTextBoxAttr) self);
void wxTextBoxAttr_SetMargins(TSelf(wxTextBoxAttr) self, TClass(wxTextAttrDimensions) margins);
TClass(wxTextAttrDimensions) wxTextBoxAttr_GetPadding(TSelf(wxTextBoxAttr) self);
void wxTextBoxAttr_SetPadding(TSelf(wxTextBoxAttr) self, TClass(wxTextAttrDimensions) padding);
TClass(wxTextAttrBorders) wxTextBoxAttr_GetBorder(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrBorder) wxTextBoxAttr_GetLeftBorder(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrBorder) wxTextBoxAttr_GetTopBorder(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrBorder) wxTextBoxAttr_GetRightBorder(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrBorder) wxTextBoxAttr_GetBottomBorder(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetWidth(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetHeight(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetLeft(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetTop(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetRight(TSelf(wxTextBoxAttr) self);
TClass(wxTextAttrDimension) wxTextBoxAttr_GetBottom(TSelf(wxTextBoxAttr) self);
TClass(wxString) wxTextBoxAttr_GetBoxStyleName(TSelf(wxTextBoxAttr) self);
void wxTextBoxAttr_SetBoxStyleName(TSelf(wxTextBoxAttr) self, TClass(wxString) name);

TClassDefExtend(wxRichTextObject, wxObject)

    TClass(wxRichTextObject) wxRichTextObject_GetParent(TSelf(wxRichTextObject) self);
// clang-format on
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
// Borrowed subobject of the object -- never delete the returned pointer. Mutating it
// mutates the object (e.g. SetPropertyLong("Lock", id) as in the richtext sample).
TClass(wxRichTextProperties) wxRichTextObject_GetProperties(TSelf(wxRichTextObject) pObject);
TClass(wxRichTextObject) wxRichTextObject_GetFirstChild(TSelf(wxRichTextObject) self);
TClass(wxRichTextObject) wxRichTextObject_GetNextSibling(TSelf(wxRichTextObject) self);
void wxRichTextObject_GetPosition(TSelf(wxRichTextObject) self, TPointOut(x, y));
void wxRichTextObject_SetPosition(TSelf(wxRichTextObject) self, TPoint(x, y));
void wxRichTextObject_GetSize(TSelf(wxRichTextObject) self, TSizeOut(w, h));
void wxRichTextObject_SetSize(TSelf(wxRichTextObject) self, TSize(w, h));
void wxRichTextObject_GetRect(TSelf(wxRichTextObject) self, TRectOut(x, y, w, h));
void wxRichTextObject_GetRange(TSelf(wxRichTextObject) self, TLongOut start, TLongOut end);
void wxRichTextObject_SetRange(TSelf(wxRichTextObject) self, long start, long end);
void wxRichTextObject_GetAttributes(TSelf(wxRichTextObject) self, TClass(wxRichTextAttr) attr);
void wxRichTextObject_SetAttributes(TSelf(wxRichTextObject) self, TClass(wxRichTextAttr) attr);
TClass(wxString) wxRichTextObject_GetName(TSelf(wxRichTextObject) self);
void wxRichTextObject_SetName(TSelf(wxRichTextObject) self, TClass(wxString) name);
TClass(wxString)
    wxRichTextObject_GetTextForRange(TSelf(wxRichTextObject) self, long start, long end);
TBool wxRichTextObject_IsComposite(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsEmpty(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsTopLevel(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsShown(TSelf(wxRichTextObject) self);
void wxRichTextObject_Show(TSelf(wxRichTextObject) self, TBool show);
void wxRichTextObject_Delete(TSelf(wxRichTextObject) self);

TClassDefExtend(wxRichTextCompositeObject, wxRichTextObject)

    size_t wxRichTextCompositeObject_GetChildCount(TSelf(wxRichTextCompositeObject) self);
TClass(wxRichTextObject)
    wxRichTextCompositeObject_GetChild(TSelf(wxRichTextCompositeObject) self, size_t index);
TClass(wxRichTextObject)
    wxRichTextCompositeObject_GetChildAtPosition(TSelf(wxRichTextCompositeObject) self,
                                                 long position);
size_t wxRichTextCompositeObject_AppendChild(TSelf(wxRichTextCompositeObject) self,
                                             TClass(wxRichTextObject) child);
TBool wxRichTextCompositeObject_InsertChild(TSelf(wxRichTextCompositeObject) self,
                                            TClass(wxRichTextObject) child,
                                            TClass(wxRichTextObject) inFrontOf);
TBool wxRichTextCompositeObject_RemoveChild(TSelf(wxRichTextCompositeObject) self,
                                            TClass(wxRichTextObject) child, TBool deleteChild);
TBool wxRichTextCompositeObject_DeleteChildren(TSelf(wxRichTextCompositeObject) self);
void wxRichTextCompositeObject_Delete(TSelf(wxRichTextCompositeObject) self);

// wxRichTextParagraph / wxRichTextPlainText are the node types a composite
// wxRichTextFieldType rebuilds in UpdateField (wxSamples/src/richtext/richtext.cpp:126-130).
// A composite parent owns the children appended to it: do not Delete a child after
// AppendChild.
TClassDefExtend(wxRichTextParagraph, wxRichTextCompositeObject)

    TClass(wxRichTextParagraph) wxRichTextParagraph_Create();
void wxRichTextParagraph_Delete(TSelf(wxRichTextParagraph) self);

TClassDefExtend(wxRichTextPlainText, wxRichTextObject)

    TClass(wxRichTextPlainText) wxRichTextPlainText_Create(TClass(wxString) text);
void wxRichTextPlainText_Delete(TSelf(wxRichTextPlainText) self);

TClassDefExtend(wxRichTextParagraphLayoutBox, wxRichTextCompositeObject)

    TClass(wxRichTextParagraphLayoutBox)
        wxRichTextParagraphLayoutBox_Create(TClass(wxRichTextObject) parent);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TClass(wxRichTextObject)
    wxRichTextParagraphLayoutBox_GetLeafObjectAtPosition(TSelf(wxRichTextParagraphLayoutBox)
                                                             pObject,
                                                         long position);
void wxRichTextParagraphLayoutBox_Delete(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_Clear(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_Reset(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_AddParagraph(TSelf(wxRichTextParagraphLayoutBox) self,
                                               TClass(wxString) text,
                                               TClass(wxRichTextAttr) paraStyle, TLongOut start,
                                               TLongOut end);
void wxRichTextParagraphLayoutBox_AddParagraphs(TSelf(wxRichTextParagraphLayoutBox) self,
                                                TClass(wxString) text,
                                                TClass(wxRichTextAttr) paraStyle, TLongOut start,
                                                TLongOut end);
void wxRichTextParagraphLayoutBox_AddImage(TSelf(wxRichTextParagraphLayoutBox) self,
                                           TClass(wxImage) image, TClass(wxRichTextAttr) paraStyle,
                                           TLongOut start, TLongOut end);
TClass(wxString) wxRichTextParagraphLayoutBox_GetText(TSelf(wxRichTextParagraphLayoutBox) self);
TBool wxRichTextParagraphLayoutBox_DeleteRange(TSelf(wxRichTextParagraphLayoutBox) self, long start,
                                               long end);
TBool wxRichTextParagraphLayoutBox_SetStyle(TSelf(wxRichTextParagraphLayoutBox) self, long start,
                                            long end, TClass(wxRichTextAttr) style, int flags);
TBool wxRichTextParagraphLayoutBox_GetStyle(TSelf(wxRichTextParagraphLayoutBox) self, long position,
                                            TClass(wxRichTextAttr) style);
TBool wxRichTextParagraphLayoutBox_GetUncombinedStyle(TSelf(wxRichTextParagraphLayoutBox) self,
                                                      long position, TClass(wxRichTextAttr) style);
int wxRichTextParagraphLayoutBox_GetParagraphCount(TSelf(wxRichTextParagraphLayoutBox) self);
TClass(wxString)
    wxRichTextParagraphLayoutBox_GetParagraphText(TSelf(wxRichTextParagraphLayoutBox) self,
                                                  long paragraphNumber);
int wxRichTextParagraphLayoutBox_GetParagraphLength(TSelf(wxRichTextParagraphLayoutBox) self,
                                                    long paragraphNumber);
long wxRichTextParagraphLayoutBox_XYToPosition(TSelf(wxRichTextParagraphLayoutBox) self, long x,
                                               long y);
TBool wxRichTextParagraphLayoutBox_PositionToXY(TSelf(wxRichTextParagraphLayoutBox) self,
                                                long position, TPointOutLong(x, y));
TBool wxRichTextParagraphLayoutBox_SetDefaultStyle(TSelf(wxRichTextParagraphLayoutBox) self,
                                                   TClass(wxRichTextAttr) style);
void wxRichTextParagraphLayoutBox_GetDefaultStyle(TSelf(wxRichTextParagraphLayoutBox) self,
                                                  TClass(wxRichTextAttr) style);
void wxRichTextParagraphLayoutBox_SetBasicStyle(TSelf(wxRichTextParagraphLayoutBox) self,
                                                TClass(wxRichTextAttr) style);
void wxRichTextParagraphLayoutBox_GetBasicStyle(TSelf(wxRichTextParagraphLayoutBox) self,
                                                TClass(wxRichTextAttr) style);
TClass(wxRichTextStyleSheet)
    wxRichTextParagraphLayoutBox_GetStyleSheet(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_SetRichTextCtrl(TSelf(wxRichTextParagraphLayoutBox) self,
                                                  TClass(wxRichTextCtrl) ctrl);
TClass(wxRichTextCtrl)
    wxRichTextParagraphLayoutBox_GetRichTextCtrl(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_SetPartialParagraph(TSelf(wxRichTextParagraphLayoutBox) self,
                                                      TBool partialParagraph);
TBool wxRichTextParagraphLayoutBox_GetPartialParagraph(TSelf(wxRichTextParagraphLayoutBox) self);
void wxRichTextParagraphLayoutBox_UpdateRanges(TSelf(wxRichTextParagraphLayoutBox) self);
TClass(wxRichTextBuffer)
    wxRichTextParagraphLayoutBox_GetBuffer(TSelf(wxRichTextParagraphLayoutBox) self);

TClassDefExtend(wxRichTextBox, wxRichTextParagraphLayoutBox)

    TClass(wxRichTextBox) wxRichTextBox_Create(TClass(wxRichTextObject) parent);
void wxRichTextBox_Delete(TSelf(wxRichTextBox) self);
TClass(wxString) wxRichTextBox_GetXMLNodeName(TSelf(wxRichTextBox) self);

// wxRichTextTable is the real return type of wxRichTextCtrl::WriteTable, so it needs a
// wrapper block of its own for the typed return to resolve in every backend.
TClassDefExtend(wxRichTextTable, wxRichTextBox)

    TClass(wxRichTextTable) wxRichTextTable_Create(TClass(wxRichTextObject) parent);
void wxRichTextTable_Delete(TSelf(wxRichTextTable) self);
int wxRichTextTable_GetRowCount(TSelf(wxRichTextTable) self);
void wxRichTextTable_SetRowCount(TSelf(wxRichTextTable) self, int count);
int wxRichTextTable_GetColumnCount(TSelf(wxRichTextTable) self);
void wxRichTextTable_SetColumnCount(TSelf(wxRichTextTable) self, int count);
// GetCell(row, col) and GetCell(pos) are overloads of one C++ name; they get distinct C
// names below (GetCell / GetCellAtPosition).
TClass(wxRichTextCell) wxRichTextTable_GetCell(TSelf(wxRichTextTable) self, int row, int col);
TClass(wxRichTextCell) wxRichTextTable_GetCellAtPosition(TSelf(wxRichTextTable) self, long pos);
TBool wxRichTextTable_GetCellRowColumnPosition(TSelf(wxRichTextTable) self, long pos,
                                               TPointOut(row, col));
void wxRichTextTable_GetFocusedCell(TSelf(wxRichTextTable) self, TPointOut(row, col));
void wxRichTextTable_ClearTable(TSelf(wxRichTextTable) self);
TBool wxRichTextTable_CreateTable(TSelf(wxRichTextTable) self, int rows, int cols);
TBool wxRichTextTable_DeleteRows(TSelf(wxRichTextTable) self, int startRow, int noRows);
TBool wxRichTextTable_DeleteColumns(TSelf(wxRichTextTable) self, int startCol, int noCols);
TBool wxRichTextTable_AddRows(TSelf(wxRichTextTable) self, int startRow, int noRows,
                              TClass(wxRichTextAttr) attr);
TBool wxRichTextTable_AddColumns(TSelf(wxRichTextTable) self, int startCol, int noCols,
                                 TClass(wxRichTextAttr) attr);
void wxRichTextTable_Copy(TSelf(wxRichTextTable) self, TClass(wxRichTextTable) obj);

// wxRichTextCell is what wxRichTextTable::GetCell returns, so it needs its own block.
// Clear() comes from wxRichTextParagraphLayoutBox and is already bound there.
TClassDefExtend(wxRichTextCell, wxRichTextBox)

    TClass(wxRichTextCell) wxRichTextCell_Create(TClass(wxRichTextObject) parent);
void wxRichTextCell_Delete(TSelf(wxRichTextCell) self);
int wxRichTextCell_GetColSpan(TSelf(wxRichTextCell) self);
void wxRichTextCell_SetColSpan(TSelf(wxRichTextCell) self, int span);
int wxRichTextCell_GetRowSpan(TSelf(wxRichTextCell) self);
void wxRichTextCell_SetRowSpan(TSelf(wxRichTextCell) self, int span);
void wxRichTextCell_Copy(TSelf(wxRichTextCell) self, TClass(wxRichTextCell) obj);

// wxRichTextField is the return type of wxRichTextCtrl::WriteField; paragraph plumbing is
// inherited from wxRichTextParagraphLayoutBox.
TClassDefExtend(wxRichTextField, wxRichTextParagraphLayoutBox)

    TClass(wxRichTextField)
        wxRichTextField_Create(TClass(wxString) fieldType, TClass(wxRichTextObject) parent);
void wxRichTextField_Delete(TSelf(wxRichTextField) self);
void wxRichTextField_SetFieldType(TSelf(wxRichTextField) self, TClass(wxString) fieldType);
TClass(wxString) wxRichTextField_GetFieldType(TSelf(wxRichTextField) self);
TBool wxRichTextField_UpdateField(TSelf(wxRichTextField) self, TClass(wxRichTextBuffer) buffer);
void wxRichTextField_Copy(TSelf(wxRichTextField) self, TClass(wxRichTextField) obj);

// wxRichTextFieldType is abstract (Draw/Layout/GetRangeSize are pure virtual), so there is
// deliberately no factory here: register a concrete subclass such as
// wxRichTextFieldTypeStandard with wxRichTextBuffer_AddFieldType.
TClassDefExtend(wxRichTextFieldType, wxObject)

    void wxRichTextFieldType_SetName(TSelf(wxRichTextFieldType) self, TClass(wxString) name);
TClass(wxString) wxRichTextFieldType_GetName(TSelf(wxRichTextFieldType) self);
void wxRichTextFieldType_Copy(TSelf(wxRichTextFieldType) self,
                              TClass(wxRichTextFieldType) fieldType);

TClassDefExtend(wxRichTextFieldTypeStandard, wxRichTextFieldType)

    TClass(wxRichTextFieldTypeStandard)
        wxRichTextFieldTypeStandard_Create(TClass(wxString) name, TClass(wxString) label,
                                           int displayStyle);
TClass(wxRichTextFieldTypeStandard)
    wxRichTextFieldTypeStandard_CreateWithBitmap(TClass(wxString) name, TClass(wxBitmap) bitmap,
                                                 int displayStyle);
TClass(wxRichTextFieldTypeStandard) wxRichTextFieldTypeStandard_CreateDefault();
void wxRichTextFieldTypeStandard_Delete(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_Copy(TSelf(wxRichTextFieldTypeStandard) self,
                                      TClass(wxRichTextFieldTypeStandard) field);
void wxRichTextFieldTypeStandard_SetLabel(TSelf(wxRichTextFieldTypeStandard) self,
                                          TClass(wxString) label);
TClass(wxString) wxRichTextFieldTypeStandard_GetLabel(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetBitmap(TSelf(wxRichTextFieldTypeStandard) self,
                                           TClass(wxBitmap) bitmap);
// GetBitmap/GetFont return borrowed pointers into the field type, not owned copies.
TClass(wxBitmap) wxRichTextFieldTypeStandard_GetBitmap(TSelf(wxRichTextFieldTypeStandard) self);
int wxRichTextFieldTypeStandard_GetDisplayStyle(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetDisplayStyle(TSelf(wxRichTextFieldTypeStandard) self,
                                                 int displayStyle);
TClass(wxFont) wxRichTextFieldTypeStandard_GetFont(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetFont(TSelf(wxRichTextFieldTypeStandard) self,
                                         TClass(wxFont) font);
void wxRichTextFieldTypeStandard_GetTextColour(TSelf(wxRichTextFieldTypeStandard) self,
                                               TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_SetTextColour(TSelf(wxRichTextFieldTypeStandard) self,
                                               TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_GetBorderColour(TSelf(wxRichTextFieldTypeStandard) self,
                                                 TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_SetBorderColour(TSelf(wxRichTextFieldTypeStandard) self,
                                                 TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_GetBackgroundColour(TSelf(wxRichTextFieldTypeStandard) self,
                                                     TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_SetBackgroundColour(TSelf(wxRichTextFieldTypeStandard) self,
                                                     TClass(wxColour) colour);
void wxRichTextFieldTypeStandard_SetVerticalPadding(TSelf(wxRichTextFieldTypeStandard) self,
                                                    int padding);
int wxRichTextFieldTypeStandard_GetVerticalPadding(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetHorizontalPadding(TSelf(wxRichTextFieldTypeStandard) self,
                                                      int padding);
int wxRichTextFieldTypeStandard_GetHorizontalPadding(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetHorizontalMargin(TSelf(wxRichTextFieldTypeStandard) self,
                                                     int margin);
int wxRichTextFieldTypeStandard_GetHorizontalMargin(TSelf(wxRichTextFieldTypeStandard) self);
void wxRichTextFieldTypeStandard_SetVerticalMargin(TSelf(wxRichTextFieldTypeStandard) self,
                                                   int margin);
int wxRichTextFieldTypeStandard_GetVerticalMargin(TSelf(wxRichTextFieldTypeStandard) self);

// wxRichTextDrawingHandler is abstract too (all virtual hooks are pure); only the shared
// name accessors are exposed. A callback-driven subclass is a separate follow-up.
TClassDefExtend(wxRichTextDrawingHandler, wxObject)

    void wxRichTextDrawingHandler_SetName(TSelf(wxRichTextDrawingHandler) self,
                                          TClass(wxString) name);
TClass(wxString) wxRichTextDrawingHandler_GetName(TSelf(wxRichTextDrawingHandler) self);

TClassDefExtend(wxRichTextImage, wxRichTextObject)

    TClass(wxRichTextImage) wxRichTextImage_Create(TClass(wxRichTextObject) parent);
TClass(wxRichTextImage)
    wxRichTextImage_CreateFromImage(TClass(wxImage) image, TClass(wxRichTextObject) parent,
                                    TClass(wxRichTextAttr) charStyle);
TClass(wxRichTextImage)
    wxRichTextImage_CreateFromImageBlock(TClass(wxRichTextImageBlock) imageBlock,
                                         TClass(wxRichTextObject) parent,
                                         TClass(wxRichTextAttr) charStyle);
void wxRichTextImage_Delete(TSelf(wxRichTextImage) self);
void wxRichTextImage_GetImageCache(TSelf(wxRichTextImage) self, TClass(wxBitmap) bitmap);
void wxRichTextImage_SetImageCache(TSelf(wxRichTextImage) self, TClass(wxBitmap) bitmap);
TClass(wxRichTextImageBlock) wxRichTextImage_GetImageBlock(TSelf(wxRichTextImage) self);
void wxRichTextImage_GetOriginalImageSize(TSelf(wxRichTextImage) self, TSizeOut(w, h));
void wxRichTextImage_SetOriginalImageSize(TSelf(wxRichTextImage) self, TSize(w, h));
int wxRichTextImage_GetImageState(TSelf(wxRichTextImage) self);
void wxRichTextImage_SetImageState(TSelf(wxRichTextImage) self, int state);

TClassDef(wxRichTextImageBlock)

    TClass(wxRichTextImageBlock) wxRichTextImageBlock_Create();
void wxRichTextImageBlock_Delete(TSelf(wxRichTextImageBlock) self);
void wxRichTextImageBlock_Clear(TSelf(wxRichTextImageBlock) self);
TBool wxRichTextImageBlock_IsOk(TSelf(wxRichTextImageBlock) self);
size_t wxRichTextImageBlock_GetDataSize(TSelf(wxRichTextImageBlock) self);

TClassDefExtend(wxRichTextBuffer, wxRichTextParagraphLayoutBox)

    TClass(wxRichTextBuffer) wxRichTextBuffer_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxRichTextBuffer_AddHandler(void* handler);
// Field-type / drawing-handler registries. The registry takes ownership of the object, so
// do not Delete it after registering it here.
void wxRichTextBuffer_AddFieldType(TClass(wxRichTextFieldType) fieldType);
TBool wxRichTextBuffer_RemoveFieldType(TClass(wxString) name);
TClass(wxRichTextFieldType) wxRichTextBuffer_FindFieldType(TClass(wxString) name);
void wxRichTextBuffer_AddDrawingHandler(TClass(wxRichTextDrawingHandler) handler);
void wxRichTextBuffer_InsertDrawingHandler(TClass(wxRichTextDrawingHandler) handler);
TBool wxRichTextBuffer_RemoveDrawingHandler(TClass(wxString) name);
TClass(wxRichTextDrawingHandler) wxRichTextBuffer_FindDrawingHandler(TClass(wxString) name);
void wxRichTextBuffer_Delete(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_AddParagraph(TSelf(wxRichTextBuffer) self, TClass(wxString) text,
                                   TClass(wxRichTextAttr) paraStyle, TLongOut start, TLongOut end);
TBool wxRichTextBuffer_DeleteRange(TSelf(wxRichTextBuffer) self, long start, long end);
void wxRichTextBuffer_GetRange(TSelf(wxRichTextBuffer) self, TLongOut start, TLongOut end);
TClass(wxString) wxRichTextBuffer_GetText(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_Clear(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_LoadFile(TSelf(wxRichTextBuffer) self, TClass(wxString) filename, int type);
TBool wxRichTextBuffer_SaveFile(TSelf(wxRichTextBuffer) self, TClass(wxString) filename, int type);
void wxRichTextBuffer_ResetAndClearCommands(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_SetStyleSheet(TSelf(wxRichTextBuffer) self,
                                    TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet) wxRichTextBuffer_GetStyleSheet(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_SetStyleSheetAndNotify(TSelf(wxRichTextBuffer) self,
                                              TClass(wxRichTextStyleSheet) sheet);
TBool wxRichTextBuffer_PushStyleSheet(TSelf(wxRichTextBuffer) self,
                                      TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet) wxRichTextBuffer_PopStyleSheet(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_SetHandlerFlags(TSelf(wxRichTextBuffer) self, int flags);
int wxRichTextBuffer_GetHandlerFlags(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_SetFontScale(TSelf(wxRichTextBuffer) self, double fontScale);
double wxRichTextBuffer_GetFontScale(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_SetDimensionScale(TSelf(wxRichTextBuffer) self, double dimScale);
double wxRichTextBuffer_GetDimensionScale(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_BeginBatchUndo(TSelf(wxRichTextBuffer) self, TClass(wxString) cmdName);
TBool wxRichTextBuffer_EndBatchUndo(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_BatchingUndo(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_BeginSuppressUndo(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndSuppressUndo(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_SuppressingUndo(TSelf(wxRichTextBuffer) self);
TClass(wxString)
    wxRichTextBuffer_GetExtWildcard(TBool combine, TBool save, TClass(wxArrayInt) types);

TClassDefExtend(wxRichTextFileHandler, wxObject)

    TClass(wxString) wxRichTextFileHandler_GetName(TSelf(wxRichTextFileHandler) self);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxRichTextFileHandler_SaveFile(TSelf(wxRichTextFileHandler) pObject, void* buffer,
                                     TClass(wxOutputStream) stream);
void wxRichTextFileHandler_SetName(TSelf(wxRichTextFileHandler) self, TClass(wxString) name);
TClass(wxString) wxRichTextFileHandler_GetExtension(TSelf(wxRichTextFileHandler) self);
void wxRichTextFileHandler_SetExtension(TSelf(wxRichTextFileHandler) self, TClass(wxString) ext);
int wxRichTextFileHandler_GetType(TSelf(wxRichTextFileHandler) self);
void wxRichTextFileHandler_SetType(TSelf(wxRichTextFileHandler) self, int type);
int wxRichTextFileHandler_GetFlags(TSelf(wxRichTextFileHandler) self);
void wxRichTextFileHandler_SetFlags(TSelf(wxRichTextFileHandler) self, int flags);
void wxRichTextFileHandler_SetEncoding(TSelf(wxRichTextFileHandler) self,
                                       TClass(wxString) encoding);
TClass(wxString) wxRichTextFileHandler_GetEncoding(TSelf(wxRichTextFileHandler) self);
TBool wxRichTextFileHandler_CanHandle(TSelf(wxRichTextFileHandler) self, TClass(wxString) filename);
TBool wxRichTextFileHandler_CanLoad(TSelf(wxRichTextFileHandler) self);
TBool wxRichTextFileHandler_CanSave(TSelf(wxRichTextFileHandler) self);
TBool wxRichTextFileHandler_IsVisible(TSelf(wxRichTextFileHandler) self);
void wxRichTextFileHandler_SetVisible(TSelf(wxRichTextFileHandler) self, TBool visible);
void wxRichTextFileHandler_Delete(TSelf(wxRichTextFileHandler) self);

TClassDefExtend(wxRichTextXMLHandler, wxRichTextFileHandler)

    TClass(wxRichTextXMLHandler)
        wxRichTextXMLHandler_Create(TClass(wxString) name, TClass(wxString) ext, int type);
void wxRichTextXMLHandler_Delete(TSelf(wxRichTextXMLHandler) self);

TClassDefExtend(wxRichTextHTMLHandler, wxRichTextFileHandler)

    TClass(wxRichTextHTMLHandler)
        wxRichTextHTMLHandler_Create(TClass(wxString) name, TClass(wxString) ext, int type);
void wxRichTextHTMLHandler_Delete(TSelf(wxRichTextHTMLHandler) self);
TBool wxRichTextHTMLHandler_CanHandle(TSelf(wxRichTextHTMLHandler) self, TClass(wxString) filename);
void wxRichTextHTMLHandler_ClearTemporaryImageLocations(TSelf(wxRichTextHTMLHandler) self);
TBool wxRichTextHTMLHandler_DeleteTemporaryImages(TSelf(wxRichTextHTMLHandler) self);
void wxRichTextHTMLHandler_SetTempDir(TSelf(wxRichTextHTMLHandler) self, TClass(wxString) tempDir);
TClass(wxString) wxRichTextHTMLHandler_GetTempDir(TSelf(wxRichTextHTMLHandler) self);
void wxRichTextHTMLHandler_SetFontSizeMapping(TSelf(wxRichTextHTMLHandler) self,
                                              TClass(wxArrayInt) mapping);
TClassOwned(wxArrayInt) wxRichTextHTMLHandler_GetFontSizeMapping(TSelf(wxRichTextHTMLHandler) self);

TClassDefExtend(wxRichTextEvent, wxNotifyEvent)

    long wxRichTextEvent_GetPosition(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetPosition(TSelf(wxRichTextEvent) self, long position);
int wxRichTextEvent_GetFlags(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetFlags(TSelf(wxRichTextEvent) self, int flags);
TClass(wxRichTextStyleSheet) wxRichTextEvent_GetOldStyleSheet(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetOldStyleSheet(TSelf(wxRichTextEvent) self,
                                      TClass(wxRichTextStyleSheet) sheet);
TClass(wxRichTextStyleSheet) wxRichTextEvent_GetNewStyleSheet(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetNewStyleSheet(TSelf(wxRichTextEvent) self,
                                      TClass(wxRichTextStyleSheet) sheet);
void wxRichTextEvent_GetRange(TSelf(wxRichTextEvent) self, TLongOut start, TLongOut end);
void wxRichTextEvent_SetRange(TSelf(wxRichTextEvent) self, long start, long end);
int wxRichTextEvent_GetCharacter(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetCharacter(TSelf(wxRichTextEvent) self, int character);
TClass(wxRichTextParagraphLayoutBox) wxRichTextEvent_GetContainer(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetContainer(TSelf(wxRichTextEvent) self,
                                  TClass(wxRichTextParagraphLayoutBox) container);
TClass(wxRichTextParagraphLayoutBox) wxRichTextEvent_GetOldContainer(TSelf(wxRichTextEvent) self);
void wxRichTextEvent_SetOldContainer(TSelf(wxRichTextEvent) self,
                                     TClass(wxRichTextParagraphLayoutBox) container);

TClassDefExtend(wxRichTextCtrl, wxControl)

    TClass(wxRichTextBuffer) wxRichTextCtrl_GetBuffer(TSelf(wxRichTextCtrl) self);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxRichTextCtrl_BeginSuppressUndo(TSelf(wxRichTextCtrl) pObject);
TBool wxRichTextCtrl_EndSuppressUndo(TSelf(wxRichTextCtrl) pObject);
TClass(wxCommandProcessor) wxRichTextCtrl_GetCommandProcessor(TSelf(wxRichTextCtrl) pObject);
TClass(wxRichTextField)
    wxRichTextCtrl_WriteField(TSelf(wxRichTextCtrl) pObject, TClass(wxString) fieldType,
                              TClass(wxRichTextProperties) properties,
                              TClass(wxRichTextAttr) textAttr);
TClass(wxRichTextTable)
    wxRichTextCtrl_WriteTable(TSelf(wxRichTextCtrl) pObject, int rows, int cols,
                              TClass(wxRichTextAttr) tableAttr, TClass(wxRichTextAttr) cellAttr);
TClass(wxRichTextBox)
    wxRichTextCtrl_WriteTextBox(TSelf(wxRichTextCtrl) pObject, TClass(wxRichTextAttr) textAttr);
TClass(wxRichTextParagraphLayoutBox) wxRichTextCtrl_GetFocusObject(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_SetFocusObject(TSelf(wxRichTextCtrl) self,
                                    TClass(wxRichTextParagraphLayoutBox) obj,
                                    TBool setCaretPosition);
TBool wxRichTextCtrl_IsSingleLine(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsMultiLine(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_HasSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_HasUnfocusedSelection(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_GetSelectionRange(TSelf(wxRichTextCtrl) self, TLongOut start, TLongOut end);
void wxRichTextCtrl_SetSelectionRange(TSelf(wxRichTextCtrl) self, long start, long end);
void wxRichTextCtrl_GetInternalSelectionRange(TSelf(wxRichTextCtrl) self, TLongOut start,
                                              TLongOut end);
void wxRichTextCtrl_SetInternalSelectionRange(TSelf(wxRichTextCtrl) self, long start, long end);
TBool wxRichTextCtrl_SelectWord(TSelf(wxRichTextCtrl) self, long position);
long wxRichTextCtrl_GetDelayedLayoutThreshold(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetDelayedLayoutThreshold(TSelf(wxRichTextCtrl) self, long threshold);
TBool wxRichTextCtrl_GetFullLayoutRequired(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetFullLayoutRequired(TSelf(wxRichTextCtrl) self, TBool required);
long wxRichTextCtrl_GetFullLayoutSavedPosition(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetFullLayoutSavedPosition(TSelf(wxRichTextCtrl) self, long position);
TBool wxRichTextCtrl_GetCaretAtLineStart(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetCaretAtLineStart(TSelf(wxRichTextCtrl) self, TBool atStart);
TBool wxRichTextCtrl_GetVerticalScrollbarEnabled(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableVerticalScrollbar(TSelf(wxRichTextCtrl) self, TBool enable);
TBool wxRichTextCtrl_GetVirtualAttributesEnabled(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableVirtualAttributes(TSelf(wxRichTextCtrl) self, TBool enable);
double wxRichTextCtrl_GetFontScale(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetFontScale(TSelf(wxRichTextCtrl) self, double fontScale, TBool refresh);
double wxRichTextCtrl_GetDimensionScale(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetDimensionScale(TSelf(wxRichTextCtrl) self, double dimScale, TBool refresh);
double wxRichTextCtrl_GetScale(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetScale(TSelf(wxRichTextCtrl) self, double scale, TBool refresh);
void wxRichTextCtrl_GetBasicStyle(TSelf(wxRichTextCtrl) self, TClass(wxRichTextAttr) style);
void wxRichTextCtrl_SetBasicStyle(TSelf(wxRichTextCtrl) self, TClass(wxRichTextAttr) style);
void wxRichTextCtrl_GetDefaultStyleEx(TSelf(wxRichTextCtrl) self, TClass(wxRichTextAttr) style);
int wxRichTextCtrl_GetHandlerFlags(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetHandlerFlags(TSelf(wxRichTextCtrl) self, int flags);
TClass(wxRichTextStyleSheet) wxRichTextCtrl_GetStyleSheet(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetStyleSheet(TSelf(wxRichTextCtrl) self,
                                  TClass(wxRichTextStyleSheet) styleSheet);
TBool wxRichTextCtrl_PushStyleSheet(TSelf(wxRichTextCtrl) self,
                                    TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet) wxRichTextCtrl_PopStyleSheet(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_ApplyStyleSheet(TSelf(wxRichTextCtrl) self,
                                     TClass(wxRichTextStyleSheet) styleSheet);
TBool wxRichTextCtrl_SetDefaultStyleToCursorStyle(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_AddParagraph(TSelf(wxRichTextCtrl) self, TClass(wxString) text, TLongOut start,
                                 TLongOut end);
void wxRichTextCtrl_AddImage(TSelf(wxRichTextCtrl) self, TClass(wxImage) image, TLongOut start,
                             TLongOut end);
TBool wxRichTextCtrl_WriteImageBitmap(TSelf(wxRichTextCtrl) self, TClass(wxBitmap) bitmap,
                                      int bitmapType, TClass(wxRichTextAttr) textAttr);
TBool wxRichTextCtrl_WriteImageBlock(TSelf(wxRichTextCtrl) self,
                                     TClass(wxRichTextImageBlock) imageBlock,
                                     TClass(wxRichTextAttr) textAttr);
TBool wxRichTextCtrl_DeleteRange(TSelf(wxRichTextCtrl) self, long start, long end);
TBool wxRichTextCtrl_SetStyleEx(TSelf(wxRichTextCtrl) self, long start, long end,
                                TClass(wxRichTextAttr) style, int flags);
TBool wxRichTextCtrl_GetUncombinedStyle(TSelf(wxRichTextCtrl) self, long position,
                                        TClass(wxRichTextAttr) style);
TBool wxRichTextCtrl_GetStyleForRange(TSelf(wxRichTextCtrl) self, long start, long end,
                                      TClass(wxRichTextAttr) style);
TBool wxRichTextCtrl_BeginStyle(TSelf(wxRichTextCtrl) self, TClass(wxRichTextAttr) style);
TBool wxRichTextCtrl_EndStyle(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_EndAllStyles(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginCharacterStyle(TSelf(wxRichTextCtrl) self, TClass(wxString) name);
TBool wxRichTextCtrl_EndCharacterStyle(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginParagraphStyle(TSelf(wxRichTextCtrl) self, TClass(wxString) name);
TBool wxRichTextCtrl_EndParagraphStyle(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginListStyle(TSelf(wxRichTextCtrl) self, TClass(wxString) name, int level,
                                    int number);
TBool wxRichTextCtrl_EndListStyle(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_SetListStyle(TSelf(wxRichTextCtrl) self, long start, long end,
                                  TClass(wxString) defName, int flags, int startFrom,
                                  int specifiedLevel);
TBool wxRichTextCtrl_ClearListStyle(TSelf(wxRichTextCtrl) self, long start, long end, int flags);
TBool wxRichTextCtrl_NumberList(TSelf(wxRichTextCtrl) self, long start, long end,
                                TClass(wxString) defName, int flags, int startFrom,
                                int specifiedLevel);
TBool wxRichTextCtrl_PromoteList(TSelf(wxRichTextCtrl) self, int promoteBy, long start, long end,
                                 TClass(wxString) defName, int flags, int specifiedLevel);
TBool wxRichTextCtrl_ApplyStyle(TSelf(wxRichTextCtrl) self, TClass(wxRichTextStyleDefinition) def);
TBool wxRichTextCtrl_MoveCaret(TSelf(wxRichTextCtrl) self, long position, TBool showAtLineStart);
TBool wxRichTextCtrl_MoveRight(TSelf(wxRichTextCtrl) self, int noPositions, int flags);
TBool wxRichTextCtrl_MoveLeft(TSelf(wxRichTextCtrl) self, int noPositions, int flags);
TBool wxRichTextCtrl_MoveUp(TSelf(wxRichTextCtrl) self, int noLines, int flags);
TBool wxRichTextCtrl_MoveDown(TSelf(wxRichTextCtrl) self, int noLines, int flags);
TBool wxRichTextCtrl_MoveToLineEnd(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_MoveToLineStart(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_MoveToParagraphEnd(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_MoveToParagraphStart(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_MoveHome(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_MoveEnd(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_PageUp(TSelf(wxRichTextCtrl) self, int noPages, int flags);
TBool wxRichTextCtrl_PageDown(TSelf(wxRichTextCtrl) self, int noPages, int flags);
TBool wxRichTextCtrl_WordLeft(TSelf(wxRichTextCtrl) self, int noPages, int flags);
TBool wxRichTextCtrl_WordRight(TSelf(wxRichTextCtrl) self, int noPages, int flags);
TBool wxRichTextCtrl_IsSelectionBold(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsSelectionItalics(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsSelectionUnderlined(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_DoesSelectionHaveTextEffectFlag(TSelf(wxRichTextCtrl) self, int flag);
TBool wxRichTextCtrl_IsSelectionAligned(TSelf(wxRichTextCtrl) self, int alignment);
TBool wxRichTextCtrl_ApplyBoldToSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_ApplyItalicToSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_ApplyUnderlineToSelection(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_ApplyTextEffectToSelection(TSelf(wxRichTextCtrl) self, int flags);
TBool wxRichTextCtrl_ApplyAlignmentToSelection(TSelf(wxRichTextCtrl) self, int alignment);
TBool wxRichTextCtrl_ShowContextMenu(TSelf(wxRichTextCtrl) self, TClass(wxMenu) menu, TPoint(x, y),
                                     TBool addPropertyCommands);
int wxRichTextCtrl_PrepareContextMenu(TSelf(wxRichTextCtrl) self, TClass(wxMenu) menu, TPoint(x, y),
                                      TBool addPropertyCommands);
void wxRichTextCtrl_SetContextMenu(TSelf(wxRichTextCtrl) self, TClass(wxMenu) menu);
TClass(wxMenu) wxRichTextCtrl_GetContextMenu(TSelf(wxRichTextCtrl) self);
long wxRichTextCtrl_GetSelectionAnchor(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetSelectionAnchor(TSelf(wxRichTextCtrl) self, long anchor);
TClass(wxRichTextObject) wxRichTextCtrl_GetSelectionAnchorObject(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Freeze(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_Thaw(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsFrozen(TSelf(wxRichTextCtrl) self);
int wxRichTextCtrl_HitTest(TSelf(wxRichTextCtrl) self, TPoint(x, y), TLongOut position);
void wxRichTextCtrl_SetCaretPosition(TSelf(wxRichTextCtrl) self, long position,
                                     TBool showAtLineStart);
long wxRichTextCtrl_GetAdjustedCaretPosition(TSelf(wxRichTextCtrl) self, long caretPosition);
long wxRichTextCtrl_GetCaretPosition(TSelf(wxRichTextCtrl) self);
// wxTextEntryBase::SetMargins is not reachable through wxTextEntry_SetMargins:
// wxRichTextCtrl derives wxControl -> wxTextCtrlIface -> wxTextEntryBase, which is a
// different class, so passing a wxRichTextCtrl where a wxTextEntry is declared would
// need a downcast the binding cannot perform.
TBool wxRichTextCtrl_SetMargins(TSelf(wxRichTextCtrl) self, int left, int top);
long wxRichTextCtrl_FindNextWordPosition(TSelf(wxRichTextCtrl) self, int direction);
TBool wxRichTextCtrl_IsPositionVisible(TSelf(wxRichTextCtrl) self, long position);
long wxRichTextCtrl_GetFirstVisiblePosition(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_GetFirstVisiblePoint(TSelf(wxRichTextCtrl) self, TPointOut(x, y));

TClassDefExtend(wxRichTextHeaderFooterData, wxObject)

    TClass(wxRichTextHeaderFooterData) wxRichTextHeaderFooterData_Create();
void wxRichTextHeaderFooterData_Delete(TSelf(wxRichTextHeaderFooterData) self);
void wxRichTextHeaderFooterData_SetHeaderText(TSelf(wxRichTextHeaderFooterData) self,
                                              TClass(wxString) text, int page, int location);
TClass(wxString) wxRichTextHeaderFooterData_GetHeaderText(TSelf(wxRichTextHeaderFooterData) self,
                                                          int page, int location);
void wxRichTextHeaderFooterData_SetFooterText(TSelf(wxRichTextHeaderFooterData) self,
                                              TClass(wxString) text, int page, int location);
TClass(wxString) wxRichTextHeaderFooterData_GetFooterText(TSelf(wxRichTextHeaderFooterData) self,
                                                          int page, int location);
void wxRichTextHeaderFooterData_SetText(TSelf(wxRichTextHeaderFooterData) self,
                                        TClass(wxString) text, int headerFooter, int page,
                                        int location);
TClass(wxString) wxRichTextHeaderFooterData_GetText(TSelf(wxRichTextHeaderFooterData) self,
                                                    int headerFooter, int page, int location);
void wxRichTextHeaderFooterData_SetMargins(TSelf(wxRichTextHeaderFooterData) self, int headerMargin,
                                           int footerMargin);
int wxRichTextHeaderFooterData_GetHeaderMargin(TSelf(wxRichTextHeaderFooterData) self);
int wxRichTextHeaderFooterData_GetFooterMargin(TSelf(wxRichTextHeaderFooterData) self);
void wxRichTextHeaderFooterData_SetShowOnFirstPage(TSelf(wxRichTextHeaderFooterData) self,
                                                   TBool showOnFirstPage);
TBool wxRichTextHeaderFooterData_GetShowOnFirstPage(TSelf(wxRichTextHeaderFooterData) self);
void wxRichTextHeaderFooterData_Clear(TSelf(wxRichTextHeaderFooterData) self);
void wxRichTextHeaderFooterData_SetFont(TSelf(wxRichTextHeaderFooterData) self,
                                        TClass(wxFont) font);
void wxRichTextHeaderFooterData_GetFont(TSelf(wxRichTextHeaderFooterData) self,
                                        TClass(wxFont) font);
void wxRichTextHeaderFooterData_SetTextColour(TSelf(wxRichTextHeaderFooterData) self,
                                              TClass(wxColour) colour);
void wxRichTextHeaderFooterData_GetTextColour(TSelf(wxRichTextHeaderFooterData) self,
                                              TClass(wxColour) colour);

TClassDefExtend(wxRichTextPrinting, wxObject)

    TClass(wxRichTextPrinting)
        wxRichTextPrinting_Create(TClass(wxString) name, TClass(wxWindow) parentWindow);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
TBool wxRichTextPrinting_PreviewBuffer(TSelf(wxRichTextPrinting) pObject,
                                       TClass(wxRichTextBuffer) buffer);
TBool wxRichTextPrinting_PrintBuffer(TSelf(wxRichTextPrinting) pObject,
                                     TClass(wxRichTextBuffer) buffer, TBool showPrintDialog);
void wxRichTextPrinting_Delete(TSelf(wxRichTextPrinting) self);
TBool wxRichTextPrinting_PreviewFile(TSelf(wxRichTextPrinting) self, TClass(wxString) richTextFile);
TBool wxRichTextPrinting_PrintFile(TSelf(wxRichTextPrinting) self, TClass(wxString) richTextFile,
                                   TBool showPrintDialog);
void wxRichTextPrinting_PageSetup(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetHeaderFooterData(TSelf(wxRichTextPrinting) self,
                                            TClass(wxRichTextHeaderFooterData) data);
void wxRichTextPrinting_GetHeaderFooterData(TSelf(wxRichTextPrinting) self,
                                            TClass(wxRichTextHeaderFooterData) data);
void wxRichTextPrinting_SetHeaderText(TSelf(wxRichTextPrinting) self, TClass(wxString) text,
                                      int page, int location);
TClass(wxString)
    wxRichTextPrinting_GetHeaderText(TSelf(wxRichTextPrinting) self, int page, int location);
void wxRichTextPrinting_SetFooterText(TSelf(wxRichTextPrinting) self, TClass(wxString) text,
                                      int page, int location);
TClass(wxString)
    wxRichTextPrinting_GetFooterText(TSelf(wxRichTextPrinting) self, int page, int location);
void wxRichTextPrinting_SetShowOnFirstPage(TSelf(wxRichTextPrinting) self, TBool show);
void wxRichTextPrinting_SetHeaderFooterFont(TSelf(wxRichTextPrinting) self, TClass(wxFont) font);
void wxRichTextPrinting_SetHeaderFooterTextColour(TSelf(wxRichTextPrinting) self,
                                                  TClass(wxColour) colour);
TClass(wxPrintData) wxRichTextPrinting_GetPrintData(TSelf(wxRichTextPrinting) self);
TClass(wxPageSetupDialogData) wxRichTextPrinting_GetPageSetupData(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetPrintData(TSelf(wxRichTextPrinting) self, TClass(wxPrintData) printData);
void wxRichTextPrinting_SetPageSetupData(TSelf(wxRichTextPrinting) self,
                                         TClass(wxPageSetupDialogData) pageSetupData);
void wxRichTextPrinting_SetRichTextBufferPreview(TSelf(wxRichTextPrinting) self,
                                                 TClass(wxRichTextBuffer) buffer);
TClass(wxRichTextBuffer)
    wxRichTextPrinting_GetRichTextBufferPreview(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetRichTextBufferPrinting(TSelf(wxRichTextPrinting) self,
                                                  TClass(wxRichTextBuffer) buffer);
TClass(wxRichTextBuffer)
    wxRichTextPrinting_GetRichTextBufferPrinting(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetParentWindow(TSelf(wxRichTextPrinting) self, TClass(wxWindow) parent);
TClass(wxWindow) wxRichTextPrinting_GetParentWindow(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetTitle(TSelf(wxRichTextPrinting) self, TClass(wxString) title);
TClass(wxString) wxRichTextPrinting_GetTitle(TSelf(wxRichTextPrinting) self);
void wxRichTextPrinting_SetPreviewRect(TSelf(wxRichTextPrinting) self, TRect(x, y, w, h));
void wxRichTextPrinting_GetPreviewRect(TSelf(wxRichTextPrinting) self, TRectOut(x, y, w, h));

TClassDefExtend(wxSymbolPickerDialog, wxDialog)

    TClass(wxSymbolPickerDialog)
        wxSymbolPickerDialog_Create(TClass(wxString) symbol, TClass(wxString) fontName,
                                    TClass(wxString) normalTextFont, TClass(wxWindow) parent,
                                    int id, TClass(wxString) caption, TRect(x, y, w, h),
                                    long style);
void wxSymbolPickerDialog_Delete(TSelf(wxSymbolPickerDialog) self);
int wxSymbolPickerDialog_GetSymbolChar(TSelf(wxSymbolPickerDialog) self);
TBool wxSymbolPickerDialog_HasSelection(TSelf(wxSymbolPickerDialog) self);
TBool wxSymbolPickerDialog_UseNormalFont(TSelf(wxSymbolPickerDialog) self);
void wxSymbolPickerDialog_SetUnicodeMode(TSelf(wxSymbolPickerDialog) self, TBool unicodeMode);
void wxSymbolPickerDialog_ShowAtSubset(TSelf(wxSymbolPickerDialog) self);
TClass(wxString) wxSymbolPickerDialog_GetSymbol(TSelf(wxSymbolPickerDialog) self);
void wxSymbolPickerDialog_SetSymbol(TSelf(wxSymbolPickerDialog) self, TClass(wxString) symbol);
TClass(wxString) wxSymbolPickerDialog_GetFontName(TSelf(wxSymbolPickerDialog) self);
void wxSymbolPickerDialog_SetFontName(TSelf(wxSymbolPickerDialog) self, TClass(wxString) fontName);
TBool wxSymbolPickerDialog_GetFromUnicode(TSelf(wxSymbolPickerDialog) self);
void wxSymbolPickerDialog_SetFromUnicode(TSelf(wxSymbolPickerDialog) self, TBool fromUnicode);
TClass(wxString) wxSymbolPickerDialog_GetNormalTextFontName(TSelf(wxSymbolPickerDialog) self);
void wxSymbolPickerDialog_SetNormalTextFontName(TSelf(wxSymbolPickerDialog) self,
                                                TClass(wxString) fontName);

TClassDefExtend(wxRichTextFormattingDialog, wxPropertySheetDialog)

    TClass(wxRichTextFormattingDialog)
        wxRichTextFormattingDialog_Create(long flags, TClass(wxWindow) parent,
                                          TClass(wxString) title, int id, TRect(x, y, w, h),
                                          long style);
void wxRichTextFormattingDialog_Delete(TSelf(wxRichTextFormattingDialog) self);
TBool wxRichTextFormattingDialog_GetStyle(TSelf(wxRichTextFormattingDialog) self,
                                          TClass(wxRichTextCtrl) ctrl, long start, long end);
TBool wxRichTextFormattingDialog_SetStyle(TSelf(wxRichTextFormattingDialog) self,
                                          TClass(wxRichTextAttr) style, TBool update);
TBool wxRichTextFormattingDialog_SetStyleDefinition(TSelf(wxRichTextFormattingDialog) self,
                                                    TClass(wxRichTextStyleDefinition) styleDef,
                                                    TClass(wxRichTextStyleSheet) sheet,
                                                    TBool update);
TClass(wxRichTextStyleDefinition)
    wxRichTextFormattingDialog_GetStyleDefinition(TSelf(wxRichTextFormattingDialog) self);
TClass(wxRichTextStyleSheet)
    wxRichTextFormattingDialog_GetStyleSheet(TSelf(wxRichTextFormattingDialog) self);
TBool wxRichTextFormattingDialog_UpdateDisplay(TSelf(wxRichTextFormattingDialog) self);
TBool wxRichTextFormattingDialog_ApplyStyle(TSelf(wxRichTextFormattingDialog) self,
                                            TClass(wxRichTextCtrl) ctrl, long start, long end,
                                            int flags);
TBool wxRichTextFormattingDialog_ApplyStyleToCtrl(TSelf(wxRichTextFormattingDialog) self,
                                                  TClass(wxRichTextCtrl) ctrl, int flags);
void wxRichTextFormattingDialog_GetAttributes(TSelf(wxRichTextFormattingDialog) self,
                                              TClass(wxRichTextAttr) attr);
void wxRichTextFormattingDialog_SetAttributes(TSelf(wxRichTextFormattingDialog) self,
                                              TClass(wxRichTextAttr) attr);
void wxRichTextFormattingDialog_SetOptions(TSelf(wxRichTextFormattingDialog) self, int options);
int wxRichTextFormattingDialog_GetOptions(TSelf(wxRichTextFormattingDialog) self);
TBool wxRichTextFormattingDialog_HasOption(TSelf(wxRichTextFormattingDialog) self, int option);
TClass(wxRichTextObject)
    wxRichTextFormattingDialog_GetObject(TSelf(wxRichTextFormattingDialog) self);
void wxRichTextFormattingDialog_SetObject(TSelf(wxRichTextFormattingDialog) self,
                                          TClass(wxRichTextObject) obj);
TBool wxRichTextFormattingDialog_TransferDataToWindow(TSelf(wxRichTextFormattingDialog) self);
TBool wxRichTextFormattingDialog_TransferDataFromWindow(TSelf(wxRichTextFormattingDialog) self);

TClassDefExtend(wxRichTextStyleOrganiserDialog, wxDialog)

    TClass(wxRichTextStyleOrganiserDialog)
        wxRichTextStyleOrganiserDialog_Create(int flags, TClass(wxRichTextStyleSheet) sheet,
                                              TClass(wxRichTextCtrl) ctrl, TClass(wxWindow) parent,
                                              int id, TClass(wxString) caption, TRect(x, y, w, h),
                                              long style);
void wxRichTextStyleOrganiserDialog_Delete(TSelf(wxRichTextStyleOrganiserDialog) self);
void wxRichTextStyleOrganiserDialog_SetStyleSheet(TSelf(wxRichTextStyleOrganiserDialog) self,
                                                  TClass(wxRichTextStyleSheet) sheet);
TClass(wxRichTextStyleSheet)
    wxRichTextStyleOrganiserDialog_GetStyleSheet(TSelf(wxRichTextStyleOrganiserDialog) self);
void wxRichTextStyleOrganiserDialog_SetRichTextCtrl(TSelf(wxRichTextStyleOrganiserDialog) self,
                                                    TClass(wxRichTextCtrl) ctrl);
TClass(wxRichTextCtrl)
    wxRichTextStyleOrganiserDialog_GetRichTextCtrl(TSelf(wxRichTextStyleOrganiserDialog) self);
void wxRichTextStyleOrganiserDialog_SetFlags(TSelf(wxRichTextStyleOrganiserDialog) self, int flags);
int wxRichTextStyleOrganiserDialog_GetFlags(TSelf(wxRichTextStyleOrganiserDialog) self);
void wxRichTextStyleOrganiserDialog_ShowPreview(TSelf(wxRichTextStyleOrganiserDialog) self,
                                                int sel);
void wxRichTextStyleOrganiserDialog_ClearPreview(TSelf(wxRichTextStyleOrganiserDialog) self);
TBool wxRichTextStyleOrganiserDialog_GetRestartNumbering(TSelf(wxRichTextStyleOrganiserDialog)
                                                             self);
void wxRichTextStyleOrganiserDialog_SetRestartNumbering(TSelf(wxRichTextStyleOrganiserDialog) self,
                                                        TBool restartNumbering);
TClass(wxString)
    wxRichTextStyleOrganiserDialog_GetSelectedStyle(TSelf(wxRichTextStyleOrganiserDialog) self);
TClass(wxRichTextStyleDefinition)
    wxRichTextStyleOrganiserDialog_GetSelectedStyleDefinition(TSelf(wxRichTextStyleOrganiserDialog)
                                                                  self);
TBool wxRichTextStyleOrganiserDialog_ApplyStyle(TSelf(wxRichTextStyleOrganiserDialog) self,
                                                TClass(wxRichTextCtrl) ctrl);

TClassDefExtend(wxRichTextStyleListBox, wxHtmlListBox)

    TClass(wxRichTextStyleListBox) wxRichTextStyleListBox_Create(TClass(wxWindow) parent, int id,
                                                                 TRect(x, y, w, h), long style);
void wxRichTextStyleListBox_Delete(TSelf(wxRichTextStyleListBox) self);
void wxRichTextStyleListBox_SetStyleSheet(TSelf(wxRichTextStyleListBox) self,
                                          TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet)
    wxRichTextStyleListBox_GetStyleSheet(TSelf(wxRichTextStyleListBox) self);
void wxRichTextStyleListBox_SetRichTextCtrl(TSelf(wxRichTextStyleListBox) self,
                                            TClass(wxRichTextCtrl) ctrl);
TClass(wxRichTextCtrl) wxRichTextStyleListBox_GetRichTextCtrl(TSelf(wxRichTextStyleListBox) self);
TClass(wxRichTextStyleDefinition)
    wxRichTextStyleListBox_GetStyle(TSelf(wxRichTextStyleListBox) self, size_t index);
int wxRichTextStyleListBox_GetIndexForStyle(TSelf(wxRichTextStyleListBox) self,
                                            TClass(wxString) name);
int wxRichTextStyleListBox_SetStyleSelection(TSelf(wxRichTextStyleListBox) self,
                                             TClass(wxString) name);
void wxRichTextStyleListBox_UpdateStyles(TSelf(wxRichTextStyleListBox) self);
void wxRichTextStyleListBox_ApplyStyle(TSelf(wxRichTextStyleListBox) self, int index);
void wxRichTextStyleListBox_SetApplyOnSelection(TSelf(wxRichTextStyleListBox) self,
                                                TBool applyOnSelection);
TBool wxRichTextStyleListBox_GetApplyOnSelection(TSelf(wxRichTextStyleListBox) self);
void wxRichTextStyleListBox_SetStyleType(TSelf(wxRichTextStyleListBox) self, int styleType);
int wxRichTextStyleListBox_GetStyleType(TSelf(wxRichTextStyleListBox) self);
void wxRichTextStyleListBox_SetAutoSetSelection(TSelf(wxRichTextStyleListBox) self, TBool autoSet);
TBool wxRichTextStyleListBox_CanAutoSetSelection(TSelf(wxRichTextStyleListBox) self);

TClassDefExtend(wxRichTextBufferDataObject, wxDataObjectSimple)

    TClass(wxRichTextBufferDataObject)
        wxRichTextBufferDataObject_Create(TClass(wxRichTextBuffer) richTextBuffer);
void wxRichTextBufferDataObject_Delete(TSelf(wxRichTextBufferDataObject) self);
TClass(wxRichTextBuffer)
    wxRichTextBufferDataObject_GetRichTextBuffer(TSelf(wxRichTextBufferDataObject) self);
TClass(wxString)
    wxRichTextBufferDataObject_GetRichTextBufferFormatId(TSelf(wxRichTextBufferDataObject) self);
size_t wxRichTextBufferDataObject_GetDataSize(TSelf(wxRichTextBufferDataObject) self);

// ---- Style definitions, style sheet and the style list/combo controls ----
// wxRichTextStyleDefinition is abstract: it has no factory, only the members shared by
// every definition type. TClass returns on GetStyle/GetProperties/GetLevelAttributes are
// borrowed subobjects of the definition -- callers must never delete them.
void wxRichTextStyleDefinition_Copy(TSelf(wxRichTextStyleDefinition) self,
                                    TClass(wxRichTextStyleDefinition) def);
TBool wxRichTextStyleDefinition_Eq(TSelf(wxRichTextStyleDefinition) self,
                                   TClass(wxRichTextStyleDefinition) def);
void wxRichTextStyleDefinition_SetName(TSelf(wxRichTextStyleDefinition) self,
                                       TClass(wxString) name);
TClass(wxString) wxRichTextStyleDefinition_GetName(TSelf(wxRichTextStyleDefinition) self);
void wxRichTextStyleDefinition_SetDescription(TSelf(wxRichTextStyleDefinition) self,
                                              TClass(wxString) descr);
TClass(wxString) wxRichTextStyleDefinition_GetDescription(TSelf(wxRichTextStyleDefinition) self);
void wxRichTextStyleDefinition_SetBaseStyle(TSelf(wxRichTextStyleDefinition) self,
                                            TClass(wxString) name);
TClass(wxString) wxRichTextStyleDefinition_GetBaseStyle(TSelf(wxRichTextStyleDefinition) self);
void wxRichTextStyleDefinition_SetStyle(TSelf(wxRichTextStyleDefinition) self,
                                        TClass(wxRichTextAttr) style);
TClass(wxRichTextAttr) wxRichTextStyleDefinition_GetStyle(TSelf(wxRichTextStyleDefinition) self);
TClass(wxRichTextProperties)
    wxRichTextStyleDefinition_GetProperties(TSelf(wxRichTextStyleDefinition) self);
void wxRichTextStyleDefinition_SetProperties(TSelf(wxRichTextStyleDefinition) self,
                                             TClass(wxRichTextProperties) props);

TClassDefExtend(wxRichTextCharacterStyleDefinition, wxRichTextStyleDefinition)

    TClass(wxRichTextCharacterStyleDefinition)
        wxRichTextCharacterStyleDefinition_Create(TClass(wxString) name);
void wxRichTextCharacterStyleDefinition_Delete(TSelf(wxRichTextCharacterStyleDefinition) self);

TClassDefExtend(wxRichTextParagraphStyleDefinition, wxRichTextStyleDefinition)

    TClass(wxRichTextParagraphStyleDefinition)
        wxRichTextParagraphStyleDefinition_Create(TClass(wxString) name);
void wxRichTextParagraphStyleDefinition_Delete(TSelf(wxRichTextParagraphStyleDefinition) self);
void wxRichTextParagraphStyleDefinition_SetNextStyle(TSelf(wxRichTextParagraphStyleDefinition) self,
                                                     TClass(wxString) name);
TClass(wxString)
    wxRichTextParagraphStyleDefinition_GetNextStyle(TSelf(wxRichTextParagraphStyleDefinition) self);
void wxRichTextParagraphStyleDefinition_Copy(TSelf(wxRichTextParagraphStyleDefinition) self,
                                             TClass(wxRichTextParagraphStyleDefinition) def);

TClassDefExtend(wxRichTextListStyleDefinition, wxRichTextParagraphStyleDefinition)

    TClass(wxRichTextListStyleDefinition)
        wxRichTextListStyleDefinition_Create(TClass(wxString) name);
void wxRichTextListStyleDefinition_Delete(TSelf(wxRichTextListStyleDefinition) self);
void wxRichTextListStyleDefinition_Copy(TSelf(wxRichTextListStyleDefinition) self,
                                        TClass(wxRichTextListStyleDefinition) def);
void wxRichTextListStyleDefinition_SetLevelAttributes(TSelf(wxRichTextListStyleDefinition) self,
                                                      int level, TClass(wxRichTextAttr) attr);
TClass(wxRichTextAttr)
    wxRichTextListStyleDefinition_GetLevelAttributes(TSelf(wxRichTextListStyleDefinition) self,
                                                     int level);
void wxRichTextListStyleDefinition_SetAttributes(TSelf(wxRichTextListStyleDefinition) self,
                                                 int level, int leftIndent, int leftSubIndent,
                                                 int bulletStyle, TClass(wxString) bulletSymbol);
int wxRichTextListStyleDefinition_FindLevelForIndent(TSelf(wxRichTextListStyleDefinition) self,
                                                     int indent);
TClassOwned(wxRichTextAttr) wxRichTextListStyleDefinition_CombineWithParagraphStyle(
    TSelf(wxRichTextListStyleDefinition) self, int indent, TClass(wxRichTextAttr) paraStyle,
    TClass(wxRichTextStyleSheet) styleSheet);
TClassOwned(wxRichTextAttr)
    wxRichTextListStyleDefinition_GetCombinedStyle(TSelf(wxRichTextListStyleDefinition) self,
                                                   int indent,
                                                   TClass(wxRichTextStyleSheet) styleSheet);
TClassOwned(wxRichTextAttr) wxRichTextListStyleDefinition_GetCombinedStyleForLevel(
    TSelf(wxRichTextListStyleDefinition) self, int level, TClass(wxRichTextStyleSheet) styleSheet);
int wxRichTextListStyleDefinition_GetLevelCount(TSelf(wxRichTextListStyleDefinition) self);
TBool wxRichTextListStyleDefinition_IsNumbered(TSelf(wxRichTextListStyleDefinition) self,
                                               int level);

TClassDefExtend(wxRichTextBoxStyleDefinition, wxRichTextStyleDefinition)

    TClass(wxRichTextBoxStyleDefinition) wxRichTextBoxStyleDefinition_Create(TClass(wxString) name);
void wxRichTextBoxStyleDefinition_Delete(TSelf(wxRichTextBoxStyleDefinition) self);
void wxRichTextBoxStyleDefinition_Copy(TSelf(wxRichTextBoxStyleDefinition) self,
                                       TClass(wxRichTextBoxStyleDefinition) def);

// The Add*Style/Remove*Style members take ownership semantics from the style sheet: see
// the implementation notes in src/wx_richtextstyles.cpp.
TClass(wxRichTextStyleSheet) wxRichTextStyleSheet_Create();
TClass(wxRichTextStyleSheet) wxRichTextStyleSheet_CreateCopy(TClass(wxRichTextStyleSheet) sheet);
void wxRichTextStyleSheet_Delete(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_Init(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_Copy(TSelf(wxRichTextStyleSheet) self,
                               TClass(wxRichTextStyleSheet) sheet);
// the style sheet takes ownership of def; do not Delete() it afterwards.
TBool wxRichTextStyleSheet_AddCharacterStyle(TSelf(wxRichTextStyleSheet) self,
                                             TClass(wxRichTextCharacterStyleDefinition) def);
TBool wxRichTextStyleSheet_AddParagraphStyle(TSelf(wxRichTextStyleSheet) self,
                                             TClass(wxRichTextParagraphStyleDefinition) def);
TBool wxRichTextStyleSheet_AddListStyle(TSelf(wxRichTextStyleSheet) self,
                                        TClass(wxRichTextListStyleDefinition) def);
TBool wxRichTextStyleSheet_AddBoxStyle(TSelf(wxRichTextStyleSheet) self,
                                       TClass(wxRichTextBoxStyleDefinition) def);
TBool wxRichTextStyleSheet_AddStyle(TSelf(wxRichTextStyleSheet) self,
                                    TClass(wxRichTextStyleDefinition) def);
TBool wxRichTextStyleSheet_RemoveCharacterStyle(TSelf(wxRichTextStyleSheet) self,
                                                TClass(wxRichTextStyleDefinition) def,
                                                TBool deleteStyle);
TBool wxRichTextStyleSheet_RemoveParagraphStyle(TSelf(wxRichTextStyleSheet) self,
                                                TClass(wxRichTextStyleDefinition) def,
                                                TBool deleteStyle);
TBool wxRichTextStyleSheet_RemoveListStyle(TSelf(wxRichTextStyleSheet) self,
                                           TClass(wxRichTextStyleDefinition) def,
                                           TBool deleteStyle);
TBool wxRichTextStyleSheet_RemoveBoxStyle(TSelf(wxRichTextStyleSheet) self,
                                          TClass(wxRichTextStyleDefinition) def, TBool deleteStyle);
TBool wxRichTextStyleSheet_RemoveStyle(TSelf(wxRichTextStyleSheet) self,
                                       TClass(wxRichTextStyleDefinition) def, TBool deleteStyle);
TClass(wxRichTextCharacterStyleDefinition)
    wxRichTextStyleSheet_FindCharacterStyle(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name,
                                            TBool recurse);
TClass(wxRichTextParagraphStyleDefinition)
    wxRichTextStyleSheet_FindParagraphStyle(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name,
                                            TBool recurse);
TClass(wxRichTextListStyleDefinition)
    wxRichTextStyleSheet_FindListStyle(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name,
                                       TBool recurse);
TClass(wxRichTextBoxStyleDefinition)
    wxRichTextStyleSheet_FindBoxStyle(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name,
                                      TBool recurse);
TClass(wxRichTextStyleDefinition)
    wxRichTextStyleSheet_FindStyle(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name,
                                   TBool recurse);
size_t wxRichTextStyleSheet_GetCharacterStyleCount(TSelf(wxRichTextStyleSheet) self);
size_t wxRichTextStyleSheet_GetParagraphStyleCount(TSelf(wxRichTextStyleSheet) self);
size_t wxRichTextStyleSheet_GetListStyleCount(TSelf(wxRichTextStyleSheet) self);
size_t wxRichTextStyleSheet_GetBoxStyleCount(TSelf(wxRichTextStyleSheet) self);
TClass(wxRichTextCharacterStyleDefinition)
    wxRichTextStyleSheet_GetCharacterStyle(TSelf(wxRichTextStyleSheet) self, size_t index);
TClass(wxRichTextParagraphStyleDefinition)
    wxRichTextStyleSheet_GetParagraphStyle(TSelf(wxRichTextStyleSheet) self, size_t index);
TClass(wxRichTextListStyleDefinition)
    wxRichTextStyleSheet_GetListStyle(TSelf(wxRichTextStyleSheet) self, size_t index);
TClass(wxRichTextBoxStyleDefinition)
    wxRichTextStyleSheet_GetBoxStyle(TSelf(wxRichTextStyleSheet) self, size_t index);
void wxRichTextStyleSheet_DeleteStyles(TSelf(wxRichTextStyleSheet) self);
TBool wxRichTextStyleSheet_InsertSheet(TSelf(wxRichTextStyleSheet) self,
                                       TClass(wxRichTextStyleSheet) before);
TBool wxRichTextStyleSheet_AppendSheet(TSelf(wxRichTextStyleSheet) self,
                                       TClass(wxRichTextStyleSheet) after);
void wxRichTextStyleSheet_Unlink(TSelf(wxRichTextStyleSheet) self);
TClass(wxRichTextStyleSheet) wxRichTextStyleSheet_GetNextSheet(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_SetNextSheet(TSelf(wxRichTextStyleSheet) self,
                                       TClass(wxRichTextStyleSheet) sheet);
TClass(wxRichTextStyleSheet)
    wxRichTextStyleSheet_GetPreviousSheet(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_SetPreviousSheet(TSelf(wxRichTextStyleSheet) self,
                                           TClass(wxRichTextStyleSheet) sheet);
void wxRichTextStyleSheet_SetName(TSelf(wxRichTextStyleSheet) self, TClass(wxString) name);
TClass(wxString) wxRichTextStyleSheet_GetName(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_SetDescription(TSelf(wxRichTextStyleSheet) self, TClass(wxString) descr);
TClass(wxString) wxRichTextStyleSheet_GetDescription(TSelf(wxRichTextStyleSheet) self);
TClass(wxRichTextProperties) wxRichTextStyleSheet_GetProperties(TSelf(wxRichTextStyleSheet) self);
void wxRichTextStyleSheet_SetProperties(TSelf(wxRichTextStyleSheet) self,
                                        TClass(wxRichTextProperties) props);

TClassDefExtend(wxRichTextStyleListCtrl, wxControl)

    TClass(wxRichTextStyleListCtrl)
        wxRichTextStyleListCtrl_Create(TClass(wxWindow) parent, int id, TPoint(x, y), TSize(w, h),
                                       long style);
void wxRichTextStyleListCtrl_Delete(TSelf(wxRichTextStyleListCtrl) self);
void wxRichTextStyleListCtrl_UpdateStyles(TSelf(wxRichTextStyleListCtrl) self);
void wxRichTextStyleListCtrl_SetStyleSheet(TSelf(wxRichTextStyleListCtrl) self,
                                           TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet)
    wxRichTextStyleListCtrl_GetStyleSheet(TSelf(wxRichTextStyleListCtrl) self);
void wxRichTextStyleListCtrl_SetRichTextCtrl(TSelf(wxRichTextStyleListCtrl) self,
                                             TClass(wxRichTextCtrl) ctrl);
TClass(wxRichTextCtrl) wxRichTextStyleListCtrl_GetRichTextCtrl(TSelf(wxRichTextStyleListCtrl) self);
void wxRichTextStyleListCtrl_SetStyleType(TSelf(wxRichTextStyleListCtrl) self, int styleType);
int wxRichTextStyleListCtrl_GetStyleType(TSelf(wxRichTextStyleListCtrl) self);
TClass(wxRichTextStyleListBox)
    wxRichTextStyleListCtrl_GetStyleListBox(TSelf(wxRichTextStyleListCtrl) self);
TClass(wxChoice) wxRichTextStyleListCtrl_GetStyleChoice(TSelf(wxRichTextStyleListCtrl) self);

TClassDefExtend(wxRichTextStyleComboCtrl, wxComboCtrl)

    TClass(wxRichTextStyleComboCtrl)
        wxRichTextStyleComboCtrl_Create(TClass(wxWindow) parent, int id, TPoint(x, y), TSize(w, h),
                                        long style);
void wxRichTextStyleComboCtrl_Delete(TSelf(wxRichTextStyleComboCtrl) self);
void wxRichTextStyleComboCtrl_UpdateStyles(TSelf(wxRichTextStyleComboCtrl) self);
void wxRichTextStyleComboCtrl_SetStyleSheet(TSelf(wxRichTextStyleComboCtrl) self,
                                            TClass(wxRichTextStyleSheet) styleSheet);
TClass(wxRichTextStyleSheet)
    wxRichTextStyleComboCtrl_GetStyleSheet(TSelf(wxRichTextStyleComboCtrl) self);
void wxRichTextStyleComboCtrl_SetRichTextCtrl(TSelf(wxRichTextStyleComboCtrl) self,
                                              TClass(wxRichTextCtrl) ctrl);
TClass(wxRichTextCtrl)
    wxRichTextStyleComboCtrl_GetRichTextCtrl(TSelf(wxRichTextStyleComboCtrl) self);

TClassDefExtend(wxRichTextObjectPropertiesDialog, wxRichTextFormattingDialog)

    TClass(wxRichTextObjectPropertiesDialog)
        wxRichTextObjectPropertiesDialog_Create(TClass(wxRichTextObject) obj,
                                                TClass(wxWindow) parent, int id,
                                                TClass(wxString) caption, TRect(x, y, w, h),
                                                long style);
void wxRichTextObjectPropertiesDialog_Delete(TSelf(wxRichTextObjectPropertiesDialog) self);

/* ========================================================================= */
/* W3 richtext family (round 4a)                                             */
/*                                                                           */
/* The attribute, range, object-model, buffer, control, event and style-     */
/* definition surface of wxRichText that a port needs.  Every block below    */
/* re-opens a class declared in kwx_classes.h / kwx_richtext.h -- kwxgen     */
/* merges a class by name and appends the methods -- and the bodies live in  */
/* the new src/kwx_richtext_family.cpp.  The 6.2 hook classes (kwxRichText*, */
/* kwxRichTextFileHandler, ...) stay in include/kwx_richtext_hooks.h and are */
/* verified, not duplicated, here.                                           */
/*                                                                           */
/* Ownership: a string is handed out as a dup'ed UTF-8 TString released with */
/* wxCFree (never wxString_Delete); a by-value result the body allocates is  */
/* TClassOwned and released with that class's _Delete; an object reached     */
/* through another object is a borrowed TClass.                             */
/* ========================================================================= */

/* wxTextAttr ---------------------------------------------------------------- */
/* wxRichTextAttr derives from wxTextAttr (kwx_richtext.h:15), so every      */
/* export below also resolves for wxRichTextAttr through the model chain.    */
/* An enumeration (wxFontEncoding, wxFontFamily, wxFontStyle, wxFontWeight,  */
/* wxTextAttrUnderlineType) crosses as int; GetUnderlineColour copies the    */
/* colour into a new wxColour the caller deletes.                            */
TClassDef(wxTextAttr) void wxTextAttr_AddFlag(TSelf(wxTextAttr) self, long flag);
TString wxTextAttr_GetBulletFont(TSelf(wxTextAttr) self);
TString wxTextAttr_GetBulletName(TSelf(wxTextAttr) self);
int wxTextAttr_GetBulletNumber(TSelf(wxTextAttr) self);
int wxTextAttr_GetBulletStyle(TSelf(wxTextAttr) self);
TString wxTextAttr_GetBulletText(TSelf(wxTextAttr) self);
TString wxTextAttr_GetCharacterStyleName(TSelf(wxTextAttr) self);
long wxTextAttr_GetFlags(TSelf(wxTextAttr) self);
int wxTextAttr_GetFontEncoding(TSelf(wxTextAttr) self);
TString wxTextAttr_GetFontFaceName(TSelf(wxTextAttr) self);
int wxTextAttr_GetFontFamily(TSelf(wxTextAttr) self);
int wxTextAttr_GetFontSize(TSelf(wxTextAttr) self);
TBool wxTextAttr_GetFontStrikethrough(TSelf(wxTextAttr) self);
int wxTextAttr_GetFontStyle(TSelf(wxTextAttr) self);
TBool wxTextAttr_GetFontUnderlined(TSelf(wxTextAttr) self);
int wxTextAttr_GetFontWeight(TSelf(wxTextAttr) self);
long wxTextAttr_GetLeftSubIndent(TSelf(wxTextAttr) self);
int wxTextAttr_GetLineSpacing(TSelf(wxTextAttr) self);
TString wxTextAttr_GetListStyleName(TSelf(wxTextAttr) self);
int wxTextAttr_GetOutlineLevel(TSelf(wxTextAttr) self);
int wxTextAttr_GetParagraphSpacingBefore(TSelf(wxTextAttr) self);
TString wxTextAttr_GetParagraphStyleName(TSelf(wxTextAttr) self);
long wxTextAttr_GetRightIndent(TSelf(wxTextAttr) self);
int wxTextAttr_GetTextEffectFlags(TSelf(wxTextAttr) self);
int wxTextAttr_GetTextEffects(TSelf(wxTextAttr) self);
TString wxTextAttr_GetURL(TSelf(wxTextAttr) self);
TClassOwned(wxColour) wxTextAttr_GetUnderlineColour(TSelf(wxTextAttr) self);
int wxTextAttr_GetUnderlineType(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasBulletName(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasBulletNumber(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasBulletStyle(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasBulletText(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasCharacterStyleName(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFlag(TSelf(wxTextAttr) self, long flag);
TBool wxTextAttr_HasFontEncoding(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontFaceName(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontFamily(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontItalic(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontPointSize(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontSize(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontStrikethrough(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontUnderlined(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasFontWeight(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasLineSpacing(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasListStyleName(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasOutlineLevel(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasPageBreak(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasParagraphSpacingAfter(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasParagraphSpacingBefore(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasParagraphStyleName(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasRightIndent(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasTabs(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasTextEffect(TSelf(wxTextAttr) self, int effect);
TBool wxTextAttr_HasTextEffects(TSelf(wxTextAttr) self);
TBool wxTextAttr_HasURL(TSelf(wxTextAttr) self);
void wxTextAttr_Init(TSelf(wxTextAttr) self);
TBool wxTextAttr_IsCharacterStyle(TSelf(wxTextAttr) self);
TBool wxTextAttr_IsParagraphStyle(TSelf(wxTextAttr) self);
void wxTextAttr_RemoveFlag(TSelf(wxTextAttr) self, long flag);
void wxTextAttr_SetBulletFont(TSelf(wxTextAttr) self, TClass(wxString) bulletFont);
void wxTextAttr_SetBulletName(TSelf(wxTextAttr) self, TClass(wxString) name);
void wxTextAttr_SetBulletNumber(TSelf(wxTextAttr) self, int number);
void wxTextAttr_SetBulletStyle(TSelf(wxTextAttr) self, int style);
void wxTextAttr_SetBulletText(TSelf(wxTextAttr) self, TClass(wxString) text);
void wxTextAttr_SetCharacterStyleName(TSelf(wxTextAttr) self, TClass(wxString) name);
void wxTextAttr_SetFontPixelSize(TSelf(wxTextAttr) self, int pixelSize);
void wxTextAttr_SetFontPointSize(TSelf(wxTextAttr) self, int pointSize);
void wxTextAttr_SetFontStrikethrough(TSelf(wxTextAttr) self, TBool strikethrough);
void wxTextAttr_SetListStyleName(TSelf(wxTextAttr) self, TClass(wxString) name);
void wxTextAttr_SetOutlineLevel(TSelf(wxTextAttr) self, int level);
void wxTextAttr_SetPageBreak(TSelf(wxTextAttr) self, TBool pageBreak);
void wxTextAttr_SetParagraphSpacingBefore(TSelf(wxTextAttr) self, int spacing);
void wxTextAttr_SetParagraphStyleName(TSelf(wxTextAttr) self, TClass(wxString) name);
void wxTextAttr_SetTextEffectFlags(TSelf(wxTextAttr) self, int effects);
void wxTextAttr_SetTextEffects(TSelf(wxTextAttr) self, int effects);
void wxTextAttr_SetURL(TSelf(wxTextAttr) self, TClass(wxString) url);
// static: a bit-list comparison helper wxRichTextAttr exposes for custom
// attribute merging (wx/richtext/richtextbuffer.h).
TBool wxTextAttr_BitlistsEqPartial(int valueA, int valueB, int flags);

/* wxRichTextRange ----------------------------------------------------------- */
/* A half-open [start, end) range in one of two coordinate spaces; the ctor   */
/* exports are named Create/CreateRange because kwxgen classifies every       */
/* Create-prefixed export as a constructor.  FromInternal/ToInternal are the  */
/* internal/user range conversions the control applies to a selection.        */
TClassDef(wxRichTextRange) TClass(wxRichTextRange) wxRichTextRange_Create();
TClass(wxRichTextRange) wxRichTextRange_CreateRange(long start, long end);
void wxRichTextRange_Delete(TSelf(wxRichTextRange) self);
TBool wxRichTextRange_Contains(TSelf(wxRichTextRange) self, long pos);
TClassOwned(wxRichTextRange) wxRichTextRange_FromInternal(TSelf(wxRichTextRange) self);
void wxRichTextRange_SetEnd(TSelf(wxRichTextRange) self, long end);
void wxRichTextRange_SetRange(TSelf(wxRichTextRange) self, long start, long end);
void wxRichTextRange_SetStart(TSelf(wxRichTextRange) self, long start);
void wxRichTextRange_Swap(TSelf(wxRichTextRange) self);
TClassOwned(wxRichTextRange) wxRichTextRange_ToInternal(TSelf(wxRichTextRange) self);

/* wxTextAttrSize ------------------------------------------------------------ */
/* The width/height pair wxRichTextObject::GetNaturalSize returns.  A value   */
/* class a port can hold and query; the dimensions carry tenths-of-a-mm or    */
/* pixel units, so GetWidth/GetHeight answer the raw value.                   */
TClassDef(wxTextAttrSize) TClass(wxTextAttrSize) wxTextAttrSize_Create();
void wxTextAttrSize_Delete(TSelf(wxTextAttrSize) self);
void wxTextAttrSize_Reset(TSelf(wxTextAttrSize) self);
int wxTextAttrSize_GetWidth(TSelf(wxTextAttrSize) self);
int wxTextAttrSize_GetHeight(TSelf(wxTextAttrSize) self);
void wxTextAttrSize_SetWidth(TSelf(wxTextAttrSize) self, int value, int units);
void wxTextAttrSize_SetHeight(TSelf(wxTextAttrSize) self, int value, int units);

/* wxRichTextObject ---------------------------------------------------------- */
/* The abstract base every rich-text node derives from, and the one class     */
/* round 4b's peripheral objects inherit, so its block is complete.  Clone    */
/* returns a new heap object the caller releases with _Delete; GetBuffer,     */
/* GetContainer and GetParentContainer are borrowed; the size/point/rect      */
/* answers are new value copies.  GetNaturalSize returns the wxTextAttrSize   */
/* value class above.  The pure virtuals (Draw, Layout, GetRangeSize, ...)    */
/* take a wxDC/wxReadOnlyDC, which has no C shape, so they stay excluded.     */
TClassDefExtend(wxRichTextObject, wxObject) TClassOwned(wxRichTextObject)
    wxRichTextObject_Clone(TSelf(wxRichTextObject) self);
TClass(wxRichTextBuffer) wxRichTextObject_GetBuffer(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetDescent(TSelf(wxRichTextObject) self);
void wxRichTextObject_SetDescent(TSelf(wxRichTextObject) self, int descent);
// Borrowed: the object's own range inside a top-level container.  The value
// form (GetOwnRangeIfTopLevel) is a copy the caller deletes.
TClass(wxRichTextRange) wxRichTextObject_GetOwnRange(TSelf(wxRichTextObject) self);
TClassOwned(wxRichTextRange) wxRichTextObject_GetOwnRangeIfTopLevel(TSelf(wxRichTextObject) self);
// Static conversions between pixels and tenths of a millimetre, using the
// given device resolution and (optional) scale factor.
int wxRichTextObject_ConvertPixelsToTenthsMM(int ppi, int pixels, double scale);
int wxRichTextObject_ConvertTenthsMMToPixels(int ppi, int units, double scale);
TBool wxRichTextObject_AcceptsFocus(TSelf(wxRichTextObject) self);
// CalculateRange sets the object's range from a start position and hands back
// the new end position (an out-parameter, never a nullable reference).
void wxRichTextObject_CalculateRange(TSelf(wxRichTextObject) self, long start, TLongOut end);
TBool wxRichTextObject_CanEditProperties(TSelf(wxRichTextObject) self);
TClassOwned(wxPoint) wxRichTextObject_GetAbsolutePosition(TSelf(wxRichTextObject) self);
TClassOwned(wxSize) wxRichTextObject_GetBestSize(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetBottomMargin(TSelf(wxRichTextObject) self);
TClassOwned(wxSize) wxRichTextObject_GetCachedSize(TSelf(wxRichTextObject) self);
TClass(wxRichTextParagraphLayoutBox) wxRichTextObject_GetContainer(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetFloatDirection(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetLeftMargin(TSelf(wxRichTextObject) self);
TClassOwned(wxSize) wxRichTextObject_GetMaxSize(TSelf(wxRichTextObject) self);
TClassOwned(wxSize) wxRichTextObject_GetMinSize(TSelf(wxRichTextObject) self);
TClassOwned(wxTextAttrSize) wxRichTextObject_GetNaturalSize(TSelf(wxRichTextObject) self);
TClass(wxRichTextParagraphLayoutBox)
    wxRichTextObject_GetParentContainer(TSelf(wxRichTextObject) self);
TString wxRichTextObject_GetPropertiesMenuLabel(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetRightMargin(TSelf(wxRichTextObject) self);
int wxRichTextObject_GetTopMargin(TSelf(wxRichTextObject) self);
// A copied wxString, not a TString: the concrete boxes that override
// GetXMLNodeName (wxRichTextBox, ...) already export a copied wxString, and a
// backend derives one from the other, so the base must share that shape.
TClass(wxString) wxRichTextObject_GetXMLNodeName(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_HandlesChildSelections(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsAtomic(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsFloatable(TSelf(wxRichTextObject) self);
TBool wxRichTextObject_IsFloating(TSelf(wxRichTextObject) self);
void wxRichTextObject_SetMargins(TSelf(wxRichTextObject) self, int leftMargin, int rightMargin,
                                 int topMargin, int bottomMargin);
void wxRichTextObject_SetMarginsEx(TSelf(wxRichTextObject) self, int margin);
TBool wxRichTextObject_UsesParagraphAttributes(TSelf(wxRichTextObject) self);

/* wxRichTextPlainText ------------------------------------------------------- */
/* A leaf run of text.  SetText replaces the run in place (the buffer's range
/* bookkeeping is updated by the container); GetFirstLineBreakPosition answers
/* the position of the next embedded line break (wxRichTextLineBreakChar), or
/* -1 when there is none. */
TClassDefExtend(wxRichTextPlainText, wxRichTextObject) TString
    wxRichTextPlainText_GetText(TSelf(wxRichTextPlainText) self);
void wxRichTextPlainText_SetText(TSelf(wxRichTextPlainText) self, TClass(wxString) text);
long wxRichTextPlainText_GetFirstLineBreakPosition(TSelf(wxRichTextPlainText) self, long pos);

/* wxRichTextParagraph ------------------------------------------------------- */
/* A paragraph is the composite that owns its lines.  AllocateLine answers the
/* line object for a position (borrowed; the paragraph owns it), ClearLines   */
/* drops them all, ClearUnusedLines keeps the first lineCount lines and       */
/* reports whether anything was removed.  The default tab stop table is a     */
/* process-wide static: GetDefaultTabs copies it into a new wxArrayInt.       */
TClassDefExtend(wxRichTextParagraph, wxRichTextCompositeObject) TClass(wxRichTextLine)
    wxRichTextParagraph_AllocateLine(TSelf(wxRichTextParagraph) self, int pos);
void wxRichTextParagraph_ClearLines(TSelf(wxRichTextParagraph) self);
TBool wxRichTextParagraph_ClearUnusedLines(TSelf(wxRichTextParagraph) self, int lineCount);
TClass(wxRichTextObject)
    wxRichTextParagraph_FindObjectAtPosition(TSelf(wxRichTextParagraph) self, long position);
TString wxRichTextParagraph_GetBulletText(TSelf(wxRichTextParagraph) self);
TClassOwned(wxRichTextAttr)
    wxRichTextParagraph_GetCombinedAttributes(TSelf(wxRichTextParagraph) self,
                                              TBool includingBoxAttr);
long wxRichTextParagraph_GetFirstLineBreakPosition(TSelf(wxRichTextParagraph) self, long pos);
int wxRichTextParagraph_GetImpactedByFloatingObjects(TSelf(wxRichTextParagraph) self);
void wxRichTextParagraph_SetImpactedByFloatingObjects(TSelf(wxRichTextParagraph) self,
                                                      int impacted);
TBool wxRichTextParagraph_InsertText(TSelf(wxRichTextParagraph) self, long pos,
                                     TClass(wxString) text);
void wxRichTextParagraph_ClearDefaultTabs();
TClassOwned(wxArrayInt) wxRichTextParagraph_GetDefaultTabs();
void wxRichTextParagraph_InitDefaultTabs();

/* wxRichTextParagraphLayoutBox ---------------------------------------------- */
/* The container layout surface: line and paragraph geometry by position or   */
/* by visible line number.  Every answer is a borrowed object (the box owns    */
/* its lines and paragraphs) except GetInvalidRange, which copies the range    */
/* of layout that is still dirty.                                            */
TClassDefExtend(
    wxRichTextParagraphLayoutBox,
    wxRichTextCompositeObject) int wxRichTextParagraphLayoutBox_GetFloatingObjectCount(TSelf(wxRichTextParagraphLayoutBox)
                                                                                           self);
TClassOwned(wxRichTextRange)
    wxRichTextParagraphLayoutBox_GetInvalidRange(TSelf(wxRichTextParagraphLayoutBox) self,
                                                 TBool wholeParagraphs);
TBool wxRichTextParagraphLayoutBox_IsDirty(TSelf(wxRichTextParagraphLayoutBox) self);
TClass(wxRichTextLine)
    wxRichTextParagraphLayoutBox_GetLineAtPosition(TSelf(wxRichTextParagraphLayoutBox) self,
                                                   long pos, TBool caretPosition);
TClass(wxRichTextLine)
    wxRichTextParagraphLayoutBox_GetLineAtYPosition(TSelf(wxRichTextParagraphLayoutBox) self,
                                                    int y);
int wxRichTextParagraphLayoutBox_GetLineCount(TSelf(wxRichTextParagraphLayoutBox) self);
TClass(wxRichTextLine)
    wxRichTextParagraphLayoutBox_GetLineForVisibleLineNumber(TSelf(wxRichTextParagraphLayoutBox)
                                                                 self,
                                                             long lineNumber);
TClassOwned(wxSize)
    wxRichTextParagraphLayoutBox_GetLineSizeAtPosition(TSelf(wxRichTextParagraphLayoutBox) self,
                                                       long pos, TBool caretPosition);
TClass(wxRichTextParagraph)
    wxRichTextParagraphLayoutBox_GetParagraphAtLine(TSelf(wxRichTextParagraphLayoutBox) self,
                                                    long paragraphNumber);
TClass(wxRichTextParagraph)
    wxRichTextParagraphLayoutBox_GetParagraphAtPosition(TSelf(wxRichTextParagraphLayoutBox) self,
                                                        long pos, TBool caretPosition);
long wxRichTextParagraphLayoutBox_GetVisibleLineNumber(TSelf(wxRichTextParagraphLayoutBox) self,
                                                       long pos, TBool caretPosition,
                                                       TBool startOfLine);

/* wxRichTextBuffer ----------------------------------------------------------
   BeginXxx/EndXxx are the nested - style stack a port drives instead of
   building a wxRichTextAttr per change: each BeginXxx pushes a
   character/paragraph style and the matching EndXxx pops it.  They answer false
   when the stack is already unbalanced.  EndAllStyles clears the stack,
   EndStyle pops one entry, GetStyleStackSize reports its depth.  The static
   handler registry is process-wide: FindHandler/RemoveHandler take a handler
   name, and InitStandardHandlers installs the built-in text/XML/HTML
   handlers.                                                                */
TClassDefExtend(wxRichTextBuffer, wxRichTextParagraphLayoutBox) TBool
    wxRichTextBuffer_BeginBold(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_BeginCharacterStyle(TSelf(wxRichTextBuffer) self,
                                           TClass(wxString) characterStyle);
TBool wxRichTextBuffer_BeginFontSize(TSelf(wxRichTextBuffer) self, int pointSize);
TBool wxRichTextBuffer_BeginItalic(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_BeginLeftIndent(TSelf(wxRichTextBuffer) self, int leftIndent,
                                       int leftSubIndent);
TBool wxRichTextBuffer_BeginLineSpacing(TSelf(wxRichTextBuffer) self, int lineSpacing);
TBool wxRichTextBuffer_BeginListStyle(TSelf(wxRichTextBuffer) self, TClass(wxString) listStyle,
                                      int level, int number);
TBool wxRichTextBuffer_BeginNumberedBullet(TSelf(wxRichTextBuffer) self, int bulletNumber,
                                           int leftIndent, int leftSubIndent, int bulletStyle);
TBool wxRichTextBuffer_BeginParagraphSpacing(TSelf(wxRichTextBuffer) self, int before, int after);
TBool wxRichTextBuffer_BeginParagraphStyle(TSelf(wxRichTextBuffer) self,
                                           TClass(wxString) paragraphStyle);
TBool wxRichTextBuffer_BeginRightIndent(TSelf(wxRichTextBuffer) self, int rightIndent);
TBool wxRichTextBuffer_BeginStandardBullet(TSelf(wxRichTextBuffer) self,
                                           TClass(wxString) bulletName, int leftIndent,
                                           int leftSubIndent, int bulletStyle);
TBool wxRichTextBuffer_BeginSymbolBullet(TSelf(wxRichTextBuffer) self, TClass(wxString) symbol,
                                         int leftIndent, int leftSubIndent, int bulletStyle);
TBool wxRichTextBuffer_BeginURL(TSelf(wxRichTextBuffer) self, TClass(wxString) url,
                                TClass(wxString) characterStyle);
TBool wxRichTextBuffer_BeginUnderline(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndAlignment(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndBold(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndCharacterStyle(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndFont(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndFontSize(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndItalic(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndLeftIndent(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndLineSpacing(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndListStyle(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndNumberedBullet(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndParagraphSpacing(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndParagraphStyle(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndRightIndent(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndStandardBullet(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndSymbolBullet(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndTextColour(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndURL(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndUnderline(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndAllStyles(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_EndStyle(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_ClearStyleStack(TSelf(wxRichTextBuffer) self);
size_t wxRichTextBuffer_GetStyleStackSize(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_ClearEventHandlers(TSelf(wxRichTextBuffer) self);
TClass(wxCommandProcessor) wxRichTextBuffer_GetCommandProcessor(TSelf(wxRichTextBuffer) self);
double wxRichTextBuffer_GetScale(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_SetScale(TSelf(wxRichTextBuffer) self, double scale);
TBool wxRichTextBuffer_IsDirty(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_IsModified(TSelf(wxRichTextBuffer) self);
void wxRichTextBuffer_Modify(TSelf(wxRichTextBuffer) self, TBool modify);
TBool wxRichTextBuffer_CanPasteFromClipboard(TSelf(wxRichTextBuffer) self);
TBool wxRichTextBuffer_PasteFromClipboard(TSelf(wxRichTextBuffer) self, long position);
// The handler registry: a handler registered here is owned by the buffer.
void wxRichTextBuffer_CleanUpDrawingHandlers();
void wxRichTextBuffer_CleanUpFieldTypes();
void wxRichTextBuffer_CleanUpHandlers();
TClass(wxRichTextFileHandler) wxRichTextBuffer_FindHandler(TClass(wxString) name);
TBool wxRichTextBuffer_RemoveHandler(TClass(wxString) name);
void wxRichTextBuffer_InitStandardHandlers();
float wxRichTextBuffer_GetBulletProportion();
int wxRichTextBuffer_GetBulletRightMargin();
void wxRichTextBuffer_SetBulletRightMargin(int margin);
TBool wxRichTextBuffer_GetFloatingLayoutMode();
void wxRichTextBuffer_SetFloatingLayoutMode(TBool mode);
TClass(wxRichTextRenderer) wxRichTextBuffer_GetRenderer();

/* wxRichTextCtrl ------------------------------------------------------------
   wxRichTextCtrl derives from wxControl, wxTextCtrlIface and wxScrollHelper
   (wx/richtext/richtextctrl.h:215) -- multiple inheritance the model cannot
   express, so the scroll-helper and text-interface surface is exported on the
   control itself, exactly like the wxDataViewCtrl round.  GetViewStart has two
   shapes (the int* form and the wxPoint compatibility form), hence
   GetViewStartPoint; SetScale already exists for the single-factor form, so
   the two-axis form is SetScaleXY.  GetBufferBitmap exists only when
   wxRICHTEXT_BUFFERED_PAINTING is 1 and answers null otherwise.
   GetRTFValue asserts unless IsRTFSupported answers true.                    */
TClassDefExtend(wxRichTextCtrl,
                wxControl) void wxRichTextCtrl_CalcScrolledPosition(TSelf(wxRichTextCtrl) self,
                                                                    int x, int y, TIntOut xx,
                                                                    TIntOut yy);
void wxRichTextCtrl_CalcUnscrolledPosition(TSelf(wxRichTextCtrl) self, int x, int y, TIntOut xx,
                                           TIntOut yy);
void wxRichTextCtrl_DisableAutoScrollOutside(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_DisableAutoscrollWithoutCapture(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_DisableKeyboardScrolling(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableAutoscrollWithoutCapture(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableScrolling(TSelf(wxRichTextCtrl) self, TBool x_scrolling,
                                    TBool y_scrolling);
int wxRichTextCtrl_GetScrollLines(TSelf(wxRichTextCtrl) self, int orient);
int wxRichTextCtrl_GetScrollPageSize(TSelf(wxRichTextCtrl) self, int orient);
void wxRichTextCtrl_GetScrollPixelsPerUnit(TSelf(wxRichTextCtrl) self, TIntOut pixelsPerUnitX,
                                           TIntOut pixelsPerUnitY);
TClassOwned(wxRect) wxRichTextCtrl_GetTargetRect(TSelf(wxRichTextCtrl) self);
TClass(wxWindow) wxRichTextCtrl_GetTargetWindow(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_GetViewStart(TSelf(wxRichTextCtrl) self, TIntOut x, TIntOut y);
TClassOwned(wxPoint) wxRichTextCtrl_GetViewStartPoint(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsAutoScrolling(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_IsScrollbarShown(TSelf(wxRichTextCtrl) self, int orient);
void wxRichTextCtrl_Scroll(TSelf(wxRichTextCtrl) self, int x, int y);
void wxRichTextCtrl_SetScaleXY(TSelf(wxRichTextCtrl) self, double xs, double ys);
double wxRichTextCtrl_GetScaleX(TSelf(wxRichTextCtrl) self);
double wxRichTextCtrl_GetScaleY(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetScrollPageSize(TSelf(wxRichTextCtrl) self, int orient, int pageSize);
void wxRichTextCtrl_SetScrollRate(TSelf(wxRichTextCtrl) self, int xstep, int ystep);
void wxRichTextCtrl_SetScrollbars(TSelf(wxRichTextCtrl) self, int pixelsPerUnitX,
                                  int pixelsPerUnitY, int noUnitsX, int noUnitsY, int xPos,
                                  int yPos, TBool noRefresh);
void wxRichTextCtrl_StopAutoScrolling(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_AdjustScrollbars(TSelf(wxRichTextCtrl) self);
// Borrowed reference to the off-screen buffer the control paints into.
TClass(wxBitmap) wxRichTextCtrl_GetBufferBitmap(TSelf(wxRichTextCtrl) self);
long wxRichTextCtrl_GetCaretPositionForDefaultStyle(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetCaretPositionForDefaultStyle(TSelf(wxRichTextCtrl) self, long pos);
TBool wxRichTextCtrl_IsDefaultStyleShowing(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableImages(TSelf(wxRichTextCtrl) self, TBool enable);
TBool wxRichTextCtrl_GetImagesEnabled(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_EnableDelayedImageLoading(TSelf(wxRichTextCtrl) self, TBool enable);
TBool wxRichTextCtrl_GetDelayedImageLoading(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_ProcessDelayedImageLoading(TSelf(wxRichTextCtrl) self, TBool refresh);
void wxRichTextCtrl_RequestDelayedImageProcessing(TSelf(wxRichTextCtrl) self);
TClass(wxRichTextLine)
    wxRichTextCtrl_GetVisibleLineForCaretPosition(TSelf(wxRichTextCtrl) self, long caretPosition);
void wxRichTextCtrl_MoveCaretBack(TSelf(wxRichTextCtrl) self, long oldPosition);
void wxRichTextCtrl_MoveCaretForward(TSelf(wxRichTextCtrl) self, long oldPosition);
TClassOwned(wxPoint) wxRichTextCtrl_PositionToCoords(TSelf(wxRichTextCtrl) self, long pos);
void wxRichTextCtrl_Invalidate(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetModified(TSelf(wxRichTextCtrl) self, TBool modified);
void wxRichTextCtrl_EmptyUndoBuffer(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BeginBatchUndo(TSelf(wxRichTextCtrl) self, TClass(wxString) cmdName);
TBool wxRichTextCtrl_EndBatchUndo(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_BatchingUndo(TSelf(wxRichTextCtrl) self);
TBool wxRichTextCtrl_SuppressingUndo(TSelf(wxRichTextCtrl) self);
// DeleteSelectedContent answers the caret position after the delete through
// newPos, with -1 meaning "unchanged".
TBool wxRichTextCtrl_DeleteSelectedContent(TSelf(wxRichTextCtrl) self, TLongOut newPos);
TBool wxRichTextCtrl_ExtendSelection(TSelf(wxRichTextCtrl) self, long oldPosition, long newPosition,
                                     int flags);
TBool wxRichTextCtrl_KeyboardNavigate(TSelf(wxRichTextCtrl) self, int keyCode, int flags);
TBool wxRichTextCtrl_IsRTFSupported(TSelf(wxRichTextCtrl) self);
TString wxRichTextCtrl_GetRTFValue(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetRTFValue(TSelf(wxRichTextCtrl) self, TClass(wxString) value);
int wxRichTextCtrl_GetLineHeight(TSelf(wxRichTextCtrl) self);
void wxRichTextCtrl_SetLineHeight(TSelf(wxRichTextCtrl) self, int height);
TClassOwned(wxCursor) wxRichTextCtrl_GetTextCursor(TSelf(wxRichTextCtrl) self);
TClassOwned(wxCursor) wxRichTextCtrl_GetURLCursor(TSelf(wxRichTextCtrl) self);
// The process-wide font-name cache the control builds while laying out.
TClassOwned(wxArrayString) wxRichTextCtrl_GetAvailableFontNames();
void wxRichTextCtrl_ClearAvailableFontNames();

/* wxRichTextEvent -----------------------------------------------------------
   Clone is the wxEvent virtual the event queue uses; the copy is a new heap
   object (the same shape as wxDataViewEvent_Clone).  GetEventUserData and
   GetPropagatedFrom are borrowed pointers.  The propagation bookkeeping
   (ShouldPropagate, WasProcessed, ...) is excluded as internal in the ledger. */
TClassDefExtend(wxRichTextEvent, wxNotifyEvent) TClassOwned(wxRichTextEvent)
    wxRichTextEvent_Clone(TSelf(wxRichTextEvent) self);
TClass(wxObject) wxRichTextEvent_GetEventUserData(TSelf(wxRichTextEvent) self);
TClass(wxEvtHandler) wxRichTextEvent_GetPropagatedFrom(TSelf(wxRichTextEvent) self);
int wxRichTextEvent_GetEventCategory(TSelf(wxRichTextEvent) self);

/* wxRichTextStyleDefinition -------------------------------------------------
   Clone is the pure virtual every concrete style definition implements; the
   returned object is new and is released with its own _Delete.  One export on
   the base covers the Character/Paragraph/List definitions through the model
   chain, so the three derived blocks need no Clone of their own.            */
TClassDefExtend(wxRichTextStyleDefinition, wxObject) TClassOwned(wxRichTextStyleDefinition)
    wxRichTextStyleDefinition_Clone(TSelf(wxRichTextStyleDefinition) self);

/* ========================================================================= */
/* W3 richtext family (round 4b)                                             */
/*                                                                           */
/* The peripheral richtext surface: the table/cell/field/image node objects,  */
/* the formatting and style-organiser dialogs, the XML and HTML file          */
/* handlers, printing and the two style controls.  Round 4a wrapped the core  */
/* object model; each block below re-opens one of the peripheral classes --    */
/* kwxgen merges a class by name and appends the methods -- and adds only the */
/* members the inventory still reported absent.  The bodies live in           */
/* src/kwx_richtext_family.cpp.                                              */
/*                                                                           */
/* Shapes follow round 4a: a borrowed object is TClass, a caller-owned copy   */
/* is TClassOwned, a string is a dup'ed UTF-8 TString freed with wxCFree, an  */
/* enumeration crosses as int, and a by-value struct result is copied into a  */
/* caller-owned object through a TClassRef out-parameter.  A static member    */
/* takes no TSelf.                                                           */
/*                                                                           */
/* The wxWindow/wxObject plumbing every class inherits (RTTI, the refcount,   */
/* the MSW window procedures, the constraint layout and the Do, WX and        */
/* Handle override hooks) is ledgered per class in                            */
/* include/gen/kwx_exclusions.tsv and is exported nowhere.                    */
/* ========================================================================= */

/* wxRichTextImage ----------------------------------------------------------- */
/* An image node keeps two caches: the decoded wxBitmap and the encoded       */
/* wxRichTextImageBlock.  ResetImageCache drops both so the next layout        */
/* decodes the block again -- call it after SetImageCache/SetImageState        */
/* replaced the picture.                                                      */
TClassDefExtend(wxRichTextImage,
                wxRichTextObject) void wxRichTextImage_ResetImageCache(TSelf(wxRichTextImage) self);

/* wxRichTextHTMLHandler ----------------------------------------------------- */
/* GetTemporaryImageLocations copies the file names the handler wrote for the  */
/* images it externalised into a caller-created wxArrayString.  SetFileCounter */
/* is the process-wide counter that numbers those files.                      */
TClassDefExtend(
    wxRichTextHTMLHandler,
    wxRichTextFileHandler) void wxRichTextHTMLHandler_GetTemporaryImageLocations(TSelf(wxRichTextHTMLHandler)
                                                                                     self,
                                                                                 TClass(
                                                                                     wxArrayString)
                                                                                     locations);
void wxRichTextHTMLHandler_SetFileCounter(int counter);

/* wxRichTextXMLHandler ------------------------------------------------------ */
/* The node-name map is process-wide: RegisterNodeName teaches the handler a   */
/* custom element name and ClearNodeToClassMap drops the whole map.           */
TClassDefExtend(wxRichTextXMLHandler,
                wxRichTextFileHandler) void wxRichTextXMLHandler_ClearNodeToClassMap();
void wxRichTextXMLHandler_RegisterNodeName(TClass(wxString) nodeName, TClass(wxString) className);

/* wxRichTextFormattingDialog ------------------------------------------------- */
/* The dialog's page bookkeeping (AddPageId, GetLastPage/SetLastPage,          */
/* GetRestoreLastPage/SetRestoreLastPage), the wxWithImages surface it inherits */
/* (GetImageCount, GetImageList, HasImages, TakeOwnership), the tooltip switch  */
/* and the custom colour data the colour page shares with the colour dialog.    */
/* GetColourData copies the dialog's wxColourData into a caller-owned object.   */
TClassDefExtend(
    wxRichTextFormattingDialog,
    wxPropertySheetDialog) void wxRichTextFormattingDialog_AddPageId(TSelf(wxRichTextFormattingDialog)
                                                                         self,
                                                                     int id);
void wxRichTextFormattingDialog_GetColourData(TClassRef(wxColourData) ref);
int wxRichTextFormattingDialog_GetImageCount(TSelf(wxRichTextFormattingDialog) self);
TClass(wxImageList) wxRichTextFormattingDialog_GetImageList(TSelf(wxRichTextFormattingDialog) self);
int wxRichTextFormattingDialog_GetLastPage();
int wxRichTextFormattingDialog_GetRestoreLastPage();
TBool wxRichTextFormattingDialog_HasImages(TSelf(wxRichTextFormattingDialog) self);
void wxRichTextFormattingDialog_SetLastPage(int lastPage);
void wxRichTextFormattingDialog_SetRestoreLastPage(TBool restore);
void wxRichTextFormattingDialog_SetShowToolTips(TBool show);
TBool wxRichTextFormattingDialog_ShowToolTips();
void wxRichTextFormattingDialog_TakeOwnership(TSelf(wxRichTextFormattingDialog) self);

/* wxRichTextObjectPropertiesDialog ------------------------------------------ */
/* Derives from wxRichTextFormattingDialog (wxRichTextObjectPropertiesDialog   */
/* is the object-property page set), so it re-exports the same page, image and  */
/* tooltip surface for its own class.                                          */
TClassDefExtend(
    wxRichTextObjectPropertiesDialog,
    wxRichTextFormattingDialog) void wxRichTextObjectPropertiesDialog_AddPageId(TSelf(wxRichTextObjectPropertiesDialog)
                                                                                    self,
                                                                                int id);
void wxRichTextObjectPropertiesDialog_GetColourData(TClassRef(wxColourData) ref);
int wxRichTextObjectPropertiesDialog_GetImageCount(TSelf(wxRichTextObjectPropertiesDialog) self);
TClass(wxImageList)
    wxRichTextObjectPropertiesDialog_GetImageList(TSelf(wxRichTextObjectPropertiesDialog) self);
int wxRichTextObjectPropertiesDialog_GetLastPage();
int wxRichTextObjectPropertiesDialog_GetRestoreLastPage();
TBool wxRichTextObjectPropertiesDialog_HasImages(TSelf(wxRichTextObjectPropertiesDialog) self);
void wxRichTextObjectPropertiesDialog_SetLastPage(int lastPage);
void wxRichTextObjectPropertiesDialog_SetRestoreLastPage(TBool restore);
void wxRichTextObjectPropertiesDialog_SetShowToolTips(TBool show);
TBool wxRichTextObjectPropertiesDialog_ShowToolTips();
void wxRichTextObjectPropertiesDialog_TakeOwnership(TSelf(wxRichTextObjectPropertiesDialog) self);

/* wxRichTextStyleOrganiserDialog -------------------------------------------- */
/* The tooltip switch is the dialog's only static state a port owns; every     */
/* other setting goes through the instance accessors already bound in         */
/* src/wx_richtextdlg.cpp.                                                    */
TClassDefExtend(wxRichTextStyleOrganiserDialog,
                wxDialog) void wxRichTextStyleOrganiserDialog_SetShowToolTips(TBool show);
TBool wxRichTextStyleOrganiserDialog_ShowToolTips();

/* wxRichTextStyleComboCtrl -------------------------------------------------- */
/* GetButton is the drop-down button wxComboCtrl owns; a port needs it to       */
/* position the popup relative to the control.                                */
TClassDefExtend(wxRichTextStyleComboCtrl, wxComboCtrl) TClass(wxWindow)
    wxRichTextStyleComboCtrl_GetButton(TSelf(wxRichTextStyleComboCtrl) self);

/* wxRichTextStyleListCtrl --------------------------------------------------- */
/* StyleIndexToType maps the style-type choice index to the style type it       */
/* selects; the enumeration crosses as int, exactly like GetStyleType.        */
TClassDefExtend(wxRichTextStyleListCtrl, wxControl) int wxRichTextStyleListCtrl_StyleIndexToType(
    TSelf(wxRichTextStyleListCtrl) self, int index);
