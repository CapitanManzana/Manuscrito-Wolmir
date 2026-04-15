#pragma once

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL_mixer.h>
#else
#include <SDL3/SDL_mixer.h>
#endif

#include <string>
#include <array>
#include <random>

class AudioManager {
public:
	enum MusicName
	{
		MAIN,
		MENU,
		INTRO_P1,
		INTRO_P2,
		INTRO_P3,
		INTRO_P4,
		RISER,
		FINAL_CERRAR,
		END_FINAL_CERRAR,
		FINAL_P1,
		FINAL_P2,
		FINAL_P3,
		FINAL_P4,
		DISCOVERY,
		NUM_MUSIC
	};

	enum SoundName
	{
		CHANGE_PAGE,
		PENCIL_CIRCLE,
		BUTTON,
		UV_ON,
		UV_OFF,
		PENCIL_DRAW,
		VOZ1_LIBERAR,
		VOZ2_CERRAR,
		NUM_SOUNDS
	};

	struct AudioData {
#ifdef __EMSCRIPTEN__
		Mix_Music* music;
#else
		MIX_Audio* audio;
		SDL_PropertiesID prop;
#endif
		bool doLoop;
	};
	
private:
#ifdef __EMSCRIPTEN__
	static int musicChannel;
	static Mix_Music* currentMusicPtr;
#else
	static MIX_Mixer* mixer;
	static MIX_Track* musicTrackA;
	static MIX_Track* musicTrackB;
	static MIX_Track* musicTrackC;
	static bool usingTrackA;
#endif

	static int musicLength;
	// El tiempo que se deja antes de reproducirse a si misma
	static const int musicDelta = 5;
	static float elapsedTime;
	static bool doLoop;

	static int fadeOut;

	static std::array<AudioData, NUM_MUSIC> music;
	static std::array<Mix_Chunk*, NUM_SOUNDS> sounds;

public:
	AudioManager() = default;
	~AudioManager() = default;

	static void Init();
	static void Unload();
	static void Update(float deltaTime);
	static void playSong(MusicName name);
	static void playSound(SoundName name);
	static void stopMusic();

	static MusicName currentMusic;

private:
	static void doCrossFade(MusicName audioA, MusicName audioB);
};


