#include <wx/richtext/richtextbuffer.h>
#include <wx/wx.h>

// Earlier handler: this `image` is a rich-text image.
void DrawPrevious(wxFrame* frame)
{
    wxRichTextImage* image = nullptr;
    if (image != nullptr)
    {
        frame->SetStatusText("previous");
    }
}

// Later handler: the local `wxImage image;` must bind the later call.
void DrawCurrent(wxFrame* frame)
{
    wxImage image;
    if (image.GetType() != wxBITMAP_TYPE_INVALID)
    {
        frame->SetStatusText("current");
    }
}
