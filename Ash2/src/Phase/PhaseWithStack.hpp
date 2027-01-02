#pragma once
#include <Siv3D.hpp>

#include <entt/entt.hpp>
#include <memory>

#include "IPhase.hpp"
#include "Phase/PhaseStack.hpp"

/// @brief 内側に `PhaseStack` を持つフェーズの基底クラス
///
/// 派生クラスは自分の受け持ちだけを書く。自分の受け持ちは、内側のフェーズが
/// 入れ替わっても残り、動き続ける。
/// @note 終わりを決めるのは内側のフェーズだけ
class PhaseWithStack : public IPhase {
 public:
  /// @brief `onAfterPushSelf`
  /// を呼んでから、内側のスタックに最初のフェーズを積む
  void onAfterPush(entt::registry& registry) final;

  /// @brief `updateSelf` を呼んでから、内側のスタックを更新する
  /// @return 内側で終了が要求されたら `Exit`、内側のスタックが空になったら
  /// `Pop`、それ以外は `None`
  [[nodiscard]] PhaseCommand update(
      entt::registry& registry, const FrameData& frameData
  ) final;

  /// @brief 内側のスタックを片付けてから、`onBeforePopSelf` を呼ぶ
  void onBeforePop(entt::registry& registry) final;

 private:
  /// @brief 自分の受け持ちのエンティティを生成する
  virtual void onAfterPushSelf(entt::registry& registry) = 0;

  /// @brief 内側のスタックに最初に積むフェーズを作る
  [[nodiscard]] virtual std::unique_ptr<IPhase> makeFirstPhase() = 0;

  /// @brief 自分の受け持ちを1フレーム進める
  virtual void updateSelf(
      entt::registry& registry, const FrameData& frameData
  ) = 0;

  /// @brief 自分の受け持ちのエンティティを破棄する
  virtual void onBeforePopSelf(entt::registry& registry) = 0;

  /// 内側のスタック（積まれている間だけ値を持つ）
  Optional<PhaseStack> m_inner;
};
