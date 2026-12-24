#include "TSCaptureInstanceStencilCS.h"

#include "RenderGraphUtils.h"

IMPLEMENT_GLOBAL_SHADER(FTSCaptureInstanceStencilCS,
                        "/Plugin/TongSimCapture/Private/TSCaptureInstanceStencilCS.usf",
                        "MainCS", SF_Compute);
