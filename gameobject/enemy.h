#pragma once
#include <cstdint>
#include "../system/IScene.h"
#include "gameobject.h"
#include "../system/commontypes.h"

class enemy : public gameobject
{
public:
    // 移動速度
    inline static float VALUE_MOVE_MODEL = 1.3f;

    // 回転補間
    inline static float RATE_ROTATE_MODEL = 0.4f;

    enemy(IScene* scene)
        : gameobject(scene)
    {
    }

    void init() override;
    void update(uint64_t delta) override;
    void draw(uint64_t delta) override;
    void dispose() override;

    // 壁に当たったときの回避開始
    void StartAvoid();
    // プレイヤ位置を設定
    void setPlayerPos(const Vector3& pos)
    {
        m_playerPos = pos;
    }

    // 現在位置
    Vector3 getPos() const
    {
        return m_srt.pos;
    }

    // 移動量
    Vector3 getVel() const
    {
        return m_frameMove;
    }

    float GetAvoidTime() const
    {
        return m_avoidTime;
    }


    // ダメージを受ける
    void Damage(int damage);
    // HP取得
    int GetHP() const
    {
        return m_hp;
    }

    // 死亡判定
    bool IsDead() const
    {
        return m_hp <= 0;
    }
 
    // 攻撃を受けたときの処理
    void Hit()
    {
        m_isHit = true;
        m_hitTimer = 10.0f / 65.0f; // 約10フレーム赤くする
    }

    // ヒット中か取得
    bool IsHit() const
    {
        return m_isHit;
    }




private:

    Vector3 m_playerPos = { 0.0f,0.0f,0.0f };

    // 移動量
    Vector3 m_move = { 0.0f,0.0f,0.0f };
    Vector3 m_frameMove = { 0.0f,0.0f,0.0f };

    // 向き
    Vector3 m_destrot = { 0.0f,0.0f,0.0f };

    float m_avoidTime = 0.0f;
    float m_avoidDir = 1.0f;

    // 敵ごとの移動速度
    float m_speed = 1.3f;
    float m_dashDistance = 180.0f;

    // 敵のHP
    int m_hp = 100;

    bool m_isHit = false;
    float m_hitTimer = 0.0f;

};