#pragma once
#include <array>
#include <vector>
#include <string>
#include "CAnimationCurve.h"
#include "CHumanSkeleton.h"
#include "transform.h"

// =============================================================
//  CAnimationClip : 1本のアニメーション
//
//  16関節 × 9チャンネル = 144本の CAnimationCurve を束ねたもの。
//  ほとんどのカーブはキー0本（＝空）なので、実メモリはごくわずか。
//  空のカーブは「既定値（バインドポーズ）をそのまま返す」という規則にする。
//  これを "スパース" な持ち方と呼ぶ。
//
//  ★このクラスは CHumanSkeleton の「関節数」と SRT の形しか使わない。
//   バインドポーズの値は引数で受け取る（既定値 defaultPose）。
//   こうしておくと、スケルトンの内部データに触らずに済む。
// =============================================================
class CAnimationClip
{
public:
    // ★ Channel はクラス内に入れる。
    //   "Channel" は音声・テクスチャ・通信でも使う一般的すぎる単語なので、
    //   グローバルに置くと将来ぶつかる。CHumanSkeleton::JOINT と同じ流儀。
    enum class Channel : int
    {
        PosX, PosY, PosZ,
        RotX, RotY, RotZ,
        SclX, SclY, SclZ,
        Count               // 9
    };

    static constexpr int JOINTCOUNT = CHumanSkeleton::JOINTCOUNT;          // 16
    static constexpr int CHANNELCOUNT = static_cast<int>(Channel::Count);    // 9

    // 16関節ぶんの姿勢
    using Pose = std::array<SRT, JOINTCOUNT>;

public:
    // ---- メタ情報（段階③でそのまま JSON に出す）----
    std::string m_name = "clip";
    float       m_fps = 30.0f;    // 表示とスナップ用。キーの時刻は「秒」で持つ
    float       m_duration = 2.0f;     // 秒
    bool        m_loop = true;

public:
    // ---- カーブへのアクセス ----
    CAnimationCurve& Curve(int joint, Channel ch);
    const CAnimationCurve& Curve(int joint, Channel ch) const;

    // ---- 評価 ----
    // 時刻 time のポーズを作る。
    // キーが無いチャンネルは defaultPose の値をそのまま使う。
    void Evaluate(float time, const Pose& defaultPose, Pose& outPose) const;

    // ---- キーの打ち込み ----
    void SetKeyFromSRT(float time, int joint, const SRT& srt);   // 1関節ぶん（9ch）
    void SetKeyAllJoints(float time, const Pose& pose);          // 全関節

    // ---- キーの削除 ----
    void RemoveKeysAt(float time, int joint, float eps = 1e-4f); // 指定関節の9ch
    void RemoveKeysAtAllJoints(float time, float eps = 1e-4f);
    void ClearJoint(int joint);
    void Clear();

    // ---- 問い合わせ（UI 用）----
    bool  HasKeyAt(float time, int joint, float eps = 1e-4f) const;
    bool  AnyKeyAt(float time, float eps = 1e-4f) const;
    int   GetTotalKeyCount() const;
    float CalcDurationFromKeys() const;   // 最後のキーの時刻（キーが無ければ 0）

    // キーのある時刻を集めて昇順・重複なしで返す（タイムラインの◆表示用）
    // joint に 0..15 を渡すとその関節だけ、-1 を渡すと全関節
    void CollectKeyTimes(std::vector<float>& outTimes, int joint = -1, float eps = 1e-4f) const;

    // 全キーの補間モードをまとめて変える（段階①の Step / Linear 切替用）
    void SetInterpAll(InterpMode mode);

    // 【②】全キーの接線モードをまとめて変える
    void SetTangentAll(TangentMode mode);

    // ---- SRT と Channel の対応（段階②のカーブエディタ、段階③の JSON でも使う）----
    static float       GetComponent(const SRT& srt, Channel ch);
    static void        SetComponent(SRT& srt, Channel ch, float value);
    static const char* ChannelName(Channel ch);

private:
    std::array<std::array<CAnimationCurve, CHANNELCOUNT>, JOINTCOUNT> m_curves;
};
