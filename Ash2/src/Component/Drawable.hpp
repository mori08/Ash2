#pragma once
#include <Siv3D.hpp>

#include <array>
#include <variant>

#include "Config/LocalizedText.hpp"

/// @brief WorldPos / DrawPos を描画範囲のどの点に合わせるか
enum class DrawAnchor : uint8 {
  /// 描画範囲の中心
  Center,
  /// 描画範囲の下端中央
  BottomCenter,
  /// 描画範囲の左上
  TopLeft,
};

/// @brief 矩形描画データ
struct RectDrawable {
  /// 描画サイズ（幅・高さ）
  SizeF size;
  DrawAnchor anchor = DrawAnchor::Center;
};

/// @brief 円描画データ
struct CircleDrawable {
  double radius;
};

/// @brief 影の付いた円の描画データ（円は DrawColor、影は shadowColor）
struct ShadowedCircleDrawable {
  double radius;
  /// 影の色（不透明度に DrawColor の不透明度を掛ける）
  ColorF shadowColor;
  /// 影のぼかしの大きさ（px）
  double blur;
  /// 影の広がり（px）
  double spread;
};

/// @brief 楕円の枠線の描画データ
struct EllipseFrameDrawable {
  /// 横・縦の半径（px）
  Vec2 radius;
  /// 線の太さ（px）
  double thickness;
};

/// @brief 四角形の描画データ（Siv3D の `Quad` に対応）
struct QuadDrawable {
  static constexpr size_t kVertexCount = 4;
  /// 描画位置からの相対座標（px）の頂点。描く順（時計回りか反時計回り）で
  /// 並べ、辺が交差しないこと
  std::array<Vec2, kVertexCount> vertices;
};

/// @brief テクスチャ描画データ
struct TextureDrawable {
  TextureRegion region;
  /// anchor が示す位置からのずれ
  Vec2 drawOffset{0, 0};
  DrawAnchor anchor = DrawAnchor::Center;
};

/// @brief 文字描画データ
struct TextDrawable {
  /// 描画する文字列
  LocalizedText text;
  Font font;
  DrawAnchor anchor = DrawAnchor::Center;
};

/// @brief ビネット（画面の縁の暗がり）の描画データ
///
/// 画面全体を塗り、DrawPos の位置を中心とする楕円の外側ほど DrawColor
/// を濃くする。
struct VignetteDrawable {
  /// 一番暗くなる楕円の横幅・縦幅（px。横幅は 0 より大きく、縦幅は 0 以上）
  SizeF size;
  /// 縦方向のぼかし幅（px。0 より大きい）
  double blur;
};

/// @brief 描画コンポーネント（描画データの variant）
using Drawable = std::variant<
    RectDrawable, CircleDrawable, ShadowedCircleDrawable, EllipseFrameDrawable,
    QuadDrawable, TextureDrawable, TextDrawable, VignetteDrawable>;
