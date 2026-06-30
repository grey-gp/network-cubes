#define SDL_MAIN_USE_CALLBACKS 1
#include "SDL3/SDL_main.h"
#include <SDL3/SDL.h>
#include "app.h"

App app;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    return app.init();
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    return app.update();
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    return app.PollEvents(event);
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    app.quit();
}
