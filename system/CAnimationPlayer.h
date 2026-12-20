#pragma once
#include <cstdint>
#include "CAnimationClip.h"
#include "CHumanSkeleton.h"

// =============================================================
//  CAnimationPlayer : 再生時刻を管理する係
//
//  「どんなカーブか」は CAnimationClip の仕事。
//  「いま何秒か」だけがこのクラスの仕事。役割をはっきり分ける。
//
//  クリップは所有しない（生ポインタで参照するだけ）。
//  同じクリップを複数のプレイヤーで再生できるようにするため。
//  → 段階④のブレンド（歩き↔走り）への布石でもある。
// =============================================================
class CAnimationPlayer
{
public:
    using Pose = CAnimationClip::Pose;

    void SetClip(const CAnimationClip* clip);
    const CAnimationClip* GetClip() const { return m_clip; }

    // 毎フレーム呼ぶ。deltaMicroSec はゲームループから来るマイクロ秒
    void Update(uint64_t deltaMicroSec);

    // ---- トランスポート ----
    void Play() { m_playing = true; }
    void Pause() { m_playing = false; }
    void Stop() { m_playing = false; m_time = 0.0f; }
    bool IsPlaying() const { return m_playing; }

    // ---- 時刻 ----
    float GetTime() const { return m_time; }
    void  SetTime(float t);                    // タイムラインのスクラブ用
    void  StepFrame(int frames);               // ±1フレーム送り

    float GetSpeed() const { return m_speed; }
    void  SetSpeed(float s) { m_speed = s; }

    // ---- 評価 ----
    void Evaluate(const Pose& defaultPose, Pose& outPose) const;
    void ApplyTo(CHumanSkeleton& skeleton, const Pose& defaultPose) const;

private:
    const CAnimationClip* m_clip = nullptr;
    float m_time = 0.0f;     // 秒
    float m_speed = 1.0f;
    bool  m_playing = false;
};
