# kwxLua — `wxBackstage:AddButton` crashed on a nil icon

kwxLua 1.0 reported this as a known gap rather than a port choice:

> **`wxBackstage:AddButton`** dereferences its icon pointer unconditionally — `nil`
> crashes natively, so an empty bundle is passed. This is a kwxFFI wrapper bug, not a
> port choice.

The report was correct, and the scope was wider than the one member.

## The defect

`wxBackstage::AddButton` declares

```cpp
bool AddButton(wxWindowID id, const wxString& label,
               const wxBitmapBundle& icon = wxBitmapBundle{});
```

so the C++ caller may omit `icon`. `surface-gen` emitted

```cpp
return pObject->AddButton(id, *label, *icon) ? 1 : 0;
```

which made every argument mandatory at the C boundary: a binding had to manufacture an
empty `wxBitmapBundle` to call a member the header lets it call with nothing, and passing
NULL dereferenced address 0 and crashed.

The same shape affected thirteen more exports, all generated from headers that default a
class-valued parameter — twelve members in all, fourteen export bodies:

| Export | Defaults in the header |
|---|---|
| `wxBackstage_AddButton` | `icon = wxBitmapBundle{}` |
| `wxBackstageButton_Create` / `_CreateOnExisting` | `icon`, `description` |
| `wxBackstageCallout_Create` / `_CreateOnExisting` | `message` |
| `wxBackstageItemList_AddItem` | `subtitle`, `rightText`, `icon`, `userString` |
| `wxNotificationMessageBase_AddAction` | `label` |
| `wxPenInfo_CreateDefault` | `colour` |
| `wxPowerResourceBlocker_Create` | `reason` |
| `wxSVGAccessibleGroup_Create` | `title`, `desc` |
| `wxThumbBarButton_Create` / `_CreateOnExisting` | `tooltip` |
| `wxWebCredentials_CreateDefault` | `user`, `password` |
| `wxWebSession_New` | `backend` |

## The fix

`surface-gen` was already parsing each parameter's header default
(`CppParam::default_value`); it simply never used it. It now classifies a default that is
a default construction of the parameter's own type — `T{}` or `T()` — and emits

```cpp
pObject->AddButton(id, *label, (icon ? *icon : wxBitmapBundle()))
```

The signature and the export name are unchanged, so no consumer needs to regenerate
anything beyond picking up the new bodies.

Deliberately **not** covered: any other default. `wxColourPickerCtrl` declares
`col = *wxBLACK`, `pos = wxDefaultPosition`, `validator = wxDefaultValidator` and
`name = wxASCII_STR(...)`; substituting `T()` for any of those would pass a *different*
value than the header's default, which is worse than requiring the caller to supply one.
A `nullable` annotation remains the way to say "NULL means something else here".

## What the reproducer proves

**A. Generated bodies.** Each member above carries its null test, and
`wxColourPickerCtrl_Create` still dereferences `*col`, `*validator` and `*name`.

**B. Runtime.** Loads the built shared library, boots a GUI application, then calls the
backstage members with NULL for every defaulted argument — the exact call kwxLua could not
make. Each succeeds, and the substituted values are observable: `GetDescription()` returns
an empty string and `GetItemString()` returns an empty `userString`. Before the fix this
aborted on the first `AddButton` call. Mechanism A needs no library; mechanism B needs no
kwxgen.

## Usage

```
python tests/issue_tests/verify_backstage_defaults/repro.py [--root <repo>] \
                                                         [--kwxgen <exe>] \
                                                         [--library <dll>]
```

Exit codes: `0` fixed, `1` still broken, `77` skipped (neither kwxgen nor a shared
library was found).
