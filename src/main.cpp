#include <glad/glad.h>
// Glfw must be included after glad
#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>

struct ApplicationContext {
   GLFWwindow* window = nullptr;
};

bool InitializeApplicationContext(ApplicationContext& ctx) {
   if (!glfwInit()) {
      std::fprintf(stderr, "Failed to initialize GLFW\n");
      return false;
   }

   glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
   glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
   glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

   GLFWwindow* window = glfwCreateWindow(1280, 720, "Celestial Orrery", nullptr, nullptr);
   if (!window) {
      std::fprintf(stderr, "Failed to create GLFW window\n");
      glfwTerminate();
      return false;
   }
   glfwMakeContextCurrent(window);
   glfwSwapInterval(1);

   if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
      std::fprintf(stderr, "Failed to initialize GLAD\n");
      glfwDestroyWindow(window);
      glfwTerminate();
      return false;
   }

   ctx.window = window;

   return true;
}

void ApplicationLoop(ApplicationContext& ctx) {
   while (!glfwWindowShouldClose(ctx.window)) {
      glClearColor(0.02f, 0.02f, 0.06f, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);

      glfwSwapBuffers(ctx.window);
      glfwPollEvents();
   }
}

void DestroyApplicationContext(ApplicationContext& ctx) {
   glfwDestroyWindow(ctx.window);
   glfwTerminate();
}

int main() {
   ApplicationContext ctx;

   if (!InitializeApplicationContext(ctx)) {
      return EXIT_FAILURE;
   }

   ApplicationLoop(ctx);
   DestroyApplicationContext(ctx);

   return EXIT_SUCCESS;
}
