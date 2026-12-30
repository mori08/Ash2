#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"
#include "System/BubbleSystem.hpp"

/// @brief `Diver` を沈ませ、体の周りに泡を出すシステム
class DiverSystem {
 public:
  /// @brief `Diver` を下へ動かす
  ///
  /// 体の下端（`DrawPos`）が `dive.entryY` に届いたら `Submerged`
  /// を付けて泡をまとめて 出す。`Submerged`
  /// を持つものは減速させ、一定の間隔で泡を出す。
  /// @param bubble 色・奥行きの倍率・濃さを共有する
  /// @param area 沼の範囲（上端が水面、下端が画面の下端）
  /// @return このフレームに水に入った位置と奥行き
  [[nodiscard]] static Array<SurfacePoint> Update(
      entt::registry& registry, const FrameData& frameData,
      const DiveConfig& dive, const BubbleConfig& bubble, const RectF& area
  );
};
