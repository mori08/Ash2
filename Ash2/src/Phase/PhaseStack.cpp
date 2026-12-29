#include "Phase/PhaseStack.hpp"

#include "Util/Overloaded.hpp"

PhaseStack::PhaseStack(
    std::unique_ptr<IPhase>&& initialPhase, entt::registry& registry
) {
  push(registry, std::move(initialPhase));
}

void PhaseStack::update(entt::registry& registry, const FrameData& frameData) {
  if (m_stack.empty()) {
    throw Error{U"フェーズスタックが空のまま更新された"};
  }

  auto command = m_stack.back()->update(registry, frameData);

  std::visit(
      Overloaded{
          [](const PhaseCommand::None&) {},
          [&](const PhaseCommand::Pop&) { pop(registry); },
          [&](PhaseCommand::Push& cmd) {
            push(registry, std::move(cmd.nextPhase));
          },
          [&](PhaseCommand::Reset& cmd) {
            clear(registry);
            push(registry, std::move(cmd.nextPhase));
          },
          [&](const PhaseCommand::Exit&) { m_exitRequested = true; },
      },
      command.value()
  );
}

void PhaseStack::clear(entt::registry& registry) {
  while (not m_stack.empty()) {
    pop(registry);
  }
}

void PhaseStack::pop(entt::registry& registry) {
  m_stack.back()->onBeforePop(registry);
  m_stack.pop_back();
}

void PhaseStack::push(
    entt::registry& registry, std::unique_ptr<IPhase>&& phase
) {
  if (phase == nullptr) {
    throw Error{U"積むフェーズが nullptr"};
  }
  m_stack.push_back(std::move(phase));
  m_stack.back()->onAfterPush(registry);
}
