#include <wx/wx.h>

void BuildSizer(wxFrame* frame)
{
    auto* sizer = new wxBoxSizer(wxVERTICAL);
    frame->SetSizer(sizer);
}

void ShowImage(wxFrame* frame)
{
    frame->SetStatusText("brace } { ( , wxButton");
    wxImage image;
    if (image.GetType() != wxBITMAP_TYPE_INVALID)
    {
        frame->SetStatusText("loaded");
    }
}
