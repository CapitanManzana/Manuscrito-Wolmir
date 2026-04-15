#include "Hover.h"
#include "GameObject.h"

void Hover::Update(float deltaTime) {
    bool currentlyHovering = checkCursorOver();

    if (currentlyHovering) {
        if (!isHovering && onEnterHover) {
            onEnterHover(); // se ejecuta solo una vez al entrar
        }

        if (onStayHover) {
            onStayHover(); // se ejecuta constantemente mientras est� encima
        }
    }
    else {
        if (isHovering && onExitHover) {
            onExitHover(); // se ejecuta solo una vez al salir
        }
    }

    isHovering = currentlyHovering;
}

bool Hover::checkCursorOver() {
    if (!renderer) return false;

#ifdef __EMSCRIPTEN__
    // En SDL2 con RenderSetLogicalSize, las coordenadas del mouse ya están escaladas
    int mouseX_int, mouseY_int;
    SDL_GetMouseState(&mouseX_int, &mouseY_int);
    float logicalX = (float)mouseX_int;
    float logicalY = (float)mouseY_int;
#else
    // SDL3: necesita convertir de coordenadas de ventana a lógicas
    float mouseX, mouseY;
    SDL_GetMouseState(&mouseX, &mouseY);

    float logicalX, logicalY;
    SDL_RenderCoordinatesFromWindow(renderer, mouseX, mouseY, &logicalX, &logicalY);
#endif

    SDL_FRect rect = gameObject->transform->dstRect;
    return logicalX >= rect.x && logicalX <= rect.x + rect.w &&
        logicalY >= rect.y && logicalY <= rect.y + rect.h;
}
