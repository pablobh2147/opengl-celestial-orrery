#include <glad/glad.h>

namespace orrery {

class Shader {
  private:
   uint32_t m_program = 0;

  public:
   bool LoadShaderProgram(const char* vertex_src, const char* fragment_src) noexcept;
   void Destroy() noexcept;

   bool IsLoaded() noexcept { return m_program != 0; }

   void Bind() noexcept;
};

}  // namespace orrery
