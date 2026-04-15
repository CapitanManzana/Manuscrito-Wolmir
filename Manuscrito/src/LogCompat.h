#pragma once

#ifdef __EMSCRIPTEN__
    // En SDL2/Emscripten, SDL_Log ya existe en SDL2/SDL_Log.h
    // Solo incluimos para asegurar que esté disponible
    #include <SDL2/SDL_log.h>
#endif
    
// SDL3 tiene SDL_Log, SDL_LogError directamente disponibles
// SDL2 también (incluido en SDL.h o SDL_log.h)
// No es necesario redefinir nada
