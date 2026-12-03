#pragma once

// Phase 6, residual wave R8d part 1 (plan section 6.1) -- the type-system, serialization,
// stream, file and value-type classes that the earlier waves left absent: wxCharBuffer,
// wxFFile and the file streams, the counting/data/text streams, the archive and filter class
// factories, wxFileConfig, wxRegKey, the small value types (wxIconLocation, wxItemAttr,
// wxPoint2DDouble, wxPrintPageRange, wxPathList, wxRegionIterator, wxTreeItemId,
// wxTouchSequenceId), wxXmlResource and wxAuiSerializer.
//
// Shapes follow docs/expressiveness.md:
//   - a value returned by value is TClassOwned (the caller owns the copy);
//   - a class returned by reference is a borrowed TClass, valid while the owner lives;
//   - a wxString result is TString (dup'ed UTF-8, released with wxCFree);
//   - an in-place mutator returns void;
//   - a 64-bit offset or count crosses as TInt64 because wxWidgets stores it in
//     wxFileOffset / wxUint64.
//
// Members that cannot cross are recorded in include/gen/kwx_exclusions.tsv instead of being
// declared here: the extended-RTTI reflection and persistence surface (wxUSE_EXTENDED_RTTI is
// 0 in this build), the template smart pointers, the wxList iterator container, the abstract
// serializer/loader hooks, and the public data fields that a port reads through an accessor.
//
// This file is included last from kwx_classes.h on purpose: member-inventory pairs one export
// per declared C signature in declaration order, so a new overload of an existing member must
// be declared after the export of the same name that is already there.

// ---------------------------------------------------------------------------
// wxCharBuffer (wx/buffer.h) -- the owning char buffer behind TString.
// ---------------------------------------------------------------------------

// Borrowed: the pointer is the buffer's own storage, valid until the buffer changes.
TChar* wxCharBuffer_data(TSelf(wxCharBuffer) pObject);
// Grows or shrinks the owned buffer; false means reallocation failed and the buffer is intact.
TBool wxCharBuffer_extend(TSelf(wxCharBuffer) pObject, size_t len);
size_t wxCharBuffer_length(TSelf(wxCharBuffer) pObject);
// Hands the storage to the caller, who must release it with free(); the buffer is left empty.
TChar* wxCharBuffer_release(TSelf(wxCharBuffer) pObject);
void wxCharBuffer_reset(TSelf(wxCharBuffer) pObject);
void wxCharBuffer_shrink(TSelf(wxCharBuffer) pObject, size_t len);

// ---------------------------------------------------------------------------
// wxFFile and the FILE*-backed streams (wx/ffile.h, wx/wfstream.h)
// ---------------------------------------------------------------------------

// The C++ constructor opens the file, so Create() is what `wxFFile file(path, mode)` does: on
// failure the object reports Eof()/Error() only when it is in an error state, and IsOpened()
// is false. The mode defaults to "r" in C++; pass it explicitly.
TClass(wxFFile) wxFFile_CreateDefault();
TClass(wxFFile) wxFFile_Create(TClass(wxString) fileName, TClass(wxString) mode);
void wxFFile_Delete(TSelf(wxFFile) pObject);
TBool wxFFile_Open(TSelf(wxFFile) pObject, TClass(wxString) fileName, TClass(wxString) mode);
TBool wxFFile_Close(TSelf(wxFFile) pObject);
// Borrowed: the FILE* the object holds. Detach() also clears it, so the object no longer
// closes the stream and the caller owns it.
void* wxFFile_Detach(TSelf(wxFFile) pObject);
void* wxFFile_fp(TSelf(wxFFile) pObject);
TBool wxFFile_Eof(TSelf(wxFFile) pObject);
TBool wxFFile_Error(TSelf(wxFFile) pObject);
TBool wxFFile_Flush(TSelf(wxFFile) pObject);
TBool wxFFile_FlushAndSync(TSelf(wxFFile) pObject);
int wxFFile_GetKind(TSelf(wxFFile) pObject);
TString wxFFile_GetName(TSelf(wxFFile) pObject);
TInt64 wxFFile_Length(TSelf(wxFFile) pObject);
TInt64 wxFFile_Tell(TSelf(wxFFile) pObject);
// Writes the string to the open file in the file's own encoding; false means the write failed.
TBool wxFFile_Write(TSelf(wxFFile) pObject, TClass(wxString) text);

TClass(wxFFileInputStream)
    wxFFileInputStream_Create(TClass(wxString) fileName, TClass(wxString) mode);
// Borrowed: the wxFFile the stream reads from, owned by the stream.
TClass(wxFFile) wxFFileInputStream_GetFile(TSelf(wxFFileInputStream) pObject);
TBool wxFFileInputStream_Ok(TSelf(wxFFileInputStream) pObject);

TClass(wxFFileOutputStream)
    wxFFileOutputStream_Create(TClass(wxString) fileName, TClass(wxString) mode);
// Borrowed: the wxFFile the stream writes to, owned by the stream.
TClass(wxFFile) wxFFileOutputStream_GetFile(TSelf(wxFFileOutputStream) pObject);
TBool wxFFileOutputStream_Ok(TSelf(wxFFileOutputStream) pObject);

// ---------------------------------------------------------------------------
// Counting, data and text streams (wx/stream.h, wx/datstrm.h, wx/txtstrm.h)
// ---------------------------------------------------------------------------

TClass(wxCountingOutputStream) wxCountingOutputStream_Create();
TBool wxCountingOutputStream_Ok(TSelf(wxCountingOutputStream) pObject);

// The scalar overloads of Read16/Read32/Read64/Read8 return the machine-independent value the
// stream decoded; the *Buffer spellings read `size` values into the caller's array in one call.
// Byte order is selected before the first read (BigEndianOrdered).
void wxDataInputStream_BigEndianOrdered(TSelf(wxDataInputStream) pObject, TBool beOrder);
TBool wxDataInputStream_IsOk(TSelf(wxDataInputStream) pObject);
void wxDataInputStream_UseBasicPrecisions(TSelf(wxDataInputStream) pObject);
void wxDataInputStream_Read16Buffer(TSelf(wxDataInputStream) pObject, TUInt16* buffer, size_t size);
TUInt32 wxDataInputStream_Read32(TSelf(wxDataInputStream) pObject);
void wxDataInputStream_Read32Buffer(TSelf(wxDataInputStream) pObject, TUInt32* buffer, size_t size);
// wxUint64 has no unsigned 64-bit macro in kwx_types.h; TInt64 carries the same bit pattern.
TInt64 wxDataInputStream_Read64(TSelf(wxDataInputStream) pObject);
void wxDataInputStream_Read64Buffer(TSelf(wxDataInputStream) pObject, TInt64* buffer, size_t size);
// wxLongLong is a value class, so the signed 64-bit result is an owned copy.
TClassOwned(wxLongLong) wxDataInputStream_ReadLL(TSelf(wxDataInputStream) pObject);
TUInt8 wxDataInputStream_Read8(TSelf(wxDataInputStream) pObject);
void wxDataInputStream_Read8Buffer(TSelf(wxDataInputStream) pObject, TUInt8* buffer, size_t size);
void wxDataInputStream_ReadDoubleBuffer(TSelf(wxDataInputStream) pObject, double* buffer,
                                        size_t size);
float wxDataInputStream_ReadFloat(TSelf(wxDataInputStream) pObject);

void wxDataOutputStream_BigEndianOrdered(TSelf(wxDataOutputStream) pObject, TBool beOrder);
TBool wxDataOutputStream_IsOk(TSelf(wxDataOutputStream) pObject);
void wxDataOutputStream_UseBasicPrecisions(TSelf(wxDataOutputStream) pObject);
void wxDataOutputStream_Write32Buffer(TSelf(wxDataOutputStream) pObject, TUInt32* buffer,
                                      size_t size);
void wxDataOutputStream_Write64Buffer(TSelf(wxDataOutputStream) pObject, TInt64* buffer,
                                      size_t size);
void wxDataOutputStream_Write8Buffer(TSelf(wxDataOutputStream) pObject, TUInt8* buffer,
                                     size_t size);
void wxDataOutputStream_WriteDoubleBuffer(TSelf(wxDataOutputStream) pObject, const double* buffer,
                                          size_t size);

// Borrowed: the stream buffer is created and owned by the buffered stream; pass it back to
// SetInputStreamBuffer/SetOutputStreamBuffer only while that stream lives.
TClass(wxStreamBuffer)
    wxBufferedInputStream_GetInputStreamBuffer(TSelf(wxBufferedInputStream) pObject);
TClass(wxStreamBuffer)
    wxBufferedOutputStream_GetOutputStreamBuffer(TSelf(wxBufferedOutputStream) pObject);

// A text stream decodes the next token; `base` is the numeric base (2-36, or 0 for the C
// format). An empty token at end of file reads as zero / an empty string.
TClass(wxInputStream) wxTextInputStream_GetInputStream(TSelf(wxTextInputStream) pObject);
TString wxTextInputStream_GetStringSeparators(TSelf(wxTextInputStream) pObject);
void wxTextInputStream_SetStringSeparators(TSelf(wxTextInputStream) pObject,
                                           TClass(wxString) separators);
TUInt16 wxTextInputStream_Read16(TSelf(wxTextInputStream) pObject, int base);
int16_t wxTextInputStream_Read16S(TSelf(wxTextInputStream) pObject, int base);
TUInt32 wxTextInputStream_Read32(TSelf(wxTextInputStream) pObject, int base);
int32_t wxTextInputStream_Read32S(TSelf(wxTextInputStream) pObject, int base);
TInt64 wxTextInputStream_Read64(TSelf(wxTextInputStream) pObject, int base);
TInt64 wxTextInputStream_Read64S(TSelf(wxTextInputStream) pObject, int base);
TUInt8 wxTextInputStream_Read8(TSelf(wxTextInputStream) pObject, int base);
int8_t wxTextInputStream_Read8S(TSelf(wxTextInputStream) pObject, int base);
double wxTextInputStream_ReadDouble(TSelf(wxTextInputStream) pObject);
TString wxTextInputStream_ReadWord(TSelf(wxTextInputStream) pObject);

void wxTextOutputStream_Flush(TSelf(wxTextOutputStream) pObject);
int wxTextOutputStream_GetMode(TSelf(wxTextOutputStream) pObject);
TClass(wxOutputStream) wxTextOutputStream_GetOutputStream(TSelf(wxTextOutputStream) pObject);
void wxTextOutputStream_WriteDouble(TSelf(wxTextOutputStream) pObject, double value);

// ---------------------------------------------------------------------------
// Archive and filter class factories (wx/stream.h, wx/archive.h)
// ---------------------------------------------------------------------------

// The factories are registered in a process-wide list (GetFirst/GetNext walk it).
// PushFront/Remove move a factory in that list; UnShare releases the wxObject refdata and
// GetClassInfo is the RTTI accessor. The factory objects themselves belong to wxWidgets.
void wxArchiveClassFactory_PushFront(TSelf(wxArchiveClassFactory) pObject);
void wxArchiveClassFactory_Remove(TSelf(wxArchiveClassFactory) pObject);
void wxArchiveClassFactory_UnShare(TSelf(wxArchiveClassFactory) pObject);
TClass(wxClassInfo) wxArchiveClassFactory_GetClassInfo(TSelf(wxArchiveClassFactory) pObject);

void wxFilterClassFactory_PushFront(TSelf(wxFilterClassFactory) pObject);
void wxFilterClassFactory_Remove(TSelf(wxFilterClassFactory) pObject);
void wxFilterClassFactory_UnShare(TSelf(wxFilterClassFactory) pObject);
TClass(wxClassInfo) wxFilterClassFactory_GetClassInfo(TSelf(wxFilterClassFactory) pObject);

// The archive stream's notifier hook: an entry reports its progress through the notifier the
// archive installed, and UnsetNotifier detaches it again.
void wxArchiveEntry_UnsetNotifier(TSelf(wxArchiveEntry) pObject);

// ---------------------------------------------------------------------------
// wxFileConfig (wx/fileconf.h)
// ---------------------------------------------------------------------------

// Owned: the C++ function returns a wxFileName by value.
TClassOwned(wxFileName) wxFileConfig_GetGlobalFile(TClass(wxString) szFile);
TClassOwned(wxFileName) wxFileConfig_GetLocalFile(TClass(wxString) szFile, int style);

// ---------------------------------------------------------------------------
// wxRegKey (wx/msw/registry.h)
// ---------------------------------------------------------------------------

// One export per declared C signature, in header order: QueryValue(wxString&, bool) is the raw
// form, QueryValue(long*) is the numeric form (the "Signed" suffix keeps that order -- exports
// of one member are attributed in alphabetical order of the suffix). The plain
// QueryValue(wxString&) overload and SetValue(wxString) are already declared in
// include/gen/kwx_gen_classes.h.
TBool wxRegKey_QueryValueRawString(TSelf(wxRegKey) pObject, TClass(wxString) szValue,
                                   TClass(wxString) strValue, TBool rawValue);
TBool wxRegKey_QueryValueSigned(TSelf(wxRegKey) pObject, TClass(wxString) szValue,
                                TLongOut plValue);
TBool wxRegKey_SetValueLong(TSelf(wxRegKey) pObject, TClass(wxString) szValue, long lValue);

// ---------------------------------------------------------------------------
// Small value types
// ---------------------------------------------------------------------------

int wxIconLocation_GetIndex(TSelf(wxIconLocation) pObject);
void wxIconLocation_SetIndex(TSelf(wxIconLocation) pObject, int index);

// !HasColours() && !HasFont(): the attribute carries nothing and the control default applies.
TBool wxItemAttr_IsDefault(TSelf(wxItemAttr) pObject);

// Owned: the C++ overload returns wxPoint by value.
TClassOwned(wxPoint) wxPoint2DDouble_GetFloor(TSelf(wxPoint2DDouble) pObject);
double wxPoint2DDouble_GetVectorAngle(TSelf(wxPoint2DDouble) pObject);
double wxPoint2DDouble_GetVectorLength(TSelf(wxPoint2DDouble) pObject);
// Sets the vector length to 1.0 preserving the angle.
void wxPoint2DDouble_Normalize(TSelf(wxPoint2DDouble) pObject);

// The range's public fromPage/toPage fields have no accessor of their own; these two readers
// are what a port uses to read back a range built with wxPrintPageRange_Create(from, to).
int wxPrintPageRange_GetFromPage(TSelf(wxPrintPageRange) pObject);
int wxPrintPageRange_GetToPage(TSelf(wxPrintPageRange) pObject);

// ---------------------------------------------------------------------------
// wxPathList and wxRegionIterator
// ---------------------------------------------------------------------------

void wxPathList_AddEnvList(TSelf(wxPathList) pObject, TClass(wxString) envVariable);
TBool wxPathList_EnsureFileAccessible(TSelf(wxPathList) pObject, TClass(wxString) path);
TString wxPathList_FindAbsoluteValidPath(TSelf(wxPathList) pObject, TClass(wxString) filename);

int wxRegionIterator_GetW(TSelf(wxRegionIterator) pObject);
int wxRegionIterator_GetH(TSelf(wxRegionIterator) pObject);

// ---------------------------------------------------------------------------
// Item handles (wx/itemid.h)
// ---------------------------------------------------------------------------

// Borrowed: the opaque item pointer the handle stores. A null result is the unset handle.
void* wxTreeItemId_GetID(TSelf(wxTreeItemId) pObject);
void* wxTouchSequenceId_GetID(TSelf(wxTouchSequenceId) pObject);
TBool wxTouchSequenceId_IsOk(TSelf(wxTouchSequenceId) pObject);

// ---------------------------------------------------------------------------
// wxXmlResource (wx/xrc/xmlres.h)
// ---------------------------------------------------------------------------

void wxXmlResource_EnableFeature(TSelf(wxXmlResource) pObject, TClass(wxString) feature);
// Borrowed: the node stays owned by the resource tree; null when the name is not found.
TClass(wxXmlNode)
    wxXmlResource_GetResourceNode(TSelf(wxXmlResource) pObject, TClass(wxString) name);
TString wxXmlResource_FindXRCIDById(int numId);

// ---------------------------------------------------------------------------
// wxAuiSerializer (wx/aui/serializer.h)
// ---------------------------------------------------------------------------

// Calls the virtual, so the kwxAuiSerializer override reports through the callback it was
// given with kwxAuiSerializer_SetOnAfterSaveNotebook. The abstract sibling BeforeSaveNotebook
// is not exportable (a port installs it with kwxAuiSerializer_SetOnBeforeSaveNotebook), and a
// port obtains the object from kwxAuiSerializer_Create.
void wxAuiSerializer_AfterSaveNotebook(TSelf(wxAuiSerializer) pObject);
