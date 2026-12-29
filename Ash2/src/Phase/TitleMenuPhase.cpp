#include "Phase/TitleMenuPhase.hpp"

#include "Component/DrawColor.hpp"
#include "Component/Drawable.hpp"
#include "Component/FadeOut.hpp"
#include "Component/FocusColor.hpp"
#include "Component/FocusUnderline.hpp"
#include "Component/Hierarchy.hpp"
#include "Component/Menu.hpp"
#include "Config/TextCatalog.hpp"
#include "Config/TitleConfig.hpp"
#include "Debug/Debug.hpp"
#include "Factory/MenuFactory.hpp"
#include "Frame/FrameData.hpp"
#include "Phase/ScenarioPhase.hpp"
#include "System/FocusBurstSystem.hpp"
#include "System/FocusColorSystem.hpp"
#include "System/FocusUnderlineSystem.hpp"
#include "System/MenuSystem.hpp"
#include "UiFonts.hpp"

namespace {
/// @brief ボタンに文字と選択色を付ける
void AddButtonLook(
    entt::registry& registry, entt::entity button, const LocalizedText& label,
    const TitleConfig& config
) {
  registry.emplace<Drawable>(
      button, TextDrawable{.text = label, .font = FontAsset{UiFonts::kLarge}}
  );
  registry.emplace<DrawColor>(
      button, DrawColor{.color = config.buttonNormalColor}
  );
  registry.emplace<FocusColor>(
      button,
      FocusColor{
          .normal = config.buttonNormalColor,
          .focused = config.buttonFocusedColor
      }
  );
}

/// @brief ボタンと選択中の下線をメニューから切り離し、薄れて消えるようにする
void FadeOutButtons(
    entt::registry& registry, entt::entity menu, double duration
) {
  // 走査中に Detach しないよう、先に集める
  Array<entt::entity> targets;
  for (const auto button : Hierarchy::Children(registry, menu)) {
    targets.push_back(button);
    for (const auto underline : Hierarchy::Children(registry, button)) {
      targets.push_back(underline);
    }
  }
  for (const auto entity : targets) {
    Hierarchy::Detach(registry, entity);
    registry.remove<Button, Focused, FocusColor, FocusUnderline>(entity);
    registry.emplace<FadeOut>(
        entity, FadeOut{.duration = duration, .remaining = duration}
    );
  }
}
}  // namespace

void TitleMenuPhase::onAfterPush(entt::registry& registry) {
  const auto& config = registry.ctx().get<TitleConfig>();

  // 上下が互いを指すため、2ボタンを先に作ってから設定する
  m_menu = registry.create();
  const auto startButton = registry.create();
  const auto quitButton = registry.create();
  const double centerX = Scene::CenterF().x;
  const SizeF buttonSize{config.buttonWidth, config.buttonHeight};

  MenuFactory::SetupMenu(registry, m_menu, startButton);
  MenuFactory::SetupButton(
      registry, startButton, m_menu,
      {.pos = Vec2{centerX, config.menuY},
       .size = buttonSize,
       .down = quitButton}
  );
  MenuFactory::SetupButton(
      registry, quitButton, m_menu,
      {.pos = Vec2{centerX, config.menuY + config.menuSpacing},
       .size = buttonSize,
       .up = startButton}
  );
  const auto& catalog = registry.ctx().get<TextCatalog>();
  AddButtonLook(registry, startButton, catalog.text(config.startLabel), config);
  AddButtonLook(registry, quitButton, catalog.text(config.quitLabel), config);

  m_focusBurstWait = 0.0;

  m_actions.clear();
  // メニューは薄れて消え、開始演出だけが残る
  m_actions[startButton] = [menu = m_menu](entt::registry& registry) {
    APP_LOG(U"[TitleMenuPhase] はじめる が押された");
    FadeOutButtons(
        registry, menu, registry.ctx().get<TitleConfig>().menuFadeDuration
    );
    return PhaseCommand{PhaseCommand::Reset{
        .nextPhase = std::make_unique<ScenarioPhase>(
            ScenarioPhase::Param{.sectionName = String{kTitleStartSectionName}}
        )
    }};
  };
  m_actions[quitButton] = [](entt::registry&) {
    APP_LOG(U"[TitleMenuPhase] おわる が押された");
    return PhaseCommand{PhaseCommand::Exit{}};
  };
}

PhaseCommand TitleMenuPhase::update(
    entt::registry& registry, const FrameData& frameData
) {
  const auto& config = registry.ctx().get<TitleConfig>();

  const auto [pressed, focusEntered] =
      MenuSystem::Update(registry, frameData.input, m_menu);
  FocusColorSystem::Update(registry);
  FocusUnderlineSystem::Update(
      registry, frameData.dt, focusEntered, config.focusUnderline
  );

  // 選択を素早く切り替えても泡が増え続けないよう、間隔を空ける
  m_focusBurstWait -= frameData.dt;
  if (focusEntered && m_focusBurstWait <= 0.0) {
    m_focusBurstWait = config.focusBurst.cooldown;
    FocusBurstSystem::Spawn(
        registry, frameData, focusEntered, config.focusBurst, config.bubble,
        config.swampArea(Scene::Size())
    );
  }

  if (!pressed) return PhaseCommand::None{};
  const auto it = m_actions.find(*pressed);
  if (it == m_actions.end()) {
    throw Error{U"TitleMenuPhase: 押されたボタンに対応する処理がありません"};
  }
  return it->second(registry);
}

void TitleMenuPhase::onBeforePop(entt::registry& registry) {
  Hierarchy::DestroyWithChildren(registry, m_menu);
  m_menu = entt::null;
  m_actions.clear();
}
