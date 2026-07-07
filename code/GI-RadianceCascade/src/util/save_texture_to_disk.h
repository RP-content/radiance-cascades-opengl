//
// Created by rober on 11.05.2026.
//

#ifndef GI_RADIANCECASCADE_SAVE_TEXTURE_TO_DISK_H
#define GI_RADIANCECASCADE_SAVE_TEXTURE_TO_DISK_H
#include "GL/glew.h"

namespace grc::util
{
    extern bool saveTextureAsPNG(GLuint textureID, int width, int height, const char* filepath);
}
#endif //GI_RADIANCECASCADE_SAVE_TEXTURE_TO_DISK_H
