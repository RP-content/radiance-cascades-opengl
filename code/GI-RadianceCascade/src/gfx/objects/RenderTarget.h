//
// Created by rober on 13.02.2026.
//

#ifndef GI_RADIANCECASCADE_RENDERTARGET_H
#define GI_RADIANCECASCADE_RENDERTARGET_H

#include <GL/glew.h>
#include <cstdint>
#include <memory>
#include <vector>

#include "Texture.h"

namespace grc::gfx
{
    class RenderTarget
    {
    public:
        RenderTarget(uint32_t width, uint32_t height);
        ~RenderTarget();
        
        // Delete copy
        RenderTarget(const RenderTarget&) = delete;
        RenderTarget& operator=(const RenderTarget&) = delete;
        
        // Move semantics
        RenderTarget(RenderTarget&& other) noexcept;
        RenderTarget& operator=(RenderTarget&& other) noexcept;
        
        // Attach textures to framebuffer
        void attachColor(Texture::Format format, uint32_t index = 0);
        void attachDepth(Texture::Format format);
        
        // Bind this framebuffer for rendering
        void bind() const;
        
        // Bind default framebuffer (screen)
        static void bindDefault();
        
        // Resize all attachments
        void resize(uint32_t width, uint32_t height);
        
        // Clear buffers
        void clear(float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f);
        
        // Getters
        uint32_t getWidth() const { return m_width; }
        uint32_t getHeight() const { return m_height; }
        uint32_t getFBO() const { return m_fbo; }
        
        Texture* getColorTexture(uint32_t index = 0) const;
        Texture* getDepthTexture() const { return m_depthTexture.get(); }
        
        // Check if framebuffer is complete
        bool isComplete() const;
        
    private:
        void createFramebuffer();
        void deleteFramebuffer();
        void checkStatus() const;
        
        GLuint m_fbo = 0;
        uint32_t m_width = 0;
        uint32_t m_height = 0;
        
        std::vector<std::unique_ptr<Texture>> m_colorTextures;
        std::unique_ptr<Texture> m_depthTexture;
        
        // Renderbuffer (alternative to depth texture for when we don't need to sample)
        GLuint m_rbo = 0;
    };
}

#endif //GI_RADIANCECASCADE_RENDERTARGET_H
