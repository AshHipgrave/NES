#include "pch.h"
#include "Core/Core.h"
#include "Emulator.h"

#include <SDL_main.h>

int main(int argc, char* argv[])
{
    UNUSED_PARAMETER(argc);
    UNUSED_PARAMETER(argv);

    Emulator emulator;
    
    return emulator.Run() ? EXIT_SUCCESS : EXIT_FAILURE;
}