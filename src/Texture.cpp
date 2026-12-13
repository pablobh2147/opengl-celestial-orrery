#include "Texture.hpp"

#include <glad/glad.h>
#include <stb_image.h>

#include <cstdio>
#include <optional>
#include <utility>

namespace orrery {

Texture::~Texture() {
   Destroy();
}

Texture::Texture(Texture&& other) noexcept : m_id(std::exchange(other.m_id, 0)) {}

Texture& Texture::operator=(Texture&& other) noexcept {
   if (this != &other) {
      Destroy();
      m_id = std::exchange(other.m_id, 0);
   }
   return *this;
}

void Texture::Bind() const noexcept {
   glActiveTexture(GL_TEXTURE0);
   glBindTexture(GL_TEXTURE_2D, m_id);
}

void Texture::Destroy() noexcept {
   if (m_id != 0) {
      glDeleteTextures(1, &m_id);
      m_id = 0;
   }
}

std::optional<Texture> Texture::LoadFromFile(const char* filepath) noexcept {
   stbi_set_flip_vertically_on_load(1);

   int width = 0, height = 0, channels = 0;
   stbi_uc* pixels = stbi_load(filepath, &width, &height, &channels, STBI_rgb);
   if (pixels == nullptr) {
      std::fprintf(stderr, "Failed to load texture '%s': %s\n", filepath, stbi_failure_reason());
      return std::nullopt;
   }

   Texture texture;
   glGenTextures(1, &texture.m_id);
   texture.Bind();

   glPixelStorei(GL_UNPACK_ALIGNMENT, 1);  // RGB rows are not padded to 4 bytes
   glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
   glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
   glGenerateMipmap(GL_TEXTURE_2D);

   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
   glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

   glBindTexture(GL_TEXTURE_2D, 0);

   stbi_image_free(pixels);

   return texture;
}

}  // namespace orrery
