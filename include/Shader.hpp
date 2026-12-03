#include <glad/glad.h>

#include <cstdint>
#include <glm/glm.hpp>

namespace orrery {

using UniformLocation = uint32_t;

class Shader {
  private:
   uint32_t m_program = 0;

  public:
   Shader() = default;
   ~Shader() = default;

   Shader(const Shader&) = default;
   Shader& operator=(const Shader&) = default;

  public:
   // ======================== Lifecycle ========================

   bool LoadShaderProgram(const char* vertex_src, const char* fragment_src) noexcept;
   void Destroy() noexcept;

   bool IsLoaded() noexcept { return m_program != 0; }

   // ======================== Uniforms ========================

   UniformLocation GetUniformLocation(const char* name) noexcept;

   void SetUniformMat4f(UniformLocation location, const glm::mat4& matrix) noexcept;
   void SetUnifromVec3f(UniformLocation location, const glm::vec3& vector) noexcept;
   void SetUniform1f(UniformLocation location, float value) noexcept;

   // ======================== Shader Binding ========================

   void Bind() noexcept;
   static void BindDefaultProgram() noexcept;
};

}  // namespace orrery
