#define COBJMACROS
#include <windows.h>
#include <objidl.h>
#include <stdbool.h>
#include <stdio.h>

/* COM slots through IAppxFactory::CreatePackageReader in the MSIX SDK. */
struct appx_factory;
struct appx_factory_vtable {
    HRESULT (STDMETHODCALLTYPE *query_interface)(struct appx_factory *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *add_ref)(struct appx_factory *);
    ULONG (STDMETHODCALLTYPE *release)(struct appx_factory *);
    HRESULT (STDMETHODCALLTYPE *create_writer)(struct appx_factory *, IStream *, void *, void **);
    HRESULT (STDMETHODCALLTYPE *create_reader)(struct appx_factory *, IStream *, IUnknown **);
};

struct appx_factory {
    const struct appx_factory_vtable *vtable;
};

typedef HRESULT (STDMETHODCALLTYPE *create_factory_fn)(int, struct appx_factory **);
typedef HRESULT (STDMETHODCALLTYPE *create_stream_fn)(LPCWSTR, bool, IStream **);
typedef HRESULT (STDMETHODCALLTYPE *get_log_fn)(LPVOID (STDMETHODCALLTYPE *)(SIZE_T), char **);

int wmain(int argc, WCHAR **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: msix-reader.exe <msix.dll> <package.adix>\n");
        return 64;
    }
    if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED)))
        return 1;

    HMODULE sdk = LoadLibraryExW(argv[1], NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!sdk)
    {
        printf("LoadLibrary error %lu\n", (unsigned long)GetLastError());
        CoUninitialize();
        return 2;
    }

    create_factory_fn create_factory = (create_factory_fn)GetProcAddress(sdk, "CoCreateAppxFactory");
    create_stream_fn create_stream = (create_stream_fn)GetProcAddress(sdk, "CreateStreamOnFileUTF16");
    get_log_fn get_log = (get_log_fn)GetProcAddress(sdk, "GetLogTextUTF8");
    if (!create_factory || !create_stream || !get_log)
    {
        fprintf(stderr, "MSIX SDK exports are missing\n");
        FreeLibrary(sdk);
        CoUninitialize();
        return 3;
    }

    struct appx_factory *factory = NULL;
    IStream *stream = NULL;
    IUnknown *reader = NULL;
    enum { MSIX_VALIDATION_OPTION_FULL = 0 };
    HRESULT hr = create_factory(MSIX_VALIDATION_OPTION_FULL, &factory);
    printf("CoCreateAppxFactory=0x%08lx\n", (unsigned long)hr);
    if (SUCCEEDED(hr))
    {
        hr = create_stream(argv[2], true, &stream);
        printf("CreateStreamOnFileUTF16=0x%08lx\n", (unsigned long)hr);
    }
    if (SUCCEEDED(hr))
    {
        hr = factory->vtable->create_reader(factory, stream, &reader);
        printf("CreatePackageReader=0x%08lx\n", (unsigned long)hr);
    }

    char *log = NULL;
    if (SUCCEEDED(get_log(CoTaskMemAlloc, &log)))
    {
        if (log && *log) printf("MSIX log: %s\n", log);
        CoTaskMemFree(log);
    }
    if (reader) IUnknown_Release(reader);
    if (stream) IStream_Release(stream);
    if (factory) factory->vtable->release(factory);
    FreeLibrary(sdk);
    CoUninitialize();
    return FAILED(hr) ? 4 : 0;
}
