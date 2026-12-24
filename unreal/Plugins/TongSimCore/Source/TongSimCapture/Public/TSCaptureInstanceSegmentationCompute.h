#pragma once

#include "CoreMinimal.h"
#include "RHIShaderPlatform.h"
#include "RenderGraphFwd.h"

class FTSCaptureInstanceSegmentationComputeDevice
{
public:
	FTSCaptureInstanceSegmentationComputeDevice(EShaderPlatform InShaderPlatform, ERHIFeatureLevel::Type InFeatureLevel);

	bool IsValid() const;

	FRDGTextureRef AddInstancePass(
		FRDGBuilder& GraphBuilder,
		const class FViewInfo& ViewInfo,
		int32 Width,
		int32 Height) const;

private:
	bool bSupported = false;
	EShaderPlatform ShaderPlatform;
	ERHIFeatureLevel::Type FeatureLevel;
};
