#define COBJMACROS
#include <d3d11.h>
#include <stdio.h>

static int failed(const char *operation, HRESULT result)
{
    fprintf(stderr, "%s failed: 0x%08lx\n", operation, (unsigned long)result);
    return 1;
}

static void report_multisampling(ID3D11Device *device, UINT samples)
{
    UINT color = 0;
    UINT depth = 0;
    HRESULT color_result = ID3D11Device_CheckMultisampleQualityLevels(
        device, DXGI_FORMAT_R8G8B8A8_UNORM, samples, &color);
    HRESULT depth_result = ID3D11Device_CheckMultisampleQualityLevels(
        device, DXGI_FORMAT_D24_UNORM_S8_UINT, samples, &depth);

    printf("MSAA %ux: color=%u (0x%08lx) depth=%u (0x%08lx)\n",
           samples, color, (unsigned long)color_result,
           depth, (unsigned long)depth_result);
}

int main(void)
{
    ID3D11Device *device;
    ID3D11DeviceContext *context;
    ID3D11Texture2D *render_target;
    ID3D11Texture2D *readback;
    ID3D11Texture2D *resolved;
    ID3D11RenderTargetView *view;
    D3D_FEATURE_LEVEL selected_level;
    D3D_FEATURE_LEVEL requested_levels[] = {
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
    };
    HRESULT result = D3D11CreateDevice(
        NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, 0,
        requested_levels, ARRAYSIZE(requested_levels), D3D11_SDK_VERSION,
        &device, &selected_level, &context);
    if (FAILED(result))
        return failed("D3D11CreateDevice", result);

    printf("D3D11 feature level: 0x%x\n", (unsigned int)selected_level);
    report_multisampling(device, 4);
    report_multisampling(device, 8);

    D3D11_TEXTURE2D_DESC texture = {
        .Width = 64,
        .Height = 64,
        .MipLevels = 1,
        .ArraySize = 1,
        .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
        .SampleDesc = {.Count = 8},
        .Usage = D3D11_USAGE_DEFAULT,
        .BindFlags = D3D11_BIND_RENDER_TARGET,
    };
    result = ID3D11Device_CreateTexture2D(device, &texture, NULL, &render_target);
    if (FAILED(result))
        return failed("CreateTexture2D(render target)", result);

    result = ID3D11Device_CreateRenderTargetView(
        device, (ID3D11Resource *)render_target, NULL, &view);
    if (FAILED(result))
        return failed("CreateRenderTargetView", result);

    texture.SampleDesc.Count = 1;
    texture.BindFlags = 0;
    result = ID3D11Device_CreateTexture2D(device, &texture, NULL, &resolved);
    if (FAILED(result))
        return failed("CreateTexture2D(resolve target)", result);

    texture.Usage = D3D11_USAGE_STAGING;
    texture.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    result = ID3D11Device_CreateTexture2D(device, &texture, NULL, &readback);
    if (FAILED(result))
        return failed("CreateTexture2D(readback)", result);

    const FLOAT green[] = {0.0f, 1.0f, 0.0f, 1.0f};
    ID3D11DeviceContext_ClearRenderTargetView(context, view, green);
    ID3D11DeviceContext_ResolveSubresource(
        context, (ID3D11Resource *)resolved, 0, (ID3D11Resource *)render_target, 0,
        DXGI_FORMAT_R8G8B8A8_UNORM);
    ID3D11DeviceContext_CopyResource(
        context, (ID3D11Resource *)readback, (ID3D11Resource *)resolved);

    D3D11_MAPPED_SUBRESOURCE mapped;
    result = ID3D11DeviceContext_Map(
        context, (ID3D11Resource *)readback, 0, D3D11_MAP_READ, 0, &mapped);
    if (FAILED(result))
        return failed("Map(readback)", result);

    const unsigned char *pixel = (const unsigned char *)mapped.pData + 32 * mapped.RowPitch + 32 * 4;
    int matches = pixel[0] == 0 && pixel[1] == 255 && pixel[2] == 0 && pixel[3] == 255;
    printf("8x MSAA resolve readback: RGBA(%u, %u, %u, %u)\n",
           pixel[0], pixel[1], pixel[2], pixel[3]);

    ID3D11DeviceContext_Unmap(context, (ID3D11Resource *)readback, 0);
    ID3D11Texture2D_Release(readback);
    ID3D11Texture2D_Release(resolved);
    ID3D11RenderTargetView_Release(view);
    ID3D11Texture2D_Release(render_target);
    ID3D11DeviceContext_Release(context);
    ID3D11Device_Release(device);

    return matches ? 0 : 1;
}
