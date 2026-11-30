#pragma once
#include <DirectXMath.h>

class EngineRenderState
{
public:
    // シングルトンのインスタンスを取得する
    static EngineRenderState& GetInstance()
    {
        static EngineRenderState instance;
        return instance;
    }

    /*
     * @brief ゲームが再生中かどうかを設定する
     * 
     * @param isPlaying ゲームが再生中かどうか
    */ 
    void SetPlaying(bool isPlaying) { m_isPlaying = isPlaying; }
    
    /*
     * @brief ゲームが再生中かどうかを取得する
     * 
     * @return ゲームが再生中かどうか
     */
    bool IsPlaying() const { return m_isPlaying; }

    /*
     * @brief エディタのカメラをオーバーライドする
     * 
     * @param view ビュー行列
     * @param proj プロジェクション行列
     * @param pos カメラの位置
    */
    void SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX proj, DirectX::XMFLOAT3 pos)
    {
        m_view = view;
        m_proj = proj;
        m_pos = pos;
        m_hasOverride = true;
    }

    /*
     * @brief オーバーライドカメラをクリアする
     */
    void ClearOverrideCamera()
    {
        m_hasOverride = false;
    }

    /*
     * @brief オーバーライドカメラの情報を取得する
     *
     * @param outView ビュー行列の出力先
     * @param outProj プロジェクション行列の出力先
     * @param outPos カメラの位置の出力先
     *
     * @return オーバーライドカメラが有効かどうか
     */
    bool GetOverrideCamera(DirectX::XMMATRIX& outView, DirectX::XMMATRIX& outProj, DirectX::XMFLOAT3& outPos) const
    {
        if (m_hasOverride)
        {
            outView = m_view;
            outProj = m_proj;
            outPos = m_pos;
            return true;
        }
        return false;
    }

private:
    EngineRenderState() = default; // コンストラクタを非公開にしてシングルトンを強制する

    bool m_isPlaying = false; // ゲームが再生中かどうかのフラグ

    bool m_hasOverride = false; // オーバーライドカメラが有効かどうかのフラグ

    DirectX::XMMATRIX m_view = DirectX::XMMatrixIdentity(); // ビュー行列
    DirectX::XMMATRIX m_proj = DirectX::XMMatrixIdentity(); // プロジェクション行列
    DirectX::XMFLOAT3 m_pos = { 0, 0, 0 }; // カメラの位置
};