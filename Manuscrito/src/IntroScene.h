#pragma once
#include "Scene.h"
#include <iostream>

class IntroScene : public Scene
{
private:
#ifdef __EMSCRIPTEN__
	const char* const INTRO_TEXT_DIR = "/assets/data/introTexts.txt";
#else
	const char* const INTRO_TEXT_DIR = "../assets/data/introTexts.txt";
#endif
	const float SHOW_TEXT_SPEED = 2;
	const int BUTTON_HEIGHT = 400;
	const int BUTTON_SIZE = 100;

	std::vector<GameObject*> texts;
	GameObject* prevText = nullptr;
	GameObject* continueButton = nullptr;
	int textsCount = 0;
	int currentText = 0;

	bool canContinue = false;

public:
	IntroScene(Game& game) : Scene(game) { }
	void Render() override;
	void Load() override;
	void Reload() override;

private:
	void loadTexts(std::istream& file, std::string& btnText);
	void nextText();
	void fadeOutText();
	void onFadeInEnd();
};

