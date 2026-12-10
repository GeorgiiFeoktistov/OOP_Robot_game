#include "application/application.hpp"
#include <ctime>
#include <cstdlib>

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    Application app("controls.cfg");
    app.run();

    return 0;
}