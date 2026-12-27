// Screen-edge darkening (ellipse). The darkness is the alpha of the output.
// Keep this file ASCII only: the HLSL compiler reads it with the system code page.

struct PSInput
{
	float4 position : SV_POSITION;
	float4 color : COLOR0;
	float2 uv : TEXCOORD0;
};

cbuffer PSConstants2D : register(b0)
{
	float4 g_colorAdd;
	float4 g_sdfParam;
	float4 g_sdfOutlineColor;
	float4 g_sdfShadowColor;
	float4 g_internal;
}

cbuffer VignetteParams : register(b1)
{
	float2 g_center; // px
	float2 g_radius; // px, where it gets darkest (x > 0, y >= 0)
	float g_blur;    // px, vertical width of the gradation (> 0)
}

float4 PS(PSInput input) : SV_TARGET
{
	const float2 p = input.position.xy - g_center;

	// Squash x by the aspect ratio so that g_radius.y == 0 never divides by zero
	const float d = length(float2(p.x * g_radius.y / g_radius.x, p.y));
	const float t = saturate(1.0 + (d - g_radius.y) / g_blur);

	float4 color = input.color;
	color.a *= smoothstep(0.0, 1.0, t);
	return color + g_colorAdd;
}
