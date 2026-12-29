#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/TitleConfig.hpp"
#include "Frame/FrameData.hpp"

/// @brief 泡が割れたことの知らせ
struct BubblePop {
  /// 割れた位置（画面座標、px）
  Vec2 pos;
  /// 割れた位置の奥行き。水面で 0、画面の下端で 1
  double depthRate;
};

/// @brief 泡ごとに変わる値（奥行きの倍率を掛ける前）
struct BubbleParam {
  /// 割れる位置（画面座標、px）
  Vec2 popPos;
  /// 昇る距離（px）
  double rise;
  /// 昇る速さ（px/秒）
  double speed;
  /// 半径（px）
  double radius;
  /// 生まれたときの不透明度
  double birthAlpha = 0.0;
};

/// @brief 泡を生み、昇らせ、割れたら消すシステム
class BubbleSystem {
 public:
  /// @brief 泡を1つ作る
  /// @param area 沼の範囲（上端が水面、下端が画面の下端）
  /// @note 割れる位置は乱数で選ぶ。奥（上）の泡ほど遅く、短く昇る
  static void Spawn(
      entt::registry& registry, const FrameData& frameData,
      const BubbleConfig& config, const RectF& area
  );

  /// @brief 割れる位置などを指定して泡を1つ作る
  /// @param area 沼の範囲（上端が水面、下端が画面の下端）
  /// @param param 泡ごとの値。距離・速さ・半径には奥行きの倍率を掛ける
  /// @note 色・奥行きの倍率・割れるときの不透明度は `config` を使う。
  /// `param.popPos` は `area` の縦の範囲内であること
  static void SpawnAt(
      entt::registry& registry, const BubbleConfig& config, const RectF& area,
      const BubbleParam& param
  );

  /// @brief 指定した高さで生まれる泡の、割れる y 座標を返す
  ///
  /// 返した値を `BubbleParam::popPos` の y にして `SpawnAt` に渡すと、泡は
  /// `startY` で生まれる。
  /// @param area 沼の範囲（上端が水面、下端が画面の下端）
  /// @param startY 泡が生まれる y 座標（画面座標、px）
  /// @param rise 昇る距離（px。奥行きの倍率を掛ける前）
  /// @note 戻り値は `area` の外になりうる
  [[nodiscard]] static double PopY(
      const BubbleConfig& config, const RectF& area, double startY, double rise
  );

  /// @brief 泡を昇らせ、濃さを変え、割れた泡を消す
  /// @return このフレームで割れた泡の知らせ
  [[nodiscard]] static Array<BubblePop> Update(
      entt::registry& registry, const FrameData& frameData
  );
};
