#ifdef _DEBUG
#include <ThirdParty/Catch2/catch.hpp>
#include <entt/entt.hpp>

#include "Frame/FrameData.hpp"
#include "Phase/PhaseWithStack.hpp"

namespace {

/// @brief 外側のフェーズのエンティティが持つ値
struct OuterValue {
  /// 外側のフェーズが更新された回数
  int32 updateCount = 0;
};

/// @brief 内側のフェーズが観測した内容（ctx に積む）
struct InnerRecord {
  /// update で読んだ `OuterValue::updateCount`
  Optional<int32> seenInUpdate;
  /// onBeforePop の時点で残っていた外側のエンティティの数
  Optional<size_t> outerCountOnPop;
};

/// @brief 内側のフェーズが update() で返すコマンドの種類
enum class InnerCommand : uint8 {
  None,
  Pop,
  Exit,
};

/// @brief 観測した内容を `InnerRecord` に残す内側のフェーズ
class InnerPhase : public IPhase {
 public:
  explicit InnerPhase(InnerCommand command) : m_command(command) {}

  PhaseCommand update(entt::registry& registry, const FrameData&) override {
    for (const auto entity : registry.view<OuterValue>()) {
      registry.ctx().get<InnerRecord>().seenInUpdate =
          registry.get<OuterValue>(entity).updateCount;
    }
    switch (m_command) {
      case InnerCommand::None:
        return PhaseCommand::None{};
      case InnerCommand::Pop:
        return PhaseCommand::Pop{};
      case InnerCommand::Exit:
        return PhaseCommand::Exit{};
    }
    return PhaseCommand::None{};
  }

  void onBeforePop(entt::registry& registry) override {
    registry.ctx().get<InnerRecord>().outerCountOnPop =
        registry.view<OuterValue>().size();
  }

 private:
  /// update() で返すコマンド
  InnerCommand m_command;
};

/// @brief `OuterValue` を持つエンティティを1つ作る外側のフェーズ
class OuterPhase : public PhaseWithStack {
 public:
  explicit OuterPhase(InnerCommand command) : m_command(command) {}

 private:
  void onAfterPushSelf(entt::registry& registry) override {
    m_entity = registry.create();
    registry.emplace<OuterValue>(m_entity);
  }

  std::unique_ptr<IPhase> makeFirstPhase() override {
    return std::make_unique<InnerPhase>(m_command);
  }

  void updateSelf(entt::registry& registry, const FrameData&) override {
    ++registry.get<OuterValue>(m_entity).updateCount;
  }

  void onBeforePopSelf(entt::registry& registry) override {
    registry.destroy(m_entity);
  }

  /// 内側のフェーズに返させるコマンド
  InnerCommand m_command;
  /// 自分が作ったエンティティ
  entt::entity m_entity = entt::null;
};

/// @brief `InnerRecord` を ctx に積んだ registry で push 済みにする
void PushPhase(entt::registry& registry, OuterPhase& phase) {
  registry.ctx().emplace<InnerRecord>();
  phase.onAfterPush(registry);
}

}  // namespace

TEST_CASE("PhaseWithStack::update - updates itself before the inner") {
  entt::registry registry;
  OuterPhase phase{InnerCommand::None};
  PushPhase(registry, phase);

  const auto command = phase.update(registry, FrameData{});

  REQUIRE(std::holds_alternative<PhaseCommand::None>(command.value()));
  const auto& record = registry.ctx().get<InnerRecord>();
  REQUIRE(record.seenInUpdate.has_value());
  REQUIRE(*record.seenInUpdate == 1);
}

TEST_CASE("PhaseWithStack::update - returns Exit when the inner exits") {
  entt::registry registry;
  OuterPhase phase{InnerCommand::Exit};
  PushPhase(registry, phase);

  const auto command = phase.update(registry, FrameData{});

  REQUIRE(std::holds_alternative<PhaseCommand::Exit>(command.value()));
}

TEST_CASE("PhaseWithStack::update - returns Pop when the inner runs out") {
  entt::registry registry;
  OuterPhase phase{InnerCommand::Pop};
  PushPhase(registry, phase);

  const auto command = phase.update(registry, FrameData{});

  REQUIRE(std::holds_alternative<PhaseCommand::Pop>(command.value()));
}

TEST_CASE("PhaseWithStack::onBeforePop - clears the inner before itself") {
  entt::registry registry;
  OuterPhase phase{InnerCommand::None};
  PushPhase(registry, phase);

  phase.onBeforePop(registry);

  const auto& record = registry.ctx().get<InnerRecord>();
  REQUIRE(record.outerCountOnPop.has_value());
  REQUIRE(*record.outerCountOnPop == 1);
  REQUIRE(registry.view<OuterValue>().empty());
}

#endif
