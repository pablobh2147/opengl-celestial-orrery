#include "Shader.hpp"

#include <cstdio>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <iterator>
#include <utility>
#include <vector>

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

Shader::Shader(Shader&& other) noexcept : m_program(std::exchange(other.m_program, 0)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
   if (IsLoaded()) {
      Destroy();
   }

   m_program = std::exchange(other.m_program, 0);

   return *this;
}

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

void Shader::SetUniformMat4f(UniformLocation location, const glm::mat4& matrix) const noexcept { glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matrix)); }
void Shader::SetUniformVec3f(UniformLocation location, const glm::vec3& vector) const noexcept { glUniform3f(location, vector.x, vector.y, vector.z); }
void Shader::SetUniform1f(UniformLocation location, float value) const noexcept { glUniform1f(location, value); }
void Shader::SetUniformBool(UniformLocation location, bool value) const noexcept { glUniform1i(location, value ? GL_TRUE : GL_FALSE); }
void Shader::SetUniformInt(UniformLocation location, int32_t value) const noexcept { glUniform1i(location, value); }

// ======================== Shader Binding ========================

void Shader::Bind() noexcept { glUseProgram(m_program); }
void Shader::BindDefaultProgram() noexcept { glUseProgram(0); }

// ======================== Shader Loading ========================

namespace {

bool LoadFileContents(const char* filepath, std::vector<char>& buffer_out) {
   std::ifstream is(filepath, std::ios::binary);

   if (!is.is_open()) {
      std::cerr << "Could not load file: " << filepath << '\n';
      return false;
   }

   auto buffer = std::vector<char>(std::istreambuf_iterator<char>(is), std::istreambuf_iterator<char>());
   buffer.push_back('\0');  // Null-terminate buffer
   buffer_out.swap(buffer);

   return true;
}

}  // namespace

bool LoadShaderFromFiles(Shader& shader, const char* vertex_path, const char* fragment_path) noexcept {
   std::vector<char> vertex_src, fragment_src;

   bool vert_load = LoadFileContents(vertex_path, vertex_src);
   bool frag_load = LoadFileContents(fragment_path, fragment_src);

   if (!vert_load || !frag_load) {
      return false;
   }

   Shader new_shader;

   bool shader_loaded = new_shader.LoadShaderProgram(vertex_src.data(), fragment_src.data());

   if (shader_loaded) {
      shader = std::move(new_shader);
   }

   return shader_loaded;
}

}  // namespace orrery
