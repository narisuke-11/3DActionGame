#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include "enemy.h"
#include "../scene/WallScene.h"

void enemy::init()
{
    m_srt.pos = Vector3(300.0f, 0.0f, 300.0f);
    m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);
    m_srt.rot = Vector3(0.0f, 0.0f, 0.0f);
    m_move = Vector3(0.0f, 0.0f, 0.0f);
    m_frameMove = Vector3(0.0f, 0.0f, 0.0f);
    m_avoidTime = 0.0f;
    m_hitTimer = 0.0f;
    m_isHit = false;
    m_destrot = Vector3(0.0f, 0.0f, 0.0f);

    // 敵ごとに速度をランダムにする
    m_speed = 0.8f + (rand() % 8) * 0.1f;
    m_dashDistance = 120.0f + rand() % 120;

    // HP
    m_hp = 10;
}

void enemy::update(uint64_t dt)
{
    const float deltaSeconds = (std::min)(static_cast<float>(dt) / 1000000.0f, 0.05f);
    const float frameScale = deltaSeconds * 65.0f;

    if (m_hitTimer > 0.0f)
    {
        m_hitTimer = (std::max)(0.0f, m_hitTimer - deltaSeconds);
        if (m_hitTimer == 0.0f)
        {
            m_isHit = false;
        }
    }
    if (m_avoidTime > 0.0f)
    {
        m_avoidTime = (std::max)(0.0f, m_avoidTime - deltaSeconds);
    }

    Vector3 dir = m_playerPos - m_srt.pos;
    dir.y = 0.0f;
    const float len = dir.Length();
    if (len > 0.001f)
    {
        dir.Normalize();
        float speed = m_speed;
        if (m_avoidTime > 0.0f)
        {
            dir.x += m_avoidDir * 0.5f;
            dir.z += m_avoidDir * 0.2f;
            dir.Normalize();
        }

        if (len < m_dashDistance)
        {
            speed = m_speed * 2.0f;
            m_srt.scale = Vector3(1.3f, 1.3f, 1.3f);
        }
        else
        {
            m_srt.scale = Vector3(1.0f, 1.0f, 1.0f);
        }

        m_move = dir * speed;
        m_frameMove = m_move * frameScale;
        m_srt.pos += m_frameMove;
        m_destrot.y = atan2f(-dir.x, -dir.z);

        float diff = m_destrot.y - m_srt.rot.y;
        if (diff > PI) diff -= PI * 2.0f;
        if (diff < -PI) diff += PI * 2.0f;

        const float rotateAlpha = 1.0f - std::pow(1.0f - RATE_ROTATE_MODEL, frameScale);
        m_srt.rot.y += diff * rotateAlpha;
        if (m_srt.rot.y > PI) m_srt.rot.y -= PI * 2.0f;
        if (m_srt.rot.y < -PI) m_srt.rot.y += PI * 2.0f;
    }
    else
    {
        m_move = Vector3(0.0f, 0.0f, 0.0f);
        m_frameMove = Vector3(0.0f, 0.0f, 0.0f);
    }
}
void enemy::draw(uint64_t dt)
{
    // モデル描画は WallScene.cpp で行う
}

void enemy::StartAvoid()
{
    // 15～34フレーム回避
        m_avoidTime = static_cast<float>(15 + rand() % 20) / 65.0f;

    // 左右ランダム
    if (rand() % 2 == 0)
        m_avoidDir = -1.0f;
    else
        m_avoidDir = 1.0f;
}

void enemy::Damage(int damage)
{
    m_hp -= damage;

    if (m_hp < 0)
    {
        m_hp = 0;
    }
}


void enemy::dispose()
{

}

