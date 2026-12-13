#include "Shader.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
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
void Shader::SetUniformVec4f(UniformLocation location, const glm::vec4& vector) const noexcept { glUniform4f(location, vector.x, vector.y, vector.z, vector.w); }
void Shader::SetUniform1f(UniformLocation location, float value) const noexcept { glUniform1f(location, value); }
void Shader::SetUniformBool(UniformLocation location, bool value) const noexcept { glUniform1i(location, value ? GL_TRUE : GL_FALSE); }
void Shader::SetUniformInt(UniformLocation location, int32_t value) const noexcept { glUniform1i(location, value); }

// ======================== Shader Binding ========================

void Shader::Bind() noexcept { glUseProgram(m_program); }
void Shader::BindDefaultProgram() noexcept { glUseProgram(0); }

// ======================== Shader Loading ========================

namespace {

bool LoadFileContents(const std::filesystem::path& filepath, std::string& contents_out) {
   std::ifstream is(filepath, std::ios::binary);

   if (!is.is_open()) {
      std::cerr << "Could not load file: " << filepath.string() << '\n';
      return false;
   }

   contents_out.assign(std::istreambuf_iterator<char>(is), std::istreambuf_iterator<char>());
   return true;
}

// Loads a shader, replacing its #include lines with the contents of the files
bool LoadShaderSource(const std::filesystem::path& filepath, std::string& source_out) {
   constexpr std::string_view INCLUDE = "#include \"";

   std::string contents;
   if (!LoadFileContents(filepath, contents)) return false;

   std::istringstream lines(contents);
   std::string line;
   source_out.clear();

   while (std::getline(lines, line)) {
      const std::size_t name_end = line.rfind('"');

      if (!line.starts_with(INCLUDE) || name_end < INCLUDE.size()) {
         source_out += line + '\n';
         continue;
      }

      const std::string name = line.substr(INCLUDE.size(), name_end - INCLUDE.size());
      std::string included;
      if (!LoadFileContents(filepath.parent_path() / name, included)) return false;

      source_out += included;
   }

   return true;
}

}  // namespace

bool LoadShaderFromFiles(Shader& shader, const char* vertex_path, const char* fragment_path) noexcept {
   std::string vertex_src, fragment_src;

   bool vert_load = LoadShaderSource(vertex_path, vertex_src);
   bool frag_load = LoadShaderSource(fragment_path, fragment_src);

   if (!vert_load || !frag_load) {
      return false;
   }

   Shader new_shader;

   bool shader_loaded = new_shader.LoadShaderProgram(vertex_src.c_str(), fragment_src.c_str());

   if (shader_loaded) {
      shader = std::move(new_shader);
   }

   return shader_loaded;
}

}  // namespace orrery
