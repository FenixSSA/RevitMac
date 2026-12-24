#include <windows.h>
#include <stdio.h>
#include <wchar.h>

static LSTATUS count_hive(HKEY key, unsigned int depth, unsigned int *keys, unsigned int *values)
{
    DWORD subkeys, value_count;
    LSTATUS status;

    if (depth > 64)
        return ERROR_BADDB;
    status = RegQueryInfoKeyW(key, NULL, NULL, NULL, &subkeys, NULL, NULL, &value_count,
                              NULL, NULL, NULL, NULL);
    if (status)
        return status;

    *keys += subkeys;
    *values += value_count;
    for (DWORD i = 0; i < subkeys; ++i) {
        WCHAR name[256];
        DWORD length = ARRAYSIZE(name);
        HKEY subkey;

        status = RegEnumKeyExW(key, i, name, &length, NULL, NULL, NULL, NULL);
        if (status)
            return status;
        status = RegOpenKeyExW(key, name, 0, KEY_READ, &subkey);
        if (status)
            return status;
        status = count_hive(subkey, depth + 1, keys, values);
        RegCloseKey(subkey);
        if (status)
            return status;
    }
    return ERROR_SUCCESS;
}

int wmain(int argc, wchar_t **argv)
{
    HKEY key = NULL, write_key = NULL;
    unsigned int keys = 0, values = 0;
    LSTATUS status;

    if (argc != 2)
        return 64;
    status = RegLoadAppKeyW(argv[1], &key, KEY_READ, 0, 0);
    if (status) {
        printf("RegLoadAppKeyW: %ld\n", status);
        return 1;
    }

    status = count_hive(key, 0, &keys, &values);
    if (!status) {
        LSTATUS write_status = RegOpenKeyExW(key, L"", 0, KEY_WRITE, &write_key);

        if (write_key)
            RegCloseKey(write_key);
        if (write_status != ERROR_ACCESS_DENIED)
            status = ERROR_INVALID_ACCESS;
    }
    RegCloseKey(key);
    printf("RegLoadAppKeyW: read status=%ld keys=%u values=%u\n", status, keys, values);
    return status ? 1 : 0;
}
