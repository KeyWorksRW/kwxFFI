#pragma once

#include "kwx_types.h"

// ---------------------------------------------------------------------------
// XRC resource handlers that wxXmlResource::InitAllHandlers() does NOT register
//
// Handlers for controls living in the optional libraries have to be created by
// the application and passed to wxXmlResource::AddHandler() before the first
// Load().  Without them an <object class="..."> node for such a control is
// reported as an unknown class.
//
// OWNERSHIP: wxXmlResource::AddHandler() takes ownership of the handler and
// deletes it in ClearHandlers() and at shutdown.  Never call Delete() on a
// handler that was passed to AddHandler(); the _Delete export exists only for a
// handler that was created and then never added.
// ---------------------------------------------------------------------------

TClassDefExtend(wxRibbonXmlHandler, wxXmlResourceHandler) TClass(wxRibbonXmlHandler)
    wxRibbonXmlHandler_Create();
void wxRibbonXmlHandler_Delete(TSelf(wxRibbonXmlHandler) pObject);

TClassDefExtend(wxAuiXmlHandler, wxXmlResourceHandler) TClass(wxAuiXmlHandler)
    wxAuiXmlHandler_Create();
void wxAuiXmlHandler_Delete(TSelf(wxAuiXmlHandler) pObject);

TClassDefExtend(wxAuiToolBarXmlHandler, wxXmlResourceHandler) TClass(wxAuiToolBarXmlHandler)
    wxAuiToolBarXmlHandler_Create();
void wxAuiToolBarXmlHandler_Delete(TSelf(wxAuiToolBarXmlHandler) pObject);
