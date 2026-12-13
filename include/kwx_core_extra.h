#pragma once

// Core infrastructure classes: platform information, secret storage, string
// conversion, XML nodes, virtual file systems, persistence, event filtering,
// and icon locations.

// ---------------------------------------------------------------------------
// wxPlatformInfo
// ---------------------------------------------------------------------------

TClassDef(wxPlatformInfo) TClass(wxPlatformInfo) wxPlatformInfo_Create();
void wxPlatformInfo_Delete(TSelf(wxPlatformInfo) pObject);
TClassOwned(wxPlatformInfo) wxPlatformInfo_Get();
TClassOwned(wxPlatformInfo) wxPlatformInfo_GetCurrent();
int wxPlatformInfo_GetOperatingSystemIdFromName(TClass(wxString) name);
int wxPlatformInfo_GetPortIdFromName(TClass(wxString) port_name);
int wxPlatformInfo_GetBitnessFromName(TClass(wxString) bitness);
int wxPlatformInfo_GetEndiannessFromName(TClass(wxString) endianness);
TClass(wxString) wxPlatformInfo_GetOperatingSystemFamilyNameFromId(int os_id);
TClass(wxString) wxPlatformInfo_GetOperatingSystemIdNameFromId(int os_id);
TClass(wxString) wxPlatformInfo_GetPortIdNameFromValues(int port_id, TBool using_universal);
TClass(wxString) wxPlatformInfo_GetPortIdShortNameFromValues(int port_id, TBool using_universal);
TClass(wxString) wxPlatformInfo_GetBitnessNameFromValue(int bitness);
TClass(wxString) wxPlatformInfo_GetEndiannessNameFromValue(int endianness);
TClass(wxString) wxPlatformInfo_GetOperatingSystemDirectory();
int wxPlatformInfo_GetOSMajorVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetOSMinorVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetOSMicroVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetToolkitMajorVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetToolkitMinorVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetToolkitMicroVersion(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetOperatingSystemId(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetPortId(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetBitness(TSelf(wxPlatformInfo) pObject);
int wxPlatformInfo_GetEndianness(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetPlatformDescription(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetOperatingSystemFamilyName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetOperatingSystemIdName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetPortIdName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetPortIdShortName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetBitnessName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetEndiannessName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetCpuArchitectureName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetNativeCpuArchitectureName(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetOperatingSystemDescription(TSelf(wxPlatformInfo) pObject);
TClass(wxString) wxPlatformInfo_GetDesktopEnvironment(TSelf(wxPlatformInfo) pObject);
TBool wxPlatformInfo_IsOk(TSelf(wxPlatformInfo) pObject);
TBool wxPlatformInfo_IsUsingUniversalWidgets(TSelf(wxPlatformInfo) pObject);
void wxPlatformInfo_SetOSVersion(TSelf(wxPlatformInfo) pObject, int major, int minor, int micro);
void wxPlatformInfo_SetToolkitVersion(TSelf(wxPlatformInfo) pObject, int major, int minor,
                                      int micro);
void wxPlatformInfo_SetOperatingSystemId(TSelf(wxPlatformInfo) pObject, int os_id);
void wxPlatformInfo_SetOperatingSystemDescription(TSelf(wxPlatformInfo) pObject,
                                                  TClass(wxString) description);
void wxPlatformInfo_SetPortId(TSelf(wxPlatformInfo) pObject, int port_id);
void wxPlatformInfo_SetBitness(TSelf(wxPlatformInfo) pObject, int bitness);
void wxPlatformInfo_SetEndianness(TSelf(wxPlatformInfo) pObject, int endianness);
void wxPlatformInfo_SetCpuArchitectureName(TSelf(wxPlatformInfo) pObject,
                                           TClass(wxString) cpu_architecture);
void wxPlatformInfo_SetNativeCpuArchitectureName(TSelf(wxPlatformInfo) pObject,
                                                 TClass(wxString) cpu_architecture);
void wxPlatformInfo_SetDesktopEnvironment(TSelf(wxPlatformInfo) pObject,
                                          TClass(wxString) desktop_environment);

// ---- Phase 6 W0 round 4: the remaining public members of wxPlatformInfo ----
// Version tests against the running OS/toolkit.  Both parameters of the C++ signature default
// to 0 and are explicit here (docs/expressiveness.md §6).
TBool wxPlatformInfo_CheckOSVersion(TSelf(wxPlatformInfo) pObject, int major, int minor, int micro);
TBool wxPlatformInfo_CheckToolkitVersion(TSelf(wxPlatformInfo) pObject, int major, int minor,
                                         int micro);
// GetLinuxDistributionInfo() returns a wxLinuxDistributionInfo value type that the surface does
// not wrap; its six fields cross as scalar component accessors (the wxFileName / wxXmlDoctype
// decomposition rule, docs/expressiveness.md § "nested types").  Every string is a dup'ed UTF-8
// TString released with wxCFree; all six are empty when the platform has no lsb_release data.
TString wxPlatformInfo_GetLinuxDistributionInfoId(TSelf(wxPlatformInfo) pObject);
TString wxPlatformInfo_GetLinuxDistributionInfoRelease(TSelf(wxPlatformInfo) pObject);
TString wxPlatformInfo_GetLinuxDistributionInfoCodeName(TSelf(wxPlatformInfo) pObject);
TString wxPlatformInfo_GetLinuxDistributionInfoDescription(TSelf(wxPlatformInfo) pObject);
TString wxPlatformInfo_GetLinuxDistributionInfoParentName(TSelf(wxPlatformInfo) pObject);
TString wxPlatformInfo_GetLinuxDistributionInfoParentCodeName(TSelf(wxPlatformInfo) pObject);

// ---------------------------------------------------------------------------
// wxSecretValue / wxSecretStore
// ---------------------------------------------------------------------------

TClassDef(wxSecretValue) TClass(wxSecretValue) wxSecretValue_Create(TClass(wxString) secret);
// A secret may be arbitrary binary data, including NUL bytes and bytes that are not valid
// UTF-8.  The wxString constructor re-encodes its argument as UTF-8, so it cannot reproduce
// such a payload; CreateFromData takes the bytes as they are.  CopyData is the byte-exact
// read half: call it with a null buffer to learn the size, then with a TBytesOut buffer of at
// least that size.  GetSize/GetAsString return the text form and are lossy for raw bytes.
TClassDef(wxSecretValue) TClass(wxSecretValue)
    wxSecretValue_CreateFromData(size_t size, TBytesIn data);
size_t wxSecretValue_CopyData(TSelf(wxSecretValue) pObject, TBytesOut data);
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
size_t wxSecretValue_GetSize(TSelf(wxSecretValue) pObject);
// Wipes the caller's wxString buffer in place.  The parameter is TClassOut: the callee
// writes through the pointer the caller owns.  A binding that converted a host string into a
// temporary and freed it would wipe the temporary and leave the caller's buffer untouched.
void wxSecretValue_WipeString(TClassOut(wxString) str);
TClass(wxSecretValue) wxSecretValue_CreateDefault();
void wxSecretValue_Delete(TSelf(wxSecretValue) pObject);
TBool wxSecretValue_IsOk(TSelf(wxSecretValue) pObject);
TClass(wxString) wxSecretValue_GetAsString(TSelf(wxSecretValue) pObject);
// Exposes wxSecretValue::operator== (the wxBrush_IsEqual / wxIcon_IsEqual shape), which
// compares the stored bytes; comparing GetSize plus GetAsString is lossy once a secret holds
// non-UTF-8 data.
TBool wxSecretValue_IsEqual(TSelf(wxSecretValue) pObject, TClass(wxSecretValue) other);

// wxSecretStore_DeleteSecret deletes a stored secret; wxSecretStore_Delete
// destroys the store itself.
TClassDef(wxSecretStore) TClassOwned(wxSecretStore) wxSecretStore_GetDefault();
void wxSecretStore_Delete(TSelf(wxSecretStore) pObject);
TBool wxSecretStore_IsOk(TSelf(wxSecretStore) pObject);
// Both out-parameters are TClassOut: the callee fills the caller-allocated wxString, which the
// caller reads back and deletes.  A TClass input spelling would discard the written text.
TBool wxSecretStore_IsOkWithError(TSelf(wxSecretStore) pObject, TClassOut(wxString) error_message);
TBool wxSecretStore_Save(TSelf(wxSecretStore) pObject, TClass(wxString) service,
                         TClass(wxString) username, TClass(wxSecretValue) password);
// `service` is an input; `username` is written back by the callee, so it is TClassOut and the
// caller passes a wxString it allocated and still owns after the call.
TBool wxSecretStore_Load(TSelf(wxSecretStore) pObject, TClass(wxString) service,
                         TClassOut(wxString) username, TClassOut(wxSecretValue) password);
TBool wxSecretStore_DeleteSecret(TSelf(wxSecretStore) pObject, TClass(wxString) service);

// ---------------------------------------------------------------------------
// wxMBConv
// ---------------------------------------------------------------------------

// MB2WC writes wchar_t data to output; WC2MB reads wchar_t data from input.
TClassDef(wxMBConv) TClass(wxMBConv) wxMBConvUTF8_Create(int options);
void wxMBConv_Delete(TSelf(wxMBConv) pObject);
int wxMBConv_GetMaxCharLen(TSelf(wxMBConv) pObject);
int wxMBConv_MB2WC(TSelf(wxMBConv) pObject, void* output, TString input, int output_size);
int wxMBConv_WC2MB(TSelf(wxMBConv) pObject, TStringOut output, void* input, int output_size);

// ---------------------------------------------------------------------------
// wxXmlAttribute / wxXmlNode
// ---------------------------------------------------------------------------

TClassDef(wxXmlAttribute) TClass(wxXmlAttribute)
    wxXmlAttribute_Create(TClass(wxString) name, TClass(wxString) value);
void wxXmlAttribute_Delete(TSelf(wxXmlAttribute) pObject);
TClass(wxString) wxXmlAttribute_GetName(TSelf(wxXmlAttribute) pObject);
TClass(wxString) wxXmlAttribute_GetValue(TSelf(wxXmlAttribute) pObject);
TClass(wxXmlAttribute) wxXmlAttribute_GetNext(TSelf(wxXmlAttribute) pObject);
void wxXmlAttribute_SetName(TSelf(wxXmlAttribute) pObject, TClass(wxString) name);
void wxXmlAttribute_SetValue(TSelf(wxXmlAttribute) pObject, TClass(wxString) value);
void wxXmlAttribute_SetNext(TSelf(wxXmlAttribute) pObject, TClass(wxXmlAttribute) next_attribute);

TClassDef(wxXmlNode) TClass(wxXmlNode) wxXmlNode_Create(int node_type, TClass(wxString) name,
                                                        TClass(wxString) content, int line_number);
void wxXmlNode_Delete(TSelf(wxXmlNode) pObject);
int wxXmlNode_GetType(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetType(TSelf(wxXmlNode) pObject, int node_type);
TClass(wxString) wxXmlNode_GetName(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetName(TSelf(wxXmlNode) pObject, TClass(wxString) name);
TClass(wxString) wxXmlNode_GetContent(TSelf(wxXmlNode) pObject);
TClass(wxString) wxXmlNode_GetNodeContent(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetContent(TSelf(wxXmlNode) pObject, TClass(wxString) content);
TBool wxXmlNode_GetAttribute(TSelf(wxXmlNode) pObject, TClass(wxString) attribute_name,
                             TClass(wxString) value);
TClass(wxString)
    wxXmlNode_GetAttributeWithDefault(TSelf(wxXmlNode) pObject, TClass(wxString) attribute_name,
                                      TClass(wxString) default_value);
TBool wxXmlNode_HasAttribute(TSelf(wxXmlNode) pObject, TClass(wxString) attribute_name);
void wxXmlNode_AddAttribute(TSelf(wxXmlNode) pObject, TClass(wxString) name,
                            TClass(wxString) value);
void wxXmlNode_AddAttributeObject(TSelf(wxXmlNode) pObject, TClass(wxXmlAttribute) attribute);
TBool wxXmlNode_DeleteAttribute(TSelf(wxXmlNode) pObject, TClass(wxString) attribute_name);
TClass(wxXmlAttribute) wxXmlNode_GetAttributes(TSelf(wxXmlNode) pObject);
TClass(wxXmlNode) wxXmlNode_GetChildren(TSelf(wxXmlNode) pObject);
void wxXmlNode_AddChild(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) child);
TBool wxXmlNode_InsertChild(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) child,
                            TClass(wxXmlNode) following_node);
TBool wxXmlNode_InsertChildAfter(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) child,
                                 TClass(wxXmlNode) preceding_node);
TBool wxXmlNode_RemoveChild(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) child);
TClass(wxXmlNode) wxXmlNode_GetNext(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetNext(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) next_node);
TClass(wxXmlNode) wxXmlNode_GetParent(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetParent(TSelf(wxXmlNode) pObject, TClass(wxXmlNode) parent);
int wxXmlNode_GetLineNumber(TSelf(wxXmlNode) pObject);
TBool wxXmlNode_GetNoConversion(TSelf(wxXmlNode) pObject);
void wxXmlNode_SetNoConversion(TSelf(wxXmlNode) pObject, TBool no_conversion);
// True when the node is a whitespace-only text node (the parser keeps them only when the
// document was loaded with wxXMLDOC_KEEP_WHITESPACE_NODES).
TBool wxXmlNode_IsWhitespaceOnly(TSelf(wxXmlNode) pObject);

// ---------------------------------------------------------------------------
// wxXmlDocument
// ---------------------------------------------------------------------------
//
// The class itself, its node tree and the file/string load-save methods are
// declared in `include/kwx_regex_xml_extra.h`; only the explicit file and stream
// forms are added here.  LoadStream() parses the document from a caller-supplied
// wxInputStream (a wxStringInputStream wraps the layout text) and SaveStream()
// writes it into a wxOutputStream (a wxStringOutputStream captures the XML as
// text) -- that pair is what the wxAuiManager layout round trip needs.  All four
// return false when the filename or stream argument is null.  `flags` are the
// wxXmlDocumentLoadFlag values (wxXMLDOC_NONE, wxXMLDOC_KEEP_WHITESPACE_NODES);
// `indentstep` is the number of spaces per nesting level.
//
// Node ownership stays with the document: GetDocumentNode()/GetRoot() return a
// borrowed node that must never be passed to wxXmlNode_Delete, while SetRoot()
// transfers ownership of the node and of everything under it.

TClassDef(wxXmlDocument) TBool
    wxXmlDocument_LoadFile(TSelf(wxXmlDocument) pObject, TClass(wxString) filename, int flags);
TBool wxXmlDocument_LoadStream(TSelf(wxXmlDocument) pObject, TClass(wxInputStream) stream,
                               int flags);
TBool wxXmlDocument_SaveFile(TSelf(wxXmlDocument) pObject, TClass(wxString) filename,
                             int indentstep);
TBool wxXmlDocument_SaveStream(TSelf(wxXmlDocument) pObject, TClass(wxOutputStream) stream,
                               int indentstep);

// ---------------------------------------------------------------------------
// wxFSFile / wxFileSystem
// ---------------------------------------------------------------------------

// URLToFileName and FileNameToURL exchange wxFileName objects with the caller
// as plain strings. The wxFileName class itself is exported below as an opaque
// handle class; these two functions are kept for backward compatibility.
TClassDefExtend(wxFSFile, wxObject) void wxFSFile_Delete(TSelf(wxFSFile) pObject);
TClass(wxInputStream) wxFSFile_GetStream(TSelf(wxFSFile) pObject);
TClass(wxInputStream) wxFSFile_DetachStream(TSelf(wxFSFile) pObject);
TClass(wxString) wxFSFile_GetLocation(TSelf(wxFSFile) pObject);
TClass(wxString) wxFSFile_GetMimeType(TSelf(wxFSFile) pObject);
TClass(wxString) wxFSFile_GetAnchor(TSelf(wxFSFile) pObject);
TClassOwned(wxDateTime) wxFSFile_GetModificationTime(TSelf(wxFSFile) pObject);

TClassDefExtend(wxFileSystem, wxObject) TClass(wxFileSystem) wxFileSystem_Create();
void wxFileSystem_Delete(TSelf(wxFileSystem) pObject);
void wxFileSystem_ChangePathTo(TSelf(wxFileSystem) pObject, TClass(wxString) location,
                               TBool is_dir);
TClass(wxString) wxFileSystem_GetPath(TSelf(wxFileSystem) pObject);
TClass(wxFSFile)
    wxFileSystem_OpenFile(TSelf(wxFileSystem) pObject, TClass(wxString) location, int flags);
TClass(wxString)
    wxFileSystem_FindFirst(TSelf(wxFileSystem) pObject, TClass(wxString) spec, int flags);
TClass(wxString) wxFileSystem_FindNext(TSelf(wxFileSystem) pObject);
TClass(wxString)
    wxFileSystem_FileNameToURL(TSelf(wxFileSystem) pObject, TClass(wxString) file_name);
TClass(wxString) wxFileSystem_URLToFileName(TSelf(wxFileSystem) pObject, TClass(wxString) url);
void wxFileSystem_AddHandler(void* handler);

// ---------------------------------------------------------------------------
// wxFileName
// ---------------------------------------------------------------------------
//
// Path format values (wxPathFormat): 0 = native, 1 = Unix, 2 = Mac,
// 3 = DOS/Windows, 5 = VMS.
//
// GetPath flags: 0x0001 = include volume, 0x0002 = trailing separator.
// Normalize flags: 0x0001 = env vars, 0x0002 = dots, 0x0004 = tilde,
// 0x0008 = case, 0x0010 = absolute, 0x0020 = long, 0x0040 = shortcut.
// Exists flags: 0x0001 = regular file, 0x0002 = directory, 0x0008 = device,
// 0x0010 = FIFO, 0x0020 = socket, 0x1000 = don't follow links,
// 0x1004 = symlink, 0x1FFF = anything.
//
// Optional string parameters accept null, which is treated as an empty string.

TClassDef(wxFileName) TClass(wxFileName) wxFileName_Create();
// ---- Phase 3: methods on already-wrapped classes (.private/port/fix_worklist.json) ----
void wxFileName_SplitPath(TClass(wxString) fullpath, void* volume, void* path, void* name,
                          void* ext, TIntOut hasExt, int format);
TClass(wxFileName) wxFileName_CreateFromPath(TClass(wxString) full_path, int format);
TClass(wxFileName)
    wxFileName_CreateWithName(TClass(wxString) path, TClass(wxString) name, int format);
TClass(wxFileName) wxFileName_CreateWithExt(TClass(wxString) path, TClass(wxString) name,
                                            TClass(wxString) ext, int format);
TClass(wxFileName) wxFileName_CreateFull(TClass(wxString) volume, TClass(wxString) path,
                                         TClass(wxString) name, TClass(wxString) ext, int format);
void wxFileName_Delete(TSelf(wxFileName) pObject);

// Static pseudo-constructors - the returned object is owned by the caller.
TClassOwned(wxFileName) wxFileName_DirName(TClass(wxString) dir, int format);
TClassOwned(wxFileName) wxFileName_FileName(TClass(wxString) file, int format);
TClassOwned(wxFileName) wxFileName_URLToFileName(TClass(wxString) url);

// Components.
TClass(wxString) wxFileName_GetFullPath(TSelf(wxFileName) pObject, int format);
TClass(wxString) wxFileName_GetPath(TSelf(wxFileName) pObject, int flags, int format);
TClass(wxString) wxFileName_GetPathWithSep(TSelf(wxFileName) pObject, int format);
TClass(wxString) wxFileName_GetFullName(TSelf(wxFileName) pObject);
TClass(wxString) wxFileName_GetName(TSelf(wxFileName) pObject);
TClass(wxString) wxFileName_GetExt(TSelf(wxFileName) pObject);
TClass(wxString) wxFileName_GetVolume(TSelf(wxFileName) pObject);
size_t wxFileName_GetDirCount(TSelf(wxFileName) pObject);
// Fills at most capacity entries; the return value is the total available count.
TArrayLen wxFileName_GetDirs(TSelf(wxFileName) pObject, TArrayStringOutVoid dirs, int capacity);
TBool wxFileName_HasName(TSelf(wxFileName) pObject);
TBool wxFileName_HasExt(TSelf(wxFileName) pObject);
TBool wxFileName_HasVolume(TSelf(wxFileName) pObject);

void wxFileName_SetPath(TSelf(wxFileName) pObject, TClass(wxString) path, int format);
void wxFileName_SetName(TSelf(wxFileName) pObject, TClass(wxString) name);
void wxFileName_SetFullName(TSelf(wxFileName) pObject, TClass(wxString) full_name);
void wxFileName_SetExt(TSelf(wxFileName) pObject, TClass(wxString) ext);
void wxFileName_SetEmptyExt(TSelf(wxFileName) pObject);
void wxFileName_ClearExt(TSelf(wxFileName) pObject);
void wxFileName_SetVolume(TSelf(wxFileName) pObject, TClass(wxString) volume);
void wxFileName_Assign(TSelf(wxFileName) pObject, TClass(wxString) full_path, int format);
void wxFileName_AssignDir(TSelf(wxFileName) pObject, TClass(wxString) dir, int format);
void wxFileName_AssignCwd(TSelf(wxFileName) pObject, TClass(wxString) volume);
void wxFileName_AssignHomeDir(TSelf(wxFileName) pObject);
void wxFileName_Clear(TSelf(wxFileName) pObject);

// Directory components of the path.
TBool wxFileName_AppendDir(TSelf(wxFileName) pObject, TClass(wxString) dir);
void wxFileName_PrependDir(TSelf(wxFileName) pObject, TClass(wxString) dir);
TBool wxFileName_InsertDir(TSelf(wxFileName) pObject, size_t before, TClass(wxString) dir);
void wxFileName_RemoveDir(TSelf(wxFileName) pObject, size_t position);
void wxFileName_RemoveLastDir(TSelf(wxFileName) pObject);

// Path manipulation.
TBool wxFileName_Normalize(TSelf(wxFileName) pObject, int flags, TClass(wxString) cwd, int format);
TBool wxFileName_MakeAbsolute(TSelf(wxFileName) pObject, TClass(wxString) cwd, int format);
TBool wxFileName_MakeRelativeTo(TSelf(wxFileName) pObject, TClass(wxString) path_base, int format);
// Returns path with every component sanitised and relative to the current
// directory, or an empty string when path contains a ".." component.  This is
// the security check for archive entry names.
TClass(wxString) wxFileName_MakeSafeRelativePath(TClass(wxString) path, int format);
TClass(wxString)
    wxFileName_GetAbsolutePath(TSelf(wxFileName) pObject, TClass(wxString) cwd, int format);
TBool wxFileName_ReplaceEnvVariable(TSelf(wxFileName) pObject, TClass(wxString) env_name,
                                    TClass(wxString) replacement_format, int format);
TBool wxFileName_ReplaceHomeDir(TSelf(wxFileName) pObject, int format);

// Tests, comparisons and file system operations.
TBool wxFileName_IsOk(TSelf(wxFileName) pObject);
TBool wxFileName_IsDir(TSelf(wxFileName) pObject);
TBool wxFileName_IsAbsolute(TSelf(wxFileName) pObject, int format);
TBool wxFileName_IsRelative(TSelf(wxFileName) pObject, int format);
TBool wxFileName_FileExists(TSelf(wxFileName) pObject);
TBool wxFileName_DirExists(TSelf(wxFileName) pObject);
TBool wxFileName_Exists(TSelf(wxFileName) pObject, int flags);
TBool wxFileName_IsFileReadable(TSelf(wxFileName) pObject);
TBool wxFileName_IsFileWritable(TSelf(wxFileName) pObject);
TBool wxFileName_IsFileExecutable(TSelf(wxFileName) pObject);
TBool wxFileName_IsDirReadable(TSelf(wxFileName) pObject);
TBool wxFileName_IsDirWritable(TSelf(wxFileName) pObject);
TBool wxFileName_SameAs(TSelf(wxFileName) pObject, TClass(wxFileName) other, int format);
TBool wxFileName_ShouldFollowLink(TSelf(wxFileName) pObject);
void wxFileName_DontFollowLink(TSelf(wxFileName) pObject);
TClassOwned(wxFileName) wxFileName_ResolveLink(TSelf(wxFileName) pObject);
TBool wxFileName_Mkdir(TSelf(wxFileName) pObject, int perm, int flags);
TBool wxFileName_Rmdir(TSelf(wxFileName) pObject, int flags);
TBool wxFileName_SetPermissions(TSelf(wxFileName) pObject, int permissions);
TBool wxFileName_Touch(TSelf(wxFileName) pObject);
TBool wxFileName_GetTimes(TSelf(wxFileName) pObject, TClass(wxDateTime) access_time,
                          TClass(wxDateTime) mod_time, TClass(wxDateTime) create_time);
TClassOwned(wxDateTime) wxFileName_GetModificationTime(TSelf(wxFileName) pObject);
// Returns the file size in bytes, or -1.0 if it cannot be determined.
double wxFileName_GetSize(TSelf(wxFileName) pObject);
TClass(wxString)
    wxFileName_GetHumanReadableSize(TSelf(wxFileName) pObject, TClass(wxString) fail_message,
                                    int precision, int convention);
TClass(wxString) wxFileName_FileNameToURL(TSelf(wxFileName) pObject);

// Static helpers that operate on a path string instead of an instance. The
// instance testers use the same names without the ForPath suffix.
TBool wxFileName_FileExistsForPath(TClass(wxString) file);
TBool wxFileName_DirExistsForPath(TClass(wxString) dir);
TBool wxFileName_ExistsForPath(TClass(wxString) path, int flags);
TBool wxFileName_IsFileReadableForPath(TClass(wxString) file);
TBool wxFileName_IsFileWritableForPath(TClass(wxString) file);
TBool wxFileName_IsFileExecutableForPath(TClass(wxString) file);
TBool wxFileName_IsDirReadableForPath(TClass(wxString) dir);
TBool wxFileName_IsDirWritableForPath(TClass(wxString) dir);
TBool wxFileName_MkdirForPath(TClass(wxString) dir, int perm, int flags);
TBool wxFileName_RmdirForPath(TClass(wxString) dir, int flags);
TBool wxFileName_SetCwdForPath(TClass(wxString) cwd);
TClass(wxString) wxFileName_GetCwd(TClass(wxString) volume);
TClass(wxString) wxFileName_GetHomeDir();
TClass(wxString) wxFileName_GetTempDir();
TClass(wxString) wxFileName_GetTempFileName(TClass(wxString) prefix);
TClass(wxString) wxFileName_GetForbiddenChars(int format);
TClass(wxString) wxFileName_StripExtension(TClass(wxString) full_name);
TBool wxFileName_IsCaseSensitive(int format);

// Temporary names, long and short paths, shortcut targets and the static size/volume
// helpers.  AssignTempFileName/AssignTempDirName create the entry on disk and assign its
// path to the object; the Create-named static spellings of the same two operations are
// excluded (see docs/non_goals.md).  Every path returned here is a dup'ed UTF-8 TString
// released with wxCFree.
void wxFileName_AssignTempFileName(TSelf(wxFileName) pObject, TClass(wxString) prefix);
void wxFileName_AssignTempDirName(TSelf(wxFileName) pObject, TClass(wxString) prefix);
TString wxFileName_GetShortPath(TSelf(wxFileName) pObject);
TString wxFileName_GetLongPath(TSelf(wxFileName) pObject);
// Reads a Windows .lnk target; `arguments` may be null. Returns false when the path is not
// a shortcut or the caller is not on a platform with shell shortcuts (MSW + wxUSE_OLE).
TBool wxFileName_GetShortcutTarget(TSelf(wxFileName) pObject, TClass(wxString) shortcut_path,
                                   TClass(wxString) target_filename, TClass(wxString) arguments);
// Static form of GetSize(): the size of `file` in bytes, or -1 when it cannot be
// determined (wxFileName::GetSize returns wxInvalidSize, whose bit pattern is -1).
TInt64 wxFileName_GetSizeForPath(TClass(wxString) file);
// Needs a file-system-volume platform (MSW); an empty string elsewhere.
TString wxFileName_GetVolumeString(char drive, int flags);
// Static form of the instance SetCwd(): same operation, path instead of receiver.
TBool wxFileName_SetCwd(TClass(wxString) cwd_path);

// ---------------------------------------------------------------------------
// wxDir / wxDirTraverser
// ---------------------------------------------------------------------------
//
// Enumeration flags (wxDirFlags): 0x0001 = files, 0x0002 = directories,
// 0x0004 = hidden entries, 0x0008 = '.' and '..', 0x0010 = don't follow
// symlinks. wxWidgets 3.3 defines wxDIR_DEFAULT as 0x0007. The named values
// are exported as expwxDIR_* accessors (see src/kwx_defs.cpp), including the
// wxDIR_IGNORE/STOP/CONTINUE traversal results used by wxDir_Traverse.

TClassDef(wxDir) TClass(wxDir) wxDir_Create();
TClass(wxDir) wxDir_CreateFromPath(TClass(wxString) directory);
void wxDir_Delete(TSelf(wxDir) pObject);
TBool wxDir_Open(TSelf(wxDir) pObject, TClass(wxString) directory);
void wxDir_Close(TSelf(wxDir) pObject);
TBool wxDir_IsOpened(TSelf(wxDir) pObject);
TClass(wxString) wxDir_GetName(TSelf(wxDir) pObject);
TClass(wxString) wxDir_GetNameWithSep(TSelf(wxDir) pObject);
// GetFirst/GetNext write the next entry into the caller-supplied filename.
TBool wxDir_GetFirst(TSelf(wxDir) pObject, TClass(wxString) filename, TClass(wxString) spec,
                     int flags);
TBool wxDir_GetNext(TSelf(wxDir) pObject, TClass(wxString) filename);
TBool wxDir_HasFiles(TSelf(wxDir) pObject, TClass(wxString) spec);
TBool wxDir_HasSubDirs(TSelf(wxDir) pObject, TClass(wxString) spec);
size_t wxDir_Traverse(TSelf(wxDir) pObject, TClass(wxDirTraverser) sink, TClass(wxString) spec,
                      int flags);
// Writes at most capacity entries to the caller-supplied array and returns the total
// count.  The count may exceed capacity when the array was not large enough.
size_t wxDir_GetAllFiles(TClass(wxString) dir_name, TArrayStringOutVoid files,
                         TClass(wxString) spec, int flags, int capacity);
TClass(wxString) wxDir_FindFirst(TClass(wxString) dir_name, TClass(wxString) spec, int flags);
// Returns the total size in bytes, or -1.0 if it cannot be determined.
double wxDir_GetTotalSize(TClass(wxString) dir_name);
TBool wxDir_Exists(TClass(wxString) dir);
TBool wxDir_Make(TClass(wxString) dir, int perm, int flags);
TBool wxDir_Remove(TClass(wxString) dir, int flags);

// kwxDirTraverser forwards the wxDirTraverser virtuals to a C callback with the
// signature: int callback(void* pObject, int action, wxString* path).
// action is 0 for a file, 1 for a directory and 2 for an open error. The return
// value is a wxDirTraverseResult: -1 = ignore, 0 = stop, 1 = continue.
TClassDef(wxDirTraverser) TClass(wxDirTraverser)
    wxDirTraverser_Create(void* pObject, void* pFunction);
void wxDirTraverser_Delete(TSelf(wxDirTraverser) pObject);

// ---------------------------------------------------------------------------
// wxStandardPaths
// ---------------------------------------------------------------------------
//
// Dir values: 0 = cache, 1 = config, 2 = documents, 3 = desktop,
// 4 = downloads, 5 = music, 6 = pictures, 7 = videos.
// ResourceCat: 0 = none, 1 = messages.
// FileLayout: 0 = classic, 1 = XDG.  ConfigFileConv: 0 = dot, 1 = .conf.
// UseAppInfo flags: 0 = none, 1 = app name, 2 = vendor name.

// Returns the global singleton - the caller must not delete it.
TClassDef(wxStandardPaths) TClass(wxStandardPaths) wxStandardPaths_Get();
TClass(wxString) wxStandardPaths_GetConfigDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetUserConfigDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetDataDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetLocalDataDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetUserDataDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetUserLocalDataDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetDocumentsDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetAppDocumentsDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetExecutablePath(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetPluginsDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetResourcesDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetSharedLibrariesDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetTempDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_GetUserDir(TSelf(wxStandardPaths) pObject, int user_dir);
TClass(wxString) wxStandardPaths_GetLocalizedResourcesDir(TSelf(wxStandardPaths) pObject,
                                                          TClass(wxString) lang, int category);
TClass(wxString)
    wxStandardPaths_AppendAppInfo(TSelf(wxStandardPaths) pObject, TClass(wxString) dir);
TClass(wxString) wxStandardPaths_MakeConfigFileName(TSelf(wxStandardPaths) pObject,
                                                    TClass(wxString) base_name, int convention);
int wxStandardPaths_GetFileLayout(TSelf(wxStandardPaths) pObject);
void wxStandardPaths_SetFileLayout(TSelf(wxStandardPaths) pObject, int layout);
void wxStandardPaths_UseAppInfo(TSelf(wxStandardPaths) pObject, int info);
TBool wxStandardPaths_UsesAppInfo(TSelf(wxStandardPaths) pObject, int info);

// Both groups below are exported on every platform; a platform that does not
// implement a wrapper returns an empty string or performs no operation.

TClass(wxString) wxStandardPaths_GetInstallPrefix(TSelf(wxStandardPaths) pObject);
void wxStandardPaths_SetInstallPrefix(TSelf(wxStandardPaths) pObject, TClass(wxString) prefix);
void wxStandardPaths_IgnoreAppSubDir(TSelf(wxStandardPaths) pObject,
                                     TClass(wxString) subdir_pattern);
void wxStandardPaths_IgnoreAppBuildSubDirs(TSelf(wxStandardPaths) pObject);
void wxStandardPaths_DontIgnoreAppSubDir(TSelf(wxStandardPaths) pObject);
TClass(wxString) wxStandardPaths_MSWGetShellDir(int csidl);

// ---------------------------------------------------------------------------
// wxPersistenceManager / wxPersistentObject / wxPersistentWindow
// ---------------------------------------------------------------------------

// Get returns the global manager and must not be deleted by the caller.
TClassDef(wxPersistenceManager) TClass(wxPersistenceManager) wxPersistenceManager_Get();
void wxPersistenceManager_Set(TSelf(wxPersistenceManager) pObject,
                              TClass(wxPersistenceManager) manager);
TClass(wxPersistentObject)
    wxPersistenceManager_Register(TSelf(wxPersistenceManager) pObject, void* object,
                                  TClass(wxPersistentObject) persistent_object);
TClass(wxPersistentObject)
    wxPersistenceManager_Find(TSelf(wxPersistenceManager) pObject, void* object);
void wxPersistenceManager_Unregister(TSelf(wxPersistenceManager) pObject, void* object);
void wxPersistenceManager_Save(TSelf(wxPersistenceManager) pObject, void* object);
TBool wxPersistenceManager_Restore(TSelf(wxPersistenceManager) pObject, void* object);
void wxPersistenceManager_SaveAndUnregister(TSelf(wxPersistenceManager) pObject, void* object);
TBool wxPersistenceManager_RegisterAndRestore(TSelf(wxPersistenceManager) pObject, void* object,
                                              TClass(wxPersistentObject) persistent_object);
void wxPersistenceManager_DisableSaving(TSelf(wxPersistenceManager) pObject);
void wxPersistenceManager_DisableRestoring(TSelf(wxPersistenceManager) pObject);

// wxPersistentObject is abstract; instances are obtained from
// wxPersistenceManager_Find.
TClassDef(wxPersistentObject) TClass(wxString)
    wxPersistentObject_GetName(TSelf(wxPersistentObject) pObject);
TClass(wxString) wxPersistentObject_GetKind(TSelf(wxPersistentObject) pObject);
void* wxPersistentObject_GetObject(TSelf(wxPersistentObject) pObject);
void wxPersistentObject_Save(TSelf(wxPersistentObject) pObject);
TBool wxPersistentObject_Restore(TSelf(wxPersistentObject) pObject);

// wxPersistentWindow is a template class, so only its non-template base is
// reachable from the FFI; the class is declared to keep the model complete.
TClassDefExtend(wxPersistentWindow, wxPersistentObject)

    // ---------------------------------------------------------------------------
    // wxEventFilter / wxEventBlocker / wxEvtHandler filters
    // ---------------------------------------------------------------------------

    // wxEventFilter_Create returns a kwxEventFilter (see kwx_helper_eventfilter.h)
    // that forwards FilterEvent to pFunction.  pFunction may be cast from a
    // void-returning thunk: the callback reports its verdict with
    // wxEventFilter_SetResult, which applies to the filter whose FilterEvent is
    // running.
    TClassDef(wxEventFilter) TClass(wxEventFilter)
        wxEventFilter_Create(void* pObject, void* pFunction);
void wxEventFilter_Delete(TSelf(wxEventFilter) pObject);
void wxEventFilter_SetResult(int result);

TClassDefExtend(wxEventBlocker, wxEvtHandler) TClass(wxEventBlocker)
    wxEventBlocker_Create(TClass(wxWindow) window, int event_type);
void wxEventBlocker_Delete(TSelf(wxEventBlocker) pObject);
void wxEventBlocker_Block(TSelf(wxEventBlocker) pObject, int event_type);

TClassDefExtend(wxEvtHandler, wxObject) void wxEvtHandler_AddFilter(TClass(wxEventFilter) filter);
void wxEvtHandler_RemoveFilter(TClass(wxEventFilter) filter);

// ---------------------------------------------------------------------------
// wxIconLocation
// ---------------------------------------------------------------------------

TClassDef(wxIconLocation) TClass(wxIconLocation)
    wxIconLocation_Create(TClass(wxString) file_name, int index);
void wxIconLocation_Delete(TSelf(wxIconLocation) pObject);
TBool wxIconLocation_IsOk(TSelf(wxIconLocation) pObject);
TClass(wxString) wxIconLocation_GetFileName(TSelf(wxIconLocation) pObject);
void wxIconLocation_SetFileName(TSelf(wxIconLocation) pObject, TClass(wxString) file_name);

// ---------------------------------------------------------------------------
// wxEventFilter return values (wxEventFilter::Event_Skip, Event_Ignore,
// Event_Processed) are fixed by wxWidgets and are exported as plain integers.
