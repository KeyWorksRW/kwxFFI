/////////////////////////////////////////////////////////////////////////////
// Purpose:   Data structures representing parsed classes, events, keys, etc.
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct Param
{
    std::string raw_type;    // As written: "TClass(wxWindow)", "int", "TBool"
    std::string macro_name;  // "TClass", "TSelf", "TPoint", "" for plain types
    std::string macro_arg;   // "wxWindow", "x, y", "" for plain types
    std::string param_name;  // "parent", "id", "x" (may be empty for expanded macros)
};

struct FunctionDecl
{
    std::string class_name;    // "wxButton" (empty for free functions)
    std::string method_name;   // "Create", "SetDefault", "GetLabel"
    std::string c_func_name;   // Original C symbol: "BitmapDataObject_Create" (may differ from
                               // class_name + "_" + method_name when header uses shortened prefix)
    std::string return_type;   // "void", "int", "TClass(wxButton)", "TBool"
    std::string return_macro;  // "TClass" if return is macro-wrapped
    std::string return_arg;    // "wxButton" if return is TClass(wxButton)
    std::vector<Param> params;
    bool is_constructor = false;  // true if method_name starts with "Create"
    bool is_destructor = false;   // true if method_name == "Delete"
    bool has_self = false;        // true if first param is TSelf(...)
    bool returns_owned = false;   // true if declared with TClassOwned(tp)
};

struct ClassInfo
{
    std::string name;    // "wxButton"
    std::string parent;  // "wxControl" (empty for TClassDef)
    std::vector<FunctionDecl> methods;
    bool is_window_derived = false;  // Computed: walks hierarchy to wxWindow
    bool is_object_derived = false;  // Computed: walks hierarchy to wxObject
    bool is_mixin = false;  // True for mixin/interface classes (wxTextEntry, wxItemContainer)
};

struct EventDecl
{
    std::string export_name;  // "expEVT_BUTTON"
    std::string event_name;   // "EVT_BUTTON"
};

struct KeyDecl
{
    std::string export_name;  // "expK_BACK"
    std::string key_name;     // "K_BACK"
};

struct ConstantDecl
{
    std::string export_name;    // "expwxID_ANY"
    std::string constant_name;  // "ID_ANY" or "wxBLACK"
    std::string return_type;    // "int", "wxString*", "const wxColour*", etc.
};

struct ParsedFFI
{
    std::vector<ClassInfo> classes;
    std::vector<EventDecl> events;
    std::vector<KeyDecl> keys;
    std::vector<ConstantDecl> constants;
    std::vector<FunctionDecl> free_functions;  // Null_*, kwxSysErrorCode, etc.
    std::unordered_map<std::string, std::string> parent_map;
    // Maps concrete class → list of mixin classes it implements.
    // E.g., "wxTextCtrl" → ["wxTextEntry"], "wxComboBox" → ["wxTextEntry", "wxItemContainer"]
    std::unordered_map<std::string, std::vector<std::string>> mixin_map;
    // Complete (non-opaque) struct definitions in the FFI headers, keyed by the name a C
    // prototype may spell without the `struct` keyword: typedef name → struct tag (empty for
    // an untagged `typedef struct { ... } Name;`). A parameter that names one of these is a
    // real C type to cgo, while the opaque class pointers the FFI passes as void* are not —
    // see CgoCompleteStructPointerType() in lang/lang_go.cpp.
    std::unordered_map<std::string, std::string> complete_structs;
    // NAME -> integer value, loaded from --constants-values.  Empty when the flag is absent;
    // emitters use it to emit true `const` declarations instead of accessor wrappers.
    std::unordered_map<std::string, long long> constant_values;
    std::string lib_name = "kwxFFI";  // Runtime DLL/shared-lib name (overridden by --libname)
};
