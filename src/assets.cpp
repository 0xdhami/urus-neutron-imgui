#include "assets.hpp"
#include "icons.hpp"
#include <imgui_impl_dx11.h>

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <vector>

namespace neutron::assets {
namespace {
using Microsoft::WRL::ComPtr;
constexpr int width = 1920;
constexpr int height = 1080;
constexpr int scale = 4;
constexpr int smallWidth = width / scale;
constexpr int smallHeight = height / scale;

struct Pixel {
    BYTE r, g, b, a;
};
static_assert(sizeof(Pixel) == 4);

struct Resource {
    BYTE* data = nullptr;
    DWORD size = 0;
};

std::vector<Pixel> pixels;
ComPtr<ID3D11ShaderResourceView> background;
ComPtr<ID3D11ShaderResourceView> glass;
constexpr float density = 4.f;
ImFont* typeface = nullptr;
ComPtr<ID3D11PixelShader> textShader;
ComPtr<ID3D11SamplerState> textSampler;

constexpr char textSource[] = R"hlsl(
Texture2D image : register(t0);
SamplerState linearSampler : register(s0);

float4 main(float4 position : SV_POSITION, float4 color : COLOR0, float2 uv : TEXCOORD0) : SV_Target {
    float2 dx = ddx(uv);
    float2 dy = ddy(uv);
    // ImGui solid primitives share a white texel. Baked strokes use a single V row.
    float2 footprint = abs(dx) + abs(dy);
    [branch] if (footprint.y == 0) {
        if (footprint.x == 0)
            return color;
        return color * image.SampleLevel(linearSampler, uv, 0);
    }

    float4 total = 0;
    [unroll] for (int y = 0; y < 4; ++y) {
        [unroll] for (int x = 0; x < 4; ++x) {
            float2 p = uv + (x - 1.5) * (dx * 0.25) + (y - 1.5) * (dy * 0.25);
            total += image.SampleLevel(linearSampler, p, 0);
        }
    }
    float4 texel = total * (1.0 / 16.0);
    // Correct coverage only, leaving vertex opacity and RGB gradients intact.
    texel.a = pow(saturate(texel.a), 0.90);
    return texel * color;
}
)hlsl";

bool createTextShader(ID3D11Device* device) {
    ComPtr<ID3DBlob> code, errors;
    if (FAILED(D3DCompile(textSource, sizeof(textSource) - 1, "NEUTRON text", nullptr, nullptr,
                          "main", "ps_4_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors))) {
        if (errors)
            OutputDebugStringA(static_cast<const char*>(errors->GetBufferPointer()));
        return false;
    }
    // stb packs glyph padding at the top and left. A transparent border also
    // protects glyphs at the rightmost and bottommost edges of the atlas.
    D3D11_SAMPLER_DESC sampler{};
    sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
    sampler.BorderColor[0] = sampler.BorderColor[1] = sampler.BorderColor[2] = 1.f;
    sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sampler.MaxAnisotropy = 1;
    return SUCCEEDED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(),
                                                nullptr, &textShader)) &&
           SUCCEEDED(device->CreateSamplerState(&sampler, &textSampler));
}

void bindTextShader(const ImDrawList*, const ImDrawCmd*) {
    auto* state = static_cast<ImGui_ImplDX11_RenderState*>(ImGui::GetPlatformIO().Renderer_RenderState);
    state->DeviceContext->PSSetShader(textShader.Get(), nullptr, 0);
    state->DeviceContext->PSSetSamplers(0, 1, textSampler.GetAddressOf());
}

Resource resource(WORD id) {
    const HRSRC info = FindResourceW(nullptr, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!info)
        return {};
    const HGLOBAL handle = LoadResource(nullptr, info);
    if (!handle)
        return {};
    return {static_cast<BYTE*>(LockResource(handle)), SizeofResource(nullptr, info)};
}

bool decode(Resource image, std::vector<Pixel>& dest) {
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> converter;
    UINT w = 0, h = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(image.data, image.size)) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder)) ||
        FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h)) ||
        w != width || h != height ||
        FAILED(factory->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                     nullptr, 0, WICBitmapPaletteTypeCustom)))
        return false;
    dest.resize(width * height);
    return SUCCEEDED(converter->CopyPixels(nullptr, width * sizeof(Pixel), width * height * sizeof(Pixel),
                                           reinterpret_cast<BYTE*>(dest.data())));
}

struct RGB {
    float r, g, b;
};

std::vector<Pixel> blur(const std::vector<Pixel>& source) {
    std::vector<RGB> buffer(smallWidth * smallHeight);
    constexpr float weight = 1.f / (scale * scale);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto& p = source[y * width + x];
            auto& dst = buffer[(y / scale) * smallWidth + x / scale];
            dst.r += p.r * weight;
            dst.g += p.g * weight;
            dst.b += p.b * weight;
        }
    }

    constexpr int radius = 12;
    constexpr float sigma = 4.f;
    std::array<float, 2 * radius + 1> kernel{};
    float sum = 0.f;
    for (int i = -radius; i <= radius; ++i) {
        kernel[i + radius] = std::exp(-static_cast<float>(i * i) / (2.f * sigma * sigma));
        sum += kernel[i + radius];
    }
    for (auto& w : kernel)
        w /= sum;

    std::vector<RGB> temp(buffer.size());
    for (bool horizontal : {true, false}) {
        for (int y = 0; y < smallHeight; ++y) {
            for (int x = 0; x < smallWidth; ++x) {
                RGB result{};
                for (int i = -radius; i <= radius; ++i) {
                    const int sx = horizontal ? std::clamp(x + i, 0, smallWidth - 1) : x;
                    const int sy = horizontal ? y : std::clamp(y + i, 0, smallHeight - 1);
                    const auto& p = buffer[sy * smallWidth + sx];
                    const float w = kernel[i + radius];
                    result.r += p.r * w;
                    result.g += p.g * w;
                    result.b += p.b * w;
                }
                temp[y * smallWidth + x] = result;
            }
        }
        buffer.swap(temp);
    }
    std::vector<Pixel> output(buffer.size());
    std::transform(buffer.begin(), buffer.end(), output.begin(), [](RGB p) {
        return Pixel{static_cast<BYTE>(p.r + .5f), static_cast<BYTE>(p.g + .5f),
                     static_cast<BYTE>(p.b + .5f), 255};
    });
    return output;
}

bool upload(ID3D11Device* device, const std::vector<Pixel>& image, UINT w, UINT h,
            ComPtr<ID3D11ShaderResourceView>& view) {
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = w;
    desc.Height = h;
    desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA data{};
    data.pSysMem = image.data();
    data.SysMemPitch = w * static_cast<UINT>(sizeof(Pixel));
    ComPtr<ID3D11Texture2D> texture;
    return SUCCEEDED(device->CreateTexture2D(&desc, &data, &texture)) &&
           SUCCEEDED(device->CreateShaderResourceView(texture.Get(), nullptr, &view));
}
} // namespace

bool load(ID3D11Device* device) {
    const Resource image = resource(101);
    const Resource ttf = resource(102);
    const Resource icons = resource(105);
    if (!image.data || !image.size || !ttf.data || !ttf.size || ttf.size > INT_MAX ||
        !decode(image, pixels) || !upload(device, pixels, width, height, background) ||
        !upload(device, blur(pixels), smallWidth, smallHeight, glass) ||
        (ImGui::GetIO().BackendRendererUserData && !createTextShader(device))) {
        release();
        return false;
    }
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false;
    config.OversampleH = config.OversampleV = 1;
    config.RasterizerDensity = density;
    auto* atlas = ImGui::GetIO().Fonts;
    atlas->TexDesiredWidth = 2048;
    atlas->TexGlyphPadding = 10;
    typeface = atlas->AddFontFromMemoryTTF(ttf.data, static_cast<int>(ttf.size), 16.f, &config);
    if (!typeface || !icons.data || !icons.size || icons.size > INT_MAX ||
        !loadIconFont(icons.data,static_cast<int>(icons.size))) {
        release();
        return false;
    }
    return true;
}

void finishAtlas() {
    // Extend the geometry around each glyph so the pixel shader can integrate
    // partial coverage just outside its ink bounds without changing advances.
    constexpr float margin = 3.f;
    const auto uv = typeface->ContainerAtlas->TexUvScale;
    for (auto& glyph : typeface->Glyphs) {
        if (!glyph.Visible)
            continue;
        glyph.X0 -= margin / density;
        glyph.X1 += margin / density;
        glyph.Y0 -= margin / density;
        glyph.Y1 += margin / density;
        glyph.U0 -= margin * uv.x;
        glyph.U1 += margin * uv.x;
        glyph.V0 -= margin * uv.y;
        glyph.V1 += margin * uv.y;
    }
}

void beginTextPass(ImDrawList* draw) {
    if (textShader)
        draw->AddCallback(bindTextShader, nullptr);
}

void endTextPass(ImDrawList* draw) {
    if (textShader)
        draw->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
}

void release() {
    typeface = nullptr;
    textSampler.Reset();
    textShader.Reset();
    glass.Reset();
    background.Reset();
    std::vector<Pixel>().swap(pixels);
}

ImTextureID scene() { return reinterpret_cast<ImTextureID>(background.Get()); }
ImTextureID blurred() { return reinterpret_cast<ImTextureID>(glass.Get()); }
ImFont* font(float) { return typeface; }

ImU32 sample(float u, float v) {
    if (pixels.empty() || !std::isfinite(u) || !std::isfinite(v))
        return 0;
    const int x = std::min(static_cast<int>(std::clamp(u, 0.f, 1.f) * width), width - 1);
    const int y = std::min(static_cast<int>(std::clamp(v, 0.f, 1.f) * height), height - 1);
    const auto& p = pixels[y * width + x];
    return IM_COL32(p.r, p.g, p.b, p.a);
}
} // namespace neutron::assets
