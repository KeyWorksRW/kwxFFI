// W3 stc family (round 5a)
// Member breadth for wxStyledTextCtrl (own Scintilla surface) and wxStyledTextEvent.
//
// The pre-model stc surface lives in kwx_stc.cpp (which textually includes its
// generated companion kwx_stc_gen.cpp) and is not repeated here: every export
// below is a member member-inventory reported as absent, generated from
// wx/stc/stc.h by `kwxgen surface-gen` and reviewed by hand. The declarations
// re-open the classes kwx_classes_sync.h declares, so the model merges the
// methods and keeps the parent link.
//
// Ownership follows docs/expressiveness.md: a string handed out is a dup'ed
// UTF-8 TString released with wxCFree (never wxString_Delete); a value the body
// allocates (wxColour, wxFont, wxPoint, wxMemoryBuffer, wxVersionInfo) is
// TClassOwned and released with that class's _Delete; wxString parameters are
// borrowed and non-null; a byte buffer is a borrowed TBytesIn; Scintilla's
// unsigned char / wxByte / int triples keep the header's exact integer width.
//
// wxStyledTextCtrl derives from wxControl and wxTextEntry (wx/stc/stc.h). The
// text-entry members cross through the wxTextEntry mixin and are not repeated.
//
// Members that cannot cross a C boundary are ledgered in
// include/gen/kwx_exclusions.tsv, never silently dropped.
#pragma once

TClassDefExtend(wxStyledTextCtrl, wxControl)

    void wxStyledTextCtrl_AddSelection(TSelf(wxStyledTextCtrl) pObject, int caret, int anchor);
void wxStyledTextCtrl_AddTabStop(TSelf(wxStyledTextCtrl) pObject, int line, int x);
void wxStyledTextCtrl_AddTextRaw(TSelf(wxStyledTextCtrl) pObject, TString text, int length);
void wxStyledTextCtrl_AddUndoAction(TSelf(wxStyledTextCtrl) pObject, int token, int flags);
void wxStyledTextCtrl_Allocate(TSelf(wxStyledTextCtrl) pObject, int bytes);
int wxStyledTextCtrl_AllocateExtendedStyles(TSelf(wxStyledTextCtrl) pObject, int numberStyles);
int wxStyledTextCtrl_AllocateSubStyles(TSelf(wxStyledTextCtrl) pObject, int styleBase,
                                       int numberStyles);
void wxStyledTextCtrl_AnnotationClearLine(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_AnnotationGetLines(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_AnnotationGetStyle(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_AnnotationGetStyleOffset(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_AnnotationGetStyles(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_AnnotationGetVisible(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_AnnotationSetStyleOffset(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_AnnotationSetStyles(TSelf(wxStyledTextCtrl) pObject, int line,
                                          TClass(wxString) styles);
void wxStyledTextCtrl_AppendTextRaw(TSelf(wxStyledTextCtrl) pObject, TString text, int length);
int wxStyledTextCtrl_AutoCompGetCaseInsensitiveBehaviour(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_AutoCompGetCurrent(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_AutoCompGetCurrentText(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_AutoCompGetMaxHeight(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_AutoCompGetMaxWidth(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_AutoCompGetMulti(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_AutoCompGetOrder(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_AutoCompSetCaseInsensitiveBehaviour(TSelf(wxStyledTextCtrl) pObject,
                                                          int behaviour);
void wxStyledTextCtrl_AutoCompSetMaxHeight(TSelf(wxStyledTextCtrl) pObject, int rowCount);
void wxStyledTextCtrl_AutoCompSetMaxWidth(TSelf(wxStyledTextCtrl) pObject, int characterCount);
void wxStyledTextCtrl_AutoCompSetMulti(TSelf(wxStyledTextCtrl) pObject, int multi);
void wxStyledTextCtrl_AutoCompSetOrder(TSelf(wxStyledTextCtrl) pObject, int order);
void wxStyledTextCtrl_BackTab(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_BraceBadLightIndicator(TSelf(wxStyledTextCtrl) pObject, TBool useSetting,
                                             int indicator);
void wxStyledTextCtrl_BraceHighlightIndicator(TSelf(wxStyledTextCtrl) pObject, TBool useSetting,
                                              int indicator);
int wxStyledTextCtrl_BraceMatchNext(TSelf(wxStyledTextCtrl) pObject, int pos, int startPos);
void wxStyledTextCtrl_CallTipSetPosAtStart(TSelf(wxStyledTextCtrl) pObject, int posStart);
void wxStyledTextCtrl_CallTipSetPosition(TSelf(wxStyledTextCtrl) pObject, TBool above);
void wxStyledTextCtrl_CallTipUseStyle(TSelf(wxStyledTextCtrl) pObject, int tabSize);
void wxStyledTextCtrl_Cancel(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ChangeInsertion(TSelf(wxStyledTextCtrl) pObject, int length,
                                      TClass(wxString) text);
int wxStyledTextCtrl_ChangeLexerState(TSelf(wxStyledTextCtrl) pObject, int start, int end);
void wxStyledTextCtrl_CharLeft(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_CharLeftExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_CharLeftRectExtend(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_CharPositionFromPoint(TSelf(wxStyledTextCtrl) pObject, int x, int y);
int wxStyledTextCtrl_CharPositionFromPointClose(TSelf(wxStyledTextCtrl) pObject, int x, int y);
void wxStyledTextCtrl_CharRight(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_CharRightExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_CharRightRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ClearRepresentation(TSelf(wxStyledTextCtrl) pObject,
                                          TClass(wxString) encodedCharacter);
void wxStyledTextCtrl_ClearSelections(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ClearTabStops(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_ContractedFoldNext(TSelf(wxStyledTextCtrl) pObject, int lineStart);
void wxStyledTextCtrl_CopyAllowLine(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_CountCharacters(TSelf(wxStyledTextCtrl) pObject, int start, int end);
int wxStyledTextCtrl_CountCodeUnits(TSelf(wxStyledTextCtrl) pObject, int start, int end);
void wxStyledTextCtrl_DelWordLeft(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DelWordRight(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DelWordRightEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DeleteBack(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DeleteBackNotLine(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DeleteRange(TSelf(wxStyledTextCtrl) pObject, int start, int lengthDelete);
TString wxStyledTextCtrl_DescribeKeyWordSets(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_DescribeProperty(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) name);
TString wxStyledTextCtrl_DescriptionOfStyle(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_DistanceToSecondaryStyles(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DoDragLeave(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_DoDropText(TSelf(wxStyledTextCtrl) pObject, long x, long y,
                                  TClass(wxString) data);
void wxStyledTextCtrl_DocumentEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DocumentEndExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DocumentStart(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DocumentStartExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_DropSelectionN(TSelf(wxStyledTextCtrl) pObject, int selection);
void wxStyledTextCtrl_EOLAnnotationClearAll(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_EOLAnnotationGetStyle(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_EOLAnnotationGetStyleOffset(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_EOLAnnotationGetText(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_EOLAnnotationGetVisible(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_EOLAnnotationSetStyle(TSelf(wxStyledTextCtrl) pObject, int line, int style);
void wxStyledTextCtrl_EOLAnnotationSetStyleOffset(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_EOLAnnotationSetText(TSelf(wxStyledTextCtrl) pObject, int line,
                                           TClass(wxString) text);
void wxStyledTextCtrl_EOLAnnotationSetVisible(TSelf(wxStyledTextCtrl) pObject, int visible);
void wxStyledTextCtrl_EditToggleOvertype(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ExpandChildren(TSelf(wxStyledTextCtrl) pObject, int line, int level);
int wxStyledTextCtrl_FindColumn(TSelf(wxStyledTextCtrl) pObject, int line, int column);
void wxStyledTextCtrl_FoldAll(TSelf(wxStyledTextCtrl) pObject, int action);
void wxStyledTextCtrl_FoldChildren(TSelf(wxStyledTextCtrl) pObject, int line, int action);
int wxStyledTextCtrl_FoldDisplayTextGetStyle(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_FoldDisplayTextSetStyle(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_FoldLine(TSelf(wxStyledTextCtrl) pObject, int line, int action);
void wxStyledTextCtrl_FormFeed(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_FreeSubStyles(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetAccessibility(TSelf(wxStyledTextCtrl) pObject);
TClassOwned(wxColour)
    wxStyledTextCtrl_GetAdditionalCaretForeground(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetAdditionalCaretsBlink(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetAdditionalCaretsVisible(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetAdditionalSelAlpha(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetAllLinesVisible(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetAutomaticFold(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetCaretLineBackAlpha(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetCaretLineFrame(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetCaretLineVisibleAlways(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetCaretSticky(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetCaretStyle(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetCharacterCategoryOptimization(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetCharacterPointer(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetCommandEvents(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetCurLine(TSelf(wxStyledTextCtrl) pObject, TIntOut OUTPUT);
TString wxStyledTextCtrl_GetDefaultFoldDisplayText(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetDisplayLineCount(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetDocumentOptions(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetExtraAscent(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetExtraDescent(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetFontQuality(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetGapPosition(TSelf(wxStyledTextCtrl) pObject);
TClassOwned(wxColour) wxStyledTextCtrl_GetHotspotActiveBackground(TSelf(wxStyledTextCtrl) pObject);
TClassOwned(wxColour) wxStyledTextCtrl_GetHotspotActiveForeground(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetHotspotActiveUnderline(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetHotspotSingleLine(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetIMEInteraction(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetIdentifier(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetIdleStyling(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetIndicatorValue(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetLexerLanguage(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetLineEndTypesActive(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetLineEndTypesAllowed(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetLineEndTypesSupported(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetLineSelEndPosition(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_GetLineSelStartPosition(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_GetMainSelection(TSelf(wxStyledTextCtrl) pObject);
TClassOwned(wxColour)
    wxStyledTextCtrl_GetMarginBackground(TSelf(wxStyledTextCtrl) pObject, int margin);
int wxStyledTextCtrl_GetMarginCount(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetMarginCursor(TSelf(wxStyledTextCtrl) pObject, int margin);
int wxStyledTextCtrl_GetMarginOptions(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetMarkerSymbolDefined(TSelf(wxStyledTextCtrl) pObject, int markerNumber);
TBool wxStyledTextCtrl_GetMouseSelectionRectangularSwitch(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetMouseWheelCaptures(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetMoveExtendsSelection(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetMultiEdgeColumn(TSelf(wxStyledTextCtrl) pObject, int which);
int wxStyledTextCtrl_GetNamedStyles(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetNextTabStop(TSelf(wxStyledTextCtrl) pObject, int line, int x);
TBool wxStyledTextCtrl_GetPasteConvertEndings(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetPhasesDraw(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetPositionCacheSize(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetPrimaryStyleFromStyle(TSelf(wxStyledTextCtrl) pObject, int style);
TString wxStyledTextCtrl_GetProperty(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) key);
TString wxStyledTextCtrl_GetPropertyExpanded(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) key);
int wxStyledTextCtrl_GetPropertyInt(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) key,
                                    int defaultValue);
TString wxStyledTextCtrl_GetPunctuationChars(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetRangePointer(TSelf(wxStyledTextCtrl) pObject, int position,
                                         int rangeLength);
int wxStyledTextCtrl_GetRectangularSelectionAnchor(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetRectangularSelectionAnchorVirtualSpace(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetRectangularSelectionCaret(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetRectangularSelectionCaretVirtualSpace(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetRectangularSelectionModifier(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetRepresentation(TSelf(wxStyledTextCtrl) pObject,
                                           TClass(wxString) encodedCharacter);
TBool wxStyledTextCtrl_GetScrollWidthTracking(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetSelAlpha(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetSelEOLFilled(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetSelectionEmpty(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetSelectionMode(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetSelectionNAnchor(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNAnchorVirtualSpace(TSelf(wxStyledTextCtrl) pObject,
                                                     int selection);
int wxStyledTextCtrl_GetSelectionNCaret(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNCaretVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNEnd(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNEndVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNStart(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelectionNStartVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int selection);
int wxStyledTextCtrl_GetSelections(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetStyleFromSubStyle(TSelf(wxStyledTextCtrl) pObject, int subStyle);
TClassOwned(wxMemoryBuffer)
    wxStyledTextCtrl_GetStyledText(TSelf(wxStyledTextCtrl) pObject, int startPos, int endPos);
TString wxStyledTextCtrl_GetSubStyleBases(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetSubStylesLength(TSelf(wxStyledTextCtrl) pObject, int styleBase);
int wxStyledTextCtrl_GetSubStylesStart(TSelf(wxStyledTextCtrl) pObject, int styleBase);
int wxStyledTextCtrl_GetTabDrawMode(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetTabMinimumWidth(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetTag(TSelf(wxStyledTextCtrl) pObject, int tagNumber);
int wxStyledTextCtrl_GetTargetEndVirtualSpace(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetTargetStartVirtualSpace(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetTargetText(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetTechnology(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_GetUseAntiAliasing(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetVirtualSpaceOptions(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetWhitespaceChars(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetWhitespaceSize(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_GetWordChars(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetWrapIndentMode(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetWrapStartIndent(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetWrapVisualFlags(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetWrapVisualFlagsLocation(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_Home(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_HomeExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_HomeRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_HomeWrap(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_HomeWrapExtend(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_IndicatorAllOnFor(TSelf(wxStyledTextCtrl) pObject, int pos);
int wxStyledTextCtrl_IndicatorEnd(TSelf(wxStyledTextCtrl) pObject, int indicator, int pos);
int wxStyledTextCtrl_IndicatorGetAlpha(TSelf(wxStyledTextCtrl) pObject, int indicator);
int wxStyledTextCtrl_IndicatorGetFlags(TSelf(wxStyledTextCtrl) pObject, int indicator);
TClassOwned(wxColour)
    wxStyledTextCtrl_IndicatorGetHoverForeground(TSelf(wxStyledTextCtrl) pObject, int indicator);
int wxStyledTextCtrl_IndicatorGetHoverStyle(TSelf(wxStyledTextCtrl) pObject, int indicator);
int wxStyledTextCtrl_IndicatorGetOutlineAlpha(TSelf(wxStyledTextCtrl) pObject, int indicator);
TBool wxStyledTextCtrl_IndicatorGetUnder(TSelf(wxStyledTextCtrl) pObject, int indicator);
void wxStyledTextCtrl_IndicatorSetAlpha(TSelf(wxStyledTextCtrl) pObject, int indicator, int alpha);
void wxStyledTextCtrl_IndicatorSetFlags(TSelf(wxStyledTextCtrl) pObject, int indicator, int flags);
void wxStyledTextCtrl_IndicatorSetHoverStyle(TSelf(wxStyledTextCtrl) pObject, int indicator,
                                             int indicatorStyle);
void wxStyledTextCtrl_IndicatorSetOutlineAlpha(TSelf(wxStyledTextCtrl) pObject, int indicator,
                                               int alpha);
void wxStyledTextCtrl_IndicatorSetUnder(TSelf(wxStyledTextCtrl) pObject, int indicator,
                                        TBool under);
int wxStyledTextCtrl_IndicatorStart(TSelf(wxStyledTextCtrl) pObject, int indicator, int pos);
int wxStyledTextCtrl_IndicatorValueAt(TSelf(wxStyledTextCtrl) pObject, int indicator, int pos);
void wxStyledTextCtrl_InsertTextRaw(TSelf(wxStyledTextCtrl) pObject, int pos, TString text);
TBool wxStyledTextCtrl_IsRangeWord(TSelf(wxStyledTextCtrl) pObject, int start, int end);
void wxStyledTextCtrl_LineCut(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineDelete(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineDownExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineDownRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineEndExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineEndRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineEndWrap(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineEndWrapExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineReverse(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineScrollDown(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineScrollUp(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineTranspose(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineUpExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_LineUpRectExtend(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_LoadFileWithType(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) filename,
                                        int fileType);
void wxStyledTextCtrl_LoadLexerLibrary(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) path);
void wxStyledTextCtrl_LowerCase(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_MarginGetStyle(TSelf(wxStyledTextCtrl) pObject, int line);
int wxStyledTextCtrl_MarginGetStyleOffset(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_MarginGetStyles(TSelf(wxStyledTextCtrl) pObject, int line);
TString wxStyledTextCtrl_MarginGetText(TSelf(wxStyledTextCtrl) pObject, int line);
void wxStyledTextCtrl_MarginSetStyle(TSelf(wxStyledTextCtrl) pObject, int line, int style);
void wxStyledTextCtrl_MarginSetStyleOffset(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_MarginSetStyles(TSelf(wxStyledTextCtrl) pObject, int line,
                                      TClass(wxString) styles);
void wxStyledTextCtrl_MarginSetText(TSelf(wxStyledTextCtrl) pObject, int line,
                                    TClass(wxString) text);
void wxStyledTextCtrl_MarginTextClearAll(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MarkerAddSet(TSelf(wxStyledTextCtrl) pObject, int line, int markerSet);
void wxStyledTextCtrl_MarkerDefineRGBAImage(TSelf(wxStyledTextCtrl) pObject, int markerNumber,
                                            TBytesIn pixels);
void wxStyledTextCtrl_MarkerEnableHighlight(TSelf(wxStyledTextCtrl) pObject, TBool enabled);
int wxStyledTextCtrl_MarkerHandleFromLine(TSelf(wxStyledTextCtrl) pObject, int line, int which);
int wxStyledTextCtrl_MarkerNumberFromLine(TSelf(wxStyledTextCtrl) pObject, int line, int which);
void wxStyledTextCtrl_MarkerSetAlpha(TSelf(wxStyledTextCtrl) pObject, int markerNumber, int alpha);
void wxStyledTextCtrl_MoveSelectedLinesDown(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MoveSelectedLinesUp(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MultiEdgeClearAll(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MultipleSelectAddEach(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MultipleSelectAddNext(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_NameOfStyle(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_NewLine(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_PageDownExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_PageDownRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_PageUpExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_PageUpRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ParaDown(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ParaDownExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ParaUp(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ParaUpExtend(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_PositionRelative(TSelf(wxStyledTextCtrl) pObject, int pos, int relative);
int wxStyledTextCtrl_PositionRelativeCodeUnits(TSelf(wxStyledTextCtrl) pObject, int pos,
                                               int relative);
TClassOwned(wxPoint) wxStyledTextCtrl_PositionToCoords(TSelf(wxStyledTextCtrl) pObject, long pos);
TString wxStyledTextCtrl_PropertyNames(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_PropertyType(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) name);
void wxStyledTextCtrl_RGBAImageSetHeight(TSelf(wxStyledTextCtrl) pObject, int height);
void wxStyledTextCtrl_RGBAImageSetScale(TSelf(wxStyledTextCtrl) pObject, int scalePercent);
void wxStyledTextCtrl_RGBAImageSetWidth(TSelf(wxStyledTextCtrl) pObject, int width);
void wxStyledTextCtrl_RegisterRGBAImage(TSelf(wxStyledTextCtrl) pObject, int type, TBytesIn pixels);
void wxStyledTextCtrl_ReleaseAllExtendedStyles(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ReplaceSelectionRaw(TSelf(wxStyledTextCtrl) pObject, TString text);
int wxStyledTextCtrl_ReplaceTargetRERaw(TSelf(wxStyledTextCtrl) pObject, TString text, int length);
int wxStyledTextCtrl_ReplaceTargetRaw(TSelf(wxStyledTextCtrl) pObject, TString text, int length);
void wxStyledTextCtrl_RotateSelection(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_SaveFileWithType(TSelf(wxStyledTextCtrl) pObject, TClass(wxString) filename,
                                        int fileType);
void wxStyledTextCtrl_ScrollRange(TSelf(wxStyledTextCtrl) pObject, int secondary, int primary);
void wxStyledTextCtrl_ScrollToEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ScrollToStart(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_SelectionDuplicate(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_SetAccessibility(TSelf(wxStyledTextCtrl) pObject, int accessibility);
void wxStyledTextCtrl_SetAdditionalCaretsBlink(TSelf(wxStyledTextCtrl) pObject,
                                               TBool additionalCaretsBlink);
void wxStyledTextCtrl_SetAdditionalCaretsVisible(TSelf(wxStyledTextCtrl) pObject,
                                                 TBool additionalCaretsVisible);
void wxStyledTextCtrl_SetAdditionalSelAlpha(TSelf(wxStyledTextCtrl) pObject, int alpha);
void wxStyledTextCtrl_SetAutomaticFold(TSelf(wxStyledTextCtrl) pObject, int automaticFold);
void wxStyledTextCtrl_SetCaretLineBackAlpha(TSelf(wxStyledTextCtrl) pObject, int alpha);
void wxStyledTextCtrl_SetCaretLineFrame(TSelf(wxStyledTextCtrl) pObject, int width);
void wxStyledTextCtrl_SetCaretLineVisibleAlways(TSelf(wxStyledTextCtrl) pObject,
                                                TBool alwaysVisible);
void wxStyledTextCtrl_SetCaretSticky(TSelf(wxStyledTextCtrl) pObject, int useCaretStickyBehaviour);
void wxStyledTextCtrl_SetCaretStyle(TSelf(wxStyledTextCtrl) pObject, int caretStyle);
void wxStyledTextCtrl_SetCharacterCategoryOptimization(TSelf(wxStyledTextCtrl) pObject,
                                                       int countCharacters);
void wxStyledTextCtrl_SetCharsDefault(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_SetCommandEvents(TSelf(wxStyledTextCtrl) pObject, TBool commandEvents);
void wxStyledTextCtrl_SetCustomDrawn(TSelf(wxStyledTextCtrl) pObject, TBool customDrawn);
void wxStyledTextCtrl_SetDefaultFoldDisplayText(TSelf(wxStyledTextCtrl) pObject,
                                                TClass(wxString) text);
void wxStyledTextCtrl_SetEmptySelection(TSelf(wxStyledTextCtrl) pObject, int caret);
void wxStyledTextCtrl_SetExtraAscent(TSelf(wxStyledTextCtrl) pObject, int extraAscent);
void wxStyledTextCtrl_SetExtraDescent(TSelf(wxStyledTextCtrl) pObject, int extraDescent);
void wxStyledTextCtrl_SetFirstVisibleLine(TSelf(wxStyledTextCtrl) pObject, int displayLine);
void wxStyledTextCtrl_SetFontQuality(TSelf(wxStyledTextCtrl) pObject, int fontQuality);
void wxStyledTextCtrl_SetHotspotSingleLine(TSelf(wxStyledTextCtrl) pObject, TBool singleLine);
void wxStyledTextCtrl_SetIMEInteraction(TSelf(wxStyledTextCtrl) pObject, int imeInteraction);
void wxStyledTextCtrl_SetIdentifier(TSelf(wxStyledTextCtrl) pObject, int identifier);
void wxStyledTextCtrl_SetIdentifiers(TSelf(wxStyledTextCtrl) pObject, int style,
                                     TClass(wxString) identifiers);
void wxStyledTextCtrl_SetIdleStyling(TSelf(wxStyledTextCtrl) pObject, int idleStyling);
void wxStyledTextCtrl_SetIndicatorCurrent(TSelf(wxStyledTextCtrl) pObject, int indicator);
void wxStyledTextCtrl_SetIndicatorValue(TSelf(wxStyledTextCtrl) pObject, int value);
void wxStyledTextCtrl_SetLineEndTypesAllowed(TSelf(wxStyledTextCtrl) pObject, int lineEndBitSet);
void wxStyledTextCtrl_SetMainSelection(TSelf(wxStyledTextCtrl) pObject, int selection);
void wxStyledTextCtrl_SetMarginCount(TSelf(wxStyledTextCtrl) pObject, int margins);
void wxStyledTextCtrl_SetMarginCursor(TSelf(wxStyledTextCtrl) pObject, int margin, int cursor);
void wxStyledTextCtrl_SetMarginOptions(TSelf(wxStyledTextCtrl) pObject, int marginOptions);
void wxStyledTextCtrl_SetModified(TSelf(wxStyledTextCtrl) pObject, TBool modified);
void wxStyledTextCtrl_SetMouseSelectionRectangularSwitch(TSelf(wxStyledTextCtrl) pObject,
                                                         TBool mouseSelectionRectangularSwitch);
void wxStyledTextCtrl_SetMouseWheelCaptures(TSelf(wxStyledTextCtrl) pObject, TBool captures);
void wxStyledTextCtrl_SetPasteConvertEndings(TSelf(wxStyledTextCtrl) pObject, TBool convert);
void wxStyledTextCtrl_SetPhasesDraw(TSelf(wxStyledTextCtrl) pObject, int phases);
void wxStyledTextCtrl_SetPositionCacheSize(TSelf(wxStyledTextCtrl) pObject, int size);
void wxStyledTextCtrl_SetPunctuationChars(TSelf(wxStyledTextCtrl) pObject,
                                          TClass(wxString) characters);
void wxStyledTextCtrl_SetRectangularSelectionAnchor(TSelf(wxStyledTextCtrl) pObject, int anchor);
void wxStyledTextCtrl_SetRectangularSelectionAnchorVirtualSpace(TSelf(wxStyledTextCtrl) pObject,
                                                                int space);
void wxStyledTextCtrl_SetRectangularSelectionCaret(TSelf(wxStyledTextCtrl) pObject, int caret);
void wxStyledTextCtrl_SetRectangularSelectionCaretVirtualSpace(TSelf(wxStyledTextCtrl) pObject,
                                                               int space);
void wxStyledTextCtrl_SetRectangularSelectionModifier(TSelf(wxStyledTextCtrl) pObject,
                                                      int modifier);
void wxStyledTextCtrl_SetRepresentation(TSelf(wxStyledTextCtrl) pObject,
                                        TClass(wxString) encodedCharacter,
                                        TClass(wxString) representation);
void wxStyledTextCtrl_SetScrollWidthTracking(TSelf(wxStyledTextCtrl) pObject, TBool tracking);
void wxStyledTextCtrl_SetSelAlpha(TSelf(wxStyledTextCtrl) pObject, int alpha);
void wxStyledTextCtrl_SetSelEOLFilled(TSelf(wxStyledTextCtrl) pObject, TBool filled);
void wxStyledTextCtrl_SetSelectionMode(TSelf(wxStyledTextCtrl) pObject, int selectionMode);
void wxStyledTextCtrl_SetSelectionNAnchor(TSelf(wxStyledTextCtrl) pObject, int selection,
                                          int anchor);
void wxStyledTextCtrl_SetSelectionNAnchorVirtualSpace(TSelf(wxStyledTextCtrl) pObject,
                                                      int selection, int space);
void wxStyledTextCtrl_SetSelectionNCaret(TSelf(wxStyledTextCtrl) pObject, int selection, int caret);
void wxStyledTextCtrl_SetSelectionNCaretVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int selection,
                                                     int space);
void wxStyledTextCtrl_SetSelectionNEnd(TSelf(wxStyledTextCtrl) pObject, int selection, int caret);
void wxStyledTextCtrl_SetSelectionNStart(TSelf(wxStyledTextCtrl) pObject, int selection,
                                         int anchor);
void wxStyledTextCtrl_SetTabDrawMode(TSelf(wxStyledTextCtrl) pObject, int tabDrawMode);
void wxStyledTextCtrl_SetTabMinimumWidth(TSelf(wxStyledTextCtrl) pObject, int pixels);
void wxStyledTextCtrl_SetTargetEndVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int space);
void wxStyledTextCtrl_SetTargetRange(TSelf(wxStyledTextCtrl) pObject, int start, int end);
void wxStyledTextCtrl_SetTargetStartVirtualSpace(TSelf(wxStyledTextCtrl) pObject, int space);
void wxStyledTextCtrl_SetTextRaw(TSelf(wxStyledTextCtrl) pObject, TString text);
void wxStyledTextCtrl_SetUseAntiAliasing(TSelf(wxStyledTextCtrl) pObject, TBool useAA);
void wxStyledTextCtrl_SetVirtualSpaceOptions(TSelf(wxStyledTextCtrl) pObject,
                                             int virtualSpaceOptions);
void wxStyledTextCtrl_SetWhitespaceChars(TSelf(wxStyledTextCtrl) pObject,
                                         TClass(wxString) characters);
void wxStyledTextCtrl_SetWhitespaceSize(TSelf(wxStyledTextCtrl) pObject, int size);
void wxStyledTextCtrl_SetWrapIndentMode(TSelf(wxStyledTextCtrl) pObject, int wrapIndentMode);
void wxStyledTextCtrl_SetWrapStartIndent(TSelf(wxStyledTextCtrl) pObject, int indent);
void wxStyledTextCtrl_SetWrapVisualFlagsLocation(TSelf(wxStyledTextCtrl) pObject,
                                                 int wrapVisualFlagsLocation);
void wxStyledTextCtrl_StutteredPageDown(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_StutteredPageDownExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_StutteredPageUp(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_StutteredPageUpExtend(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_StyleGetBold(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_StyleGetCase(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetChangeable(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_StyleGetCharacterSet(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetEOLFilled(TSelf(wxStyledTextCtrl) pObject, int style);
TString wxStyledTextCtrl_StyleGetFaceName(TSelf(wxStyledTextCtrl) pObject, int style);
TClassOwned(wxFont) wxStyledTextCtrl_StyleGetFont(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetHotSpot(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetItalic(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_StyleGetSize(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetUnderline(TSelf(wxStyledTextCtrl) pObject, int style);
TBool wxStyledTextCtrl_StyleGetVisible(TSelf(wxStyledTextCtrl) pObject, int style);
int wxStyledTextCtrl_StyleGetWeight(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_StyleSetWeight(TSelf(wxStyledTextCtrl) pObject, int style, int weight);
void wxStyledTextCtrl_SwapMainAnchorCaret(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_Tab(TSelf(wxStyledTextCtrl) pObject);
TString wxStyledTextCtrl_TagsOfStyle(TSelf(wxStyledTextCtrl) pObject, int style);
void wxStyledTextCtrl_TargetWholeDocument(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ToggleCaretSticky(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ToggleFoldShowText(TSelf(wxStyledTextCtrl) pObject, int line,
                                         TClass(wxString) text);
void wxStyledTextCtrl_UpperCase(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHome(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeDisplay(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeDisplayExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeRectExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeWrap(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VCHomeWrapExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_VerticalCentreCaret(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordLeft(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordLeftEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordLeftEndExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordLeftExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordRight(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordRightEnd(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordRightEndExtend(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_WordRightExtend(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_WrapCount(TSelf(wxStyledTextCtrl) pObject, int docLine);
void wxStyledTextCtrl_ZoomIn(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_ZoomOut(TSelf(wxStyledTextCtrl) pObject);
TClassOwned(wxVersionInfo) wxStyledTextCtrl_GetLexerVersionInfo();
TClassOwned(wxVersionInfo) wxStyledTextCtrl_GetLibraryVersionInfo();
void wxStyledTextCtrl_DiscardEdits(TSelf(wxStyledTextCtrl) pObject);
int wxStyledTextCtrl_GetLineLength(TSelf(wxStyledTextCtrl) pObject, long lineNo);
TString wxStyledTextCtrl_GetLineText(TSelf(wxStyledTextCtrl) pObject, long lineNo);
int wxStyledTextCtrl_GetNumberOfLines(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_IsModified(TSelf(wxStyledTextCtrl) pObject);
void wxStyledTextCtrl_MarkDirty(TSelf(wxStyledTextCtrl) pObject);
TBool wxStyledTextCtrl_PositionToXY(TSelf(wxStyledTextCtrl) pObject, long pos, TLongOut x,
                                    TLongOut y);
void wxStyledTextCtrl_ShowPosition(TSelf(wxStyledTextCtrl) pObject, long pos);
long wxStyledTextCtrl_XYToPosition(TSelf(wxStyledTextCtrl) pObject, long x, long y);

// wxStyledTextEvent derives from wxCommandEvent; the payload accessors below are
// the members wx/stc/stc.h adds on top of that chain (GetToken/GetUpdated/
// GetAnnotationLinesAdded/GetListCompletionMethod/GetDragFlags and their setters).
TClassDefExtend(wxStyledTextEvent, wxCommandEvent)

    int wxStyledTextEvent_GetAnnotationsLinesAdded(TSelf(wxStyledTextEvent) pObject);
int wxStyledTextEvent_GetDragFlags(TSelf(wxStyledTextEvent) pObject);
int wxStyledTextEvent_GetListCompletionMethod(TSelf(wxStyledTextEvent) pObject);
int wxStyledTextEvent_GetToken(TSelf(wxStyledTextEvent) pObject);
int wxStyledTextEvent_GetUpdated(TSelf(wxStyledTextEvent) pObject);
void wxStyledTextEvent_SetAnnotationLinesAdded(TSelf(wxStyledTextEvent) pObject, int val);
void wxStyledTextEvent_SetDragFlags(TSelf(wxStyledTextEvent) pObject, int flags);
void wxStyledTextEvent_SetListCompletionMethod(TSelf(wxStyledTextEvent) pObject, int val);
void wxStyledTextEvent_SetToken(TSelf(wxStyledTextEvent) pObject, int val);
void wxStyledTextEvent_SetUpdated(TSelf(wxStyledTextEvent) pObject, int val);

// The wx minimap is built by `new wxStyledTextCtrlMiniMap(parent, edit)`. The
// generated block declares only the bool Create(parent, edit) instance method, so
// this allocating form supplies the factory a binding needs (no self parameter).
TClassDefExtend(wxStyledTextCtrlMiniMap, wxStyledTextCtrl) TClassOwned(wxStyledTextCtrlMiniMap)
    wxStyledTextCtrlMiniMap_CreateDefault(TClass(wxWindow) parent, TClass(wxStyledTextCtrl) edit);
