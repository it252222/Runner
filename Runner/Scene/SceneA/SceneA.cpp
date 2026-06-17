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

    m_enemy = std::make_unique<Enemy>();
    m_enemy->Initialize(gameContext, DirectX::XMFLOAT3(8.0f, 0.0f, -4.0f));

    std::vector<DirectX::XMFLOAT3> route = {DirectX::XMFLOAT3(4.0f, 0.0f, -4.0f), DirectX::XMFLOAT3(4.0f, 0.0f, -36.0f),
                                            DirectX::XMFLOAT3(36.0f, 0.0f, -36.0f),
                                            DirectX::XMFLOAT3(36.0f, 0.0f, -4.0f)};
    m_enemy->SetCheckpoints(route);
}

void SceneA::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    m_player->Update(gameContext, m_stage.get());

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

    DirectX::XMFLOAT3 cameraPos = m_player->GetCameraPosition();
    DirectX::XMFLOAT3 cameraTarget = m_player->GetCameraTarget();
    Torch* torch = m_player->GetTorch();
    DirectX::XMFLOAT3 torchPos = torch->GetPosition();

    XMMATRIX mainView =
        XMMatrixLookAtLH(XMLoadFloat3(&cameraPos), XMLoadFloat3(&cameraTarget), XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    float floorHeight = -2.0f;

    // ”½ŽË—p‚Ì•`‰æ
    ID3D11RenderTargetView* reflectionRTV = m_floor->GetReflectionRTV();
    ID3D11DepthStencilView* reflectionDSV = m_floor->GetReflectionDSV();
    if (reflectionRTV && reflectionDSV)
    {
        context->OMSetRenderTargets(1, &reflectionRTV, reflectionDSV);

        D3D11_VIEWPORT vp = {};
        vp.Width = (float)size.right;
        vp.Height = (float)size.bottom;
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        vp.TopLeftX = 0;
        vp.TopLeftY = 0;
        context->RSSetViewports(1, &vp);

        const float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        context->ClearRenderTargetView(reflectionRTV, clearColor);
        context->ClearDepthStencilView(reflectionDSV, D3D11_CLEAR_DEPTH, 1.0f, 0);

        XMVECTOR mirrorPlane = XMVectorSet(0.0f, 1.0f, 0.0f, -floorHeight);
        XMMATRIX reflectMatrix = XMMatrixReflect(mirrorPlane);
        XMMATRIX reflectView = reflectMatrix * mainView;

        context->RSSetState(gameContext.commonStates.CullClockwise());
        context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

        m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, reflectView, proj);
        torch->DrawDebug(reflectView, proj);
    }

    // ’Êí‚Ì‰æ–Ê‚Ì•`‰æ
    ID3D11RenderTargetView* mainRTV = gameContext.deviceResources.GetRenderTargetView();
    ID3D11DepthStencilView* mainDSV = gameContext.deviceResources.GetDepthStencilView();
    context->OMSetRenderTargets(1, &mainRTV, mainDSV);

    D3D11_VIEWPORT mainVp = {};
    mainVp.Width = (float)size.right;
    mainVp.Height = (float)size.bottom;
    mainVp.MinDepth = 0.0f;
    mainVp.MaxDepth = 1.0f;
    mainVp.TopLeftX = 0;
    mainVp.TopLeftY = 0;
    context->RSSetViewports(1, &mainVp);

    context->RSSetState(gameContext.commonStates.CullNone());

    m_stage->RenderWalls(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
    torch->DrawDebug(mainView, proj);

    m_stage->RenderFloors(m_floor.get(), gameContext, torchPos, cameraPos, mainView, proj);

    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(4, 1, &nullSRV);

    if (m_enemy)
    {
        m_enemy->Render(gameContext, mainView, proj);
    }
    m_player->Render(gameContext);

    m_stage->RenderObjects(gameContext, torchPos, torch->GetColor(), torch->GetRange(), cameraPos, mainView, proj);
}