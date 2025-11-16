//Compilation on Macos: gcc test_window.c $(pkg-config --cflags --libs sdl3) -o test

// Third pary library
#define SDL_MAIN_USE_CALLBACKS 1 /* It's hard to explain how it work briefly so it's best to read doc: but this will be the entry point for SDL3 program instead of main that work with other flatforms as well*/
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_keycode.h>

#define WINDOW_HEIGHT 480
#define WINDOW_WIDTH 640
#define MILISECONDS 1000
#define WINDOW_LEFT_LIMIT 0
#define WINDOW_RIGHT_LIMIT WINDOW_WIDTH

#define MATRIX_ROWS 4
#define MATRIX_COLUMNS 4

#define SDL_WINDOW_RESIZABLE SDL_UINT64_C(0x0000000000000020)    /*< window can be resized */

/*Note: when using callback function, SDL3 will expect to have:
+) SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
+) SDL_AppResult SDL_AppIterate(void **appstate)
+) SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
+) void SDL_AppQuit(void **appstate, SDL_AppResult result)*/


typedef struct color{
    float red;
    float green;
    float blue; //We want high-dynamic range (HDR) content and calculation of colors so float is the best for this
}Color;

typedef struct worldTransMatrix{
    float position_X;
    float position_Y;
    float position_Z;
    float matrix[MATRIX_ROWS][MATRIX_COLUMNS]; //Since the matrix never change, I made it on the stack
    float rect_vec_coordinate[4]; //This is the default vector for a transformation of an object with X, Y, Z, W, but since this is 2D, we only need X and Y with Z and W become 0 and 1 (0 depth and W = 1 for homogeneous coordiante)
    float resultVec[4]; //This will contain the result of matrix multiplication for coordinate update of the rectangle.
} worldMatrix;

typedef struct AppState{
    /*We will use this renderer to draw into window every frame*/
    SDL_Window *window;
    SDL_Renderer *renderer;
    worldMatrix mat;
    SDL_FRect rect;
} AppState;


static void updateRectPosition(void *appstate){
    AppState *as = appstate;
    for (int i = 0; i < 4; i++){ //Multiplying the world matrix 4x4 with the coordinate of rectangle 4x1 matrix 
        as->mat.resultVec[i] = 0; //Reset each row to 0 to store a new value for that calculation of that spot
        for (int j = 0; j < 4; j++){
            as->mat.resultVec[i] += (as->mat.matrix[i][j] * as->mat.rect_vec_coordinate[j]);
        }
    }
    as->mat.position_X = as->mat.resultVec[0];
    as->mat.position_Y = as->mat.resultVec[1];

    for (int i = 0; i < 4; i++){ //This is for testing if the loop above works correctly.
        printf("%f ", as->mat.resultVec[i]);
    }
    printf("\n");
    printf("rect.x: %f\n", as->rect.x);
    printf("rect.y: %f\n", as->rect.y);
    
    /* Explain for loop by chat GPT (I only ask chatgpt to code this loop, appologize for my unprofessional): 
        i = 0
        r[0] = 0
        r[0] += 1*1 -> r[0] = 1
        r[0] += 2*1 -> r[0] = 3
        r[0] += 3*1 -> r[0] = 6
        r[0] += 4*1 -> r[0] = 10

        i = 1
        r[1] = 0      <-- reset for new row
        r[1] += 5*1 -> r[1] = 5
        r[1] += 6*1 -> r[1] = 11
        r[1] += 7*1 -> r[1] = 18
        r[1] += 8*1 -> r[1] = 26
    */
}

static void draw(SDL_Renderer *renderer, void *appstate){
    AppState *as = appstate;
    Color cl1;
    cl1.red = 124.0f;
    cl1.green = 213.0f;
    cl1.blue = 69.0f;
    SDL_SetRenderDrawColorFloat(renderer, cl1.red, cl1.green, cl1.blue, SDL_ALPHA_OPAQUE_FLOAT);/*This function will set the color of drawing operations with the last paremeter is the alpha value (transparency of color):  SDL_ALPHA_OPAQUE (255) for full opaque*/

    /*Clear the window to draw color*/
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
    as->rect.x = as->mat.position_X;
    as->rect.y = as->mat.position_Y;
    SDL_RenderFillRect(renderer, &as->rect);

    /*Put the newly-cleared rendering on the screen*/
    SDL_RenderPresent(renderer);
}



/*This function will run once as the program starts, also char *argv[] and char **argv are the same, take command-line arguments*/
SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv){
    AppState *as = SDL_calloc(1, sizeof(AppState)); //Allocate enough memory for "one" AppState struct and zero-initialize it (sets all bytes to 0, every thing inside AppState be 0 or NULL)
    if (!as){
        return SDL_APP_FAILURE;
    }
    else{
        *appstate = as;
    }
    SDL_SetAppMetadata("Basic window render test", "1.0", "com.example.basic-window-render-test"); //This is optional but highly encourages by SDL3 developers and should be called as early as possible

    if (!SDL_Init(SDL_INIT_VIDEO)){ //This function will try to initialize sdl3 and return true or false based on success or fail
        SDL_Log("Failure in initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("examples/render/clear", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE, &as->window, &as->renderer)){
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(as->renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    //This function: Set a device-independent resolution and presentation mode for rendering.
    //SDL_LOGICAL_PRESENTATION_LETTERBOX: this is an enum that the rendered content is fit to the largest dimension and the other dimension is letterboxed with the clear color

    /* We are initializing a basic world transformation 4x4 matrix */
    for (int i = 0; i < MATRIX_ROWS; i++){
        for (int j = 0; j < MATRIX_COLUMNS; j++){
            if (i == j){
                as->mat.matrix[i][j] = 1.0f;
            }
            else{
                as->mat.matrix[i][j] = 0.0f;
            }
        }
    }

    //We initialize the rectangle here so we have it and can modify it later without initalize it every time we want to draw it
    as->rect.x = 100;
    as->rect.y = 100;
    as->mat.rect_vec_coordinate[0] = as->rect.x; //These values can be change later so we can make it like this right here without defining it since we will use matrix multiplication to constantly update coordinates.
    as->mat.rect_vec_coordinate[1] = as->rect.y; //Initialize Y coordiate for rectangle and save it to vector array of rectangle
    as->rect.w = 440;
    as->rect.h = 280;
    as->mat.rect_vec_coordinate[2] = 0; //The depth of rectangle will be 0 since this is 2D
    as->mat.rect_vec_coordinate[3] = 1; //1 is for homogenous coordinate
    as->mat.position_X = as->rect.x; //This will be the current X position of rectangle
    as->mat.position_Y = as->rect.y;
    
    for (int i = 0; i < 4; i++){ //Set the resultVec to 0 (this array will store the resutl of vector multiplication of 4x4 matrix and 4x1 matrix)
        as->mat.resultVec[i] = 0.0f;
    }


    printf("rect.x: %f\n", as->rect.x);
    printf("rect.y: %f\n", as->rect.y);
    printf("rect_vec_coordinate[0]: %f\n", as->mat.rect_vec_coordinate[0]);
    printf("rect_vec_coordinate[1]: %f\n", as->mat.rect_vec_coordinate[1]);

    
    return SDL_APP_CONTINUE; /*Carry on with the program */
}

/*This function runs when a new even (mouse input, keypress, ect) occurs*/
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event){
    AppState *as = appstate;
    switch (event->type){
        case SDL_EVENT_QUIT:
            return SDL_APP_SUCCESS;
            break;
        case SDL_EVENT_KEY_DOWN:{
            SDL_Keycode sym = event->key.key;
            if (sym == SDLK_A && as->mat.position_X >= 0){
                as->mat.matrix[0][3] -=5.0f;
                if (as->mat.position_X < WINDOW_LEFT_LIMIT){
                    as->mat.position_X = WINDOW_LEFT_LIMIT;
                }
                printf("X position: %f\n", as->mat.matrix[0][3]);
            }
            if (sym == SDLK_D && ((as->mat.position_X + 440) <= WINDOW_RIGHT_LIMIT)){
                as->mat.matrix[0][3] += 5.0f;
                if ((as->mat.position_X + 440) > WINDOW_RIGHT_LIMIT){
                    as->mat.position_X = WINDOW_RIGHT_LIMIT;
                }
                printf("X position: %f\n", as->mat.matrix[0][3]);
            }
        }
            break;
    }
    return SDL_APP_CONTINUE;
}

/*This function runs once per frame, and is the heart of the program.*/
SDL_AppResult SDL_AppIterate(void *appstate){
    AppState *as = appstate;
    const double now = ((double)SDL_GetTicks()) / MILISECONDS; /*Get the time passed in seconds*/
    updateRectPosition(as);
    draw(as->renderer, as);
    return SDL_APP_CONTINUE;
}

/*This function runs once at shutdow*/
void SDL_AppQuit(void *appstate, SDL_AppResult result){ /*appstate is an optional pointer provided by the app in SDL_AppInit*/
    AppState *as = appstate;
    if (as->window){
        SDL_DestroyWindow(as->window);
        as->window = NULL;
    }
    if (as->renderer){
        SDL_DestroyRenderer(as->renderer);
        as->renderer = NULL;
    }
    SDL_free(as);
}