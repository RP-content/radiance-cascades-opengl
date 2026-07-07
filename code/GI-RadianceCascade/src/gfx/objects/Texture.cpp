//
// Created by rober on 12.02.2026.
//

#include "Texture.h"
#include <iostream>

namespace grc::gfx
{
    Texture::Texture(uint32_t width, uint32_t height, Format format)
        : m_width(width), m_height(height), m_format(format)
    {
        glGenTextures(1, &m_textureID);
        glBindTexture(GL_TEXTURE_2D, m_textureID);
        
        allocateStorage();
        
        // Default parameters
        setFilter(Filter::Linear, Filter::Linear);
        setWrap(Wrap::ClampToBorder, Wrap::ClampToBorder);
        
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    Texture::~Texture()
    {
        if (m_textureID != 0)
        {
            glDeleteTextures(1, &m_textureID);
            m_textureID = 0;
        }
    }
    
    Texture::Texture(Texture&& other) noexcept
        : m_textureID(other.m_textureID)
        , m_width(other.m_width)
        , m_height(other.m_height)
        , m_format(other.m_format)
    {
        other.m_textureID = 0;
        other.m_width = 0;
        other.m_height = 0;
    }
    
    Texture& Texture::operator=(Texture&& other) noexcept
    {
        if (this != &other)
        {
            // Delete old resource
            if (m_textureID != 0)
            {
                glDeleteTextures(1, &m_textureID);
            }
            
            // Move data
            m_textureID = other.m_textureID;
            m_width = other.m_width;
            m_height = other.m_height;
            m_format = other.m_format;
            
            // Invalidate source
            other.m_textureID = 0;
            other.m_width = 0;
            other.m_height = 0;
        }
        return *this;
    }
    
    void Texture::bind(uint32_t slot) const
    {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, m_textureID);
    }

    void Texture::bindImage(const uint32_t slot, const GLenum access) const
    {
        GLenum internalFormat, dataFormat, dataType;
        getGLFormats(internalFormat, dataFormat, dataType);

        glBindImageTexture(slot, m_textureID, 0, GL_FALSE, 0, access, internalFormat);
    }

    
    void Texture::unbind()
    {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    
    void Texture::setFilter(Filter min, Filter mag)
    {
        glBindTexture(GL_TEXTURE_2D, m_textureID);
        GLenum minFilter,magFilter;
        if (m_format == Format::R32UI)
        {
            minFilter = GL_NEAREST;
            magFilter = GL_NEAREST;
        }else
        {
            minFilter = (min == Filter::Nearest) ? GL_NEAREST : GL_LINEAR;
            magFilter = (mag == Filter::Nearest) ? GL_NEAREST : GL_LINEAR;
        }

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
        
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    void Texture::setWrap(Wrap s, Wrap t)
    {
        glBindTexture(GL_TEXTURE_2D, m_textureID);
        
        auto getGLWrap = [](const Wrap wrap) -> GLenum {
            switch (wrap)
            {
                case Wrap::Repeat: return GL_REPEAT;
                case Wrap::ClampToEdge: return GL_CLAMP_TO_EDGE;
                case Wrap::ClampToBorder: return GL_CLAMP_TO_BORDER;
                default: return GL_CLAMP_TO_EDGE;
            }
        };
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, getGLWrap(s));
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, getGLWrap(t));
        
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    void Texture::setBorderColor(float r, float g, float b, float a)
    {
        glBindTexture(GL_TEXTURE_2D, m_textureID);
        
        float borderColor[] = { r, g, b, a };
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
        
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    void Texture::resize(uint32_t width, uint32_t height)
    {
        if (m_width == width && m_height == height)
            return;
        
        m_width = width;
        m_height = height;
        
        glBindTexture(GL_TEXTURE_2D, m_textureID);
        allocateStorage();
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    
    bool Texture::isDepthTexture() const
    {
        return m_format == Format::DEPTH24 || 
               m_format == Format::DEPTH32F || 
               m_format == Format::DEPTH24_STENCIL8;
    }
    
    void Texture::allocateStorage()
    {
        GLenum internalFormat, dataFormat, dataType;
        getGLFormats(internalFormat, dataFormat, dataType);
        
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            internalFormat,
            m_width,
            m_height,
            0,
            dataFormat,
            dataType,
            nullptr  // No initial data
        );
    }
    
    void Texture::getGLFormats(GLenum& internalFormat, GLenum& dataFormat, GLenum& dataType) const
    {
        switch (m_format)
        {
            case Format::R8:
                internalFormat = GL_R8;
                dataFormat     = GL_RED;
                dataType       = GL_UNSIGNED_BYTE;
                break;
            // 8-bit formats
            case Format::RGB8:
                internalFormat = GL_RGB8;
                dataFormat = GL_RGB;
                dataType = GL_UNSIGNED_BYTE;
                break;
                
            case Format::RGBA8:
                internalFormat = GL_RGBA8;
                dataFormat = GL_RGBA;
                dataType = GL_UNSIGNED_BYTE;
                break;
            
            // 16-bit float formats (for Radiance Cascades!)
            case Format::RGB16F:
                internalFormat = GL_RGB16F;
                dataFormat = GL_RGB;
                dataType = GL_FLOAT;
                break;
                
            case Format::RGBA16F:
                internalFormat = GL_RGBA16F;
                dataFormat = GL_RGBA;
                dataType = GL_FLOAT;
                break;
            
            // 32-bit float formats
            case Format::R32UI:
                internalFormat = GL_R32UI;
                dataFormat     = GL_RED_INTEGER;
                dataType       = GL_UNSIGNED_INT;
                break;
            case Format::R32F:
                internalFormat = GL_R32F;
                dataFormat = GL_RED;
                dataType = GL_FLOAT;
                break;
                
            case Format::RG32F:
                internalFormat = GL_RG32F;
                dataFormat = GL_RG;
                dataType = GL_FLOAT;
                break;
                
            case Format::RGB32F:
                internalFormat = GL_RGB32F;
                dataFormat = GL_RGB;
                dataType = GL_FLOAT;
                break;
                
            case Format::RGBA32F:
                internalFormat = GL_RGBA32F;
                dataFormat = GL_RGBA;
                dataType = GL_FLOAT;
                break;
            
            // Depth formats
            case Format::DEPTH24:
                internalFormat = GL_DEPTH_COMPONENT24;
                dataFormat = GL_DEPTH_COMPONENT;
                dataType = GL_FLOAT;
                break;
                
            case Format::DEPTH32F:
                internalFormat = GL_DEPTH_COMPONENT32F;
                dataFormat = GL_DEPTH_COMPONENT;
                dataType = GL_FLOAT;
                break;
                
            case Format::DEPTH24_STENCIL8:
                internalFormat = GL_DEPTH24_STENCIL8;
                dataFormat = GL_DEPTH_STENCIL;
                dataType = GL_UNSIGNED_INT_24_8;
                break;
                
            default:
                std::cerr << "Unknown texture format!" << std::endl;
                internalFormat = GL_RGBA8;
                dataFormat = GL_RGBA;
                dataType = GL_UNSIGNED_BYTE;
                break;
        }
    }
}
