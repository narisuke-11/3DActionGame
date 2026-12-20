#include "CAnimationClip.h"
#include <algorithm>
#include <cassert>
#include <cmath>

// =============================================================
//  カーブへのアクセス
// =============================================================

CAnimationCurve& CAnimationClip::Curve(int joint, Channel ch)
{
    assert(joint >= 0 && joint < JOINTCOUNT && "CAnimationClip::Curve : 関節番号が範囲外");
    return m_curves[joint][static_cast<int>(ch)];
}

const CAnimationCurve& CAnimationClip::Curve(int joint, Channel ch) const
{
    assert(joint >= 0 && joint < JOINTCOUNT && "CAnimationClip::Curve : 関節番号が範囲外");
    return m_curves[joint][static_cast<int>(ch)];
}


// =============================================================
//  SRT と Channel の対応
//
//  ここを 1 箇所にまとめておくと、
//  評価・キー打ち・カーブエディタ・JSON の 4 箇所で同じ表を使い回せる。
//  「対応表は 1 つだけ」は、地味だが効く設計原則。
// =============================================================

float CAnimationClip::GetComponent(const SRT& s, Channel ch)
{
    switch (ch)
    {
    case Channel::PosX: return s.pos.x;
    case Channel::PosY: return s.pos.y;
    case Channel::PosZ: return s.pos.z;
    case Channel::RotX: return s.rot.x;
    case Channel::RotY: return s.rot.y;
    case Channel::RotZ: return s.rot.z;
    case Channel::SclX: return s.scale.x;
    case Channel::SclY: return s.scale.y;
    case Channel::SclZ: return s.scale.z;
    default: break;
    }
    return 0.0f;
}

void CAnimationClip::SetComponent(SRT& s, Channel ch, float v)
{
    switch (ch)
    {
    case Channel::PosX: s.pos.x = v; break;
    case Channel::PosY: s.pos.y = v; break;
    case Channel::PosZ: s.pos.z = v; break;
    case Channel::RotX: s.rot.x = v; break;
    case Channel::RotY: s.rot.y = v; break;
    case Channel::RotZ: s.rot.z = v; break;
    case Channel::SclX: s.scale.x = v; break;
    case Channel::SclY: s.scale.y = v; break;
    case Channel::SclZ: s.scale.z = v; break;
    default: break;
    }
}

const char* CAnimationClip::ChannelName(Channel ch)
{
    static const char* names[CHANNELCOUNT] = {
        "PosX", "PosY", "PosZ",
        "RotX", "RotY", "RotZ",
        "SclX", "SclY", "SclZ",
    };
    const int i = static_cast<int>(ch);
    return (i >= 0 && i < CHANNELCOUNT) ? names[i] : "?";
}


// =============================================================
//  評価
// =============================================================

void CAnimationClip::Evaluate(float time, const Pose& defaultPose, Pose& outPose) const
{
    for (int j = 0; j < JOINTCOUNT; ++j)
    {
        // まず既定値（バインドポーズ）で埋める。
        // pivot はアニメートしないので、これでそのまま正しい値が入る。
        outPose[j] = defaultPose[j];

        // 9チャンネルを機械的に回す。特別扱いを作らないのがコツ。
        for (int c = 0; c < CHANNELCOUNT; ++c)
        {
            const Channel ch = static_cast<Channel>(c);
            const float   def = GetComponent(defaultPose[j], ch);

            // キーが 1 本も無いカーブは def をそのまま返してくる
            const float v = m_curves[j][c].Evaluate(time, def);

            SetComponent(outPose[j], ch, v);
        }
    }
}


// =============================================================
//  キーの打ち込み
// =============================================================

void CAnimationClip::SetKeyFromSRT(float time, int joint, const SRT& srt)
{
    if (joint < 0 || joint >= JOINTCOUNT) return;

    for (int c = 0; c < CHANNELCOUNT; ++c)
    {
        const Channel ch = static_cast<Channel>(c);
        m_curves[joint][c].SetKey(time, GetComponent(srt, ch));
    }
}

void CAnimationClip::SetKeyAllJoints(float time, const Pose& pose)
{
    for (int j = 0; j < JOINTCOUNT; ++j)
    {
        SetKeyFromSRT(time, j, pose[j]);
    }
}


// =============================================================
//  キーの削除
// =============================================================

void CAnimationClip::RemoveKeysAt(float time, int joint, float eps)
{
    if (joint < 0 || joint >= JOINTCOUNT) return;

    for (int c = 0; c < CHANNELCOUNT; ++c)
    {
        const int idx = m_curves[joint][c].FindKeyIndexAt(time, eps);
        if (idx >= 0) m_curves[joint][c].RemoveKey(idx);
    }
}

void CAnimationClip::RemoveKeysAtAllJoints(float time, float eps)
{
    for (int j = 0; j < JOINTCOUNT; ++j) RemoveKeysAt(time, j, eps);
}

void CAnimationClip::ClearJoint(int joint)
{
    if (joint < 0 || joint >= JOINTCOUNT) return;
    for (int c = 0; c < CHANNELCOUNT; ++c) m_curves[joint][c] = CAnimationCurve{};
}

void CAnimationClip::Clear()
{
    for (int j = 0; j < JOINTCOUNT; ++j) ClearJoint(j);
}


// =============================================================
//  問い合わせ（UI 用）
// =============================================================

bool CAnimationClip::HasKeyAt(float time, int joint, float eps) const
{
    if (joint < 0 || joint >= JOINTCOUNT) return false;

    for (int c = 0; c < CHANNELCOUNT; ++c)
        if (m_curves[joint][c].FindKeyIndexAt(time, eps) >= 0) return true;

    return false;
}

bool CAnimationClip::AnyKeyAt(float time, float eps) const
{
    for (int j = 0; j < JOINTCOUNT; ++j)
        if (HasKeyAt(time, j, eps)) return true;

    return false;
}

int CAnimationClip::GetTotalKeyCount() const
{
    int total = 0;
    for (int j = 0; j < JOINTCOUNT; ++j)
        for (int c = 0; c < CHANNELCOUNT; ++c)
            total += m_curves[j][c].GetKeyCount();

    return total;
}

float CAnimationClip::CalcDurationFromKeys() const
{
    float last = 0.0f;
    for (int j = 0; j < JOINTCOUNT; ++j)
    {
        for (int c = 0; c < CHANNELCOUNT; ++c)
        {
            const CAnimationCurve& curve = m_curves[j][c];
            const int n = curve.GetKeyCount();
            if (n > 0) last = std::max(last, curve.GetKey(n - 1).time);
        }
    }
    return last;
}

// キーのある時刻を集めて、昇順・重複なしにして返す。
// 9本のチャンネルが同じ時刻にキーを持つのが普通なので、必ず重複が出る。
void CAnimationClip::CollectKeyTimes(std::vector<float>& outTimes, int joint, float eps) const
{
    outTimes.clear();

    const int jbegin = (joint < 0) ? 0 : joint;
    const int jend = (joint < 0) ? JOINTCOUNT : joint + 1;
    if (jbegin < 0 || jend > JOINTCOUNT) return;

    for (int j = jbegin; j < jend; ++j)
        for (int c = 0; c < CHANNELCOUNT; ++c)
        {
            const CAnimationCurve& curve = m_curves[j][c];
            for (int k = 0; k < curve.GetKeyCount(); ++k)
                outTimes.push_back(curve.GetKey(k).time);
        }

    std::sort(outTimes.begin(), outTimes.end());

    // ★ std::unique は「隣同士が等しいか」しか見ない。
    //   ソート済みなので、eps 以内を等しいとみなす述語を渡せば
    //   ほぼ同じ時刻のキーを 1 つにまとめられる。
    auto it = std::unique(outTimes.begin(), outTimes.end(),
        [eps](float a, float b) { return std::fabs(a - b) <= eps; });

    outTimes.erase(it, outTimes.end());
}

void CAnimationClip::SetInterpAll(InterpMode mode)
{
    for (int j = 0; j < JOINTCOUNT; ++j)
        for (int c = 0; c < CHANNELCOUNT; ++c)
        {
            CAnimationCurve& curve = m_curves[j][c];
            for (int k = 0; k < curve.GetKeyCount(); ++k)
                curve.GetKey(k).interp = mode;
        }
}

// 【②】全キーの接線モードをまとめて変える
//
// ★ 2 周まわすのが肝。
//   1 周目で全部のモードを決めてから、2 周目で接線を計算する。
//   Auto は前後のキーに依存するので、モードが確定していない状態で
//   計算すると、先頭のほうのキーが古いモードの値を見てしまう。
void CAnimationClip::SetTangentAll(TangentMode mode)
{
    for (int j = 0; j < JOINTCOUNT; ++j)
        for (int ch = 0; ch < CHANNELCOUNT; ++ch)
        {
            CAnimationCurve& curve = m_curves[j][ch];

            for (int k = 0; k < curve.GetKeyCount(); ++k)
                curve.GetKey(k).tangent = mode;

            for (int k = 0; k < curve.GetKeyCount(); ++k)
                curve.RefreshTangents(k);
        }
}
