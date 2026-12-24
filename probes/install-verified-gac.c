#define COBJMACROS
#include <windows.h>
#include <fusion.h>
#include <stdio.h>

typedef BOOLEAN (WINAPI *verify_fn)(LPCWSTR, BOOLEAN, BOOLEAN *);
typedef HRESULT (WINAPI *create_cache_fn)(IAssemblyCache **, DWORD);

static HMODULE load_framework_module(const WCHAR *filename)
{
    WCHAR expected[MAX_PATH], actual[MAX_PATH];
    int length = swprintf(expected, ARRAYSIZE(expected),
                          L"C:\\windows\\Microsoft.NET\\Framework64\\v4.0.30319\\%ls", filename);
    if (length < 0 || (size_t)length >= ARRAYSIZE(expected)) return NULL;
    HMODULE module = LoadLibraryExW(expected, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!module || !GetModuleFileNameW(module, actual, ARRAYSIZE(actual)) ||
        lstrcmpiW(actual, expected))
        return NULL;
    return module;
}

int wmain(int argc, WCHAR **argv)
{
    if (argc < 2) return 64;

    HMODULE clr = load_framework_module(L"clr.dll");
    HMODULE fusion = load_framework_module(L"fusion.dll");
    if (!clr || !fusion)
    {
        fprintf(stderr, "Loading installed Microsoft CLR or Fusion failed.\n");
        return 2;
    }
    verify_fn verify = (verify_fn)GetProcAddress(clr, "StrongNameSignatureVerificationEx");
    create_cache_fn create_cache = (create_cache_fn)GetProcAddress(fusion, "CreateAssemblyCache");
    if (!verify || !create_cache) return 3;

    IAssemblyCache *cache = NULL;
    HRESULT status = create_cache(&cache, 0);
    if (FAILED(status))
    {
        fprintf(stderr, "Fusion CreateAssemblyCache returned 0x%08lx\n", (unsigned long)status);
        return 4;
    }

    int failed = 0;
    for (int i = 1; i < argc; ++i)
    {
        BOOLEAN verified = FALSE;
        if (!verify(argv[i], TRUE, &verified) || !verified)
        {
            fwprintf(stderr, L"Microsoft CLR refused strong-name verification for %ls\n", argv[i]);
            failed = 1;
            continue;
        }
        status = IAssemblyCache_InstallAssembly(cache, 0, argv[i], NULL);
        wprintf(L"Fusion InstallAssembly: 0x%08lx for %ls\n", (unsigned long)status, argv[i]);
        if (FAILED(status)) failed = 1;
    }
    IAssemblyCache_Release(cache);
    return failed;
}
