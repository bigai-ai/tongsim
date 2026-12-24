#include "TSCaptureInstanceSegmentationCompute.h"

#include "TSCaptureInstanceStencilCS.h"

#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "SceneRendering.h"
#include "SceneRenderTargetParameters.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarTSInstanceDepthConsistencyCheck(
	TEXT("tongsim.Capture.Instance.DepthConsistencyCheck"),
	0,
	TEXT("When enabled, discard instance stencil pixels whose CustomDepth does not match SceneDepth. Useful for stale/HLOD stencil artifacts, but can hide objects visible through translucent surfaces."));

static TAutoConsoleVariable<float> CVarTSInstanceDepthToleranceCm(
	TEXT("tongsim.Capture.Instance.DepthToleranceCm"),
	10.0f,
	TEXT("Absolute depth tolerance in centimeters for instance depth consistency checks."));

static TAutoConsoleVariable<float> CVarTSInstanceRelativeDepthTolerance(
	TEXT("tongsim.Capture.Instance.RelativeDepthTolerance"),
	0.02f,
	TEXT("Relative depth tolerance for instance depth consistency checks."));

FTSCaptureInstanceSegmentationComputeDevice::FTSCaptureInstanceSegmentationComputeDevice(EShaderPlatform InShaderPlatform, ERHIFeatureLevel::Type InFeatureLevel)
	: ShaderPlatform(InShaderPlatform)
	  , FeatureLevel(InFeatureLevel)
{
	bSupported = (GetGlobalShaderMap(FeatureLevel) != nullptr);
}

bool FTSCaptureInstanceSegmentationComputeDevice::IsValid() const
{
	return bSupported;
}

FRDGTextureRef FTSCaptureInstanceSegmentationComputeDevice::AddInstancePass(
	FRDGBuilder& GraphBuilder,
	const FViewInfo& ViewInfo,
	int32 Width,
	int32 Height) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(TSCapture_AddInstancePass);

	bool bHasShader = false;
	if (ViewInfo.ShaderMap)
	{
		TShaderMapRef<FTSCaptureInstanceStencilCS> TestShader(ViewInfo.ShaderMap);
		bHasShader = TestShader.IsValid();
	}

	if (!bHasShader)
	{
		return nullptr;
	}

	const FIntPoint OutputSize(FMath::Max(1, Width), FMath::Max(1, Height));

	FRDGTextureDesc Desc = FRDGTextureDesc::Create2D(
		OutputSize,
		PF_R8G8B8A8,
		FClearValueBinding::Black,
		TexCreate_ShaderResource | TexCreate_UAV);

	FRDGTextureRef OutputTexture = GraphBuilder.CreateTexture(Desc, TEXT("TSCapture.InstanceStencil"));

	FTSCaptureInstanceStencilCS::FParameters* Parameters = GraphBuilder.AllocParameters<FTSCaptureInstanceStencilCS::FParameters>();
	Parameters->View = ViewInfo.ViewUniformBuffer;
	Parameters->SceneTexturesStruct = CreateSceneTextureUniformBuffer(
		GraphBuilder,
		ViewInfo,
		ESceneTextureSetupMode::SceneDepth | ESceneTextureSetupMode::CustomDepth);
	Parameters->OutInstance = GraphBuilder.CreateUAV(OutputTexture);
	Parameters->OutputSize = OutputSize;
	Parameters->ViewRectMin = ViewInfo.ViewRect.Min;
	Parameters->bUseDepthConsistencyCheck = CVarTSInstanceDepthConsistencyCheck.GetValueOnRenderThread() != 0 ? 1u : 0u;
	Parameters->DepthToleranceCm = FMath::Max(0.0f, CVarTSInstanceDepthToleranceCm.GetValueOnRenderThread());
	Parameters->RelativeDepthTolerance = FMath::Max(0.0f, CVarTSInstanceRelativeDepthTolerance.GetValueOnRenderThread());

	TShaderMapRef<FTSCaptureInstanceStencilCS> ComputeShader(ViewInfo.ShaderMap);
	if (!ComputeShader.IsValid())
	{
		return nullptr;
	}

	const FIntVector GroupCount = FComputeShaderUtils::GetGroupCount(OutputSize, FIntPoint(8, 8));
	FComputeShaderUtils::AddPass(GraphBuilder, RDG_EVENT_NAME("TSCapture.InstanceStencil"), ComputeShader, Parameters, GroupCount);

	return OutputTexture;
}
