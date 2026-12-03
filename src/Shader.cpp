#include "Shader.hpp"

#include <cstdio>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>

#include "glm/fwd.hpp"

namespace orrery {

namespace {

GLuint CompileShader(GLenum type, const char* source) noexcept {
   GLuint shader = glCreateShader(type);
   glShaderSource(shader, 1, &source, nullptr);
   glCompileShader(shader);

   // Check compilation status
   GLint success = 0;
   glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
   if (success == GL_FALSE) {
      GLint max_length = 0;
      glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &max_length);

      std::vector<GLchar> info_log(max_length);
      glGetShaderInfoLog(shader, max_length, &max_length, info_log.data());

      std::cerr << "Shader compilation error:\n"
                << info_log.data() << '\n';

      glDeleteShader(shader);

      return 0;
   }

   return shader;
}

}  // namespace

// ======================== Lifecycle ========================

bool Shader::LoadShaderProgram(const char* vertex_src, const char* fragment_src) noexcept {
   if (IsLoaded()) {
      Destroy();
   }

   GLuint vertex_shader = CompileShader(GL_VERTEX_SHADER, vertex_src);
   GLuint fragment_shader = CompileShader(GL_FRAGMENT_SHADER, fragment_src);

   if (vertex_shader == 0 || fragment_shader == 0) {
      glDeleteShader(vertex_shader);
      glDeleteShader(fragment_shader);
      return false;
   }

   // Create the program object
   GLuint program = glCreateProgram();

   // Attach compiled shaders
   glAttachShader(program, vertex_shader);
   glAttachShader(program, fragment_shader);

   // Link the program
   glLinkProgram(program);

   // Check linking status
   GLint is_linked = 0;
   glGetProgramiv(program, GL_LINK_STATUS, &is_linked);
   if (is_linked == GL_FALSE) {
      GLint max_length = 0;
      glGetProgramiv(program, GL_INFO_LOG_LENGTH, &max_length);

      std::vector<GLchar> info_log(max_length);
      glGetProgramInfoLog(program, max_length, &max_length, info_log.data());

      std::cerr << "Program linking error:\n"
                << info_log.data() << '\n';

      glDeleteProgram(program);
      glDeleteShader(vertex_shader);
      glDeleteShader(fragment_shader);
      return false;
   }

   // Detach and delete shaders after linking
   glDetachShader(program, vertex_shader);
   glDetachShader(program, fragment_shader);
   glDeleteShader(vertex_shader);
   glDeleteShader(fragment_shader);

   this->m_program = program;

   return true;
}

void Shader::Destroy() noexcept {
   if (m_program != 0) {
      glDeleteProgram(m_program);
      m_program = 0;
   }
}

// ======================== Uniforms ========================

UniformLocation Shader::GetUniformLocation(const char* name) noexcept { return glGetUniformLocation(m_program, name); }

void Shader::SetUniformMat4f(UniformLocation location, const glm::mat4& matrix) noexcept { glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matrix)); }
void Shader::SetUniformVec3f(UniformLocation location, const glm::vec3& vector) noexcept { glUniform3f(location, vector.x, vector.y, vector.z); }
void Shader::SetUniform1f(UniformLocation location, float value) noexcept { glUniform1f(location, value); }

// ======================== Shader Binding ========================

void Shader::Bind() noexcept { glUseProgram(m_program); }
void Shader::BindDefaultProgram() noexcept { glUseProgram(0); }

}  // namespace orrery
