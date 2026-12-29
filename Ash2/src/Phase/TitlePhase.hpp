#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "IPhase.hpp"
#include "Phase/PhaseStack.hpp"

/// @brief
/// タイトル画面フェーズ（背景・水面線・植物・昇る泡と火の粉・ロゴと、開始演出で
/// 落ちて沈む主人公）
///
/// メニューと開始演出は内側のスタックで動かす。
class TitlePhase : public IPhase {
 public:
  /// @brief TitlePhase の生成パラメータ（引数なし）
  struct Param {};

  TitlePhase() = default;

  explicit TitlePhase(const Param& /*param*/) : TitlePhase() {}

  /// @brief 背景・空・水面線・植物・ロゴを生成し、内側のスタックに
  /// `TitleMenuPhase` を積む
  void onAfterPush(entt::registry& registry) override;

  /// @brief
  /// 植物・薄れるメニュー・主人公・泡・波紋・火の粉を更新してから、内側のスタックを
  /// 更新する
  /// @note 泡は最初の呼び出しで1つ出し、以降は設定の間隔（ばらつきあり）で出す
  /// @return 内側で終了が要求されたら `Exit`、内側のスタックが空になったら
  /// `Pop`、それ以外は `None`
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) override;

  /// @brief 内側のスタックを片付け、背景・空・水面線・植物・薄れる途中の
  /// メニュー・主人公・泡・波紋・火の粉・ロゴのエンティティを破棄する
  void onBeforePop(entt::registry& registry) override;

 private:
  /// @brief
  /// 植物を揺らし、消えるメニューを薄れさせ、間隔が来たら泡を出し、主人公を沈ませ、出ている泡を昇らせ、
  /// 割れた所に波紋と火の粉を出す
  void updateBackground(entt::registry& registry, const FrameData& frameData);

  /// 背景（画面全体の矩形）のエンティティ
  entt::entity m_background = entt::null;
  /// 空（水面線より上の矩形）のエンティティ
  entt::entity m_sky = entt::null;
  /// 水面線（横長の矩形）のエンティティ
  entt::entity m_surfaceLine = entt::null;
  /// ロゴ画像のエンティティ
  entt::entity m_logo = entt::null;
  /// 植物の親エンティティ（子は棒）
  Array<entt::entity> m_plants;
  /// 次の泡を出すまでの残り秒数。0 以下になったら出す
  double m_bubbleWait = 0.0;
  /// メニューと開始演出を動かすスタック（積まれている間だけ値を持つ）
  Optional<PhaseStack> m_inner;
};
