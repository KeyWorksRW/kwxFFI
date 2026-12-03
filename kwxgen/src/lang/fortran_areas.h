#pragma once

// Area partition of the kwxFFI surface for the Fortran backend.
//
// The Fortran bindings used to live in two monolithic modules (`kwxffi` for every raw C
// declaration, `kwx_types` for the whole type tree). Any FFI change therefore invalidated
// both module files and recompiled every generated class module — 830 of them.
//
// The emitter now writes one raw-interface module and one type module per area, and each
// generated class module imports only the areas it actually references. This header is the
// single authority for that partition: a new class family is classified here and both the
// raw modules and the type tree follow.
//
// Classification is by class name and is deliberately approximate — the partition only
// decides which module file a declaration lands in, never what the declaration says. A name
// that matches no rule falls back to the core area, so a newly wrapped class can never block
// generation.

#include <array>
#include <string>
#include <string_view>

namespace fortran_areas
{
    // Every area the classifier can return. The names are used verbatim as the suffix of the
    // generated module names (`kwxffi_<area>` and `kwx_types_<area>`), so they must stay valid
    // Fortran identifier fragments.
    inline constexpr std::string_view AREA_CORE = "core";
    inline constexpr std::string_view AREA_WINDOW = "window";
    inline constexpr std::string_view AREA_CONTROLS = "controls";
    inline constexpr std::string_view AREA_GDI = "gdi";
    inline constexpr std::string_view AREA_RICHTEXT = "richtext";
    inline constexpr std::string_view AREA_GRID = "grid";
    inline constexpr std::string_view AREA_PROPGRID = "propgrid";
    inline constexpr std::string_view AREA_AUI = "aui";
    inline constexpr std::string_view AREA_HTML = "html";
    inline constexpr std::string_view AREA_DATAVIEW = "dataview";
    inline constexpr std::string_view AREA_RIBBON = "ribbon";
    inline constexpr std::string_view AREA_XML = "xml";
    inline constexpr std::string_view AREA_STC = "stc";
    inline constexpr std::string_view AREA_WEBVIEW = "webview";
    inline constexpr std::string_view AREA_CALENDAR = "calendar";
    inline constexpr std::string_view AREA_MEDIA = "media";

    // The raw interface module for wxString. Every wrapper that converts a Fortran string to a
    // wxString releases the buffer through wxString_Delete, so the symbol lives in its own
    // module: a change there must not invalidate every core class module.
    inline constexpr std::string_view AREA_STRING = "string";

    // The area that owns everything which is not a class member: events, keys, constants and
    // free functions. Keeping them out of `core` means a new constant cannot invalidate the
    // classes that merely share the core area with them.
    inline constexpr std::string_view AREA_GLOBAL = "global";

    // The module that declares the root wrapper type. It is emitted separately from every area
    // because every other type module extends it, so it must stay as small and as stable as
    // possible.
    inline constexpr std::string_view TYPE_BASE_MODULE = "kwx_types_base";

    struct AreaRule
    {
        std::string_view pattern;
        std::string_view area;
    };

    // Ordered rules; the first substring match wins. Order matters:
    //   * Sizer comes first because wxGridBagSizer / wxStdDialogButtonSizer / wxStaticBoxSizer
    //     would otherwise be dragged into the grid, window-dialog or controls area by their
    //     trailing word.
    //   * The named widget libraries come before the generic widget words, so wxDataViewListCtrl
    //     stays in dataview and wxRichTextCtrl in richtext instead of becoming a control.
    //   * Controls come before the GDI primitives, so wxColourPickerCtrl and wxFontPickerCtrl
    //     stay controls while wxColour and wxFont go to gdi.
    //   * The bare "Ctrl" rule is the last control rule: it collects the remaining widgets
    //     (wxAnimationCtrl, wxMediaCtrl, wxHeaderCtrl, …) that no explicit family word names.
    inline constexpr auto AREA_RULES = std::to_array<AreaRule>({
        // The event-handler base belongs to core: every core class (wxApp, wxTimer,
        // wxDocument, wxProcess, …) extends it. It must precede the "Handler" rule below,
        // which sends the GDI image handlers to gdi.
        { "EvtHandler", AREA_CORE },

        // Layout helpers first.
        { "Sizer", AREA_WINDOW },

        // Named widget libraries.
        { "RichText", AREA_RICHTEXT },
        { "Aui", AREA_AUI },
        { "Ribbon", AREA_RIBBON },
        { "Grid", AREA_GRID },
        { "Property", AREA_PROPGRID },
        { "wxPG", AREA_PROPGRID },
        { "PropertyGrid", AREA_PROPGRID },
        { "PropGrid", AREA_PROPGRID },
        { "Html", AREA_HTML },
        { "HTML", AREA_HTML },
        { "DataView", AREA_DATAVIEW },
        { "TreeList", AREA_DATAVIEW },
        { "StyledText", AREA_STC },
        { "WebView", AREA_WEBVIEW },
        { "Calendar", AREA_CALENDAR },
        { "MediaCtrl", AREA_MEDIA },
        { "Xml", AREA_XML },
        { "XRC", AREA_XML },
        { "Xrc", AREA_XML },
        // wxControl is the base of every widget, so leaving it in core would make
        // controls -> core -> window -> core a cycle. It belongs to window — but only after
        // the named widget libraries, so wxHtmlHelpController and wxRibbonControl stay with
        // their own libraries.
        { "Control", AREA_WINDOW },

        // Containers: books, frames, dialogs, menus and the layout plumbing.
        { "BookCtrl", AREA_WINDOW },
        { "Notebook", AREA_WINDOW },
        { "Listbook", AREA_WINDOW },
        { "Toolbook", AREA_WINDOW },
        { "Treebook", AREA_WINDOW },
        { "Choicebook", AREA_WINDOW },
        { "Simplebook", AREA_WINDOW },
        { "WindowDC", AREA_GDI },
        { "Window", AREA_WINDOW },
        { "Frame", AREA_WINDOW },
        { "Dialog", AREA_WINDOW },
        { "Panel", AREA_WINDOW },
        { "Splitter", AREA_WINDOW },
        { "Canvas", AREA_WINDOW },
        { "Splash", AREA_WINDOW },
        { "Menu", AREA_WINDOW },
        { "ToolBar", AREA_WINDOW },
        { "StatusBar", AREA_WINDOW },
        { "TabCtrl", AREA_WINDOW },
        { "Sash", AREA_WINDOW },
        { "Preview", AREA_WINDOW },
        { "Wizard", AREA_WINDOW },
        { "Validator", AREA_WINDOW },
        { "Layout", AREA_WINDOW },
        { "MDI", AREA_WINDOW },
        { "Popup", AREA_WINDOW },
        { "Busy", AREA_WINDOW },
        { "ContextHelpButton", AREA_CONTROLS },
        { "ContextHelp", AREA_WINDOW },
        { "DocManager", AREA_WINDOW },
        { "DocTemplate", AREA_WINDOW },

        // Widgets the user operates.
        { "Button", AREA_CONTROLS },
        { "TextCtrl", AREA_CONTROLS },
        { "ListBox", AREA_CONTROLS },
        { "ListCtrl", AREA_CONTROLS },
        { "ListView", AREA_CONTROLS },
        { "CheckBox", AREA_CONTROLS },
        { "RadioBox", AREA_CONTROLS },
        { "RadioButton", AREA_CONTROLS },
        { "Choice", AREA_CONTROLS },
        { "Slider", AREA_CONTROLS },
        { "SpinCtrl", AREA_CONTROLS },
        { "SpinButton", AREA_CONTROLS },
        { "Gauge", AREA_CONTROLS },
        { "StaticText", AREA_CONTROLS },
        { "StaticBitmap", AREA_CONTROLS },
        { "StaticLine", AREA_CONTROLS },
        { "StaticBox", AREA_CONTROLS },
        { "ScrollBar", AREA_CONTROLS },
        { "TreeCtrl", AREA_CONTROLS },
        { "TreeItem", AREA_CONTROLS },
        { "Picker", AREA_CONTROLS },
        { "SearchCtrl", AREA_CONTROLS },
        { "HeaderCtrl", AREA_CONTROLS },
        { "Collapsible", AREA_CONTROLS },
        { "ActivityIndicator", AREA_CONTROLS },
        { "AnimationCtrl", AREA_CONTROLS },
        { "Hyperlink", AREA_CONTROLS },
        { "InfoBar", AREA_CONTROLS },
        { "Rearrange", AREA_CONTROLS },
        { "NumberEntry", AREA_CONTROLS },
        { "ComboCtrl", AREA_CONTROLS },
        { "ComboBox", AREA_CONTROLS },
        { "OwnerDrawn", AREA_CONTROLS },
        { "ToolTip", AREA_CONTROLS },
        { "Ctrl", AREA_CONTROLS },

        // Device contexts, graphics and the drawing primitives they consume.
        { "Handler", AREA_GDI },
        { "DC", AREA_GDI },
        { "Bitmap", AREA_GDI },
        { "Image", AREA_GDI },
        { "Icon", AREA_GDI },
        { "Colour", AREA_GDI },
        { "Color", AREA_GDI },
        { "Font", AREA_GDI },
        { "Pen", AREA_GDI },
        { "Brush", AREA_GDI },
        { "Cursor", AREA_GDI },
        { "Region", AREA_GDI },
        { "Palette", AREA_GDI },
        { "Printer", AREA_GDI },
        { "Printout", AREA_GDI },
        { "Print", AREA_GDI },
        { "Graphics", AREA_GDI },
        { "GCDC", AREA_GDI },
        { "Overlay", AREA_GDI },
        { "Caret", AREA_GDI },
        { "Mask", AREA_GDI },
        { "Draw", AREA_GDI },
        { "Renderer", AREA_GDI },
        { "Quantize", AREA_GDI },
        { "Matrix", AREA_GDI },
        { "Animation", AREA_GDI },
        { "GDI", AREA_GDI },
        { "SystemAppearance", AREA_GDI },
        { "SystemColour", AREA_GDI },
        { "SystemColor", AREA_GDI },
    });

    // Area that owns the declarations of one class. Unclassified names land in core.
    [[nodiscard]] inline std::string_view FortranAreaForClass(std::string_view class_name)
    {
        // wxString gets its own raw-interface module: `wxString_Delete` is called by almost
        // every wrapper, so keeping it in kwxffi_core would make every core change invalidate
        // every class module that deletes a string.
        if (class_name == "wxString")
        {
            return AREA_STRING;
        }

        for (const AreaRule& rule: AREA_RULES)
        {
            if (class_name.find(rule.pattern) != std::string_view::npos)
            {
                return rule.area;
            }
        }
        return AREA_CORE;
    }

    // Module holding the raw ISO_C_BINDING interfaces of an area: core -> kwxffi_core.
    [[nodiscard]] inline std::string FortranAreaInterfaceModule(std::string_view area)
    {
        return "kwxffi_" + std::string(area);
    }

    // Module holding the wrapper types of an area: core -> kwx_types_core.
    [[nodiscard]] inline std::string FortranAreaTypeModule(std::string_view area)
    {
        return "kwx_types_" + std::string(area);
    }

}  // namespace fortran_areas
