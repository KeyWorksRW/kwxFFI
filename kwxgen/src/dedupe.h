/////////////////////////////////////////////////////////////////////////////
// Purpose:   Remove repeated C symbols from the parsed model
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see LICENSE
/////////////////////////////////////////////////////////////////////////////

// A C library has a single namespace, so an exported symbol can have only one binding. The
// FFI headers do not always honour that: kwx_classes.h declares a symbol inside its class
// block and an included header (kwx_hook_exports.h) declares the same symbol again, so the
// class parser records both. Emitters that key generated code on the symbol name then emit
// the definition twice — a hard compile error in Fortran, a silent overwrite in the others.
//
// Removing the repeats once, here, keeps every emitter honest without each one having to
// carry its own duplicate guard.

#pragma once

#include "model.h"

#include <cstddef>

// Drops every repeat of an already-seen C symbol from ffi_data, keeping the first
// declaration. Class methods take precedence over free functions, so a method binding is
// never replaced by a bare function binding. Returns the number of declarations removed.
std::size_t RemoveDuplicateFunctions(ParsedFFI& ffi_data);

// Drops constants whose generated names collide.  The bindings name a constant by
// ConstantDecl::constant_name, and the same logical constant can be declared more than once in
// two different ways:
//
//   * the same C symbol declared repeatedly -- a prototype in a header plus the definition in a
//     translation unit, or both arms of an `#if`/`#else` in src/kwx_defs.cpp, since the constant
//     parsers are lexical and do not preprocess.  These repeats share one export_name, so they
//     coalesce silently; warning would fire on ordinary C and drown the real signal.
//   * the same logical constant exported under two spellings: the public accessor in
//     kwx_constants.h (expX) and the legacy table-generated copy in kwx_defs.cpp (expwxX, e.g.
//     the RIBBON_* family).  Keeping both makes every language emit the definition twice; at
//     module load time Julia reports a method-overwrite error during precompilation.  The expX
//     spelling wins because it is the one the public header documents, and the clash is
//     reported because two exports claiming one name is a real header inconsistency.
//
// Returns the number of constants removed.
std::size_t RemoveDuplicateConstants(ParsedFFI& ffi_data);
