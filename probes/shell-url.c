#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <stdio.h>

static int check(const char *label, const WCHAR *name)
{
    PIDLIST_ABSOLUTE result = NULL;
    HRESULT status = SHParseDisplayName(name, NULL, &result, 0, NULL);
    printf("%s: 0x%08lx\n", label, (unsigned long)(DWORD)status);
    CoTaskMemFree(result);
    return SUCCEEDED(status) ? 0 : 1;
}

int main(void)
{
    HRESULT status = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(status))
        return 2;

    int failed = 0;
    failed |= check("Local directory", L"C:\\windows");
    failed |= check("HTTPS URL", L"https://example.invalid/");
    failed |= check("Revit cloud URL", L"CLD://example.invalid/model.rvt");
    CoUninitialize();
    return failed;
}
