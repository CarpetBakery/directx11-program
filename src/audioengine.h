#pragma once

#include <xaudio2.h>

class AudioEngine
{
private:
	bool m_initialized;

	IXAudio2 *m_engine;
	IXAudio2MasteringVoice *m_master_voice;

public:
	AudioEngine();

	bool initialize();
	void shutdown();
};