#include <windows.h>

#include <d3d11_1.h>
#include <d2d1_1.h>
#include <wrl/client.h>

#include <cstdio>

using Microsoft::WRL::ComPtr;

extern "C" HRESULT WINAPI D2D1CreateDevice(IDXGIDevice *, const D2D1_CREATION_PROPERTIES *, ID2D1Device **);

static bool ok(const char *operation, HRESULT result)
{
    std::printf("%s: 0x%08lx\n", operation, static_cast<unsigned long>(result));
    return SUCCEEDED(result);
}

int main()
{
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> commands;
    D3D_FEATURE_LEVEL level{};
    if (!ok("D3D11CreateDevice", D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, device.GetAddressOf(),
        &level, commands.GetAddressOf())))
        return 1;
    std::printf("Feature level: 0x%x\n", static_cast<unsigned>(level));

    ComPtr<ID3D11Device1> device1;
    if (ok("ID3D11Device1", device.As(&device1))) {
        D3D_FEATURE_LEVEL wanted = D3D_FEATURE_LEVEL_10_0;
        ComPtr<ID3DDeviceContextState> state;
        ok("CreateDeviceContextState", device1->CreateDeviceContextState(0, &wanted, 1,
            D3D11_SDK_VERSION, __uuidof(ID3D11Device1), nullptr, state.GetAddressOf()));
    }

    ComPtr<IDXGIDevice> dxgi;
    ComPtr<ID2D1Device> d2d;
    ComPtr<ID2D1DeviceContext> context;
    if (!ok("IDXGIDevice", device.As(&dxgi)) ||
        !ok("D2D1CreateDevice", D2D1CreateDevice(dxgi.Get(), nullptr, d2d.GetAddressOf())) ||
        !ok("CreateDeviceContext", d2d->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, context.GetAddressOf())))
        return 2;

    D3D11_TEXTURE2D_DESC texture{};
    texture.Width = 32;
    texture.Height = 32;
    texture.MipLevels = 1;
    texture.ArraySize = 1;
    texture.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    texture.SampleDesc.Count = 1;
    texture.Usage = D3D11_USAGE_DEFAULT;
    texture.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    ComPtr<ID3D11Texture2D> target;
    ComPtr<IDXGISurface> surface;
    if (!ok("CreateTexture2D", device->CreateTexture2D(&texture, nullptr, target.GetAddressOf())) ||
        !ok("IDXGISurface", target.As(&surface)))
        return 3;

    const D2D1_BITMAP_PROPERTIES1 properties = {
        {DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED},
        96.f, 96.f, D2D1_BITMAP_OPTIONS_TARGET, nullptr
    };
    ComPtr<ID2D1Bitmap1> bitmap;
    if (!ok("CreateBitmapFromDxgiSurface", context->CreateBitmapFromDxgiSurface(
        surface.Get(), &properties, bitmap.GetAddressOf())))
        return 4;
    const D2D1_COLOR_F color{0.f, 1.f, 0.f, 1.f};
    context->SetTarget(bitmap.Get());
    context->BeginDraw();
    context->Clear(&color);
    if (!ok("EndDraw", context->EndDraw()))
        return 5;

    texture.Usage = D3D11_USAGE_STAGING;
    texture.BindFlags = 0;
    texture.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> readback;
    if (!ok("CreateReadbackTexture", device->CreateTexture2D(&texture, nullptr, readback.GetAddressOf())))
        return 6;
    commands->CopyResource(readback.Get(), target.Get());
    D3D11_MAPPED_SUBRESOURCE map{};
    if (!ok("Map readback", commands->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &map)))
        return 7;
    const auto *sample = static_cast<const unsigned char *>(map.pData) + map.RowPitch * 16 + 16 * 4;
    std::printf("BGRA %u,%u,%u,%u\n", sample[0], sample[1], sample[2], sample[3]);
    const bool green = sample[0] == 0 && sample[1] == 255 && sample[2] == 0 && sample[3] == 255;
    commands->Unmap(readback.Get(), 0);
    return green ? 0 : 8;
}
