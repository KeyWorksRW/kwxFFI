// Fixture header for tests/checks/checker_self_test.py.
//
// Four guard shapes that the checkers must classify. Nothing in this tree is
// compiled; guard_lint and guard_parity read it as text.

#pragma once

// 1. Platform-guarded declaration with no definition anywhere: guard_lint
//    reports an error, guard_parity a no-definition-found note.
#if defined(__WINDOWS__)
TBool wxFixtureGuardedFn(int flags);
#endif

// 2. Multi-line unguarded declaration whose definition is platform-guarded:
//    guard_lint stays silent and guard_parity reports the mismatch. The
//    declaration is only visible when the scanner joins both physical lines.
TBool wxFixtureMultilineFn(TClass(wxString) first_argument, TClass(wxString) second_argument);

// 3. Matching pair: the declaration and the definition carry the same guard.
//    guard_parity stays silent; guard_lint still reports the declaration,
//    because the generated binding cannot see the guard.
#ifdef __APPLE__
TBool wxFixtureMatchedFn(int flags);
#endif

// 4. Feature guard only: a note for guard_lint, no parity finding, because the
//    generator deliberately exposes the union of feature-gated declarations.
#if wxUSE_GUI
TBool wxFixtureGuiFn(int flags);
#endif

// ---- signature_parity shapes -------------------------------------------------
// These are unguarded, so guard_lint and guard_parity ignore them entirely.

// 5. Matching pair, including a multi-parameter macro: signature_parity stays
//    silent. TRect expands to four scalars on both sides.
void wxFixtureSignatureOk(TSelf(wxFixture) pObject, TRect(x, y, width, height));

// 6. Declaration and definition disagree completely, so no caller is aligned.
//    signature_parity reports signature-mismatch.
TBool wxFixtureSignatureDisjoint(TSelf(wxFixture) pObject, TArrayString(n, p));

// 7. Declared twice, defined once as the second shape: the first declaration's
//    callers are unaligned. signature_parity reports declaration-not-defined as
//    a note, because the shape may be emitted from another translation unit.
void wxFixtureSignatureOverloaded(TSelf(wxFixture) pObject);
void wxFixtureSignatureOverloaded(TSelf(wxFixture) pObject, int flags);

// 8. Declared once but defined twice, with one definition matching nothing.
//    signature_parity reports definition-not-declared as an error.
void wxFixtureSignatureExtraDef(TSelf(wxFixture) pObject, int flags);
