#pragma once

// ゲームエンジン側コンポーネント
#include "../GameEngine/Engine/Component/RigidBodyComponent.h"      // 剛体コンポーネント
#include "../GameEngine/Engine/Component/SphereColliderComponent.h" // 球コライダーコンポーネント
#include "../GameEngine/Engine/Component/BoxColliderComponent.h"    // ボックスコライダーコンポーネント
#include "../GameEngine/Engine/Component/MeshRendererComponent.h"   // メッシュレンダラーコンポーネント

// ゲーム側コンポーネント
#include "Component/DoorComponent.h"                                // ドアコンポーネント
#include "Component/LightComponent.h"                               // ライトコンポーネント
#include "Component/ItemComponent.h"								// アイテムコンポーネント
#include "Component/TutorialTextComponent.h"                        // テキストコンポーネント"