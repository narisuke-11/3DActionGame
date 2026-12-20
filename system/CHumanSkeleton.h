#pragma once
#include "commontypes.h"
#include "transform.h"
#include <array>
#include <string.h>

class CHumanSkeleton
{
public:
    // クラス内に列挙型を定義し、名前空間の汚染を防ぐ
    enum JOINT {
        JOINT_ROOT = 0,     // 全体の基準（骨盤の位置＝メッシュ原点）
        JOINT_HIP,          // 1  腰      （親: ROOT）
        JOINT_SPINE,        // 2  背骨    （親: HIP）
        JOINT_HEAD,         // 3  頭      （親: SPINE）

        JOINT_SHOULDER_L,   // 4  左肩    （親: SPINE）
        JOINT_ELBOW_L,      // 5  左ひじ  （親: SHOULDER_L）
        JOINT_FIST_L,       // 6  左こぶし（親: ELBOW_L）

        JOINT_SHOULDER_R,   // 7  右肩    （親: SPINE）
        JOINT_ELBOW_R,      // 8  右ひじ  （親: SHOULDER_R）
        JOINT_FIST_R,       // 9  右こぶし（親: ELBOW_R）

        JOINT_THIGH_L,      // 10 左もも  （親: HIP）
        JOINT_KNEE_L,       // 11 左ひざ  （親: THIGH_L）
        JOINT_SHOE_L,       // 12 左靴    （親: KNEE_L）

        JOINT_THIGH_R,      // 13 右もも  （親: HIP）
        JOINT_KNEE_R,       // 14 右ひざ  （親: THIGH_R）
        JOINT_SHOE_R,       // 15 右靴    （親: KNEE_R）

        JOINTCOUNT          // 16
    };

    // 今回の16個の関節名
    static constexpr const char* kJointNames[] =
    {
        "JOINT_ROOT",     // 全体の基準（骨盤の位置＝メッシュ原点）
        "JOINT_HIP",          // 1  腰      （親: ROOT）
        "JOINT_SPINE",        // 2  背骨    （親: HIP）
        "JOINT_HEAD",         // 3  頭      （親: SPINE）

        "JOINT_SHOULDER_L",   // 4  左肩    （親: SPINE）
        "JOINT_ELBOW_L",      // 5  左ひじ  （親: SHOULDER_L）
        "JOINT_FIST_L",       // 6  左こぶし（親: ELBOW_L）

        "JOINT_SHOULDER_R",   // 7  右肩    （親: SPINE）
        "JOINT_ELBOW_R",      // 8  右ひじ  （親: SHOULDER_R）
        "JOINT_FIST_R",       // 9  右こぶし（親: ELBOW_R）

        "JOINT_THIGH_L",      // 10 左もも  （親: HIP）
        "JOINT_KNEE_L",       // 11 左ひざ  （親: THIGH_L）
        "JOINT_SHOE_L",       // 12 左靴    （親: KNEE_L）

        "JOINT_THIGH_R",      // 13 右もも  （親: HIP）
        "JOINT_KNEE_R",       // 14 右ひざ  （親: THIGH_R）
        "JOINT_SHOE_R",       // 15 右靴    （親: KNEE_R）
    };

    CHumanSkeleton();
    ~CHumanSkeleton() = default;

    // 起動時・インスタンス生成時に1回だけ呼ぶ：バインドポーズとその逆行列を作る
    void InitBindpose();

    // 毎フレーム呼ぶ：関節のSRTを書き換えたあとの姿勢を更新する
    void UpdatePose();

    // スキニング用の行列（シェーダに渡す配列）を生成する
    void MakeSkinMatrix(std::array<Matrix4x4, JOINTCOUNT>& outSkinMatrices) const;

    // アニメーション更新用：特定の関節のSRTを取得・変更する
    SRT& GetJointSRT(JOINT joint) { return m_JointSRT[joint]; }

    const SRT& GetJointSRT(JOINT joint) const { return m_JointSRT[joint]; }

    Matrix4x4 GetGlobalPose(JOINT joint) {
        return(m_JointGlobalposeMtx[joint]);
    }

    static const char* JointName(JOINT j) {
		return kJointNames[j];  
    }

    static int         FindJoint(const char* name) {
        for (int i = 0; i < JOINTCOUNT; ++i) {
            if (strcmp(kJointNames[i], name) == 0) {
                return i;
            }
        }
        return -1; // 見つからなければ -1
    }

    static const SRT& GetDefaultSRT(JOINT j) { 
        return s_DefaultJointSRT[j]; 
    }

    void SetPose(const std::array<SRT, JOINTCOUNT>& pose) { 
        m_JointSRT = pose; 
    }

    const std::array<SRT, JOINTCOUNT>& GetPose() const { 
        return m_JointSRT; 
    }

private:
    // インスタンス間で共有する不変データ
    static const std::array<int, JOINTCOUNT> s_JointParent;
    static const std::array<SRT, JOINTCOUNT> s_DefaultJointSRT;

    // 各インスタンスが保持する動的データ
    std::array<SRT, JOINTCOUNT> m_JointSRT;
    std::array<Matrix4x4, JOINTCOUNT> m_JointLocalposeMtx;
    std::array<Matrix4x4, JOINTCOUNT> m_JointGlobalposeMtx;
    std::array<Matrix4x4, JOINTCOUNT> m_JointInitposeMtx;
    std::array<Matrix4x4, JOINTCOUNT> m_JointInvInitposeMtx;

    // 内部ヘルパー関数
    Matrix4x4 MakeSRTMatrix(const SRT& srt) const;
};