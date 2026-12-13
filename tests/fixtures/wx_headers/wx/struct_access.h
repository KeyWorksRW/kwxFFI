// Fixture for the wx-header index access-section rule.
//
// A `struct` body starts in the public section and a `class` body starts in the private one.
// Before that rule existed, wxHeaderButtonParams / wxRendererVersion / wxGridSizesInfo --
// structs whose whole surface precedes any `public:` label -- were indexed with zero members,
// which is why the render sample could not construct wxHeaderButtonParams.

#pragma once

struct wxFixtureStruct
{
    wxFixtureStruct()
        : m_alignment(0)
    {
    }

    int GetAlignment() const;

    int m_alignment;

private:
    int m_hidden;
};

class wxFixtureClass
{
    int m_private;
    int GetPrivate() const;

public:
    wxFixtureClass();
    int GetValue() const;
    int m_value;
};

// A struct that repeats an explicit access label must still honour it, so the private tail of
// wxFixtureStructReopened stays out of the public surface.
struct wxFixtureStructReopened
{
    int m_open;

public:
    int GetOpen() const;
};