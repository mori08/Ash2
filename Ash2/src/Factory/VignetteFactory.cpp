#include "Factory/VignetteFactory.hpp"

#include "Component/DrawColor.hpp"
#include "Component/DrawPos.hpp"
#include "Component/Drawable.hpp"
#include "Component/Vignette.hpp"

entt::entity VignetteFactory::Create(entt::registry& registry) {
  const auto entity = registry.create();
  registry.emplace<Vignette>(entity, Vignette{.target = U"none"});
  registry.emplace<DrawPos>(
      entity, DrawPos{.pos = Scene::CenterF(), .layer = DrawLayer::kVignette}
  );
  // 大きさと濃さは VignetteSystem::Update が毎フレーム書き込む
  registry.emplace<Drawable>(
      entity, VignetteDrawable{.size = SizeF{1.0, 1.0}, .blur = 1.0}
  );
  registry.emplace<DrawColor>(entity, DrawColor{.color = ColorF{0.0, 0.0}});
  return entity;
}
