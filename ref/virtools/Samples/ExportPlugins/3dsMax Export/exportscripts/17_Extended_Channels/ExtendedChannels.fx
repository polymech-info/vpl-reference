// Vertex Data
// 
// Retrieves float4 datas for each vertex store in TEXCOORD2

float4x4 Wvp        : WORLDVIEWPROJECTION;

texture tex : TEXTURE;
float4 emi : EMISSIVE;

struct VSOUT {
	float4 Pos : POSITION;
	float4 Col : COLOR;
	float2 UV : TEXCOORD0;
};

VSOUT VertexData_FLOAT1V_VS(
	float4 Pos : POSITION,
	float4 Norm : NORMAL,
	float2 UV : TEXCOORD0,
	float 	FLOAT1V : TEXCOORD1)
{
	VSOUT Out;
	Out.Pos = mul(Pos,Wvp);
	Out.Col.r = FLOAT1V;
	Out.Col.g = FLOAT1V;
	Out.Col.b = FLOAT1V;
	Out.Col.a = 1;
	Out.UV = UV;
	return Out;
}

VSOUT VertexData_FLOAT1R_VS(
	float4 Pos : POSITION,
	float4 Norm : NORMAL,
	float2 UV : TEXCOORD0,
	float 	FLOAT1R: TEXCOORD2)
{
	VSOUT Out;
	Out.Pos = mul(Pos,Wvp);
	Out.Col.r = FLOAT1R;
	Out.Col.g = 0;
	Out.Col.b = 0;
	Out.Col.a = 1;
	Out.UV = UV;
	return Out;
}

VSOUT VertexData_FLOAT2UV_VS(
	float4 Pos : POSITION,
	float4 Norm : NORMAL,
	float2 UV : TEXCOORD0,
	float2 	FLOAT2UV: TEXCOORD3)
{
	VSOUT Out;
	Out.Pos = mul(Pos,Wvp);
	Out.Col.r = FLOAT2UV[0];
	Out.Col.g = FLOAT2UV[1];
	Out.Col.b = 0;
	Out.Col.a = 1;
	Out.UV = UV;
	return Out;
}

VSOUT VertexData_FLOAT2RG_VS(
	float4 Pos : POSITION,
	float4 Norm : NORMAL,
	float2 UV : TEXCOORD0,
	float2 	FLOAT2RG : TEXCOORD4)
{
	VSOUT Out;
	Out.Pos = mul(Pos,Wvp);
	Out.Col.r = FLOAT2RG[0];
	Out.Col.g = FLOAT2RG[1];
	Out.Col.b = 0;
	Out.Col.a = 1;
	Out.UV = UV;
	return Out;
}

VSOUT VertexData_FLOAT3RGB_VS(
	float4 Pos : POSITION,
	float4 Norm : NORMAL,
	float2 UV : TEXCOORD0,
	float3 	FLOAT3RGB: TEXCOORD5 )
{
	VSOUT Out;
	Out.Pos = mul(Pos,Wvp);
	Out.Col.r = FLOAT3RGB[0];
	Out.Col.g = FLOAT3RGB[1];
	Out.Col.b = FLOAT3RGB[2];
	Out.Col.a = 1;
	Out.UV = UV;
	return Out;
}

technique FLOAT1V
{
	pass p
	{
		Texture[0] = <tex>;
		AlphaBlendEnable = TRUE;
		SrcBlend = SRCALPHA;
		DestBlend = INVSRCALPHA;
		VertexShader = compile vs_1_1 VertexData_FLOAT1V_VS();
	}
}

technique FLOAT1R
{
	pass p
	{
		Texture[0] = <tex>;
		AlphaBlendEnable = TRUE;
		SrcBlend = SRCALPHA;
		DestBlend = INVSRCALPHA;
		VertexShader = compile vs_1_1 VertexData_FLOAT1R_VS();
	}
}

technique FLOAT2UV
{
	pass p
	{
		Texture[0] = <tex>;
		AlphaBlendEnable = TRUE;
		SrcBlend = SRCALPHA;
		DestBlend = INVSRCALPHA;
		VertexShader = compile vs_1_1 VertexData_FLOAT2UV_VS();
	}
}

technique FLOAT2RG
{
	pass p
	{
		Texture[0] = <tex>;
		AlphaBlendEnable = TRUE;
		SrcBlend = SRCALPHA;
		DestBlend = INVSRCALPHA;
		VertexShader = compile vs_1_1 VertexData_FLOAT2RG_VS();
	}
}

technique FLOAT3RGB
{
	pass p
	{
		Texture[0] = <tex>;
		AlphaBlendEnable = TRUE;
		SrcBlend = SRCALPHA;
		DestBlend = INVSRCALPHA;
		VertexShader = compile vs_1_1 VertexData_FLOAT3RGB_VS();
	}
}

