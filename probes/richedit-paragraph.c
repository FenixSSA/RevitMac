#define COBJMACROS
#include <windows.h>
#include <richedit.h>
#include <richole.h>
#include <tom.h>
#include <stdio.h>

static const IID text_document_iid =
    {0x8cc497c0, 0xa1df, 0x11ce, {0x80, 0x98, 0x00, 0xaa, 0x00, 0x47, 0xbe, 0x5d}};

int main(void)
{
    IRichEditOle *editor = NULL;
    ITextDocument *document = NULL;
    ITextRange *range = NULL;
    LONG moved = -1;
    LONG position = -1;
    HRESULT status = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(status))
        return 2;

    HMODULE library = LoadLibraryW(L"riched20.dll");
    if (library == NULL)
        return 2;

    HWND window = CreateWindowExW(0, L"RichEdit20W", L"One\rTwo\rThree",
        WS_POPUP | ES_MULTILINE, 0, 0, 300, 140, NULL, NULL, GetModuleHandleW(NULL), NULL);
    if (window == NULL || !SendMessageW(window, EM_GETOLEINTERFACE, 0, (LPARAM)&editor))
        return 2;

    status = editor->lpVtbl->QueryInterface(editor, &text_document_iid, (void **)&document);
    if (FAILED(status) || FAILED(ITextDocument_Range(document, 0, 0, &range)))
        return 2;

    status = ITextRange_Move(range, tomParagraph, 1, &moved);
    ITextRange_GetStart(range, &position);
    printf("Move(tomParagraph): 0x%08lx, moved=%ld, position=%ld\n",
        (unsigned long)(DWORD)status, (long)moved, (long)position);

    ITextRange_Release(range);
    ITextDocument_Release(document);
    editor->lpVtbl->Release(editor);
    DestroyWindow(window);
    FreeLibrary(library);
    CoUninitialize();
    return status == S_OK && moved == 1 && position == 4 ? 0 : 1;
}
