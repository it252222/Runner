#pragma once
#include "GameContext.h"
#include "TextRenderer.h"
// ★ #include "../GameScene/Game/Inventory.h" は削除し、Item.hを読み込むようにします
#include "../GameScene/Game/LootObject/Item.h" // ※環境に合わせてパスは調整してください
#include <vector>
#include <string>
#include <wrl/client.h>
#include <SpriteBatch.h>
#include <memory>

class Result
{
public:
    void Initialize(GameContext& context);
    void Update(GameContext& context);
    void Render(GameContext& context);

    // ★ 引数を Inventory から「アイテムのリスト」に変更
    void Show(const std::vector<std::shared_ptr<Item>>& items);

    bool IsActive() const
    {
        return m_isActive;
    }

private:
    void CreateBlankTexture(ID3D11Device* device);
    std::wstring ToWString(const std::string& str);

    bool m_isActive = false;
    int m_totalValue = 0;
    float m_displayValue = 0.0f;

    struct ResultItem
    {
        std::wstring name;
        int value;
    };
    std::vector<ResultItem> m_extractedItems;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_blankTexture;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;
    std::unique_ptr<DirectX::CommonStates> m_states;
    std::unique_ptr<TextRenderer> m_textRenderer;
    std::unique_ptr<TextRenderer> m_largeTextRenderer;
};