#include "TitleAudio.h"

#include <algorithm>
#include <array>
#include <cmath>

#pragma comment(lib, "xaudio2.lib")

namespace
{
	constexpr float kPi = 3.14159265358979323846f;
	constexpr float kTwoPi = 2.0f * kPi;
	constexpr uint32_t kSampleRate = 44100;
	constexpr uint32_t kChannels = 2;
}

TitleAudio::~TitleAudio()
{
	Shutdown();
}

bool TitleAudio::Initialize()
{
	Shutdown();

	constexpr uint32_t bgmSeconds = 12;
	constexpr uint32_t bgmFrames = kSampleRate * bgmSeconds;

	if (FAILED(XAudio2Create(&m_audioEngine, 0, XAUDIO2_DEFAULT_PROCESSOR)))
	{
		return false;
	}
	if (FAILED(m_audioEngine->CreateMasteringVoice(&m_masterVoice)))
	{
		Shutdown();
		return false;
	}

	WAVEFORMATEX format{};
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = static_cast<WORD>(kChannels);
	format.nSamplesPerSec = kSampleRate;
	format.wBitsPerSample = 16;
	format.nBlockAlign = static_cast<WORD>(kChannels * sizeof(int16_t));
	format.nAvgBytesPerSec = kSampleRate * format.nBlockAlign;
	format.cbSize = 0;

	static constexpr std::array<float, 16> melodyHz = {
		146.83f, 174.61f, 196.00f, 220.00f, 261.63f, 220.00f, 196.00f, 174.61f,
		146.83f, 196.00f, 220.00f, 293.66f, 261.63f, 220.00f, 196.00f, 146.83f
	};
	m_bgmSamples.resize(static_cast<size_t>(bgmFrames) * kChannels);
	for (uint32_t frame = 0; frame < bgmFrames; ++frame)
	{
		const float time = static_cast<float>(frame) / kSampleRate;
		const int noteIndex = std::min(15, static_cast<int>(time / 0.75f));
		const float noteTime = std::fmod(time, 0.75f);
		const float attack = std::min(1.0f, noteTime / 0.08f);
		const float envelope = attack * std::exp(-noteTime * 1.45f);
		const float notePhase = kTwoPi * melodyHz[static_cast<size_t>(noteIndex)] * noteTime;
		const float pad = 0.055f * std::sin(kTwoPi * 55.0f * time) +
			0.028f * std::sin(kTwoPi * 110.0f * time);
		const float chime = 0.13f * envelope *
			(std::sin(notePhase) + 0.18f * std::sin(notePhase * 2.0f));
		const int16_t pcm = static_cast<int16_t>(
			std::clamp(pad + chime, -0.95f, 0.95f) * 32767.0f);
		m_bgmSamples[static_cast<size_t>(frame) * kChannels] = pcm;
		m_bgmSamples[static_cast<size_t>(frame) * kChannels + 1] = pcm;
	}

	constexpr float seDuration = 0.32f;
	constexpr uint32_t seFrames = static_cast<uint32_t>(kSampleRate * seDuration);
	m_startSeSamples.resize(static_cast<size_t>(seFrames) * kChannels);
	for (uint32_t frame = 0; frame < seFrames; ++frame)
	{
		const float time = static_cast<float>(frame) / kSampleRate;
		const float phase = kTwoPi * (420.0f * time +
			0.5f * (900.0f / seDuration) * time * time);
		const float fade = std::sin(kPi * time / seDuration);
		const float envelope = fade * fade;
		const float sample = 0.34f * envelope *
			(std::sin(phase) + 0.2f * std::sin(phase * 2.0f));
		const int16_t pcm = static_cast<int16_t>(
			std::clamp(sample, -0.95f, 0.95f) * 32767.0f);
		m_startSeSamples[static_cast<size_t>(frame) * kChannels] = pcm;
		m_startSeSamples[static_cast<size_t>(frame) * kChannels + 1] = pcm;
	}

	if (FAILED(m_audioEngine->CreateSourceVoice(&m_bgmVoice, &format)) ||
		FAILED(m_audioEngine->CreateSourceVoice(&m_startVoice, &format)))
	{
		Shutdown();
		return false;
	}

	XAUDIO2_BUFFER bgmBuffer{};
	bgmBuffer.Flags = XAUDIO2_END_OF_STREAM;
	bgmBuffer.AudioBytes = static_cast<UINT32>(m_bgmSamples.size() * sizeof(int16_t));
	bgmBuffer.pAudioData = reinterpret_cast<const BYTE*>(m_bgmSamples.data());
	bgmBuffer.LoopCount = XAUDIO2_LOOP_INFINITE;
	bgmBuffer.LoopLength = bgmFrames;
	if (FAILED(m_bgmVoice->SubmitSourceBuffer(&bgmBuffer)))
	{
		Shutdown();
		return false;
	}

	m_bgmVoice->SetVolume(0.48f);
	m_startVoice->SetVolume(0.55f);
	m_bgmVoice->Start(0);
	return true;
}

void TitleAudio::PlayStartSE()
{
	if (m_bgmVoice)
	{
		m_bgmVoice->Stop(0);
		m_bgmVoice->FlushSourceBuffers();
	}
	if (!m_startVoice || m_startSeSamples.empty())
	{
		return;
	}

	m_startVoice->Stop(0);
	m_startVoice->FlushSourceBuffers();

	XAUDIO2_BUFFER buffer{};
	buffer.Flags = XAUDIO2_END_OF_STREAM;
	buffer.AudioBytes = static_cast<UINT32>(m_startSeSamples.size() * sizeof(int16_t));
	buffer.pAudioData = reinterpret_cast<const BYTE*>(m_startSeSamples.data());
	if (SUCCEEDED(m_startVoice->SubmitSourceBuffer(&buffer)))
	{
		m_startVoice->Start(0);
	}
}

void TitleAudio::Shutdown()
{
	if (m_bgmVoice)
	{
		m_bgmVoice->Stop(0);
		m_bgmVoice->FlushSourceBuffers();
		m_bgmVoice->DestroyVoice();
		m_bgmVoice = nullptr;
	}
	if (m_startVoice)
	{
		m_startVoice->Stop(0);
		m_startVoice->FlushSourceBuffers();
		m_startVoice->DestroyVoice();
		m_startVoice = nullptr;
	}
	if (m_masterVoice)
	{
		m_masterVoice->DestroyVoice();
		m_masterVoice = nullptr;
	}
	if (m_audioEngine)
	{
		m_audioEngine->Release();
		m_audioEngine = nullptr;
	}
	m_bgmSamples.clear();
	m_startSeSamples.clear();
}