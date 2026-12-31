#pragma once

#include <xaudio2.h>
#include <cstdint>

class AudioEngine
{
private:
	bool m_initialized;

	HRESULT m_hr_com;
	
	IXAudio2 *m_engine;
	IXAudio2MasteringVoice *m_master_voice;
	IXAudio2SourceVoice *m_music_source_voice;

	// Decoded PCM samples for music
	int16_t *m_pcm_music;
	int m_pcm_music_length;

public:
	AudioEngine();

	bool initialize();
	void shutdown();

	void play_test();
};