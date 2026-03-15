add_library(core STATIC
        Window.h
        Window.cpp
        Application.cpp
        Application.h
        Renderer.cpp
        Renderer.h
        Events/Event.h
        Events/WindowCloseEvent.h
        Events/KeyDownEvent.h
        Events/KeyEvent.h
        Events/WindowCloseEvent.cpp
        mml.h
        AssetsManager.cpp
        AssetsManager.h
        Utils.h
        Model.cpp
        Model.h
        GameObject.h
        Camera.cpp
        Camera.h
        Events/MouseMoveEvent.h
        TaskSystem.cpp
        TaskSystem.h
        RenderAPI.cpp
        RenderAPI.h
        utils/glsl.h
        utils/stb_image.h
        Texture.cpp
        Texture.h
)

target_compile_options(core PRIVATE
         -mssse3 -g -Wall -march=native)
