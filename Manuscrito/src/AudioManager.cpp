#include "AudioManager.h"
#include "LogCompat.h"

using namespace std;

struct MusicSpec {
	const char* name;
	bool loop;
	int fade;
};

#ifdef __EMSCRIPTEN__
    constexpr const char* const musicBase = "/assets/music/";
    constexpr const char* const soundsBase = "/assets/sounds/";
#else
    constexpr const char* const musicBase = "../assets/music/";
    constexpr const char* const soundsBase = "../assets/sounds/";
#endif

#ifdef __EMSCRIPTEN__
int AudioManager::musicChannel = 0;
Mix_Music* AudioManager::currentMusicPtr = nullptr;
#else
MIX_Mixer* AudioManager::mixer;
MIX_Track* AudioManager::musicTrackA;
MIX_Track* AudioManager::musicTrackB;
MIX_Track* AudioManager::musicTrackC;
bool AudioManager::usingTrackA;
#endif

int AudioManager::musicLength;
float AudioManager::elapsedTime;
bool AudioManager::doLoop;

AudioManager::MusicName AudioManager::currentMusic;

int AudioManager::fadeOut = 4;

std::array<AudioManager::AudioData, AudioManager::NUM_MUSIC> AudioManager::music;
std::array<Mix_Chunk*, AudioManager::NUM_SOUNDS> AudioManager::sounds;

constexpr array<MusicSpec, AudioManager::NUM_MUSIC> musicList{
	MusicSpec{"main.mp3", 1, 5000},
	{"menu.mp3", 1, 5000},
	{"introP1.mp3", 1, 5000},
	{"introP2.mp3", 1, 5000},
	{"introP3.mp3", 1, 5000},
	{"introP4.mp3", 1, 5000},
	{"riser.mp3", 0, 5000},
	{"finalCerrar.mp3", 1, 5000},
	{"endFinalCerrar.mp3", 0, 5000},
	{"finalP1.mp3", 1, 5000},
	{"finalP2.mp3", 1, 5000},
	{"finalP3.mp3", 1, 5000},
	{"finalP4.mp3", 0, 5000},
	{"discovery.mp3", 0, 5000}
};

constexpr array<const char*, AudioManager::NUM_SOUNDS> soundsList{
	"Page.mp3",
	"Pencil.mp3",
	"Button.wav",
	"uvLight.mp3",
	"uvLightOff.mp3",
	"PencilDraw.mp3",
	"voz1.mp3",
	"voz2.mp3"
};

void AudioManager::Init() {
#ifdef __EMSCRIPTEN__
	// Inicializa SDL_mixer en SDL2
	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "No se pudo inicializar Mix_OpenAudio: %s", Mix_GetError());
		return;
	}

	// Allocates channels para los sonidos (el resto son para la musica)
	Mix_AllocateChannels(32);

	// Cargamos las canciones como Mix_Music
	for (size_t i = 0; i < musicList.size(); i++) {
		string name = musicList[i].name;
		bool loop = musicList[i].loop;

		AudioData data;
		data.music = Mix_LoadMUS(((string)musicBase + name).c_str());
		data.doLoop = loop;

		music[i] = data;
		if (data.music) SDL_Log("[AudioManager] Pista %zu. CORRECTO", i);
		else SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error loading music %s: %s", name.c_str(), Mix_GetError());
	}

	for (size_t i = 0; i < soundsList.size(); i++) {
		string name = string(soundsList[i]);
		sounds[i] = Mix_LoadWAV(((string)soundsBase + name).c_str());
		if (sounds[i]) SDL_Log("[AudioManager] Sonido %zu. CORRECTO", i);
		else SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error loading sound %s: %s", name.c_str(), Mix_GetError());
	}
#else
	// Inicializa SDL_mixer (puedes especificar formatos como OGG, MP3)
	if (!MIX_Init()) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "No se ha cargado SDL_mixer");
	}

	//Creamos el mixer
	mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
	if (!mixer) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error al crear el mixer");
	}

	// Creamos el track para la musica
	musicTrackA = MIX_CreateTrack(mixer);
	musicTrackB = MIX_CreateTrack(mixer);
	musicTrackC = MIX_CreateTrack(mixer);
	if (!musicTrackA || !musicTrackB || !musicTrackC) {
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Error al crear el musicTrack");
	}

	// Cargamos las canciones
	for (size_t i = 0; i < musicList.size(); i++) {
		string name = musicList[i].name;
		bool loop = musicList[i].loop;
		int fade = musicList[i].fade;

		AudioData data;
		data.audio = MIX_LoadAudio(mixer, ((string)musicBase + name).c_str(), true);
		data.prop = SDL_CreateProperties();
		SDL_SetNumberProperty(data.prop, MIX_PROP_PLAY_FADE_IN_MILLISECONDS_NUMBER, fade);

		data.doLoop = loop;

		music[i] = data;
		if (data.audio) SDL_Log("[AudioManager] Pista %i. CORRECTO", i);
	}

	for (size_t i = 0; i < soundsList.size(); i++) {
		string name = string(soundsList[i]);
		sounds[i] = MIX_LoadAudio(mixer, ((string)soundsBase + name).c_str(), true);
		if (sounds[i]) SDL_Log("[AudioManager] Sonido %i. CORRECTO", i);
	}

	usingTrackA = true;
#endif
}

void AudioManager::Unload() {
#ifdef __EMSCRIPTEN__
	// Libera la musica actual
	if (currentMusicPtr) {
		Mix_FreeMusic(currentMusicPtr);
		currentMusicPtr = nullptr;
	}

	// Libera todas las canciones
	for (size_t i = 0; i < music.size(); i++) {
		if (music[i].music) {
			Mix_FreeMusic(music[i].music);
			music[i].music = nullptr;
		}
	}

	// Libera todos los sonidos
	for (size_t i = 0; i < sounds.size(); i++) {
		if (sounds[i]) {
			Mix_FreeChunk(sounds[i]);
			sounds[i] = nullptr;
		}
	}

	Mix_CloseAudio();
#else
	for (size_t i = 0; i < music.size(); i++) {
		MIX_DestroyAudio(music[i].audio);
	}

	MIX_DestroyTrack(musicTrackA);
	MIX_DestroyTrack(musicTrackB);
	MIX_DestroyTrack(musicTrackC);
	MIX_DestroyMixer(mixer);
	MIX_Quit();
#endif
}

void AudioManager::Update(float deltaTime) {
	if (!doLoop) return;

	elapsedTime += deltaTime;

	if (elapsedTime > musicLength - musicDelta) {
		playSong(currentMusic);
		elapsedTime = 0; 
	}
}

void AudioManager::playSong(MusicName name) {
#ifdef __EMSCRIPTEN__
	AudioData& data = music[name];
	
	// Si ya hay musica tocando, hacemos crossfade
	if (currentMusicPtr) {
		doCrossFade(currentMusic, name);
	} else {
		// Primera cancion
		currentMusicPtr = data.music;
		Mix_PlayMusic(currentMusicPtr, data.doLoop ? -1 : 1);
		currentMusic = name;
	}

	// Nota: En SDL2_mixer, Mix_GetMusicDuration requiere SDL2 2.8.0+ y puede no estar disponible en Emscripten
	// Por ahora, usamos un estimado basado en la lista de musica o un valor fijo
	musicLength = 60; // Valor estimado por defecto
	doLoop = data.doLoop;
#else
	MIX_Track* track = usingTrackA ? musicTrackA : musicTrackB;
	AudioData& data = music[name];

	doCrossFade(currentMusic, name);

	// Calcular duración del audio en microsegundos
	double durationSamples = MIX_GetAudioDuration(data.audio);
	musicLength = durationSamples / 44100.0;
	doLoop = data.doLoop;
#endif
}

void AudioManager::doCrossFade(MusicName audioA, MusicName audioB) {
#ifdef __EMSCRIPTEN__
	AudioData& dataAudioB = music[audioB];

	// En SDL2_mixer, el crossfade es mas simple
	// Detenemos la musica actual con fade
	if (Mix_FadingMusic() != MIX_NO_FADING || Mix_PlayingMusic()) {
		Mix_FadeOutMusic(fadeOut * 1000); // fadeOut es en segundos, multiplicamos por 1000 para milisegundos
	}

	// Reproducimos la nueva musica con fade in
	Mix_FadeInMusic(dataAudioB.music, dataAudioB.doLoop ? -1 : 1, 1000); // fade in de 1 segundo
	currentMusicPtr = dataAudioB.music;
	currentMusic = audioB;
#else
	MIX_Track* newTrack = usingTrackA ? musicTrackB : musicTrackA;
	AudioData& dataAudioB = music[audioB];

	if (MIX_TrackPlaying(musicTrackA) && MIX_TrackPlaying(musicTrackB)) {

		MIX_SetTrackAudio(musicTrackC, dataAudioB.audio);
		MIX_PlayTrack(musicTrackC, dataAudioB.prop);
		// Fade out del anterior
		stopMusic();
		usingTrackA = true;
		currentMusic = audioB;
	}
	else {
		MIX_SetTrackAudio(newTrack, dataAudioB.audio);
		MIX_PlayTrack(newTrack, dataAudioB.prop);
		// Fade out del anterior
		MIX_StopTrack(usingTrackA ? musicTrackA : musicTrackB, fadeOut * 44100);
		if (MIX_TrackPlaying(musicTrackC)) MIX_StopTrack(musicTrackC, fadeOut * 44100);

		usingTrackA = !usingTrackA;
		currentMusic = audioB;
	}
#endif
}

void AudioManager::playSound(SoundName name) {
#ifdef __EMSCRIPTEN__
	if (sounds[name]) {
		Mix_PlayChannel(-1, sounds[name], 0);
	}
#else
	MIX_PlayAudio(mixer, sounds[name]);
#endif
}

void AudioManager::stopMusic() {
#ifdef __EMSCRIPTEN__
	if (Mix_PlayingMusic()) {
		Mix_FadeOutMusic(fadeOut * 1000);
	}
#else
	MIX_StopTrack(musicTrackA, fadeOut * 44100);
	MIX_StopTrack(musicTrackB, fadeOut * 44100);
#endif
}