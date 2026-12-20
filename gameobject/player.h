#pragma once

#include	<cstdint>
#include	"gameobject.h"
#include	"../system/IScene.h"
#include	"../system/commontypes.h"	
#include "../system/CHumanMesh.h"
#include "../system/CHumanSkeleton.h"
#include "../system/CMeshRenderer.h"


class player : public gameobject {
		
public:	
	static constexpr float VALUE_MOVE_MODEL = 2.0f;				// 移動量
	static constexpr float VALUE_ROTATE_MODEL = PI * 0.02f;		// 回転量
	static constexpr float RATE_ROTATE_MODEL = 0.4f;			// 回転割合	
	static constexpr float RATE_MOVE_MODEL = 0.2f;					// 移動減衰割合
	
	
	// ISceneのポインタを受け取るコンストラクタを追加
	player(IScene* scene) :gameobject(scene) {}

	void update(uint64_t delta) override;
	void draw(uint64_t delta) override;
	void init() override;
	void dispose() override;

	void Attack();
	// 攻撃中か取得
	bool IsAttacking() const
	{
		return m_isAttacking;
	}

	// 人型モデルの描画用
	CMeshRenderer& GetHumanRenderer() 
	{ 
		return m_humanRenderer;
	}

	void UpdateSkinMatrices();
	void UpdateIdleAnimation(float deltaTime);

	// 攻撃範囲を取得
	float GetAttackRange() const
	{
		return m_attackRange;
	}

	Vector3 getVel() const
	{
		return m_frameMove;
	}

	Vector3 getPos() const 
	{
		return m_srt.pos;
	}




private:
	// 人型モデル・骨格
	CHumanMesh m_humanMesh;
	CHumanSkeleton m_humanSkeleton;
	// 人型モデル
	CMeshRenderer m_humanRenderer;
	Vector3 m_move{0,0,0};				// 移動量
	Vector3 m_frameMove{0,0,0};			// 動いた量
	Vector3 m_destrot{0,0,0};			// 目標姿勢

	// タイトル画面の待機モーション
	float m_idleTimer = 0.0f;
	

	// 攻撃中か
	bool m_isAttacking = false;

	// 攻撃のクールタイム
	float m_attackCooldown = 0.0f;

	// 攻撃範囲
	float m_attackRange = 100.0f;
};