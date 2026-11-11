// =============================================================================
// VanGUI 2.0 — Direct3D 10 backdrop blur
// Copyright (c) 2026 TeamVanilla. All rights reserved.
//
// Port of 1.x backends/vangui_impl_dx11_blur.cpp (adapted for Direct3D 10). VgRendererDX10 owns one and
// runs it for every blur command; an application with its own D3D10 renderer
// can use it directly:
//
//   vg::VgBlurDX10 blur;  blur.init(device);
//   ... in the draw loop:
//   if (VgDrawList::is_blur_command(cmd))
//       if (auto* req = list->blur_request(cmd)) blur.apply(*req, draw_data);
//   ... then restore your own pipeline state.
//
// apply() copies the region behind the panel out of the bound render target
// (resolving MSAA first), downsamples, blurs horizontally and vertically into
// RGBA16F targets and composites back through a rounded-rect mask. It leaves
// its own shaders/state bound but restores the render target it found.
// Header-only; links d3dcompiler (automatic with MSVC).
// =============================================================================
#pragma once

#include "vangui/vangui.h"
#include "vangui/draw/vg_blur.h"

#include <d3d10.h>
#include <d3dcompiler.h>

#include <cstring>

#if defined(_MSC_VER)
#pragma comment(lib, "d3dcompiler")
#endif

namespace vg {

namespace dx10_blur_detail {

struct Params {
    float step[4];      // xy: one texel along the pass (uv); zw: down-pass tap offset (uv)
    float scale[4];     // xy: output uv -> source uv; zw: largest source uv to sample
    float rect[4];      // panel, framebuffer px (x0, y0, x1, y1)
    float region[4];    // copied region's origin (framebuffer px); zw: framebuffer px -> blurred uv
    float misc[4];      // x: rounding px, y: saturation, z: taps
    float taps[blur::k_max_taps][4];   // x: offset (texels), y: weight
};

inline constexpr const char* k_shaders = R"(
struct VSOut { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
VSOut VS(uint id : SV_VertexID) {
    VSOut o;
    float2 uv = float2((id << 1) & 2, id & 2);
    o.uv = uv;
    o.pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    return o;
}
Texture2D    tex0  : register(t0);
SamplerState samp0 : register(s0);
cbuffer Params : register(b0) {
    float4 g_Step;
    float4 g_Scale;
    float4 g_Rect;
    float4 g_Region;
    float4 g_Misc;
    float4 g_Taps[12];
};
float4 Fetch(float2 uv) { return tex0.Sample(samp0, min(uv, g_Scale.zw)); }
float4 PSDown(VSOut i) : SV_TARGET {
    float2 uv = i.uv * g_Scale.xy, d = g_Step.zw;
    return 0.25 * (Fetch(uv + float2(-d.x, -d.y)) + Fetch(uv + float2(d.x, -d.y)) +
                   Fetch(uv + float2(-d.x,  d.y)) + Fetch(uv + float2(d.x,  d.y)));
}
float4 PSBlur(VSOut i) : SV_TARGET {
    float2 uv = i.uv * g_Scale.xy;
    float4 c = Fetch(uv) * g_Taps[0].y;
    int n = (int)g_Misc.z;
    [unroll] for (int k = 1; k < 12; ++k) {
        if (k < n) {
            float2 o = g_Step.xy * g_Taps[k].x;
            c += (Fetch(uv + o) + Fetch(uv - o)) * g_Taps[k].y;
        }
    }
    return c;
}
float4 PSComposite(VSOut i) : SV_TARGET {
    float2 p  = i.pos.xy;
    float2 uv = (p - g_Region.xy) * g_Region.zw;
    float3 c  = Fetch(uv).rgb;
    float  l  = dot(c, float3(0.2126, 0.7152, 0.0722));
    c = saturate(lerp(float3(l, l, l), c, g_Misc.y));
    float2 halfsz = (g_Rect.zw - g_Rect.xy) * 0.5;
    float2 centre = (g_Rect.xy + g_Rect.zw) * 0.5;
    float  r = min(g_Misc.x, min(halfsz.x, halfsz.y));
    float2 q = abs(p - centre) - (halfsz - r);
    float  d = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
    return float4(c, saturate(0.5 - d));
}
)";

template <typename T> inline void safe_release(T*& p) { if (p) { p->Release(); p = nullptr; } }

struct Target {
    ID3D10Texture2D*          tex = nullptr;
    ID3D10ShaderResourceView* srv = nullptr;
    ID3D10RenderTargetView*   rtv = nullptr;
    i32                       w = 0, h = 0;
    DXGI_FORMAT               format = DXGI_FORMAT_UNKNOWN;

    void release() {
        safe_release(rtv);
        safe_release(srv);
        safe_release(tex);
        w = h = 0;
        format = DXGI_FORMAT_UNKNOWN;
    }
};

/// Typeless back buffers are viewed through the RTV's typed format.
inline DXGI_FORMAT typed_format(DXGI_FORMAT resource, DXGI_FORMAT view) {
    return view != DXGI_FORMAT_UNKNOWN ? view : resource;
}

} // namespace dx10_blur_detail

class VgBlurDX10 {
public:
    VgBlurDX10() = default;
    VgBlurDX10(const VgBlurDX10&) = delete;
    VgBlurDX10& operator=(const VgBlurDX10&) = delete;
    ~VgBlurDX10() { shutdown(); }

    bool init(ID3D10Device* device) {
        using namespace dx10_blur_detail;
        shutdown();
        if (!device) return false;
        device_ = device;
        device_->AddRef();

        ID3DBlob* vs = nullptr;
        bool ok = compile("VS", "vs_4_0", &vs) &&
                  SUCCEEDED(device_->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), &vs_));
        safe_release(vs);
        ok = ok && pixel_shader("PSDown", &ps_down_) && pixel_shader("PSBlur", &ps_blur_) &&
             pixel_shader("PSComposite", &ps_composite_);

        D3D10_BUFFER_DESC cb{};
        cb.ByteWidth = static_cast<UINT>((sizeof(Params) + 15u) & ~static_cast<usize>(15u));
        cb.Usage = D3D10_USAGE_DYNAMIC;
        cb.BindFlags = D3D10_BIND_CONSTANT_BUFFER;
        cb.CPUAccessFlags = D3D10_CPU_ACCESS_WRITE;
        ok = ok && SUCCEEDED(device_->CreateBuffer(&cb, nullptr, &cb_));

        D3D10_SAMPLER_DESC sd{};
        sd.Filter = D3D10_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D10_TEXTURE_ADDRESS_CLAMP;
        sd.ComparisonFunc = D3D10_COMPARISON_ALWAYS;
        sd.MaxLOD = static_cast<FLOAT>(D3D10_FLOAT32_MAX);
        ok = ok && SUCCEEDED(device_->CreateSamplerState(&sd, &sampler_));

        D3D10_BLEND_DESC bd{};
        bd.SrcBlend = D3D10_BLEND_ONE;
        bd.DestBlend = D3D10_BLEND_ZERO;
        bd.BlendOp = D3D10_BLEND_OP_ADD;
        bd.SrcBlendAlpha = D3D10_BLEND_ONE;
        bd.DestBlendAlpha = D3D10_BLEND_ZERO;
        bd.BlendOpAlpha = D3D10_BLEND_OP_ADD;
        bd.RenderTargetWriteMask[0] = D3D10_COLOR_WRITE_ENABLE_ALL;
        ok = ok && SUCCEEDED(device_->CreateBlendState(&bd, &blend_opaque_));
        bd.BlendEnable[0] = TRUE;
        bd.SrcBlend = D3D10_BLEND_SRC_ALPHA;
        bd.DestBlend = D3D10_BLEND_INV_SRC_ALPHA;
        bd.SrcBlendAlpha = D3D10_BLEND_ONE;
        bd.DestBlendAlpha = D3D10_BLEND_INV_SRC_ALPHA;
        ok = ok && SUCCEEDED(device_->CreateBlendState(&bd, &blend_over_));

        D3D10_RASTERIZER_DESC rd{};
        rd.FillMode = D3D10_FILL_SOLID;
        rd.CullMode = D3D10_CULL_NONE;
        rd.ScissorEnable = TRUE;
        rd.DepthClipEnable = TRUE;
        ok = ok && SUCCEEDED(device_->CreateRasterizerState(&rd, &raster_));

        D3D10_DEPTH_STENCIL_DESC dsd{};
        dsd.DepthEnable = FALSE;
        dsd.DepthWriteMask = D3D10_DEPTH_WRITE_MASK_ALL;
        dsd.DepthFunc = D3D10_COMPARISON_ALWAYS;
        ok = ok && SUCCEEDED(device_->CreateDepthStencilState(&dsd, &no_depth_));

        if (!ok) { shutdown(); return false; }
        return true;
    }

    void shutdown() {
        using namespace dx10_blur_detail;
        source_.release();
        resolve_.release();
        a_.release();
        b_.release();
        safe_release(vs_);
        safe_release(ps_down_);
        safe_release(ps_blur_);
        safe_release(ps_composite_);
        safe_release(cb_);
        safe_release(sampler_);
        safe_release(blend_opaque_);
        safe_release(blend_over_);
        safe_release(raster_);
        safe_release(no_depth_);
        safe_release(device_);
    }

    VG_NODISCARD bool ready() const noexcept { return device_ != nullptr && vs_ != nullptr; }

    /// Blurs the region behind `req` in the currently bound render target.
    /// Returns true if it drew; the caller re-applies its own pipeline state.
    bool apply(const VgBlurRequest& req, const VgDrawData& dd) {
        using namespace dx10_blur_detail;
        if (!ready()) return false;
        ID3D10Device* ctx = device_;
        ID3D10RenderTargetView* rtv = nullptr;
        ID3D10DepthStencilView* dsv = nullptr;
        ctx->OMGetRenderTargets(1, &rtv, &dsv);
        if (!rtv) { safe_release(dsv); return false; }
        ID3D10Resource* res = nullptr;
        rtv->GetResource(&res);
        ID3D10Texture2D* target = nullptr;
        D3D10_RENDER_TARGET_VIEW_DESC rtv_desc{};
        rtv->GetDesc(&rtv_desc);
        if (res) res->QueryInterface(__uuidof(ID3D10Texture2D), reinterpret_cast<void**>(&target));
        safe_release(res);

        D3D10_TEXTURE2D_DESC td{};
        bool ok = target != nullptr;
        if (ok) target->GetDesc(&td);
        blur::Pass pass{};
        blur::Region rg{};
        ok = ok && blur::make_pass(req, dd.display_pos, dd.framebuffer_scale, static_cast<i32>(td.Width),
                                   static_cast<i32>(td.Height), &pass);
        ok = ok && blur::region_for(pass.x0, pass.y0, pass.x1, pass.y1, blur::margin(pass.sigma),
                                    static_cast<i32>(td.Width), static_cast<i32>(td.Height), &rg);
        D3D10_RECT clip{};
        if (ok) {
            clip.left   = static_cast<LONG>(std::max(pass.cx0, std::floor(pass.x0)));
            clip.top    = static_cast<LONG>(std::max(pass.cy0, std::floor(pass.y0)));
            clip.right  = static_cast<LONG>(std::min(pass.cx1, std::ceil(pass.x1)));
            clip.bottom = static_cast<LONG>(std::min(pass.cy1, std::ceil(pass.y1)));
            ok = clip.right > clip.left && clip.bottom > clip.top;
        }

        const DXGI_FORMAT view_format = typed_format(td.Format, rtv_desc.Format);
        const i32 rw = ok ? rg.x1 - rg.x0 : 0, rh = ok ? rg.y1 - rg.y0 : 0;
        const i32 f = blur::downsample(pass.sigma);
        const i32 dw = (rw + f - 1) / f, dh = (rh + f - 1) / f;
        ok = ok && ensure(source_, rw, rh, td.Format, view_format, false) &&
             ensure(a_, dw, dh, DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT, true) &&
             ensure(b_, dw, dh, DXGI_FORMAT_R16G16B16A16_FLOAT, DXGI_FORMAT_R16G16B16A16_FLOAT, true);
        if (ok && td.SampleDesc.Count > 1)
            ok = ensure(resolve_, static_cast<i32>(td.Width), static_cast<i32>(td.Height), td.Format, view_format, false);

        if (ok) {
            // Copy the region out (resolving a multisampled target first).
            ID3D10Resource* from = target;
            if (td.SampleDesc.Count > 1) {
                ctx->ResolveSubresource(resolve_.tex, 0, target, 0, view_format);
                from = resolve_.tex;
            }
            const D3D10_BOX box = {static_cast<UINT>(rg.x0), static_cast<UINT>(rg.y0), 0,
                                   static_cast<UINT>(rg.x1), static_cast<UINT>(rg.y1), 1};
            ctx->CopySubresourceRegion(source_.tex, 0, 0, 0, 0, from, 0, &box);

            ctx->IASetInputLayout(nullptr);
            ctx->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            ctx->VSSetShader(vs_);
            ctx->GSSetShader(nullptr);
            ctx->PSSetConstantBuffers(0, 1, &cb_);
            ctx->PSSetSamplers(0, 1, &sampler_);
            ctx->RSSetState(raster_);
            ctx->OMSetDepthStencilState(no_depth_, 0);
            const float blend_factor[4] = {0, 0, 0, 0};
            ctx->OMSetBlendState(blend_opaque_, blend_factor, 0xffffffff);

            const blur::Kernel k = blur::make_kernel(pass.sigma / static_cast<f32>(f));
            Params p{};
            p.misc[0] = pass.rounding;
            p.misc[1] = pass.saturation;
            p.misc[2] = static_cast<f32>(k.taps);
            for (i32 i = 0; i < k.taps; ++i) { p.taps[i][0] = k.offsets[i]; p.taps[i][1] = k.weights[i]; }
            const D3D10_RECT low = {0, 0, dw, dh};
            const f32 ff = static_cast<f32>(f);
            const f32 sw = static_cast<f32>(source_.w), sh = static_cast<f32>(source_.h);
            const f32 aw = static_cast<f32>(a_.w), ah = static_cast<f32>(a_.h);

            // Down: region -> A at 1/f; each A texel averages its f x f block.
            p.step[2] = f > 1 ? ff * 0.25f / sw : 0.0f;
            p.step[3] = f > 1 ? ff * 0.25f / sh : 0.0f;
            p.scale[0] = ff * static_cast<f32>(dw) / sw;
            p.scale[1] = ff * static_cast<f32>(dh) / sh;
            p.scale[2] = (static_cast<f32>(rw) - 0.5f) / sw;
            p.scale[3] = (static_cast<f32>(rh) - 0.5f) / sh;
            upload(ctx, p);
            run_pass(ctx, a_.rtv, source_.srv, ps_down_, static_cast<f32>(dw), static_cast<f32>(dh), low);

            // Blur: A -> B across, B -> A down.
            p.step[2] = p.step[3] = 0.0f;
            p.scale[0] = static_cast<f32>(dw) / aw;
            p.scale[1] = static_cast<f32>(dh) / ah;
            p.scale[2] = (static_cast<f32>(dw) - 0.5f) / aw;
            p.scale[3] = (static_cast<f32>(dh) - 0.5f) / ah;
            p.step[0] = 1.0f / aw;
            p.step[1] = 0.0f;
            upload(ctx, p);
            run_pass(ctx, b_.rtv, a_.srv, ps_blur_, static_cast<f32>(dw), static_cast<f32>(dh), low);
            p.step[0] = 0.0f;
            p.step[1] = 1.0f / ah;
            upload(ctx, p);
            run_pass(ctx, a_.rtv, b_.srv, ps_blur_, static_cast<f32>(dw), static_cast<f32>(dh), low);

            // Composite A inside the panel's rounded rectangle, on the original target.
            p.rect[0] = pass.x0; p.rect[1] = pass.y0; p.rect[2] = pass.x1; p.rect[3] = pass.y1;
            p.region[0] = static_cast<f32>(rg.x0);
            p.region[1] = static_cast<f32>(rg.y0);
            p.region[2] = 1.0f / (ff * aw);
            p.region[3] = 1.0f / (ff * ah);
            upload(ctx, p);
            ctx->OMSetBlendState(blend_over_, blend_factor, 0xffffffff);
            run_pass(ctx, rtv, a_.srv, ps_composite_, static_cast<f32>(td.Width), static_cast<f32>(td.Height), clip);
            ID3D10ShaderResourceView* none = nullptr;
            ctx->PSSetShaderResources(0, 1, &none);
        }

        ctx->OMSetRenderTargets(1, &rtv, dsv);
        safe_release(rtv);
        safe_release(dsv);
        safe_release(target);
        return ok;
    }

private:
    bool compile(const char* entry, const char* profile, ID3DBlob** out) {
        ID3DBlob* errors = nullptr;
        const HRESULT hr = D3DCompile(dx10_blur_detail::k_shaders, std::strlen(dx10_blur_detail::k_shaders), "vg_blur",
                                      nullptr, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, out, &errors);
        if (errors) {
            if (FAILED(hr)) debug_log("dx10 blur: %s", static_cast<const char*>(errors->GetBufferPointer()));
            errors->Release();
        }
        return SUCCEEDED(hr);
    }

    bool pixel_shader(const char* entry, ID3D10PixelShader** out) {
        ID3DBlob* blob = nullptr;
        if (!compile(entry, "ps_4_0", &blob)) return false;
        const HRESULT hr = device_->CreatePixelShader(blob->GetBufferPointer(), blob->GetBufferSize(), out);
        blob->Release();
        return SUCCEEDED(hr);
    }

    /// Grow `t` to at least w x h (never shrinks, so a steady UI stops allocating).
    bool ensure(dx10_blur_detail::Target& t, i32 w, i32 h, DXGI_FORMAT resource_format, DXGI_FORMAT view_format,
                bool render_target) {
        if (w <= 0 || h <= 0 || w > 16384 || h > 16384) return false;
        if (t.tex && t.w >= w && t.h >= h && t.format == resource_format) return true;
        const i32 nw = (t.format == resource_format && t.w > w) ? t.w : w;
        const i32 nh = (t.format == resource_format && t.h > h) ? t.h : h;
        t.release();
        D3D10_TEXTURE2D_DESC desc{};
        desc.Width = static_cast<UINT>(nw);
        desc.Height = static_cast<UINT>(nh);
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = resource_format;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D10_USAGE_DEFAULT;
        desc.BindFlags = D3D10_BIND_SHADER_RESOURCE | (render_target ? static_cast<UINT>(D3D10_BIND_RENDER_TARGET) : 0u);
        if (FAILED(device_->CreateTexture2D(&desc, nullptr, &t.tex))) { t.tex = nullptr; return false; }
        D3D10_SHADER_RESOURCE_VIEW_DESC srv{};
        srv.Format = view_format;
        srv.ViewDimension = D3D10_SRV_DIMENSION_TEXTURE2D;
        srv.Texture2D.MipLevels = 1;
        if (FAILED(device_->CreateShaderResourceView(t.tex, &srv, &t.srv))) { t.srv = nullptr; t.release(); return false; }
        if (render_target && FAILED(device_->CreateRenderTargetView(t.tex, nullptr, &t.rtv))) { t.rtv = nullptr; t.release(); return false; }
        t.w = nw;
        t.h = nh;
        t.format = resource_format;
        return true;
    }

    void upload(ID3D10Device* ctx, const dx10_blur_detail::Params& p) {
        (void)ctx;
        void* m = nullptr;
        if (SUCCEEDED(cb_->Map(D3D10_MAP_WRITE_DISCARD, 0, &m)) && m) {
            std::memcpy(m, &p, sizeof(p));
            cb_->Unmap();
        }
    }

    void run_pass(ID3D10Device* ctx, ID3D10RenderTargetView* rtv, ID3D10ShaderResourceView* src,
                  ID3D10PixelShader* ps, f32 vw, f32 vh, const D3D10_RECT& scissor) {
        ID3D10ShaderResourceView* none = nullptr;
        ctx->PSSetShaderResources(0, 1, &none);   // the source may have been this pass's target a moment ago
        ctx->OMSetRenderTargets(1, &rtv, nullptr);
        D3D10_VIEWPORT vp{};
        vp.Width = static_cast<UINT>(vw);
        vp.Height = static_cast<UINT>(vh);
        vp.MaxDepth = 1.0f;
        ctx->RSSetViewports(1, &vp);
        ctx->RSSetScissorRects(1, &scissor);
        ctx->PSSetShader(ps);
        ctx->PSSetShaderResources(0, 1, &src);
        ctx->Draw(3, 0);
    }

    ID3D10Device*            device_ = nullptr;
    ID3D10VertexShader*      vs_ = nullptr;
    ID3D10PixelShader*       ps_down_ = nullptr;
    ID3D10PixelShader*       ps_blur_ = nullptr;
    ID3D10PixelShader*       ps_composite_ = nullptr;
    ID3D10Buffer*            cb_ = nullptr;
    ID3D10SamplerState*      sampler_ = nullptr;
    ID3D10BlendState*        blend_opaque_ = nullptr;
    ID3D10BlendState*        blend_over_ = nullptr;
    ID3D10RasterizerState*   raster_ = nullptr;
    ID3D10DepthStencilState* no_depth_ = nullptr;
    dx10_blur_detail::Target source_, resolve_, a_, b_;
};

} // namespace vg
