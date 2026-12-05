//===== Copyright (c) 1996-2008, Valve Corporation, All rights reserved. ======//
//
// Purpose: Common code for tessellation
//
// $NoKeywords: $
//
//===========================================================================//


#ifndef TESSELLATION_VS_FXC_H_
#define TESSELLATION_VS_FXC_H_
#ifdef SHADER_MODEL_VS_3_0

#define TESSELLATION_MODE_ACC_HWTESS    1
#define TESSELLATION_MODE_ACC_PATCHES	2

#if ( TESSELLATION == TESSELLATION_MODE_ACC_HWTESS )
struct VS_INPUT
{
	float4 vBarycentric	    : BLENDWEIGHT0;	// Barycentric coordinates
	uint4  vIndices		    : BLENDINDICES0;// Indices

	float4 V0_TanU			: POSITION0;	// Superprim vertex 0
	float4 V0_tc01			: NORMAL0;
	float4 V0_tc23			: TANGENT0;
	
	float4 V1_TanU			: POSITION4;	// Superprim vertex 1	
	float4 V1_tc01			: NORMAL4;
	float4 V1_tc23			: TANGENT4;
	
	float4 V2_TanU			: POSITION8;	// Superprim vertex 2
	float4 V2_tc01			: NORMAL8;
	float4 V2_tc23			: TANGENT8;
	
	float4 V3_TanU			: POSITION12;	// Superprim vertex 3
	float4 V3_tc01			: NORMAL12;
	float4 V3_tc23			: TANGENT12;
};
#elif ( TESSELLATION == TESSELLATION_MODE_ACC_PATCHES )
struct VS_INPUT
{
	float2 UV				: POSITION0;	// Cartesian UV coordinates
	float4 BasisU			: TEXCOORD0;	// BasisU ( precalculated Bernstein basis functions for U )
	float4 BasisV			: TEXCOORD1;	// BasisV ( precalculated Bernstein basis functions for V )
	
	float4 V0_TanU			: POSITION1;	// Superprim vertex 0	
	float4 V0_tc01			: TEXCOORD2;
	float4 V0_tc23			: TEXCOORD3;
	
	float4 V1_TanU			: POSITION2;	// Superprim vertex 1
	float4 V1_tc01			: TEXCOORD4;
	float4 V1_tc23			: TEXCOORD5;
	
	float4 V2_TanU			: POSITION3;	// Superprim vertex 2
	float4 V2_tc01			: TEXCOORD6;
	float4 V2_tc23			: TEXCOORD7;
	
	float4 V3_TanU			: POSITION4;	// Superprim vertex 3
	float4 V3_tc01			: TEXCOORD8;
	float4 V3_tc23			: TEXCOORD9;
	
	float PatchID		    : TEXCOORD10;	// ID for this patch
};
#endif

/*
// Split this out into multiple functions to reduce the number of temporaries we're using
void LoadACCPatch( float idx, out float3 Bez[16], out float3 TanU[12], out float3 TanV[12], 
				   float4 vSubDDims, sampler2D sampSubD,
				   uniform bool bHWTessellation)
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffsetU = vSubDDims.z;			
	float tanOffsetV = vSubDDims.w;
	
	float patchIndex;
	if ( bHWTessellation ) 
	{
		patchIndex = floor( idx / 4 );		// In VB, there are four vertices per patch
	}
	else
	{
		patchIndex = idx;
	}

	float cpIndex = patchIndex * 16;		// 16 control points per patch
	float vPos = floor(cpIndex * ooDim) * ooDim;	// v is equivalent for a run of 16 control points due to dimensions of vertex texture

	int i;
	[unroll]
	for ( i=0; i<16; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		Bez[i]  = tex2Dlod( sampSubD, float4( u, vPos, 0, 0 ) );
	}

	cpIndex = patchIndex * 12;		// 16 control points per patch
	[unroll]
	for ( i=0; i<12; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		float vTan = floor((cpIndex+i) * ooDim) * ooDim;
		float vTanU = tanOffsetU + vTan;
		TanU[i] = tex2Dlod( sampSubD, float4( u, vTanU, 0, 0 ) );

		float vTanV = vTanU + tanOffsetV;		
		TanV[i] = tex2Dlod( sampSubD, float4( u, vTanV, 0, 0 ) );
	}
}
*/

void LoadACCPatchPos( float patchIndex, out float3 Bez[16],
					  float4 vSubDDims, sampler2D sampSubD )
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffsetU = vSubDDims.z;			
	float tanOffsetV = vSubDDims.w;
	
	float cpIndex = patchIndex * 16;		// 16 control points per patch
	float vPos = floor(cpIndex * ooDim) * ooDim;	// v is equivalent for a run of 16 control points due to dimensions of vertex texture

	[unroll]
	for ( int i=0; i<16; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		Bez[i]  = tex2Dlod( sampSubD, float4( u, vPos, 0, 0 ) );
	}
}

void LoadACCPatchTan( float patchIndex, out float3 TanU[12], out float3 TanV[12], 
					  float4 vSubDDims, sampler2D sampSubD )
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffsetU = vSubDDims.z;			
	float tanOffsetV = vSubDDims.w;
	
	float cpIndex = patchIndex * 16;		// 16 control points per patch
	float vPos = floor(cpIndex * ooDim) * ooDim;	// v is equivalent for a run of 16 control points due to dimensions of vertex texture

	cpIndex = patchIndex * 12;		// 16 control points per patch
	[unroll]
	for ( int i=0; i<12; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		float vTan = floor((cpIndex+i) * ooDim) * ooDim;
		float vTanU = tanOffsetU + vTan;
		TanU[i] = tex2Dlod( sampSubD, float4( u, vTanU, 0, 0 ) );

		float vTanV = vTanU + tanOffsetV;		
		TanV[i] = tex2Dlod( sampSubD, float4( u, vTanV, 0, 0 ) );
	}
}

void EvaluateCubicACCPosPatch( in float4 BasisU, in float4 BasisV, float2 UV, float3 cpP[16], out float3 pos )
{
	pos  = (BasisU.x * cpP[ 0] + BasisU.y * cpP[ 1] + BasisU.z * cpP[ 2] + BasisU.w * cpP[ 3]) * BasisV.x + 
		   (BasisU.x * cpP[ 4] + BasisU.y * cpP[ 5] + BasisU.z * cpP[ 6] + BasisU.w * cpP[ 7]) * BasisV.y + 
		   (BasisU.x * cpP[ 8] + BasisU.y * cpP[ 9] + BasisU.z * cpP[10] + BasisU.w * cpP[11]) * BasisV.z + 
		   (BasisU.x * cpP[12] + BasisU.y * cpP[13] + BasisU.z * cpP[14] + BasisU.w * cpP[15]) * BasisV.w;

}

//--------------------------------------------------------------------------------------
// Cubic Bernstein basis functions
// http://mathworld.wolfram.com/BernsteinPolynomial.html
//--------------------------------------------------------------------------------------
float4 BernsteinBasis( float t )
{
	float invT = 1.0f-t;
	
	return float4( 
		invT*invT*invT,
		3.0*t*invT*invT,
		3.0*t*t*invT,
		t*t*t );
}

float3 BersteinBasisQuad( float t )
{
	float invT = 1.0f-t;
	
	return float3( 
		invT * invT,
		2 * invT * t,
		t * t );
}

void EvaluateCubicACCTanPatches( in float4 BasisU, in float4 BasisV, float2 UV, float3 cpU[12], float3 cpV[12], 
								 out float3 tanU, out float3 tanV )
{
	// quadratic bernstein basis functions
	float3 qBasisU = BersteinBasisQuad( UV.x );
	float3 qBasisV = BersteinBasisQuad( UV.y );

	tanU = (qBasisU.x * cpU[ 0] + qBasisU.y * cpU[ 1] + qBasisU.z * cpU[ 2]) * BasisV.x + 
		   (qBasisU.x * cpU[ 3] + qBasisU.y * cpU[ 4] + qBasisU.z * cpU[ 5]) * BasisV.y + 
		   (qBasisU.x * cpU[ 6] + qBasisU.y * cpU[ 7] + qBasisU.z * cpU[ 8]) * BasisV.z + 
		   (qBasisU.x * cpU[ 9] + qBasisU.y * cpU[10] + qBasisU.z * cpU[11]) * BasisV.w;

	tanV = (BasisU.x * cpV[ 0] + BasisU.y * cpV[ 1] + BasisU.z * cpV[ 2] + BasisU.w * cpV[ 3]) * qBasisV.x + 
		   (BasisU.x * cpV[ 4] + BasisU.y * cpV[ 5] + BasisU.z * cpV[ 6] + BasisU.w * cpV[ 7]) * qBasisV.y + 
		   (BasisU.x * cpV[ 8] + BasisU.y * cpV[ 9] + BasisU.z * cpV[10] + BasisU.w * cpV[11]) * qBasisV.z;
}

void LoadACCPatchTanU( float patchIndex, out float3 TanU[12],
					  float4 vSubDDims, sampler2D sampSubD )
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffsetU = vSubDDims.z;			
	float tanOffsetV = vSubDDims.w;
	
	float cpIndex = patchIndex * 16;		// 16 control points per patch
	float vPos = floor(cpIndex * ooDim) * ooDim;	// v is equivalent for a run of 16 control points due to dimensions of vertex texture

	cpIndex = patchIndex * 12;		// 16 control points per patch
	[unroll]
	for ( int i=0; i<12; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		float vTan = floor((cpIndex+i) * ooDim) * ooDim;
		float vTanU = tanOffsetU + vTan;
		TanU[i] = tex2Dlod( sampSubD, float4( u, vTanU, 0, 0 ) );
	}
}

void LoadACCPatchTanV( float patchIndex, out float3 TanV[12], 
					  float4 vSubDDims, sampler2D sampSubD )
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffsetU = vSubDDims.z;			
	float tanOffsetV = vSubDDims.w;
	
	float cpIndex = patchIndex * 16;		// 16 control points per patch
	float vPos = floor(cpIndex * ooDim) * ooDim;	// v is equivalent for a run of 16 control points due to dimensions of vertex texture

	cpIndex = patchIndex * 12;		// 16 control points per patch
	[unroll]
	for ( int i=0; i<12; i++ )
	{
		float u = ((cpIndex+i)%dim) * ooDim;
		float vTan = floor((cpIndex+i) * ooDim) * ooDim;
		float vTanU = tanOffsetU + vTan;
		float vTanV = vTanU + tanOffsetV;	
		TanV[i] = tex2Dlod( sampSubD, float4( u, vTanV, 0, 0 ) );
	}
}

void EvaluateCubicACCTanPatchesU( in float4 BasisV, float2 UV, float3 cpU[12], out float3 tanU )
{
	// quadratic bernstein basis functions
	float3 qBasisU = BersteinBasisQuad( UV.x );

	tanU = (qBasisU.x * cpU[ 0] + qBasisU.y * cpU[ 1] + qBasisU.z * cpU[ 2]) * BasisV.x + 
		   (qBasisU.x * cpU[ 3] + qBasisU.y * cpU[ 4] + qBasisU.z * cpU[ 5]) * BasisV.y + 
		   (qBasisU.x * cpU[ 6] + qBasisU.y * cpU[ 7] + qBasisU.z * cpU[ 8]) * BasisV.z + 
		   (qBasisU.x * cpU[ 9] + qBasisU.y * cpU[10] + qBasisU.z * cpU[11]) * BasisV.w;
}

void EvaluateCubicACCTanPatchesV( in float4 BasisU, float2 UV, float3 cpV[12], out float3 tanV )
{
	// quadratic bernstein basis functions
	float3 qBasisV = BersteinBasisQuad( UV.y );

	tanV = (BasisU.x * cpV[ 0] + BasisU.y * cpV[ 1] + BasisU.z * cpV[ 2] + BasisU.w * cpV[ 3]) * qBasisV.x + 
		   (BasisU.x * cpV[ 4] + BasisU.y * cpV[ 5] + BasisU.z * cpV[ 6] + BasisU.w * cpV[ 7]) * qBasisV.y + 
		   (BasisU.x * cpV[ 8] + BasisU.y * cpV[ 9] + BasisU.z * cpV[10] + BasisU.w * cpV[11]) * qBasisV.z;
}

// We define a patch owner for each edge and vertex of the mesh.
// When sampling a displacement map on the boundaries and corners, owner coords are used
//
//  Each patch stores:      The superprim verts can store
//                          all of this data like so:
//    -- patch U -->
//  |							X        Y        Z        W
//	p	t2|t2 t1|t3			+-----------------------------------+
//	a	--0-----1--			|  tanX  |  tanY  |  tanZ  | sBWrnk | <- Binormal sign flip bit and wrinkle
//	t	t1|t0 t0|t2			+-----------------------------------+
//	c	  |     |			| innerU | innerV | edgeVU | edgeVV |
//	h	t2|t0 t0|t1			+-----------------------------------+
//	|	--3-----2--			| edgeUU | edgeUV | cornerU| cornerV| 
//	V	t3|t1 t2|t3			+-----------------------------------+
//
float2 ComputeConsistentDisplacementUVs( float2 UV,
										 float4 V0_tc01, float4 V0_tc23,
										 float4 V1_tc01, float4 V1_tc23,
										 float4 V2_tc01, float4 V2_tc23,
										 float4 V3_tc01, float4 V3_tc23 )
{
	// use the tie-breaking scheme for sampling texture coordinates to avoid cracking
	float2 t0[4];
	float2 t1[4];
	float2 t2[4];
	float2 t3[4];
	
	t0[0] = V0_tc01.xy;
	t0[1] = V0_tc01.zw;
	t0[2] = V0_tc23.xy;
	t0[3] = V0_tc23.zw;
	
	t1[0] = V1_tc01.xy;
	t1[1] = V1_tc01.zw;
	t1[2] = V1_tc23.xy;
	t1[3] = V1_tc23.zw;
	
	t2[0] = V2_tc01.xy;
	t2[1] = V2_tc01.zw;
	t2[2] = V2_tc23.xy;
	t2[3] = V2_tc23.zw;
	
	t3[0] = V3_tc01.xy;
	t3[1] = V3_tc01.zw;
	t3[2] = V3_tc23.xy;
	t3[3] = V3_tc23.zw;
	
	float flMaxUV = 0.99;
	float flMinUV = 0.01;

	int i0 = 2 * (UV.x < flMinUV) +     (UV.y < flMinUV);
	int i1 =     (UV.x > flMaxUV) + 2 * (UV.y < flMinUV);
	int i2 = 2 * (UV.x > flMaxUV) +     (UV.y > flMaxUV);
	int i3 =     (UV.x < flMinUV) + 2 * (UV.y > flMaxUV);

	float2 bottom = lerp( t0[i0], t1[i1], UV.x );
    float2 top = lerp( t3[i3], t2[i2], UV.x );
    return lerp( bottom, top, UV.y );
}

// Same scheme as above, but with variations to account for the ordering
// given by the AMD hw tessellator.
float2 ComputeConsistentDisplacementUVs_HWTess( float2 UV, float4 vBarycentric,
												float4 V0_tc01, float4 V0_tc23,
												float4 V1_tc01, float4 V1_tc23,
												float4 V2_tc01, float4 V2_tc23,
												float4 V3_tc01, float4 V3_tc23 )
{
	// use the tie-breaking scheme for sampling texture coordinates to avoid cracking
	float2 t0[4];
	float2 t1[4];
	float2 t2[4];
	float2 t3[4];
	
	t0[0] = V0_tc01.xy;
	t0[1] = V0_tc01.zw;
	t0[2] = V0_tc23.xy;
	t0[3] = V0_tc23.zw;
	
	t1[0] = V1_tc01.xy;
	t1[1] = V1_tc01.zw;
	t1[2] = V1_tc23.xy;
	t1[3] = V1_tc23.zw;
	
	t2[0] = V2_tc01.xy;
	t2[1] = V2_tc01.zw;
	t2[2] = V2_tc23.xy;
	t2[3] = V2_tc23.zw;
	
	t3[0] = V3_tc01.xy;
	t3[1] = V3_tc01.zw;
	t3[2] = V3_tc23.xy;
	t3[3] = V3_tc23.zw;
	
	float flMaxUV = 0.99;
	float flMinUV = 0.01;
	
	// Which conditional to use ( > vs >= ) is VERY important here due to AMD's tessellation scheme.
	// There are a lot of conditionals here, but they compile down relatively nicely.
	int i0,i1,i2,i3;
	if( UV.y > 0.5 )
	{
		if( UV.x < 0.5 ) // On side of UV.y, x must be strictly less than 0.5
		{
			// Corner 3
			i3 = 2 * (UV.x < flMinUV) /*+     (UV.y < flMinUV)*/;
			i2 = 0/*    (UV.x > flMaxUV) + 2 * (UV.y < flMinUV)*/;
			i1 = /*2 * (UV.x > flMaxUV) +*/     (UV.y > flMaxUV);
			i0 =     (UV.x < flMinUV) + 2 * (UV.y > flMaxUV);
		}
		else
		{
			// Corner 2
			i2 = 0/*2 * (UV.x < flMinUV) +     (UV.y < flMinUV)*/;
			i3 =     (UV.x > flMaxUV) /*+ 2 * (UV.y < flMinUV)*/;
			i0 = 2 * (UV.x > flMaxUV) +     (UV.y > flMaxUV);
			i1 = /*    (UV.x < flMinUV) +*/ 2 * (UV.y > flMaxUV);
		}
	}
	else
	{
		if( UV.x > 0.5 ) // On this side of UV.y, x must be strictly greater than 0.5
		{
			// Corner 1
			i1 = /*2 * (UV.x < flMinUV) + */    (UV.y < flMinUV);
			i0 =     (UV.x > flMaxUV) + 2 * (UV.y < flMinUV);
			i3 = 2 * (UV.x > flMaxUV) /*+     (UV.y > flMaxUV)*/;
			i2 = 0/*    (UV.x < flMinUV) + 2 * (UV.y > flMaxUV)*/;
		}
		else
		{
			// Corner 0
			i0 = 2 * (UV.x < flMinUV) +     (UV.y < flMinUV);
			i1 = /*    (UV.x > flMaxUV) +*/ 2 * (UV.y < flMinUV);
			i2 = 0/*2 * (UV.x > flMaxUV) +     (UV.y > flMaxUV)*/;
			i3 =     (UV.x < flMinUV) /*+ 2 * (UV.y > flMaxUV)*/;
		}
	}

	float2 tc = vBarycentric.x * t0[i0] + vBarycentric.y * t1[i1] +
				vBarycentric.z * t2[i2] + vBarycentric.w * t3[i3];

	return tc;
}

// Computes the UV coordinate based upon the input indices from the HW tessellator for X and Z indices
float2 ComputeUVFromIndicesXZ( uint index )
{
	// For whatever reason, vIndices.xz of the quads (0,1,2,3) maps to (1,0,3,2)

	// So this UV table becomes
	/*
	const float2 cornerUVs[4] =
	{
		float2( 0,0 ),
		float2( 1,0 ),
		float2( 1,1 ),
		float2( 0,1 )
	};
	*/
	
	// This UV table
	//(0,1,2,3) map to (1,0,3,2)
	static const float2 cornerUVsXZ[4] =
	{
		float2( 1,0 ),
		float2( 0,0 ),
		float2( 0,1 ),
		float2( 1,1 )
	};
	return cornerUVsXZ[ index % 4 ];

}

// Computes the UV coordinate based upon the input indices from the HW tessellator for X and Z indices
float2 ComputeUVFromIndicesYW( uint index )
{
	// For whatever reason, vIndices.yw of the quads (0,1,2,3) maps to (3,2,1,0)

	// So this UV table becomes
	/*
	const float2 cornerUVs[4] =
	{
		float2( 0,0 ),
		float2( 1,0 ),
		float2( 1,1 ),
		float2( 0,1 )
	};
	*/

	// This UV table
	//(0,1,2,3) map to (3,2,1,0)
	static const float2 cornerUVsYW[4] =
	{
		float2( 0,1 ),
		float2( 1,1 ),
		float2( 1,0 ),
		float2( 0,0 )
	};
	return cornerUVsYW[ index % 4 ];
}

void EvaluateSubdivisionSurface( const VS_INPUT v, float4 vSubDDimensions, sampler2D BezierSampler, sampler2D sampDisplacement,

				   // Outputs
				   out float3 vWorldNormal, out float3 vWorldPos, 
				   out float3 vWorldTangentS, out float3 vWorldTangentT, out float flBiTangentSign,
				   out float flWrinkleWeight, 
				   out float2 vTexUV, out float2 vPatchUV,
				   
				   bool bTangentFrame = true )
{
	float4 vInTan;
	float2 vDispUV;
	float3 vPatchTangent;
	float3 vPatchBiTangent;
	float4 vBasisU;
	float4 vBasisV;
	float flPatchLoadIndex;

#if ( TESSELLATION == TESSELLATION_MODE_ACC_HWTESS )
	// Use AMD's HW tessellator
	{
		// Weird index stuff for quads here for now...future interface will be patch UVs in BLENDWEIGHT0-tagged member of input struct
		float2 patchUV0 = ComputeUVFromIndicesXZ( v.vIndices.x );
		float2 patchUV1 = ComputeUVFromIndicesYW( v.vIndices.y );
		float2 patchUV2 = ComputeUVFromIndicesXZ( v.vIndices.z );
		float2 patchUV3 = ComputeUVFromIndicesYW( v.vIndices.w );

		// compute values for PatchUV based on barycentrics
		vPatchUV  = patchUV0 * v.vBarycentric.x + patchUV1 * v.vBarycentric.y +
					patchUV2 * v.vBarycentric.z + patchUV3 * v.vBarycentric.w;

		// compute values for tangent based on barycentrics
		vInTan	  = v.V0_TanU * v.vBarycentric.x + v.V1_TanU * v.vBarycentric.y +
					v.V2_TanU * v.vBarycentric.z + v.V3_TanU * v.vBarycentric.w;

		// compute values for texcoord based on barycentrics
		vTexUV     = v.V0_tc01.xy * v.vBarycentric.x + v.V1_tc01.xy	* v.vBarycentric.y +
					 v.V2_tc01.xy * v.vBarycentric.z + v.V3_tc01.xy	* v.vBarycentric.w;

		// compute consistent dispalcement UVs for crack-free displacement mapping
		vDispUV = ComputeConsistentDisplacementUVs_HWTess( vPatchUV, v.vBarycentric,
														  v.V0_tc01, v.V0_tc23,
														  v.V1_tc01, v.V1_tc23,
														  v.V2_tc01, v.V2_tc23,
														  v.V3_tc01, v.V3_tc23 );

		// Calcualte cubic Bernstein basis coefficients
		vBasisU = BernsteinBasis( vPatchUV.x );
		vBasisV = BernsteinBasis( vPatchUV.y );

		// Patch load index is the index of the first corner divided by 4
		flPatchLoadIndex = floor( v.vIndices.x / 4 );
	} 
#elif ( TESSELLATION == TESSELLATION_MODE_ACC_PATCHES )
	// Used pre-computed instanced patches.  This works on all SM 3.0 HW that supports VTF.
	{
		// patchUV is passed in for us
		vPatchUV  = v.UV;

		// compute values for tangent based on patchUV
		float4 TanUbottom = lerp( v.V0_TanU, v.V1_TanU, vPatchUV.x );
		float4 TanUtop = lerp( v.V3_TanU, v.V2_TanU, vPatchUV.x );
		vInTan = lerp( TanUbottom, TanUtop, vPatchUV.y );

		// compute values for texcoord based on patchUV
		float2 bottom = lerp( v.V0_tc01.xy, v.V1_tc01.xy, vPatchUV.x );
		float2 top = lerp( v.V3_tc01.xy, v.V2_tc01.xy, vPatchUV.x );
		vTexUV = lerp( bottom, top, vPatchUV.y ); 

		// compute consistent dispalcement UVs for crack-free displacement mapping
		vDispUV = ComputeConsistentDisplacementUVs( vPatchUV,
													v.V0_tc01, v.V0_tc23,
													v.V1_tc01, v.V1_tc23,
													v.V2_tc01, v.V2_tc23,
													v.V3_tc01, v.V3_tc23 );

		// Cubic Berstein basis coefficients are passed in for us
		vBasisU = v.BasisU;
		vBasisV = v.BasisV;

		// Patch load index is passed in for us
		flPatchLoadIndex = v.PatchID;
	}
#endif

	// We split the loading and evaluation of Position patches and Tangent patches to reduce temp register pressure.
		
	// Load and evaluate tangent patches
	float3 ControlPointsU[12], ControlPointsV[12];
	LoadACCPatchTan( flPatchLoadIndex, ControlPointsU, ControlPointsV, vSubDDimensions, BezierSampler );
	EvaluateCubicACCTanPatches( vBasisU, vBasisV, vPatchUV, ControlPointsU, ControlPointsV, vPatchTangent, vPatchBiTangent );
	
	// Load and evaluation position
	float3 ControlPoints[16];
	LoadACCPatchPos( flPatchLoadIndex, ControlPoints, vSubDDimensions, BezierSampler );
	EvaluateCubicACCPosPatch( vBasisU, vBasisV, vPatchUV, ControlPoints, vWorldPos );

	// Scalar displacements for { Compress, Neutral, Stretch }
//	float3 vDisplacementMap = tex2Dlod( sampDisplacement, float4( vUV, 0, 0 ) ) * 2.0f - 1.0f;		// Make signed

	vWorldNormal = normalize( cross( vPatchBiTangent, vPatchTangent ) );							// Compute world normal

	flBiTangentSign = sign( vInTan.w );

	if ( bTangentFrame )
	{
		vWorldTangentS = normalize( vInTan.xyz - ( vWorldNormal * dot( vInTan.xyz, vWorldNormal ) ) );// Orthonormalize superprim tangent
		vWorldTangentT = cross( vWorldNormal, vWorldTangentS.xyz ) * flBiTangentSign;					// Sign encodes Binormal flip
	}
	else
	{
		vWorldTangentS = vWorldTangentT = vWorldNormal;
	}

	// Wrinkle weight
	flWrinkleWeight = abs(vInTan.w) - 2.0f;			// Convert to -1 to 1 range for pixel shader to use

	//	float3 vDispCoeff;									// { Compress, Neutral, Stretch } Displacement Coefficients
//	vDispCoeff.x = saturate( -flWrinkleWeight );		// One of these two is zero
//	vDispCoeff.z = saturate(  flWrinkleWeight );		// while the other is in the 0..1 range
//	vDispCoeff.y = 1.0f - vDispCoeff.x - vDispCoeff.z;	// Derive neutral weight since these all sum to one

	// Displace along normal, using wrinkle displacement map
//	vWorldPos += vWorldNormal * dot( vDisplacementMap, vDispCoeff ); // hacky scale factor
}


// Wrapper for no-tangent-frame, no-wrinkle version
void EvaluateSubdivisionSurface( VS_INPUT v, float4 vSubDDimensions, sampler2D BezierSampler, sampler2D DispSampler,

								// Outputs
								out float3 vWorldNormal, out float3 vWorldPos,
								out float2 vUV, out float2 vPatchUV )
{
	float3 vDummyA, vDummyB;
	float flDummyWrinkle;
	float flDummyBinormalFlip;
	EvaluateSubdivisionSurface( v, vSubDDimensions, BezierSampler, DispSampler, vWorldNormal, vWorldPos, vDummyA, vDummyB, flDummyBinormalFlip, flDummyWrinkle, vUV, vPatchUV, false );

}


#endif // SHADER_MODEL_VS_3_0
#endif //#ifndef TESSELLATION_VS_FXC_H_

// Keep the Gregory patch code around, but out of the way.  It may be useful in the future.
/*
void LoadGregoryPatch( float idx, float2 UV, out float3 Pos[20], float4 vSubDDims, sampler2D sampSubD )
{
	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffset = vSubDDims.z;			// floor(dim/3) / dim

	float patchIndex = floor( idx / 4 );	// In VB, there are four vertices per patch
	float cpIndex = patchIndex * 20;		// 16 control points per patch

	int i;
	[unroll]
	for ( i=0; i<8; i++ )
	{
		float vPos = floor( (cpIndex+i) * ooDim) * ooDim; // v is equivalent for a run of 16 control points due to dimensions of vertex texture
		float u = ((cpIndex+i)%dim) * ooDim;
		Pos[i]  = tex2Dlod( sampSubD, float4( u, vPos, 0, 0 ) );
	}

	float2 nUV = 1-UV;
	Pos[0] = ( UV.y * Pos[0] +  UV.x * Pos[1])/( UV.y +  UV.x);
	Pos[1] = (nUV.x * Pos[2] +  UV.y * Pos[3])/( UV.y + nUV.x);
	Pos[2] = (nUV.y * Pos[4] + nUV.x * Pos[5])/(nUV.y + nUV.x);
	Pos[3] = ( UV.x * Pos[6] + nUV.y * Pos[7])/(nUV.y +  UV.x);

	[unroll]
	for ( i=8; i<20; i++ )
	{
		float vPos = floor( (cpIndex+i) * ooDim) * ooDim; // v is equivalent for a run of 16 control points due to dimensions of vertex texture
		float u = ((cpIndex+i)%dim) * ooDim;
		Pos[i]  = tex2Dlod( sampSubD, float4( u, vPos, 0, 0 ) );
	}

}


float3 LoadGregoryControlPoint( sampler2D sampSubD, float cpIndex, float ooDim, float dim, int i )
{
	float vPos = floor( (cpIndex+i) * ooDim) * ooDim; // v is equivalent for a run of 16 control points due to dimensions of vertex texture
	float u = ((cpIndex+i)%dim) * ooDim;
	return tex2Dlod( sampSubD, float4( u, vPos, 0, 0 ) );
}


void computeGregoryPosTan( float idx, float2 UV, float4 vSubDDims, sampler2D sampSubD, out float3 pos, out float3 tanU, out float3 tanV )
{
	float3 cpP[20];

	float dim = vSubDDims.x;				// dim
	float ooDim = vSubDDims.y;				// 1 / dim
	float tanOffset = vSubDDims.z;			// floor(dim/3) / dim

	float patchIndex = floor( idx / 4 );	// In VB, there are four vertices per patch
	float cpIndex = patchIndex * 20;		// 16 control points per patch

	// compute basis functions
	float2 nUV = 1-UV;

	float2 B20 =     nUV * nUV;
	float2 B21 = 2 * nUV *  UV;
	float2 B22 =      UV *  UV;

	float2 B30 =     nUV * nUV * nUV;
	float2 B31 = 3 * nUV * nUV *  UV;
	float2 B32 = 3 * nUV *  UV *  UV;
	float2 B33 =      UV *  UV *  UV;

	// load and compute interior control points
	int i;
	[unroll]
	for ( i=0; i<8; i++ )
	{
		cpP[i] = LoadGregoryControlPoint( sampSubD, cpIndex, ooDim, dim, i);
	}

	float3 c11 = ( UV.y * cpP[0] +  UV.x * cpP[1])/( UV.y +  UV.x);
	float3 c21 = (nUV.x * cpP[2] +  UV.y * cpP[3])/( UV.y + nUV.x);
	float3 c22 = (nUV.y * cpP[4] + nUV.x * cpP[5])/(nUV.y + nUV.x);
	float3 c12 = ( UV.x * cpP[6] + nUV.y * cpP[7])/(nUV.y +  UV.x);

	// load first 2 rows
	[unroll]
	for ( i=8; i<14; i++ )
	{
		cpP[i] = LoadGregoryControlPoint( sampSubD, cpIndex, ooDim, dim, i);
	}

	pos  = (B30.x * cpP[ 8] + B31.x * cpP[ 9] + B32.x * cpP[10] + B33.x * cpP[11]) * B30.y + 
		   (B30.x * cpP[12] + B31.x * c11     + B32.x * c21     + B33.x * cpP[13]) * B31.y;
	tanU = (B20.x * (cpP[ 9] - cpP[ 8]) + B21.x * (cpP[10] - cpP[ 9]) + B22.x * (cpP[11] - cpP[10]) ) * B30.y + 
		   (B20.x * (c11     - cpP[12]) + B21.x * (c21     - c11)     + B22.x * (cpP[13] - c21    ) ) * B31.y;
	tanV = (B30.x * (cpP[12] - cpP[ 8]) + B31.x * (c11     - cpP[ 9]) + B32.x * (c21     - cpP[10]) + B33.x * (cpP[13] - cpP[11]) ) * B20.y;

	// load 3rd row
	[unroll]
	for ( i=14; i<16; i++ )
	{
		cpP[i] = LoadGregoryControlPoint( sampSubD, cpIndex, ooDim, dim, i);
	}

	pos  += (B30.x * cpP[14] + B31.x * c12     + B32.x * c22     + B33.x * cpP[15]) * B32.y;
	tanU += (B20.x * (c12     - cpP[14]) + B21.x * (c22     - c12)     + B22.x * (cpP[15] - c22    ) ) * B32.y;
	tanV += (B30.x * (cpP[14] - cpP[12]) + B31.x * (c12     - c11    ) + B32.x * (c22     - c21    ) + B33.x * (cpP[15] - cpP[13]) ) * B21.y;

	// load 4th row
	[unroll]
	for ( i=16; i<20; i++ )
	{
		cpP[i] = LoadGregoryControlPoint( sampSubD, cpIndex, ooDim, dim, i);
	}

	pos  += (B30.x * cpP[16] + B31.x * cpP[17] + B32.x * cpP[18] + B33.x * cpP[19]) * B33.y;
	tanU += (B20.x * (cpP[17] - cpP[16]) + B21.x * (cpP[18] - cpP[17]) + B22.x * (cpP[19] - cpP[18]) ) * B33.y;
	tanV += (B30.x * (cpP[16] - cpP[14]) + B31.x * (cpP[17] - c12    ) + B32.x * (cpP[18] - c22    ) + B33.x * (cpP[19] - cpP[15]) ) * B22.y; 
}



void EvaluateGregoryPos( float2 UV, float3 cpP[20], out float3 pos )
{
	float2 nUV = 1-UV;

	float2 B30 =     nUV * nUV * nUV;
	float2 B31 = 3 * nUV * nUV *  UV;
	float2 B32 = 3 * nUV *  UV *  UV;
	float2 B33 =      UV *  UV *  UV;

	float3 c11 = cpP[0];
	float3 c21 = cpP[1];
	float3 c22 = cpP[2];
	float3 c12 = cpP[3];

	pos  = (B30.x * cpP[ 8] + B31.x * cpP[ 9] + B32.x * cpP[10] + B33.x * cpP[11]) * B30.y + 
		   (B30.x * cpP[12] + B31.x * c11     + B32.x * c21     + B33.x * cpP[13]) * B31.y + 
		   (B30.x * cpP[14] + B31.x * c12     + B32.x * c22     + B33.x * cpP[15]) * B32.y + 
		   (B30.x * cpP[16] + B31.x * cpP[17] + B32.x * cpP[18] + B33.x * cpP[19]) * B33.y;

}


void EvaluateGregoryTanU(float2 UV, float3 cpP[20], out float3 tanU)
{
	float2 nUV = 1-UV;

	float3 c11 = cpP[0];
	float3 c21 = cpP[1];
	float3 c22 = cpP[2];
	float3 c12 = cpP[3];

	float3 B2 = float3( nUV.x * nUV.x, 2 * nUV.x *  UV.x, UV.x *  UV.x );

	float4 B3 = float4( nUV.y * nUV.y * nUV.y, 3 * nUV.y * nUV.y *  UV.y, 3 * nUV.y *  UV.y *  UV.y, UV.y *  UV.y *  UV.y);

	tanU = (B2.x * (cpP[ 9] - cpP[ 8]) + B2.y * (cpP[10] - cpP[ 9]) + B2.z * (cpP[11] - cpP[10]) ) * B3.x + 
		   (B2.x * (cpP[ 0] - cpP[12]) + B2.y * (c21     - c11)     + B2.z * (cpP[13] - c21    ) ) * B3.y + 
		   (B2.x * (cpP[ 3] - cpP[14]) + B2.y * (c22     - c12)     + B2.z * (cpP[15] - c22    ) ) * B3.z + 
		   (B2.x * (cpP[17] - cpP[16]) + B2.y * (cpP[18] - cpP[17]) + B2.z * (cpP[19] - cpP[18]) ) * B3.w;

}

void EvaluateGregoryTanV(float2 UV, float3 cpP[20], out float3 tanV)
{
	float2 nUV = 1-UV;

	float3 c11 = cpP[0];
	float3 c21 = cpP[1];
	float3 c22 = cpP[2];
	float3 c12 = cpP[3];

	float4 B3 = float4( nUV.x * nUV.x * nUV.x, 3 * nUV.x * nUV.x *  UV.x, 3 * nUV.x *  UV.x *  UV.x, UV.x *  UV.x *  UV.x);

	float3 B2 = float3( nUV.y * nUV.y, 2 * nUV.y *  UV.y, UV.y *  UV.y );

	tanV = (B3.x * (cpP[12] - cpP[ 8]) + B3.y * (c11     - cpP[ 9]) + B3.z * (c21     - cpP[10]) + B3.w * (cpP[13] - cpP[11]) ) * B2.x + 
	       (B3.x * (cpP[14] - cpP[12]) + B3.y * (c12     - c11    ) + B3.z * (c22     - c21    ) + B3.w * (cpP[15] - cpP[13]) ) * B2.y + 
	       (B3.x * (cpP[16] - cpP[14]) + B3.y * (cpP[17] - c12    ) + B3.z * (cpP[18] - c22    ) + B3.w * (cpP[19] - cpP[15]) ) * B2.z; 
}
*/