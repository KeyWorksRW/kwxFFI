# Prebuilt kwxFFI bundles

kxFFI publishes prebuilt Release bundles for the two Windows toolchains. A bundle contains
the compiled kwxFFI libraries, `kwxgen`, the wxWidgets static libraries and headers, and a
CMake manifest. A consumer configures with `-DKWXFFI_USE_PREBUILT=<extracted bundle>` to link
those artifacts instead of fetching wxWidgets and compiling ~900 wxWidgets translation units
plus the kwxFFI wrappers.

The publisher is `.github/workflows/publish-binaries.yml`; the consumer-side shim is
`cmake/kwx-prebuilt.cmake`.

## Bundle layout

The archive has this normalized layout at its root (extract it directly, there is no enclosing
top-level directory):

```
include/                         public C headers (kwxgen --headers input)
src/kwx_defs.cpp                 constant definitions (kwxgen --defs input)
bin/Release/kwxgen.exe           binding generator
lib/static/Release/              libkwxFFI.a (win-clang) or kwxFFI.lib (win-msvc)
lib/shared/Release/              kwxFFI.dll and its import library
wx/include/                      wxWidgets headers
wx/lib/<variant>/                wxWidgets static archives and mswu/
kwx-prebuilt-targets.cmake       manifest (KWX_PREBUILT_<target> paths and metadata)
kwx-prebuilt-version.cmake       kwxFFI version and compiler identity
```

- The publisher builds both library types from one configure (`-DKWXFFI_BUILD_BOTH=ON`,
  `--config Release`) and copies the whole `include/`, `src/`, `bin/` and `lib/` directories
  into the bundle. The manifest, not a guessed path, is the contract for every artifact.
- `wx/lib/<variant>/` is `clang_x64_lib` for the `win-clang` lane and `vc_x64_lib` for the
  `win-msvc` lane. It holds the wxWidgets static archives and `mswu/` (the generated
  `setup.h` include directory).
- In the published `kwx-prebuilt-targets.cmake`, every path is rewritten at staging time to
  `${CMAKE_CURRENT_LIST_DIR}/...`, so the extracted bundle is relocatable. The manifest defines
  `KWX_PREBUILT_<target>` for every wxWidgets component and builtin library plus `kwxFFI`,
  `kwxFFI_shared` and `kwxgen`, and records `KWX_PREBUILT_VERSION`,
  `KWX_PREBUILT_COMPILER_ID`, `KWX_PREBUILT_COMPILER_VERSION` and
  `KWX_PREBUILT_WX_LIB_DIR`.

## Release tags and assets

Each lane publishes one rolling prerelease carrying the asset, plus one plain git tag marking
the version. Only the rolling prerelease is a GitHub release; every release this repository
publishes is a prerelease, so none of them is shown as an official "Latest" download (the same
policy as `../kwxFetch`):

| Tag | Kind | Asset |
|---|---|---|
| `kwxffi-win-clang-latest` | rolling prerelease, replaced on every push to `main` | `kwxffi-win-clang-Release.tar.xz` |
| `kwxffi-win-msvc-latest` | rolling prerelease, replaced on every push to `main` | `kwxffi-win-msvc-Release.tar.xz` |
| `kwxffi-win-clang-<version>` | plain git tag, created once, no release | none |
| `kwxffi-win-msvc-<version>` | plain git tag, created once, no release | none |

- `<version>` is `PROJECT_VERSION` from `src/version.h`, formatted `0.2.0.<BUILD_NUM>`.
  `BUILD_NUM` is derived from the configure date (`YY * 1000 + day-of-year`).
- The rolling prerelease is updated with `gh release edit` and `gh release upload --clobber`;
  if it does not exist it is created with `gh release create --prerelease`.
- The immutable `kwxffi-<suffix>-<version>` marker is a plain `git tag` pushed with
  `git push origin refs/tags/<tag>` and carries no release and no asset; an existing tag is left
  untouched. It pins the commit a `-latest` archive was built from, not a downloadable asset.
- The asset URL is
  `https://github.com/KeyWorksRW/kwxFFI/releases/download/kwxffi-<suffix>-latest/kwxffi-<suffix>-Release.tar.xz`.
- The publisher runs on `windows-2025-vs2026` on pushes to `main` touching `CMakeLists.txt`,
  `include/**`, `src/**`, `kwxgen/**`, `cmake/**` or the workflow itself, and on
  `workflow_dispatch`. It packages with `tar.exe -a -c -f` (falling back to `7z a -txz` when
  `tar.exe` cannot write xz) and verifies the archive with `tar.exe -t -f` before publishing.

## Release-body fields

The rolling release carries these lines in its body; a consumer pinning a bundle can assert them:

| Field | Value |
|---|---|
| `version` | `PROJECT_VERSION` (`0.2.0.<BUILD_NUM>`) read from `src/version.h` |
| `commit` | the publishing commit SHA (`github.sha`) |
| `kwxgen` | SHA-256 of `bin/Release/kwxgen.exe` |
| `clang` | first line of `clang --version` (`win-clang` lane only) |
| `compiler` | `<CMAKE_CXX_COMPILER_ID> <CMAKE_CXX_COMPILER_VERSION>` |
| `sha256` | SHA-256 of the `.tar.xz` archive |

## Pinning and the ABI rule

- Bundle artifacts are **Release only**. No Debug wxWidgets libraries are published: the design
  note measured the Debug wx static libraries at 61.7 MB (`win-clang`) and 54.8 MB (`win-msvc`)
  xz against 9.7 MB and 23.8 MB for Release. The shim maps Debug, RelWithDebInfo and
  MinSizeRel requests to the Release archive and prints a `NOTICE` saying so. A consumer that
  builds `--config Debug` gets Release archives, not Debug symbols.
- A bundle is tied to its toolchain lane. The `win-clang` lane is MSYS2 clang64
  (LLVM-MinGW with libc++) and the `win-msvc` lane is Visual Studio 18 2026 (`cl.exe`). An
  archive from one lane will not link into a consumer built by the other, and mixing standard
  libraries is not supported. kwxFFI is compiled as C++23 (`CMAKE_CXX_STANDARD 23`), and
  `include/kwx_wrapper.h` requires wxWidgets 3.3.2 or later built with `wxUSE_UNICODE_UTF8=1`
  (both enforced by `#error`).
- Pin `kwxffi-<suffix>-latest` at a known commit (the `commit` and `sha256` fields in its body)
  and verify the archive's `sha256`; the `kwxffi-<suffix>-<version>` git tag records the commit
  that version was built from. Check the `compiler` (and, on the clang lane, `clang`) field
  against the consumer toolchain.
- Every bundle path is validated at configure time: a missing `kwx-prebuilt-targets.cmake`,
  a manifest without `KWX_PREBUILT_wxbase`, or any listed artifact path that does not exist
  is a `FATAL_ERROR`, not a warning.

## Consumer recipe

Keep the existing kwxFFI source checkout in `FetchContent_Declare` and pass the extracted
bundle directory through the cache variable:

```cmake
set(KWXFFI_USE_PREBUILT "" CACHE PATH "Extracted prebuilt kwxFFI + wxWidgets tree")

FetchContent_Declare(kwxFFI
    SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../kwxFFI
    GIT_TAG origin/main
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(kwxFFI)
```

```sh
cmake -S . -B build -DKWXFFI_USE_PREBUILT=C:/path/to/kwx-prebuilt
```

The sibling checkout stays required because the source tree supplies `include/` (used in the
imported targets' interface include path and by `kwxgen generate --headers`) and
`src/kwx_defs.cpp` (used by `kwxgen generate --defs`). In prebuilt mode kwxFFI's CMakeLists.txt
loads `cmake/kwx-prebuilt.cmake`, which:

- includes the manifest and derives `WX_LIB_DIR` from the directory holding the `wxbase`
  archive;
- sets `wxWidgets_SOURCE_DIR` and `wxWidgets_BUILD_DIR` to `<bundle>/wx` and `WX_LIB_DIR` as
  cache entries;
- creates `kwxFFI` (static imported), `kwxFFI_shared` (shared imported), `kwxgen` (executable
  imported) and one static imported target per wxWidgets component and builtin library, all
  `IMPORTED_GLOBAL`, with Release locations and Debug/RelWithDebInfo/MinSizeRel mapped to
  Release;
- emits one `kwxFFI prebuilt: imported <name>` `NOTICE` per target;
- sets `wxWidgets_LIBRARIES`, `wxWidgets_BUILTIN_LIBS` and the `kwxFFI`/`kwxFFI_shared` link
  interface (including `oleacc uuid` on Windows) and interface include directories;
- skips the wxWidgets fetch, wrapper compilation, `add_subdirectory(kwxgen)`, developer tools,
  tests and manifest generation. `KWXFFI_BUILD_SHARED` and `KWXFFI_BUILD_BOTH` do not create
  targets in prebuilt mode; the imported targets come from the manifest.

### Output-directory overrides are no-ops on imported targets

`set_target_properties(kwxFFI ...)` overrides of `ARCHIVE_OUTPUT_DIRECTORY`,
`LIBRARY_OUTPUT_DIRECTORY`, `RUNTIME_OUTPUT_DIRECTORY` or `OUTPUT_NAME` become no-ops when
`kwxFFI` is an imported target, because it has no build outputs. This affects
`../kwxRust/CMakeLists.txt:23-27`, `../kwxJulia/CMakeLists.txt:110-118` and
`../kwxFortran/CMakeLists.txt:152-156`. A consumer that needs the DLL renamed or copied into
its own output directory (kwxJulia renames it to `kwxJuliaFFI`) must copy the file itself.
