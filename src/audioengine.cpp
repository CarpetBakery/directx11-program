#include "audioengine.h"

#include "content.h"

#include "thirdparty/stb_vorbis.c"

namespace
{
	class VoiceCallback : public IXAudio2VoiceCallback
	{
	public:
		HANDLE hBufferEndEvent;
		VoiceCallback() : hBufferEndEvent(CreateEvent(NULL, FALSE, FALSE, NULL)) {}
		~VoiceCallback() { CloseHandle(hBufferEndEvent); }

		// Called when the voice has just finished playing a contiguous audio stream.
		void OnStreamEnd() 
		{ 
			SetEvent(hBufferEndEvent);
		}

		// Unused methods are stubs
		void OnVoiceProcessingPassEnd() {}
		void OnVoiceProcessingPassStart(UINT32 SamplesRequired) {}
		void OnBufferEnd(void *pBufferContext) {}
		void OnBufferStart(void *pBufferContext) {}
		void OnLoopEnd(void *pBufferContext) {}
		void OnVoiceError(void *pBufferContext, HRESULT Error) {}
	};

	VoiceCallback voice_callback;
}

AudioEngine::AudioEngine()
	: m_initialized(false),
	  m_engine(nullptr),
	  m_master_voice(nullptr),
	  m_music_source_voice(nullptr),
	  m_pcm_music(nullptr),
	  m_pcm_music_length(0)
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
	m_hr_com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(m_hr_com) && m_hr_com != RPC_E_CHANGED_MODE)
	{
		return false;
	}

	// Create engine
	HRESULT hr = XAudio2Create(&m_engine, 0, XAUDIO2_DEFAULT_PROCESSOR);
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

	play_test();

	m_initialized = true;
	return true;
}

void AudioEngine::shutdown()
{
	if (m_music_source_voice)
	{
		m_music_source_voice->DestroyVoice();
		m_music_source_voice = nullptr;
	}
	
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

	if (m_pcm_music)
	{
		delete[] m_pcm_music;
		m_pcm_music = nullptr;
		m_pcm_music_length = 0;
	}

	if (m_hr_com == S_OK || m_hr_com == S_FALSE)
	{
		CoUninitialize();
	}
}

void AudioEngine::play_test()
{
	int error = 0;
	WAVEFORMATEX wfx{};
	XAUDIO2_BUFFER buf{};

	// -- Load vorbis file --
	stb_vorbis *vorbis = nullptr;
	
	// Load from file
	// vorbis = stb_vorbis_open_filename("../../../data/mus/foreboding.ogg", &error, nullptr);

	// Load from resource
	{
		const void *data = nullptr;
		unsigned long size = 0;
		if (Content::load_resource(IDR_FOREBODING, &data, &size))
		{
			vorbis = stb_vorbis_open_memory((const unsigned char *)data, size, &error, nullptr);
		}
	}
	
	if (!vorbis)
	{
		return;
	}

	// Decode samples to pcm
	stb_vorbis_info info = stb_vorbis_get_info(vorbis);
	int total_samples_per_channel = stb_vorbis_stream_length_in_samples(vorbis);
	m_pcm_music_length = total_samples_per_channel * info.channels;
	m_pcm_music = new int16_t[m_pcm_music_length];

	// NOTE: I assume we can do streaming by not closing the file, and reading in only a certain amount of samples with a callback.
	int decoded = stb_vorbis_get_samples_short_interleaved(vorbis, info.channels, m_pcm_music, m_pcm_music_length);
	stb_vorbis_close(vorbis);

	if (decoded <= 0)
	{
		goto failed;
	}

	wfx.wFormatTag = WAVE_FORMAT_PCM;
	wfx.nChannels = static_cast<WORD>(info.channels);
	wfx.nSamplesPerSec = info.sample_rate;
	wfx.wBitsPerSample = 16;
	wfx.nBlockAlign = (wfx.nChannels * wfx.wBitsPerSample) / 8;
	wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;

	if (FAILED(m_engine->CreateSourceVoice(&m_music_source_voice, &wfx, 0, XAUDIO2_DEFAULT_FREQ_RATIO, &voice_callback)))
	{
		goto failed;
	}

	buf.AudioBytes = static_cast<UINT32>(decoded * wfx.nBlockAlign);
	buf.pAudioData = (const BYTE *)m_pcm_music;
	// buf.Flags = XAUDIO2_END_OF_STREAM; // Don't use on infinitely looping sounds
	buf.LoopCount = XAUDIO2_LOOP_INFINITE;
	buf.LoopBegin = 0;
	buf.LoopLength = 0; // Entire buffer

	if (FAILED(m_music_source_voice->SubmitSourceBuffer(&buf)) || FAILED(m_music_source_voice->Start(0)))
	{
		m_music_source_voice->DestroyVoice();
		m_music_source_voice = nullptr;

		goto failed;
	}

	return;

failed:
	delete[] m_pcm_music;
	m_pcm_music = nullptr;
}