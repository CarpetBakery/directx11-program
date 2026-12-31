#include "audioengine.h"

AudioEngine::AudioEngine()
	: m_initialized(false),
	m_engine(nullptr),
	m_master_voice(nullptr)
{
}

bool AudioEngine::initialize()
{
	if (m_initialized)
	{
		// Can't initialize twice
		return false;
	}
	
	// Initialize Windows COM
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
	{
		return false;
	}

	// Create engine
	hr = XAudio2Create(&m_engine, 0, XAUDIO2_DEFAULT_PROCESSOR);
	if (FAILED(hr))
	{
		return false;
	}

	// Create mastering voice
	hr = m_engine->CreateMasteringVoice(&m_master_voice);
	if (FAILED(hr))
	{
		return false;
	}

	m_initialized = true;
	return true;
}

void AudioEngine::shutdown()
{
	if (m_master_voice)
	{
		m_master_voice->DestroyVoice();
		m_master_voice = nullptr;
	}

	if (m_engine)
	{
		m_engine->Release();
		m_engine = nullptr;
	}
}
