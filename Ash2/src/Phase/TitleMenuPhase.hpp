#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>
#include <functional>

#include "IPhase.hpp"

/// 「はじめる」で切り替える開始演出のシナリオセクション名
inline constexpr StringView kTitleStartSectionName = U"TitleStart";

/// @brief タイトル画面の「はじめる」「おわる」のメニュー
/// @note `TitlePhase` の内側のスタックに積む
class TitleMenuPhase : public IPhase {
 public:
  /// @brief メニュー（2ボタン）を生成し、押されたボタンと処理の対応表を作る
  void onAfterPush(entt::registry& registry) override;

  /// @brief
  /// メニュー・選択中の下線を更新し、選ばれたボタンの周りに泡を出し、
  /// 押されたボタンの処理の結果を返す
  /// @note 「はじめる」が押されたら、ボタンと下線を `FadeOut` 付きの独立した
  /// エンティティにして残す。薄れさせるのと破棄は `TitlePhase` が行う
  /// @return 押されたボタンの処理が返す `PhaseCommand`。押されていなければ
  /// `None`
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) override;

  /// @brief メニューのエンティティを破棄し、対応表を空にする
  void onBeforePop(entt::registry& registry) override;

 private:
  /// メニューの親エンティティ（子はボタン）
  entt::entity m_menu = entt::null;
  /// 選ばれた瞬間の泡を次に出せるようになるまでの残り秒数。0 以下なら出せる
  double m_focusBurstWait = 0.0;
  /// ボタンのエンティティ → 押されたときの処理
  HashTable<entt::entity, std::function<PhaseCommand(entt::registry&)>>
      m_actions;
};
