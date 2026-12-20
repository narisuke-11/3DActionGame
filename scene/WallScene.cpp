#include <memory>
#include <string>
#include <array>
#include <cstdint>
#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <string_view>
#include <utility>
#include <vector>
#include <cmath>
#include "../scene/WallScene.h"
#include "../system/CShader.h"
#include "../system/MeshManager.h"
#include "../system/CStaticMesh.h"
#include "../system/CStaticMeshRenderer.h"
#include "../system/renderer.h"
#include "../system/transform.h"
#include "../system/C3DShape.h"
#include "../system/commontypes.h"
#include "../system/PlaneDrawer.h"
#include "../system/imgui/imgui.h"
#include "../system/DebugUI.h"
#include "../system/CPlane.h"
#include "../system/collision.h"
#include "../system/BoxDrawer.h"
#include "../system/SphereDrawer.h"
#include "../system/CPolar3D.h"
#include "../gameobject/player.h"
#include "../gameobject/field.h"
#include "../gameobject/wall.h"
#include "../system/Inputmanager.h"
// 無名名前空間
namespace {

	struct Load3DInfo {
		std::string meshid{};
		std::string filename;
		std::string texdirectoryname;
		Load3DInfo(std::string id,std::string p1, std::string p2) {
			meshid = id;
			filename = p1;
			texdirectoryname = p2;
		}
	};

	std::string getfilename(std::string_view filestring) {
		auto u8name = std::filesystem::path(filestring).filename().u8string();
        return { reinterpret_cast<const char*>(u8name.data()), u8name.size() };
	}

	std::array<Load3DInfo, 3> g_loadmodel =
	{
			Load3DInfo(
				"player.obj",
				"assets/model/monster/player.obj",			// モデル名
				"assets/model/monster/"),					// テクスチャのパス

			Load3DInfo(
				"car001.x",
				"assets/model/car001.x",			// モデル名
				"assets/model/"),					// テクスチャのパス

			Load3DInfo(
				"goal.fbx",
				"assets/model/goal.fbx",			// モデル名
				"assets/model/"),					// テクスチャのパス
	};

	// 壁のパラメータ
	float g_wallheight = 100.0f;				// 高さ
	float g_wallwidth = 200.0f;					// 幅1
	float g_wallrotationy = 0.0f;				// Y軸回転角度
	Vector3	g_wallposition={0,0,0};				// 壁の位置

	

	// 衝突した壁データ
	struct WallCollision {
		WallData walldata;			// 壁データ	
		Vector3 penetration;		// 侵入ベクトル
		Vector3 sliding;			// 壁摺りベクトル
		Vector3 intersectionPoint;	// 交点（最近接点）
	};

	// 壁群データ
	std::vector<WallData> g_Walls{};

	// 壁群と当たり判定を行う（壁と球のあたり判定を行う）
	std::vector<WallCollision> checkWallCollision(
		std::vector<WallData>& walldatas,		// 当たり判定の対象壁情報
		float radius,				// 球の半径
		Vector3 pos,				// 現在位置 	
		Vector3 velocity)			// 速度ベクトル
	{
		// 衝突している壁
		std::vector<WallCollision> hitwalls{};

		// 次の場所を求める
		Vector3 nextpos = pos + velocity;

		// 平面と球の距離を求める
		for (auto& wall : walldatas)
		{
			PLANEINFO pi = wall.plane.GetPlaneInfo(); // 壁の平面方程式を取得
			// 壁と中心座標の距離を求める（法線ベクトルを正規化しているので可能）
			float lng = pi.plane.a * nextpos.x + pi.plane.b * nextpos.y + pi.plane.c * nextpos.z + pi.plane.d;

			if (fabs(lng) < radius)
				// 半径以内なら衝突している可能性があるので　精密に判定する
			{
				// OOBと球の当たり判定を行う(奥行を持たせて考えるという事（今は Z=2.0 固定）)
				GM31::GE::Collision::BoundingBoxOBB obb;
				obb = GM31::GE::Collision::SetOBB(wall.rot, wall.pos, wall.width, wall.height, 2.0f);

				// 球の定義
				GM31::GE::Collision::BoundingSphere sphere(nextpos, radius);

				// 球とOBBの当たり判定
				bool sts = GM31::GE::Collision::CollisionSphereOBB(
					sphere,
					obb);

				// 衝突したので壁衝突したデータを作成
				if (sts) {

					WallCollision wallcollision; // 衝突した壁の詳細情報

					wallcollision.walldata = wall;					// 壁データ
					wallcollision.penetration = Vector3(0, 0, 0);	// 侵入ベクトル
					wallcollision.sliding = Vector3(0, 0, 0);		// 壁擦りベクトル

					ClosestPtPointOBB(sphere.center, obb, wallcollision.intersectionPoint);		// 最近接点を求める
					hitwalls.push_back(wallcollision);				// ヒットした壁を追加
				}
			}
		}

		return hitwalls;
	}

	// ローカルBSをワールドBSにする
	GM31::GE::Collision::BoundingSphere transformBSphere(
	const GM31::GE::Collision::BoundingSphere& localSphere, const SRT& transform)
	{
		GM31::GE::Collision::BoundingSphere worldSphere;

		// 中心座標を変換
		worldSphere.center = Vector3::Transform(localSphere.center, transform.GetMatrix());

		// 半径をスケール（XYZのうち最も大きいスケール値を掛ける）
		float maxScale = std::max({ transform.scale.x, transform.scale.y, transform.scale.z });
		worldSphere.radius = localSphere.radius * maxScale;

		return worldSphere;
	}
}

namespace {
	float CatmullRomComponent(float p0, float p1, float p2, float p3, float t)
	{
		const float t2 = t * t;
		const float t3 = t2 * t;
		return 0.5f * ((2.0f * p1) + (-p0 + p2) * t +
			(2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
			(-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
	}

	Vector3 CatmullRom(const Vector3& p0, const Vector3& p1,
		const Vector3& p2, const Vector3& p3, float t)
	{
		return Vector3(
			CatmullRomComponent(p0.x, p1.x, p2.x, p3.x, t),
			CatmullRomComponent(p0.y, p1.y, p2.y, p3.y, t),
			CatmullRomComponent(p0.z, p1.z, p2.z, p3.z, t));
	}

	template <std::size_t Count>
	Vector3 SampleClosedCatmullRom(const std::array<Vector3, Count>& points, float phase)
	{
		const float normalized = phase - std::floor(phase);
		const float scaled = normalized * static_cast<float>(Count);
		const int segment = static_cast<int>(std::floor(scaled));
		const float t = scaled - static_cast<float>(segment);
		const int count = static_cast<int>(Count);
		const int i0 = (segment + count - 1) % count;
		const int i1 = segment % count;
		const int i2 = (segment + 1) % count;
		const int i3 = (segment + 2) % count;
		return CatmullRom(points[i0], points[i1], points[i2], points[i3], t);
	}
}

WallScene::WallScene()
{
	PlaneDrawerInit();
}

void WallScene::UpdateTitleScene(float deltaSeconds)
{
	const float dt = std::clamp(deltaSeconds, 0.0f, 0.05f);
	m_titleElapsed += dt;
	m_titleTimer += dt;
	if (m_titleTimer >= 0.72f)
	{
		m_titleTimer = std::fmod(m_titleTimer, 0.72f);
		m_showStartText = !m_showStartText;
	}

	static const std::array<Vector3, 8> cameraPoints = {
		Vector3(-28.0f, 72.0f, -405.0f), Vector3(-40.0f, 70.0f, -395.0f),
		Vector3(-36.0f, 68.0f, -380.0f), Vector3(-18.0f, 72.0f, -372.0f),
		Vector3(0.0f, 76.0f, -370.0f), Vector3(18.0f, 72.0f, -375.0f),
		Vector3(36.0f, 69.0f, -390.0f), Vector3(22.0f, 73.0f, -405.0f)
	};
	const float cameraPhase = std::fmod(m_titleElapsed / 22.0f, 1.0f);
	m_camera.SetPosition(SampleClosedCatmullRom(cameraPoints, cameraPhase));
	m_camera.SetLookat(Vector3(0.0f, 84.0f, 0.0f));

}

void WallScene::DrawTitleBackdrop()
{
	auto drawBox = [this](const Vector3& position, const Vector3& scale,
		float rotationZ, const Color& color)
	{
		Matrix4x4 world = Matrix4x4::CreateScale(scale) *
			Matrix4x4::CreateRotationZ(rotationZ) *
			Matrix4x4::CreateTranslation(position);
		m_titleBox->Draw(world, color);
	};

	drawBox(Vector3(0.0f, 150.0f, 580.0f), Vector3(1800.0f, 1000.0f, 12.0f),
		0.0f, Color(0.27f, 0.35f, 0.43f, 1.0f));
	drawBox(Vector3(0.0f, -9.0f, 0.0f), Vector3(420.0f, 16.0f, 300.0f),
		0.0f, Color(0.38f, 0.42f, 0.45f, 1.0f));
}

void WallScene::DrawTitleGolem()
{
	const float breathe = std::sinf(m_titleElapsed * 1.7f) * 2.0f;
	const float armSwing = std::sinf(m_titleElapsed * 1.4f) * 0.08f;
	const Color stone(0.62f, 0.67f, 0.69f, 1.0f);
	const Color stoneLight(0.78f, 0.81f, 0.79f, 1.0f);
	const Color bronze(0.76f, 0.43f, 0.20f, 1.0f);
	const Color gold(1.0f, 0.77f, 0.35f, 1.0f);
	const Color energy(0.40f, 0.97f, 1.0f, 1.0f);

	auto drawBox = [this](const Vector3& position, const Vector3& scale,
		float rotationZ, const Color& color)
	{
		Matrix4x4 world = Matrix4x4::CreateScale(scale) *
			Matrix4x4::CreateRotationZ(rotationZ) *
			Matrix4x4::CreateTranslation(position);
		m_titleBox->Draw(world, color);
	};
	auto drawSphere = [this](const Vector3& position, const Vector3& scale,
		const Color& color)
	{
		Matrix4x4 world = Matrix4x4::CreateScale(scale) *
			Matrix4x4::CreateTranslation(position);
		m_titleSphere->Draw(world, color);
	};

	drawBox(Vector3(0.0f, 82.0f + breathe, 0.0f), Vector3(52.0f, 62.0f, 34.0f),
		0.0f, stone);
	drawBox(Vector3(0.0f, 82.0f + breathe, -19.0f), Vector3(31.0f, 32.0f, 8.0f),
		0.0f, bronze);
	drawSphere(Vector3(0.0f, 140.0f + breathe, 0.0f), Vector3(30.0f, 28.0f, 26.0f),
		stoneLight);
	drawBox(Vector3(0.0f, 157.0f + breathe, 0.0f), Vector3(28.0f, 9.0f, 30.0f),
		0.0f, bronze);

	drawSphere(Vector3(-10.0f, 143.0f + breathe, -23.0f), Vector3(5.0f, 4.0f, 3.0f), energy);
	drawSphere(Vector3(10.0f, 143.0f + breathe, -23.0f), Vector3(5.0f, 4.0f, 3.0f), energy);
	drawSphere(Vector3(0.0f, 87.0f + breathe, -25.0f), Vector3(11.0f, 11.0f, 5.0f), gold);

	drawSphere(Vector3(-48.0f, 111.0f + breathe, 0.0f), Vector3(22.0f, 22.0f, 22.0f), bronze);
	drawSphere(Vector3(48.0f, 111.0f + breathe, 0.0f), Vector3(22.0f, 22.0f, 22.0f), bronze);
	drawBox(Vector3(-55.0f, 74.0f + breathe, 0.0f), Vector3(22.0f, 54.0f, 24.0f),
		armSwing, stone);
	drawBox(Vector3(55.0f, 74.0f + breathe, 0.0f), Vector3(22.0f, 54.0f, 24.0f),
		-armSwing, stone);
	drawSphere(Vector3(-55.0f, 43.0f + breathe, -1.0f), Vector3(16.0f, 14.0f, 16.0f), stoneLight);
	drawSphere(Vector3(55.0f, 43.0f + breathe, -1.0f), Vector3(16.0f, 14.0f, 16.0f), stoneLight);
	drawBox(Vector3(-19.0f, 24.0f, 0.0f), Vector3(23.0f, 40.0f, 27.0f), 0.0f, stone);
	drawBox(Vector3(19.0f, 24.0f, 0.0f), Vector3(23.0f, 40.0f, 27.0f), 0.0f, stone);
	drawBox(Vector3(-20.0f, 5.0f, -7.0f), Vector3(33.0f, 12.0f, 43.0f), 0.0f, bronze);
	drawBox(Vector3(20.0f, 5.0f, -7.0f), Vector3(33.0f, 12.0f, 43.0f), 0.0f, bronze);
}

void WallScene::update(uint64_t deltatime)
{
	const float gameplayDeltaSeconds = (std::min)(static_cast<float>(deltatime) / 1000000.0f, 0.05f);

	// タイトル画面
	if (m_Title)
	{
		// The main loop supplies microseconds; convert once to seconds for stable timing.
		const float deltaSeconds = static_cast<float>(deltatime) / 1000000.0f;
		UpdateTitleScene(deltaSeconds);

		// SPACEキーでゲーム開始
		auto& input = CInputManager::GetInstance();

		if (input.IsKeyPressed(DIK_SPACE))
		{
			m_titleAudio.PlayStartSE();
			m_camera.SetPosition(Vector3(0.0f, 50.0f, -300.0f));
			m_camera.SetLookat(Vector3(0.0f, 0.0f, 0.0f));
			m_gameplayCameraInitialized = false;
			m_Title = false;
		}

		 return;
	}

	
	// プレイヤ更新
	m_player->update(deltatime);


	// プレイヤ位置を敵へ渡す
	for (auto& enemy : m_enemies)
	{
		enemy->setPlayerPos(
			m_player->getPos()
		);

		enemy->update(deltatime);
	}

	// 死亡した敵を削除してスコア加算
	for (auto it = m_enemies.begin(); it != m_enemies.end(); )
	{
		if ((*it)->IsDead())
		{
			// 敵1体撃破につき100点
			m_score += 100;

			// 敵を削除
			it = m_enemies.erase(it);
		}
		else
		{
			it++;
		}
	}

	std::vector<WallData> walldatas;

	for (auto& w : m_walls)
	{
		WallData wd;

		wd.height = w->getheight();
		wd.width = w->getwidth();
		wd.plane = w->getEquation();

		wd.pos = w->getSRT().pos;
		wd.rot = w->getSRT().rot;
		wd.pwallobj = w.get();

		walldatas.push_back(wd);
	}

	std::vector<WallCollision> playerHit =
		checkWallCollision(
			walldatas,
			10.0f,
			m_player->getPos(),
			m_player->getVel());

	if (!playerHit.empty())
	{
		SRT srt = m_player->getSRT();
		srt.pos -= m_player->getVel();

		m_player->setSRT(srt);
	}

//==============================
// 敵全員と壁の当たり判定
//==============================
	for (auto& enemy : m_enemies)
	{
		std::vector<WallCollision> enemyHit =
			checkWallCollision(
				walldatas,
				10.0f,
				enemy->getPos(),
				enemy->getVel());

		if (!enemyHit.empty())
		{
			SRT srt = enemy->getSRT();

			// 壁の手前へ戻す
			srt.pos -= enemy->getVel();

			enemy->setSRT(srt);

			// 回避開始
			if (enemy->GetAvoidTime() <= 0.0f)
			{
				enemy->StartAvoid();
			}
		}
	}


	// プレイヤ-の高さ補正
	{
		GM31::GE::Collision::BoundingSphere bs =
			transformBSphere(
				m_localbsplayer,
				m_player->getSRT()
			);

		float height =
			m_field->GetHeight2(bs.center);


		SRT srt = m_player->getSRT();

		srt.pos.y = height;

		m_player->setSRT(srt);
	}


	// 敵の高さ補正
	{
		for (auto& enemy : m_enemies)
		{
			GM31::GE::Collision::BoundingSphere bs =
				transformBSphere(
					m_localbsplayer,
					enemy->getSRT()
				);

			float height =
				m_field->GetHeight2(bs.center);

			SRT srt = enemy->getSRT();

			srt.pos.y = height;

			enemy->setSRT(srt);
		}
	}

	UpdateGameplayCamera(gameplayDeltaSeconds);

	Vector3 playerPos = m_player->getPos();

	float dx = playerPos.x - m_goalPos.x;
	float dz = playerPos.z - m_goalPos.z;

	float distance = sqrtf(dx * dx + dz * dz);

	if (distance < m_goalRadius)
	{
		m_gameClear = true;
	}


}

void WallScene::UpdateGameplayCamera(float deltaSeconds)
{
    const Vector3 playerPos = m_player->getPos();
    const Vector3 targetPosition = playerPos + Vector3(0.0f, 50.0f, -300.0f);
    const Vector3 targetLookat = playerPos;

    if (!m_gameplayCameraInitialized)
    {
        m_gameplayCameraPosition = m_camera.GetPosition();
        m_gameplayCameraLookat = m_camera.GetLookat();
        m_gameplayCameraInitialized = true;
    }

    const float followAlpha = 1.0f - std::exp(-6.0f * deltaSeconds);
    m_gameplayCameraPosition += (targetPosition - m_gameplayCameraPosition) * followAlpha;
    m_gameplayCameraLookat += (targetLookat - m_gameplayCameraLookat) * followAlpha;
    m_camera.SetPosition(m_gameplayCameraPosition);
    m_camera.SetLookat(m_gameplayCameraLookat);
}
void WallScene::DrawAttackRange()
{
	Vector3 center = m_player->getPos();

	const int segments = 32;
	const float radius = m_player->GetAttackRange();

	// 通常：赤
	// 攻撃中：黄色
	Color rangeColor;

	if (m_player->IsAttacking())
	{
		rangeColor = Color(1, 1, 0, 1);
	}
	else
	{
		rangeColor = Color(1, 0, 0, 1);
	}

	for (int i = 0; i < segments; i++)
	{
		float angle1 = (2.0f * PI * i) / segments;
		float angle2 = (2.0f * PI * (i + 1)) / segments;

		Vector3 p1(
			center.x + cosf(angle1) * radius,
			center.y + 1.0f,
			center.z + sinf(angle1) * radius
		);

		Vector3 p2(
			center.x + cosf(angle2) * radius,
			center.y + 1.0f,
			center.z + sinf(angle2) * radius
		);

		Segment line(p1, p2);

		line.SetWidth(2);

		line.Draw(
			Matrix4x4::Identity,
			rangeColor
		);
	}

}

void WallScene::draw(uint64_t deltatime)
{
	m_camera.Draw();

	if (m_Title)
	{
		const LIGHT normalLight = Renderer::GetLight();
		LIGHT titleLight = normalLight;
		titleLight.Ambient = Color(0.68f, 0.70f, 0.74f, 1.0f);
		Renderer::SetLight(titleLight);
		BoxDrawerSetAmbientFactor(0.70f);
		SphereDrawerSetAmbientFactor(0.70f);
		DrawTitleBackdrop();
		DrawTitleGolem();
		BoxDrawerSetAmbientFactor(0.0f);
		SphereDrawerSetAmbientFactor(0.0f);
		Renderer::SetLight(normalLight);
		SphereDrawerDrawShadow(78.0f, -0.5f, 0.0f, 0.0f, Color(0.12f, 0.10f, 0.08f, 0.42f));

		m_titleWrite.DrawString(
			L"GOLEM ACTION",
			Vector2(86.0f, 70.0f),
			D2D1_DRAW_TEXT_OPTIONS_NONE,
			true
		);
		m_menuWrite.DrawString(
			L"AWAKEN THE ANCIENT GIANT",
			Vector2(92.0f, 139.0f),
			D2D1_DRAW_TEXT_OPTIONS_NONE,
			true
		);

		if (m_showStartText)
		{
			m_menuWrite.DrawString(
				L"PRESS SPACE TO START",
				Vector2(92.0f, 594.0f),
				D2D1_DRAW_TEXT_OPTIONS_NONE,
				true
			);
		}
		m_menuWrite.DrawString(
			L"W A S D  MOVE     SPACE  ATTACK",
			Vector2(92.0f, 650.0f),
			D2D1_DRAW_TEXT_OPTIONS_NONE,
			true
		);

		return;
	}
	
#if defined(_DEBUG) && defined(SHOW_DEBUG_UI)
	// 3軸カラー
	Color axiscol[3] = {
		Color(1, 0, 0, 1), 
		Color(0, 1, 0, 1),
		Color(0, 1, 1, 1)
	};

	// 3本のworld軸を描画
	for (int cnt = 0; cnt < m_segments.size(); cnt++)
	{
		Matrix4x4 worldmtx = Matrix4x4::Identity;
		m_segments[cnt]->SetWidth(3);
		m_segments[cnt]->Draw(worldmtx, Color(0,0,0,1));
	}

	// 3本のローカル軸を描画
	for (int cnt=0;cnt<m_segments.size();cnt++)
	{
		SRT srt = m_player->getSRT();
		Matrix4x4 localmtx{};
		srt.scale = Vector3(1, 1, 1);
		localmtx = srt.GetMatrix();
		m_segments[cnt]->SetWidth(3);
		m_segments[cnt]->Draw(localmtx, axiscol[cnt]);
	}

#endif
	m_field->draw(deltatime);

	// プレイヤーモデルを描画
	{
		SRT srt = m_player->getSRT();
		srt.pos.y += 20.0f;
		Matrix4x4 worldmtx = srt.GetMatrix();
		Renderer::SetWorldMatrix(&worldmtx);

		ShaderManager::Get<CShader>("Shader3D")->SetGPU();

		// ボーン行列をGPUに送る
		m_player->UpdateSkinMatrices();

		// 人型モデルを描画
		m_player->GetHumanRenderer().Draw();
	}
//==============================
// ゴール描画
//==============================
	{
		SRT goalSRT{};

		// ゴールの位置
		goalSRT.pos = m_goalPos;

		// ゴールを大きくする
		goalSRT.scale = Vector3(50.0f, 50.0f, 50.0f);

		// 回転
		goalSRT.rot = Vector3(0, 0, 0);

		Matrix4x4 worldmtx{};
		worldmtx = goalSRT.GetMatrix();

		Renderer::SetWorldMatrix(&worldmtx);

		ShaderManager::Get<CShader>("Shader3D")->SetGPU();

		// ゴールを黄色にする
		MATERIAL material{};

		material.Diffuse = Color(1.0f, 1.0f, 0.0f, 1.0f);
		material.Ambient = Color(1.0f, 1.0f, 0.0f, 1.0f);

		Renderer::SetMaterial(material);

		MeshManager::getRenderer<CStaticMeshRenderer>("goal.fbx")->Draw();
	}

	//==============================
	// 敵描画
	//==============================
	{
		for (auto& enemy : m_enemies)
		{
			SRT srt = enemy->getSRT();

			Matrix4x4 worldmtx{};
			worldmtx = srt.GetMatrix();

			Renderer::SetWorldMatrix(&worldmtx);

			ShaderManager::Get<CShader>("Shader3D")->SetGPU();

			// ヒット中なら赤くする
			if (enemy->IsHit())
			{
				MATERIAL material{};

				material.Diffuse = Color(1.0f, 0.1f, 0.1f, 1.0f);
				material.Ambient = Color(1.0f, 0.1f, 0.1f, 1.0f);

				Renderer::SetMaterial(material);
			}
			else
			{
				MATERIAL material{};

				material.Diffuse = Color(1.0f, 1.0f, 1.0f, 1.0f);
				material.Ambient = Color(1.0f, 1.0f, 1.0f, 1.0f);

				Renderer::SetMaterial(material);
			}


			MeshManager::getRenderer<CStaticMeshRenderer>("car001.x")->Draw();
		}
	}
	// プレイヤ-速度
	Vector3 playervel = m_player->getVel();
	// プレイヤ-の位置
	Vector3 playerpos = m_player->getPos();
	
#if defined(_DEBUG) && defined(SHOW_DEBUG_UI)
	// =====================================================================
	// プレイヤ-が乗っている四角形（セル）を4本の線で描画する処理
	// =====================================================================
	{
		// fieldクラスから、プレイヤの現在地に対応する四角形の4頂点を取得する
		// （※field側に GetCurrentCellVertices メソッドの実装が必要です）
		std::array<Vector3, 4> cellVerts = m_field->GetCurrentCellVertices(playerpos);

		Matrix4x4 identityMtx = Matrix4x4::Identity;
		Color lineColor(1.0f, 1.0f, 0.0f, 1.0f); // 目立つように黄色で描画

		for (int i = 0; i < 4; ++i) {
			Vector3 p1 = cellVerts[i];
			Vector3 p2 = cellVerts[(i + 1) % 4]; // 0-1, 1-2, 2-3, 3-0 と繋ぐ

			// 地面に完全に重なってZファイティング（チラつき）を起こさないよう、少し浮かせる
			p1.y += 0.5f;
			p2.y += 0.5f;

			// 線分を生成して描画 (Segmentクラスはスタック上で一時的に生成)
			Segment seg(p1, p2);
			seg.SetWidth(1);
			seg.Draw(identityMtx, lineColor);
		}
	}

#endif
	// 壁データを作る
	std::vector<WallData> walldatas;

	for (auto& w : m_walls)
	{
		WallData wd;

		wd.height = w->getheight();
		wd.width = w->getwidth();
		wd.plane = w->getEquation();

		wd.pos = w->getSRT().pos;
		wd.rot = w->getSRT().rot;
		wd.pwallobj = w.get();

		walldatas.push_back(wd);
	}

	// プレイヤーと壁の当たり判定
	std::vector<WallCollision> hittedwalls =
		checkWallCollision(walldatas,10.0f,playerpos,playervel);

	// 壁を描画
	for (auto& w : m_walls)
	{
		bool hit = false;

		for (auto& h : hittedwalls)
		{
			if (h.walldata.pwallobj == w.get())
			{
				hit = true;
				break;
			}
		}

		Renderer::DisableCulling(false);

		if (hit)
			w->drawred(deltatime);
		else
			w->draw(deltatime);

		Renderer::DisableCulling(true);
	}

#if defined(_DEBUG) && defined(SHOW_DEBUG_UI)
	// Local bounding sphere and attack range are development diagnostics.
	GM31::GE::Collision::BoundingSphere bs =
		transformBSphere(m_localbsplayer, m_player->getSRT());
	SphereDrawerDraw(bs.radius, Color(1, 1, 1, 0.5f),
		bs.center.x, bs.center.y, bs.center.z);
	DrawAttackRange();
#endif
	std::wstring scoreText = L"SCORE ";

	if (m_score < 10)
	{
		scoreText += L"000";
	}
	else if (m_score < 100)
	{
		scoreText += L"00";
	}
	else if (m_score < 1000)
	{
		scoreText += L"0";
	}

	scoreText += std::to_wstring(m_score);

	m_directWrite.DrawString(
		scoreText,
		Vector2(20.0f, 20.0f),
		D2D1_DRAW_TEXT_OPTIONS_NONE,
		true
	);
}

void WallScene::init()
{
	// カメラ(3D)の初期化
	m_camera.Init();
	m_camera.SetPosition(Vector3(0, 50, -300));
	m_camera.SetLookat(Vector3(0, 0, 0));
	m_camera.SetUP(Vector3(0, 1, 0));

	// DirectWrite初期化
	m_directWrite.Init(Renderer::GetSwapChain());
	m_titleWrite.Init(Renderer::GetSwapChain());
	m_menuWrite.Init(Renderer::GetSwapChain());

	FontData titleFont;
	titleFont.font = FontList::FontName::Google;
	titleFont.fontWeight = DWRITE_FONT_WEIGHT_BOLD;
	titleFont.fontSize = 52.0f;
	titleFont.localeName = L"en-us";
	titleFont.Color = D2D1::ColorF(1.0f, 0.69f, 0.25f, 1.0f);
	titleFont.shadowColor = D2D1::ColorF(0.015f, 0.025f, 0.04f, 0.95f);
	titleFont.shadowOffset = D2D1::Point2F(4.0f, 4.0f);
	m_titleWrite.SetFont(titleFont);

	FontData menuFont;
	menuFont.font = FontList::FontName::Google;
	menuFont.fontWeight = DWRITE_FONT_WEIGHT_MEDIUM;
	menuFont.fontSize = 20.0f;
	menuFont.localeName = L"en-us";
	menuFont.Color = D2D1::ColorF(0.79f, 0.90f, 0.96f, 1.0f);
	menuFont.shadowColor = D2D1::ColorF(0.015f, 0.025f, 0.04f, 0.95f);
	menuFont.shadowOffset = D2D1::Point2F(2.0f, 2.0f);
	m_menuWrite.SetFont(menuFont);

	// ローカル軸表示用線分の初期化
	m_segments[0] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(100, 0, 0));
	m_segments[1] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(0, 100, 0));
	m_segments[2] = std::make_unique<Segment>(Vector3(0, 0, 0), Vector3(0, 0, 100));

	// シェーダを生成
	std::unique_ptr<CShader> shader{};
	shader = std::make_unique<CShader>();
	shader->Create(
		"shader/vertexLightingVS.hlsl",			// 頂点シェーダー
		"shader/vertexLightingPS.hlsl"			// ピクセルシェーダー
	);
	ShaderManager::Register<CShader>("Shader3D", std::move(shader));

	// メッシュを生成
	for (int cnt = 0; cnt < g_loadmodel.size(); cnt++) {
		std::unique_ptr<CStaticMesh> mesh{};
		mesh = std::make_unique<CStaticMesh>();
		mesh->Load(g_loadmodel[cnt].filename, g_loadmodel[cnt].texdirectoryname);

		// メッシュレンダラを生成
		std::unique_ptr<CStaticMeshRenderer> meshrenderer{};
		meshrenderer = std::make_unique<CStaticMeshRenderer>();
		meshrenderer->Init(*mesh.get());

		g_loadmodel[cnt].meshid = getfilename(g_loadmodel[cnt].filename);

		MeshManager::RegisterMesh<CStaticMesh>(g_loadmodel[cnt].meshid, std::move(mesh));
		MeshManager::RegisterMeshRenderer<CStaticMeshRenderer>(g_loadmodel[cnt].meshid, std::move(meshrenderer));
	}

	m_player= std::make_unique<player>(this);
	m_player->init();

	m_field = std::make_unique<field>(this);
	m_field->init();

	SRT playerSRT = m_player->getSRT();
	playerSRT.scale = Vector3(5.0f,5.0f, 5.0f);
	m_player->setSRT(playerSRT);
	
	// 敵生成
	m_enemies.clear();

	std::vector<Vector3> enemyPos =
	{
		{-480,0,-420},
        {-250,0,-390},
        {-60,0,-480},
        {200,0,-320},
        {470,0,-400},

        {-420,0,-130},
        {-180,0,-70},
        {60,0,-200},
        {260,0,-20},
        {480,0,-150},

        {-450,0,170},
        {-240,0,240},
        {-30,0,100},
        {170,0,260},
        {390,0,90},

        {-340,0,430},
        {-100,0,480},
        {120,0,340},
        {350,0,450},
        {500,0,280}
};

	for (int i = 0; i < enemyPos.size(); i++)
	{
		auto enemyobj = std::make_unique<enemy>(this);

		enemyobj->init();

		SRT srt = enemyobj->getSRT();

		float scale = 0.8f + (rand() % 5) * 0.2f;

		srt.scale = Vector3(scale, scale, scale);

		srt.pos = enemyPos[i];

		// 地形に合わせる
		srt.pos.y = m_field->GetHeight2(srt.pos);

		// 初期の向きをランダムにする
		srt.rot.y = (rand() % 360) * PI / 180.0f;

		enemyobj->setSRT(srt);

		m_enemies.push_back(std::move(enemyobj));
	}

	m_walls.clear();

	std::vector<Vector3> wallPos =
	{
		// 左側
		{-200, 0, -250},
		{-300, 0, -100},
		{-200, 0,  100},
		{-300, 0,  250},
		{-200, 0,  400},

		// 右側
		{ 200, 0, -250},
		{ 300, 0, -100},
		{ 200, 0,  100},
		{ 300, 0,  250},
		{ 200, 0,  400}
	};
	

	for (int i = 0; i < wallPos.size(); i++)
	{
		auto wallobj = std::make_unique<wall>(this);

		wallobj->init();
		// 壁サイズを設定
		wallobj->setwidth(150.0f);
		wallobj->setheight(100.0f);
		SRT srt = wallobj->getSRT();

		srt.pos = wallPos[i];
		srt.pos.y = m_field->GetHeight2(srt.pos);

		switch (i % 4)
		{
		case 0:
			srt.rot.y = 0.0f;
			break;

		case 1:
			srt.rot.y = PI / 2;
			break;

		case 2:
			srt.rot.y = PI / 4;
			break;

		case 3:
			srt.rot.y = -PI / 4;
			break;
		}

		wallobj->setSRT(srt);

		wallobj->calcEqation();

		m_walls.push_back(std::move(wallobj));

	}
	
	SRT goalSRT{};

	goalSRT.pos = Vector3(0, 100, 500);
	goalSRT.scale = Vector3(1.5f, 1.5f, 1.5f);
	goalSRT.rot = Vector3(0, 0, 0);

	/*// 壁のパラメータを設定
	DebugUI::RedistDebugFunction([this]() {
		DebugWalls();
		});

	// フリーカメラ
	DebugUI::RedistDebugFunction([this]() {
		DebugFreeCamera();
		});

	// 凸凹
	DebugUI::RedistDebugFunction([this]() {
		DebugFieldUnduration();
		});*/


	// PLAYER BS作成
	{
		CStaticMesh* mesh = MeshManager::getMesh<CStaticMesh>("player.obj");
		const std::vector<VERTEX_3D>& vertices = mesh->GetVertices();

		std::vector<Vector3> vs;
		for (auto& v : vertices) {
			vs.push_back(v.Position);
		}

		SRT srt{};
		m_localbsplayer = GM31::GE::Collision::calcBSphere(vs, srt);
	}

	SphereDrawerInit();
	m_titleBox = std::make_unique<Box>(1.0f, 1.0f, 1.0f);
	m_titleSphere = std::make_unique<Sphere>(1.0f);
	m_titleAudio.Initialize();
}
	
void WallScene::dispose()
{
	m_titleAudio.Shutdown();
}

// 壁パラメータ調整
void WallScene::DebugWalls()
{
	ImGui::Begin("debug Walls");

	bool isChanged = false;

	// スライダーが操作されて値が変わった場合、isChanged が true になる
	isChanged |= ImGui::SliderFloat("height", &g_wallheight, 1.0f, 500.0f);
	isChanged |= ImGui::SliderFloat("width", &g_wallwidth, 1.0f, 1000.0f);
	isChanged |= ImGui::SliderFloat("rotation Y", &g_wallrotationy, -PI, PI);
	isChanged |= ImGui::SliderFloat3("position", &g_wallposition.x, -1000, 1000);

	// パラメータに変更があった場合のみ、壁の更新処理を行う
	if (isChanged)
	{
		for (auto& wall : m_walls)
		{
			SRT srt = wall->getSRT();

			srt.pos = g_wallposition;
			srt.rot.y = g_wallrotationy;

			wall->setSRT(srt);
			wall->setwidth(g_wallwidth);
			wall->setheight(g_wallheight);

			wall->calcEqation();
		}
	}

	ImGui::End();
}

void WallScene::DebugFreeCamera()
{
	ImGui::Begin("Debug Free Camera");

	static struct {
		bool initialized = false;

		float elevation = -PI / 2.0f;
		float azimuth = 0.0f;
		float radius = 100.0f;
		Vector3 position = { 0.0f, 0.0f, 0.0f };
		Vector3 lookat = { 0.0f, 0.0f, 0.0f };
		Vector3 up = { 0.0f, 1.0f, 0.0f };
		Vector3 dir;
	} s_camState;

	// 初回のみ現在のカメラのLookatで初期化する
	if (!s_camState.initialized)
	{
		s_camState.lookat = m_camera.GetLookat();
		s_camState.position = m_camera.GetPosition();
		s_camState.up = m_camera.GetUP();
		s_camState.initialized = true;
		s_camState.lookat = m_camera.GetLookat();
		s_camState.dir = s_camState.position - s_camState.lookat;
	}

	// 2. カメラ → UIへの同期
	if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
	{
		Vector3 pos = m_camera.GetPosition();
		s_camState.lookat = m_camera.GetLookat();
		Vector3 dir = pos - s_camState.lookat;
		s_camState.elevation = std::atan2(dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
		s_camState.azimuth = std::atan2(dir.x, dir.z);
	}

	// 3. UIの描画と入力受付
	bool isChanged = false;

	// isChanged に |= を使って、どれか1つでも変更されたか検知する
	isChanged |= ImGui::SliderFloat("Radius", &s_camState.radius, 1.0f, 1000.0f);
	isChanged |= ImGui::SliderFloat("Elevation", &s_camState.elevation, -PI, PI);
	isChanged |= ImGui::SliderFloat("Azimuth", &s_camState.azimuth, -PI, PI);

	// 【修正箇所】lookatの変更も isChanged に含める
	isChanged |= ImGui::SliderFloat3("Lookat", &s_camState.lookat.x, -200.0f, 200.0f);

	// 4. UI → カメラへの同期
	if (isChanged)
	{
		CPolor3D polar(s_camState.radius, s_camState.elevation, s_camState.azimuth);

		Vector3 target = s_camState.lookat;
		Vector3 pos = polar.ToCartesian() + target;

		m_camera.SetPosition(pos);
		m_camera.SetLookat(target);

		CPolor3D up(s_camState.radius, s_camState.elevation + PI / 2.0f, s_camState.azimuth);
		m_camera.SetUP(up.ToCartesian());
	}

	ImGui::End();
}

// フィールド調整
void WallScene::DebugField()
{
	ImGui::Begin("debug Field");

	bool isChanged = false;

	static float fieldxsize = 3000;
	static float fieldzsize = 3000;
	static int32_t divx = 10;
	static int32_t divz = 10;

	// スライダーが操作されて値が変わった場合、isChanged が true になる
	isChanged |= ImGui::SliderFloat("xsize", &fieldxsize, 1.0f, 4000.0f);
	isChanged |= ImGui::SliderFloat("zsize", &fieldzsize, 1.0f, 4000.0f);
	isChanged |= ImGui::SliderInt("div x", &divx, 1, 100);
	isChanged |= ImGui::SliderInt("div z", &divz, 1, 100);

	// パラメータに変更があった場合のみ、壁の更新処理を行う
	if (isChanged)
	{
		m_field = std::make_unique<field>(this);
		m_field->setsize(fieldxsize, fieldzsize);
		m_field->setdivide(divx, divz);
		m_field->init();

	}

	ImGui::End();
}

// フィールドに凸凹にする
void WallScene::DebugFieldUnduration() {

	ImGui::Begin("debug Field Remake with unduration");

	static float minheight = 0.0f;
	static float maxheight = 100.0f;

	ImGui::SliderFloat("low height", &minheight, 0.0f, 10.0f);
	ImGui::SliderFloat("max hight", &maxheight, 0.0f, 100.0f);

	static float perlinscale = 0.5f;     // ノイズの細かさ（お好みで 0.02～0.2 くらい）
	static float perlinoffsetX = 10.0f;   // シード代わりのオフセット（任意）
	static float perlinoffsetZ = 10.0f;

	ImGui::SliderFloat("perlin scale", &perlinscale, 0.0f, 5.0f);
	ImGui::SliderFloat("perlin offset x", &perlinoffsetX, 10.0f, 800.0f);
	ImGui::SliderFloat("perlin offset z", &perlinoffsetZ, 10.0f, 800.0f);

	if (ImGui::Button("remake field with random")) {
		m_field->makeundulationwithrandom(minheight, minheight + maxheight);
	}
	if (ImGui::Button("remake field with perlin")) {

		m_field->makeundulationwithperlin(minheight, minheight + maxheight,
			perlinscale, perlinoffsetX, perlinoffsetZ);

	}

	ImGui::End();
}
