//
// Created by rober on 13.02.2026.
//

#include "RenderTarget.h"
#include <iostream>

#include "core/Logger.h"

namespace grc::gfx
{
    RenderTarget::RenderTarget(uint32_t width, uint32_t height)
        : m_width(width), m_height(height)
    {
        createFramebuffer();
    }

    RenderTarget::~RenderTarget()
    {
        deleteFramebuffer();
    }

    RenderTarget::RenderTarget(RenderTarget&& other) noexcept
        : m_fbo(other.m_fbo)
          , m_width(other.m_width)
          , m_height(other.m_height)
          , m_colorTextures(std::move(other.m_colorTextures))
          , m_depthTexture(std::move(other.m_depthTexture))
          , m_rbo(other.m_rbo)
    {
        other.m_fbo = 0;
        other.m_rbo = 0;
        other.m_width = 0;
        other.m_height = 0;
    }

    RenderTarget& RenderTarget::operator=(RenderTarget&& other) noexcept
    {
        if (this != &other)
        {
            deleteFramebuffer();

            m_fbo = other.m_fbo;
            m_width = other.m_width;
            m_height = other.m_height;
            m_colorTextures = std::move(other.m_colorTextures);
            m_depthTexture = std::move(other.m_depthTexture);
            m_rbo = other.m_rbo;

            other.m_fbo = 0;
            other.m_rbo = 0;
            other.m_width = 0;
            other.m_height = 0;
        }
        return *this;
    }

    void RenderTarget::createFramebuffer()
    {
        glGenFramebuffers(1, &m_fbo);
    }

    void RenderTarget::deleteFramebuffer()
    {
        if (m_fbo != 0)
        {
            glDeleteFramebuffers(1, &m_fbo);
            m_fbo = 0;
        }

        if (m_rbo != 0)
        {
            glDeleteRenderbuffers(1, &m_rbo);
            m_rbo = 0;
        }


        m_colorTextures.clear();
        m_depthTexture.reset();
    }

    void RenderTarget::attachColor(Texture::Format format, uint32_t index)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        if (index > 20)
            core::Logger::log(core::LogLevel::Warning,
                              std::format("Attaching Texture with index: {}, do you need that many?", index));

        if (m_colorTextures.size() < index + 1)
            m_colorTextures.resize(index + 1);

        m_colorTextures[index] = std::make_unique<Texture>(m_width, m_height, format);
        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_COLOR_ATTACHMENT0 + index, // ← war immer 0
            GL_TEXTURE_2D,
            m_colorTextures[index]->getID(),
            0
        );

        std::vector<GLenum> drawBuffers;
        for (uint32_t i = 0; i < m_colorTextures.size(); i++)
            drawBuffers.push_back(GL_COLOR_ATTACHMENT0 + i);
        glDrawBuffers(static_cast<GLsizei>(drawBuffers.size()), drawBuffers.data());
        // ↑ jetzt noch innerhalb des gebundenen FBOs

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        checkStatus();
    }

    void RenderTarget::attachDepth(Texture::Format format)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);

        if (Texture::Format::DEPTH24 != format &&
            Texture::Format::DEPTH32F != format &&
            Texture::Format::DEPTH24_STENCIL8 != format)
        {
            std::cerr << "Invalid depth format!" << std::endl;
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return;
        }

        // Create and attach depth texture
        m_depthTexture = std::make_unique<Texture>(m_width, m_height, format);

        GLenum attachment = (format == Texture::Format::DEPTH24_STENCIL8)
                                ? GL_DEPTH_STENCIL_ATTACHMENT
                                : GL_DEPTH_ATTACHMENT;

        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            attachment,
            GL_TEXTURE_2D,
            m_depthTexture->getID(),
            0
        );

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        checkStatus();
    }


    void RenderTarget::bind() const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        glViewport(0, 0, m_width, m_height);
    }

    void RenderTarget::bindDefault()
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void RenderTarget::resize(uint32_t width, uint32_t height)
    {
        if (m_width == width && m_height == height)
            return;

        m_width = width;
        m_height = height;

        // Resize textures
        for (const auto& m_colorTexture : m_colorTextures)
        {
            m_colorTexture->resize(width, height);
        }


        if (m_depthTexture)
            m_depthTexture->resize(width, height);

        // Resize renderbuffer if present
        if (m_rbo != 0)
        {
            glBindRenderbuffer(GL_RENDERBUFFER, m_rbo);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
            glBindRenderbuffer(GL_RENDERBUFFER, 0);
        }

        checkStatus();
    }

    void RenderTarget::clear(float r, float g, float b, float a)
    {
        bind();

        // Clear float color attachments
        for (uint32_t i = 0; i < m_colorTextures.size(); i++)
        {
            if (m_colorTextures[i]->getFormat() == Texture::Format::R32UI)
            {
                GLuint clearValue = 0;
                glClearBufferuiv(GL_COLOR, static_cast<GLint>(i), &clearValue);
            }
            else
            {
                GLfloat clearColor[] = {r, g, b, a};
                glClearBufferfv(GL_COLOR, static_cast<GLint>(i), clearColor);
            }
        }

        // Clear depth / stencil
        if (m_depthTexture || m_rbo != 0)
        {
            if (m_depthTexture && m_depthTexture->getFormat() == Texture::Format::DEPTH24_STENCIL8)
                glClearBufferfi(GL_DEPTH_STENCIL, 0, 1.0f, 0);
            else
            {
                float depthClear = 1.0f;
                glClearBufferfv(GL_DEPTH, 0, &depthClear);
            }
        }
    }

    Texture* RenderTarget::getColorTexture(uint32_t index) const
    {
        if (index + 1 > m_colorTextures.size())
        {
            core::Logger::log(core::LogLevel::Error, std::format("No Color Texture with index: {}", index));
            return nullptr;
        }
        return m_colorTextures[index].get();
    }

    bool RenderTarget::isComplete() const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return status == GL_FRAMEBUFFER_COMPLETE;
    }

    void RenderTarget::checkStatus() const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

        if (status != GL_FRAMEBUFFER_COMPLETE)
        {
            std::cerr << "Framebuffer not complete! Status: ";
            switch (status)
            {
            case GL_FRAMEBUFFER_UNDEFINED:
                std::cerr << "GL_FRAMEBUFFER_UNDEFINED" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER" << std::endl;
                break;
            case GL_FRAMEBUFFER_UNSUPPORTED:
                std::cerr << "GL_FRAMEBUFFER_UNSUPPORTED" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE" << std::endl;
                break;
            case GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:
                std::cerr << "GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS" << std::endl;
                break;
            default:
                std::cerr << "Unknown error" << std::endl;
                break;
            }
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}
