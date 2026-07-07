//
// Created by rober on 12.02.2026.
//

#ifndef GI_RADIANCECASCADE_TEXTURE_H
#define GI_RADIANCECASCADE_TEXTURE_H

#include <GL/glew.h>
#include <cstdint>
#include <string>

namespace grc::gfx
{
    class Texture
    {
    public:
        enum class Format
        {
            R8,
            // 8-bit formats (LDR, standard colors)
            RGB8,
            RGBA8,
            
            // 16-bit float formats (HDR, for Radiance Cascades!)
            RGB16F,
            RGBA16F,
            
            // 32-bit float formats (maximum precision)
            R32UI,
            R32F,
            RG32F,
            RGB32F,
            RGBA32F,
            
            // Depth/Stencil formats
            DEPTH24,
            DEPTH32F,
            DEPTH24_STENCIL8
        };
        
        enum class Filter
        {
            Nearest,  // No interpolation (pixelated)
            Linear    // Bilinear interpolation (smooth)
        };
        
        enum class Wrap
        {
            Repeat,
            ClampToEdge,
            ClampToBorder
        };
        
        // Constructor
        Texture(uint32_t width, uint32_t height, Format format);
        
        // Destructor
        ~Texture();
        
        // Delete copy (prevent accidental copies of GPU resources)
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;
        
        // Move semantics
        Texture(Texture&& other) noexcept;
        Texture& operator=(Texture&& other) noexcept;
        
        // Bind texture to a texture unit
        void bind(uint32_t slot = 0) const;
        void bindImage(uint32_t slot, GLenum access) const;
        static void unbind() ;
        
        // Sampling parameters
        void setFilter(Filter min, Filter mag);
        void setWrap(Wrap s, Wrap t);
        void setBorderColor(float r, float g, float b, float a = 1.0f);
        
        // Resize (re-allocates GPU memory)
        void resize(uint32_t width, uint32_t height);
        
        // Getters
        uint32_t getID() const { return m_textureID; }
        uint32_t getWidth() const { return m_width; }
        uint32_t getHeight() const { return m_height; }
        Format getFormat() const { return m_format; }
        
        // Check if this is a depth texture
        bool isDepthTexture() const;
        
    private:
        void allocateStorage();
        void getGLFormats(GLenum& internalFormat, GLenum& dataFormat, GLenum& dataType) const;
        
        GLuint m_textureID = 0;
        uint32_t m_width = 0;
        uint32_t m_height = 0;
        Format m_format;
    };
}

#endif //GI_RADIANCECASCADE_TEXTURE_H
