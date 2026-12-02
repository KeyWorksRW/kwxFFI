#pragma once

// Function table a foreign language supplies to wxBitmapBundle_FromImplFactory (declared in
// kwx_residual_misc_extra.h).  A foreign language cannot derive from wxBitmapBundleImpl -- its
// virtuals are C++ -- so kwxFFI builds the implementation and forwards the three virtuals to
// these callbacks.  This header is self-contained: it needs no kwx_types.h macros.
//
// Ownership and lifetime
//   - The table is COPIED by the factory, so it may live on the caller's stack and may be
//     reused or released as soon as the factory returns.
//   - userData belongs to the caller, is passed back unchanged to every callback, and is never
//     read or freed by kwxFFI.
//   - destroy (optional, may be NULL) is called exactly once, from the implementation's
//     destructor, after the last bundle sharing that implementation has been destroyed -- that
//     is the caller's cue to release userData.  It runs on whichever thread releases that last
//     bundle, normally the GUI thread.
//   - Reference counting is wxBitmapBundleImpl's own wxRefCounter and is left untouched:
//     copying a bundle Ref()'s the implementation, destroying the copy UnRef()'s it.  The
//     callbacks must stay valid until destroy has run.
//
// Callback contract.  All three run on the thread that asks the bundle for a bitmap, normally
// the GUI thread; they must not block on it and must not let an exception escape.
//   get_default_size(userData, &width, &height)
//       Size at 100% DPI, in pixels.  Must write a valid, non-zero size.
//   get_preferred_size(userData, scale, &width, &height)
//       Size to use at `scale` (1.0 = 100%, 2.0 = 200%).  Must write a valid size.
//   get_bitmap(userData, width, height)
//       Returns a wxBitmap* of exactly width x height pixels, normally built with the
//       wxBitmap/wxImage/wxMemoryDC exports after rescaling the source image.  The
//       implementation TAKES OWNERSHIP: it copies the bitmap into the one it returns and
//       deletes the object, so the callback must not touch it afterwards.  Returning NULL
//       yields an empty bitmap, which wxWidgets may assert on when it draws it.
//
// Field order is the ABI: get_default_size, get_preferred_size, get_bitmap, destroy.  A
// language that mirrors the table must keep that order and pointer-sized callbacks.

typedef void (*wxBitmapBundleImplGetDefaultSizeFunc)(void* userData, int* outWidth, int* outHeight);
typedef void (*wxBitmapBundleImplGetPreferredSizeFunc)(void* userData, double scale, int* outWidth,
                                                       int* outHeight);
typedef void* (*wxBitmapBundleImplGetBitmapFunc)(void* userData, int width, int height);
typedef void (*wxBitmapBundleImplDestroyFunc)(void* userData);

typedef struct wxBitmapBundleImplCallbacks
{
    wxBitmapBundleImplGetDefaultSizeFunc get_default_size;
    wxBitmapBundleImplGetPreferredSizeFunc get_preferred_size;
    wxBitmapBundleImplGetBitmapFunc get_bitmap;
    // Optional; NULL is allowed.
    wxBitmapBundleImplDestroyFunc destroy;
} wxBitmapBundleImplCallbacks;
