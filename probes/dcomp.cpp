#include <windows.h>
#include <d3d11.h>
#include <dcomp.h>
#include <stdio.h>

int main(void)
{
    ID3D11Device *d3d = NULL;
    IDCompositionDevice *device = NULL;
    IDCompositionVisual *visual = NULL;
    D3D_FEATURE_LEVEL feature{};
    HRESULT result = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL,
            D3D11_CREATE_DEVICE_SINGLETHREADED, NULL, 0, D3D11_SDK_VERSION,
            &d3d, &feature, NULL);
    printf("D3D11CreateDevice WARP HRESULT=0x%08lx feature=0x%04x\n",
            (unsigned long)result, (unsigned int)feature);
    if (d3d) d3d->Release();

    result = DCompositionCreateDevice(NULL, IID_PPV_ARGS(&device));
    printf("DCompositionCreateDevice HRESULT=0x%08lx\n", (unsigned long)result);
    if (FAILED(result)) return 1;

    result = device->CreateVisual(&visual);
    printf("IDCompositionDevice::CreateVisual HRESULT=0x%08lx\n", (unsigned long)result);
    if (visual) visual->Release();
    device->Release();
    return FAILED(result) ? 2 : 0;
}
