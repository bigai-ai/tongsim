#pragma once

#include "CoreMinimal.h"
#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "SceneRenderTargetParameters.h"

class FTSCaptureInstanceStencilCS : public FGlobalShader
{
public:
	DECLARE_GLOBAL_SHADER(FTSCaptureInstanceStencilCS);
	SHADER_USE_PARAMETER_STRUCT(FTSCaptureInstanceStencilCS, FGlobalShader);

	BEGIN_SHADER_PARAMETER_STRUCT(FParameters,)
		SHADER_PARAMETER_STRUCT_REF(FViewUniformShaderParameters, View)
		SHADER_PARAMETER_RDG_UNIFORM_BUFFER(FSceneTextureUniformParameters, SceneTexturesStruct)
		SHADER_PARAMETER_RDG_TEXTURE_UAV(RWTexture2D<float4>, OutInstance)
		SHADER_PARAMETER(FIntPoint, OutputSize)
		SHADER_PARAMETER(FIntPoint, ViewRectMin)
		SHADER_PARAMETER(uint32, bUseDepthConsistencyCheck)
		SHADER_PARAMETER(float, DepthToleranceCm)
		SHADER_PARAMETER(float, RelativeDepthTolerance)
	END_SHADER_PARAMETER_STRUCT()

	static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Parameters)
	{
		return true;
	}
};
