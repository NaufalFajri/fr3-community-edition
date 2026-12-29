/* What Direct3D's headers are written with. */
#ifndef NATIVE_OBJBASE_H
#define NATIVE_OBJBASE_H

#include <windows.h>

#define interface struct
#define STDMETHODCALLTYPE
#define STDMETHOD(method) HRESULT (*method)
#define STDMETHOD_(type, method) type (*method)
#define PURE
#define THIS_ INTERFACE *This,
#define THIS INTERFACE *This
#define DECLARE_INTERFACE(name) typedef struct name { const struct name##Vtbl *lpVtbl; } name; typedef struct name##Vtbl name##Vtbl; struct name##Vtbl
#define DECLARE_INTERFACE_(name, base) DECLARE_INTERFACE(name)
#define DECLARE_INTERFACE_IID_(name, base, id) DECLARE_INTERFACE(name)
#define DEFINE_GUID(name, a, b, c, d, e, f, g, h, i, j, k) extern const GUID name
#define MAKE_HRESULT(severity, facility, code) ((HRESULT)((unsigned)(severity) << 31 | (unsigned)(facility) << 16 | (unsigned)(code)))
#define S_OK 0
#define S_FALSE 1
#define E_FAIL ((HRESULT)0x80004005)
#define E_NOINTERFACE ((HRESULT)0x80004002)
#define E_OUTOFMEMORY ((HRESULT)0x8007000e)
#define E_INVALIDARG ((HRESULT)0x80070057)
#define E_NOTIMPL ((HRESULT)0x80004001)

typedef struct IUnknown IUnknown;

#endif
