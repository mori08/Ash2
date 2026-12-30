#pragma once
#include <Siv3D.hpp>

#include "Config/TextKey.hpp"

/// @brief 植物の棒1本分の形（全株で共通）
struct PlantStemConfig {
  /// 株の中心からの基準の横間隔（px。負が左）
  double dx;
  /// 棒の高さ（px）
  double height;
};

/// @brief 植物1株分の配置と揺れ方
struct PlantConfig {
  /// 根元の x 座標（論理座標、px）
  double x;
  /// 1往復の秒数（0 より大きい）
  double period;
  /// 出だしのずれ。1周期を 1.0 とした割合
  double offset;
};

/// @brief 泡の出方と動き
struct BubbleConfig {
  /// 泡の色（不透明度は使わない）
  ColorF color;
  /// 泡を出す間隔の平均（秒。0 より大きい）
  double interval;
  /// 間隔のばらつき。`interval` に対する割合（0 以上 1 未満）
  double intervalJitter;
  /// 割れる位置の上端を水面から下げる量（px）
  double popMargin;
  /// 水面での縮小率。画面の下端では 1
  double farScale;
  /// 割れるときの不透明度（生まれたときは 0）
  double popAlpha;
  /// 縮小する前の昇る距離（px。0 より大きい）
  double rise;
  /// 縮小する前の昇る速さ（px/秒。0 より大きい）
  double speed;
  /// 縮小する前の半径（px。0 より大きい）
  double radius;
};

/// @brief 波紋の出方と広がり方（泡が割れたときと、主人公が水に入ったとき）
struct RippleConfig {
  /// 波紋の色（不透明度は使わない）
  ColorF color;
  /// 出てから消えるまでの秒数（0 より大きい）
  double life;
  /// 広がり始めの横半径（px。奥行きの倍率を掛ける前。0 より大きい）
  double startRadius;
  /// 広がりきったときの横半径（px。奥行きの倍率を掛ける前。0 より大きい）
  double endRadius;
  /// 縦半径 / 横半径（0 より大きい）
  double aspect;
  /// 線の太さ（px。0 より大きい）
  double thickness;
  /// 水面での大きさの倍率。画面の下端では 1
  double farScale;
};

/// @brief 値の範囲（生まれるたびにこの間から選ぶ）
struct ValueRange {
  /// 下限（0 より大きい）
  double min;
  /// 上限（下限以上）
  double max;
};

/// @brief 泡が割れたときの火の粉の出方と動き
struct SparkConfig {
  /// 円の色
  ColorF color;
  /// 円の周りのにじみの色（不透明度は使わない）
  ColorF shadowColor;
  /// 円の半径（px。奥行きの倍率を掛ける前。0 より大きい）
  double radius;
  /// にじみのぼかしの大きさ（px。奥行きの倍率を掛ける前。0 より大きい）
  double blur;
  /// にじみの広がり（px。奥行きの倍率を掛ける前。0 より大きい）
  double spread;
  /// 水面での大きさ・速さの倍率。画面の下端では 1
  double farScale;
  /// 昇る速さ（px/秒。奥行きの倍率を掛ける前）
  ValueRange riseSpeed;
  /// 横揺れの振れ幅（px。奥行きの倍率を掛ける前）
  ValueRange swayAmplitude;
  /// 横揺れの1往復の秒数
  ValueRange swayPeriod;
  /// 画面の上端から出てもにじみが見えなくなるまで消さない余裕（px。0
  /// より大きい）
  double offscreenMargin;
};

/// @brief 選択中のボタンの下線の見た目と伸び方
struct FocusUnderlineConfig {
  /// ボタンの中心から下線の中心までの下向きのずれ（px）
  double offsetY;
  /// 伸びきったときの半幅（px。0 より大きい）
  double halfWidth;
  /// 中央の厚み（px。0 より大きい）
  double thickness;
  /// 幅 0 から伸びきるまでの秒数（0 より大きい）
  double growDuration;
  /// 下線の色
  ColorF color;
};

/// @brief ボタンが選ばれた瞬間に出す泡の出方
///
/// 距離・速さ・半径は奥行きの倍率を掛ける前の値。色・奥行きの倍率・割れる
/// ときの不透明度は `BubbleConfig` と共有する。
struct FocusBurstConfig {
  /// 泡の数（0 以上）
  int32 count;
  /// 次に出せるようになるまでの秒数（0 より大きい）
  double cooldown;
  /// 割れる位置の、ボタンの中心からの横のずれの大きさ（px。左右はランダムに
  /// 選ぶ）
  ValueRange offsetX;
  /// 割れる位置の、ボタンの中心からの縦のずれの下限（px。負が上）
  double popOffsetYMin;
  /// 割れる位置の、ボタンの中心からの縦のずれの上限（下限以上）
  double popOffsetYMax;
  /// 昇る距離（px）
  ValueRange rise;
  /// 昇る速さ（px/秒）
  ValueRange speed;
  /// 半径（px）
  ValueRange radius;
};

/// @brief 水に入った瞬間に、しぶきとして飛び散る火の粉の出方
///
/// 色・奥行きの倍率・勢いが収まった後の動きは `SparkConfig` と共有する。
struct SparkSplashConfig {
  /// 火の粉の数（0 以上）
  int32 count;
  /// 飛び出す速さ（px/秒。奥行きの倍率を掛ける前）
  ValueRange speed;
  /// 飛び出す向きの、真上から左右への最大の開き（度。0 より大きい）
  double angle;
  /// 飛び出した勢いが約 37% に落ちるまでの秒数（0 より大きい）
  double slowdownTime;
  /// `SparkConfig` の大きさに掛ける倍率
  ValueRange size;
};

/// @brief 開始演出で主人公が落ちて沈む動きと、そのとき出す泡
///
/// 泡の距離・速さ・半径は奥行きの倍率を掛ける前の値。色・奥行きの倍率・濃さは
/// `BubbleConfig` と共有する。
struct DiveConfig {
  /// 主人公の絵に掛ける色（黒で影絵になる）
  ColorF color;
  /// 落ちる位置の x 座標（論理座標、px）
  double x;
  /// 水に入る位置の y 座標（論理座標、px。0 より大きい）
  double entryY;
  /// 水に入るまでの速さ（px/秒。0 より大きい）
  double fallSpeed;
  /// 水中で減速した後の速さ（px/秒。0 より大きい）
  double sinkSpeed;
  /// 水中で `sinkSpeed` との差が約 37% になるまでの秒数（0 より大きい）
  double slowdownTime;
  /// 水に入った瞬間の泡の数（0 以上）
  int32 splashCount;
  /// 沈む間に泡を1つ出す間隔（秒。0 より大きい）
  double trailInterval;
  /// 泡が出る範囲の、体の中心から左右の端まで（px。0 より大きい）
  double bodyHalfWidth;
  /// 泡が出る範囲の、体の下端から上の端まで（px。0 より大きい）
  double bodyHeight;
  /// 泡の割れる位置の、`entryY` からの縦のばらつき（px。0 より大きい）
  double popSpread;
  /// 泡の昇る距離の下限（px）。体がこれより深ければ、体の所から昇る
  ValueRange rise;
  /// 泡の昇る速さ（px/秒）
  ValueRange speed;
  /// 泡の半径（px）
  ValueRange radius;
  /// 水に入った瞬間の火の粉
  SparkSplashConfig sparkSplash;
};

/// @brief タイトル画面の配置・色の設定値
struct TitleConfig {
  /// ロゴの中心の y 座標（論理座標、px）
  double logoY;
  /// 1つ目のボタンの中心の y 座標（論理座標、px）
  double menuY;
  /// ボタンの中心同士の縦の間隔（px）
  double menuSpacing;
  /// 「はじめる」を押してからメニューが薄れて消えるまでの秒数（0 より大きい）
  double menuFadeDuration;
  /// ボタンの当たり範囲の幅（px）
  double buttonWidth;
  /// ボタンの当たり範囲の高さ（px）
  double buttonHeight;
  /// 背景（画面全体）の色
  ColorF backgroundColor;
  /// 空（水面線より上）の色
  ColorF skyColor;
  /// 水面線の色
  ColorF surfaceLineColor;
  /// ロゴに乗算する色
  ColorF logoColor;
  /// 選択されていないボタンの文字色
  ColorF buttonNormalColor;
  /// 選択中のボタンの文字色
  ColorF buttonFocusedColor;
  /// 「はじめる」ボタンの文
  TextKey startLabel;
  /// 「おわる」ボタンの文
  TextKey quitLabel;
  /// 水面線の中心の y 座標（論理座標、px）
  double surfaceY;
  /// 水面線の太さ（px）
  double surfaceLineWidth;
  /// 植物の色
  ColorF plantColor;
  /// 植物の棒の幅（px）
  double plantStemWidth;
  /// 棒の間隔の振れ幅。基準の間隔に対する割合（0.45 なら 0.55〜1.45 倍）
  double plantSpreadAmplitude;
  /// 株の形。棒ごとの基準の間隔と高さ。空なら植物は出ない
  Array<PlantStemConfig> plantStems;
  /// 株の配置と揺れ方。空なら植物は出ない
  Array<PlantConfig> plants;
  /// 泡の出方と動き
  BubbleConfig bubble;
  /// 泡が割れたときの波紋の出方と広がり方
  RippleConfig ripple;
  /// 泡が割れたときの火の粉の出方と動き
  SparkConfig spark;
  /// 選択中のボタンの下線の見た目と伸び方
  FocusUnderlineConfig focusUnderline;
  /// ボタンが選ばれた瞬間に出す泡の出方
  FocusBurstConfig focusBurst;
  /// 開始演出で主人公が落ちて沈む動き
  DiveConfig dive;
  /// 主人公が水に入った位置に出す波紋
  RippleConfig diveRipple;

  /// @brief 沼の範囲（上端が水面、下端が画面の下端）
  /// @param sceneSize 画面の大きさ（px）
  [[nodiscard]] RectF swampArea(const SizeF& sceneSize) const {
    return RectF{0.0, surfaceY, sceneSize.x, sceneSize.y - surfaceY};
  }

  /// @brief TOML からタイトル画面の設定を生成する
  /// @throw Error 必須キーの欠落・型違い、ラベルの `text_id` が不正なとき、
  /// `period` が 0 以下のとき、
  /// `[bubble]` `[ripple]` `[spark]` `[focus_underline]` `[focus_burst]`
  /// `[dive]` `[dive_ripple]` の値が不正なとき
  [[nodiscard]] static TitleConfig FromToml(const TOMLValue& toml);
};
