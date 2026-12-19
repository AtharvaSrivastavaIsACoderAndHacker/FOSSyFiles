#include <stdlib.h>

int main(void) {
    // static linking
    system(
        "g++ main.c++ -o executables/main "
        " libraries/imgui/imgui.cpp "
        " libraries/imgui/imgui_draw.cpp "
        " libraries/imgui/imgui_tables.cpp "
        " libraries/imgui/imgui_widgets.cpp "
        " libraries/imgui/backends/imgui_impl_sdl3.cpp "
        " libraries/imgui/backends/imgui_impl_sdlgpu3.cpp "
        "-lssl -lcrypto -lSDL3"
    );
    // "-static "

    system(
        "g++ clientJustForTest.c++ -o executables/client "
        " libraries/imgui/imgui.cpp "
        " libraries/imgui/imgui_draw.cpp "
        " libraries/imgui/imgui_tables.cpp "
        " libraries/imgui/imgui_widgets.cpp "
        " libraries/imgui/backends/imgui_impl_sdl3.cpp "
        " libraries/imgui/backends/imgui_impl_sdlgpu3.cpp "
        "-lssl -lcrypto -lSDL3"
    );
    // "-static "

    system("executables/main");

    return 0;
}
