#include <Siv3D.hpp>

#include <entt/entt.hpp>

#include "Config/InputConfig.hpp"
#include "Config/ScenarioData.hpp"
#include "Debug/DebugOnly.hpp"
#include "Frame/FrameData.hpp"
#include "Input/InputDeviceSelector.hpp"
#include "Phase/PhaseStack.hpp"
#include "Phase/ScenarioPhase.hpp"
#include "Setup/GameSetup.hpp"
#include "System/AttachmentSystem.hpp"
#include "System/DrawSystem.hpp"
#include "System/GaugeSystem.hpp"
#include "System/ProjectionSystem.hpp"
#include "System/VignetteSystem.hpp"

namespace {

/// @brief ウィンドウが閉じられるか終了が要求されるまで、フレームの更新と描画を
/// 繰り返す
void RunGameLoop(
    entt::registry& registry, InputDeviceSelector& inputSelector,
    PhaseStack& phaseStack
) {
  while (not phaseStack.isExitRequested() && System::Update()) {
    const FrameData frameData{
        .dt = Scene::DeltaTime(),
        .input = inputSelector.update(registry.ctx().get<InputConfig>()),
    };
    DebugOnly::UpdateConfigReload(registry);
    phaseStack.update(registry, frameData);
    GaugeSystem::Update(registry);
    AttachmentSystem::UpdateTransform(registry);
    ProjectionSystem::Update(registry);
    VignetteSystem::Update(registry, frameData.dt);

    DrawSystem::Draw(registry);
    DebugOnly::DrawColliders(registry);
    DebugOnly::UpdateAutoCapture(frameData.dt);
  }
}

/// @brief ゲームに必要な状態を構築し、ゲームループへ渡す
void Run() {
  InitializeEngine();

  entt::registry registry;
  InitializeRegistry(registry);

  InputDeviceSelector inputSelector;

  PhaseStack phaseStack(
      std::make_unique<ScenarioPhase>(ScenarioPhase::Param{
          .sectionName = DebugOnly::StartSectionOverride().value_or(
              String{kInitSectionName}
          )
      }),
      registry
  );

  RunGameLoop(registry, inputSelector, phaseStack);
}

}  // namespace

void Main() {
  DebugOnly::RunTestsIfRequested();
  DebugOnly::CheckTranslationsIfRequested();
  DebugOnly::OpenDebugConsole();
  DebugOnly::SetScreenshotDirectory();

  try {
    Run();
  } catch (...) {  // NOLINT(bugprone-empty-catch)
    // Siv3D に任せると what() の内容がダイアログに出るため、受け止めて終える
    // 記録はデバッガが投げた時点で取っている
  }
}
