//-----------------------------------------------------------------------------
// File : RtCampCS.hlsl
// Desc : Compute Shader For Ray Tracing Camp.
// Copyright(c) Project Asura. All right reserved.
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------
#include "asdxSamplers.hlsli"
#include "asdxDXR.hlsli"
#include "asdxBRDF.hlsli"
#include "asdxComputeUtil.hlsli"


//-----------------------------------------------------------------------------
// Resources
//-----------------------------------------------------------------------------
Tlas                SceneAS : register(s0);
RWTexture2D<float4> Canvas  : register(u0);

//-----------------------------------------------------------------------------
//      メインエントリーポイントです.
//-----------------------------------------------------------------------------
[numthreads(8, 8, 1)]
void main(uint3 dispatchId : SV_DispatchThreadID, uint groupIndex : SV_GroupIndex)
{
    uint2 remapId = RemapLane8x8(dispatchId.xy, groupIndex);

    RayDesc ray = CalcRay(remapId, View, Proj, 1e-4f, 10000.0f);

    RayQuery query;

    // トレース開始..
    query.TraceRayInline(Tlas, RAY_FLAG_NONE, ~0, ray);

    // トレース結果を取得.
    query.Proceed();

    switch(query.CommittedStatus())
    {
    case COMMITTED_TRIANGLE_HIT:
        {
        }
        break;

    case COMMITTED_PROCEDURAL_PRIMITIVE_HIT:
        {
        }
        break;

    case COMMITTED_NOTHING:
    default:
        {
        }
        break;
    }

    Canvas[remapId] = float4(1.0f, 0.0f, 0.0f, 1.0f);
}
