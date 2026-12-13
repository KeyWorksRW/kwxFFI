#pragma once

#include <stddef.h>  // size_t
#include <stdint.h>  // uint8_t, uint32_t, int64_t, intptr_t, uintptr_t
#include <time.h>    // time_t

/* Types: we use standard pre-processor definitions to add more
   type information to the C signatures. These 'types' can be
   either read by other tools to automatically generate a marshaling
   layer for foreign languages, or you can define the macros in such
   a way that they contain more type information while compiling the
   library itself.

   All macros start with "T" to avoid clashes with other libraries.
*/
#undef TClassDef
#undef TClassDefExtend
#undef TChar
#undef TUInt
#undef TUInt8
#undef TUInt16
#undef TInt64
#undef TIntPtr
#undef TUInt32
#undef TUInt64
#undef TBool
#undef TBoolInt
#undef TIntOut
#undef TLongOut
#undef TDoubleOut
#undef TBoolOut
#undef TUIntOut
#undef TSizeTOut
#undef TInt64Out
#undef TIntInOut
#undef TDoubleInOut
#undef TULongInOut
#undef TClass
#undef TClassOwned
#undef TClassOut
#undef TSelf
#undef TClassRef
#undef TClosureFun
#undef TString
#undef TStringVoid
#undef TStringOut
#undef TStringOutVoid
#undef TStringLen
#undef TPoint
#undef TPointLong
#undef TPointOut
#undef TPointOutVoid
#undef TSize
#undef TSizeOut
#undef TSizeOutVoid
#undef TVector
#undef TVectorOut
#undef TVectorOutVoid
#undef TRect
#undef TRectOut
#undef TRectOutVoid
#undef TArrayString
#undef TArrayInt
#undef TArrayIntPtr
#undef TArrayObject
#undef TArrayLen
#undef TArrayIntOut
#undef TArrayIntOutVoid
#undef TArrayIntPtrOut
#undef TArrayIntPtrOutVoid
#undef TArrayStringOut
#undef TArrayStringOutVoid
#undef TArrayObjectOut
#undef TArrayObjectOutVoid
#undef TColorRGB
#undef TBytesIn
#undef TBytesOut
#undef TByteOut
#undef TCharOut
#undef TIntArrayIn
#undef TIntArrayOut
#undef TDoubleArrayOut
#undef TIntIn
#undef TBoolIn
#undef TCookie

/* Class definitions */
#define TClassDef(tp)
#define TClassDefExtend(tp, parent)

/* FFI types — always untyped for C ABI compatibility */
#define TClass(tp)  void*
#define TBool       int
#define TClosureFun void*

/* basic types */
#define TChar char

/* integer which can hold a pointer */
#define TIntPtr intptr_t

/* 64 bit integer */
#define TInt64 int64_t

/* 64 bit unsigned integer */
#define TUInt64 uint64_t

/* unsigned integer */
#define TUInt uint32_t

/* 8 bit unsigned integer */
#define TUInt8 uint8_t

/* 16 bit unsigned integer */
#define TUInt16 uint16_t

/* 32 bit unsigned integer */
#define TUInt32 uint32_t

/* boolean as int */
#define TBoolInt int

/* scalar values passed through a pointer.
   "Out" means the callee only writes the value, so the caller needs no initialization.
   "InOut" means the callee also reads the incoming value, so a binding must not discard
   the caller's initialization (Fortran uses INTENT(INOUT)).  Keeping the pointee type in
   the macro name lets every binding generator map the parameter without reading the
   implementation. */
#define TIntOut      int*
#define TLongOut     long*
#define TDoubleOut   double*
#define TBoolOut     TBool*
#define TUIntOut     unsigned*
#define TSizeTOut    size_t* /* single out size_t; NOT the TSizeOut geometry expansion (int*) */
#define TInt64Out    TInt64* /* single out 64-bit integer */
#define TIntInOut    int*
#define TDoubleInOut double*
#define TULongInOut  unsigned long*

/* Descriptive pointer macros for buffers and arrays.  The macro name carries the intent a
   binding generator cannot recover from a bare C pointer: byte buffer vs single byte, input
   vs output, an array of a known element type, or a pointer whose only purpose is to return
   a value.  Their C expansions keep the ABI identical to the hand-written spellings they
   replace. */

#define TBytesIn        const unsigned char* /* input byte buffer */
#define TBytesOut       unsigned char*       /* output byte buffer */
#define TByteOut        unsigned char*       /* single output byte */
#define TCharOut        TChar*               /* single output character */
#define TIntArrayIn     const int*           /* input int array */
#define TIntArrayOut    int*                 /* output int array */
#define TDoubleArrayOut double*              /* output double array */
#define TIntIn          int*   /* single input int, pointer is retained by the callee */
#define TBoolIn         TBool* /* single input bool as int, pointer is retained */
#define TCookie         void** /* opaque cookie in/out pointer */

/* classes.
   "Ref" is used for classes assigned by reference.
   "Self" is used for the 'this' or 'self' pointer.

   "Owned" is identical to TClass(tp) in the C ABI, but tells a binding generator
   that the returned pointer is owned by the caller. Use it for a non-constructor
   method that hands back a freshly allocated object (Clone(), GetNextEntry(), the
   NewStream()/NewEntry() factories). Without it the generated wrapper treats the
   result as borrowed and its Delete()/Dispose() becomes a no-op, leaking the object.

   "Out" is identical to TClass(tp) in the C ABI, but marks a parameter the CALLEE
   writes through: the caller allocates and owns the object, and reads it back after
   the call. It is the object form of TStringOut / TIntOut. Without it the binding
   builds a temporary from the host string, passes it, and frees it, so the value the
   callee wrote is discarded (the wxSecretStore_Load username and IsOkWithError text
   defects). A TClassOut parameter is therefore never converted from a host value and
   never freed by the generated wrapper.
*/
#define TSelf(tp)       TClass(tp)
#define TClassRef(tp)   TClass(tp)
#define TClassOwned(tp) TClass(tp)
#define TClassOut(tp)   TClass(tp)

/* strings */
#define TString    TChar*
#define TStringOut TChar*
#define TStringLen int

#define TByteData             char*
#define TByteString(d, n)     TByteData *d, int n
#define TByteStringLazy(d, n) TByteData *d, int n
#define TByteStringOut        TByteData
#define TByteStringLazyOut    TByteData
#define TByteStringLen        int

/* structures */
#define TPoint(x, y)         int x, int y
#define TPointOut(x, y)      int *x, int *y
#define TVector(x, y)        int x, int y
#define TVectorOut(x, y)     int *x, int *y
#define TSize(w, h)          int w, int h
#define TSizeOut(w, h)       int *w, int *h
#define TRect(x, y, w, h)    int x, int y, int w, int h
#define TRectOut(x, y, w, h) int *x, int *y, int *w, int *h
#define TColorRGB(r, g, b)   TUInt8 r, TUInt8 g, TUInt8 b

/* arrays */
#define TArrayLen           int
#define TArrayIntOut        intptr_t*
#define TArrayIntPtrOut     intptr_t*
#define TArrayStringOut     TString*
#define TArrayObjectOut(tp) TClass(tp)*

#define TArrayString(n, p)     int n, TString *p
#define TArrayInt(n, p)        int n, int *p
#define TArrayIntPtr(n, p)     int n, intptr_t *p
#define TArrayObject(n, tp, p) int n, TClass(tp) * p

/* "Void" variants — legacy compatibility with ewxw_glue.h */
#define TStringVoid              void*
#define TStringOutVoid           void*
#define TPointOutVoid(x, y)      void *x, void *y
#define TVectorOutVoid(x, y)     void *x, void *y
#define TSizeOutVoid(w, h)       void *w, void *h
#define TRectOutVoid(x, y, w, h) void *x, void *y, void *w, void *h
#define TArrayIntOutVoid         void*
#define TArrayIntPtrOutVoid      void*
#define TArrayStringOutVoid      void*
#define TArrayObjectOutVoid(tp)  void*

/* Define "Long" variants for long declared signatures.
   we only use this for compatibility with the original ewxw_glue.h */
#define TPointLong(x, y)         long x, long y
#define TPointOutLong(x, y)      long *x, long *y
#define TVectorLong(x, y)        long x, long y
#define TVectorOutLong(x, y)     long *x, long *y
#define TSizeLong(w, h)          long w, long h
#define TSizeOutLong(w, h)       long *w, long *h
#define TRectLong(x, y, w, h)    long x, long y, long w, long h
#define TRectOutLong(x, y, w, h) long *x, long *y, long *w, long *h

/* Define "Double" variants for long declared signatures. */
#define TPointDouble(x, y)         double x, double y
#define TPointOutDouble(x, y)      double *x, double *y
#define TVectorDouble(w, h)        double x, double y
#define TVectorOutDouble(w, h)     double *x, double *y
#define TRectDouble(x, y, w, h)    double x, double y, double w, double h
#define TRectOutDouble(x, y, w, h) double *x, double *y, double *w, double *h
#define TSizeDouble(w, h)          double x, double y
#define TSizeOutDouble(w, h)       double *x, double *y
