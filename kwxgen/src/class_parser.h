/////////////////////////////////////////////////////////////////////////////
// Purpose:   Parse C++ class definitions and inheritance hierarchies
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

#pragma once

#include "model.h"

#include <filesystem>
#include <vector>

// Parse kwx_classes.h → vector<ClassInfo> + parent_map
// Handles:
//   TClassDef(Name) / TClassDefExtend(Name, Parent) blocks
//   Multi-line function declarations (continuation via unbalanced parens)
//   Nested macro types: TClass, TSelf, TPoint, TSize, TRect, TArray*, etc.
//   Empty class definitions (no methods)
//   Inheritance hierarchy resolution (parent_map, is_window_derived, is_object_derived)
struct ClassParseResult
{
    std::vector<ClassInfo> classes;
    std::unordered_map<std::string, std::string> parent_map;
    std::vector<FunctionDecl>
        free_functions;  // exp* and other non-class free functions found in kwx_classes.h
    // Maps concrete class → list of mixin classes it implements.
    std::unordered_map<std::string, std::vector<std::string>> mixin_map;
    // Complete (non-opaque) struct definitions in the expanded header text: typedef name →
    // struct tag (empty for an untagged definition). Opaque `typedef struct Foo Foo;`
    // declarations are not recorded — their pointers cross the FFI as void*.
    std::unordered_map<std::string, std::string> complete_structs;
};

ClassParseResult ParseClasses(const std::filesystem::path& file_path);
