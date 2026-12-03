// Gesture events, wxPoint2DDouble and wxMatrix2D.
//
// The event wrappers only read and write the objects wxWidgets creates, so
// there is no Create/Delete pair for the event classes: a handler wraps the
// pointer it receives.  The value types, wxPoint2DDouble and wxMatrix2D, are
// heap objects owned by the caller.
//
// Licensed under Apache 2.0. This file is not subject to copyright.

#include "kwx_wrapper.h"

#include <wx/affinematrix2dbase.h>

extern "C"
{
    // ---- wxGestureEvent ------------------------------------------------------

    EXPORT wxPoint* wxGestureEvent_GetPosition(wxGestureEvent* self)
    {
        return new wxPoint(self->GetPosition());
    }

    EXPORT void wxGestureEvent_SetPosition(wxGestureEvent* self, wxPoint* pos)
    {
        if (pos)
        {
            self->SetPosition(*pos);
        }
    }

    EXPORT int wxGestureEvent_IsGestureStart(wxGestureEvent* self)
    {
        return self->IsGestureStart();
    }

    EXPORT void wxGestureEvent_SetGestureStart(wxGestureEvent* self, bool is_start)
    {
        self->SetGestureStart(is_start);
    }

    EXPORT int wxGestureEvent_IsGestureEnd(wxGestureEvent* self)
    {
        return self->IsGestureEnd();
    }

    EXPORT void wxGestureEvent_SetGestureEnd(wxGestureEvent* self, bool is_end)
    {
        self->SetGestureEnd(is_end);
    }

    // ---- wxPanGestureEvent ---------------------------------------------------

    EXPORT wxPoint* wxPanGestureEvent_GetDelta(wxPanGestureEvent* self)
    {
        return new wxPoint(self->GetDelta());
    }

    EXPORT void wxPanGestureEvent_SetDelta(wxPanGestureEvent* self, wxPoint* delta)
    {
        if (delta)
        {
            self->SetDelta(*delta);
        }
    }

    // ---- wxZoomGestureEvent --------------------------------------------------

    EXPORT double wxZoomGestureEvent_GetZoomFactor(wxZoomGestureEvent* self)
    {
        return self->GetZoomFactor();
    }

    EXPORT void wxZoomGestureEvent_SetZoomFactor(wxZoomGestureEvent* self, double zoom_factor)
    {
        self->SetZoomFactor(zoom_factor);
    }

    // ---- wxRotateGestureEvent ------------------------------------------------

    EXPORT double wxRotateGestureEvent_GetRotationAngle(wxRotateGestureEvent* self)
    {
        return self->GetRotationAngle();
    }

    EXPORT void wxRotateGestureEvent_SetRotationAngle(wxRotateGestureEvent* self,
                                                      double rotation_angle)
    {
        self->SetRotationAngle(rotation_angle);
    }

    // ---- wxPoint2DDouble -----------------------------------------------------

    EXPORT wxPoint2DDouble* wxPoint2DDouble_Create(double x, double y)
    {
        return new wxPoint2DDouble(x, y);
    }

    EXPORT wxPoint2DDouble* wxPoint2DDouble_CreateFromPoint(wxPoint* pt)
    {
        if (!pt)
        {
            return new wxPoint2DDouble();
        }
        return new wxPoint2DDouble(*pt);
    }

    EXPORT void wxPoint2DDouble_Delete(wxPoint2DDouble* self)
    {
        delete self;
    }

    EXPORT double wxPoint2DDouble_GetX(wxPoint2DDouble* self)
    {
        return self->m_x;
    }

    EXPORT double wxPoint2DDouble_GetY(wxPoint2DDouble* self)
    {
        return self->m_y;
    }

    EXPORT void wxPoint2DDouble_SetX(wxPoint2DDouble* self, double x)
    {
        self->m_x = x;
    }

    EXPORT void wxPoint2DDouble_SetY(wxPoint2DDouble* self, double y)
    {
        self->m_y = y;
    }

    EXPORT void wxPoint2DDouble_Add(wxPoint2DDouble* self, double dx, double dy)
    {
        *self += wxPoint2DDouble(dx, dy);
    }

    EXPORT void wxPoint2DDouble_Subtract(wxPoint2DDouble* self, double dx, double dy)
    {
        *self -= wxPoint2DDouble(dx, dy);
    }

    // ---- wxMatrix2D ----------------------------------------------------------

    EXPORT wxMatrix2D* wxMatrix2D_Create(double m11, double m12, double m21, double m22)
    {
        return new wxMatrix2D(m11, m12, m21, m22);
    }

    EXPORT wxMatrix2D* wxMatrix2D_CreateDefault()
    {
        return new wxMatrix2D();
    }

    EXPORT wxMatrix2D* wxMatrix2D_CreateCopy(wxMatrix2D* other)
    {
        if (!other)
        {
            return nullptr;
        }
        return new wxMatrix2D(*other);
    }

    EXPORT void wxMatrix2D_Delete(wxMatrix2D* self)
    {
        delete self;
    }

    EXPORT double wxMatrix2D_GetM11(wxMatrix2D* self)
    {
        return self->m_11;
    }

    EXPORT double wxMatrix2D_GetM12(wxMatrix2D* self)
    {
        return self->m_12;
    }

    EXPORT double wxMatrix2D_GetM21(wxMatrix2D* self)
    {
        return self->m_21;
    }

    EXPORT double wxMatrix2D_GetM22(wxMatrix2D* self)
    {
        return self->m_22;
    }

    EXPORT void wxMatrix2D_SetM11(wxMatrix2D* self, double value)
    {
        self->m_11 = value;
    }

    EXPORT void wxMatrix2D_SetM12(wxMatrix2D* self, double value)
    {
        self->m_12 = value;
    }

    EXPORT void wxMatrix2D_SetM21(wxMatrix2D* self, double value)
    {
        self->m_21 = value;
    }

    EXPORT void wxMatrix2D_SetM22(wxMatrix2D* self, double value)
    {
        self->m_22 = value;
    }
}
