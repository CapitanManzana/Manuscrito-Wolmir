#include "game.h"
#include "LogCompat.h"

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <emscripten.h>
#else
#include <SDL3/SDL_image.h>
#endif

#include <fstream>

#include "texture.h"
#include "GameObject.h"
#include "Button.h"
#include "Hover.h"
#include "SceneManager.h"
#include "AudioManager.h"

using namespace std;

constexpr const char* const WINDOW_TITLE = "Manuscrito Wolmir";

struct TextureSpec
{
	const char* name;
	int nrows = 1;
	int ncols = 1;
};

#ifdef __EMSCRIPTEN__
constexpr const char* const imgBase = "assets/images/";
constexpr const char* const fontBase = "assets/font/";
#else
constexpr const char* const imgBase = "../assets/images/";
constexpr const char* const fontBase = "../assets/font/";
#endif

constexpr array<TextureSpec, Game::NUM_TEXTURES> textureList{
	TextureSpec{"fondo.JPEG"},
	{"Logo.png"},
	{"Fader.jpg"},
	{"Runas.JPEG"},
	{"TablaRunas.JPEG"},
	{"Selector.png"},
	{"Marco.PNG"},
	{"Hoja1.JPEG"},
	{"Hoja5.JPEG"},
	{"Hoja6.JPEG"},
	{"Hoja8.JPEG"},
	{"Folio.PNG"},
	{"HojaVacia.png"}
};

// FUENTES
TTF_Font* Game::baseFont = nullptr;
TTF_Font* Game::baseFontCentered = nullptr;
TTF_Font* Game::manuscritoFont = nullptr;

// OBJETOS DEL JUEGO
vector<GameObject*> Game::gameObjects;

Game::Game() : exit(false)
{
#pragma region SDL INIT
	// Carga SDL y sus bibliotecas auxiliares
	SDL_Init(SDL_INIT_VIDEO);

	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error al inicializar SDL: %s", SDL_GetError());
		exit = true;
	}

	#ifdef __EMSCRIPTEN__
    if (TTF_Init() < 0) { // SDL2_ttf en web usa valores de retorno de SDL2
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't initialize TTF: %s", TTF_GetError());
    }
#else
    if (!TTF_Init()) { // Tu código original de SDL3
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't initialize TTF");
        exit = true;
    }
#endif
	

	// Inicializa SDL_mixer (puedes especificar formatos como OGG, MP3)
#ifdef __EMSCRIPTEN__
	if (Mix_Init(MIX_INIT_MP3 | MIX_INIT_OGG) == 0) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "No se ha cargado SDL_mixer");
		exit = true;
	}
#else
	if (!MIX_Init()) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "No se ha cargado SDL_mixer");
		exit = true;
	}
#endif

#ifdef __EMSCRIPTEN__
	window = SDL_CreateWindow(WINDOW_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_FULLSCREEN);
#else
	window = SDL_CreateWindow(WINDOW_TITLE, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_FULLSCREEN);
#endif

	if (window == nullptr)
		throw "window: "s + SDL_GetError();

#ifdef __EMSCRIPTEN__
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
#else
	renderer = SDL_CreateRenderer(window, nullptr);
#endif

	if (renderer == nullptr)
		throw "renderer: "s + SDL_GetError();

#pragma endregion

	// Inicializamos las variables de tiempo
	perfFrequency = SDL_GetPerformanceFrequency();
	lastTime = SDL_GetPerformanceCounter();

	// En Emscripten, SDL_GetBasePath() puede no funcionar como se espera
	// Usar rutas directas para archivos empaquetados
#ifdef __EMSCRIPTEN__
	std::string fontDir = fontBase;
	std::string imgDir = imgBase;
#else
	std::string basePath = SDL_GetBasePath();
	if (basePath.empty()) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "¿No se pudo obtener la ruta base! %s", SDL_GetError());
		basePath = "./";
	}

	// 2. Construye la ruta a tus fuentes subiendo dos niveles
	std::string fontDir = basePath + fontBase;
	std::string imgDir = basePath + imgBase;
#endif

	//Carga la fuente
	baseFont = TTF_OpenFont(((string)fontDir + "OldNewspaperTypes.ttf").c_str(), FONT_SIZE);
	if (!baseFont) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't load font: OldNewspaperTypes.ttf at %s", (fontDir + "OldNewspaperTypes.ttf").c_str());
	}
	
	#ifndef __EMSCRIPTEN__ // IMPORTANTE: #ifndef (si NO es emscripten)
	if (baseFont) TTF_SetFontWrapAlignment(baseFont, TTF_HORIZONTAL_ALIGN_LEFT);
#endif

	baseFontCentered = TTF_OpenFont(((string)fontDir + "OldNewspaperTypes.ttf").c_str(), FONT_SIZE);
	if (!baseFontCentered) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't load font: OldNewspaperTypes.ttf (centered) at %s", (fontDir + "OldNewspaperTypes.ttf").c_str());
	}
	#ifndef __EMSCRIPTEN__ // IMPORTANTE: #ifndef (si NO es emscripten)
	if (baseFontCentered) TTF_SetFontWrapAlignment(baseFontCentered, TTF_HORIZONTAL_ALIGN_LEFT);
#endif

	manuscritoFont = TTF_OpenFont(((string)fontDir + "ManuscritoWolmir2.ttf").c_str(), MANUS_FONT_SIZE);
	if (!manuscritoFont) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Couldn't load font: ManuscritoWolmir2.ttf at %s", (fontDir + "ManuscritoWolmir2.ttf").c_str());
	}

	// Carga las texturas al inicio
	for (size_t i = 0; i < textures.size(); i++) {
		try {
			auto [name, nrows, ncols] = textureList[i];
			textures[i] = new Texture(renderer, (string(imgDir) + name).c_str(), nrows, ncols);
		} catch (const std::exception& e) {
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error loading texture %zu: %s", i, e.what());
			textures[i] = nullptr;
		} catch (const std::string& e) {
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error loading texture %zu: %s", i, e.c_str());
			textures[i] = nullptr;
		} catch (...) {
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Unknown error loading texture %zu", i);
			textures[i] = nullptr;
		}
	}

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_MUL);

#ifdef __EMSCRIPTEN__
	SDL_RenderSetLogicalSize(renderer, WINDOW_WIDTH, WINDOW_HEIGHT);
#else
	SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_STRETCH);
#endif

	AudioManager::Init();

#ifdef __EMSCRIPTEN__
	cursorDefault = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_ARROW);
	cursorHand = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
#else
	cursorDefault = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
	cursorHand = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
#endif
}

Game::~Game()
{
	TTF_CloseFont(baseFont);
	TTF_CloseFont(manuscritoFont);
	TTF_CloseFont(baseFontCentered);
	baseFont = nullptr;
	manuscritoFont = nullptr;
	baseFontCentered = nullptr;

	AudioManager::Unload();

	// Elimina los objetos del juego
	for (size_t i = 0; i < gameObjects.size(); i++) {
		delete gameObjects[i];
	}

	// Elimina las texturas
	for (size_t i = 0; i < textures.size(); i++) {
		delete textures[i];
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	TTF_Quit();
	SDL_Quit();
}

void
Game::render() const
{
	SDL_RenderClear(renderer);

	currentScene->Render();

	SDL_RenderPresent(renderer);
}

void
Game::update()
{
	// 1. Obtenemos el tiempo actual
	Uint64 currentTime = SDL_GetPerformanceCounter();

	// 2. Calculamos el deltaTime en segundos
	//    (tiempo transcurrido) / (ticks por segundo)
	float deltaTime = (float)(currentTime - lastTime) / (float)perfFrequency;

	// 3. Actualizamos lastTime para el siguiente fotograma
	lastTime = currentTime;

	currentScene->Update(deltaTime);

	AudioManager::Update(deltaTime);
}

void Game::loopStep() {
    // En la web, el tiempo se mide mejor con deltas de tiempo reales 
    // en lugar de intentar controlar el inicio/fin del frame.
    handleEvents();
    update();
    render();

    prevScene = SceneManager::activeScene;
    SceneManager::applySceneChange();
    currentScene = SceneManager::activeScene;

    if (prevScene != currentScene) {
        prevScene->Reload();
    }

    if (exit) {
#ifdef __EMSCRIPTEN__
        // Es mejor dejar que el flujo termine naturalmente 
        // o usar esta función si realmente quieres cortar.
        emscripten_cancel_main_loop(); 
#endif
    }
}

void web_loop(void* arg) {
	static_cast<Game*>(arg)->loopStep();
}

void Game::run()
{
    currentScene = SceneManager::activeScene;
    currentScene->Start();

#ifdef __EMSCRIPTEN__
    // 0 = usar requestAnimationFrame (mejor rendimiento)
    // 1 = simular bucle infinito
    emscripten_set_main_loop_arg(web_loop, this, 0, 1);
#else
    const Uint32 frameDelay = 1000 / FRAME_RATE;
    while (!exit) {
        Uint32 frameStart = SDL_GetTicks();
        loopStep(); // Llama a la lógica común
        
        Uint32 frameTime = SDL_GetTicks() - frameStart;
        if (frameDelay > frameTime) {
            SDL_Delay(frameDelay - frameTime);
        }
    }
#endif
}

void
Game::handleEvents()
{
	SDL_Event event;

	// Only quit is handled directly, everything else is delegated
	while (SDL_PollEvent(&event)) {

#ifdef __EMSCRIPTEN__
		if (event.type == SDL_QUIT)
#else
		if (event.type == SDL_EVENT_QUIT)
#endif
			exit = true;
#ifdef __EMSCRIPTEN__
		if (event.type == SDL_MOUSEMOTION) {
			// En SDL2 con RenderSetLogicalSize, los coordenadas ya vienen escalados
			float mouseX = event.motion.x;
			float mouseY = event.motion.y;
			SDL_FPoint mousePoint = { mouseX, mouseY };
#else
		if (event.type == SDL_EVENT_MOUSE_MOTION) {
			float mouseX = event.motion.x;
			float mouseY = event.motion.y;

			float logicalX, logicalY;
			SDL_RenderCoordinatesFromWindow(renderer, mouseX, mouseY, &logicalX, &logicalY);
			SDL_FPoint mousePoint = { logicalX, logicalY };
#endif

			bool cursorOverClickable = false;

			for (GameObject* go : currentScene->sceneObjects) {
				if (go->getIsActive()) {
					Button* bt = go->getComponent<Button>();

					if (bt != nullptr && bt->isEnabled) {
						Transform* t = go->getComponent<Transform>();

#ifdef __EMSCRIPTEN__
					if (SDL_PointInFRect(&mousePoint, &t->dstRect)) {
#else
					if (SDL_PointInRectFloat(&mousePoint, &t->dstRect)) {
#endif
							cursorOverClickable = true;
							break;
						}
					}
				}
			}

			if (cursorOverClickable)
				SDL_SetCursor(cursorHand);
			else
				SDL_SetCursor(cursorDefault);
		}

#ifdef __EMSCRIPTEN__
		if (event.type == SDL_MOUSEBUTTONDOWN) {
			// En SDL2 con RenderSetLogicalSize, los coordenadas ya vienen escalados
			float mouseX = event.button.x;
			float mouseY = event.button.y;
			SDL_FPoint mousePoint = { mouseX, mouseY };
#else
		if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
			float mouseX = event.button.x;
			float mouseY = event.button.y;

			float logicalX, logicalY;

			SDL_RenderCoordinatesFromWindow(renderer, mouseX, mouseY, &logicalX, &logicalY);
			SDL_FPoint mousePoint = { logicalX, logicalY };
#endif

			for (GameObject* go : currentScene->sceneObjects) {
				if (go->getIsActive()) {
					Button* bt = go->getComponent<Button>();

					if (bt != nullptr && bt->isEnabled) {
						Transform* t = go->getComponent<Transform>();

#ifdef __EMSCRIPTEN__
					if (SDL_PointInFRect(&mousePoint, &t->dstRect)) {
#else
					if (SDL_PointInRectFloat(&mousePoint, &t->dstRect)) {
#endif
							bt->onClick();
						}
					}
				}
			}
		}

		currentScene->HandleEvents(event);
	}
}
