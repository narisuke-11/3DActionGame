#pragma once
#include <memory>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "../system/SceneClassFactory.h"
#include "../system/IScene.h"
#include "../system/C3DShape.h"
#include "../system/Camera.h"
#include "../system/collision.h"
#include "../gameobject/player.h"
#include "../gameobject/enemy.h"
#include "../gameobject/field.h"
#include "../gameobject/wall.h"
#include "../system/DirectWrite.h"
#include "../system/TitleAudio.h"

struct WallData
{
	Vector3 pos = { 0,0,0 };
	Vector3 rot = {0,0,0};

	float height = 0;
	float width = 0;

    CPlane plane{};

    wall* pwallobj{nullptr};
};

class WallScene : public IScene 
{
public:
	explicit WallScene();
	void update(uint64_t deltatime) override;
	void draw(uint64_t deltatime) override;
	void init() override;
	void dispose() override;

	player* getPlayer() {
		return m_player.get();
	}

	Camera* getcamera()  {
		return &m_camera;
	}

	std::vector<std::unique_ptr<enemy>>& getEnemies()
	{
		return m_enemies;
	}

	int getScore() const
	{
		return m_score;
	}

	void DebugWalls();
	void DebugFreeCamera();
	void DebugField();
	void DebugFieldUnduration();
	void DrawAttackRange();
	void UpdateGameplayCamera(float deltaSeconds);
private:
	Camera m_camera;									// 固定カメラ
	Vector3 m_gameplayCameraPosition{ 0.0f, 50.0f, -300.0f };
	Vector3 m_gameplayCameraLookat{ 0.0f, 0.0f, 0.0f };
	bool m_gameplayCameraInitialized = false;
	std::array<std::unique_ptr<Segment>,3> m_segments;	// ローカル軸表示用線分

	std::unique_ptr<player> m_player;
	std::vector<std::unique_ptr<enemy>> m_enemies;
	std::unique_ptr<field>  m_field;
	
	// 壁を複数持つ
	std::vector<std::unique_ptr<wall>> m_walls;
	GM31::GE::Collision::BoundingSphere m_localbsplayer{};		// BS PLAYER

	int m_score = 0;

	// タイトル画面
	bool m_Title = true;
	float m_titleTimer = 0.0f;
	float m_titleElapsed = 0.0f;
	bool m_showStartText = true;

	std::unique_ptr<Box> m_titleBox;
	std::unique_ptr<Sphere> m_titleSphere;

	TitleAudio m_titleAudio;

	void UpdateTitleScene(float deltaSeconds);
	void DrawTitleBackdrop();
	void DrawTitleGolem();

	Vector3 m_goalPos = Vector3(0, 0, 500);
	float m_goalRadius = 80.0f;
	bool m_gameClear = false;



	// HP表示用
	int m_EnemyHP = 100;

	DirectWrite m_directWrite;
	DirectWrite m_titleWrite;
	DirectWrite m_menuWrite;

};
REGISTER_CLASS(WallScene)
