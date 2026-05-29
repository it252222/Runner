// SceneA.cpp (実装例)
#include "pch.h"
#include "SceneA.h"

using namespace DirectX;

void SceneA::OnEnter(GameContext& gameContext)
{
    m_stage = std::make_unique<Stage>();
    m_stage->Initialize(gameContext); // ★ Stageの初期化を呼ぶ

    m_torch = std::make_unique<Torch>();
    m_torch->Initialize(gameContext);

    m_floor = std::make_unique<Floor>();
    m_floor->Initialize(gameContext.deviceResources.GetD3DDevice(), gameContext.deviceResources.GetD3DDeviceContext());

    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f);

    m_cameraPos = DirectX::XMFLOAT3(0.0f, 0.0f, -6.0f); // 全体が見えるように少し後ろへ下げる
}

void SceneA::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    // 松明の移動処理
    m_torch->Update(gameContext);

    // ==========================================
    // ★追加：カメラの移動処理 (W,A,S,D,Q,E キー)
    // ==========================================
    float camSpeed = 3.0f * float(gameContext.timer.GetElapsedSeconds());
    auto state = DirectX::Keyboard::Get().GetState();

    if (state.W)
        m_cameraPos.z += camSpeed; // 前へ
    if (state.S)
        m_cameraPos.z -= camSpeed; // 後ろへ
    if (state.A)
        m_cameraPos.x -= camSpeed; // 左へ
    if (state.D)
        m_cameraPos.x += camSpeed; // 右へ
    if (state.E)
        m_cameraPos.y += camSpeed; // 上へ
    if (state.Q)
        m_cameraPos.y -= camSpeed; // 下へ

    // デバッグテキスト表示
    gameContext.debugRenderer.DrawText({10.0f, 10.0f}, L"I,K,J,L,U,O : Move Torch");
    gameContext.debugRenderer.DrawText({10.0f, 35.0f}, L"W,A,S,D,Q,E : Move Camera"); 
}

void SceneA::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();
    auto size = gameContext.deviceResources.GetOutputSize();
    float aspectRatio = float(size.right) / float(size.bottom);
    XMMATRIX proj = XMMatrixPerspectiveFovLH(XMConvertToRadians(45.0f), aspectRatio, 0.1f, 100.0f);

    XMMATRIX mainView = XMMatrixLookAtLH(XMLoadFloat3(&m_cameraPos), XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f),
                                         XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));

    DirectX::XMFLOAT3 torchPos = m_torch->GetPosition();
    DirectX::XMFLOAT3 cameraPos = m_cameraPos;
    float floorHeight = -2.0f;
    DirectX::XMMATRIX floorWorld = DirectX::XMMatrixTranslation(0.0f, floorHeight, 0.0f);

    // 反射用のキャンバスに描画
    ID3D11RenderTargetView* reflectionRTV = m_floor->GetReflectionRTV();
    ID3D11DepthStencilView* reflectionDSV = m_floor->GetReflectionDSV();

    if (reflectionRTV && reflectionDSV)
    {
        context->OMSetRenderTargets(1, &reflectionRTV, reflectionDSV);

        // ★修正1：描画先を切り替えたら、必ずビューポート（描画範囲）を設定する！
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

        // 反射行列の作成（一番正確な計算式）
        XMVECTOR mirrorPlane = XMVectorSet(0.0f, 1.0f, 0.0f, -floorHeight);
        XMMATRIX reflectMatrix = XMMatrixReflect(mirrorPlane);
        XMMATRIX reflectView = reflectMatrix * mainView;

        // 鏡の世界は裏返るので、カリングを時計回り(CW)に変更
        context->RSSetState(gameContext.commonStates.CullClockwise());
        context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

        m_stage->Render(gameContext, torchPos, m_torch->GetColor(), m_torch->GetRange(), cameraPos, reflectView, proj);
        m_torch->DrawDebug(reflectView, proj);
    }

    // 通常の画面に描画
    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    // メイン画面に戻ってきたら、ビューポートもメイン画面サイズに戻す！
    D3D11_VIEWPORT mainVp = {};
    mainVp.Width = (float)size.right;
    mainVp.Height = (float)size.bottom;
    mainVp.MinDepth = 0.0f;
    mainVp.MaxDepth = 1.0f;
    mainVp.TopLeftX = 0;
    mainVp.TopLeftY = 0;
    context->RSSetViewports(1, &mainVp);

    // 現実世界なのでカリングを反時計回り(CCW)に戻す
    context->RSSetState(gameContext.commonStates.CullCounterClockwise());

    // 壁と松明の描画
    m_stage->Render(gameContext, torchPos, m_torch->GetColor(), m_torch->GetRange(), cameraPos, mainView, proj);
    m_torch->DrawDebug(mainView, proj);

    // 床の描画
    m_floor->Render(gameContext, torchPos, {1, 1, 1}, 10.0f, cameraPos, mainView, proj, floorWorld);

    // t4 スロットを安全に空にする
    ID3D11ShaderResourceView* nullSRV = nullptr;

    context->PSSetShaderResources(4, 1, &nullSRV);
}