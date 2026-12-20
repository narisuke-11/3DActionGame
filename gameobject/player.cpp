#include	<cstdint>
#include	<algorithm>
#include	<cmath>
#include	<dinput.h>
#include	"player.h"
#include    "enemy.h"
#include	"../scene/WallScene.h"	
#include	"../system/commontypes.h"
#include	"../system/Inputmanager.h"	
#include    "../system/camera.h"
#include    "../system/CShader.h"
#include	"../system/MeshManager.h"

void player::init() {

    m_srt.pos = Vector3 (0.0f, 0.0f, 0.0f);
    m_srt.scale = Vector3(0.1f, 0.1f, 0.1f);
    m_srt.rot = Vector3(0.0f, 0.0f, 0.0f);

    // 人型モデルの初期化
    m_humanMesh.Init(Color(1.0f, 0.0f, 0.0f, 1.0f));
    m_humanRenderer.Init(m_humanMesh);

    // 骨格の初期化
    m_humanSkeleton.InitBindpose();
    m_humanSkeleton.UpdatePose();
}
void player::update(uint64_t dt) {
    const float deltaSeconds = (std::min)(static_cast<float>(dt) / 1000000.0f, 0.05f);
    const float frameScale = deltaSeconds * 65.0f;

    auto& input = CInputManager::GetInstance();

    if (m_attackCooldown > 0.0f)
    {
        m_attackCooldown = (std::max)(0.0f, m_attackCooldown - deltaSeconds);
    }

    m_isAttacking = false;
    m_frameMove = Vector3(0.0f, 0.0f, 0.0f);

    if (input.IsKeyPressed(DIK_SPACE))
    {
        Attack();
    }

    float inputX = 0.0f;
    float inputZ = 0.0f;

    if (input.IsKeyPressed(DIK_W)) inputZ += 1.0f;
    if (input.IsKeyPressed(DIK_S)) inputZ -= 1.0f;
    if (input.IsKeyPressed(DIK_A)) inputX -= 1.0f;
    if (input.IsKeyPressed(DIK_D)) inputX += 1.0f;

    if (inputX != 0.0f || inputZ != 0.0f) {
        float localRadian = std::atan2(-inputX, -inputZ);
        Camera* cam = ((WallScene*)m_ownerscene)->getcamera();
        auto viewMatrix = cam->GetViewMatrix();
        float cameraForwardX = viewMatrix._13;
        float cameraForwardZ = viewMatrix._33;
        float cameraRotY = std::atan2(cameraForwardX, cameraForwardZ);
        float worldRadian = localRadian + cameraRotY;

        m_destrot.y = worldRadian;
        m_move.x -= std::sinf(worldRadian) * VALUE_MOVE_MODEL * frameScale;
        m_move.z -= std::cosf(worldRadian) * VALUE_MOVE_MODEL * frameScale;
    }

    if (input.IsKeyPressed(DIK_RIGHT)) {
        m_destrot.y = m_srt.rot.y - VALUE_ROTATE_MODEL * frameScale;
        if (m_destrot.y < -PI) m_destrot.y += PI * 2.0f;
    }

    if (input.IsKeyPressed(DIK_LEFT)) {
        m_destrot.y = m_srt.rot.y + VALUE_ROTATE_MODEL * frameScale;
        if (m_destrot.y > PI) m_destrot.y -= PI * 2.0f;
    }

    float diffrot = m_destrot.y - m_srt.rot.y;
    if (diffrot > PI) diffrot -= PI * 2.0f;
    if (diffrot < -PI) diffrot += PI * 2.0f;

    const float rotateAlpha = 1.0f - std::pow(1.0f - RATE_ROTATE_MODEL, frameScale);
    m_srt.rot.y += diffrot * rotateAlpha;
    if (m_srt.rot.y > PI) m_srt.rot.y -= PI * 2.0f;
    if (m_srt.rot.y < -PI) m_srt.rot.y += PI * 2.0f;

    m_frameMove = m_move * frameScale;
    m_srt.pos += m_frameMove;

    m_move *= std::pow(1.0f - RATE_MOVE_MODEL, frameScale);
}
void player::draw(uint64_t dt) {

	// 平行移動
	Matrix4x4 tmtx;
	tmtx = Matrix4x4::CreateTranslation(m_srt.pos.x, m_srt.pos.y, 0);

	// Z軸回転
	Matrix4x4 rmtx;
	rmtx = Matrix4x4::CreateRotationZ(m_srt.rot.z);

	// ピボット処理
	Matrix4x4 pivotmtx1;
	Matrix4x4 pivotmtx2;
	pivotmtx1 = Matrix4x4::CreateTranslation(-m_srt.pivot.x, -m_srt.pivot.y, 0);
	pivotmtx2 = Matrix4x4::CreateTranslation(m_srt.pivot.x, m_srt.pivot.y, 0);

	// 拡大縮小
	Matrix4x4 smtx;
	smtx = Matrix4x4::CreateScale(m_srt.scale.x, m_srt.scale.y, m_srt.scale.z);

	// 行列
	Matrix4x4 mtx = smtx * pivotmtx1 * rmtx * pivotmtx2 * tmtx;

}

void player::dispose() {

}

void player::Attack()
{
    if (m_attackCooldown > 0)
    {
        return;
    }

    m_isAttacking = true;
    m_attackCooldown = 30.0f / 65.0f;

    WallScene* scene = (WallScene*)m_ownerscene;
    for (auto& e : scene->getEnemies())
    {
        if (!e || e->IsDead())
        {
            continue;
        }

        Vector3 diff = e->getPos() - m_srt.pos;
        diff.y = 0.0f;

        if (diff.Length() <= m_attackRange)
        {
            e->Damage(10);
            e->Hit();
        }
    }
}
void player::UpdateSkinMatrices()
{
    std::array<Matrix4x4, CHumanSkeleton::JOINTCOUNT> skinMatrices{};

    m_humanSkeleton.UpdatePose();
    m_humanSkeleton.MakeSkinMatrix(skinMatrices);

    ShaderManager::Get<CShader>("Shader3D")->SetBoneMatrix(
        skinMatrices.data(),
        CHumanSkeleton::JOINTCOUNT
    );
}

// タイトル画面用の待機モーション
void player::UpdateIdleAnimation(float deltaTime)
{
    m_idleTimer += deltaTime;

    auto pose = m_humanSkeleton.GetPose();

    // 初期姿勢に戻す
    for (int i = 0; i < CHumanSkeleton::JOINTCOUNT; i++)
    {
        pose[i] = CHumanSkeleton::GetDefaultSRT(
            static_cast<CHumanSkeleton::JOINT>(i)
        );
    }

    // 呼吸するように上半身を動かす
    float breath = std::sinf(m_idleTimer * 2.0f);

    pose[CHumanSkeleton::JOINT_SPINE].rot.x =
        breath * 0.12f;

    // 左右の腕を揺らす
    float armSwing = std::sinf(m_idleTimer * 2.0f) * 0.25f;

    pose[CHumanSkeleton::JOINT_SHOULDER_L].rot.z = armSwing;
    pose[CHumanSkeleton::JOINT_SHOULDER_R].rot.z = -armSwing;

    // 頭を左右に動かす
    pose[CHumanSkeleton::JOINT_HEAD].rot.y =
        std::sinf(m_idleTimer * 1.0f) * 0.15f;

    // 姿勢を反映
    m_humanSkeleton.SetPose(pose);
}
