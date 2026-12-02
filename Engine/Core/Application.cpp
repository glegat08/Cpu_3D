#include <SDL3/SDL_main.h>

#include "Engine.h"

// Entry point: creates the engine, runs it and shuts it down.
int main(int argc, char* argv[])
{
    ApplicationSettings settings;
    Engine engine(settings);
    if (!engine.Initialize())
        return 1;

    engine.Run();
    engine.Shutdown();
    return 0;
}
