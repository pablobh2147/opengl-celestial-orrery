#include <glad/glad.h>

namespace orrery {

GLuint CompileShader(GLenum type, const char* source) noexcept;

GLuint CreateShaderProgram(const char* vertex_src, const char* fragment_src) noexcept;

}  // namespace orrery
