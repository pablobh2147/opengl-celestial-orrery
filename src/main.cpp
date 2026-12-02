#include <cstdlib>

#include "Application.hpp"

int main() {
   orrery::Application app;

   if (!app.Initialize()) {
      return EXIT_FAILURE;
   }

   app.Run();
   app.Shutdown();

   return EXIT_SUCCESS;
}
