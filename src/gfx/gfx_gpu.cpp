// Backend sobre a API SDL_GPU: Vulkan (Linux/Windows), Direct3D 12 (Windows) e Metal (macOS).
#include "gfx.h"
#include "shaders_hlsl.h"
#include "shaders_msl.h"
#include "spirv_embed.h"
#ifdef _WIN32
#include <d3dcompiler.h>
#endif

namespace {

const int SHADOW = 2048;
const SDL_GPUTextureFormat COLOR = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

struct ShaderSrc {
    const uint32_t* spv;
    size_t spvSize;
    const char* hlsl;
    const char* msl;
};
#define SRC(n, N) ShaderSrc{SPV_##n, sizeof SPV_##n, HLSL_##N, MSL_##N}

struct GpuGfx : Gfx {
    struct Buf { SDL_GPUBuffer* b = nullptr; Uint32 count = 0; };
    SDL_GPUDevice* dev = nullptr;
    SDL_GPUShaderFormat format = 0;
    SDL_GPUGraphicsPipeline *scene = nullptr, *shadow = nullptr, *sky = nullptr, *hud = nullptr;
    SDL_GPUTexture *shadowTex = nullptr, *color = nullptr, *msaa = nullptr, *depth = nullptr;
    SDL_GPUSampler* sampler = nullptr;
    SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1;
    SDL_GPUBuffer* hudBuf = nullptr;
    SDL_GPUTransferBuffer* hudXfer = nullptr;
    Uint32 hudCap = 0;
    int tw = 0, th = 0;
    bool claimed = false;
    std::string label;
    std::vector<Buf> meshes;
    std::vector<int> freeIds;
#ifdef _WIN32
    pD3DCompile d3dCompile = nullptr;
#endif

    const char* name() const override { return label.c_str(); }

    SDL_GPUShader* shader(const ShaderSrc& s, bool fragment, Uint32 samplers, Uint32 uniforms) {
        SDL_GPUShaderCreateInfo ci{};
        ci.stage = fragment ? SDL_GPU_SHADERSTAGE_FRAGMENT : SDL_GPU_SHADERSTAGE_VERTEX;
        ci.num_samplers = samplers;
        ci.num_uniform_buffers = uniforms;
        ci.format = format;
        ci.entrypoint = "main";
        if (format == SDL_GPU_SHADERFORMAT_SPIRV) {
            ci.code = (const Uint8*)s.spv;
            ci.code_size = s.spvSize;
        } else if (format == SDL_GPU_SHADERFORMAT_MSL) {
            ci.code = (const Uint8*)s.msl;
            ci.code_size = SDL_strlen(s.msl);
            ci.entrypoint = "main0";
        }
#ifdef _WIN32
        ID3DBlob *blob = nullptr, *err = nullptr;
        if (format == SDL_GPU_SHADERFORMAT_DXBC) {
            if (FAILED(d3dCompile(s.hlsl, SDL_strlen(s.hlsl), nullptr, nullptr, nullptr, "main",
                                  fragment ? "ps_5_1" : "vs_5_1", 0, 0, &blob, &err))) {
                std::fprintf(stderr, "shader HLSL: %s\n", err ? (const char*)err->GetBufferPointer() : "?");
                return nullptr;
            }
            ci.code = (const Uint8*)blob->GetBufferPointer();
            ci.code_size = blob->GetBufferSize();
        }
#endif
        SDL_GPUShader* sh = SDL_CreateGPUShader(dev, &ci);
        if (!sh) std::fprintf(stderr, "shader: %s\n", SDL_GetError());
#ifdef _WIN32
        if (blob) blob->Release();
        if (err) err->Release();
#endif
        return sh;
    }

    // kind: 0 cena, 1 sombra, 2 céu, 3 painel
    SDL_GPUGraphicsPipeline* pipeline(int kind, const ShaderSrc& vs, const ShaderSrc& fs) {
        SDL_GPUShader* v = shader(vs, false, 0, kind == 2 ? 0 : kind == 3 ? 1 : 2);
        SDL_GPUShader* f = shader(fs, true, kind == 0 ? 1 : 0, kind == 0 || kind == 2 ? 1 : 0);
        if (!v || !f) return nullptr;
        SDL_GPUVertexBufferDescription vb{};
        vb.pitch = kind == 3 ? 24 : sizeof(Vertex);
        vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        SDL_GPUVertexAttribute at[3]{};
        for (int i = 0; i < 3; i++) {
            at[i].location = i;
            at[i].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            at[i].offset = i * sizeof(V3);
        }
        if (kind == 3) {
            at[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            at[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
            at[1].offset = 8;
        }
        SDL_GPUColorTargetDescription target{};
        target.format = COLOR;
        if (kind == 3) {
            auto& b = target.blend_state;
            b.enable_blend = true;
            b.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            b.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            b.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            b.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            b.color_blend_op = b.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        }
        SDL_GPUGraphicsPipelineCreateInfo p{};
        p.vertex_shader = v;
        p.fragment_shader = f;
        if (kind != 2) {
            p.vertex_input_state.vertex_buffer_descriptions = &vb;
            p.vertex_input_state.num_vertex_buffers = 1;
            p.vertex_input_state.vertex_attributes = at;
            p.vertex_input_state.num_vertex_attributes = kind == 1 ? 1 : kind == 3 ? 2 : 3;
        }
        p.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        p.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        p.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        p.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        p.rasterizer_state.enable_depth_clip = true;
        p.multisample_state.sample_count = kind == 1 ? SDL_GPU_SAMPLECOUNT_1 : samples;
        if (kind <= 1) {
            p.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
            p.depth_stencil_state.enable_depth_test = true;
            p.depth_stencil_state.enable_depth_write = true;
        }
        p.target_info.color_target_descriptions = &target;
        p.target_info.num_color_targets = kind == 1 ? 0 : 1;
        p.target_info.has_depth_stencil_target = true;
        p.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
        SDL_GPUGraphicsPipeline* out = SDL_CreateGPUGraphicsPipeline(dev, &p);
        if (!out) std::fprintf(stderr, "pipeline: %s\n", SDL_GetError());
        SDL_ReleaseGPUShader(dev, v);
        SDL_ReleaseGPUShader(dev, f);
        return out;
    }

    SDL_GPUTexture* texture(SDL_GPUTextureFormat fmt, SDL_GPUTextureUsageFlags use, int w, int h, SDL_GPUSampleCount s) {
        SDL_GPUTextureCreateInfo ci{};
        ci.type = SDL_GPU_TEXTURETYPE_2D;
        ci.format = fmt;
        ci.usage = use;
        ci.width = w;
        ci.height = h;
        ci.layer_count_or_depth = 1;
        ci.num_levels = 1;
        ci.sample_count = s;
        return SDL_CreateGPUTexture(dev, &ci);
    }

    bool init() {
        scene = pipeline(0, SRC(scene_vert, SceneVS), SRC(scene_frag, SceneFS));
        shadow = pipeline(1, SRC(shadow_vert, ShadowVS), SRC(shadow_frag, ShadowFS));
        sky = pipeline(2, SRC(sky_vert, SkyVS), SRC(sky_frag, SkyFS));
        hud = pipeline(3, SRC(hud_vert, HudVS), SRC(hud_frag, HudFS));
        shadowTex = texture(SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
                            SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, SHADOW, SHADOW, SDL_GPU_SAMPLECOUNT_1);
        SDL_GPUSamplerCreateInfo si{};
        si.min_filter = si.mag_filter = SDL_GPU_FILTER_LINEAR;
        si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        si.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        si.enable_compare = true;
        sampler = SDL_CreateGPUSampler(dev, &si);
        return scene && shadow && sky && hud && shadowTex && sampler;
    }

    ~GpuGfx() override {
        if (dev) {
            SDL_WaitForGPUIdle(dev);
            for (Buf& m : meshes)
                if (m.b) SDL_ReleaseGPUBuffer(dev, m.b);
            if (hudBuf) SDL_ReleaseGPUBuffer(dev, hudBuf);
            if (hudXfer) SDL_ReleaseGPUTransferBuffer(dev, hudXfer);
            for (auto* t : {shadowTex, color, msaa, depth})
                if (t) SDL_ReleaseGPUTexture(dev, t);
            if (sampler) SDL_ReleaseGPUSampler(dev, sampler);
            for (auto* p : {scene, shadow, sky, hud})
                if (p) SDL_ReleaseGPUGraphicsPipeline(dev, p);
            if (claimed) SDL_ReleaseWindowFromGPUDevice(dev, window);
            SDL_DestroyGPUDevice(dev);
        }
        if (window) SDL_DestroyWindow(window);
    }

    SDL_GPUBuffer* vertexBuffer(Uint32 size) {
        SDL_GPUBufferCreateInfo bi{};
        bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        bi.size = size;
        return SDL_CreateGPUBuffer(dev, &bi);
    }
    SDL_GPUTransferBuffer* transfer(Uint32 size, SDL_GPUTransferBufferUsage usage) {
        SDL_GPUTransferBufferCreateInfo ti{};
        ti.usage = usage;
        ti.size = size;
        return SDL_CreateGPUTransferBuffer(dev, &ti);
    }
    void upload(SDL_GPUCommandBuffer* cmd, SDL_GPUTransferBuffer* t, SDL_GPUBuffer* b, const void* data, Uint32 size, bool cycle) {
        void* p = SDL_MapGPUTransferBuffer(dev, t, cycle);
        SDL_memcpy(p, data, size);
        SDL_UnmapGPUTransferBuffer(dev, t);
        SDL_GPUCopyPass* c = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTransferBufferLocation src{t, 0};
        SDL_GPUBufferRegion dst{b, 0, size};
        SDL_UploadToGPUBuffer(c, &src, &dst, cycle);
        SDL_EndGPUCopyPass(c);
    }

    int createMesh(const Mesh& m) override {
        Buf g;
        g.count = (Uint32)m.size();
        Uint32 size = (Uint32)(std::max<size_t>(1, m.size()) * sizeof(Vertex));
        g.b = vertexBuffer(size);
        if (!m.empty()) {
            SDL_GPUTransferBuffer* t = transfer(size, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
            SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
            upload(cmd, t, g.b, m.data(), size, false);
            SDL_SubmitGPUCommandBuffer(cmd);
            SDL_ReleaseGPUTransferBuffer(dev, t);
        }
        if (freeIds.empty()) { meshes.push_back(g); return (int)meshes.size() - 1; }
        int id = freeIds.back();
        freeIds.pop_back();
        meshes[id] = g;
        return id;
    }

    void destroyMesh(int id) override {
        SDL_ReleaseGPUBuffer(dev, meshes[id].b);
        meshes[id] = Buf();
        freeIds.push_back(id);
    }

    void draws(SDL_GPUCommandBuffer* cmd, SDL_GPURenderPass* pass, const Frame& f, bool shadowPass) {
        for (const DrawCmd& d : f.draws) {
            const Buf& m = meshes[d.mesh];
            if ((shadowPass && !d.shadow) || !m.count) continue;
            SDL_PushGPUVertexUniformData(cmd, 1, &d.u, sizeof d.u);
            SDL_GPUBufferBinding bb{m.b, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &bb, 1);
            SDL_DrawGPUPrimitives(pass, m.count, 1, 0, 0);
        }
    }

    void targets(int w, int h) {
        if (w == tw && h == th) return;
        for (auto** t : {&color, &msaa, &depth})
            if (*t) { SDL_ReleaseGPUTexture(dev, *t); *t = nullptr; }
        tw = w; th = h;
        color = texture(COLOR, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER, w, h, SDL_GPU_SAMPLECOUNT_1);
        if (samples != SDL_GPU_SAMPLECOUNT_1) msaa = texture(COLOR, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, w, h, samples);
        depth = texture(SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET, w, h, samples);
    }

    // Desenha o quadro na textura "color".
    void frame(SDL_GPUCommandBuffer* cmd, const Frame& f) {
        targets(f.width, f.height);
        // nessas APIs a profundidade vai de 0 a 1 (no OpenGL, de -1 a 1)
        M4 fix;
        fix.m[10] = 0.5f;
        fix.m[14] = 0.5f;
        FrameUniforms u = f.frame;
        u.vp = fix * u.vp;
        u.lightVP = fix * u.lightVP;

        Uint32 size = (Uint32)(f.hud.size() * sizeof(float));
        if (size > hudCap) {
            if (hudBuf) SDL_ReleaseGPUBuffer(dev, hudBuf);
            if (hudXfer) SDL_ReleaseGPUTransferBuffer(dev, hudXfer);
            hudCap = size * 2;
            hudBuf = vertexBuffer(hudCap);
            hudXfer = transfer(hudCap, SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD);
        }
        if (size) upload(cmd, hudXfer, hudBuf, f.hud.data(), size, true);

        SDL_PushGPUVertexUniformData(cmd, 0, &u, sizeof u);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_GPUDepthStencilTargetInfo ds{};
        ds.texture = shadowTex;
        ds.clear_depth = 1;
        ds.load_op = SDL_GPU_LOADOP_CLEAR;
        ds.store_op = SDL_GPU_STOREOP_STORE;
        ds.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        ds.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        ds.cycle = true;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, nullptr, 0, &ds);
        SDL_BindGPUGraphicsPipeline(pass, shadow);
        draws(cmd, pass, f, true);
        SDL_EndGPURenderPass(pass);

        SDL_GPUColorTargetInfo ct{};
        ct.texture = msaa ? msaa : color;
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = msaa ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE;
        ct.resolve_texture = msaa ? color : nullptr;
        ct.cycle = true;
        ds.texture = depth;
        ds.store_op = SDL_GPU_STOREOP_DONT_CARE;
        pass = SDL_BeginGPURenderPass(cmd, &ct, 1, &ds);
        SDL_BindGPUGraphicsPipeline(pass, sky);
        SDL_PushGPUFragmentUniformData(cmd, 0, &f.sky, sizeof f.sky);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_BindGPUGraphicsPipeline(pass, scene);
        SDL_PushGPUFragmentUniformData(cmd, 0, &u, sizeof u);
        SDL_GPUTextureSamplerBinding sb{shadowTex, sampler};
        SDL_BindGPUFragmentSamplers(pass, 0, &sb, 1);
        draws(cmd, pass, f, false);
        if (size) {
            SDL_BindGPUGraphicsPipeline(pass, hud);
            float screen[4] = {(float)f.width, (float)f.height, 0, 0};
            SDL_PushGPUVertexUniformData(cmd, 0, screen, sizeof screen);
            SDL_GPUBufferBinding bb{hudBuf, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &bb, 1);
            SDL_DrawGPUPrimitives(pass, (Uint32)(f.hud.size() / 6), 1, 0, 0);
        }
        SDL_EndGPURenderPass(pass);
    }

    void render(const Frame& f) override {
        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
        if (!cmd) return;
        SDL_GPUTexture* swap = nullptr;
        Uint32 w = 0, h = 0;
        if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, window, &swap, &w, &h) && swap) {
            frame(cmd, f);
            SDL_GPUBlitInfo blit{};
            blit.source.texture = color;
            blit.source.w = f.width;
            blit.source.h = f.height;
            blit.destination.texture = swap;
            blit.destination.w = w;
            blit.destination.h = h;
            blit.load_op = SDL_GPU_LOADOP_DONT_CARE;
            blit.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &blit);
        }
        SDL_SubmitGPUCommandBuffer(cmd);
    }

    bool capture(const Frame& f, std::vector<unsigned char>& rgb) override {
        Uint32 size = (Uint32)f.width * f.height * 4;
        SDL_GPUTransferBuffer* t = transfer(size, SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD);
        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
        frame(cmd, f);
        SDL_GPUCopyPass* c = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTextureRegion src{};
        src.texture = color;
        src.w = f.width;
        src.h = f.height;
        src.d = 1;
        SDL_GPUTextureTransferInfo dst{};
        dst.transfer_buffer = t;
        SDL_DownloadFromGPUTexture(c, &src, &dst);
        SDL_EndGPUCopyPass(c);
        SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
        bool ok = fence && SDL_WaitForGPUFences(dev, true, &fence, 1);
        if (ok) {
            const Uint8* p = (const Uint8*)SDL_MapGPUTransferBuffer(dev, t, false);
            rgb.resize((size_t)f.width * f.height * 3);
            for (size_t i = 0; i < (size_t)f.width * f.height; i++) SDL_memcpy(&rgb[i * 3], p + i * 4, 3);
            SDL_UnmapGPUTransferBuffer(dev, t);
        }
        if (fence) SDL_ReleaseGPUFence(dev, fence);
        SDL_ReleaseGPUTransferBuffer(dev, t);
        return ok;
    }
};

}  // namespace

std::unique_ptr<Gfx> createGpuGfx(const char* driver, const char* title, int w, int h, bool hidden) {
    auto g = std::make_unique<GpuGfx>();
    SDL_GPUShaderFormat want = SDL_GPU_SHADERFORMAT_SPIRV;
    g->label = "Vulkan";
    if (!SDL_strcmp(driver, "metal")) { want = SDL_GPU_SHADERFORMAT_MSL; g->label = "Metal"; }
    if (!SDL_strcmp(driver, "direct3d12")) {
        want = SDL_GPU_SHADERFORMAT_DXBC;
        g->label = "Direct3D 12";
#ifdef _WIN32
        SDL_SharedObject* dll = SDL_LoadObject("d3dcompiler_47.dll");
        g->d3dCompile = dll ? (pD3DCompile)SDL_LoadFunction(dll, "D3DCompile") : nullptr;
        if (!g->d3dCompile) return nullptr;
#else
        return nullptr;
#endif
    }
    g->format = want;
    g->dev = SDL_CreateGPUDevice(want, false, driver);
    if (!g->dev) return nullptr;
    g->window = SDL_CreateWindow(title, w, h, SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : 0));
    if (!g->window) return nullptr;
    g->claimed = SDL_ClaimWindowForGPUDevice(g->dev, g->window);
    if (!g->claimed && !hidden) return nullptr;
    if (SDL_GPUTextureSupportsSampleCount(g->dev, COLOR, SDL_GPU_SAMPLECOUNT_4)) g->samples = SDL_GPU_SAMPLECOUNT_4;
    if (!g->init()) return nullptr;
    return g;
}
