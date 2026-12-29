/////////////////////////////////////////////////////////////////////////////
// Purpose:   LuaJIT FFI code generator
// Author:    Ralph Walden
// Copyright: Copyright (c) 2026 KeyWorks Software (Ralph Walden)
// License:   Apache License -- see ../LICENSE
/////////////////////////////////////////////////////////////////////////////
// CR: [11-27-2026]

#include "lang_luajit.h"

#include "../file_writer.h"
#include "lang_common.h"
#include "luajit_type_map.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <map>
#include <print>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// NOLINTBEGIN(readability-magic-string)

namespace fs = std::filesystem;

// Classes excluded from idiomatic generation: the string helper type's lifecycle is managed
// by kwxffi_helpers_gen.lua, so the class is consumer-provided rather than wrapped.
static const std::unordered_set<std::string> kSkipClass = {
    "wxString"  // Lifecycle managed by kwxffi_helpers_gen.lua
};

// Emit a single C function declaration for ffi.cdef.
static void EmitCDecl(std::ostream& stream, const std::string& return_type,
                      const std::string& func_name, const std::vector<LuaCParam>& params)
{
    stream << "    " << return_type << " " << func_name << "(";
    for (size_t index = 0; index < params.size(); ++index)
    {
        if (index > 0)
        {
            stream << ", ";
        }
        stream << params[index].c_type << " " << params[index].name;
    }
    stream << ");\n";
}

// Emit a C declaration from a FunctionDecl.
static void EmitFunctionCDecl(std::ostream& stream, const FunctionDecl& func)
{
    const std::string ret_type =
        LuaJITReturnType(func.return_type, func.return_macro, CFuncName(func));
    const std::string func_name = CFuncName(func);

    std::vector<LuaCParam> c_params;
    for (const auto& param: func.params)
    {
        std::vector<LuaCParam> expanded = ExpandParamToC(param, func_name);
        for (auto& c_param: expanded)
        {
            c_param.name = LuaEscapeName(c_param.name);
            c_params.push_back(std::move(c_param));
        }
    }

    EmitCDecl(stream, ret_type, func_name, c_params);
}

// -----------------------------------------------------------------
// Idiomatic layer helpers
// -----------------------------------------------------------------

// A single idiomatic Lua parameter and its call expression.
struct LuaIdiomParam
{
    std::string name;       // Lua parameter name in function signature
    std::string call_expr;  // Expression passed to the C call
    std::string pre_call;   // Statement before the call (empty if none)
    std::string post_call;  // Statement after the call (empty if none)
};

// Output filename for a class: "wxButton" -> "wxbutton_gen.lua"
static std::string LuaClassFileName(const std::string& class_name)
{
    std::string result;
    for (const char char_val: class_name)
    {
        result += static_cast<char>(std::tolower(static_cast<unsigned char>(char_val)));
    }
    return result + "_gen.lua";
}

// True if the function return type is void.
[[nodiscard]] static bool IsVoidReturn(const std::string& return_type)
{
    return return_type.empty() || return_type == "void";
}

// Defined below; LuaSurfaceReturnType() defers to it, so the surface type names a wrapper only
// when the emitter actually builds one.
[[nodiscard]] static bool
    IsWrappedClassReturn(const FunctionDecl& func,
                         const std::unordered_set<std::string>& wrapped_classes);

// Return type as the surface manifest reports it.  Lua declares no annotations, so this mirrors
// the value the idiomatic wrapper hands back.
[[nodiscard]] static std::string
    LuaSurfaceReturnType(const FunctionDecl& func,
                         const std::unordered_set<std::string>& wrapped_classes)
{
    if (IsVoidReturn(func.return_type))
    {
        return "nil";
    }
    if (func.return_type == "TBool" || func.return_type == "TBoolInt")
    {
        return "boolean";
    }
    if (func.return_type == "TString" || func.return_type == "TStringOut" ||
        func.return_type == "TStringVoid")
    {
        return "string";
    }
    if (func.return_macro == "TClass" || func.return_macro == "TSelf" ||
        func.return_macro == "TClassRef")
    {
        const std::string type_name = func.return_arg.empty() ? func.class_name : func.return_arg;
        if (type_name == "wxString")
        {
            return "string";
        }
        if (IsWrappedClassReturn(func, wrapped_classes))
        {
            return type_name;
        }
        return "cdata";
    }
    return "number";
}

// True if the return is an allocated wxString* handle that needs wxString->Lua conversion.
// A bare TString return is a strdup'ed C string instead; see IsBareCStringReturn.
[[nodiscard]] static bool IsStringReturn(const FunctionDecl& func)
{
    return func.return_macro == "TClass" && func.return_arg == "wxString";
}

// True when the return is a borrowed wxString* the callee still owns: read it, never free it.
[[nodiscard]] static bool IsBorrowedStringReturn(const FunctionDecl& func)
{
    return !IsStringReturn(func) && func.return_type.contains("wxString") &&
           func.return_type.contains("const");
}

// True if the return is a boolean type.
[[nodiscard]] static bool IsBoolReturn(const FunctionDecl& func)
{
    return func.return_type == "TBool" || func.return_type == "TBoolInt";
}

// Build a Lua return expression wrapping a raw C call result.
static std::string LuaReturnExpr(const FunctionDecl& func, const std::string& call)
{
    if (IsBoolReturn(func))
    {
        return "_H.to_bool(" + call + ")";
    }
    if (IsBareCStringReturn(func))
    {
        return "_H.cstr_to_str(" + call + ")";
    }
    if (IsBorrowedCStringReturn(func))
    {
        return "_H.borrow_cstr(" + call + ")";
    }
    if (IsStringReturn(func))
    {
        return "_H.wxs_to_str(" + call + ")";
    }
    if (IsBorrowedStringReturn(func))
    {
        return "_H.borrow_wxs(" + call + ")";
    }
    // Everything else (int, double, pointer, void): pass through.
    return call;
}

// True when a TClass(...) return names a class that has a generated idiomatic module.
// wxString is emitted as a Lua string by LuaReturnExpr, never as a wrapper.
[[nodiscard]] static bool
    IsWrappedClassReturn(const FunctionDecl& func,
                         const std::unordered_set<std::string>& wrapped_classes)
{
    return func.return_macro == "TClass" && !func.return_arg.empty() &&
           func.return_arg != "wxString" && !kSkipClass.contains(func.return_arg) &&
           wrapped_classes.contains(func.return_arg);
}

// The generated module a return is routed through: "wxSize" -> "wxsize_gen".
static std::string LuaClassModuleName(const std::string& class_name)
{
    const std::string file = LuaClassFileName(class_name);
    return file.substr(0, file.size() - 4);  // strip ".lua"
}

// Like LuaReturnExpr(), but routes a wrapped-class return through helpers.wrap().
static std::string LuaWrappedReturnExpr(const FunctionDecl& func, const std::string& call,
                                        const std::unordered_set<std::string>& wrapped_classes)
{
    if (!IsWrappedClassReturn(func, wrapped_classes))
    {
        return LuaReturnExpr(func, call);
    }
    return "_H.wrap(\"" + LuaClassModuleName(func.return_arg) + "\", " + call +
           (func.returns_owned ? ", true)" : ")");
}

// Convert one Param into zero or more idiomatic Lua parameters.
static std::vector<LuaIdiomParam> ConvertToLuaIdiomParams(const Param& param, bool in_constructor)
{
    std::vector<LuaIdiomParam> result;

    // Self param -> handled by method receiver (self._ptr); skip.  A constructor never takes a
    // receiver, so its loop skips TSelf before calling here; a non-receiver TSelf (the second
    // parameter of wxIcon_IsEqual or wxXmlResource_Set) reaches this point only for methods and
    // must marshal like TClass.
    if (param.macro_name == "TSelf")
    {
        if (in_constructor)
        {
            return result;
        }
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        result.push_back({ name, "_H.ptr(" + name + ")", "", "" });
        return result;
    }

    // Geometry expansion macros -> multiple numeric params.
    if (param.macro_name == "TPoint" || param.macro_name == "TSize" ||
        param.macro_name == "TRect" || param.macro_name == "TVector")
    {
        for (auto& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back({ escaped, escaped, "", "" });
        }
        return result;
    }

    if (param.macro_name == "TPointLong" || param.macro_name == "TSizeLong" ||
        param.macro_name == "TRectLong" || param.macro_name == "TVectorLong")
    {
        for (auto& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back({ escaped, escaped, "", "" });
        }
        return result;
    }

    // Output geometry parameters -> pointer params (pass-through).
    if (param.macro_name == "TPointOut" || param.macro_name == "TSizeOut" ||
        param.macro_name == "TRectOut" || param.macro_name == "TVectorOut" ||
        param.macro_name == "TPointOutLong" || param.macro_name == "TSizeOutLong" ||
        param.macro_name == "TPointOutVoid" || param.macro_name == "TSizeOutVoid" ||
        param.macro_name == "TRectOutVoid" || param.macro_name == "TVectorOutVoid")
    {
        for (auto& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back({ escaped, escaped, "", "" });
        }
        return result;
    }

    if (param.macro_name == "TSizeOutDouble")
    {
        for (auto& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back({ escaped, escaped, "", "" });
        }
        return result;
    }

    if (param.macro_name == "TColorRGB")
    {
        for (auto& name: LuaJITSplitMacroArg(param.macro_arg))
        {
            const std::string escaped = LuaEscapeName(name);
            result.push_back({ escaped, escaped, "", "" });
        }
        return result;
    }

    // Array types: count + pointer.
    if (param.macro_name == "TArrayString" || param.macro_name == "TArrayInt" ||
        param.macro_name == "TByteString" || param.macro_name == "TByteStringLazy")
    {
        const std::vector<std::string> names = LuaJITSplitMacroArg(param.macro_arg);
        if (names.size() >= 2)
        {
            result.push_back({ LuaEscapeName(names[0]), LuaEscapeName(names[0]), "", "" });
            result.push_back({ LuaEscapeName(names[1]), LuaEscapeName(names[1]), "", "" });
        }
        return result;
    }

    if (param.macro_name == "TArrayObjectOutVoid")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arr" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // wxString input parameter (TClass/TClassOwned, never a pointer — see IsWxStringInputParam):
    // create a temporary wxString, pass it, then free it immediately after the call.
    if (IsWxStringInputParam(param))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "str" : param.param_name);
        const std::string ws_var = "_ws_" + name;
        result.push_back({
            name,
            ws_var,
            "local " + ws_var + " = _H.wxs(" + name + ")",
            "_H.wxs_free(" + ws_var + ")",
        });
        return result;
    }

    // TClass(other) -> Pointer: extract ._ptr via helper.
    if (param.macro_name == "TClass" || param.macro_name == "TClassRef")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        if (in_constructor && name == "parent")
        {
            // Nullable parent window.
            result.push_back({ "parent", "_H.ptr(parent)", "", "" });
        }
        else
        {
            result.push_back({ name, "_H.ptr(" + name + ")", "", "" });
        }
        return result;
    }

    // TString (char*) input -> Lua string passes directly via LuaJIT FFI.
    if (param.raw_type == "TString" || param.macro_name == "TString")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "str" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // TStringVoid -> void* pass-through.
    if (param.raw_type == "TStringVoid" || param.macro_name == "TStringVoid")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "str" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // TStringOut -> output buffer pass-through.
    if (param.raw_type == "TStringOut")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "buf" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // Scalar output / in-out pointer: the caller owns the storage, so pass it through.
    if (ScalarPointerInfo scalar_pointer; LookupScalarPointer(param, scalar_pointer))
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // TBool -> boolean to int conversion.
    if (param.macro_name == "TBool" || param.raw_type == "TBool")
    {
        const std::string name =
            LuaEscapeName(param.param_name.empty() ? "flag" : param.param_name);
        result.push_back({ name, "_H.from_bool(" + name + ")", "", "" });
        return result;
    }

    if (param.raw_type == "TBoolInt")
    {
        const std::string name =
            LuaEscapeName(param.param_name.empty() ? "flag" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    if (param.raw_type == "TBool*")
    {
        const std::string name =
            LuaEscapeName(param.param_name.empty() ? "flag" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // Closure/callback function pointer.
    if (param.macro_name == "TClosureFun" || param.raw_type == "TClosureFun")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "fn" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // Opaque output arrays -> pass-through.
    if (param.raw_type == "TArrayIntOutVoid" || param.raw_type == "TArrayIntPtrOutVoid" ||
        param.raw_type == "TArrayStringOutVoid" || param.raw_type == "TByteStringOut" ||
        param.raw_type == "TByteStringLazyOut" || param.raw_type == "TArrayObjectOutVoid")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "arr" : param.param_name);
        result.push_back({ name, name, "", "" });
        return result;
    }

    // Opaque `void*` argument -> accept a wrapper object or already-raw cdata.  _H.ptr()
    // returns cdata and nil unchanged, so this only adds wrapper-table support.  A receiver
    // declared as `void* pObject` / `void* self` never reaches here: the caller skips
    // parameter 0 for every non-static method.
    if (param.macro_name.empty() && param.raw_type == "void*")
    {
        const std::string name = LuaEscapeName(param.param_name.empty() ? "ptr" : param.param_name);
        result.push_back({ name, "_H.ptr(" + name + ")", "", "" });
        return result;
    }

    // Plain C types -> pass through.
    const std::string name = LuaEscapeName(param.param_name.empty() ? "arg" : param.param_name);
    result.push_back({ name, name, "", "" });
    return result;
}

// Find the nearest ancestor that has a generated idiomatic module of its own.
// Walk the hierarchy until we find one, or return empty string if none found.  A parent that is
// recorded as skipped (kSkipClass — consumer-provided, e.g. wxString) has no emitted module, so
// the walk steps past it: emitting `require("wxstring_gen")` for it produced a module that never
// exists, and every consumer of the aggregate failed to load with "module ... not found".
static std::string FindWrappedParent(const std::string& class_name, const ParsedFFI& ffi_data,
                                     const std::unordered_set<std::string>& wrapped_classes)
{
    std::unordered_map<std::string, std::string>::const_iterator iter =
        ffi_data.parent_map.find(class_name);
    std::set<std::string> visited;
    while (iter != ffi_data.parent_map.end())
    {
        const std::string& parent = iter->second;
        if (visited.contains(parent))
        {
            break;  // cycle guard
        }
        visited.insert(parent);
        if (wrapped_classes.contains(parent) && !kSkipClass.contains(parent))
        {
            return parent;
        }
        iter = ffi_data.parent_map.find(parent);
    }
    return "";
}

// -------------------------------------------------------------------------
// LuaJITEmitter public interface
// -------------------------------------------------------------------------

void LuaJITEmitter::Generate(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    GenerateInto(ffi_data, out_dir, surface_recorder());

    if (surface_recorder() != nullptr)
    {
        RecordSurfaceAppLayer();
    }

    // Do not claim the tree was generated after an error: the run is about to fail.
    if (ErrorCount() == 0)
    {
        std::println(stderr, "LuaJIT: generated files in {}", out_dir.string());
    }
}

// -------------------------------------------------------------------------
// App output: the application module and the event bridge, shipped as app/runtime
// output, not API output
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateApp([[maybe_unused]] const ParsedFFI& parsed_ffi,
                                const fs::path& app_dir)
{
    ResetDiagnostics();
    const DiagnosticSinkScope sink_scope(*this);
    if (!EnsureDirectory(app_dir))
    {
        return;
    }

    GenerateAppFile(app_dir);
    const bool lua_app_written = ErrorCount() == 0;

    // The event bridge, emitted as app/runtime output so every generated language tree
    // gets the shared-callback bind path (connect_shared/bind_shared) that keeps a page
    // of many widgets affordable.  kwxLuaJIT's former hand-written lua/wx/events.lua is
    // retired; this module is now that tree's only copy, written to wx/events.lua.
    static constexpr std::string_view kEventsBridge = R"EVENTS(--[[
    wx/events.lua — Event callback system for wxLuaJit

    Bridges LuaJIT FFI callbacks to wxWidgets events via the kwxFFI
    wxClosure/wxCallback mechanism.

    Architecture:
        Lua handler → FFI callback → wxClosure → wxCallback → wxEvtHandler_ConnectOwned
        wxWidgets event → wxCallback::Invoke → wxClosure::Invoke → FFI callback → pcall(Lua handler)

    Each connection owns its wxClosure (wxClosure_CreateOwned).  Dropping the last
    binding delivers the null-event notification and then frees the closure, so a
    destroyed window leaves no parked handle behind.

    Usage (called internally by wxEvtHandler:Connect / :Bind):
        local events = require("wx.events")
        events.connect(window_ptr, wx.EVT_BUTTON, function(evt) ... end)

    Sharing one callback between widgets — connect_shared() / bind_shared():
        An FFI callback is a scarce resource: connect() allocates one per connection and
        the slot is only returned when that connection is released, so wiring one
        notification onto 85 page instances costs 85 slots (425 for five event types).
        connect_shared() allocates the FFI callback once per (handler, event type) pair
        and reuses it for every further connection naming the same pair, so the same 85
        pages cost one slot per event type.  What is shared is only the C-side entry
        point: each connection keeps its own wxClosure, its own handler binding and its
        own release, so the ordinary connect() path is unchanged.

            local events = require("wx.events")
            local function on_enter(raw) log_msg("entered") end
            events.bind_shared(page_widget, wx.EVT_ENTER_WINDOW, on_enter)
            events.bind_shared(other_widget, wx.EVT_ENTER_WINDOW, on_enter)

        A shared handler hears the events of every connection it was bound with, so use
        the event to tell them apart: wxevent_gen's GetEventObject() returns the window
        that raised it.

    Releasing a connection — none of this needs per-connection bookkeeping:
        - a window that is destroyed emits the null-event destruction signal from
          ~wxClosure, which drops that connection and returns its share of the callback;
          the last connection to leave frees the shared slot;
        - events.disconnect_all(obj_ptr) releases every connection of one window while
          the window is still alive;
        - events.disconnect(cb_id) releases a single connection.

    LuaJIT FFI callback notes:
        - LuaJIT has a hard limit on concurrent FFI callbacks (~1000)
        - Callbacks MUST be prevented from garbage collection via registry
        - The ClosureFun signature is: void(void* fun, void* data, void* evt)
        - When evt is NULL, the closure is being destroyed (cleanup opportunity)
]]

local ffi = require("ffi")
local C = ffi.C

-- ============================================================================
-- Callback Registry
-- ============================================================================
-- FFI callbacks are garbage-collectable cdata.  If collected, calling them
-- from C crashes.  We anchor every callback here until explicitly freed.

local _M = {}

-- callback_id → connection record:
--   cb_id, cb, closure, handler, obj_ptr, event_type, id, map_key, released,
--   shared, pool_handler, handle
local registry = {}
local next_id = 1

-- Map: (evthandler_ptr_as_number, event_type, id) → { callback_id, ... }
-- Finds every connection of one (object, event type, id) triple.
local handler_map = {}

-- shared_pool[handler][event_type] = { cb = ffi_callback, refs = n, freed = bool }
-- One FFI callback per (handler, event type) pair, shared by every connection that
-- names the same pair.  The slot is freed when refs reaches zero.
local shared_pool = {}

-- Error handler for pcall — returns traceback
local function error_handler(err)
    return debug.traceback(tostring(err), 2)
end

-- ============================================================================
-- ClosureFun callback type
-- ============================================================================

-- The FFI callback type matching ClosureFun: void(void*, void*, void*)
local ClosureFun_ct = ffi.typeof("void(*)(void*, void*, void*)")

local function connection_key(obj_ptr, event_type, id)
    return tostring(tonumber(ffi.cast("uintptr_t", obj_ptr))) .. ":" .. event_type .. ":" .. id
end

-- Report an error raised by a Lua handler.  It never propagates: the caller is C.
local function dispatch(entry, evt)
    local ok, err = xpcall(entry.handler, error_handler, evt)
    if not ok then
        io.stderr:write("wxLuaJit event handler error:\n")
        io.stderr:write(tostring(err) .. "\n")
    end
end

-- Record a new connection in the registry and in handler_map.
local function track(entry)
    registry[entry.cb_id] = entry
    local ids = handler_map[entry.map_key]
    if ids == nil then
        ids = {}
        handler_map[entry.map_key] = ids
    end
    table.insert(ids, entry.cb_id)
end

-- Drop a connection's bookkeeping and give back its share of the callback slot.
--
-- Also called from the null-event destruction signal, which runs INSIDE the FFI
-- callback, so it must never free the callback it is running on: a single
-- connection's cdata simply loses its last reference and the garbage collector
-- returns the slot; a shared slot is dropped by the last connection to leave.
local function unlink(entry)
    if entry == nil or entry.released then
        return
    end
    entry.released = true
    registry[entry.cb_id] = nil

    local ids = handler_map[entry.map_key]
    if ids then
        for i, v in ipairs(ids) do
            if v == entry.cb_id then
                table.remove(ids, i)
                break
            end
        end
        if #ids == 0 then
            handler_map[entry.map_key] = nil
        end
    end

    local shared = entry.shared
    if shared == nil then
        return
    end
    shared.refs = shared.refs - 1
    if shared.refs <= 0 then
        local pool = shared_pool[entry.pool_handler]
        if pool then
            pool[entry.event_type] = nil
            if next(pool) == nil then
                shared_pool[entry.pool_handler] = nil
            end
        end
    end
end

-- Free the FFI callback a released connection held.  Only ever called after
-- wxEvtHandler_Disconnect has returned: Disconnect destroys the wxCallback, whose
-- ~wxClosure runs the null-event signal, and a callback may not be freed from
-- inside its own invocation.
local function reclaim(entry)
    local shared = entry.shared
    if shared ~= nil then
        if shared.refs > 0 or shared.freed then
            return
        end
        shared.freed = true
        shared.cb:free()
        return
    end
    if entry.cb ~= nil then
        local cb = entry.cb
        entry.cb = nil
        cb:free()
    end
end

-- ============================================================================
-- connect()
-- ============================================================================
-- Connect a Lua function to a wxWidgets event on a given object.
--
-- Parameters:
--   obj_ptr    — void* (the wxEvtHandler, e.g., window._ptr)
--   event_type — integer event type (e.g., exp_wxEVT_BUTTON())
--   handler    — Lua function, called as handler(evt_ptr) where evt_ptr is void*
--   id         — optional: window id for the event source (default -1 = wxID_ANY)
--
-- The handler receives the wxEvent* as a raw pointer.  When the handler needs
-- methods from a concrete event class, wrap it with that class's generated
-- non-owning constructor:
--
--   local wxcommandevent_gen = require("wxcommandevent_gen")
--   local checked = wxcommandevent_gen.FromPtr(evt):IsChecked()
--
-- FromPtr() marks the wrapper borrowed, so Delete()/GC never free the event:
-- wxWidgets owns it for the duration of the dispatch.
--
-- Each call allocates its own FFI callback.  Use connect_shared() when many
-- connections need the same handler.
--
-- Returns: callback_id for later disconnection

function _M.connect(obj_ptr, event_type, handler, id)
    id = id or -1

    local cb_id = next_id
    next_id = next_id + 1

    -- Create the FFI callback.  This function is called FROM C on every event.
    local cb = ffi.cast(ClosureFun_ct, function(fun, data, evt)
        local entry = registry[cb_id]
        if entry == nil then
            return
        end

        -- evt == NULL means wxWidgets is destroying the closure, so this is the last
        -- chance to drop the registry entry.  No Disconnect call is needed: the
        -- handler is already gone.
        if evt == nil then
            unlink(entry)
            return
        end

        dispatch(entry, evt)
    end)

    -- Owned kwxFFI closure wrapping our FFI callback: freed after the null-event
    -- notification when the last binding is dropped.
    local closure = C.wxClosure_CreateOwned(cb, nil)

    track({
        cb_id = cb_id,
        cb = cb,
        closure = closure,
        handler = handler,
        obj_ptr = obj_ptr,
        event_type = event_type,
        id = id,
        map_key = connection_key(obj_ptr, event_type, id),
    })

    -- Connect via kwxFFI: wxEvtHandler_ConnectOwned(obj, first, last, type, closure)
    -- first = id, last = id  (single ID range; -1 means wxID_ANY)
    C.wxEvtHandler_ConnectOwned(obj_ptr, id, id, event_type, closure)

    return cb_id
end

-- ============================================================================
-- connect_shared()
-- ============================================================================
-- Connect a Lua function to an event type, reusing one FFI callback for every
-- connection that names the same (handler, event type) pair.
--
-- Parameters and return value are those of connect().  The difference is the cost
-- model: N widgets × M event types costs N×M callback slots through connect() but
-- only M through connect_shared(), which is what makes a page of many widgets
-- affordable.  The trade-off is that the handler is shared too — read the window
-- from the event when the callback needs to know which one fired.
--
-- Returns: callback_id for later disconnection

function _M.connect_shared(obj_ptr, event_type, handler, id)
    id = id or -1

    local pool = shared_pool[handler]
    if pool == nil then
        pool = {}
        shared_pool[handler] = pool
    end

    local shared = pool[event_type]
    if shared == nil then
        shared = { refs = 0, freed = false }
        -- One callback for every connection using this handler and event type.  The
        -- closure's data word carries the connection id, so one callback can dispatch
        -- each event to the connection it belongs to, and release the right connection
        -- when wxWidgets destroys its handler.
        shared.cb = ffi.cast(ClosureFun_ct, function(fun, data, evt)
            if data == nil then
                return
            end
            local cb_id = tonumber(ffi.cast("intptr_t*", data)[0])
            local entry = registry[cb_id]
            if entry == nil then
                return
            end

            if evt == nil then
                unlink(entry)
                return
            end

            dispatch(entry, evt)
        end)
        pool[event_type] = shared
    end
    shared.refs = shared.refs + 1

    local cb_id = next_id
    next_id = next_id + 1

    -- The data word outlives the call: the closure stores its address, and the
    -- record anchors the cdata so the garbage collector cannot reclaim it.
    local handle = ffi.new("intptr_t[1]", cb_id)
    -- Owned closure: each connection frees its own closure at zero; the shared
    -- FFI callback is reclaimed by reclaim() once the last connection releases it.
    local closure = C.wxClosure_CreateOwned(shared.cb, handle)

    track({
        cb_id = cb_id,
        closure = closure,
        handler = handler,
        obj_ptr = obj_ptr,
        event_type = event_type,
        id = id,
        map_key = connection_key(obj_ptr, event_type, id),
        shared = shared,
        pool_handler = handler,
        handle = handle,
    })

    C.wxEvtHandler_ConnectOwned(obj_ptr, id, id, event_type, closure)

    return cb_id
end

-- bind_shared() — connect_shared() for the wrapper a sample holds (window,
-- frame, ...), not its raw pointer.  Returns nil for a nil wrapper.

function _M.bind_shared(obj, event_type, handler, id)
    if obj == nil then
        return nil
    end
    if type(obj) == "table" then
        obj = obj._ptr
    end
    return _M.connect_shared(obj, event_type, handler, id)
end

-- ============================================================================
-- disconnect()
-- ============================================================================
-- Disconnect a previously connected handler by callback_id.
--
-- Parameters:
--   cb_id — the id returned by connect() or connect_shared()
--
-- Returns: true if disconnected, false if not found

function _M.disconnect(cb_id)
    local entry = registry[cb_id]
    if not entry then
        return false
    end

    -- Disconnect destroys the wxCallback, whose DecRef emits the null-event
    -- destruction signal (and frees the owned wxClosure): the entry may already be
    -- released when this call returns.
    -- unlink() and reclaim() are idempotent, so both orders are safe.
    C.wxEvtHandler_Disconnect(entry.obj_ptr, entry.id, entry.id, entry.event_type, 0)

    unlink(entry)
    reclaim(entry)
    return true
end

-- ============================================================================
-- disconnect_all()
-- ============================================================================
-- Disconnect ALL handlers for a given object pointer.
-- Releases a window's connections while the window is still alive, with no need
-- to remember the callback_id of each one.

function _M.disconnect_all(obj_ptr)
    local prefix = tostring(tonumber(ffi.cast("uintptr_t", obj_ptr))) .. ":"
    local to_remove = {}

    for key, ids in pairs(handler_map) do
        if key:sub(1, #prefix) == prefix then
            for _, cb_id in ipairs(ids) do
                table.insert(to_remove, cb_id)
            end
        end
    end

    for _, cb_id in ipairs(to_remove) do
        _M.disconnect(cb_id)
    end
end

-- ============================================================================
-- shutdown()
-- ============================================================================
-- Disconnect ALL handlers for ALL objects and free all FFI callbacks.
-- MUST be called before lua_close() to prevent wxClosure destructors from
-- calling freed FFI callbacks.  See wrapper.cpp ~wxClosure() which calls
-- m_fun(fun, data, nullptr) on destruction.

function _M.shutdown()
    -- Collect all cb_ids first (disconnect modifies registry)
    local all_ids = {}
    for cb_id in pairs(registry) do
        table.insert(all_ids, cb_id)
    end

    for _, cb_id in ipairs(all_ids) do
        _M.disconnect(cb_id)
    end

    -- Clear maps
    handler_map = {}
    shared_pool = {}
end

-- ============================================================================
-- stats() — for debugging
-- ============================================================================

function _M.stats()
    local count = 0
    for _ in pairs(registry) do
        count = count + 1
    end
    local shared_count = 0
    for _, pool in pairs(shared_pool) do
        for _ in pairs(pool) do
            shared_count = shared_count + 1
        end
    end
    return {
        active_callbacks = count,
        shared_callbacks = shared_count,
        next_id = next_id,
    }
end

return _M
)EVENTS";

    const fs::path path = app_dir / "events.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "--");
    writer << kEventsBridge;

    if (lua_app_written)
    {
        std::println(stderr, "LuaJIT app: wrote app.lua and events.lua in {}", app_dir.string());
    }
}

// -------------------------------------------------------------------------
// app.lua — the wx.App wrapper over the kwxFFI bridge's kwxApp_* functions
// -------------------------------------------------------------------------

// The one declaration prefix both hand-written modules use; CheckLayerTable extracts each
// candidate declaration by dropping it from the trimmed line.
static constexpr std::array<std::string_view, 1> kLuaLayerPrefixes = { "function " };

// The wxApp and the main event loop stay hand-written in the wxLuaJit executable
// (src/main.cpp) and are never generated: this module only wraps the kwxApp_* functions of the
// kwxFFI bridge (include/kwxapp_host.h), whose ffi.cdef declarations come from lua/wx/init.lua.
// Hoisted to file scope so RecordSurfaceAppLayer rebuilds exactly the bytes GenerateAppFile
// writes.
static constexpr std::string_view kLuaAppModule = R"APP(--[[
    wx/app.lua — Application class for wxLuaJit

    Provides the wx.App class for managing the application lifecycle.
    kwxApp functions come from the kwxFFI bridge (include/kwxapp_host.h);
    their ffi.cdef declarations are provided by lua/wx/init.lua.

    Usage:
        local app = wx.App()
        -- ... create windows ...
        app:MainLoop()
]]

local ffi = require("ffi")
local C = ffi.C

-- ============================================================================
-- App Class
-- ============================================================================

local App = {}
App.__index = App

-- Create a new wxApp wrapper
-- Note: The actual wxApp is created and managed by the C++ side (main.cpp).
-- This Lua object just provides access to the application methods.
function App.new()
    local self = setmetatable({}, App)
    return self
end

-- Run the main event loop
function App:MainLoop()
    return C.kwxApp_MainLoop()
end

-- Request to exit the main loop
function App:ExitMainLoop()
    C.kwxApp_ExitMainLoop()
end

-- Exit the application (alias for ExitMainLoop)
function App:Exit()
    C.kwxApp_ExitMainLoop()
end

-- Process pending events without blocking
-- @return boolean true if there are more events to process
function App:Yield()
    return C.kwxApp_Yield() ~= 0
end

-- Check if there are pending events
-- @return boolean
function App:Pending()
    return C.kwxApp_Pending() ~= 0
end

-- Process a single event
function App:Dispatch()
    C.kwxApp_Dispatch()
end

-- Get the application name
-- @return string|nil
function App:GetAppName()
    local cstr = C.kwxApp_GetAppName()
    if cstr == nil then return nil end
    return ffi.string(cstr)
end

-- Set the application name
-- @param name string
function App:SetAppName(name)
    C.kwxApp_SetAppName(name)
end

-- Get the top window
-- @return cdata void* pointer
function App:GetTopWindow()
    return C.kwxApp_GetTopWindow()
end

-- Set the top window
-- @param window table with _ptr field, or nil
function App:SetTopWindow(window)
    local ptr = window and window._ptr or nil
    C.kwxApp_SetTopWindow(ptr)
end

-- Initialize all image handlers (called automatically by wxLuaJit main.cpp)
function App:InitAllImageHandlers()
    C.kwxApp_InitAllImageHandlers()
end

-- Ring the system bell
function App:Bell()
    C.kwxApp_Bell()
end

-- Sleep for specified milliseconds
-- @param ms number
function App:MilliSleep(ms)
    C.kwxApp_MilliSleep(ms)
end

-- Sleep for specified seconds
-- @param seconds number
function App:Sleep(seconds)
    C.kwxApp_Sleep(seconds)
end

return App
)APP";

// One row per app.lua function, in emission order (EndFile resolves the anchors with a forward
// scan).  `params` excludes the colon-self of a method.  The anchor is the exact leading text of
// the declaration in the emitted module.
static const std::array<LayerFunctionSpec, 15> kLuaAppLayer = { {
    { .name = "App.new",
      .params = {},
      .ret = "App",
      .summary = "Create a new wxApp wrapper",
      .anchor = "function App.new(" },
    { .name = "App:MainLoop",
      .params = {},
      .ret = "number",
      .summary = "Run the main event loop",
      .anchor = "function App:MainLoop(" },
    { .name = "App:ExitMainLoop",
      .params = {},
      .ret = "void",
      .summary = "Request to exit the main loop",
      .anchor = "function App:ExitMainLoop(" },
    { .name = "App:Exit",
      .params = {},
      .ret = "void",
      .summary = "Exit the application (alias for ExitMainLoop)",
      .anchor = "function App:Exit(" },
    { .name = "App:Yield",
      .params = {},
      .ret = "boolean",
      .summary = "Process pending events without blocking",
      .anchor = "function App:Yield(" },
    { .name = "App:Pending",
      .params = {},
      .ret = "boolean",
      .summary = "Check if there are pending events",
      .anchor = "function App:Pending(" },
    { .name = "App:Dispatch",
      .params = {},
      .ret = "void",
      .summary = "Process a single event",
      .anchor = "function App:Dispatch(" },
    { .name = "App:GetAppName",
      .params = {},
      .ret = "string|nil",
      .summary = "Get the application name",
      .anchor = "function App:GetAppName(" },
    { .name = "App:SetAppName",
      .params = { "name" },
      .ret = "void",
      .summary = "Set the application name",
      .anchor = "function App:SetAppName(" },
    { .name = "App:GetTopWindow",
      .params = {},
      .ret = "cdata",
      .summary = "Get the top window",
      .anchor = "function App:GetTopWindow(" },
    { .name = "App:SetTopWindow",
      .params = { "window" },
      .ret = "void",
      .summary = "Set the top window",
      .anchor = "function App:SetTopWindow(" },
    { .name = "App:InitAllImageHandlers",
      .params = {},
      .ret = "void",
      .summary = "Initialize all image handlers (called automatically by wxLuaJit main.cpp)",
      .anchor = "function App:InitAllImageHandlers(" },
    { .name = "App:Bell",
      .params = {},
      .ret = "void",
      .summary = "Ring the system bell",
      .anchor = "function App:Bell(" },
    { .name = "App:MilliSleep",
      .params = { "ms" },
      .ret = "void",
      .summary = "Sleep for specified milliseconds",
      .anchor = "function App:MilliSleep(" },
    { .name = "App:Sleep",
      .params = { "seconds" },
      .ret = "void",
      .summary = "Sleep for specified seconds",
      .anchor = "function App:Sleep(" },
} };

void LuaJITEmitter::GenerateAppFile(const fs::path& app_dir)
{
    const fs::path path = app_dir / "app.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedAppHeader(writer, "--");
    writer << kLuaAppModule;
}

void LuaJITEmitter::RecordSurfaceAppLayer() const
{
    SurfaceRecorder* const recorder = surface_recorder();
    if (recorder == nullptr)
    {
        return;
    }

    std::ostringstream buffer;
    WriteGeneratedAppHeader(buffer, "--");
    buffer << kLuaAppModule;
    const std::string text = buffer.str();

    recorder->BeginFile("app.lua");
    recorder->SetAppGroup("wx/app.lua",
                          { "App output: written by generate-app, not by generate." });
    std::ignore = CheckLayerTable(kLuaAppLayer, text, kLuaLayerPrefixes, "wx/app.lua");
    for (const LayerFunctionSpec& row: kLuaAppLayer)
    {
        recorder->AddApp(SurfaceLayerItem { .name = std::string(row.name),
                                            .params = row.params,
                                            .ret = row.ret,
                                            .summary = row.summary,
                                            .anchor = std::string(row.anchor),
                                            .owned = row.owned,
                                            .dispose = row.dispose });
    }
    recorder->EndFile(text);
    recorder->AddAppFile("wx/app.lua");
    recorder->AddAppFile("wx/events.lua");
}

// The generation sequence without the closing summary line.  Generate() and
// VerifyUiDescriptor() both run exactly these steps, so a verified tree is the tree a real
// generation produces.
void LuaJITEmitter::GenerateInto(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                 SurfaceRecorder* recorder)
{
    if (!EnsureDirectory(out_dir))
    {
        return;
    }

    // Raw FFI layer
    GenerateEvents(ffi_data, out_dir, recorder);
    GenerateKeys(ffi_data, out_dir, recorder);
    GenerateConstants(ffi_data, out_dir, recorder);
    GenerateClasses(ffi_data, out_dir);
    GenerateFreeFunctions(ffi_data, out_dir);
    GenerateInit(out_dir, ffi_data.lib_name);

    // Idiomatic layer
    GenerateHelpers(out_dir, recorder);
    GenerateIdiomaticClasses(ffi_data, out_dir, recorder);
    GenerateIdiomaticFreeFunctions(ffi_data, out_dir, recorder);
}

VerifyResult LuaJITEmitter::Verify(const ParsedFFI& /* ffi_data */, const fs::path& /* out_dir */)
{
    VerifyResult result;
    result.success = false;
    result.messages.emplace_back("LuaJIT verify: use 'kwxgen verify' command instead");
    return result;
}

// -------------------------------------------------------------------------
// Coverage report
// -------------------------------------------------------------------------

// The Lua member name the idiomatic emitter publishes for a method, or an empty string when
// the emitter skips the method entirely.  Coverage() uses this so the reported counts match
// the emitted modules: constructors land on M.<name>, a destructor without extra parameters
// lands on M:Delete, and every other method keeps its own name.
[[nodiscard]] static std::string LuaEmittedMemberName(const FunctionDecl& func)
{
    if (!IsValidFunction(func))
    {
        return "";
    }
    if (func.is_constructor && !func.has_self)
    {
        return func.method_name;
    }
    if (func.is_destructor)
    {
        bool has_non_self_params = false;
        for (const auto& param: func.params)
        {
            if (param.macro_name != "TSelf")
            {
                has_non_self_params = true;
            }
        }
        if (!has_non_self_params)
        {
            return "Delete";
        }
    }
    return func.method_name;
}

CoverageInfo LuaJITEmitter::Coverage(const ParsedFFI& ffi_data) const
{
    CoverageInfo report;
    report.free_function_count = ffi_data.free_functions.size();
    report.event_count = ffi_data.events.size();
    report.key_count = ffi_data.keys.size();
    report.constant_count = ffi_data.constants.size();

    for (const std::string& skip_name: kSkipClass)
    {
        report.consumer_provided_classes.push_back(skip_name);
    }

    // The same policy GenerateIdiomaticClasses() uses, so the report describes what is emitted.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    std::unordered_map<std::string, const ClassInfo*> class_index;
    class_index.reserve(ffi_data.classes.size());
    for (const auto& class_decl: ffi_data.classes)
    {
        class_index.emplace(class_decl.name, &class_decl);
    }

    for (const auto& class_decl: ffi_data.classes)
    {
        if (kSkipClass.contains(class_decl.name))
        {
            // The idiomatic module is intentionally omitted; kwxffi_helpers_gen.lua owns the
            // lifecycle instead. GenerateClasses() still emits the raw ffi.cdef declarations for
            // these methods, so they do reach the backend output and belong in the count.
            size_t raw_count = 0;
            for (const auto& func: class_decl.methods)
            {
                if (IsValidFunction(func))
                {
                    ++raw_count;
                }
            }
            if (raw_count != 0)
            {
                report.method_counts_by_class[class_decl.name] = raw_count;
            }
            continue;  // already reported as consumer-provided
        }
        if (!wrapped_classes.contains(class_decl.name))
        {
            report.skipped_classes.push_back(class_decl.name);
            continue;
        }

        report.wrapped_classes.push_back(class_decl.name);

        // Member names are unique per Lua module, so a repeated name collapses onto the
        // already-emitted wrapper instead of producing a second function.
        std::set<std::string> emitted_names;
        size_t wrapped_count = 0;
        size_t collapsed_count = 0;

        for (const auto& func: class_decl.methods)
        {
            const std::string member_name = LuaEmittedMemberName(func);
            if (member_name.empty())
            {
                continue;
            }
            if (emitted_names.insert(member_name).second)
            {
                ++wrapped_count;
            }
            else
            {
                ++collapsed_count;
            }
        }

        // The consumer module merges each wrapped mixin's exported members, so its mixin
        // methods are part of what the consumer actually emits.
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi_data.mixin_map.find(class_decl.name);
        if (mixin_iter != ffi_data.mixin_map.end())
        {
            for (const std::string& mixin_name: mixin_iter->second)
            {
                if (!wrapped_classes.contains(mixin_name) || kSkipClass.contains(mixin_name))
                {
                    continue;
                }
                const std::unordered_map<std::string, const ClassInfo*>::const_iterator
                    mixin_found = class_index.find(mixin_name);
                if (mixin_found == class_index.end())
                {
                    continue;
                }
                for (const auto& func: mixin_found->second->methods)
                {
                    const std::string member_name = LuaEmittedMemberName(func);
                    if (member_name.empty())
                    {
                        continue;
                    }
                    if (emitted_names.insert(member_name).second)
                    {
                        ++wrapped_count;
                    }
                    else
                    {
                        ++collapsed_count;
                    }
                }
            }
        }

        report.method_counts_by_class[class_decl.name] = wrapped_count;
        if (collapsed_count != 0)
        {
            report.deduplicated_method_counts_by_class[class_decl.name] = collapsed_count;
            report.deduplicated_method_count += collapsed_count;
        }
    }

    std::ranges::sort(report.wrapped_classes);
    std::ranges::sort(report.consumer_provided_classes);
    std::ranges::sort(report.skipped_classes);
    return report;
}

// -------------------------------------------------------------------------
// kwxffi_events_gen.lua
// -------------------------------------------------------------------------

// Emit the lazily-resolved name table that a raw constants module returns.  Nothing is
// resolved at require time: each name calls its C accessor on first use and the value is
// cached in the table, so an older library missing a symbol degrades per-name instead of
// breaking the whole module.  `subject` names what the table provides.  `wstring_names`
// names the entries whose accessor returns an owned wxString*, so those are converted to a
// Lua string and released instead of being cached as a raw pointer.
// True when the constant's accessor hands back a wxString the module owns, so the value is
// converted to a Lua string and the wxString released.
[[nodiscard]] static bool LuaConstantIsOwnedWString(const ConstantDecl& constant)
{
    return constant.return_type.contains("wxString") && !constant.return_type.contains("const");
}

// True when the constant's accessor hands back a borrowed wxString* (const wxString*): the value
// is read without releasing a wxString another object still owns.
[[nodiscard]] static bool LuaConstantIsBorrowedWString(const ConstantDecl& constant)
{
    return constant.return_type.contains("wxString") && constant.return_type.contains("const");
}

// True when the constant's accessor hands back a raw pointer the caller receives as cdata.
[[nodiscard]] static bool LuaConstantIsPointer(const ConstantDecl& constant)
{
    return constant.return_type.contains('*');
}

static void EmitLazySymbolTable(std::ostream& stream, const std::string& subject,
                                const std::vector<std::pair<std::string, std::string>>& entries,
                                const std::unordered_set<std::string>& wstring_names = {},
                                const std::unordered_set<std::string>& borrowed_wstring_names = {},
                                const std::vector<EnumConstant>& enum_constants = {})
{
    stream << "\nlocal C = ffi.C\n\n";

    if (!wstring_names.empty())
    {
        stream << "-- wxString* accessor result -> Lua string.  The accessor returns a new "
                  "wxString that\n";
        stream << "-- this module owns, so it is converted and then deleted.\n";
        stream << "local function _ws_to_str(ptr)\n";
        stream << "    local buf = C.kwxUtf8Buffer_Create(ptr)\n";
        stream << "    local str = ffi.string(C.kwxUtf8Buffer_Data(buf))\n";
        stream << "    C.kwxUtf8Buffer_Delete(buf)\n";
        stream << "    C.wxString_Delete(ptr)\n";
        stream << "    return str\n";
        stream << "end\n\n";
    }

    if (!borrowed_wstring_names.empty())
    {
        stream << "-- Borrowed wxString* accessor result -> Lua string.  The wxString belongs to\n";
        stream << "-- another object, so it is read and never released.\n";
        stream << "local function _borrow_ws(ptr)\n";
        stream << "    local buf = C.kwxUtf8Buffer_Create(ptr)\n";
        stream << "    local str = ffi.string(C.kwxUtf8Buffer_Data(buf))\n";
        stream << "    C.kwxUtf8Buffer_Delete(buf)\n";
        stream << "    return str\n";
        stream << "end\n\n";
    }

    // Emit in sorted order so regeneration produces a stable file.
    std::vector<std::string> sorted_wstring_names(wstring_names.begin(), wstring_names.end());
    std::ranges::sort(sorted_wstring_names);
    stream << "local _wstring = {";
    if (!sorted_wstring_names.empty())
    {
        stream << "\n";
    }
    for (const auto& name: sorted_wstring_names)
    {
        stream << "    " << name << " = true,\n";
    }
    stream << "}\n\n";

    std::vector<std::string> sorted_borrowed_names(borrowed_wstring_names.begin(),
                                                   borrowed_wstring_names.end());
    std::ranges::sort(sorted_borrowed_names);
    stream << "local _borrowed_wstring = {";
    if (!sorted_borrowed_names.empty())
    {
        stream << "\n";
    }
    for (const auto& name: sorted_borrowed_names)
    {
        stream << "    " << name << " = true,\n";
    }
    stream << "}\n\n";

    stream << "-- " << subject
           << ".  Each name resolves through its C accessor on first use and is cached in the\n";
    stream << "-- table.\n";
    stream << "local _symbols = {\n";
    for (const auto& [symbol_name, export_name]: entries)
    {
        stream << "    " << symbol_name << " = \"" << export_name << "\",\n";
    }
    stream << "}\n\n";

    // Enumeration values the C surface accepts as a plain integer and exports no accessor for.
    // They carry no symbol, so they are literals served ahead of the lazy accessor table.  The
    // block is omitted entirely when there are none, so the events and keys modules (which pass
    // no table) keep their exact previous bytes.
    if (!enum_constants.empty())
    {
        stream << "local _enum_values = {\n";
        for (const EnumConstant& enum_constant: enum_constants)
        {
            stream << "    " << enum_constant.name << " = " << enum_constant.value << ",\n";
        }
        stream << "}\n\n";
    }
    stream << "local M = setmetatable({}, {\n";
    stream << "    __index = function(self, name)\n";
    if (!enum_constants.empty())
    {
        stream << "        local literal = _enum_values[name]\n";
        stream << "        if literal ~= nil then\n";
        stream << "            rawset(self, name, literal)\n";
        stream << "            return literal\n";
        stream << "        end\n";
    }
    stream << "        local symbol = _symbols[name]\n";
    stream << "        if symbol == nil then\n";
    stream << "            return nil\n";
    stream << "        end\n";
    stream << "        local value = C[symbol]()\n";
    stream << "        if _wstring[name] then\n";
    stream << "            value = _ws_to_str(value)\n";
    stream << "        elseif _borrowed_wstring[name] then\n";
    stream << "            value = _borrow_ws(value)\n";
    stream << "        end\n";
    stream << "        rawset(self, name, value)\n";
    stream << "        return value\n";
    stream << "    end,\n";
    stream << "})\n\n";
    stream << "return M\n";
}

void LuaJITEmitter::GenerateEvents(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                   SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_events_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n\n";
    writer << "ffi.cdef[[\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_events_gen.lua");
        recorder->SetGroupFile("events", "kwxffi_events_gen.lua");
    }

    std::vector<EventDecl> sorted = ffi_data.events;
    std::ranges::sort(sorted,
                      [](const EventDecl& left, const EventDecl& right)
                      {
                          if (left.event_name != right.event_name)
                          {
                              return left.event_name < right.event_name;
                          }
                          return left.export_name < right.export_name;
                      });

    for (const auto& event: sorted)
    {
        writer << "    int " << event.export_name << "();\n";
    }

    writer << "]]\n";

    // Idiomatic table: the exported accessor behind each EVT_* macro name.  Entries are
    // sorted by name, then by export name, and a duplicate event_name keeps its first entry.
    std::vector<EventDecl> table_events = ffi_data.events;
    std::ranges::sort(table_events,
                      [](const EventDecl& left, const EventDecl& right)
                      {
                          if (left.event_name != right.event_name)
                          {
                              return left.event_name < right.event_name;
                          }
                          return left.export_name < right.export_name;
                      });

    std::vector<std::pair<std::string, std::string>> entries;
    std::unordered_set<std::string> emitted_names;
    for (const auto& event: table_events)
    {
        if (emitted_names.insert(event.event_name).second)
        {
            entries.emplace_back(event.event_name, event.export_name);
        }
    }

    EmitLazySymbolTable(writer, "Event identifiers exported through EVT_* accessors", entries);

    if (recorder != nullptr)
    {
        for (const auto& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            item.type = "number";
            item.anchor = "    " + entry.first + " = \"";
            recorder->AddEvent(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_events_gen.lua:       {:L} events", ffi_data.events.size());
}

// -------------------------------------------------------------------------
// kwxffi_keys_gen.lua
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateKeys(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                 SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_keys_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n\n";
    writer << "ffi.cdef[[\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_keys_gen.lua");
        recorder->SetGroupFile("keys", "kwxffi_keys_gen.lua");
    }

    std::vector<KeyDecl> sorted = ffi_data.keys;
    std::ranges::sort(sorted,
                      [](const KeyDecl& left, const KeyDecl& right)
                      {
                          if (left.key_name != right.key_name)
                          {
                              return left.key_name < right.key_name;
                          }
                          return left.export_name < right.export_name;
                      });

    for (const auto& key_decl: sorted)
    {
        writer << "    int " << key_decl.export_name << "();\n";
    }

    writer << "]]\n";

    // Idiomatic table: the exported accessor behind each key-name macro.
    std::vector<std::pair<std::string, std::string>> entries;
    entries.reserve(sorted.size());
    std::unordered_set<std::string> emitted_names;
    for (const auto& key_decl: sorted)
    {
        if (emitted_names.insert(key_decl.key_name).second)
        {
            entries.emplace_back(key_decl.key_name, key_decl.export_name);
        }
    }

    EmitLazySymbolTable(writer, "Key codes exported as K_* accessors", entries);

    if (recorder != nullptr)
    {
        for (const auto& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            item.type = "number";
            item.anchor = "    " + entry.first + " = \"";
            recorder->AddKey(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_keys_gen.lua:         {:L} keys", ffi_data.keys.size());
}

// -------------------------------------------------------------------------
// kwxffi_constants_gen.lua
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateConstants(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                      SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_constants_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n\n";
    writer << "ffi.cdef[[\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_constants_gen.lua");
        recorder->SetGroupFile("constants", "kwxffi_constants_gen.lua");
    }

    std::vector<ConstantDecl> sorted = ffi_data.constants;
    std::ranges::sort(sorted,
                      [](const ConstantDecl& left, const ConstantDecl& right)
                      {
                          return left.export_name < right.export_name;
                      });

    for (const auto& constant: sorted)
    {
        const std::string ret_type =
            (constant.return_type.find('*') != std::string::npos) ? "void*" : constant.return_type;
        writer << "    " << ret_type << " " << constant.export_name << "();\n";
    }

    writer << "]]\n";

    // Idiomatic table: every constant accessor.  A wxString-returning accessor hands back a
    // newly allocated wxString, so its value is converted to a Lua string and released.  Any
    // other pointer-returning accessor is a borrowed stock wxWidgets object (const wxColour*,
    // const wxBrush*, const wxPen*, const wxFont*, const wxCursor*) or the app/clipboard
    // singleton, so the raw void* it hands back is what a generated wrapper's _H.ptr()
    // expects -- the same shape the typescript, go, rust and julia backends expose.
    std::vector<ConstantDecl> table_constants = ffi_data.constants;
    std::ranges::sort(table_constants,
                      [](const ConstantDecl& left, const ConstantDecl& right)
                      {
                          if (left.constant_name != right.constant_name)
                          {
                              return left.constant_name < right.constant_name;
                          }
                          return left.export_name < right.export_name;
                      });

    std::vector<std::pair<std::string, std::string>> entries;
    std::unordered_set<std::string> wstring_names;
    std::unordered_set<std::string> borrowed_wstring_names;
    std::unordered_set<std::string> pointer_names;
    std::unordered_set<std::string> emitted_names;
    for (const auto& constant: table_constants)
    {
        if (emitted_names.insert(constant.constant_name).second)
        {
            entries.emplace_back(constant.constant_name, constant.export_name);
            if (LuaConstantIsOwnedWString(constant))
            {
                wstring_names.insert(constant.constant_name);
            }
            else if (LuaConstantIsBorrowedWString(constant))
            {
                borrowed_wstring_names.insert(constant.constant_name);
            }
            else if (LuaConstantIsPointer(constant))
            {
                pointer_names.insert(constant.constant_name);
            }
        }
    }

    // Bind the stock-cursor names wxWidgets dropped but ported samples still write (see
    // STOCK_CURSOR_ALIASES).  This is an emit-time alias: it adds no kwxFFI export, so
    // `coverage --require-parity` is unchanged, and it is skipped when the target is unbound.
    for (const StockCursorAlias& alias: STOCK_CURSOR_ALIASES)
    {
        const std::string alias_name(alias.name);
        const std::string target_name(alias.target);
        if (emitted_names.contains(alias_name) || !emitted_names.contains(target_name))
        {
            continue;
        }
        const std::vector<std::pair<std::string, std::string>>::const_iterator target =
            std::ranges::find(entries, target_name, &std::pair<std::string, std::string>::first);
        if (target == entries.end())
        {
            continue;
        }
        entries.emplace_back(alias_name, target->second);
        emitted_names.insert(alias_name);
    }
    std::ranges::sort(entries,
                      [](const std::pair<std::string, std::string>& left,
                         const std::pair<std::string, std::string>& right)
                      {
                          return left.first < right.first;
                      });

    // Enumeration values the C surface accepts as a plain integer and exports no accessor for.
    const std::vector<EnumConstant> enum_constants = CollectEnumConstants(ffi_data);
    EmitLazySymbolTable(writer, "Scalar, wxString and pointer constants exported as accessors",
                        entries, wstring_names, borrowed_wstring_names, enum_constants);

    if (recorder != nullptr)
    {
        for (const auto& entry: entries)
        {
            SurfaceItem item;
            item.name = entry.first;
            item.usage = entry.first;
            item.form = "accessor";
            const bool is_string =
                wstring_names.contains(entry.first) || borrowed_wstring_names.contains(entry.first);
            item.type = "number";
            if (is_string)
            {
                item.type = "string";
            }
            else if (pointer_names.contains(entry.first))
            {
                item.type = "cdata";
            }
            item.anchor = "    " + entry.first + " = \"";
            const std::unordered_map<std::string, long long>::const_iterator value_iter =
                ffi_data.constant_values.find(entry.first);
            if (!is_string && value_iter != ffi_data.constant_values.end())
            {
                item.value = value_iter->second;
            }
            recorder->AddConstant(std::move(item));
        }
        // The enum literals live in the second table, after every accessor entry.
        for (const EnumConstant& enum_constant: enum_constants)
        {
            SurfaceItem item;
            item.name = enum_constant.name;
            item.usage = enum_constant.name;
            item.form = "const";
            item.type = "number";
            item.value = enum_constant.value;
            item.anchor = "    " + std::string(enum_constant.name) + " = ";
            recorder->AddConstant(std::move(item));
        }
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_constants_gen.lua:    {:L} constants",
                 ffi_data.constants.size() + enum_constants.size());
}

// -------------------------------------------------------------------------
// kwxffi_classes_gen.lua
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateClasses(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    const fs::path path = out_dir / "kwxffi_classes_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n\n";

    size_t class_count = 0;
    size_t method_count = 0;
    size_t skipped_count = 0;

    for (const auto& class_decl: ffi_data.classes)
    {
        if (class_decl.methods.empty())
        {
            continue;
        }

        ++class_count;
        writer << "-- " << class_decl.name << "\n";
        writer << "ffi.cdef[[\n";

        for (const auto& func: class_decl.methods)
        {
            if (!IsValidFunction(func))
            {
                ++skipped_count;
                continue;
            }
            EmitFunctionCDecl(writer, func);
            ++method_count;
        }

        writer << "]]\n\n";
    }

    std::print(stderr, "  kwxffi_classes_gen.lua:      {:L} classes, {:L} methods", class_count,
               method_count);
    if (skipped_count > 0)
    {
        std::print(stderr, " ({} skipped)", skipped_count);
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// kwxffi_freefuncs_gen.lua
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateFreeFunctions(const ParsedFFI& ffi_data, const fs::path& out_dir)
{
    const fs::path path = out_dir / "kwxffi_freefuncs_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n\n";
    writer << "ffi.cdef[[\n";

    size_t count = 0;
    for (const auto& func: ffi_data.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        EmitFunctionCDecl(writer, func);
        ++count;
    }

    writer << "]]\n";

    std::println(stderr, "  kwxffi_freefuncs_gen.lua:    {} free functions", count);
}

// -------------------------------------------------------------------------
// kwxffi_gen.lua -- main entry point, loads all sub-files and returns lib
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateInit(const fs::path& out_dir, const std::string& /* lib_name */)
{
    const fs::path path = out_dir / "kwxffi_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "-- Main entry point for kwxFFI LuaJIT bindings.\n";
    writer << "-- Usage: local C = require(\"kwxffi_gen\")\n";
    writer << "--        C.wxButton_Create(parent, id, label, x, y, w, h, style)\n";
    writer << "\n";
    writer << "require(\"kwxffi_events_gen\")\n";
    writer << "require(\"kwxffi_keys_gen\")\n";
    writer << "require(\"kwxffi_constants_gen\")\n";
    writer << "require(\"kwxffi_classes_gen\")\n";
    writer << "require(\"kwxffi_freefuncs_gen\")\n";
    writer << "\n";
    // kwxLuaJIT is always statically linked into the host executable, so symbols
    // are available via ffi.C (the exe's own export table).
    writer << "return require(\"ffi\").C\n";

    std::println(stderr, "  kwxffi_gen.lua:              main entry point");
}

// =========================================================================
// Idiomatic layer
// =========================================================================

// -------------------------------------------------------------------------
// kwxffi_helpers_gen.lua -- utility functions for idiomatic wrappers
// -------------------------------------------------------------------------

// One row per function kwxffi_helpers_gen.lua declares, in emission order (EndFile resolves the
// anchors with a forward scan).  The anchor is the exact leading text of the declaration in the
// emitted module, which is what CheckLayerTable claims and what EndFile resolves to a line.
static const std::array<LayerFunctionSpec, 11> kLuaHelpersLayer = { {
    { .name = "wxs",
      .params = { "str" },
      .ret = "cdata",
      .summary = "Create a wxString from a Lua string. nil is treated as empty string.",
      .anchor = "function M.wxs(" },
    { .name = "wxs_free",
      .params = { "ws" },
      .ret = "void",
      .summary = "Free a wxString.",
      .anchor = "function M.wxs_free(" },
    { .name = "wxs_to_str",
      .params = { "ws_ptr" },
      .ret = "string",
      .summary = "Convert a wxString pointer to a Lua string, then free the wxString.",
      .anchor = "function M.wxs_to_str(" },
    { .name = "borrow_wxs",
      .params = { "ws_ptr" },
      .ret = "string",
      .summary = "Read a borrowed wxString pointer WITHOUT freeing it.",
      .anchor = "function M.borrow_wxs(" },
    { .name = "with_wxs",
      .params = { "str", "fn" },
      .ret = "any",
      .summary = "Borrow a wxString for the duration of fn and free it on every exit path.",
      .anchor = "function M.with_wxs(" },
    { .name = "cstr_to_str",
      .params = { "ptr" },
      .ret = "string",
      .summary = "Convert a strdup'ed UTF-8 C string to a Lua string, then free it with the "
                 "library allocator.",
      .anchor = "function M.cstr_to_str(" },
    { .name = "borrow_cstr",
      .params = { "ptr" },
      .ret = "string",
      .summary = "Read a borrowed UTF-8 C string without freeing it.",
      .anchor = "function M.borrow_cstr(" },
    { .name = "ptr",
      .params = { "obj" },
      .ret = "cdata",
      .summary = "Extract the C pointer from a wrapper object (or pass through cdata/nil).",
      .anchor = "function M.ptr(" },
    { .name = "wrap",
      .params = { "module_name", "ptr", "owned" },
      .ret = "any",
      .summary = "Wrap a raw C pointer returned by the FFI layer in its generated class module.",
      .anchor = "function M.wrap(" },
    { .name = "to_bool",
      .params = { "val" },
      .ret = "boolean",
      .summary = "Convert a C int to a Lua boolean.",
      .anchor = "function M.to_bool(" },
    { .name = "from_bool",
      .params = { "val" },
      .ret = "number",
      .summary = "Convert a Lua boolean to C int (1 or 0).",
      .anchor = "function M.from_bool(" },
} };

void LuaJITEmitter::GenerateHelpers(const fs::path& out_dir, SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_helpers_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    // Assembled in memory so the recorder resolves its anchors against exactly the bytes that
    // are written to disk; the stream contents are unchanged.
    std::ostringstream buffer;
    WriteGeneratedHeader(buffer, "--", false);
    buffer << "-- Helper utilities for idiomatic LuaJIT wrappers.\n";
    buffer << "-- Required by all generated class modules.\n";
    buffer << "\n";
    buffer << "local ffi = require(\"ffi\")\n";
    buffer << "local C = require(\"kwxffi_gen\")\n";
    buffer << "\n";
    buffer << "local M = {}\n";
    buffer << "\n";

    // wxString bridge
    buffer << "--- Create a wxString from a Lua string. nil is treated as empty string.\n";
    buffer << "--- @param str string|nil\n";
    buffer << "--- @return cdata wxString pointer\n";
    buffer << "function M.wxs(str)\n";
    buffer << "    return C.wxString_CreateUTF8(str or \"\")\n";
    buffer << "end\n";
    buffer << "\n";

    buffer << "--- Free a wxString.\n";
    buffer << "--- @param ws cdata|nil\n";
    buffer << "function M.wxs_free(ws)\n";
    buffer << "    if ws ~= nil then\n";
    buffer << "        C.wxString_Delete(ws)\n";
    buffer << "    end\n";
    buffer << "end\n";
    buffer << "\n";

    buffer << "--- Convert a wxString pointer to a Lua string, then free the wxString.\n";
    buffer << "--- @param ws_ptr cdata wxString pointer returned by a C wrapper\n";
    buffer << "--- @return string\n";
    buffer << "function M.wxs_to_str(ws_ptr)\n";
    buffer << "    if ws_ptr == nil or tonumber(ws_ptr) == 0 then return \"\" end\n";
    buffer << "    local buf = C.kwxUtf8Buffer_Create(ws_ptr)\n";
    buffer << "    local str = ffi.string(C.kwxUtf8Buffer_Data(buf))\n";
    buffer << "    C.kwxUtf8Buffer_Delete(buf)\n";
    buffer << "    C.wxString_Delete(ws_ptr)\n";
    buffer << "    return str\n";
    buffer << "end\n";
    buffer << "\n";

    // A borrowed wxString: the pointer a hook callback receives as an argument, or any wxString
    // the callee owns.  It must be read without releasing it -- wxs_to_str() deletes its argument
    // and would free memory wxWidgets still owns.
    buffer
        << "--- Read a borrowed wxString pointer WITHOUT freeing it. A hook callback argument,\n";
    buffer << "--- or any wxString owned by another object, must be read this way:\n";
    buffer << "--- wxs_to_str() deletes its argument and would corrupt the heap here.\n";
    buffer << "--- @param ws_ptr cdata wxString pointer owned by the callee\n";
    buffer << "--- @return string\n";
    buffer << "function M.borrow_wxs(ws_ptr)\n";
    buffer << "    if ws_ptr == nil or tonumber(ws_ptr) == 0 then return \"\" end\n";
    buffer << "    local buf = C.kwxUtf8Buffer_Create(ws_ptr)\n";
    buffer << "    local str = ffi.string(C.kwxUtf8Buffer_Data(buf))\n";
    buffer << "    C.kwxUtf8Buffer_Delete(buf)\n";
    buffer << "    return str\n";
    buffer << "end\n";
    buffer << "\n";

    buffer << "--- Borrow a wxString for the duration of fn and free it on every exit path.\n";
    buffer << "--- The pointer is valid only inside fn; do not store it.\n";
    buffer << "--- @param str string\n";
    buffer << "--- @param fn fun(ws: cdata): any\n";
    buffer << "--- @return any\n";
    buffer << "function M.with_wxs(str, fn)\n";
    buffer << "    local ws = M.wxs(str)\n";
    buffer << "    local ok, result = pcall(fn, ws)\n";
    buffer << "    M.wxs_free(ws)\n";
    buffer << "    if not ok then\n";
    buffer << "        error(result, 0)\n";
    buffer << "    end\n";
    buffer << "    return result\n";
    buffer << "end\n";
    buffer << "\n";
    buffer << "--- Convert a strdup'ed UTF-8 C string to a Lua string, then free it with the\n";
    buffer << "--- library allocator.\n";
    buffer << "--- @param ptr cdata char pointer returned by a C wrapper\n";
    buffer << "--- @return string\n";
    buffer << "function M.cstr_to_str(ptr)\n";
    buffer << "    local s = (ptr ~= nil) and ffi.string(ptr) or \"\"\n";
    buffer << "    C.wxCFree(ptr)\n";
    buffer << "    return s\n";
    buffer << "end\n";
    buffer << "\n";

    buffer << "--- Read a borrowed UTF-8 C string without freeing it. The buffer belongs to\n";
    buffer << "--- another object (or is one of the call's own arguments), so wxCFree must not\n";
    buffer << "--- touch it.\n";
    buffer << "--- @param ptr cdata char pointer returned by a C wrapper\n";
    buffer << "--- @return string\n";
    buffer << "function M.borrow_cstr(ptr)\n";
    buffer << "    return (ptr ~= nil) and ffi.string(ptr) or \"\"\n";
    buffer << "end\n";
    buffer << "\n";

    // Pointer extraction
    buffer << "--- Extract the C pointer from a wrapper object (or pass through cdata/nil).\n";
    buffer << "--- @param obj table|cdata|nil\n";
    buffer << "--- @return cdata pointer (or nil)\n";
    buffer << "function M.ptr(obj)\n";
    buffer << "    if obj == nil then return nil end\n";
    buffer << "    if type(obj) == \"cdata\" then return obj end\n";
    buffer << "    return obj._ptr\n";
    buffer << "end\n";
    buffer << "\n";

    // Wrapper construction.  The cache holds the lazily required class module, which is what
    // keeps the generated module graph cycle-free while still allowing a class module to wrap
    // a return whose type is defined in another module.
    buffer << "M._wrap_cache = {}\n";
    buffer << "\n";
    buffer << "--- Wrap a raw C pointer returned by the FFI layer in its generated class module.\n";
    buffer << "--- A table is returned unchanged, so a consumer may call this on an "
              "already-wrapped value.\n";
    buffer << "--- @param module_name string generated class module, e.g. \"wxsize_gen\"\n";
    buffer << "--- @param ptr cdata|table|nil raw pointer or existing wrapper\n";
    buffer << "--- @param owned boolean|nil true when the caller owns the native allocation\n";
    buffer << "function M.wrap(module_name, ptr, owned)\n";
    buffer << "    if ptr == nil then return nil end\n";
    buffer << "    if type(ptr) == \"table\" then return ptr end\n";
    buffer << "    if tonumber(ptr) == 0 then return nil end\n";
    buffer << "    local mod = M._wrap_cache[module_name]\n";
    buffer << "    if mod == nil then\n";
    buffer << "        mod = require(module_name)\n";
    buffer << "        M._wrap_cache[module_name] = mod\n";
    buffer << "    end\n";
    buffer << "    return mod.FromPtr(ptr, owned)\n";
    buffer << "end\n";
    buffer << "\n";

    // Boolean conversion
    buffer << "--- Convert a C int to a Lua boolean.\n";
    buffer << "--- @param val number\n";
    buffer << "--- @return boolean\n";
    buffer << "function M.to_bool(val) return val ~= 0 end\n";
    buffer << "\n";

    buffer << "--- Convert a Lua boolean to C int (1 or 0).\n";
    buffer << "--- @param val boolean\n";
    buffer << "--- @return number\n";
    buffer << "function M.from_bool(val) return val and 1 or 0 end\n";
    buffer << "\n";

    buffer << "return M\n";

    const std::string text = buffer.str();
    writer << text;
    std::ignore = writer.Flush();

    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_helpers_gen.lua");
        recorder->SetHelperGroup(
            "wx/kwxffi_helpers_gen.lua",
            { "lua/wx/init.lua is the hand-written host runtime (ffi.cdef for the statically "
              "linked kwxApp_* functions and the C surface); it is not kwxgen output." });
        std::ignore =
            CheckLayerTable(kLuaHelpersLayer, text, kLuaLayerPrefixes, "wx/kwxffi_helpers_gen.lua");
        for (const LayerFunctionSpec& row: kLuaHelpersLayer)
        {
            recorder->AddHelper(SurfaceLayerItem { .name = std::string(row.name),
                                                   .params = row.params,
                                                   .ret = row.ret,
                                                   .summary = row.summary,
                                                   .anchor = std::string(row.anchor),
                                                   .owned = row.owned,
                                                   .dispose = row.dispose });
        }
        recorder->EndFile(text);
    }

    std::println(stderr, "  kwxffi_helpers_gen.lua:      helper utilities");
}

// -------------------------------------------------------------------------
// Lua idiomatic-layer emission helpers
// -------------------------------------------------------------------------

// Emits comma-separated Lua parameter names from groups into the output stream.
static void EmitLuaParamNames(std::ostream& output,
                              const std::vector<std::vector<LuaIdiomParam>>& param_groups)
{
    bool first_param = true;
    for (const auto& group: param_groups)
    {
        for (const auto& lua_param: group)
        {
            if (!first_param)
            {
                output << ", ";
            }
            output << lua_param.name;
            first_param = false;
        }
    }
}

// Emits pre-call setup statements for all Lua parameters.
static void EmitLuaPreCalls(std::ostream& output,
                            const std::vector<std::vector<LuaIdiomParam>>& param_groups)
{
    for (const auto& group: param_groups)
    {
        for (const auto& lua_param: group)
        {
            if (!lua_param.pre_call.empty())
            {
                output << "    " << lua_param.pre_call << "\n";
            }
        }
    }
}

// Emits post-call cleanup statements for all Lua parameters.
static void EmitLuaPostCalls(std::ostream& output,
                             const std::vector<std::vector<LuaIdiomParam>>& param_groups)
{
    for (const auto& group: param_groups)
    {
        for (const auto& lua_param: group)
        {
            if (!lua_param.post_call.empty())
            {
                output << "    " << lua_param.post_call << "\n";
            }
        }
    }
}

// Returns true if any parameter in the groups has a post-call statement.
[[nodiscard]] static bool
    HasLuaPostCalls(const std::vector<std::vector<LuaIdiomParam>>& param_groups)
{
    for (const auto& group: param_groups)
    {
        for (const auto& lua_param: group)
        {
            if (!lua_param.post_call.empty())
            {
                return true;
            }
        }
    }
    return false;
}

// Builds a complete C call expression string from a function and its Lua parameter groups.
// When self_expr is non-empty, it is used as the first argument (e.g. "self._ptr").
[[nodiscard]] static std::string
    BuildLuaCCall(const FunctionDecl& func_info,
                  const std::vector<std::vector<LuaIdiomParam>>& param_groups,
                  const std::string& self_expr)
{
    std::string result = "C." + CFuncName(func_info) + "(";
    bool first_arg = true;
    if (!self_expr.empty())
    {
        result += self_expr;
        first_arg = false;
    }
    for (const auto& group: param_groups)
    {
        for (const auto& lua_param: group)
        {
            if (!first_arg)
            {
                result += ", ";
            }
            result += lua_param.call_expr;
            first_arg = false;
        }
    }
    result += ")";
    return result;
}

// -------------------------------------------------------------------------
// kwxffi_freefuncs_idiomatic_gen.lua
// -------------------------------------------------------------------------

void LuaJITEmitter::GenerateIdiomaticFreeFunctions(const ParsedFFI& ffi_data,
                                                   const fs::path& out_dir,
                                                   SurfaceRecorder* recorder)
{
    const fs::path path = out_dir / "kwxffi_freefuncs_idiomatic_gen.lua";
    ConditionalFileWriter writer(path);
    if (!writer.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + path.string());
        return;
    }

    WriteGeneratedHeader(writer, "--", false);
    writer << "local ffi = require(\"ffi\")\n";
    writer << "local C = require(\"kwxffi_gen\")\n";
    writer << "local _H = require(\"kwxffi_helpers_gen\")\n";
    writer << "\n";
    writer << "local M = {}\n";
    writer << "\n";
    if (recorder != nullptr)
    {
        recorder->BeginFile("kwxffi_freefuncs_idiomatic_gen.lua");
        recorder->SetFreeFile("kwxffi_freefuncs_idiomatic_gen.lua");
    }

    // A wrapped-class return is handed back as the owning class module's wrapper, not a cdata.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    size_t count = 0;
    for (const auto& func: ffi_data.free_functions)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }

        // A free function has no receiver, so every parameter is a real argument.
        std::vector<std::vector<LuaIdiomParam>> param_groups;
        param_groups.reserve(func.params.size());
        for (const auto& param: func.params)
        {
            param_groups.push_back(ConvertToLuaIdiomParams(param, false));
        }

        writer << "function M." << CFuncName(func) << "(";
        EmitLuaParamNames(writer, param_groups);
        writer << ")\n";

        EmitLuaPreCalls(writer, param_groups);

        const std::string c_call = BuildLuaCCall(func, param_groups, "");
        if (IsVoidReturn(func.return_type))
        {
            writer << "    " << c_call << "\n";
            EmitLuaPostCalls(writer, param_groups);
        }
        else if (HasLuaPostCalls(param_groups))
        {
            // Capture result, cleanup, then return.
            writer << "    local _result = " << LuaWrappedReturnExpr(func, c_call, wrapped_classes)
                   << "\n";
            EmitLuaPostCalls(writer, param_groups);
            writer << "    return _result\n";
        }
        else
        {
            writer << "    return " << LuaWrappedReturnExpr(func, c_call, wrapped_classes) << "\n";
        }
        writer << "end\n\n";
        if (recorder != nullptr)
        {
            SurfaceFreeFunction record;
            record.name = CFuncName(func);
            for (const auto& group: param_groups)
            {
                for (const LuaIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = LuaSurfaceReturnType(func, wrapped_classes);
            record.owned = IsWrappedClassReturn(func, wrapped_classes) && func.returns_owned;
            if (record.owned)
            {
                record.dispose = ":Delete()";
            }
            record.anchor = "function M." + CFuncName(func) + "(";
            recorder->AddFree(std::move(record));
        }
        ++count;
    }

    writer << "return M\n";
    if (recorder != nullptr)
    {
        recorder->EndFile(writer.str());
    }

    std::println(stderr, "  kwxffi_freefuncs_idiomatic_gen.lua: {} free functions", count);
}

// -------------------------------------------------------------------------
// Per-class idiomatic files + master include
// -------------------------------------------------------------------------

void LuaJITEmitter::EmitIdiomaticClassFile(std::ostream& output, const ClassInfo& class_info,
                                           const ParsedFFI& ffi_data, SurfaceRecorder* recorder)
{
    WriteGeneratedHeader(output, "--", false);
    output << "local ffi = require(\"ffi\")\n";
    output << "local C = require(\"kwxffi_gen\")\n";
    output << "local _H = require(\"kwxffi_helpers_gen\")\n";
    output << "\n";

    // Build the set of wrapped classes (shared policy) for parent resolution.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    // Check for a wrapped parent to inherit methods from.
    const std::string parent_name = FindWrappedParent(class_info.name, ffi_data, wrapped_classes);
    bool has_delete = false;

    if (!parent_name.empty())
    {
        const std::string parent_file = LuaClassFileName(parent_name);
        // Strip the ".lua" for require (Lua require uses module names, not filenames)
        const std::string parent_module = parent_file.substr(0, parent_file.size() - 4);
        output << "local _parent = require(\"" << parent_module << "\")\n";
        output << "local M = setmetatable({}, { __index = _parent })\n";
    }
    else
    {
        output << "local M = {}\n";
    }
    output << "local MT = { __index = M }\n";
    output << "\n";

    // Wrap a borrowed C pointer, e.g. the wxEvent* handed to an event handler.  Without a
    // non-owning wrapper the caller cannot reach this class's methods from a raw pointer.
    output
        << "--- Wrap an existing C pointer.  The wrapper does not own the native object unless\n";
    output << "--- `owned` is true, so Delete() is a no-op on a borrowed wrapper.\n";
    output << "function M.FromPtr(ptr, owned)\n";
    output << "    if ptr == nil then return nil end\n";
    output << "    if type(ptr) == \"table\" then return ptr end\n";
    output << "    return setmetatable({ _ptr = ptr, _borrowed = not owned }, MT)\n";
    output << "end\n";
    output << "\n";

    // Inject mixin methods (e.g., wxTextEntry methods into wxTextCtrl).
    // mixin_map: consumer class → list of mixin class names.
    //
    // A consumer normally also inherits a same-named member from its parent module, so the
    // precedence must be own members > mixin members > inherited members.  The copy test is
    // therefore `rawget(M, _k)` and not `M[_k]`: indexing follows the metatable's __index into
    // the parent module, so `M[_k] == nil` reports the *inherited* overload as present and
    // silently drops the mixin's — that is how wxWindow's 1-argument SetClientObject shadowed
    // wxItemContainer's 2-argument one on wxChoice/wxComboBox/wxBitmapComboBox/wxListBox, and
    // how wxTextEntry members go missing on a consumer whose ancestor declares the same name.
    // Own members are emitted after this block and assign M[_k], so they still win; rawget
    // also keeps the first declared mixin authoritative when two mixins define one name.
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_it =
        ffi_data.mixin_map.find(class_info.name);
    if (mixin_it != ffi_data.mixin_map.end())
    {
        for (const auto& mixin_name: mixin_it->second)
        {
            // A skipped mixin emits no module either, so requiring it would break the load.
            if (wrapped_classes.contains(mixin_name) && !kSkipClass.contains(mixin_name))
            {
                const std::string mixin_file = LuaClassFileName(mixin_name);
                const std::string mixin_module = mixin_file.substr(0, mixin_file.size() - 4);
                const std::string local_var = "_mixin_" + mixin_name;
                output << "local " << local_var << " = require(\"" << mixin_module << "\")\n";
                output
                    << "-- rawget, not M[_k]: a mixin member outranks one reachable only through\n";
                output << "-- the parent chain.  Members defined below still outrank the mixin.\n";
                output << "for _k, _v in pairs(" << local_var
                       << ") do if rawget(M, _k) == nil then M[_k] = _v end end\n";
            }
        }
        output << "\n";
    }

    // Ptr accessor
    output << "--- Get the underlying C pointer.\n";
    output << "function M:Ptr() return self._ptr end\n";
    output << "\n";

    // ---------- Constructors ----------
    // A second function resolving to the same Lua member name would overwrite the first at load
    // time, so only the first is emitted.
    std::unordered_set<std::string> emitted_members;
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (!func.is_constructor || func.has_self)
        {
            continue;  // Only true constructors (no self param)
        }
        if (!emitted_members.insert(func.method_name).second)
        {
            continue;  // A later overload would overwrite this member at load time
        }

        // Build idiomatic param list.
        std::vector<std::vector<LuaIdiomParam>> param_groups;
        for (const auto& param: func.params)
        {
            if (param.macro_name == "TSelf")
            {
                continue;
            }
            std::vector<LuaIdiomParam> group = ConvertToLuaIdiomParams(param, true);
            param_groups.push_back(std::move(group));
        }

        // Constructor function name: "Create" -> M.Create, "CreateEmpty" -> M.CreateEmpty
        output << "--- Constructor: " << CFuncName(func) << "\n";
        output << "function M." << func.method_name << "(";
        EmitLuaParamNames(output, param_groups);
        output << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod ctor_record;
            ctor_record.name = func.method_name;
            ctor_record.kind = "function";
            for (const auto& group: param_groups)
            {
                for (const LuaIdiomParam& lua_param: group)
                {
                    ctor_record.params.push_back(lua_param.name);
                }
            }
            ctor_record.ret = class_info.name;
            ctor_record.owned = true;
            ctor_record.anchor = "function M." + func.method_name + "(";
            recorder->AddCtor(class_info.name, std::move(ctor_record));
        }

        EmitLuaPreCalls(output, param_groups);

        // C call.
        const std::string c_call = BuildLuaCCall(func, param_groups, "");
        output << "    local ptr = " << c_call << "\n";

        EmitLuaPostCalls(output, param_groups);

        // Null check and return.
        output << "    if ptr == nil or tonumber(ptr) == 0 then return nil end\n";
        output << "    return setmetatable({ _ptr = ptr }, MT)\n";
        output << "end\n";
        output << "\n";
    }

    // ---------- Methods (non-constructor, non-destructor) ----------
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func))
        {
            continue;
        }
        if (func.is_constructor && !func.has_self)
        {
            continue;  // Already emitted above
        }
        if (func.is_destructor)
        {
            continue;  // Emitted separately below
        }
        if (!emitted_members.insert(func.method_name).second)
        {
            continue;  // A later overload would overwrite this member at load time
        }

        const bool is_void = IsVoidReturn(func.return_type);
        const bool is_static = IsStaticClassFunction(func, class_info, /*member_of_class=*/true);

        // Build idiomatic param list.  A non-static method always takes the receiver as
        // parameter 0 (TSelf, a TClass(own class) pseudo-self, or an explicit void* pObject /
        // void* self), so that parameter is skipped unconditionally.  A static method has no
        // receiver, so every parameter is a real argument.
        std::vector<std::vector<LuaIdiomParam>> param_groups;
        for (size_t pi = 0; pi < func.params.size(); ++pi)
        {
            if (!is_static && pi == 0)
            {
                continue;  // Receiver: forwarded to the C call as self._ptr
            }
            param_groups.push_back(ConvertToLuaIdiomParams(func.params[pi], false));
        }
        const bool has_post_calls = HasLuaPostCalls(param_groups);

        // A `<Base>_SetOn<Hook>` alias writes the hook-carrying helper subclass's members, so it
        // must never run against an object this module's Create() built as the plain base.  The
        // capability lives on the helper module instead; publish a documented error below.
        const std::string hook_helper = HookHelperClassNameFor(ffi_data, class_info, func);
        if (!hook_helper.empty())
        {
            const std::string helper_module = LuaClassModuleName(hook_helper);
            output << "--- " << func.method_name << " is a hook setter of the " << hook_helper
                   << " subclass, not of the plain " << class_info.name
                   << " this module creates.\n";
            output << "--- The C " << CFuncName(func) << " export casts its receiver to "
                   << hook_helper << "\n";
            output << "--- and writes members past the end of a plain " << class_info.name
                   << " allocation, so calling it here corrupts the heap.\n";
            output << "--- Create the hook-carrying object and set the callback on that:\n";
            output << "---     local obj = require(\"" << helper_module << "\").Create(nil)\n";
            output << "---     obj:" << func.method_name << "(fn)\n";
        }

        output << (is_static ? "function M." : "function M:") << func.method_name << "(";
        EmitLuaParamNames(output, param_groups);
        output << ")\n";
        if (recorder != nullptr)
        {
            SurfaceMethod record;
            record.name = func.method_name;
            for (const auto& group: param_groups)
            {
                for (const LuaIdiomParam& lua_param: group)
                {
                    record.params.push_back(lua_param.name);
                }
            }
            record.ret = LuaSurfaceReturnType(func, wrapped_classes);
            record.is_static = is_static;
            record.anchor =
                std::string(is_static ? "function M." : "function M:") + func.method_name + "(";
            recorder->AddMethod(class_info.name, std::move(record));
        }

        if (!hook_helper.empty())
        {
            const std::string helper_module = LuaClassModuleName(hook_helper);
            output << "    error(\"" << func.method_name
                   << " is only available on the hook-carrying " << hook_helper
                   << "; create it with require(\\\"" << helper_module << "\\\").Create(nil)\")\n";
            output << "end\n";
            output << "\n";
            continue;
        }

        EmitLuaPreCalls(output, param_groups);

        // Build the C call expression. A receiver-less class function is static in
        // wxWidgets, so it forwards no object pointer.
        const std::string c_call = BuildLuaCCall(func, param_groups, is_static ? "" : "self._ptr");

        // Emit call and return.
        if (is_void)
        {
            output << "    " << c_call << "\n";
            EmitLuaPostCalls(output, param_groups);
        }
        else if (has_post_calls)
        {
            // Capture result, cleanup, then return.
            output << "    local _result = " << LuaWrappedReturnExpr(func, c_call, wrapped_classes)
                   << "\n";
            EmitLuaPostCalls(output, param_groups);
            output << "    return _result\n";
        }
        else
        {
            output << "    return " << LuaWrappedReturnExpr(func, c_call, wrapped_classes) << "\n";
        }

        output << "end\n";
        output << "\n";
    }

    // ---------- Destructor ----------
    for (const auto& func: class_info.methods)
    {
        if (!IsValidFunction(func) || !func.is_destructor)
        {
            continue;
        }

        // Check if this is a true destructor (no non-self params) or a list-item
        // delete (e.g., wxChoice_Delete(self, int index)).  The same receiver rule as the
        // method loop decides whether parameter 0 is a receiver at all — a static class
        // function (wxVariantVector_Delete(void* vec)) has none.
        const bool is_static = IsStaticClassFunction(func, class_info, /*member_of_class=*/true);
        bool has_non_self_params = false;
        for (size_t pi = 0; pi < func.params.size(); ++pi)
        {
            if (!is_static && pi == 0)
            {
                continue;  // Receiver, not an argument
            }
            has_non_self_params = true;
        }

        if (has_non_self_params)
        {
            // Not a true destructor — emit as a regular method, with the same pre/post calls and
            // surface record the method loop emits.
            if (!emitted_members.insert(func.method_name).second)
            {
                continue;  // A later overload would overwrite this member at load time
            }
            std::vector<std::vector<LuaIdiomParam>> param_groups;
            for (size_t pi = 0; pi < func.params.size(); ++pi)
            {
                if (!is_static && pi == 0)
                {
                    continue;  // Receiver: forwarded to the C call as self._ptr
                }
                param_groups.push_back(ConvertToLuaIdiomParams(func.params[pi], false));
            }
            const bool has_post_calls = HasLuaPostCalls(param_groups);

            output << (is_static ? "function M." : "function M:") << func.method_name << "(";
            EmitLuaParamNames(output, param_groups);
            output << ")\n";
            if (recorder != nullptr)
            {
                SurfaceMethod record;
                record.name = func.method_name;
                for (const auto& group: param_groups)
                {
                    for (const LuaIdiomParam& lua_param: group)
                    {
                        record.params.push_back(lua_param.name);
                    }
                }
                record.ret = LuaSurfaceReturnType(func, wrapped_classes);
                record.is_static = is_static;
                record.anchor =
                    std::string(is_static ? "function M." : "function M:") + func.method_name + "(";
                recorder->AddMethod(class_info.name, std::move(record));
            }

            EmitLuaPreCalls(output, param_groups);

            const std::string c_call =
                BuildLuaCCall(func, param_groups, is_static ? "" : "self._ptr");

            const bool is_void = IsVoidReturn(func.return_type);
            if (is_void)
            {
                output << "    " << c_call << "\n";
                EmitLuaPostCalls(output, param_groups);
            }
            else if (has_post_calls)
            {
                output << "    local _result = "
                       << LuaWrappedReturnExpr(func, c_call, wrapped_classes) << "\n";
                EmitLuaPostCalls(output, param_groups);
                output << "    return _result\n";
            }
            else
            {
                output << "    return " << LuaWrappedReturnExpr(func, c_call, wrapped_classes)
                       << "\n";
            }
            output << "end\n\n";
        }
        else
        {
            // True destructor: guard against double-delete.
            has_delete = true;
            output << "--- Delete the underlying C++ object.\n";
            output << "function M:Delete()\n";
            output << "    if self._ptr ~= nil and not self._borrowed then\n";
            output << "        C." << CFuncName(func) << "(self._ptr)\n";
            output << "        self._ptr = nil\n";
            output << "    end\n";
            output << "end\n";
            output << "\n";
        }
    }

    if (recorder != nullptr)
    {
        SurfaceClass class_record;
        class_record.name = class_info.name;
        class_record.file = LuaClassFileName(class_info.name);
        class_record.parent = parent_name;
        if (class_info.is_mixin)
        {
            class_record.kind = "mixin";
        }
        if (has_delete)
        {
            class_record.dispose = "Delete";
            SurfaceMethod delete_record;
            delete_record.name = "Delete";
            delete_record.ret = "nil";
            delete_record.anchor = "function M:Delete()";
            recorder->AddMethod(class_info.name, std::move(delete_record));
        }
        const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixin_iter =
            ffi_data.mixin_map.find(class_info.name);
        if (mixin_iter != ffi_data.mixin_map.end())
        {
            class_record.mixins = mixin_iter->second;
        }
        recorder->AddClass(std::move(class_record));
    }

    output << "return M\n";
}

void LuaJITEmitter::GenerateIdiomaticClasses(const ParsedFFI& ffi_data, const fs::path& out_dir,
                                             SurfaceRecorder* recorder)
{
    // Master include file.
    const fs::path master_path = out_dir / "kwxffi_idiomatic_gen.lua";
    ConditionalFileWriter master(master_path);
    if (!master.is_open())
    {
        ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + master_path.string());
        return;
    }
    WriteGeneratedHeader(master, "--", false);
    master << "-- Master module for idiomatic LuaJIT wxWidgets wrappers.\n";
    master << "-- Usage: local wx = require(\"kwxffi_idiomatic_gen\")\n";
    master << "--        local btn = wx.wxButton.Create(parent, id, \"OK\", ...)\n";
    master << "--        btn:SetLabel(\"Cancel\")\n";
    master << "\n";
    master << "local M = {}\n";
    master << "\n";

    size_t class_count = 0;
    size_t skipped_count = 0;
    size_t method_count = 0;

    // The shared policy is the single source of truth for which classes get a module. It
    // includes zero-method direct wxEvent subclasses, which still need a wrapper so a caller
    // can downcast an event pointer and reuse the inherited wxEvent accessors.
    const std::unordered_set<std::string> wrapped_classes = CollectWrappedClasses(ffi_data);

    for (const auto& class_decl: ffi_data.classes)
    {
        if (!wrapped_classes.contains(class_decl.name))
        {
            continue;
        }
        if (kSkipClass.contains(class_decl.name))
        {
            ++skipped_count;
            continue;
        }

        const std::string file_name = LuaClassFileName(class_decl.name);
        const fs::path file_path = out_dir / file_name;

        ConditionalFileWriter writer(file_path);
        if (!writer.is_open())
        {
            ReportDiagnostic(DiagnosticSeverity::error, "cannot create " + file_path.string());
            continue;
        }
        ++class_count;

        if (recorder != nullptr)
        {
            recorder->BeginFile(file_name);
        }
        EmitIdiomaticClassFile(writer, class_decl, ffi_data, recorder);
        if (recorder != nullptr)
        {
            recorder->EndFile(writer.str());
        }

        for (const auto& func: class_decl.methods)
        {
            if (IsValidFunction(func))
            {
                ++method_count;
            }
        }

        // require module name = filename without .lua extension
        const std::string module_name = file_name.substr(0, file_name.size() - 4);
        master << "M." << class_decl.name << " = require(\"" << module_name << "\")\n";
    }

    // Free functions live in their own module; merge them in without clobbering a class of
    // the same name.
    master << "\n";
    master << "local _freefuncs = require(\"kwxffi_freefuncs_idiomatic_gen\")\n";
    master << "for _k, _v in pairs(_freefuncs) do if M[_k] == nil then M[_k] = _v end end\n";
    master << "\nreturn M\n";

    std::print(stderr, "  kwxffi_idiomatic_gen.lua:    {} classes, {} methods", class_count,
               method_count);
    if (skipped_count > 0)
    {
        std::print(stderr, " ({} skipped)", skipped_count);
    }
    std::println(stderr, "");
}

// -------------------------------------------------------------------------
// UI descriptor (emit-ui / check-ui)
// -------------------------------------------------------------------------

// The Lua shape of one descriptor argument.  Nothing validates this string — it only tells a
// consumer what to pass — so it is derived from the FFI macro rather than from a type map.
static std::string LuaUiParamType(const Param& param)
{
    if (param.macro_name == "TSelf")
    {
        return "self";
    }
    if (param.macro_name == "TClass" || param.macro_name == "TClassRef")
    {
        if (param.macro_arg == "wxString")
        {
            return "string";
        }
        return param.macro_arg.empty() ? "cdata" : param.macro_arg;
    }
    if (param.raw_type == "TString" || param.macro_name == "TString" ||
        param.raw_type == "TStringVoid")
    {
        return "string";
    }
    if (param.macro_name == "TBool" || param.raw_type == "TBool")
    {
        return "boolean";
    }
    if (param.raw_type.contains('*'))
    {
        return "cdata";
    }
    return "int";
}

// Every idiomatic module publishes `function M:Ptr()`.  EmitIdiomaticClassFile() writes that
// accessor literally, from no model declaration, so no helper can supply the name.
static UiCallable LuaUiPtrCallable()
{
    UiCallable callable;
    callable.symbol = "Ptr";
    callable.idiom = "method-on-self";
    return callable;
}

static UiCallable LuaUiUnsupportedCallable()
{
    UiCallable callable;
    callable.idiom = "unsupported";
    callable.reason = "no_method";
    return callable;
}

// The argument list the emitter writes for a constructor: every parameter except a TSelf
// receiver, each expanded by the same ConvertToLuaIdiomParams() the emitter calls.
static std::vector<UiParam> LuaUiCtorParams(const FunctionDecl& func)
{
    std::vector<UiParam> params;
    for (const Param& param: func.params)
    {
        if (param.macro_name == "TSelf")
        {
            continue;
        }
        for (const LuaIdiomParam& idiom_param:
             ConvertToLuaIdiomParams(param, /*in_constructor=*/true))
        {
            params.push_back(UiParam { .name = idiom_param.name, .type = LuaUiParamType(param) });
        }
    }
    return params;
}

// The argument list the emitter writes for a colon method: parameter 0 of a non-static method is
// the receiver it forwards as self._ptr, so it is not part of the descriptor's params.
static std::vector<UiParam> LuaUiMethodParams(const FunctionDecl& func,
                                              const ClassInfo& owning_class)
{
    const bool is_static = IsStaticClassFunction(func, owning_class, /*member_of_class=*/true);
    std::vector<UiParam> params;
    for (size_t index = 0; index < func.params.size(); ++index)
    {
        if (!is_static && index == 0)
        {
            continue;  // Receiver
        }
        for (const LuaIdiomParam& idiom_param: ConvertToLuaIdiomParams(func.params[index], false))
        {
            params.push_back(
                UiParam { .name = idiom_param.name, .type = LuaUiParamType(func.params[index]) });
        }
    }
    return params;
}

static UiCallable LuaUiMethodCallable(const ParsedFFI& ffi_data, const ClassInfo& consumer_class,
                                      const FunctionDecl& func)
{
    UiCallable callable;
    callable.symbol = LuaEmittedMemberName(func);

    // A constructor is published as `function M.<name>(...)` and called with a dot, so every
    // parameter — including one the member form would treat as a receiver — is an argument.
    if (func.is_constructor && !func.has_self)
    {
        callable.params = LuaUiCtorParams(func);
        callable.idiom = "constructor";
        callable.returns = consumer_class.name;
        std::map<std::string, std::string> sentinels;
        for (const UiParam& param: callable.params)
        {
            if (param.name == "parent")
            {
                sentinels.emplace("parent", "nil");
            }
        }
        if (!sentinels.empty())
        {
            callable.sentinels = std::move(sentinels);
        }
        return callable;
    }

    // The emitter classifies static-vs-instance against the class that declares the method, so a
    // mixin method is judged by the mixin exactly as its own module is emitted.
    const ClassInfo* const declaring_class = UiFindClass(ffi_data, func.class_name);
    const ClassInfo& declaring = declaring_class != nullptr ? *declaring_class : consumer_class;
    const bool is_static = IsStaticClassFunction(func, declaring, /*member_of_class=*/true);
    callable.params = LuaUiMethodParams(func, declaring);

    if (is_static)
    {
        callable.idiom = "procedure";  // emitted as `function M.<name>(...)`
    }
    else if (!func.class_name.empty() && func.class_name != consumer_class.name)
    {
        // The method is declared on an ancestor or mixin but invoked on this instance, so it is
        // method-on-self; `owner` records the declaring class.  method-on-parent is reserved for
        // a call on the parent whose result is a child handle (wxStdDialogButtonSizer.ctor).
        callable.idiom = "method-on-self";
        callable.owner = func.class_name;
    }
    else
    {
        callable.idiom = "method-on-self";
    }

    // Only a returned wrapper class is a new handle; a returned wxString becomes a Lua string.
    if (func.return_macro == "TClass" && !func.return_arg.empty() && func.return_arg != "wxString")
    {
        callable.returns = func.return_arg;
    }
    return callable;
}

// Resolve a role from ordered candidate method names, walking the class, its mixins and its
// ancestors — the first emitted declaration wins.
static UiCallable LuaUiRoleCallable(const ParsedFFI& ffi_data, const ClassInfo& class_info,
                                    const std::vector<std::string_view>& method_names)
{
    for (const std::string_view method_name: method_names)
    {
        const FunctionDecl* const func = UiFindMethod(ffi_data, class_info.name, method_name);
        if (func != nullptr)
        {
            return LuaUiMethodCallable(ffi_data, class_info, *func);
        }
    }
    return LuaUiUnsupportedCallable();
}

// The class's own Create() factory — the constructor EmitIdiomaticClassFile() publishes as
// `M.Create(...)`.  A parent's factory is not usable, because the module only emits the class's
// own methods.
static UiCallable LuaUiCtorCallable(const ParsedFFI& ffi_data, const ClassInfo& class_info)
{
    const FunctionDecl* create_decl = nullptr;
    for (const FunctionDecl& func: class_info.methods)
    {
        if (!IsValidFunction(func) || !func.is_constructor || func.has_self)
        {
            continue;
        }
        if (func.method_name == "Create")
        {
            create_decl = &func;
            break;
        }
        if (create_decl == nullptr)
        {
            create_decl = &func;  // any other factory, used only when Create() is absent
        }
    }
    if (create_decl == nullptr)
    {
        return LuaUiUnsupportedCallable();
    }
    return LuaUiMethodCallable(ffi_data, class_info, *create_decl);
}

// A std dialog button sizer is never constructed on its own: it comes from the dialog it belongs
// to, so its ctor is wxDialog's method, not wxStdDialogButtonSizer's own Create().
static UiCallable LuaUiStdButtonSizerCtor(const ParsedFFI& ffi_data)
{
    const FunctionDecl* const func =
        UiFindMethod(ffi_data, "wxDialog", "CreateStdDialogButtonSizer");
    const ClassInfo* const dialog_class = UiFindClass(ffi_data, "wxDialog");
    if (func == nullptr || dialog_class == nullptr)
    {
        return LuaUiUnsupportedCallable();
    }

    UiCallable callable;
    callable.symbol = LuaEmittedMemberName(*func);
    callable.params = LuaUiMethodParams(*func, *dialog_class);
    callable.idiom = "method-on-parent";
    callable.owner = "wxDialog";
    callable.returns = "wxStdDialogButtonSizer";
    return callable;
}

// One role of a required class and the method names that can satisfy it, most preferred first.
struct LuaUiRoleSpec
{
    std::string_view role;
    std::vector<std::string_view> method_names;
};

// Method names that satisfy a role for a class outside UiRequiredClasses().  A container append
// takes the pre-built item (which carries the separator and check kinds itself); a class without
// AppendItem falls back to its own Append.  `append_by_id` is the id form every port proves.
[[nodiscard]] static std::vector<std::string_view> LuaUiOptionalRoleMethods(std::string_view role)
{
    if (role == "append")
    {
        return { "AppendItem", "Append" };
    }
    if (role == "append_by_id")
    {
        return { "AppendById" };
    }
    if (role == "set_value")
    {
        return { "SetValue" };
    }
    return {};
}

// Fill one role, recording an `unsupported` entry when no emitted method satisfies it.
static void LuaUiAddRole(const ParsedFFI& ffi_data, const ClassInfo& class_info,
                         const std::string& role, const std::vector<std::string_view>& method_names,
                         UiClass& ui_class, std::vector<UiUnsupported>& unsupported)
{
    UiCallable callable = LuaUiRoleCallable(ffi_data, class_info, method_names);
    if (callable.symbol.empty())
    {
        unsupported.push_back(
            UiUnsupported { .class_name = class_info.name, .role = role, .reason = "no_method" });
        return;
    }
    ui_class.roles.emplace(role, std::move(callable));
}

// Describe one required class in `classes`, or list it in `unsupported` when it has no usable
// constructor — never both.
static void LuaUiDescribeClass(const ParsedFFI& ffi_data, std::string_view class_name,
                               std::initializer_list<LuaUiRoleSpec> role_specs,
                               std::initializer_list<std::string_view> constant_names,
                               UiDescriptor& descriptor)
{
    const ClassInfo* const class_info = UiFindClass(ffi_data, class_name);
    if (class_info == nullptr)
    {
        descriptor.unsupported.push_back(UiUnsupported {
            .class_name = std::string(class_name), .role = "", .reason = "no_method" });
        return;
    }

    UiClass ui_class;
    ui_class.ctor = LuaUiCtorCallable(ffi_data, *class_info);
    if (ui_class.ctor.symbol.empty())
    {
        descriptor.unsupported.push_back(
            UiUnsupported { .class_name = class_info->name, .role = "", .reason = "no_method" });
        return;
    }

    ui_class.type = class_info->name;
    ui_class.idiom = "constructor";

    for (const LuaUiRoleSpec& spec: role_specs)
    {
        if (spec.role == "ptr")
        {
            ui_class.roles.emplace(std::string(spec.role), LuaUiPtrCallable());
            continue;
        }
        LuaUiAddRole(ffi_data, *class_info, std::string(spec.role), spec.method_names, ui_class,
                     descriptor.unsupported);
    }

    for (const std::string_view constant_name: constant_names)
    {
        ui_class.constants.emplace(std::string(constant_name),
                                   "require(\"kwxffi_constants_gen\")." +
                                       std::string(constant_name));
    }

    descriptor.classes.emplace(class_info->name, std::move(ui_class));
}

// -------------------------------------------------------------------------
// LuaJITEmitter::BuildUiDescriptor
// -------------------------------------------------------------------------

UiDescriptor LuaJITEmitter::BuildUiDescriptor(const ParsedFFI& parsed_ffi) const
{
    // VerifyUiDescriptor has no model parameter and emit-ui calls the two methods back to back on
    // the same emitter, so the model is kept here for the verification pass to regenerate from.
    m_ui_model = parsed_ffi;

    UiDescriptor descriptor;

    descriptor.naming = {
        { "class_type",
          "Lua module table wx.<ClassName> (e.g. wx.wxFrame) - a metatable-backed wrapper table "
          "holding the raw pointer in _ptr" },
        { "constructor",
          "Dotted module function: wx.wxFrame.Create(parent, id, text, left, top, width, height, "
          "style)" },
        { "method",
          "Colon method on the wrapper handle: handle:Method(...).  A receiverless (static) class "
          "function uses a dot: M.Name(...)" },
        { "constant", "Name resolved lazily from require(\"kwxffi_constants_gen\"), e.g. ID_ANY, "
                      "DEFAULT_FRAME_STYLE" },
        { "module",
          "kwxffi_idiomatic_gen, which re-exports each per-class <classname>_gen.lua module and "
          "kwxffi_freefuncs_idiomatic_gen" },
        { "event_bind",
          "Bind lives on the wxEvtHandler module (wxevthandler_gen.lua) and is inherited by every "
          "window: M:Bind(first, last, type, closure).  The id form passes the id as both first "
          "and last" },
    };

    LuaUiDescribeClass(parsed_ffi, "wxFrame",
                       {
                           { .role = "show", .method_names = { "Show" } },
                           { .role = "hide", .method_names = { "Hide" } },
                           { .role = "set_title", .method_names = { "SetTitle" } },
                           { .role = "set_size", .method_names = { "SetSize" } },
                           { .role = "set_min_size", .method_names = { "SetMinSize" } },
                           { .role = "center", .method_names = { "Center", "Centre" } },
                           { .role = "set_sizer", .method_names = { "SetSizer" } },
                           { .role = "set_font", .method_names = { "SetFont" } },
                           { .role = "set_icon", .method_names = { "SetIcon" } },
                           { .role = "create_statusbar", .method_names = { "CreateStatusBar" } },
                           { .role = "set_menubar", .method_names = { "SetMenuBar" } },
                           { .role = "bind", .method_names = { "Bind" } },
                           { .role = "bind_id", .method_names = { "Bind" } },
                           { .role = "destroy", .method_names = { "Destroy" } },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "ID_ANY", "DEFAULT_FRAME_STYLE" }, descriptor);

    LuaUiDescribeClass(parsed_ffi, "wxDialog",
                       {
                           { .role = "show", .method_names = { "Show" } },
                           { .role = "hide", .method_names = { "Hide" } },
                           { .role = "set_title", .method_names = { "SetTitle" } },
                           { .role = "set_size", .method_names = { "SetSize" } },
                           { .role = "set_min_size", .method_names = { "SetMinSize" } },
                           { .role = "center", .method_names = { "Center", "Centre" } },
                           { .role = "set_sizer", .method_names = { "SetSizer" } },
                           { .role = "set_font", .method_names = { "SetFont" } },
                           { .role = "set_icon", .method_names = { "SetIcon" } },
                           { .role = "show_modal", .method_names = { "ShowModal" } },
                           { .role = "end_modal", .method_names = { "EndModal" } },
                           { .role = "set_escape_id", .method_names = { "SetEscapeId" } },
                           { .role = "set_affirmative_id", .method_names = { "SetAffirmativeId" } },
                           { .role = "bind", .method_names = { "Bind" } },
                           { .role = "bind_id", .method_names = { "Bind" } },
                           { .role = "destroy", .method_names = { "Destroy" } },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "ID_ANY" }, descriptor);

    LuaUiDescribeClass(parsed_ffi, "wxTextCtrl",
                       {
                           { .role = "show", .method_names = { "Show" } },
                           { .role = "hide", .method_names = { "Hide" } },
                           { .role = "set_value", .method_names = { "SetValue" } },
                           { .role = "set_label", .method_names = { "SetLabel" } },
                           { .role = "set_size", .method_names = { "SetSize" } },
                           { .role = "set_min_size", .method_names = { "SetMinSize" } },
                           { .role = "set_font", .method_names = { "SetFont" } },
                           { .role = "set_size_hints", .method_names = { "SetSizeHints" } },
                           { .role = "bind", .method_names = { "Bind" } },
                           { .role = "bind_id", .method_names = { "Bind" } },
                           { .role = "destroy", .method_names = { "Destroy" } },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "ID_ANY" }, descriptor);

    LuaUiDescribeClass(parsed_ffi, "wxBoxSizer",
                       {
                           { .role = "add_window", .method_names = { "AddWindow" } },
                           { .role = "add_sizer", .method_names = { "AddSizer" } },
                           { .role = "add_spacer", .method_names = { "AddSpacer" } },
                           { .role = "destroy", .method_names = {} },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "VERTICAL", "HORIZONTAL" }, descriptor);

    LuaUiDescribeClass(parsed_ffi, "wxStaticBitmap",
                       {
                           { .role = "set_bitmap", .method_names = { "SetBitmap" } },
                           { .role = "set_size", .method_names = { "SetSize" } },
                           { .role = "set_min_size", .method_names = { "SetMinSize" } },
                           { .role = "show", .method_names = { "Show" } },
                           { .role = "hide", .method_names = { "Hide" } },
                           { .role = "destroy", .method_names = { "Destroy" } },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "ID_ANY" }, descriptor);

    LuaUiDescribeClass(parsed_ffi, "wxStdDialogButtonSizer",
                       {
                           { .role = "add_button", .method_names = { "AddButton" } },
                           { .role = "realize", .method_names = { "Realize" } },
                           { .role = "add_window", .method_names = { "AddWindow" } },
                           { .role = "destroy", .method_names = {} },
                           { .role = "ptr", .method_names = {} },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       {}, descriptor);

    const std::map<std::string, UiClass>::iterator std_button_iter =
        descriptor.classes.find("wxStdDialogButtonSizer");
    if (std_button_iter != descriptor.classes.end())
    {
        UiCallable sizer_ctor = LuaUiStdButtonSizerCtor(parsed_ffi);
        if (sizer_ctor.symbol.empty())
        {
            // Without the dialog factory the class cannot be built at all, so it moves to
            // unsupported as a whole rather than staying in classes without a constructor.
            descriptor.unsupported.push_back(UiUnsupported {
                .class_name = "wxStdDialogButtonSizer", .role = "", .reason = "no_method" });
            descriptor.classes.erase(std_button_iter);
        }
        else
        {
            std_button_iter->second.ctor = std::move(sizer_ctor);
            std_button_iter->second.idiom = "method-on-parent";
        }
    }

    LuaUiDescribeClass(parsed_ffi, "wxSizerFlags",
                       {
                           { .role = "proportion", .method_names = { "Proportion" } },
                           { .role = "expand", .method_names = { "Expand" } },
                           { .role = "border", .method_names = { "Border" } },
                           { .role = "left", .method_names = { "Left" } },
                           { .role = "right", .method_names = { "Right" } },
                           { .role = "top", .method_names = { "Top" } },
                           { .role = "bottom", .method_names = { "Bottom" } },
                           { .role = "align_h", .method_names = { "CenterHorizontal", "Align" } },
                           { .role = "align_v", .method_names = { "CenterVertical", "Align" } },
                           { .role = "delete", .method_names = { "Delete" } },
                       },
                       { "EXPAND", "ALL", "ALIGN_CENTER", "ALIGN_LEFT", "ALIGN_RIGHT", "ALIGN_TOP",
                         "ALIGN_BOTTOM" },
                       descriptor);

    // Every other class the selection names gets a constructor-only entry, and the classes this
    // backend cannot express are recorded in `unsupported` rather than silently omitted, so a
    // consumer can tell "not modelled" from "model has no such class".  For `--classes form` the
    // resolved list is exactly the required classes, all handled above, so this loop is a no-op.
    std::vector<std::string> missing;
    const std::vector<std::string> selected_classes =
        UiResolveClassSelection(parsed_ffi, ui_class_selection_, missing);

    const CoverageInfo coverage = Coverage(parsed_ffi);
    const std::unordered_set<std::string> wrapped(coverage.wrapped_classes.begin(),
                                                  coverage.wrapped_classes.end());
    for (const std::string& class_name: selected_classes)
    {
        if (UiIsRequiredClass(class_name) || descriptor.classes.contains(class_name))
        {
            continue;  // owned by the explicit work above
        }
        const ClassInfo* const class_info = UiFindClass(parsed_ffi, class_name);
        if (class_info == nullptr)
        {
            continue;
        }
        // A class outside `wrapped` has no generated module at all (hand-maintained, skipped or
        // consumer-provided), so a constructor naming it would point at a wrapper that is never
        // generated.
        if (!wrapped.contains(class_name))
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = "", .reason = "not_supported" });
            continue;
        }
        if (UiFindCanonicalConstructor(parsed_ffi, class_name) == nullptr)
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = "", .reason = "no_method" });
            continue;
        }

        // Same spelling as LuaUiDescribeClass: `type` is the model's class name and
        // LuaUiCtorCallable() names the constructor, so the descriptor's symbol is exactly the one
        // the generated Lua module defines — emit-ui --verify depends on that.
        UiClass ui_class;
        ui_class.type = class_info->name;
        ui_class.ctor = LuaUiCtorCallable(parsed_ffi, *class_info);
        if (ui_class.type.empty() || ui_class.ctor.symbol.empty())
        {
            descriptor.unsupported.push_back(
                UiUnsupported { .class_name = class_name, .role = "ctor", .reason = "no_naming" });
            continue;
        }
        ui_class.idiom = "constructor";
        ui_class.ctor.idiom = "constructor";
        ui_class.ctor.returns = class_name;
        // A class with a role contract outside UiRequiredClasses() (the menu tree) publishes that
        // role here; every other generic class keeps its constructor-only entry.
        for (const std::string_view optional_role_view: UiRequiredRolesForClass(class_name))
        {
            const std::string role(optional_role_view);
            if (role == "ctor")
            {
                continue;
            }
            const std::vector<std::string_view> method_names = LuaUiOptionalRoleMethods(role);
            UiCallable callable = method_names.empty() ?
                                      LuaUiUnsupportedCallable() :
                                      LuaUiRoleCallable(parsed_ffi, *class_info, method_names);
            if (callable.symbol.empty())
            {
                descriptor.unsupported.push_back(UiUnsupported {
                    .class_name = class_name, .role = role, .reason = "no_method" });
                continue;
            }
            ui_class.roles[role] = std::move(callable);
        }
        descriptor.classes.emplace(class_name, std::move(ui_class));
    }

    // Every global block is filled with a reason-carrying placeholder first, so a class missing
    // from the model leaves a valid descriptor rather than a symbol-less callable.
    descriptor.sizers.wx_box_sizer.ctor = LuaUiUnsupportedCallable();
    descriptor.sizers.wx_box_sizer.add_window = LuaUiUnsupportedCallable();
    descriptor.sizers.wx_box_sizer.add_sizer = LuaUiUnsupportedCallable();
    descriptor.sizers.wx_box_sizer.add_spacer = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.ctor = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.proportion = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.expand = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.border = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.left = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.right = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.top = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.bottom = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.align_h = LuaUiUnsupportedCallable();
    descriptor.sizers.flags.align_v = LuaUiUnsupportedCallable();
    descriptor.events.bind = LuaUiUnsupportedCallable();
    descriptor.events.bind_id = LuaUiUnsupportedCallable();
    descriptor.bitmap.from_base64 = LuaUiUnsupportedCallable();
    descriptor.bitmap.get_bitmap = LuaUiUnsupportedCallable();
    descriptor.bitmap.delete_fn = LuaUiUnsupportedCallable();
    descriptor.font.create = LuaUiUnsupportedCallable();
    descriptor.font.delete_fn = LuaUiUnsupportedCallable();
    descriptor.std_buttons.create = LuaUiUnsupportedCallable();
    descriptor.std_buttons.add_button = LuaUiUnsupportedCallable();
    descriptor.std_buttons.realize = LuaUiUnsupportedCallable();

    const ClassInfo* const box_sizer = UiFindClass(parsed_ffi, "wxBoxSizer");
    if (box_sizer != nullptr)
    {
        UiSizerOps& sizer_ops = descriptor.sizers.wx_box_sizer;
        sizer_ops.ctor = LuaUiCtorCallable(parsed_ffi, *box_sizer);
        sizer_ops.add_window = LuaUiRoleCallable(parsed_ffi, *box_sizer, { "AddWindow" });
        sizer_ops.add_sizer = LuaUiRoleCallable(parsed_ffi, *box_sizer, { "AddSizer" });
        sizer_ops.add_spacer = LuaUiRoleCallable(parsed_ffi, *box_sizer, { "AddSpacer" });
    }

    const ClassInfo* const sizer_flags = UiFindClass(parsed_ffi, "wxSizerFlags");
    if (sizer_flags != nullptr)
    {
        UiFlags& flags = descriptor.sizers.flags;
        flags.ctor = LuaUiCtorCallable(parsed_ffi, *sizer_flags);
        flags.proportion = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Proportion" });
        flags.expand = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Expand" });
        flags.border = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Border" });
        flags.left = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Left" });
        flags.right = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Right" });
        flags.top = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Top" });
        flags.bottom = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "Bottom" });
        flags.align_h =
            LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "CenterHorizontal", "Align" });
        flags.align_v = LuaUiRoleCallable(parsed_ffi, *sizer_flags, { "CenterVertical", "Align" });
    }

    const ClassInfo* const evt_handler = UiFindClass(parsed_ffi, "wxEvtHandler");
    if (evt_handler != nullptr)
    {
        descriptor.events.bind = LuaUiRoleCallable(parsed_ffi, *evt_handler, { "Bind" });
        descriptor.events.bind_id = LuaUiRoleCallable(parsed_ffi, *evt_handler, { "Bind" });
    }
    descriptor.events.handler_type =
        "function(event_ptr) - a Lua closure wrapped in a wxClosure and passed as Bind's closure "
        "argument; event_ptr is the raw wxEvent pointer the handler receives";

    const ClassInfo* const bitmap_class = UiFindClass(parsed_ffi, "wxBitmap");
    if (bitmap_class != nullptr)
    {
        descriptor.bitmap.from_base64 =
            LuaUiRoleCallable(parsed_ffi, *bitmap_class, { "CreateFromBase64" });
        descriptor.bitmap.delete_fn = LuaUiRoleCallable(parsed_ffi, *bitmap_class, { "Delete" });
    }
    const ClassInfo* const bundle_class = UiFindClass(parsed_ffi, "wxBitmapBundle");
    if (bundle_class != nullptr)
    {
        descriptor.bitmap.get_bitmap =
            LuaUiRoleCallable(parsed_ffi, *bundle_class, { "GetBitmap" });
    }

    const ClassInfo* const font_class = UiFindClass(parsed_ffi, "wxFont");
    if (font_class != nullptr)
    {
        descriptor.font.create = LuaUiRoleCallable(parsed_ffi, *font_class, { "Create" });
        descriptor.font.delete_fn = LuaUiRoleCallable(parsed_ffi, *font_class, { "Delete" });
    }

    descriptor.std_buttons.create = LuaUiStdButtonSizerCtor(parsed_ffi);
    if (descriptor.std_buttons.create.symbol.empty())
    {
        descriptor.std_buttons.create = LuaUiUnsupportedCallable();
    }
    const ClassInfo* const std_button_class = UiFindClass(parsed_ffi, "wxStdDialogButtonSizer");
    if (std_button_class != nullptr)
    {
        descriptor.std_buttons.add_button =
            LuaUiRoleCallable(parsed_ffi, *std_button_class, { "AddButton" });
        descriptor.std_buttons.realize =
            LuaUiRoleCallable(parsed_ffi, *std_button_class, { "Realize" });
    }

    // The LuaJIT host executable drives the event loop: src/main.cpp, hand-written and never
    // generated, creates the wxApp and runs it, so no entry is emitted and emit_entry stays
    // false — a recorded decision, not an oversight.  The app module itself is generated
    // (app.lua), and its SetTopWindow wraps the statically linked kwxApp_SetTopWindow host
    // function, taking the wrapper handle (or nil).
    descriptor.app.entry = "kwxffi_idiomatic_gen";
    descriptor.app.entry_signature = "local wx = require(\"kwxffi_idiomatic_gen\")";
    descriptor.app.set_top_window = UiCallable {
        .symbol = "SetTopWindow",
        .params = { UiParam { .name = "window", .type = "table" } },
        .idiom = "method-on-self",
    };
    descriptor.app.emit_entry = false;

    return descriptor;
}

// -------------------------------------------------------------------------
// LuaJITEmitter::VerifyUiDescriptor
// -------------------------------------------------------------------------

// One `function Table:Name(...)` / `function Table.Name(...)` declaration found in the generated
// tree.  The table is usually `M`; app.lua declares its methods on `App`.
struct LuaUiDeclaration
{
    std::string module;  // generated module the declaration was read from
    std::string name;
    size_t arg_count = 0;
};

// Collect every declaration in one generated file.  EmitIdiomaticClassFile() and GenerateAppFile()
// always write a signature on a single line, so a line at a time is sufficient.
static void LuaCollectDeclarations(const fs::path& file_path,
                                   std::vector<LuaUiDeclaration>& declarations)
{
    const std::string module_name = file_path.stem().string();
    std::ifstream input(file_path, std::ios::binary);
    if (!input.is_open())
    {
        return;
    }

    std::string line;
    while (std::getline(input, line))
    {
        const size_t header_pos = line.find("function ");
        if (header_pos == std::string::npos)
        {
            continue;
        }

        // `function M:Name(...)` in a class module, `function App:SetTopWindow(...)` in app.lua:
        // skip the table name and require the ':' or '.' that makes this a method declaration.
        size_t cursor = header_pos + std::string_view("function ").size();
        const size_t table_start = cursor;
        while (cursor < line.size() &&
               (std::isalnum(static_cast<unsigned char>(line[cursor])) != 0 || line[cursor] == '_'))
        {
            ++cursor;
        }
        if (cursor == table_start || cursor >= line.size())
        {
            continue;
        }
        const char separator = line[cursor];
        if (separator != ':' && separator != '.')
        {
            continue;
        }
        ++cursor;

        const size_t name_start = cursor;
        while (cursor < line.size() &&
               (std::isalnum(static_cast<unsigned char>(line[cursor])) != 0 || line[cursor] == '_'))
        {
            ++cursor;
        }
        if (cursor == name_start)
        {
            continue;
        }
        const std::string declaration_name = line.substr(name_start, cursor - name_start);

        while (cursor < line.size() && line[cursor] == ' ')
        {
            ++cursor;
        }
        if (cursor >= line.size() || line[cursor] != '(')
        {
            continue;
        }
        const size_t args_start = cursor + 1;
        const size_t args_end = line.find(')', args_start);
        if (args_end == std::string::npos)
        {
            continue;
        }

        const std::string args = line.substr(args_start, args_end - args_start);
        size_t arg_count = 0;
        bool has_argument = false;
        for (const char argument_char: args)
        {
            if (std::isspace(static_cast<unsigned char>(argument_char)) == 0)
            {
                has_argument = true;
            }
            if (argument_char == ',')
            {
                ++arg_count;
            }
        }
        if (has_argument)
        {
            ++arg_count;
        }

        declarations.push_back(LuaUiDeclaration {
            .module = module_name, .name = declaration_name, .arg_count = arg_count });
    }
}

// Every callable the descriptor declares, labelled the way `--verify` reports it.
static void LuaUiCollectCallables(const UiDescriptor& descriptor,
                                  std::vector<std::pair<std::string, const UiCallable*>>& callables)
{
    for (const auto& [class_name, class_info]: descriptor.classes)
    {
        callables.emplace_back(class_name + ".ctor", &class_info.ctor);
        for (const auto& [role, callable]: class_info.roles)
        {
            callables.emplace_back(class_name + "." + role, &callable);
        }
    }

    const UiSizerOps& sizer_ops = descriptor.sizers.wx_box_sizer;
    callables.emplace_back("sizers.wxBoxSizer.ctor", &sizer_ops.ctor);
    callables.emplace_back("sizers.wxBoxSizer.add_window", &sizer_ops.add_window);
    callables.emplace_back("sizers.wxBoxSizer.add_sizer", &sizer_ops.add_sizer);
    callables.emplace_back("sizers.wxBoxSizer.add_spacer", &sizer_ops.add_spacer);

    const UiFlags& flags = descriptor.sizers.flags;
    callables.emplace_back("sizers.flags.ctor", &flags.ctor);
    callables.emplace_back("sizers.flags.proportion", &flags.proportion);
    callables.emplace_back("sizers.flags.expand", &flags.expand);
    callables.emplace_back("sizers.flags.border", &flags.border);
    callables.emplace_back("sizers.flags.left", &flags.left);
    callables.emplace_back("sizers.flags.right", &flags.right);
    callables.emplace_back("sizers.flags.top", &flags.top);
    callables.emplace_back("sizers.flags.bottom", &flags.bottom);
    callables.emplace_back("sizers.flags.align_h", &flags.align_h);
    callables.emplace_back("sizers.flags.align_v", &flags.align_v);

    callables.emplace_back("events.bind", &descriptor.events.bind);
    callables.emplace_back("events.bind_id", &descriptor.events.bind_id);
    callables.emplace_back("bitmap.from_base64", &descriptor.bitmap.from_base64);
    callables.emplace_back("bitmap.get_bitmap", &descriptor.bitmap.get_bitmap);
    callables.emplace_back("bitmap.delete", &descriptor.bitmap.delete_fn);
    callables.emplace_back("font.create", &descriptor.font.create);
    callables.emplace_back("font.delete", &descriptor.font.delete_fn);
    callables.emplace_back("std_buttons.create", &descriptor.std_buttons.create);
    callables.emplace_back("std_buttons.add_button", &descriptor.std_buttons.add_button);
    callables.emplace_back("std_buttons.realize", &descriptor.std_buttons.realize);
    callables.emplace_back("app.set_top_window", &descriptor.app.set_top_window);
}

// Modules a class callable may be declared in: the class's own module, every module merged into it
// by a mixin, and the module that declares an inherited or mixin method.
[[nodiscard]] static std::vector<std::string> LuaUiOwnerModules(const ParsedFFI& ffi_data,
                                                                const std::string& class_name,
                                                                const UiCallable& callable)
{
    std::vector<std::string> modules;
    modules.push_back(LuaClassModuleName(class_name));
    if (callable.owner.has_value())
    {
        modules.push_back(LuaClassModuleName(*callable.owner));
    }
    const std::unordered_map<std::string, std::vector<std::string>>::const_iterator mixins =
        ffi_data.mixin_map.find(class_name);
    if (mixins != ffi_data.mixin_map.end())
    {
        for (const std::string& mixin_name: mixins->second)
        {
            modules.push_back(LuaClassModuleName(mixin_name));
        }
    }
    return modules;
}

// True when a declaration satisfies the callable.  An empty owner_modules list means the callable
// is not class-scoped, so any module may declare it.
[[nodiscard]] static bool LuaUiDeclarationMatches(const LuaUiDeclaration& declaration,
                                                  const std::vector<std::string>& owner_modules,
                                                  const UiCallable& callable)
{
    if (declaration.name != callable.symbol || declaration.arg_count != callable.params.size())
    {
        return false;
    }
    if (owner_modules.empty())
    {
        return true;
    }
    return std::ranges::find(owner_modules, declaration.module) != owner_modules.end();
}

// Reads the tree `generated_dir` already holds and never modifies a generated file.  The tree is
// rebuilt from the model BuildUiDescriptor() was given, so verification judges real emitted code
// rather than whatever happened to be on disk.  Each declared symbol is verified by locating its
// Lua declaration and comparing the argument count — the implicit colon-method receiver is
// excluded from both sides, so `M:SetTitle(title)` has one argument.
std::vector<std::string> LuaJITEmitter::VerifyUiDescriptor(const UiDescriptor& descriptor,
                                                           const fs::path& generated_dir) const
{
    std::vector<std::string> mismatches;
    if (!m_ui_model.has_value())
    {
        return mismatches;  // BuildUiDescriptor never ran, so there is nothing to regenerate
    }

    GenerateInto(*m_ui_model, generated_dir);

    // The app module is app-surface output, so GenerateInto() never writes it.  It is regenerated
    // here, into the scratch tree emit-ui deletes afterwards, so app.set_top_window is verified
    // against the text the emitter actually produces.
    GenerateAppFile(generated_dir);

    std::vector<std::pair<std::string, const UiCallable*>> callables;
    LuaUiCollectCallables(descriptor, callables);

    std::vector<LuaUiDeclaration> declarations;
    std::error_code iterate_error;
    if (fs::exists(generated_dir))
    {
        for (const auto& entry: fs::recursive_directory_iterator(
                 generated_dir, fs::directory_options::skip_permission_denied, iterate_error))
        {
            std::error_code file_error;
            if (!entry.is_regular_file(file_error) || file_error)
            {
                continue;
            }
            LuaCollectDeclarations(entry.path(), declarations);
        }
    }

    std::vector<std::string> mismatch_lines;
    for (const auto& [label, callable]: callables)
    {
        if (callable->symbol.empty())
        {
            continue;
        }
        // A class callable is verified only against the modules that can declare it: its own
        // module, the mixins it merges, and the module that declares an inherited or mixin method.
        // A non-class callable (sizers, events, app) keeps the pooled match.
        std::vector<std::string> owner_modules;
        const size_t dot_pos = label.find('.');
        if (dot_pos != std::string::npos)
        {
            const std::string label_class = label.substr(0, dot_pos);
            if (descriptor.classes.contains(label_class))
            {
                owner_modules = LuaUiOwnerModules(*m_ui_model, label_class, *callable);
            }
        }
        bool matched = false;
        for (const LuaUiDeclaration& declaration: declarations)
        {
            if (LuaUiDeclarationMatches(declaration, owner_modules, *callable))
            {
                matched = true;
                break;
            }
        }
        if (!matched)
        {
            mismatch_lines.push_back("MISMATCH " + label + " " + callable->symbol);
        }
    }
    return mismatch_lines;
}

// NOLINTEND(readability-magic-string)
