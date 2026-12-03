#pragma once

/* Phase 6, residual wave R8b (plan section 6.1) -- the GDI / graphics / DC / validator
 * families that the earlier waves left absent.
 *
 * Shapes follow docs/expressiveness.md:
 *   - a value returned by value is TClassOwned (the caller owns the copy);
 *   - a reference/iterator return does not cross (ledger: non-portable);
 *   - an in-place mutator returns void, so the fluent `X&` C++ return is not re-exported;
 *   - a wxString result is TString (dup'ed UTF-8, released with wxCFree);
 *   - an enumeration crosses as int and a bool as TBool.
 *
 * This file is included last from kwx_classes.h on purpose: member-inventory pairs one
 * export per declared C signature in declaration order, so a new overload of an existing
 * member (wxSize::IncBy, wxColour::MakeDisabled) must be declared after the export of the
 * same name that is already there.
 */

/* ------------------------------------------------------------------------- */
/* wxGDIObject: the IsOk/IsNull/Ok pair every GDI class inherits.            */
/* Wrapping it once is enough -- the model chain reaches it from wxBitmap,   */
/* wxBrush, wxCursor, wxFont, wxIcon, wxPalette, wxPen and wxRegion.         */
/* ------------------------------------------------------------------------- */

TClassDef(wxGDIObject) TBool wxGDIObject_IsOk(TSelf(wxGDIObject) pObject);
TBool wxGDIObject_IsNull(TSelf(wxGDIObject) pObject);
TBool wxGDIObject_Ok(TSelf(wxGDIObject) pObject);

/* ------------------------------------------------------------------------- */
/* wxAcceleratorTable                                                        */
/* ------------------------------------------------------------------------- */

TClassDef(wxAcceleratorTable) TBool wxAcceleratorTable_Ok(TSelf(wxAcceleratorTable) pObject);

/* ------------------------------------------------------------------------- */
/* wxBitmap                                                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxBitmap) TBool wxBitmap_IsDIB(TSelf(wxBitmap) pObject);
double wxBitmap_GetScaledWidth(TSelf(wxBitmap) pObject);
double wxBitmap_GetScaledHeight(TSelf(wxBitmap) pObject);
TClassOwned(wxSize) wxBitmap_GetScaledSize(TSelf(wxBitmap) pObject);
/* Borrowed: the bitmap the DC selected, or null when it is not selected into one. */
TClass(wxDC) wxBitmap_GetSelectedInto(TSelf(wxBitmap) pObject);

/* ------------------------------------------------------------------------- */
/* wxBrush                                                                   */
/* ------------------------------------------------------------------------- */

TClassDef(wxBrush) TBool wxBrush_IsHatch(TSelf(wxBrush) pObject);
TBool wxBrush_IsTransparent(TSelf(wxBrush) pObject);
TBool wxBrush_IsNonTransparent(TSelf(wxBrush) pObject);

/* ------------------------------------------------------------------------- */
/* wxBufferedPaintDC                                                         */
/* ------------------------------------------------------------------------- */

TClassDef(wxBufferedPaintDC) int wxBufferedPaintDC_GetStyle(TSelf(wxBufferedPaintDC) pObject);
void wxBufferedPaintDC_SetStyle(TSelf(wxBufferedPaintDC) pObject, int style);
void wxBufferedPaintDC_UnMask(TSelf(wxBufferedPaintDC) pObject);

/* ------------------------------------------------------------------------- */
/* wxColour                                                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxColour)
    /* wxColour(const char*): the argument is UTF-8, never the locale encoding. */
    TClass(wxColour) wxColour_CreateUTF8(TString colourName);
TClassOwned(wxColour) wxColour_ChangeLightness(TSelf(wxColour) pObject, int alpha);
TUInt wxColour_GetRed(TSelf(wxColour) pObject);
TUInt wxColour_GetGreen(TSelf(wxColour) pObject);
TUInt wxColour_GetBlue(TSelf(wxColour) pObject);
TUInt wxColour_GetAlpha(TSelf(wxColour) pObject);
double wxColour_GetLuminance(TSelf(wxColour) pObject);
TUInt32 wxColour_GetRGB(TSelf(wxColour) pObject);
TUInt32 wxColour_GetRGBA(TSelf(wxColour) pObject);
TBool wxColour_IsOpaque(TSelf(wxColour) pObject);
TBool wxColour_IsTranslucent(TSelf(wxColour) pObject);
TBool wxColour_IsTransparent(TSelf(wxColour) pObject);
TBool wxColour_IsSolid(TSelf(wxColour) pObject);
TBool wxColour_Ok(TSelf(wxColour) pObject);
/* C++ default: brightness = 255.  In-place, so the fluent wxColour& return is void. */
void wxColour_MakeDisabledInPlace(TSelf(wxColour) pObject, int brightness);
/* Channel values are 0..255 (wxColour::AlphaBlend takes unsigned char). */
TUInt8 wxColour_AlphaBlend(int foreground, int background, double alpha);

/* ------------------------------------------------------------------------- */
/* wxColourData                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxColourData) TBool
    wxColourData_FromString(TSelf(wxColourData) pObject, TClass(wxString) str);
TString wxColourData_ToString(TSelf(wxColourData) pObject);
TBool wxColourData_GetChooseAlpha(TSelf(wxColourData) pObject);

/* ------------------------------------------------------------------------- */
/* wxColourDatabase                                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxColourDatabase) TClass(wxColourDatabase) wxColourDatabase_Create();
void wxColourDatabase_Delete(TSelf(wxColourDatabase) pObject);

/* ------------------------------------------------------------------------- */
/* wxCursor                                                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxCursor) TClassOwned(wxPoint) wxCursor_GetHotSpot(TSelf(wxCursor) pObject);

/* ------------------------------------------------------------------------- */
/* wxDC -- the value-returning GetSize/GetSizeMM forms; the out-parameter    */
/* forms are already exported as wxDC_GetSize / wxDC_GetSizeMM.              */
/* ------------------------------------------------------------------------- */

TClassDef(wxDC) TClassOwned(wxSize) wxDC_GetSizeValue(TSelf(wxDC) pObject);
TClassOwned(wxSize) wxDC_GetSizeMMValue(TSelf(wxDC) pObject);
TClassOwned(wxAffineMatrix2D) wxDC_GetTransformMatrix(TSelf(wxDC) pObject);
void wxDC_ResetTransformMatrix(TSelf(wxDC) pObject);

/* ------------------------------------------------------------------------- */
/* wxDataFormat                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxDataFormat) TUInt32 wxDataFormat_GetFormatId(TSelf(wxDataFormat) pObject);
TBool wxDataFormat_IsStandard(TSelf(wxDataFormat) pObject);

/* ------------------------------------------------------------------------- */
/* wxFont                                                                    */
/* ------------------------------------------------------------------------- */

TClassDef(wxFont) TClassOwned(wxFont) wxFont_New(TClass(wxString) nativeFontDesc);

/* ------------------------------------------------------------------------- */
/* wxFontData                                                                */
/* ------------------------------------------------------------------------- */

TClassDef(wxFontData) TBool wxFontData_GetRestrictSelection(TSelf(wxFontData) pObject);
void wxFontData_RestrictSelection(TSelf(wxFontData) pObject, int flags);

/* ------------------------------------------------------------------------- */
/* wxFontEnumerator                                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxFontEnumerator) TClassOwned(wxArrayString)
    wxFontEnumerator_GetEncodings(TClass(wxString) facename);
void wxFontEnumerator_InvalidateCache();
TBool wxFontEnumerator_IsValidFacename(TClass(wxString) facename);
TBool wxFontEnumerator_OnFacename(TSelf(wxFontEnumerator) pObject, TClass(wxString) facename);
TBool wxFontEnumerator_OnFontEncoding(TSelf(wxFontEnumerator) pObject, TClass(wxString) facename,
                                      TClass(wxString) encoding);

/* ------------------------------------------------------------------------- */
/* wxFontMapper                                                              */
/* ------------------------------------------------------------------------- */

TClassDef(wxFontMapper) void wxFontMapper_SetConfigPath(TSelf(wxFontMapper) pObject,
                                                        TClass(wxString) prefix);
void wxFontMapper_SetDialogTitle(TSelf(wxFontMapper) pObject, TClass(wxString) title);
TString wxFontMapper_GetDefaultConfigPath();
int wxFontMapper_GetEncodingFromName(TClass(wxString) name);
void wxFontMapper_Reset();
TBool wxFontMapper_IsDummy(TSelf(wxFontMapper) pObject);

/* ------------------------------------------------------------------------- */
/* wxGraphicsBitmap                                                          */
/* ------------------------------------------------------------------------- */

TClassDef(wxGraphicsBitmap) TClassOwned(wxImage)
    wxGraphicsBitmap_ConvertToImage(TSelf(wxGraphicsBitmap) pObject);

/* ------------------------------------------------------------------------- */
/* wxGraphicsContext -- wxSVGGraphicsContext inherits every one of these.    */
/* ------------------------------------------------------------------------- */

TClassDef(wxGraphicsContext) void wxGraphicsContext_DisableOffset(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_EnableOffset(TSelf(wxGraphicsContext) pObject, TBool enable);
TBool wxGraphicsContext_OffsetEnabled(TSelf(wxGraphicsContext) pObject);
TBool wxGraphicsContext_ShouldOffset(TSelf(wxGraphicsContext) pObject);
double wxGraphicsContext_GetContentScaleFactor(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_SetContentScaleFactor(TSelf(wxGraphicsContext) pObject, double factor);
TClass(wxWindow) wxGraphicsContext_GetWindow(TSelf(wxGraphicsContext) pObject);
int wxGraphicsContext_ToDIP(TSelf(wxGraphicsContext) pObject, int value);
void wxGraphicsContext_EndDoc(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_EndPage(TSelf(wxGraphicsContext) pObject);
void wxGraphicsContext_Flush(TSelf(wxGraphicsContext) pObject);
int wxGraphicsContext_GetAntialiasMode(TSelf(wxGraphicsContext) pObject);
int wxGraphicsContext_GetCompositionMode(TSelf(wxGraphicsContext) pObject);
int wxGraphicsContext_GetInterpolationQuality(TSelf(wxGraphicsContext) pObject);
TBool wxGraphicsContext_StartDoc(TSelf(wxGraphicsContext) pObject, TClass(wxString) message);

/* ------------------------------------------------------------------------- */
/* wxGraphicsPenInfo -- the getters of wxPenInfoBase<wxGraphicsPenInfo>.     */
/* ------------------------------------------------------------------------- */

TClassDef(wxGraphicsPenInfo) int wxGraphicsPenInfo_GetCap(TSelf(wxGraphicsPenInfo) pObject);
TClassOwned(wxColour) wxGraphicsPenInfo_GetColour(TSelf(wxGraphicsPenInfo) pObject);
int wxGraphicsPenInfo_GetDashCount(TSelf(wxGraphicsPenInfo) pObject);
int wxGraphicsPenInfo_GetGradientType(TSelf(wxGraphicsPenInfo) pObject);
int wxGraphicsPenInfo_GetJoin(TSelf(wxGraphicsPenInfo) pObject);
TClassOwned(wxBitmap) wxGraphicsPenInfo_GetStipple(TSelf(wxGraphicsPenInfo) pObject);
int wxGraphicsPenInfo_GetStyle(TSelf(wxGraphicsPenInfo) pObject);
TBool wxGraphicsPenInfo_IsTransparent(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetWidth(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetX1(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetY1(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetX2(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetY2(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetStartX(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetStartY(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetEndX(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetEndY(TSelf(wxGraphicsPenInfo) pObject);
double wxGraphicsPenInfo_GetRadius(TSelf(wxGraphicsPenInfo) pObject);

/* ------------------------------------------------------------------------- */
/* wxImageList                                                               */
/* ------------------------------------------------------------------------- */

TClassDef(wxImageList) TClass(wxImageList) wxImageList_CreateDefault();
TClassOwned(wxBitmap) wxImageList_GetBitmap(TSelf(wxImageList) pObject, int index);
TClassOwned(wxIcon) wxImageList_GetIcon(TSelf(wxImageList) pObject, int index);

TClassDef(wxMask) TClassOwned(wxBitmap) wxMask_GetBitmap(TSelf(wxMask) pObject);

/* ------------------------------------------------------------------------- */
/* wxPalette                                                                 */
/* ------------------------------------------------------------------------- */

TClassDef(wxPalette) int wxPalette_GetColoursCount(TSelf(wxPalette) pObject);

/* ------------------------------------------------------------------------- */
/* wxPen                                                                     */
/* ------------------------------------------------------------------------- */

TClassDef(wxPen) int wxPen_GetQuality(TSelf(wxPen) pObject);
int wxPen_GetDashCount(TSelf(wxPen) pObject);
TBool wxPen_IsTransparent(TSelf(wxPen) pObject);
TBool wxPen_IsNonTransparent(TSelf(wxPen) pObject);

/* ------------------------------------------------------------------------- */
/* wxPenInfo                                                                 */
/* ------------------------------------------------------------------------- */

TClassDef(wxPenInfo) int wxPenInfo_GetCap(TSelf(wxPenInfo) pObject);
TClassOwned(wxColour) wxPenInfo_GetColour(TSelf(wxPenInfo) pObject);
int wxPenInfo_GetDashCount(TSelf(wxPenInfo) pObject);
int wxPenInfo_GetJoin(TSelf(wxPenInfo) pObject);
TClassOwned(wxBitmap) wxPenInfo_GetStipple(TSelf(wxPenInfo) pObject);
int wxPenInfo_GetStyle(TSelf(wxPenInfo) pObject);
TBool wxPenInfo_IsTransparent(TSelf(wxPenInfo) pObject);

/* ------------------------------------------------------------------------- */
/* wxPoint / wxRect / wxSize -- the remaining value-class members.           */
/* ------------------------------------------------------------------------- */

TClassDef(wxPoint) TClass(wxPoint) wxPoint_CreateDefault();

TClassDef(wxRect) TClass(wxRect) wxRect_CreateDefault();
TClassOwned(wxPoint) wxRect_GetBottomRight(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetLeftBottom(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetRightBottom(TSelf(wxRect) pObject);
TClassOwned(wxPoint) wxRect_GetRightTop(TSelf(wxRect) pObject);
TBool wxRect_IsEmpty(TSelf(wxRect) pObject);
void wxRect_SetBottom(TSelf(wxRect) pObject, int bottom);
void wxRect_SetRight(TSelf(wxRect) pObject, int right);
void wxRect_SetTop(TSelf(wxRect) pObject, int top);

TClassDef(wxSize) TClass(wxSize) wxSize_CreateDefault();
void wxSize_DecBy(TSelf(wxSize) pObject, int delta_x, int delta_y);
void wxSize_DecByAmount(TSelf(wxSize) pObject, int amount);
int wxSize_GetX(TSelf(wxSize) pObject);
int wxSize_GetY(TSelf(wxSize) pObject);
void wxSize_IncByAmount(TSelf(wxSize) pObject, int amount);
TBool wxSize_IsEmpty(TSelf(wxSize) pObject);
void wxSize_Set(TSelf(wxSize) pObject, int new_x, int new_y);

/* ------------------------------------------------------------------------- */
/* wxRegion                                                                  */
/* ------------------------------------------------------------------------- */

TClassDef(wxRegion) TClassOwned(wxBitmap) wxRegion_ConvertToBitmap(TSelf(wxRegion) pObject);
TBool wxRegion_Empty(TSelf(wxRegion) pObject);

/* ------------------------------------------------------------------------- */
/* wxSVGAttributes -- the fluent setters, in place, so they return void.     */
/* ------------------------------------------------------------------------- */

TClassDef(wxSVGAttributes) void wxSVGAttributes_AriaDescribedBy(TSelf(wxSVGAttributes) pObject,
                                                                TClass(wxString) id);
void wxSVGAttributes_AriaDetails(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_AriaHidden(TSelf(wxSVGAttributes) pObject, TBool hidden);
void wxSVGAttributes_AriaLabelledBy(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);
void wxSVGAttributes_AriaRoleDescription(TSelf(wxSVGAttributes) pObject, TClass(wxString) desc);
void wxSVGAttributes_Class(TSelf(wxSVGAttributes) pObject, TClass(wxString) className);
void wxSVGAttributes_Id(TSelf(wxSVGAttributes) pObject, TClass(wxString) id);

/* ------------------------------------------------------------------------- */
/* wxTextValidator                                                           */
/* ------------------------------------------------------------------------- */

TClassDef(wxTextValidator) void wxTextValidator_AddCharExcludes(TSelf(wxTextValidator) pObject,
                                                                TClass(wxString) chars);
void wxTextValidator_AddExclude(TSelf(wxTextValidator) pObject, TClass(wxString) exclude);
void wxTextValidator_AddInclude(TSelf(wxTextValidator) pObject, TClass(wxString) include);
TClass(wxTextEntry) wxTextValidator_GetTextEntry(TSelf(wxTextValidator) pObject);
TString wxTextValidator_IsValid(TSelf(wxTextValidator) pObject, TClass(wxString) str);
