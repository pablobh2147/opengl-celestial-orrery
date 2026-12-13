#pragma once

#include <cstdint>
#include <optional>

namespace orrery {

class Texture {
  private:
   uint32_t m_id = 0;

   Texture() = default;  // use LoadFromFile

  public:
   ~Texture();

   Texture(const Texture&) = delete;
   Texture& operator=(const Texture&) = delete;
   Texture(Texture&&) noexcept;
   Texture& operator=(Texture&&) noexcept;

   void Bind() const noexcept;

   void Destroy() noexcept;

  public:
   static std::optional<Texture> LoadFromFile(const char* filepath) noexcept;
};

}  // namespace orrery
