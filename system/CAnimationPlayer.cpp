#include "CAnimationPlayer.h"
#include <algorithm>
#include <cmath>

void CAnimationPlayer::SetClip(const CAnimationClip* clip)
{
    m_clip = clip;
    m_time = 0.0f;
    m_playing = false;
}

void CAnimationPlayer::Update(uint64_t deltaMicroSec)
{
    if (!m_playing || m_clip == nullptr) return;

    // マイクロ秒 → 秒。
    // ゲームループ側は uint64_t のマイクロ秒で時間を持っているので、
    // 「時間の単位が変わる場所」をここ 1 箇所に閉じ込める。
    const float delta = static_cast<float>(deltaMicroSec) / 1000000.0f;

    m_time += delta * m_speed;

    const float dur = m_clip->m_duration;
    if (dur <= 0.0f) { m_time = 0.0f; return; }

    if (m_clip->m_loop)
    {
        m_time = std::fmod(m_time, dur);
        if (m_time < 0.0f) m_time += dur;      // 逆再生（speed < 0）でも正しく回る
    }
    else
    {
        if (m_time >= dur) { m_time = dur; m_playing = false; }
        if (m_time <= 0.0f) { m_time = 0.0f; m_playing = false; }
    }
}

void CAnimationPlayer::SetTime(float t)
{
    if (m_clip == nullptr) { m_time = 0.0f; return; }
    m_time = std::clamp(t, 0.0f, m_clip->m_duration);
}

void CAnimationPlayer::StepFrame(int frames)
{
    if (m_clip == nullptr || m_clip->m_fps <= 0.0f) return;
    SetTime(m_time + static_cast<float>(frames) / m_clip->m_fps);
}

void CAnimationPlayer::Evaluate(const Pose& defaultPose, Pose& outPose) const
{
    if (m_clip == nullptr) { outPose = defaultPose; return; }
    m_clip->Evaluate(m_time, defaultPose, outPose);
}

void CAnimationPlayer::ApplyTo(CHumanSkeleton& skeleton, const Pose& defaultPose) const
{
    Pose pose{};
    Evaluate(defaultPose, pose);

    // ★ アニメーション側とスケルトンが触れ合うのはこの 1 行だけ。
    //   境界を細くしておくと、後から差し替えやすい。
    for (int j = 0; j < CAnimationClip::JOINTCOUNT; ++j)
        skeleton.GetJointSRT(static_cast<CHumanSkeleton::JOINT>(j)) = pose[j];
}
