#include "LiberarScene.h"
#include "LogCompat.h"

#include "SceneManager.h"
#include "GameObject.h"
#include "Text.h"
#include "Fader.h"
#include "Button.h"
#include "Hover.h"

#include <fstream>

using namespace std;

void LiberarScene::Load() {
#ifdef __EMSCRIPTEN__
	// En Emscripten, INTRO_TEXT_DIR ya contiene la ruta completa
	std::string fileDir = INTRO_TEXT_DIR;
#else
	std::string basePath = SDL_GetBasePath();
	if (basePath.empty()) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "¡No se pudo obtener la ruta base! %s", SDL_GetError());
		basePath = "./";
	}
	// Construye la ruta a tus fuentes
	std::string fileDir = basePath + INTRO_TEXT_DIR;
#endif

	fstream file(fileDir);
	string btonText;

	if (file.is_open()) {
		loadTexts(file, btonText);
	}
	else {
		SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Error al abrir el archivo de textos de intro");
	}

	continueButton = new GameObject("ContinueButton", 5);
	continueButton->addComponent<Transform>(Vector2D<float>(Game::WINDOW_WIDTH / 2, BUTTON_HEIGHT), 0.15);
	continueButton->addComponent<SpriteRenderer>();

	SDL_Color color = { 196, 26, 0, 255 };
	SDL_Color hoverColor = { 242, 83, 63, 255 };

	Text* t = continueButton->addComponent<Text>(btonText, color, game->baseFontCentered, 0, BUTTON_SIZE, renderer);
	continueButton->addComponent<Fader>(SHOW_TEXT_SPEED, true);
	continueButton->addComponent<Button>([this]() { fadeOutText();});
	Hover* h = continueButton->addComponent<Hover>(renderer);

	h->onEnterHover = [t, hoverColor]() { t->setColor(hoverColor); };
	h->onExitHover = [t, color]() { t->setColor(color); };

	game->gameObjects.push_back(continueButton);
	sceneObjects.push_back(continueButton);

	nextText();
}

void LiberarScene::Reload() {
	for (GameObject* g : sceneObjects) {
		Fader* f = g->getComponent<Fader>();
		if (f) {
			f->resetFade();
			g->setIsActive(false);
		}
	}

	currentText = 0;
	nextText();
	continueButton->getComponent<Fader>()->resetFade();
	continueButton->setIsActive(true);
}

void LiberarScene::Render() {

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderFillRect(renderer, nullptr);

	for (GameObject* g : sceneObjects) {
		if (g->getIsActive() && g->spriteRenderer != nullptr && g->spriteRenderer->isEnabled) {
			g->render();
		}
	}
}

void LiberarScene::loadTexts(istream& file, string& buttonText) {
	string tag;
	file >> tag >> textsCount;
	file >> tag;
	getline(file, buttonText);

	for (int i = 0; i < textsCount; i++) {
		/*
		* T0:
			Text: Febrero de 1972
			PosX: -1 -> esta en el centro
			PosY: -1 -> esta en el centro
			Size: 100
			EndText: 4000
		*/
		file >> tag; // TX:

		string text;
		float posX, posY;
		int size, endText;

		file >> tag;
		getline(file, text);
		file >> tag >> posX;
		file >> tag >> posY;
		file >> tag >> size;
		file >> tag >> endText;

		GameObject* texto = new GameObject("Texto", 3);
		SDL_Color color = { 255, 255, 255, 255 };

		// A�adimos los componentes
		if (posX == -1) {
			posX = Game::WINDOW_WIDTH / 2;
		}
		if (posY == -1) {
			posY = Game::WINDOW_HEIGHT / 2;
		}

		texto->addComponent<Transform>(Vector2D<float>(posX, posY), 0.15);
		texto->addComponent<SpriteRenderer>();
		texto->addComponent<Text>(text, color, game->baseFontCentered, endText, size, renderer);
		bool starFadeIn = true;
		Fader* f = texto->addComponent<Fader>(SHOW_TEXT_SPEED, starFadeIn);
		f->onFadeOutEnd = [this]() { nextText(); };
		f->onFadeInEnd = [this]() { onFadeInEnd(); };

		texto->setIsActive(false);

		game->gameObjects.push_back(texto);
		sceneObjects.push_back(texto);
		texts.push_back(texto);
	}
}

void LiberarScene::nextText() {
	if (currentText < textsCount) {
		if (currentText == 1) AudioManager::playSong(AudioManager::FINAL_P2);
		if (currentText == 2) AudioManager::playSong(AudioManager::FINAL_P3);
		if (currentText == 4) AudioManager::playSound(AudioManager::VOZ1_LIBERAR);

		texts[currentText]->setIsActive(true);
		prevText = texts[currentText];
		currentText++;
	}
	else {
		SceneManager::changeScene(MAIN_MENU);
	}
}

void LiberarScene::fadeOutText() {
	if (!canContinue) {
		return;
	}

	AudioManager::playSound(AudioManager::BUTTON);

	canContinue = false;
	if (currentText < textsCount) {
		Fader* f = prevText->getComponent<Fader>();
		if (f) {
			if (currentText == 4) AudioManager::playSong(AudioManager::FINAL_P4);

			f->startFadeOut();
		}
	}
	else {
		Fader* f = prevText->getComponent<Fader>();
		Fader* bf = continueButton->getComponent<Fader>();

		if (f && bf) {
			f->startFadeOut();
			bf->startFadeOut();
		}
	}
}

void LiberarScene::onFadeInEnd() {
	canContinue = true;
}