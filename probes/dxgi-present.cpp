#include <windows.h>

#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <cstdio>

using Microsoft::WRL::ComPtr;

static bool ok(const char *operation, HRESULT result)
{
    std::printf("%s: 0x%08lx\n", operation, static_cast<unsigned long>(result));
    return SUCCEEDED(result);
}

static bool check_window(IDXGIFactory2 *factory, ID3D11Device *device,
                         ID3D11DeviceContext *context, HWND window)
{
    DXGI_SWAP_CHAIN_DESC1 description{};
    description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    description.SampleDesc.Count = 1;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.BufferCount = 2;
    description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ComPtr<IDXGISwapChain1> swapchain;
    if (!ok("CreateSwapChainForHwnd", factory->CreateSwapChainForHwnd(
        device, window, &description, nullptr, nullptr, swapchain.GetAddressOf())))
        return false;

    // Present two frames to exercise both buffers.
    for (unsigned frame = 0; frame < 2; ++frame) {
        ComPtr<ID3D11Texture2D> buffer;
        ComPtr<ID3D11RenderTargetView> target;
        if (!ok("GetBuffer", swapchain->GetBuffer(0, IID_PPV_ARGS(buffer.GetAddressOf()))) ||
            !ok("CreateRenderTargetView", device->CreateRenderTargetView(
                buffer.Get(), nullptr, target.GetAddressOf())))
            return false;

        const FLOAT green[] = {0.f, 1.f, 0.f, 1.f};
        context->ClearRenderTargetView(target.Get(), green);
        if (!ok("Present", swapchain->Present(1, 0)))
            return false;
    }
    return true;
}

int main()
{
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW registration{};
    registration.lpfnWndProc = DefWindowProcW;
    registration.hInstance = instance;
    registration.lpszClassName = L"RevitMacDxgiPresent";
    if (!RegisterClassW(&registration))
        return 1;

    const HWND window = CreateWindowExW(0, registration.lpszClassName, L"DXGI present probe",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 360, 250,
        nullptr, nullptr, instance, nullptr);
    if (!window)
        return 2;

    const HWND child = CreateWindowExW(0, registration.lpszClassName, L"",
        WS_CHILD | WS_VISIBLE, 20, 20, 240, 150, window, nullptr, instance, nullptr);
    if (!child)
        return 3;

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGIDevice> dxgi;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    if (!ok("D3D11CreateDevice", D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE,
        nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
        device.GetAddressOf(), nullptr, context.GetAddressOf())) ||
        !ok("IDXGIDevice", device.As(&dxgi)) ||
        !ok("GetAdapter", dxgi->GetAdapter(adapter.GetAddressOf())) ||
        !ok("IDXGIFactory2", adapter->GetParent(IID_PPV_ARGS(factory.GetAddressOf()))))
        return 4;

    std::puts("Top-level window");
    if (!check_window(factory.Get(), device.Get(), context.Get(), window))
        return 5;

    std::puts("Child window");
    if (!check_window(factory.Get(), device.Get(), context.Get(), child))
        return 6;

    DestroyWindow(window);
    return 0;
}
