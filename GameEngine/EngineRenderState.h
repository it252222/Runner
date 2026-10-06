#pragma once
#include <DirectXMath.h>

class EngineRenderState
{
public:
    static EngineRenderState& GetInstance()
    {
        static EngineRenderState instance;
        return instance;
    }

    // ▼ 追加：Play / Stop の状態管理 ▼
    void SetPlaying(bool isPlaying) { m_isPlaying = isPlaying; }
    bool IsPlaying() const { return m_isPlaying; }

    // --- (既存のカメラ上書き処理) ---
    void SetOverrideCamera(DirectX::XMMATRIX view, DirectX::XMMATRIX proj, DirectX::XMFLOAT3 pos)
    {
        m_view = view;
        m_proj = proj;
        m_pos = pos;
        m_hasOverride = true;
    }

    void ClearOverrideCamera()
    {
        m_hasOverride = false;
    }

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
    EngineRenderState() = default;

    bool m_isPlaying = false;

    bool m_hasOverride = false;
    DirectX::XMMATRIX m_view = DirectX::XMMatrixIdentity();
    DirectX::XMMATRIX m_proj = DirectX::XMMatrixIdentity();
    DirectX::XMFLOAT3 m_pos = { 0, 0, 0 };
};