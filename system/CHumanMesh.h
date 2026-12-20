#pragma once
#include "CommonTypes.h"
#include "CMesh.h"

/**
 * @brief 頭・胴体・両手・両足15のカプセルを結合して人型モデルを生成するクラス
 */
class CHumanMesh : public CMesh {

public:
/*

    // 関節（ジョイント）のインデックス
    enum class JointIndex : int {
        ROOT = 0,     // 全体の基準（骨盤の位置＝メッシュ原点）
        HIP,          // 1  腰      （親: ROOT）
        SPINE,        // 2  背骨    （親: HIP）
        HEAD,         // 3  頭      （親: SPINE）

        LEFTSHOULDER,   // 4  左肩    （親: SPINE）
        LEFTELBOW,      // 5  左ひじ  （親: SHOULDER_L）
        LEFTFIST,       // 6  左こぶし（親: ELBOW_L）

        RIGHTSHOULDER,   // 7  右肩    （親: SPINE）
        RIGHTELBOW,      // 8  右ひじ  （親: SHOULDER_R）
        RIGHTFIST,       // 9  右こぶし（親: ELBOW_R）

        LEFTTHIGH,      // 10 左もも  （親: HIP）
        LEFTKNEE,       // 11 左ひざ  （親: THIGH_L）
        LEFTSHOE,       // 12 左靴    （親: KNEE_L）

        RIGHTTHIGH,      // 13 右もも  （親: HIP）
        RIGHTKNEE,       // 14 右ひざ  （親: THIGH_R）
        RIGHTSHOE,       // 15 右靴    （親: KNEE_R）

        JOINTMAX         // 16
    };

    static constexpr int JOINTCOUNT = static_cast<int>(JointIndex::JOINTMAX);


    // 各ジョイントの親の添字。ルートは -1。
    // ※ グローバルポーズを 1 パスで計算するため、親は必ず自分より小さい添字に置くこと。
    static constexpr int g_JointParent[JOINTCOUNT] = {
        -1,    //ROOT,		// 全体の基準（骨盤の位置＝メッシュ原点）
        static_cast<int>(JointIndex::ROOT),                     //HIP,          // 1  腰      （親: ROOT）
        static_cast<int>(JointIndex::HIP),                      //SPINE,        // 2  背骨    （親: HIP）
        static_cast<int>(JointIndex::SPINE),                    //HEAD,         // 3  頭      （親: SPINE）

        static_cast<int>(JointIndex::SPINE),				    //LEFTSHOULDER  // 4  左肩    （親: SPINE）
        static_cast<int>(JointIndex::LEFTSHOULDER),		        // 5  左ひじ  （親: SHOULDER_L）
        static_cast<int>(JointIndex::LEFTELBOW),			    // 6  左こぶし（親: ELBOW_L）

        static_cast<int>(JointIndex::SPINE),				    //RIGHTSHOULDER, // 7  右肩    （親: SPINE）
        static_cast<int>(JointIndex::RIGHTSHOULDER),		    //RIGHTELBOW,    // 8  右ひじ  （親: SHOULDER_R）
        static_cast<int>(JointIndex::RIGHTELBOW),               //RIGHTFIST,     // 9  右こぶし（親: ELBOW_R）

        static_cast<int>(JointIndex::HIP),       //LEFTTHIGH,   // 10 左もも  （親: HIP）
        static_cast<int>(JointIndex::LEFTTHIGH), //LEFTKNEE,    // 11 左ひざ  （親: THIGH_L）
        static_cast<int>(JointIndex::LEFTKNEE),  //LEFTSHOE,    // 12 左靴    （親: KNEE_L）

        static_cast<int>(JointIndex::HIP),        //RIGHTTHIGH, // 13 右もも  （親: HIP）
        static_cast<int>(JointIndex::RIGHTTHIGH), //RIGHTKNEE,  // 14 右ひざ  （親: THIGH_R）
        static_cast<int>(JointIndex::RIGHTKNEE)   //RIGHTSHOE,  // 15 右靴    （親: KNEE_R）
    };
*/
    static constexpr unsigned int CYLINDER_DIVISIONS = 10;

    static constexpr int INFLUENCEMAX = 4;

    /**
     * @brief 人型メッシュの初期化
     * @param color 全体のベースカラー
     */
    void Init(Color color);

private:
    /**
     * @brief カプセルを1つ生成し、メッシュに合成追加するヘルパー関数
     *
     * @param radius カプセルの半径
     * @param cylinderHeight 円柱部分の高さ
     * @param color 頂点カラー
     * @param offsetX X座標オフセット
     * @param offsetY Y座標オフセット
     * @param offsetZ Z座標オフセット
     * @param rotZ_deg Z軸周りの回転角度（度数法・腕を斜めにするためなどに使用）
     * @param rotX_deg X軸周りの回転角度（度数法・腕を斜めにするためなどに使用）
     * @param divX 横方向の分割数
     * @param divY 縦方向の分割数
     */
    void AddCapsule(
        float radius, float cylinderHeight, Color color,
        float offsetX, float offsetY, float offsetZ,
        float rotZ_deg, float rotX_deg,
        int divX, int divY, int partsflag);

};