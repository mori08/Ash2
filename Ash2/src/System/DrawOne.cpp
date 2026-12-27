#include "System/DrawOne.hpp"

#include "Util/Overloaded.hpp"

namespace {

/// @brief `vignette.hlsl` の定数バッファ `VignetteParams` と同じ並び
struct VignetteShaderParams {
  /// 楕円の中心（px）
  Float2 center;
  /// 一番暗くなる楕円の横・縦の半径（px）
  Float2 radius;
  /// 縦方向のぼかし幅（px）
  float blur;
};

/// @brief 画面全体にビネットのシェーダーをかけて描く
void DrawVignette(
    const VignetteDrawable& data, const Vec2& center, const ColorF& color
) {
  // static で使い回すと破棄がエンジンの終了後になるため、描くたびに作る
  const ConstantBuffer<VignetteShaderParams> constantBuffer{
      VignetteShaderParams{
          .center = Float2{center},
          .radius = Float2{data.size / 2.0},
          .blur = static_cast<float>(data.blur)
      }
  };
  // b0 は Siv3D が使う
  Graphics2D::SetPSConstantBuffer(1, constantBuffer);
  const ScopedCustomShader2D shader{
      PixelShaderAsset(U"assets/shaders/vignette.hlsl")
  };
  Scene::Rect().draw(color);
}

}  // namespace

void DrawOne(
    const Drawable& drawable, const Vec2& screenPos, const ColorF& color
) {
  std::visit(
      Overloaded{
          [&screenPos, &color](const RectDrawable& data) {
            const RectF rect = [&] {
              switch (data.anchor) {
                case DrawAnchor::BottomCenter:
                  return RectF{
                      Arg::bottomCenter(screenPos), data.size.x, data.size.y
                  };
                case DrawAnchor::TopLeft:
                  return RectF{
                      Arg::topLeft(screenPos), data.size.x, data.size.y
                  };
                case DrawAnchor::Center:
                  return RectF{
                      Arg::center(screenPos), data.size.x, data.size.y
                  };
              }
              throw Error{U"Rect の DrawAnchor が未知の列挙値"};
            }();
            rect.draw(color);
          },
          [&screenPos, &color](const CircleDrawable& data) {
            const Circle circle{screenPos, data.radius};
            circle.draw(color);
          },
          [&screenPos, &color](const ShadowedCircleDrawable& data) {
            const Circle circle{screenPos, data.radius};
            circle.drawShadow(
                Vec2{0.0, 0.0}, data.blur, data.spread,
                ColorF{data.shadowColor, data.shadowColor.a * color.a}
            );
            circle.draw(color);
          },
          [&screenPos, &color](const EllipseFrameDrawable& data) {
            // 図形なので位置は丸めない
            const Ellipse ellipse{screenPos, data.radius.x, data.radius.y};
            ellipse.drawFrame(data.thickness, color);
          },
          [&screenPos, &color](const QuadDrawable& data) {
            // 図形なので位置は丸めない
            const Quad quad{
                screenPos + data.vertices[0], screenPos + data.vertices[1],
                screenPos + data.vertices[2], screenPos + data.vertices[3]
            };
            quad.draw(color);
          },
          [&screenPos, &color](const TextureDrawable& data) {
            // 図形は AA が効くので丸めない。テクスチャのみ整数化する
            const Vec2 anchorPos = Math::Round(screenPos + data.drawOffset);
            switch (data.anchor) {
              case DrawAnchor::BottomCenter:
                data.region.draw(Arg::bottomCenter(anchorPos), color);
                return;
              case DrawAnchor::TopLeft:
                data.region.draw(Arg::topLeft(anchorPos), color);
                return;
              case DrawAnchor::Center:
                data.region.draw(Arg::center(anchorPos), color);
                return;
            }
            throw Error{U"Texture の DrawAnchor が未知の列挙値"};
          },
          [&screenPos, &color](const TextDrawable& data) {
            // テクスチャと同じく整数位置にして、にじみを防ぐ
            const Vec2 anchorPos = Math::Round(screenPos);
            const auto drawText = data.font(data.text.str());
            switch (data.anchor) {
              case DrawAnchor::BottomCenter:
                drawText.draw(Arg::bottomCenter(anchorPos), color);
                return;
              case DrawAnchor::TopLeft:
                drawText.draw(Arg::topLeft(anchorPos), color);
                return;
              case DrawAnchor::Center:
                drawText.draw(Arg::center(anchorPos), color);
                return;
            }
            throw Error{U"Text の DrawAnchor が未知の列挙値"};
          },
          [&screenPos, &color](const VignetteDrawable& data) {
            DrawVignette(data, screenPos, color);
          },
      },
      drawable
  );
}
