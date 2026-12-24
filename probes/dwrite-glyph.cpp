#include <windows.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

using Microsoft::WRL::ComPtr;

static HRESULT CheckFamily(IDWriteFactory *factory, IDWriteFontCollection *collection, const wchar_t *name)
{
    UINT32 familyIndex = 0;
    BOOL exists = FALSE;
    HRESULT result = collection->FindFamilyName(name, &familyIndex, &exists);
    if (FAILED(result) || !exists) {
        std::wprintf(L"%ls: present=%d HRESULT=0x%08lx\n", name, exists, static_cast<unsigned long>(result));
        return FAILED(result) ? result : S_FALSE;
    }

    ComPtr<IDWriteFontFamily> family;
    ComPtr<IDWriteFont> font;
    ComPtr<IDWriteFontFace> face;
    if (FAILED(result = collection->GetFontFamily(familyIndex, family.GetAddressOf())) ||
        FAILED(result = family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, font.GetAddressOf())) ||
        FAILED(result = font->CreateFontFace(face.GetAddressOf())))
        return result;

    const UINT32 codepoint = 0x041b;
    UINT16 glyph = 0;
    if (FAILED(result = face->GetGlyphIndices(&codepoint, 1, &glyph)))
        return result;

    DWRITE_GLYPH_RUN run = {};
    run.fontFace = face.Get();
    run.fontEmSize = 24;
    run.glyphCount = 1;
    run.glyphIndices = &glyph;
    ComPtr<IDWriteGlyphRunAnalysis> analysis;
    if (FAILED(result = factory->CreateGlyphRunAnalysis(&run, 1.0f, nullptr,
        DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, DWRITE_MEASURING_MODE_NATURAL, 20, 35,
        analysis.GetAddressOf())))
        return result;
    RECT bounds = {};
    if (FAILED(result = analysis->GetAlphaTextureBounds(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds)))
        return result;
    const int width = bounds.right - bounds.left;
    const int height = bounds.bottom - bounds.top;
    if (width <= 0 || height <= 0 || width > 256 || height > 256)
        return E_FAIL;

    std::vector<BYTE> texture(width * height * 3);
    result = analysis->CreateAlphaTexture(DWRITE_TEXTURE_CLEARTYPE_3x1, &bounds,
        texture.data(), static_cast<UINT32>(texture.size()));
    const auto count = std::count_if(texture.begin(), texture.end(), [](BYTE alpha) { return alpha != 0; });
    std::wprintf(L"%ls: glyph=%u size=%d x %d coverage=%lld HRESULT=0x%08lx\n",
        name, glyph, width, height, static_cast<long long>(count), static_cast<unsigned long>(result));
    return count && glyph ? result : E_FAIL;
}

int main()
{
    ComPtr<IDWriteFactory> factory;
    HRESULT result = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
        reinterpret_cast<IUnknown **>(factory.GetAddressOf()));
    if (FAILED(result)) return 1;

    ComPtr<IDWriteFontCollection> collection;
    result = factory->GetSystemFontCollection(collection.GetAddressOf(), FALSE);
    if (FAILED(result)) return 2;

    int status = 0;
    bool rendered = false;
    for (auto name : { L"Segoe UI", L"Microsoft Sans Serif", L"Tahoma", L"Arial", L"Artifakt Element" }) {
        result = CheckFamily(factory.Get(), collection.Get(), name);
        rendered |= result == S_OK;
        if (FAILED(result)) {
            std::wprintf(L"%ls: failed HRESULT=0x%08lx\n", name, static_cast<unsigned long>(result));
            status = 3;
        }
    }
    return rendered ? status : 4;
}
