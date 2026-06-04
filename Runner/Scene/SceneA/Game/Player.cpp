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
    m_inventory.AutoAddItem(std::make_shared<PotionItem>());         // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<SpecialGunPartItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>());          // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>());          // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム
    m_inventory.AutoAddItem(std::make_shared<LargeItem>()); // テストアイテム

}

void Player::Update(GameContext& gameContext, const Stage* stage)
{
    float dt = float(gameContext.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();
    auto mouseState = Mouse::Get().GetState();
    HWND hwnd = gameContext.deviceResources.GetWindow();

    // 閉じた瞬間を検知するためのフラグ
    bool justClosed = false;

    if (state.Tab && !m_prevTabState)
    {
        m_isInventoryOpen = !m_isInventoryOpen; // 開閉の切り替え

        // もし閉じたならフラグを立てる
        if (!m_isInventoryOpen)
        {
            justClosed = true;
        }
    }
    m_prevTabState = state.Tab;

    // ウィンドウがアクティブの時だけ視点を動かす
    if (GetForegroundWindow() == hwnd)
    {
        if (m_isInventoryOpen)
        {
            while (ShowCursor(TRUE) < 0)
                ;

            m_inventory.Update(gameContext);
            return;
        }

        // ウィンドウのサイズを取得して、中心の座標を計算
        RECT rect;
        GetClientRect(hwnd, &rect);
        int centerX = (rect.right - rect.left) / 2;
        int centerY = (rect.bottom - rect.top) / 2;

        // 閉じた瞬間はマウスを中心に戻すだけで、カメラの回転を行わない
        if (justClosed)
        {
            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }
        else
        {
            // 通常の視点移動
            float dx = float(mouseState.x - centerX);
            float dy = float(mouseState.y - centerY);

            float sensitivity = 0.003f;
            m_yaw += dx * sensitivity;
            m_pitch -= dy * sensitivity;

            if (m_pitch > 1.5f)
                m_pitch = 1.5f;
            if (m_pitch < -1.5f)
                m_pitch = -1.5f;

            // マウスカーソルをウィンドウの真ん中に強制的に戻す
            POINT pt = {centerX, centerY};
            ClientToScreen(hwnd, &pt);
            SetCursorPos(pt.x, pt.y);
        }

        // ゲーム中はマウスカーソルを非表示にする
        while (ShowCursor(FALSE) >= 0)
            ;
    }
    else
    {
        // 別のウィンドウを操作している時はカーソルを表示する
        while (ShowCursor(TRUE) < 0)
            ;
    }

    // 移動処理
    float moveX = 0.0f;
    float moveZ = 0.0f;
    if (state.W)
    {
        moveZ += m_moveSpeed * dt;
    }
    if (state.S)
    {
        moveZ -= m_moveSpeed * dt;
    }
    if (state.A)
    {
        moveX -= m_moveSpeed * dt;
    }
    if (state.D)
    {
        moveX += m_moveSpeed * dt;
    }

    // プレイヤーの向き（m_yaw）から、向いている方向のsinとcosを計算
    float s = sin(m_yaw);
    float c = cos(m_yaw);

    // 入力された前後左右の移動量を、向いている角度に合わせて回転合成する
    float finalMoveX = (moveX * c) + (moveZ * s);
    float finalMoveZ = (moveX * -s) + (moveZ * c);

    // 壁との当たり判定
    m_position.x += finalMoveX;
    BoundingSphere sphereX(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereX))
        m_position.x -= finalMoveX;

    m_position.z += finalMoveZ;
    BoundingSphere sphereZ(XMFLOAT3(m_position.x, m_position.y + m_radius, m_position.z), m_radius);
    if (stage->CheckWallCollision(sphereZ))
        m_position.z -= finalMoveZ;

    // 重力と床の判定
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

    // 松明の位置の更新
    XMVECTOR torchOffset = XMVectorSet(0.3f, m_height * 0.7f, 1.0f, 0.0f);
    XMVECTOR rotatedOffset = XMVector3TransformNormal(torchOffset, XMMatrixRotationY(m_yaw));

    XMVECTOR playerPosVec = XMLoadFloat3(&m_position);
    XMFLOAT3 finalTorchPos;
    XMStoreFloat3(&finalTorchPos, playerPosVec + rotatedOffset);

    m_torch->SetPosition(finalTorchPos);
    m_torch->Update(gameContext);
}

void Player::Render(GameContext& gameContext)
{
    if (m_isInventoryOpen)
    {
        m_inventory.Draw(gameContext); // 3. 描画を呼ぶ
    }
}

XMFLOAT3 Player::GetCameraPosition() const
{
    return XMFLOAT3(m_position.x, m_position.y + m_height, m_position.z);
}

// 角度から前方向ベクトルを計算
XMFLOAT3 Player::GetForwardVector() const
{
    float fwdX = sin(m_yaw) * cos(m_pitch);
    float fwdY = sin(m_pitch);
    float fwdZ = cos(m_yaw) * cos(m_pitch);
    return XMFLOAT3(fwdX, fwdY, fwdZ);
}

// 注視点
XMFLOAT3 Player::GetCameraTarget() const
{
    XMFLOAT3 camPos = GetCameraPosition();
    XMFLOAT3 fwd = GetForwardVector();
    return XMFLOAT3(camPos.x + fwd.x, camPos.y + fwd.y, camPos.z + fwd.z);
}