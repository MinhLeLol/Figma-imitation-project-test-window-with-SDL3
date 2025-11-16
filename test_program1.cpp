/* This is a basic structure of a C++ program using Skia and SDL3 OpenGL*/
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_video.h>

#include "include/core/SkAlphaType.h"
#include "include/core/SkColorType.h"
#include "include/core/SkTypes.h"
#include "include/core/SkSurface.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkSurfaceProps.h"
/* This ifdef will allow for cross flatform compatibility: Ganesh is the old architechture that work with many API like OpenGL and Vulkan.*/
/* While GRAPHITE is the new architecture that is designed to work well with modern API like Metal, Vulkan and Dawn (WebGPU)*/
#ifdef USE_SKIA_BACKEND_GANESH
    #include "include/gpu/ganesh/GrDirectContext.h"
    #include "include/gpu/ganesh/SkSurfaceGanesh.h"
    #include "include/gpu/ganesh/GrBackendSurface.h"
#elif USE_SKIA_BACKEND_GRAPHITE
    #include "include/gpu/graphite/Surface.h"
#endif

using namespace std; /* Use this to avoid typing std everytime*/

typedef struct DrawingComponents{
    #ifdef USE_BACKEND_OPENGL
        unsigned kStencilBits = 0;
        SDL_GLContext glContext;
    #endif

    #ifdef USE_SKIA_BACKEND_GRAPHITE
    #elif USE_SKIA_BACKEND_GANESH
        sk_sp<GrDirectContext> ctx;
        GrBackendRenderTarget target;
    #endif

    SDL_Window* window;

    SkCanvas* canvas;
    sk_sp<SkSurface> surface;

    sk_sp<SkSurface> intermediateSurface;
    SkCanvas * intermediateCanvas;

} MainData;

int main(int argc, char **argv){
    MainData mainData; //variable instantiation (automatic object (MainData, a struct) allocation in the memory with the identifier (mainData) to access that object)
    MainData *ptrMainData = &mainData; //Creating a pointer that point to the memory address of that object initalized above so we can access its data.
    // --- Initialize SDL ---
    if (!(SDL_Init(SDL_INIT_VIDEO))) {
        SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
        return -1;
    }

    ptrMainData->window = SDL_CreateWindow("Skia + SDL3", 800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!(ptrMainData->window)) {
        SDL_Log("Failed to create window: %s", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    ptrMainData->glContext = SDL_GL_CreateContext(ptrMainData->window);
    if (!(ptrMainData->glContext)) {
        SDL_Log("Failed to create OpenGL context: %s", SDL_GetError());
        SDL_DestroyWindow(ptrMainData->window);
        SDL_Quit();
        return -1;
    }
    return 0;
}