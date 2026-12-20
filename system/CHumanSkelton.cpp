#include "CHumanSkeleton.h"
#include "transform.h"
#include "commontypes.h"
#include <array>

// =============================================================
//  静的データの定義（全インスタンスで共有）
// =============================================================
const std::array<int, CHumanSkeleton::JOINTCOUNT> CHumanSkeleton::s_JointParent = { {
    -1,                 // 0  ROOT        （親なし）
    JOINT_ROOT,         // 1  HIP         腰
    JOINT_HIP,          // 2  SPINE       背骨
    JOINT_SPINE,        // 3  HEAD        頭

    JOINT_SPINE,        // 4  SHOULDER_L  左肩
    JOINT_SHOULDER_L,   // 5  ELBOW_L     左ひじ
    JOINT_ELBOW_L,      // 6  FIST_L      左こぶし

    JOINT_SPINE,        // 7  SHOULDER_R  右肩
    JOINT_SHOULDER_R,   // 8  ELBOW_R     右ひじ
    JOINT_ELBOW_R,      // 9  FIST_R      右こぶし

    JOINT_HIP,          // 10 THIGH_L     左もも
    JOINT_THIGH_L,      // 11 KNEE_L      左ひざ
    JOINT_KNEE_L,       // 12 SHOE_L      左靴

    JOINT_HIP,          // 13 THIGH_R     右もも
    JOINT_THIGH_R,      // 14 KNEE_R      右ひざ
    JOINT_KNEE_R        // 15 SHOE_R      右靴
} };

const std::array<SRT, CHumanSkeleton::JOINTCOUNT> CHumanSkeleton::s_DefaultJointSRT = { {
        //  scale         rot             pos                 pivot
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(0, 0, 0),   Vector3(0, 0, 0) }, // 0: ROOT
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(0, 0, 0),   Vector3(0, 0, 0) }, // 1: HIP
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(0, 10, 0),  Vector3(0, 0, 0) }, // 2: SPINE
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(0, 40, 0),  Vector3(0, 0, 0) }, // 3: HEAD
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-20, 32, 0),Vector3(0, 0, 0) }, // 4: SHOULDER_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-7, -22, 0),Vector3(0, 0, 0) }, // 5: ELBOW_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-5, -17, 0),Vector3(0, 0, 0) }, // 6: FIST_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(20, 32, 0), Vector3(0, 0, 0) }, // 7: SHOULDER_R
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(7, -22, 0), Vector3(0, 0, 0) }, // 8: ELBOW_R
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(5, -17, 0), Vector3(0, 0, 0) }, // 9: FIST_R
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-9, 0, 0),  Vector3(0, 0, 0) }, // 10: THIGH_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-2, -38, 0),Vector3(0, 0, 0) }, // 11: KNEE_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(-1, -34, 0),Vector3(0, 0, 0) }, // 12: SHOE_L
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(9, 0, 0),   Vector3(0, 0, 0) }, // 13: THIGH_R
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(2, -38, 0), Vector3(0, 0, 0) }, // 14: KNEE_R
    { Vector3(1, 1, 1), Vector3(0, 0, 0), Vector3(1, -34, 0), Vector3(0, 0, 0) }  // 15: SHOE_R
} };

// =============================================================
//  メンバ関数の実装
// =============================================================

CHumanSkeleton::CHumanSkeleton()
{
    // コンストラクタでバインドポーズの初期値をコピー
    m_JointSRT = s_DefaultJointSRT;
}

Matrix4x4 CHumanSkeleton::MakeSRTMatrix(const SRT& srt) const
{

	return srt.GetMatrix(); // 既存のGetMatrix()を使用してSRT行列を作成する

//    Matrix4x4 pivot = Matrix4x4::CreateTranslation(-srt.pivot);
//   Matrix4x4 scale = Matrix4x4::CreateScale(srt.scale);
//    Matrix4x4 rot = 
//          Matrix4x4::CreateRotationZ(srt.rot.z * PI / 180.0f)
//        * Matrix4x4::CreateRotationY(srt.rot.y * PI / 180.0f)
//        * Matrix4x4::CreateRotationX(srt.rot.x * PI / 180.0f);
//      Matrix4x4 trans = Matrix4x4::CreateTranslation(srt.pos + srt.pivot);

    // カスタム算術ライブラリの乗算順序を維持
//    return pivot * scale * rot * trans;
}

void CHumanSkeleton::InitBindpose()
{
    for (int i = 0; i < JOINTCOUNT; i++) {
        Matrix4x4 local = MakeSRTMatrix(m_JointSRT[i]);
        int parent = s_JointParent[i];

        m_JointInitposeMtx[i] = (parent < 0) ? local : local * m_JointInitposeMtx[parent];
        m_JointInvInitposeMtx[i] = m_JointInitposeMtx[i].Invert();
    }
}

void CHumanSkeleton::UpdatePose()
{
    for (int i = 0; i < JOINTCOUNT; i++) {
        m_JointLocalposeMtx[i] = MakeSRTMatrix(m_JointSRT[i]);
        int parent = s_JointParent[i];

        m_JointGlobalposeMtx[i] = (parent < 0)
            ? m_JointLocalposeMtx[i]
            : m_JointLocalposeMtx[i] * m_JointGlobalposeMtx[parent];
    }
}

void CHumanSkeleton::MakeSkinMatrix(std::array<Matrix4x4, JOINTCOUNT>& outSkinMatrices) const
{
    for (int i = 0; i < JOINTCOUNT; i++) {
        outSkinMatrices[i] = m_JointInvInitposeMtx[i] * m_JointGlobalposeMtx[i];
    }
}