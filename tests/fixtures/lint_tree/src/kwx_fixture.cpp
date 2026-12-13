// Fixture implementation for tests/checks/checker_self_test.py.
//
// The guard shapes mirror tests/fixtures/lint_tree/include/kwx_fixture.h.

#include "kwx_fixture.h"

// 1. wxFixtureGuardedFn is deliberately left undefined.

// 2. Unguarded declaration, guarded definition: guard_parity must report the
//    mismatch. The definition itself spans two lines so the scanner is exercised
//    on both sides of the comparison.
#if defined(__WXMSW__)
EXPORT TBool wxFixtureMultilineFn(TClass(wxString) first_argument, TClass(wxString) second_argument)
{
    wxUnusedVar(first_argument);
    wxUnusedVar(second_argument);
    return false;
}
#endif

// 3. Matching guard: identical to the declaration in the header.
#ifdef __APPLE__
EXPORT TBool wxFixtureMatchedFn(int flags)
{
    wxUnusedVar(flags);
    return false;
}
#endif

// 4. Feature-guarded declaration with an unguarded definition: neither side
//    carries a platform guard, so guard_parity reports nothing.
EXPORT TBool wxFixtureGuiFn(int flags)
{
    wxUnusedVar(flags);
    return false;
}

// ---- signature_parity shapes -------------------------------------------------

// 5. Matching pair: identical slot sequence, including the TRect expansion.
EXPORT void wxFixtureSignatureOk(wxFixture* self, int x, int y, int width, int height)
{
    wxUnusedVar(self);
    wxUnusedVar(x);
    wxUnusedVar(y);
    wxUnusedVar(width);
    wxUnusedVar(height);
}

// 6. Definition disagrees with the declaration: declared (S, S, P) against a
//    defined (S, P). signature_parity reports signature-mismatch.
EXPORT TBool wxFixtureSignatureDisjoint(wxFixture* self, void** items)
{
    wxUnusedVar(self);
    wxUnusedVar(items);
    return false;
}

// 7. Only the second declared shape is defined: the one-argument declaration has
//    no matching definition, which is a note rather than an error.
EXPORT void wxFixtureSignatureOverloaded(wxFixture* self, int flags)
{
    wxUnusedVar(self);
    wxUnusedVar(flags);
}

// 8. An extra definition that matches no declaration. The declared shape is
//    still defined, so the symbol links; the surplus definition's callers
//    compiled against the header shift their arguments, so this is an error.
EXPORT void wxFixtureSignatureExtraDef(wxFixture* self, int flags)
{
    wxUnusedVar(self);
    wxUnusedVar(flags);
}

EXPORT void wxFixtureSignatureExtraDef(wxFixture* self, int flags, int extra)
{
    wxUnusedVar(self);
    wxUnusedVar(flags);
    wxUnusedVar(extra);
}
