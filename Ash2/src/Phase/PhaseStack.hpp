#pragma once

#include "Frame/FrameData.hpp"
#include "IPhase.hpp"

/// @brief フェーズをスタックで管理するクラス
class PhaseStack {
 public:
  explicit PhaseStack(
      std::unique_ptr<IPhase>&& initialPhase, entt::registry& registry
  );

  void update(entt::registry& registry, const FrameData& frameData);

  /// @brief `PhaseCommand::Exit` を受け取り、アプリの終了が要求されたか
  [[nodiscard]] bool isExitRequested() const { return m_exitRequested; }

  /// @brief フェーズが1つも残っていないか
  [[nodiscard]] bool isEmpty() const { return m_stack.empty(); }

  /// @brief すべてのフェーズを上から順に `onBeforePop` を呼んで取り出す
  /// @note 別のスタックを持つフェーズは、自分の `onBeforePop` の先頭で呼ぶ
  void clear(entt::registry& registry);

 private:
  /// @brief スタックの先頭フェーズを取り出す
  void pop(entt::registry& registry);

  /// @brief スタックにフェーズを積む
  void push(entt::registry& registry, std::unique_ptr<IPhase>&& phase);

  /// スタック（末尾が最前面）
  Array<std::unique_ptr<IPhase>> m_stack;

  /// アプリの終了が要求されたか
  bool m_exitRequested = false;
};
