#include <stdlib.h>

int main(void) {
    // static linking
    system(
        "x86_64-w64-mingw32-g++ main.c++ -o executables/main.exe "
        " libraries/imgui/imgui.cpp "
        " libraries/imgui/imgui_draw.cpp "
        " libraries/imgui/imgui_tables.cpp "
        " libraries/imgui/imgui_widgets.cpp "
        " libraries/imgui/backends/imgui_impl_sdl3.cpp "
        " libraries/imgui/backends/imgui_impl_sdlgpu3.cpp "
        "-L/usr/x86_64-w64-mingw32/lib64 -lSDL3"
        "-static -static-libgcc -static-libstdc++ "
        "-Wl,--whole-archive -lssl -lcrypto -Wl,--no-whole-archive "
        "-lws2_32 -lcrypt32 -ladvapi32 -lbcrypt"
    );

    system(
        "x86_64-w64-mingw32-g++ clientJustForTest.c++ -o executables/client.exe "
        " libraries/imgui/imgui.cpp "
        " libraries/imgui/imgui_draw.cpp "
        " libraries/imgui/imgui_tables.cpp "
        " libraries/imgui/imgui_widgets.cpp "
        " libraries/imgui/backends/imgui_impl_sdl3.cpp "
        " libraries/imgui/backends/imgui_impl_sdlgpu3.cpp "
        "-L/usr/x86_64-w64-mingw32/lib64 -lSDL3"
        "-static -static-libgcc -static-libstdc++ "
        "-Wl,--whole-archive -lssl -lcrypto -Wl,--no-whole-archive "
        "-lws2_32 -lcrypt32 -ladvapi32 -lbcrypt"
    );

    return 0;
}
