#include <windows.h>
#include <softpub.h>
#include <wintrust.h>
#include <stdio.h>
#include <wchar.h>

int wmain(int argc, wchar_t **argv)
{
    BOOL odis_policy = argc == 3 && wcscmp(argv[1], L"--odis-p7x") == 0;
    BOOL verify_blob = odis_policy || (argc == 3 && wcscmp(argv[1], L"--appx-signature") == 0);
    if (argc != 2 && !verify_blob)
        return 64;

    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    WINTRUST_FILE_INFO file = {
        .cbStruct = sizeof(file),
        .pcwszFilePath = argv[argc - 1],
    };
    WINTRUST_DATA data = {
        .cbStruct = sizeof(data),
        .dwUIChoice = WTD_UI_NONE,
        .fdwRevocationChecks = WTD_REVOKE_WHOLECHAIN,
        .dwUnionChoice = WTD_CHOICE_FILE,
        .pFile = &file,
        .dwStateAction = WTD_STATEACTION_VERIFY,
        .dwProvFlags = WTD_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT,
        .dwUIContext = WTD_UICONTEXT_EXECUTE,
    };

    unsigned char payload[65536];
    WINTRUST_BLOB_INFO blob = {
        .cbStruct = sizeof(blob),
        .gSubject = {0x5598cff1, 0x68db, 0x4340, {0xb5, 0x7f, 0x1c, 0xac, 0xf8, 0x8c, 0x9a, 0x51}},
    };
    if (verify_blob) {
        FILE *input = _wfopen(file.pcwszFilePath, L"rb");
        if (input == NULL)
            return 66;

        size_t count = fread(payload, 1, sizeof(payload), input);
        BOOL valid_size = feof(input) && !ferror(input) && count > 4;
        fclose(input);
        if (!valid_size)
            return 66;

        blob.cbMemObject = (DWORD)count;
        blob.pbMemObject = payload;
        data.dwUnionChoice = WTD_CHOICE_BLOB;
        data.pBlob = &blob;
        if (odis_policy) {
            data.fdwRevocationChecks = WTD_REVOKE_NONE;
            data.dwProvFlags = WTD_CACHE_ONLY_URL_RETRIEVAL | WTD_REVOCATION_CHECK_NONE;
        }
    }

    LONG result = WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data);
    printf("WinVerifyTrust: 0x%08lx\n", (unsigned long)(DWORD)result);

    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data);
    return result == ERROR_SUCCESS ? 0 : 1;
}
