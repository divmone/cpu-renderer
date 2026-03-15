#include <iostream>
#include "core/Application.h"

int f(){
    return 10;
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow){
    Application app(hInstance);
    try {
        app.run();

    } catch (const std::exception& e) {
    std::cerr << "Exception: " << e.what() << std::endl;
} catch (...) {
    std::cerr << "Unknown exception" << std::endl;
}
    return 0;
}