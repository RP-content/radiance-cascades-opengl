//
// Created by rober on 11.05.2026.
//

#include "save_texture_to_disk.h"
#include <GL/gl.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <cstdint>
#include <vector>

#include "stb_image_write.h"
namespace grc::util
{
    /**
     * Speichert eine OpenGL RGBA8-Textur als PNG.
     * @param textureID  OpenGL Texture Handle
     * @param width      Breite der Textur in Pixeln
     * @param height     Höhe der Textur in Pixeln
     * @param filepath   Ausgabepfad, z.B. "output.png"
     * @return           true bei Erfolg, false bei Fehler
     */
    bool saveTextureAsPNG(GLuint textureID, int width, int height, const char* filepath)
    {
        std::vector<uint8_t> pixels(width * height * 4);

        glBindTexture(GL_TEXTURE_2D, textureID);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        glBindTexture(GL_TEXTURE_2D, 0);

        // stb_image_write erwartet den Ursprung oben-links;
        // OpenGL liefert unten-links → Zeilen umkehren
        stbi_flip_vertically_on_write(1);

        int stride = width * 4; // Bytes pro Zeile
        return stbi_write_png(filepath, width, height, 4, pixels.data(), stride) != 0;
    }
}
