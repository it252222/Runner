#include "pch.h"
#include "Player.h"
#include <cmath>
#include <Mouse.h>

using namespace DirectX;

Player::Player()
    : m_position(0, 0, 0), m_velocity(0, 0, 0), m_radius(0.6f), m_height(1.6f), m_moveSpeed(5.0f), m_yaw(0.0f),
      m_pitch(0.0f)
{
}

void Player::Initialize(GameContext& gameContext, XMFLOAT3 startPos)
{
    m_position = startPos;
    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_inventory.Initialize(gameContext);

    // UIとエフェクトの初期化
    m_interactUI = std::make_unique<InteractUI>();
    m_interactUI->Initialize(gameContext);

    m_effectManager = std::make_unique<EffectManager>();
    m_effectManager->Initialize(gameContext.deviceResources.GetD3DDevice(),
                                gameContext.deviceResources.GetD3DDeviceContext());
}

void Player::Update(GameContext& gameContext, const Stage* stage)
{
    float dt = float(gameContext.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();
    auto mouseState = Mouse::Get().GetState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    bool justClosed = false;

    if (state.Tab && !m_prevTabState)
    {
        m_isInventoryOpen = !m_isInventoryOpen;
        if (!m_isInventoryOpen)
        {
            justClosed = true;
        }
    }
    m_prevTabState = state.Tab;

    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen)
        {
            while (ShowCursor(TRUE) < 0)
                ;
            m_inventory.Update(gameContext);
            return;
        }

        RECT rect;
        GetClientRect(hwnd, &rect);
        int centerX = (rect.right - rect.left) / 2;
        int centerY = (rect.bottom - rect.top) / 2;

        if (justClosed)
        {
            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }
        else
        {
            float dx = float(mouseState.x - centerX);
            float dy = float(mouseState.y - centerY);

            float sensitivity = 0.003f;
            m_yaw += dx * sensitivity;
            m_pitch -= dy * sensitivity;

            if (m_pitch > 1.5f)
                m_pitch = 1.5f;
            if (m_pitch < -1.5f)
                m_pitch = -1.5f;

            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }

        while (ShowCursor(FALSE) >= 0)
            ;
    }
    else
    {
        while (ShowCursor(TRUE) < 0)
            ;
    }

    float moveX = 0.0f;
    float moveZ = 0.0f;
    if (state.W)
        moveZ += m_moveSpeed * dt;
    if (state.S)
        moveZ -= m_moveSpeed * dt;
    if (state.A)
        moveX -= m_moveSpeed * dt;
    if (state.D)
        moveX += m_moveSpeed * dt;

    float s = sin(m_yaw);
    float c = cos(m_yaw);

    float finalMoveX = (moveX * c) + (moveZ * s);
    float finalMoveZ = (moveX * -s) + (moveZ * c);

    m_position.x += finalMoveX;
    BoundingSphere sphereX(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereX))
        m_position.x -= finalMoveX;

    m_position.z += finalMoveZ;
    BoundingSphere sphereZ(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereZ))
        m_position.z -= finalMoveZ;

    m_velocity.y -= 15.0f * dt;
    m_position.y += m_velocity.y * dt;

    BoundingSphere sphereY(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    float groundY = 0.0f;
    if (stage->CheckFloorCollision(sphereY, groundY))
    {
        if (m_position.y < groundY)
        {
            m_position.y = groundY;
            m_velocity.y = 0.0f;
            if (state.Space)
                m_velocity.y = 6.0f;
        }
    }

    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_yaw));

    XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
    XMFLOAT3 finalTorchPos;
    XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);

    m_torch->SetPosition(finalTorchPos);
    m_torch->Update(gameContext);

    // エフェクトの更新
    if (m_effectManager)
    {
        m_effectManager->Update(gameContext);
    }

    m_canInteract = false;

    DirectX::XMFLOAT3 camPos = GetCameraPosition();
    DirectX::XMVECTOR camPosVec = DirectX::XMLoadFloat3(&camPos);

    DirectX::XMFLOAT3 fwd = GetForwardVector();
    DirectX::XMVECTOR fwdVec = DirectX::XMLoadFloat3(&fwd);

    float minDistance = 3.0f; // 手の届く距離（最大3メートル）
    Stage* mutableStage = const_cast<Stage*>(stage);

    // 最も近い見つめている金塊を探す
    auto targetIt = mutableStage->m_goldenBars.end();

    for (auto it = mutableStage->m_goldenBars.begin(); it != mutableStage->m_goldenBars.end(); ++it)
    {
        float dist = 0.0f;
        if ((*it)->GetCollider().Intersects(camPosVec, fwdVec, dist))
        {
            if (dist < minDistance)
            {
                minDistance = dist;
                m_canInteract = true;
                m_interactTargetPos = (*it)->GetCollider().Center;
                targetIt = it;
            }
        }
    }

    // Fキーを押したときの処理
    if (state.F && m_canInteract && targetIt != mutableStage->m_goldenBars.end())
    {
        bool added = m_inventory.AutoAddItem(std::make_shared<GoldenBarItem>());
        if (added)
        {
            // アイテムの座標を渡してエフェクトを発生させる
            if (m_effectManager)
            {
                m_effectManager->PlayEffect(m_interactTargetPos, EffectPresets::Fountain,
                                            DirectX::SimpleMath::Color(DirectX::Colors::Aqua));
            }

            mutableStage->m_goldenBars.erase(targetIt); // ステージから消す
            m_canInteract = false;
        }
    }
}

void Player::Render(GameContext& gameContext, DirectX::CXMMATRIX view, DirectX::CXMMATRIX proj)
{
    // エフェクトの描画
    if (m_effectManager)
    {
        m_effectManager->Render(gameContext, view, proj, GetCameraPosition());
    }

    // 視線の先にアイテムがあれば矢印を描画
    if (m_canInteract && m_interactUI)
    {
        m_interactUI->Render(gameContext, m_interactTargetPos, view, proj);
    }

    // インベントリは最後に描画
    if (m_isInventoryOpen)
    {
        m_inventory.Draw(gameContext);
    }
}

XMFLOAT3 Player::GetCameraPosition() const
{
    return XMFLOAT3(m_position.x, m_position.y + m_height, m_position.z);
}

XMFLOAT3 Player::GetForwardVector() const
{
    float fwdX = sin(m_yaw) * cos(m_pitch);
    float fwdY = sin(m_pitch);
    float fwdZ = cos(m_yaw) * cos(m_pitch);
    return XMFLOAT3(fwdX, fwdY, fwdZ);
}

XMFLOAT3 Player::GetCameraTarget() const
{
    XMFLOAT3 camPos = GetCameraPosition();
    XMFLOAT3 fwd = GetForwardVector();
    return XMFLOAT3(camPos.x + fwd.x, camPos.y + fwd.y, camPos.z + fwd.z);
}