#pragma once

#include <cstdint>
#include <vector>
#include <xaudio2.h>

class TitleAudio final
{
public:
	TitleAudio() = default;
	~TitleAudio();

	TitleAudio(const TitleAudio&) = delete;
	TitleAudio& operator=(const TitleAudio&) = delete;

	bool Initialize();
	void PlayStartSE();
	void Shutdown();

private:
	IXAudio2* m_audioEngine = nullptr;
	IXAudio2MasteringVoice* m_masterVoice = nullptr;
	IXAudio2SourceVoice* m_bgmVoice = nullptr;
	IXAudio2SourceVoice* m_startVoice = nullptr;
	std::vector<int16_t> m_bgmSamples;
	std::vector<int16_t> m_startSeSamples;
};