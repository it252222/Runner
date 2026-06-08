// SceneA.cpp (実装例)
#include "pch.h"
#include "SceneA.h"

using namespace DirectX;

void SceneA::OnEnter(GameContext& gameContext)
{
    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext);

    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext());

    m_player = std::make_unique<Player>();
    m_player->Initialize(gameContext, DirectX::XMFLOAT3(4.0f, 0.0f, -4.0f));

    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f);

    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f);

    m_enemy = std::make_unique<Enemy>();
    m_enemy->Initialize(gameContext, DirectX::XMFLOAT3(8.0f, 0.0f, -4.0f));
    // 巡回するルートの座標をセット
    std::vector<DirectX::XMFLOAT3> route = 
    {
        DirectX::XMFLOAT3(4.0f, 0.0f, -4.0f),   // 左上の通路 [1][1]
        DirectX::XMFLOAT3(4.0f, 0.0f, -36.0f),  // 左下の通路 [1][9]
        DirectX::XMFLOAT3(36.0f, 0.0f, -36.0f), // 右下の通路 [9][9]
        DirectX::XMFLOAT3(36.0f, 0.0f, -4.0f)   // 右上の通路 [9][1]
    };
    m_enemy->SetCheckpoints(route);

    //m_shelf = std::make_unique<Shelf>();
    //m_shelf->Initialize(gameContext, DirectX::SimpleMath::Vector3(4.0f, 0.0f, -3.0f),
    //                    DirectX::SimpleMath::Vector3(0.0f, 45.0f, 0.0f));
}

void SceneA::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    // プレイヤーの移動処理
    m_player->Update(gameContext, m_stage.get());
    //m_shelf->Update(gameContext);

    if (m_enemy)
    {
        m_enemy->Update(gameContext, m_stage.get(), m_player.get());
    }

    gameContext.debugRenderer.DrawText({10.0f, 10.0f}, L"W,A,S,D : Move Player  /  SPACE : Jump");
          
}

void SceneA::Render(GameContext& gameContext)
{

    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    float aspectRatio = float(size.right) / float(size.bottom);
    XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);

    // Playerクラスからカメラと松明の情報を取得する
    DirectX::XMFLOAT3 cameraPos = m_player->GetCameraPosition();
    DirectX::XMFLOAT3 cameraTarget = m_player->GetCameraTarget();
    Torch* torch = m_player->GetTorch();
    DirectX::XMFLOAT3 torchPos = torch->GetPosition();


    // 取得したカメラ位置を使って、通常のメインカメラのView行列を作成
    XMMATRIX mainView =
        XMMatrixLookAtLH(XMLoadFloat3(&cameraPos), XMLoadFloat3(&cameraTarget), XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    float floorHeight = -2.0f;
    DirectX::XMMATRIX floorWorld = DirectX::XMMatrixTranslation(0.0f, floorHeight, 0.0f);

    // 反射用のキャンバスに描画
    ID3D11RenderTargetView* reflectionRTV = m_floor->GetReflectionRTV();
    ID3D11DepthStencilView* reflectionDSV = m_floor->GetReflectionDSV();

    if (reflectionRTV && reflectionDSV)
    {
        context->OMSetRenderTargets(1, &reflectionRTV, reflectionDSV);

        // ビューポート（描画範囲）を設定
        D3D11_VIEWPORT vp = {};
        vp.Width = (float)size.right;
        vp.Height = (float)size.bottom;
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        vp.TopLeftX = 0;
        vp.TopLeftY = 0;
        context->RSSetViewports(1, &vp);

        // クリアカラーは黒
        const float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        context->ClearRenderTargetView(reflectionRTV, clearColor);
        context->ClearDepthStencilView(reflectionDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

        // 反射行列の作成
        XMVECTOR mirrorPlane = XMVectorSet(0.0f, 1.0f, 0.0f, -floorHeight);
        XMMATRIX reflectMatrix = XMMatrixReflect(mirrorPlane);
        XMMATRIX reflectView = reflectMatrix * mainView;

        // 鏡の世界は裏返るので、カリングを時計回り(CW)に変更
        context->RSSetState(gameContext.commonStates.CullClockwise());
        context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

        // ★ 修正：m_torch の代わりに torch を使用
        m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, reflectView, proj);
        torch->DrawDebug(reflectView, proj);
    }

    // 通常の画面に描画
    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    // メイン画面に戻ってきたら、ビューポートもメイン画面サイズに戻す
    D3D11_VIEWPORT mainVp = {};
    mainVp.Width = (float)size.right;
    mainVp.Height = (float)size.bottom;
    mainVp.MinDepth = 0.0f;
    mainVp.MaxDepth = 1.0f;
    mainVp.TopLeftX = 0;
    mainVp.TopLeftY = 0;
    context->RSSetViewports(1, &mainVp);

    // カリングをなしにして、壁の裏面も描画する
    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
    torch->DrawDebug(mainView, proj);


    // 床の描画
    m_stage->RenderFloors(m_floor.get(), gameContext, torchPos, cameraPos, mainView, proj);

    // 反射テクスチャを空にする
    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(4, 1, &nullSRV);

    //m_shelf->Render(gameContext, mainView, proj);

    if (m_enemy)
    {
        m_enemy->Render(gameContext, mainView, proj);
    }
    m_player->Render(gameContext);
}