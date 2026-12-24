#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>

int main(void)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE)
        return 1;

    PROCESSENTRY32W entry = {.dwSize = sizeof(entry)};
    for (BOOL found = Process32FirstW(snapshot, &entry); found;
         found = Process32NextW(snapshot, &entry)) {
        if (_wcsicmp(entry.szExeFile, L"services.exe") == 0) {
            DWORD session;
            if (!ProcessIdToSessionId(entry.th32ProcessID, &session))
                return 2;
            printf("services.exe is in session %lu\n", (unsigned long)session);
            CloseHandle(snapshot);
            return 0;
        }
    }
    CloseHandle(snapshot);
    return 3;
}
