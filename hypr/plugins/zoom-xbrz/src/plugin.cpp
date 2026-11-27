// SPDX-License-Identifier: GPL-2.0-or-later
//
// zoom-xbrz - KineticWE/KWin xBRZ upscaler for Hyprland's cursor zoom.
//
// Hyprland's native zoom blits the screen with bilinear filtering. This plugin
// replaces that final blit with the xBRZ pattern upscaler from KWin's zoom
// effect, which KineticWE ships unchanged.

#include <hyprland/src/plugins/PluginAPI.hpp>
#include <hyprland/src/plugins/HookSystem.hpp>
#include <hyprland/src/render/OpenGL.hpp>
#include <hyprland/src/render/Shader.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/output/MonitorZoomController.hpp>

#include <hyprutils/memory/SharedPtr.hpp>

#include <iostream>
#include <string>

#include "shader_data.hpp"

using namespace Hyprutils::Memory;
using namespace Hyprutils::Math;
using namespace Render;
using namespace Render::GL;

static HANDLE            g_handle       = nullptr;
static CFunctionHook*    g_applyHook    = nullptr;
static CFunctionHook*    g_primHook     = nullptr;
static CFunctionHook*    g_internalHook = nullptr;
static SP<CShader>       g_shader;
static bool              g_shaderFailed = false;
static bool              g_zoomBlit     = false;
static GLint             g_locZoom      = -1;
static GLint             g_locWidth     = -1;
static GLint             g_locHeight    = -1;

using ApplyZoomFn = void (*)(Monitor::CMonitorZoomController*, Render::CRenderContext&, CBox&);
using RenderPrimitiveFn = void (*)(Render::GL::CHyprOpenGLImpl*, Render::CRenderContext&, SP<Render::ITexture>, const CBox&);
using RenderInternalFn = void (*)(Render::GL::CHyprOpenGLImpl*, Render::CRenderContext&, SP<Render::ITexture>, const CBox&,
                                  const Render::GL::CHyprOpenGLImpl::STextureRenderData&);

static ApplyZoomFn       g_origApplyZoom       = nullptr;
static RenderPrimitiveFn g_origRenderPrimitive = nullptr;
static RenderInternalFn  g_origRenderInternal  = nullptr;

static bool ensureShader() {
    if (g_shader)
        return true;
    if (g_shaderFailed)
        return false;

    auto shader = makeShared<CShader>();
    if (!shader->createProgram(g_pHyprOpenGL->m_shaders->TEXVERTSRC, XBRZ_SHADER, true, true)) {
        std::cerr << "[zoom-xbrz] xBRZ shader failed to compile\n";
        g_shaderFailed = true;
        return false;
    }

    g_locZoom   = glGetUniformLocation(shader->program(), "zoomLevel");
    g_locWidth  = glGetUniformLocation(shader->program(), "textureWidth");
    g_locHeight = glGetUniformLocation(shader->program(), "textureHeight");
    if (g_locZoom < 0 || g_locWidth < 0 || g_locHeight < 0) {
        std::cerr << "[zoom-xbrz] xBRZ shader is missing uniforms\n";
        g_shaderFailed = true;
        return false;
    }

    g_shader = shader;
    return true;
}

static void drawXbrz(Render::GL::CHyprOpenGLImpl* self, Render::CRenderContext& ctx, SP<Render::ITexture> tex, const CBox& box, const CRegion& damage) {
    if (damage.empty())
        return;

    CBox newBox = box;
    ctx.m_data.renderModif.applyToBox(newBox);
    auto glMatrix = g_pHyprRenderer->projectBoxToTarget(ctx, newBox);

    self->setActiveTexture(GL_TEXTURE0);
    tex->bind();
    tex->setTexParameter(GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    tex->setTexParameter(GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    auto shader = self->useShader(g_shader);
    shader->setUniformMatrix3fv(SHADER_PROJ, 1, GL_TRUE, glMatrix.getMatrix());
    shader->setUniformInt(SHADER_TEX, 0);
    glUniform1f(g_locZoom, ctx.m_data.mouseZoomFactor);
    glUniform1i(g_locWidth, static_cast<GLint>(tex->m_size.x));
    glUniform1i(g_locHeight, static_cast<GLint>(tex->m_size.y));

    glBindVertexArray(shader->getUniformLocation(SHADER_SHADER_VAO));
    damage.forEachRect([self, &ctx](const auto& RECT) {
        self->scissor(ctx, &RECT, ctx.m_data.transformDamage);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    });

    self->disableScissor();
    glBindVertexArray(0);
    tex->unbind();
}

static void hkApplyZoom(Monitor::CMonitorZoomController* self, Render::CRenderContext& ctx, CBox& box) {
    g_origApplyZoom(self, ctx, box);
    g_zoomBlit = ctx.m_data.mouseZoomFactor != 1.F;
}

// Color-managed final blit (used on 10-bit/HDR-capable outputs).
static void hkRenderTextureInternal(Render::GL::CHyprOpenGLImpl* self, Render::CRenderContext& ctx, SP<Render::ITexture> tex, const CBox& box,
                                    const Render::GL::CHyprOpenGLImpl::STextureRenderData& data) {
    if (!g_zoomBlit || !data.finalMonitorCM || ctx.m_data.mouseZoomFactor == 1.F) {
        g_origRenderInternal(self, ctx, tex, box, data);
        return;
    }

    g_zoomBlit = false;
    if (!ensureShader()) {
        g_origRenderInternal(self, ctx, tex, box, data);
        return;
    }

    const CRegion& damage = data.damage ? *data.damage : ctx.m_data.damage;
    drawXbrz(self, ctx, tex, box, damage);
}

// Plain final blit (SDR outputs where color management is not needed).
static void hkRenderPrimitive(Render::GL::CHyprOpenGLImpl* self, Render::CRenderContext& ctx, SP<Render::ITexture> tex, const CBox& box) {
    if (!g_zoomBlit || ctx.m_data.mouseZoomFactor == 1.F) {
        g_zoomBlit = false;
        g_origRenderPrimitive(self, ctx, tex, box);
        return;
    }

    // Only the final zoom blit is larger than the source texture. Scene blits
    // during the same frame are passed through untouched.
    const bool FINAL_BLIT = box.width > tex->m_size.x * 1.01F || box.height > tex->m_size.y * 1.01F;
    if (!FINAL_BLIT) {
        g_origRenderPrimitive(self, ctx, tex, box);
        return;
    }

    g_zoomBlit = false;
    if (!ensureShader()) {
        g_origRenderPrimitive(self, ctx, tex, box);
        return;
    }

    drawXbrz(self, ctx, tex, box, ctx.m_data.damage);
}

static CFunctionHook* hookByName(const std::string& name, const std::string& needle, void* dest, void** original) {
    auto matches = HyprlandAPI::findFunctionsByName(g_handle, name);
    for (auto& match : matches) {
        if (match.demangled.find(needle) == std::string::npos)
            continue;

        auto hook = HyprlandAPI::createFunctionHook(g_handle, match.address, dest);
        if (!hook)
            continue;
        if (!hook->hook()) {
            HyprlandAPI::removeFunctionHook(g_handle, hook);
            return nullptr;
        }

        *original = hook->m_original;
        return hook;
    }
    return nullptr;
}

APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    g_handle = handle;

    if (std::string(__hyprland_api_get_hash()) != __hyprland_api_get_client_hash()) {
        std::cerr << "[zoom-xbrz] Hyprland header/runtime ABI mismatch\n";
        return {"zoom-xbrz", "disabled: Hyprland ABI mismatch", "opigod", "0.1.0"};
    }

    g_applyHook = hookByName("applyZoomTransform", "CMonitorZoomController::applyZoomTransform", (void*)&hkApplyZoom, (void**)&g_origApplyZoom);
    if (!g_applyHook) {
        std::cerr << "[zoom-xbrz] applyZoomTransform hook failed\n";
        return {"zoom-xbrz", "disabled: applyZoomTransform hook failed", "opigod", "0.1.0"};
    }

    g_internalHook = hookByName("renderTextureInternal", "CHyprOpenGLImpl::renderTextureInternal", (void*)&hkRenderTextureInternal, (void**)&g_origRenderInternal);
    if (!g_internalHook) {
        std::cerr << "[zoom-xbrz] renderTextureInternal hook failed\n";
        HyprlandAPI::removeFunctionHook(g_handle, g_applyHook);
        g_applyHook = nullptr;
        return {"zoom-xbrz", "disabled: renderTextureInternal hook failed", "opigod", "0.1.0"};
    }

    g_primHook = hookByName("renderTexturePrimitive", "CHyprOpenGLImpl::renderTexturePrimitive", (void*)&hkRenderPrimitive, (void**)&g_origRenderPrimitive);
    if (!g_primHook) {
        std::cerr << "[zoom-xbrz] renderTexturePrimitive hook failed\n";
        HyprlandAPI::removeFunctionHook(g_handle, g_internalHook);
        HyprlandAPI::removeFunctionHook(g_handle, g_applyHook);
        g_internalHook = nullptr;
        g_applyHook    = nullptr;
        return {"zoom-xbrz", "disabled: renderTexturePrimitive hook failed", "opigod", "0.1.0"};
    }

    std::cerr << "[zoom-xbrz] loaded\n";
    return {"zoom-xbrz", "KineticWE/KWin xBRZ upscaler for Hyprland cursor zoom", "opigod", "0.1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    if (g_primHook) {
        HyprlandAPI::removeFunctionHook(g_handle, g_primHook);
        g_primHook = nullptr;
    }
    if (g_internalHook) {
        HyprlandAPI::removeFunctionHook(g_handle, g_internalHook);
        g_internalHook = nullptr;
    }
    if (g_applyHook) {
        HyprlandAPI::removeFunctionHook(g_handle, g_applyHook);
        g_applyHook = nullptr;
    }
    g_shader.reset();
    g_handle = nullptr;
}
