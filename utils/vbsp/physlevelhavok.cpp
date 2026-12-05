//========= Copyright c 1996-2008, Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
// $NoKeywords: $
//=============================================================================//

#include "physlevelhavok.h"
#include "vphysics2_interface_flags.h"
#include "alignedarray.h"
#include "bsplib.h"
#include "physdll.h"
#include "vbsp.h"
#include "builddisp.h"
#include "disp_vbsp.h"
#include "tier1/tier1.h"
#include "meshutils/simplify.h"
#include "staticprop.h"
#include "phzfile.h"
#include "map.h"
#include "const.h"
#include "utlstringmap.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern IPhysicsSurfaceProps *physprops;

class CPhysics2DisplacementMesh : public CPhysics2CustomMeshBase
{
public:
	CPhysics2DisplacementMesh( int nDisplacementIndex );
	virtual uint GetType() const
	{
		return PHYSICS2_SHAPE_TYPE_CUSTOM;
	}
	virtual uint NumVertices();
	virtual uint NumTriangles();
	virtual void GetVertices( float *pVertsOut, uint nByteStride, const float flScaleFactor );
	virtual void GetTriangles( int32 *RESTRICT pTrisOut, uint nByteStride );
	// not implemented
	virtual void*Serialize( DataLinker::IStream *pStream )
	{
		return NULL;
	}
	virtual void GetSurfaceProps( int *pSurfacePropsOut );

	// distance in plane XY of vPoint projection to this displacement
	float Project( const Vector &vPoint );
	void GetBbox( Physics2::Bbox_t & bbox );

	int m_nDisplacementIndex;
};

CPhysics2DisplacementMesh::CPhysics2DisplacementMesh( int nDisplacementIndex ) : m_nDisplacementIndex( nDisplacementIndex )
{
//	mapdispinfo_t *pMapDisp = &mapdispinfo[ nDisplacementIndex ];

	// Get the material id.
//	MaterialSystemMaterial_t matID = GetMatIDFromDisp( pMapDisp );

}

uint CPhysics2DisplacementMesh::NumVertices()
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	return pDispInfo->GetSize();
}

uint CPhysics2DisplacementMesh::NumTriangles()
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	return pDispInfo->GetTriCount();
}

void CPhysics2DisplacementMesh::GetVertices( float *pVertsOut, uint nByteStride, const float flScaleFactor )
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	int nVertCount = pDispInfo->GetSize();
	byte *pOut = ( byte * )pVertsOut;
	for ( int i = 0; i < nVertCount; i++ )
	{
		Vector vPos = pDispInfo->GetVert( i ) * flScaleFactor;
		( ( Vector * )pOut )[0] = vPos;
		pOut += nByteStride;
	}
}

void CPhysics2DisplacementMesh::GetTriangles( int32 *RESTRICT pTrisOut, uint nByteStride )
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	unsigned short *pIndices = pDispInfo->GetRenderIndexList();
	int nTriangleCount = pDispInfo->GetTriCount();

	byte *pOut = ( byte * )pTrisOut;
	// collision winding is opposite our render winding
	for ( int i = 0; i < nTriangleCount; i++ )
	{
		( ( int32 * )pOut )[2] = pIndices[i*3 + 0];
		( ( int32 * )pOut )[1] = pIndices[i*3 + 1];
		( ( int32 * )pOut )[0] = pIndices[i*3 + 2];
		pOut += nByteStride;
	}
}


int GetSurfaceProperties( int nTexInfoIndex )
{
	if( nTexInfoIndex >= texinfo.Count() )
	{
		Error(" Texinfo index %d is invalid\n", nTexInfoIndex );
	}
	int nTexData = texinfo[nTexInfoIndex].texdata;
	if( nTexData >= MAX_MAP_TEXDATA )
	{
		Error(" Texdata %d is invalid\n", nTexData );
	}
	return g_SurfaceProperties[ nTexData ];
}

void CPhysics2DisplacementMesh::GetSurfaceProps( int *RESTRICT pPropsOut )
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	mapdispinfo_t *pMapDisp = &mapdispinfo[ m_nDisplacementIndex ];
	//unsigned short *pIndices = pDispInfo->GetRenderIndexList();
	int nTriangleCount = pDispInfo->GetTriCount();

	int nProp = GetSurfaceProperties( pMapDisp->face.texinfo );

	for ( int i = 0; i < nTriangleCount; i++ )
	{
		// see Disp_AddCollisionModels for reference
		pPropsOut[i] = nProp;
	}
}


inline float Cross2D( const Vector & a, const Vector & b )
{
	return a.x*b.y - a.y*b.x;
}

inline float Dot2D( const Vector & a, const Vector & b )
{
	return a.x*b.x + a.y*b.y;
}

inline float Length2DSqr( const Vector &a )
{
	return Dot2D( a, a );
};

inline float Min( float a, float b )
{
	return MIN( a, b );
}



// find a distance of the point to the displacement mesh, all projected onto XY plane (Z is ignored)5
float CPhysics2DisplacementMesh::Project( const Vector &vPoint )
{
	CCoreDispInfo *pDispInfo = g_CoreDispInfos[ m_nDisplacementIndex ];
	unsigned short *pIndices = pDispInfo->GetRenderIndexList();
	int nTriangleCount = pDispInfo->GetTriCount();
	float flDistance = FLT_MAX;

	for ( int i = 0; i < nTriangleCount; ++i )
	{
		// find 2D distance in XY to the triangle
		Vector a = pDispInfo->GetVert( pIndices[i*3+0] ), b = pDispInfo->GetVert( pIndices[i*3+1] ), c = pDispInfo->GetVert( pIndices[i*3+2] );
		Assert( a.Length() + b.Length() + c.Length() < 3e+6f );

		Vector vEdgeA = b - a, vEdgeB = c - b, vEdgeC = a - c;
		float flCross[3] = {Cross2D( vEdgeA, vPoint - a ), Cross2D( vEdgeB, vPoint - b ), Cross2D( vEdgeC, vPoint - c )};
		float flEpsilon = 1e-5f;
		if ( ( flCross[0] >= -flEpsilon && flCross[1] >= -flEpsilon && flCross[2] >= -flEpsilon ) || ( flCross[0] <= flEpsilon && flCross[1] <= flEpsilon && flCross[2] <= flEpsilon ) )
		{
			return 0; // this point is right above or below the triangle
		}
		float flDot[3] = {Dot2D( vEdgeA, vPoint - a ), Dot2D( vEdgeB, vPoint - b ), Dot2D( vEdgeC, vPoint - c )};
		float flLenSq[3] = {Length2DSqr( vEdgeA ), Length2DSqr( vEdgeB ), Length2DSqr( vEdgeC )};

		for ( int j = 0; j < 3; ++j )
		{
			if ( flDot[j] > 0 && flDot[j] < flLenSq[j] )
			{
				// the dot is above this side of the triangle
				flDistance = Min( fabs( flCross[j] / sqrtf( flLenSq[j] ) ), flDistance );
			}
		}

		flDistance = Min( sqrtf( Min( Min( Length2DSqr( vPoint - a ), Length2DSqr( vPoint - b ) ), Length2DSqr( vPoint - c ) ) ), flDistance );
	}

	return flDistance;
}




CPhysLevelHavokEmitter::CPhysLevelHavokEmitter()
{
	m_numModels     = nummodels;
	m_pModels       = dmodels;
	m_pNodes        = dnodes;
	m_numBrushes    = numbrushes;
	m_pLeafs        = dleafs;
	m_pLeafBrushes  = dleafbrushes;
	m_pBrushes      = dbrushes;
	m_pBrushSides   = dbrushsides;
	m_pPlanes       = dplanes;
	m_flSkinWidth   = 1.0f;

	m_bConvertBrushesToMopp = g_bPhysUseMopp;
	m_buildInertia = false;
	m_exportObjMopp = g_bPhysExportMoppObj;


	CreateInterfaceFn physicsFactory = GetPhysicsFactory();
	ConnectTier1Libraries( &physicsFactory, 1 );

	if ( g_pPhysics2 )
	{
		extern bool g_bDebugPhysX;
		if( !g_pPhysics2->SetUseHardware( false ) )
		{
			Warning( "Cannot disable Phys2 hardware use\n" );
		}
		
		extern bool g_bLocalPhysX;
		if( g_bLocalPhysX && !g_pPhysics2->SetUseBuild( IPhysics2::PHYSX_LOCAL_TOOLS ) )
		{
			Warning( "Cannot hint Phys2 to use local Dlls\n" );
		}
		if( g_bDebugPhysX )
		{
			g_pPhysics2->SetDebugFlags( true, true );
		}
		m_cook = g_pPhysics2->GetCook();
		m_cook->SetOption( PHYSICS2_OPTION_LOG, g_bPhysLog );
	}
	else
	{
		Msg( "Cannot build Physics2 data\n" );
	}
	physprops->SetSurfaceIndexAutoCreate( true );
}

CPhysLevelHavokEmitter::~CPhysLevelHavokEmitter()
{
}

static bool g_bEnableMeshAutoOptimization = false;

IPhysics2CookedPolysoup *CPhysLevelHavokEmitter::TryToOptimize( IPhysics2CookedPolysoup *pMesh , const char *pName )
{
	if ( !g_bEnableMeshAutoOptimization )
	{
		return pMesh;
	}

	mesh_simplifyparams_t params;
	params.SimplifyToMaxError( 0.01f );
	Physics2::Bbox_t bboxBefore, bboxAfter;
	g_pPhysics2ResourceManager->GetBbox( pMesh->GetPolysoup(), &bboxBefore );
	if ( IPhysics2CookedPolysoup *pOptimized = m_cook->CookSimplifiedPolysoup( pMesh, params ) )
	{
		g_pPhysics2ResourceManager->GetBbox( pOptimized->GetPolysoup(), &bboxAfter );
		uint nNewSize = pOptimized->GetSizeOfRuntime(), nOldSize = pMesh->GetSizeOfRuntime();
		if ( nOldSize < nNewSize * 6 / 5 )
		{
			// don't bother
			m_cook->Destroy( pOptimized );
			return pMesh;
		}
		else
		{
			if( g_bPhysLog )
			{
				Msg( "Optimized %s: %u->%u runtime bytes\n", pName, nOldSize , nNewSize );
			}
			m_cook->Destroy( pMesh );
			return pOptimized;
		}
	}
	else
		return pMesh;
}


IPhysics2CookedPolysoup *CPhysLevelHavokEmitter::ConvertDisplacementsToPolysoup()
{
	// setpos -5623.203125 1769.951416 190.031250;setang 31.811981 97.411484 0.000000

	Vector vDebugPoint( -5623.203125, 1769.951416, 190.031250 );
	CUtlVector<CPhysics2DisplacementMesh *> meshList;
	int nDebugPath = -1;
	( void )nDebugPath;
	for ( int i = 0; i < g_CoreDispInfos.Count(); i++ )
	{
		CCoreDispInfo* pDisp = g_CoreDispInfos[i];
		CPhysics2DisplacementMesh * pDispMesh = new CPhysics2DisplacementMesh( i );
		CCoreDispSurface *pSurface = pDisp->GetSurface();
		if ( g_nPhysShowStats >= 2 )
		{
			float flProjection = pDispMesh->Project( vDebugPoint );
			if ( flProjection < 1 )
			{
				if( g_bPhysLog )
				{
					Msg( "DEBUG patch " );
				}
				nDebugPath = i;
			}

			if( g_bPhysLog )
			{
				Msg( "Disp %3d. flags %08X contents %08X proj %g\n", i, pSurface->GetFlags(), pSurface->GetContents() , flProjection );
			}
		}
		// look in CM_CreateDispPhysCollide for runtime implementation of this filter
		if ( !( pSurface->GetFlags() & CCoreDispInfo::SURF_NOPHYSICS_COLL )
		        //&& ( pSurface->GetContents() & (CONTENTS_SOLID | CONTENTS_WINDOW | CONTENTS_GRATE) )
		   )
		{
			meshList.AddToTail( pDispMesh );  // the swamp has CONTENTS_WINDOW|CONTENTS_TRANSLUCENT for some reason, but no SURF_... flags
		}
		else
		{
			delete pDispMesh;
		}
	}

	IPhysics2CookedPolysoup *pMesh = m_cook->CookPolysoupFromMeshes( ( IPhysics2CookedMeshBase ** )meshList.Base(), meshList.Count() );
	pMesh = TryToOptimize( pMesh, "displacement" );

	meshList.PurgeAndDeleteElements();
	return pMesh;
}


class CShapeCollection
{
public:
	CUtlVector<IPhysics2CookedMeshBase*> m_arrShapes;
	uint m_nVertsShared, m_nVerts, m_nTrisShared, m_nTris, m_nSolidBboxes;
	
	CShapeCollection()
	{
		m_nVertsShared = 0, m_nVerts = 0, m_nTrisShared = 0, m_nTris  = 0;
		m_nSolidBboxes = 0;
	}
	
	void Add( IPhysics2CookedMeshBase *pProxy, bool bFirstTimeLoad, int nSolidType, const char *pModelName, int nSubshape )
	{																		    
		if( pProxy )
		{
			if( bFirstTimeLoad )
			{
				m_nTrisShared += pProxy->NumTriangles();
				m_nVertsShared += pProxy->NumVertices();
			}
			m_nTris += pProxy->NumTriangles();
			m_nVerts += pProxy->NumVertices();
			m_arrShapes.AddToTail( pProxy );
		}
		else
		{
			Warning( "When baking static props into the level collision, could not bake %s %s:%d\n", nSolidType == SOLID_BBOX ? "bbox" : "vphysics collision", pModelName, nSubshape );
		}
	}
};



// goes through all entities, collects static entities into exclude list and
// loads their collision and combines it into a massive blob that it returns
// returns  polysoup representing static_prop entities
IPhysics2CookedPolysoup *CPhysLevelHavokEmitter::GatherEntities()
{
	CShapeCollection collection;

	for ( int i = 0; i < num_entities; ++i )
	{
		char* pEntity = ValueForKey( &entities[i], "classname" );
		if ( !strcmp( pEntity, "dynamic_prop" ) || !strcmp( pEntity, "prop_dynamic" ) || !strcmp( pEntity, "physics_prop" ) || !strcmp( pEntity, "prop_physics" ) )
		{
			const char *pModelName = ValueForKey( &entities[i], "model" );
			m_setDontExcludeModels.AddString( pModelName );
		}
		else
		if ( !strcmp( pEntity, "static_prop" ) || !strcmp( pEntity, "prop_static" ) )
		{
			int nSolidType = IntForKey( &entities[i], "solid" );
			if ( nSolidType == SOLID_BBOX )
			{
				++collection.m_nSolidBboxes;
			}
			if ( nSolidType != SOLID_VPHYSICS && nSolidType != SOLID_BBOX )
			{
				// TODO: implement SOLID_BBOX
				continue;
			}
			const char *pModelName = ValueForKey( &entities[i], "model" );
			bool bFirstTimeLoad = !m_mapStaticModelCount.Defined( pModelName );
			LoadedModel &loadedModel = m_mapStaticModelCount[pModelName];
			loadedModel.m_nCount++;
			if ( !bFirstTimeLoad )
			{
				if ( loadedModel.m_shapes.Count() == 0 )
				{
					continue; // don't try to reload it
				}
			}

			if ( bFirstTimeLoad )
			{
				Assert( loadedModel.m_nCount == 1 && loadedModel.m_shapes.Count() == 0 );

				int nNameLen = Q_strlen( pModelName );
				const char *pPhzExtension = ".phz";
				char* pTemp = ( char* )_alloca( nNameLen + 1 + Q_strlen( pPhzExtension ) ); // +... to leave the room for extension in case of extensionless model filename
				Q_memcpy( pTemp, pModelName, nNameLen + 1 );
				_strlwr( pTemp );

				for ( char* pSlash = pTemp; NULL != ( pSlash = strchr( pSlash, '\\' ) ); )
				{
					*pSlash = '/';
				}

				Q_StripExtension( pTemp, pTemp, nNameLen + 1 );
				strcat( pTemp, pPhzExtension );

				CUtlBuffer buf;
				if ( GetMapDataFilesMgr()->ReadRegisteredFile( pTemp, buf ) ||
				        g_pFullFileSystem->ReadFile( pTemp, NULL, buf ) )
				{
					// read ; now parse
					const Physics2CollisionHeader_t *pHeader = ( const Physics2CollisionHeader_t* )buf.Base();
					const char *pSurfaceProp = pHeader->m_surfaceProp.GetPtrOrNull();
					//Msg( "%s - %s\n", pSurfaceProp, pModelName );
					if ( pHeader->m_nDataVersion != g_pPhysics2->GetSerializeVersion() )
					{
						Warning( "Please rebuild %s\n", pModelName );
					}
					else
					{
						loadedModel.m_shapes.EnsureCapacity( pHeader->m_shapes.size );
						for ( int i = 0; i < pHeader->m_shapes.size; ++i )
						{
							const Physics2RigidPolyShape_t &shape = pHeader->m_shapes[i];
							const char *pBoneName = shape.m_name.GetPtrOrNull();
							( void )pBoneName;
							CPhysics2Shape * pShape = g_pPhysics2ResourceManager->UnserializeShape( shape.m_nShapeType, shape.m_shape.GetPtr() );
							if( pShape )
							{
								if( pSurfaceProp )
								{
									pShape->BindSurfaceProp( pSurfaceProp );
								}
								else
								if( loadedModel.m_shapes.Count() == 0 )
								{
									//Warning( "Static prop %s has no Surface Prop, assuming default %s\n", pModelName, pShape->GetDefaultSurfaceProp() );
								}
								loadedModel.m_shapes.AddToTail( pShape );
							}
						}
					}
				}
				else
				{
					//Warning( "Static prop baking could not load %s\n", pModelName );
				}
			}

			if ( loadedModel.m_shapes.Count() > 0 )
			{
				Vector vecOrigin;
				QAngle qAngles;
				GetVectorForKey( &entities[i], "origin", vecOrigin );
				GetAnglesForKey( &entities[i], "angles", qAngles );
				matrix3x4_t xform;
				AngleMatrix( qAngles, vecOrigin, xform );

				if( nSolidType == SOLID_BBOX )
				{
					IPhysics2CookedMeshBase* pProxy = m_cook->CookBbox( loadedModel.m_shapes.Base(), loadedModel.m_shapes.Count(), xform );
					Vector arrPoints[8];
					pProxy->GetVertices( &arrPoints[0].x, 12 );
					collection.Add( pProxy, bFirstTimeLoad, nSolidType, pModelName, -1 );
				}
				else
				for( int nSubshape = 0; nSubshape < loadedModel.m_shapes.Count() ; ++nSubshape )
				{
					collection.Add( m_cook->CookProxy( loadedModel.m_shapes[nSubshape], xform ), bFirstTimeLoad, nSolidType, pModelName, nSubshape );
				}
			}
		}
	}

	IPhysics2CookedPolysoup *pCookedProps = m_cook->CookPolysoupFromMeshes( collection.m_arrShapes.Base(), collection.m_arrShapes.Count() );
	for ( int i = 0; i < collection.m_arrShapes.Count(); ++i )
	{
		m_cook->Destroy( collection.m_arrShapes[i] );
	}

	if ( collection.m_nTrisShared )
	{
		if( g_bPhysLog )
		{
			Msg( "Baked static props: %d/%d=%d%% tris, %d/%d=%d%% verts\n", collection.m_nTris, collection.m_nTrisShared, 100 * collection.m_nTris / collection.m_nTrisShared, collection.m_nVerts, collection.m_nVertsShared, 100 * collection.m_nVerts / collection.m_nVertsShared );
		}
		return pCookedProps;
	}
	else
	{
		m_cook->Destroy( pCookedProps );
		return NULL;
	}
}


void CPhysLevelHavokEmitter::DestroyStaticModels()
{
	for ( int i = 0; i < m_mapStaticModelCount.GetNumStrings(); i++ )
	{
		if ( g_nPhysShowStats )
		{
			Msg( "%3d%s %s\n", m_mapStaticModelCount[i].m_nCount, m_mapStaticModelCount[i].m_shapes.Count() > 0 ? "" : " <no collision> " , m_mapStaticModelCount.String( i ) );
		}
		for( int j = 0;j < m_mapStaticModelCount[i].m_shapes.Count(); ++j )
		{
			g_pPhysics2ResourceManager->Release( m_mapStaticModelCount[i].m_shapes[j] );
		}
		m_mapStaticModelCount[i].m_shapes.Purge();
	}
}


void Validate( CUtlVector<IPhysics2CookedPolytope *> &arrPolytopes )
{
#if 0//def _DEBUG
	for ( int i = 0; i < arrPolytopes.Count(); ++i )
	{
		arrPolytopes[i]->Validate();
	}
#endif
}




// TODO: move this to Cook interface
void CPhysLevelHavokEmitter::Emit()
{
	if ( !g_pPhysics2 )
		return;

	CUtlVector<IPhysics2CookedPolytope *> arrPolytopes, arrWaterMeshes;
	CUtlVector<IPhysics2CookedMeshBase*> arrCModels;

	if ( m_numModels )
	{
		// only use World brushes
		CVarBitVec useBrush( m_numBrushes );
		AddBrushes( m_pModels[0].headnode, useBrush, CONTENTS_SOLID | CONTENTS_WINDOW | CONTENTS_GRATE );
		ConvertBrushesToPolytopes( useBrush, arrPolytopes );

		useBrush.ClearAll();
		AddBrushes( m_pModels[0].headnode, useBrush, CONTENTS_WATER | CONTENTS_SLIME );
		ConvertBrushesToPolytopes( useBrush, arrWaterMeshes );
	}

	for( int i = 1; i < m_numModels; ++i )
	{
		CVarBitVec useBrush( m_numBrushes );
		AddBrushes( m_pModels[i].headnode, useBrush, MASK_SOLID|MASK_WATER );
		CUtlVector<IPhysics2CookedPolytope *> arrEntityPolytopes;
		ConvertBrushesToPolytopes( useBrush, arrEntityPolytopes );
		IPhysics2CookedMeshBase *pCModelMesh = NULL;
		float flVolume = 0;
		switch( arrEntityPolytopes.Count() )
		{
		case 0:
			break;
		case 1:
			pCModelMesh = arrEntityPolytopes[0];
			if( pCModelMesh )
			{
				flVolume =	g_pPhysics2ResourceManager->ComputeVolume( pCModelMesh->GetShape() );
			}
			break;
		default:
			{
				// copy the array to make the pointer types match
				CUtlVector<IPhysics2CookedMeshBase *>arrEntityMeshes;
				arrEntityMeshes.SetCount( arrEntityPolytopes.Count() );
				for( int i = 0; i < arrEntityPolytopes.Count(); ++i )
				{
					arrEntityMeshes[i] = arrEntityPolytopes[i];
					flVolume += g_pPhysics2ResourceManager->ComputeVolume( arrEntityPolytopes[i]->GetShape() );
				}

				// cook the polysoup from all the polytopes
				if ( IPhysics2CookedPolysoup *pAll = m_cook->CookPolysoupFromMeshes( arrEntityMeshes.Base(), arrEntityMeshes.Count() ) )
				{
					pCModelMesh = pAll ;
				}
				else
				{
					Warning( "Cannot cook polysoup from %d meshes\n", arrEntityMeshes.Count() );
				}
			}
		}
		
		if( pCModelMesh )	
		{
/*
			struct 
			{
				int prop;
				float area;
			} proplist[256];
			int numprops = 1;

			proplist[0].prop = -1;
			proplist[0].area = 1;
			// compute the array of props on the surface of this model
			CPlaneList planes( VPHYSICS_SHRINK, VPHYSICS_MERGE );

			// NODRAW brushes no longer have any faces
			if ( !m_pModels[modelIndex].numfaces )
			{
				int sideIndex = planes.GetFirstBrushSide();
				int texdata = texinfo[dbrushsides[sideIndex].texinfo].texdata;
				int prop = g_SurfaceProperties[texdata];
				proplist[numprops].prop = prop;
				proplist[numprops].area = 2;
				numprops++;
			}

			for ( i = 0; i < dmodels[modelIndex].numfaces; i++ )
			{
				dface_t *face = dfaces + i + dmodels[modelIndex].firstface;
				int texdata = texinfo[face->texinfo].texdata;
				int prop = g_SurfaceProperties[texdata];
				int j;
				for ( j = 0; j < numprops; j++ )
				{
					if ( proplist[j].prop == prop )
					{
						proplist[j].area += face->area;
						break;
					}
				}

				if ( (!numprops || j >= numprops) && numprops < ARRAYSIZE(proplist) )
				{
					proplist[numprops].prop = prop;
					proplist[numprops].area = face->area;
					numprops++;
				}
			}


			// choose the prop with the most surface area
			int maxIndex = -1;
			float maxArea = 0;
			float totalArea = 0;

			for ( i = 0; i < numprops; i++ )
			{
				if ( proplist[i].area > maxArea )
				{
					maxIndex = i;
					maxArea = proplist[i].area;
				}
				// add up the total surface area
				totalArea += proplist[i].area;
			}
*/

			float mass = 1.0f;
			//const char *pMaterial = "default";
			//if ( maxIndex >= 0 )
			{
				//int prop = proplist[maxIndex].prop;

				// use default if this material has no prop
				CUtlVector<int> arrPropOut;
				arrPropOut.SetCount( pCModelMesh->NumTriangles() );
				pCModelMesh->GetSurfaceProps( arrPropOut.Base() );
				int prop = arrPropOut[0];
				if ( prop < 0 )
					prop = 0;

				//const char *pMaterial = physprops->GetPropName( prop );
				float density, thickness;
				physprops->GetPhysicsProperties( prop, &density, &thickness, NULL, NULL );

				// material is completely solid, compute total mass as if constant density throughout.
				mass = ( flVolume * density ) * CUBIC_METERS_PER_CUBIC_INCH;
			}

			// Clamp mass to 100,000 kg
			if ( mass > VPHYSICS_MAX_MASS )
			{
				mass = VPHYSICS_MAX_MASS;
			}
		
		}
		
		
		arrCModels.AddToTail( pCModelMesh );
	}

	dphyslevelV0_t *pRoot = Write<dphyslevelV0_t>();
	pRoot->toolVersion = 5;
	pRoot->dataVersion = pRoot->DATA_VERSION;
	pRoot->sizeofDiskPhysics2LevelMesh = sizeof( DiskPhysics2LevelMesh_t );
	pRoot->buildTime = ( int )time( NULL );

	qboolean outputIndividualPolytopes = g_bPhysUsePolytope;
	IPhysics2CookedPolysoup *pPolysoup = NULL;
	// having the number of polytopes, we need to generate MOPP
	if ( m_bConvertBrushesToMopp )
	{
		int numPolytopes = arrPolytopes.Count();
		CUtlVector<IPhysics2CookedMeshBase*>arrMeshes; arrMeshes.SetCount( numPolytopes );
		for ( int i = 0; i < numPolytopes; ++i )
		{
			arrMeshes[i] = arrPolytopes[i]; // convert the pointers
		}
		if ( m_exportObjMopp )
		{
			m_cook->ExportObj( "d:\\mopp.obj", arrMeshes.Base(), numPolytopes );
		}

		IPhysics2CookedMopp *pMopp = m_cook->CookMopp( arrMeshes.Base(), numPolytopes );
		if ( pMopp )
		{
			if( g_bPhysLog )
			{
				Msg( "Physics2Mopp cooked, mem size: %.1f\n", pMopp->GetSizeOf() / 1024. );
			}

			void *pSerializedMopp = pMopp->Serialize( this );
			IStream::Link( &pRoot->mopp, pSerializedMopp );
			outputIndividualPolytopes = false; // we don't need to output individual polytopes, because MOPP will contain them separately
			m_cook->Destroy( pMopp );
		}
		else
		{
			Warning( "Could not build polysoup from brushes\n" );
		}
	}
	else
	{
		int numPolytopes = arrPolytopes.Count();
		CUtlVector<IPhysics2CookedMeshBase*>arrMeshes; arrMeshes.SetCount( numPolytopes );
		for ( int i = 0; i < numPolytopes; ++i )
		{
			arrMeshes[i] = arrPolytopes[i]; // convert the pointers
		}

		if ( g_bPhysUsePolysoup )
		{
			pPolysoup = m_cook->CookPolysoupFromMeshes( arrMeshes.Base(), numPolytopes );
			if ( pPolysoup )
			{
				if ( m_exportObjMopp )
				{
					pPolysoup->ExportObj( "d:\\test.obj" );
				}
				pPolysoup = TryToOptimize( pPolysoup, "level polysoup" );
				if ( m_exportObjMopp )
				{
					pPolysoup->ExportObj( "d:\\test-optimized.obj" );
				}
			}
		}
	}

	CUtlVector<IPhysics2CookedMeshBase*>arrMeshes;
	if ( pPolysoup )
	{
		arrMeshes.AddToTail( pPolysoup );
	}

	if ( IPhysics2CookedPolysoup *pDisplacementMesh = ConvertDisplacementsToPolysoup() )
	{
		arrMeshes.AddToTail( pDisplacementMesh );
	}

	if ( IPhysics2CookedPolysoup *pStaticProps = GatherEntities() )
	{
		arrMeshes.AddToTail( pStaticProps );
	}

	if ( arrMeshes.Count() )
	{
		if ( arrMeshes.Count() > 1 )
		{
			if ( IPhysics2CookedPolysoup *pAll = m_cook->CookPolysoupFromMeshes( arrMeshes.Base(), arrMeshes.Count() ) )
			{
				const int nMaxLeafs = 1024;
				IPhysics2CookedMeshBase *pLeafs[nMaxLeafs];
				uint nLeafCount = m_cook->CookSplitMesh( pAll, pLeafs, nMaxLeafs );
				Assert( nLeafCount <= nMaxLeafs );
				Destroy( arrMeshes );
				arrMeshes.SetSize( nLeafCount );
				for ( uint i = 0; i < nLeafCount; ++i )
				{
					arrMeshes[i] = pLeafs[i];
				}
			}
			else
			{
				Warning( "Cannot cook polysoup from %d meshes\n", arrMeshes.Count() );
			}
		}
	}

	if( arrWaterMeshes.Count() )
	{
		if( g_bPhysLog )
		{
			Msg(" Making %d water volumes\n", arrWaterMeshes.Count() );
		}
		DATALINKER_RANGE( this, "Level water meshes" );
		DiskPhysics2LevelMesh_t * pLevelWaterMeshes = WriteAndLinkArray( &pRoot->levelWaterMeshes, arrWaterMeshes.Count() );
		for ( int i =	0; i < arrWaterMeshes.Count(); ++i )
		{
			Link( &pLevelWaterMeshes[i].polymesh.offset, m_cook->SerializeShape( arrWaterMeshes[i]->GetShape(), this ) );
		}
	}

	{
		DATALINKER_RANGE( this, "Level Polymeshes" );
		DiskPhysics2LevelMesh_t * pLevelMeshes = WriteAndLinkArray( &pRoot->levelMeshes, arrMeshes.Count() );
		for ( int i = 0; i < arrMeshes.Count(); ++i )
		{
			if( CPhysics2Shape * pShape = arrMeshes[i]->GetShape() )
			{
				pShape->SetSkinWidthHL( m_flSkinWidth );
				Link( &pLevelMeshes[i].polymesh.offset, m_cook->SerializeShape( pShape, this ) );
			}
		}
	}

	{
		DATALINKER_RANGE( this, "Level CModels" );

		if( arrCModels.Count() )
		{
			DiskPhysics2LevelMesh_t * pLevelCModels = WriteAndLinkArray( &pRoot->levelCModels, arrCModels.Count() );
			for( int i = 0; i < arrCModels.Count(); ++i )
			{
				if( arrCModels[i] )
				{
					switch( arrCModels[i]->GetType() )
					{
					case PHYSICS2_SHAPE_TYPE_POLYTOPE:
						pLevelCModels[i].flags |= pLevelCModels[i].FLAG_FORCE_POLYTOPE ;
						break;
					case PHYSICS2_SHAPE_TYPE_POLYSOUP:
						pLevelCModels[i].flags |= pLevelCModels[i].FLAG_FORCE_POLYSOUP ;
						break;
					}
					if( CPhysics2Shape * pShape = arrCModels[i]->GetShape() )
					{
						pShape->SetSkinWidthHL( m_flSkinWidth );
						Link( &pLevelCModels[i].polymesh.offset, m_cook->SerializeShape( pShape, this ) );
					}
				}
			}
		}
	}

	{
		DATALINKER_RANGE( this, "Level Phz Paths - dead weight" );
		DataLinker::Offset_t<char> * pLevelStaticModels = WriteAndLinkArray( &pRoot->levelStaticModels, m_mapStaticModelCount.GetNumStrings() );
		int nStringCount = 0;
		
		for( int i= 0;i < m_mapStaticModelCount.GetNumStrings(); ++i )
		{
			const char *pModelName = m_mapStaticModelCount.String( i );
			if( !m_setDontExcludeModels.Find( pModelName ).IsValid() )
			{
				WriteAndLinkString( pLevelStaticModels + nStringCount, pModelName );
				nStringCount++;
			}
		}
		
		pRoot->levelStaticModels.size = nStringCount;
	}
}





void CPhysLevelHavokEmitter::ConvertBrushesToPolytopes( CVarBitVec &useBrushIn, CUtlVector<IPhysics2CookedPolytope*> &arrPolytopesOut )
{
	CPhysics2AutoSkinWidth asw( m_flSkinWidth );
	uint numCouldntCreate = 0;
	for ( int nBrush = 0; nBrush < m_numBrushes; ++nBrush )
	{
		if ( useBrushIn[nBrush] )
		{
			int numBrushSides = m_pBrushes[nBrush].numsides;
			CUtlVector_Vector4DAligned arrSides( numBrushSides );

			dbrushside_t *pThisBrushSides = m_pBrushSides + m_pBrushes[nBrush].firstside;
			CUtlVector<int> arrSurfaceProps( numBrushSides );
			for ( int nSide = 0; nSide < numBrushSides; ++nSide )
			{
				dbrushside_t *pSide = pThisBrushSides + nSide;
				if ( !pSide->bevel )
				{
					dplane_t &plane = m_pPlanes[pSide->planenum];
					Vector4DAligned side;
					side.Init( plane.normal.x, plane.normal.y, plane.normal.z, plane.dist );
					arrSides.AddToTail( side );
					arrSurfaceProps.AddToTail( GetSurfaceProperties( pSide->texinfo ) );
				}
			}
			IPhysics2CookedPolytope *pPolytope = m_cook->CookPolytopeFromPlanes( ( Vector4DAligned* )arrSides.Base(), arrSides.Size() );

			// TODO: put the brush index somewhere (associate with the polytope brush)
			// maybe put m_pBrushes[nBrush].contents , the actual data , there
			if ( pPolytope )
			{
				m_cook->SetSurfacePropsFromPlanes( pPolytope, ( Vector4DAligned* )arrSides.Base(), arrSides.Size(), arrSurfaceProps.Base() );
				if ( pPolytope->NumTriangles() >= 4 ) // I want at least a tetrahedron
				{
					arrPolytopesOut.AddToTail( pPolytope );
				}
				else
				{
					m_cook->Destroy( pPolytope );
					++numCouldntCreate;
				}
			}
			else
			{
				//Warning("Couldn't create a convex out of brush #%d\n", nBrush);
				++numCouldntCreate;
			}
		}
	}

	if ( numCouldntCreate )
	{
		Warning( "Couldn't create %u/%u brushes\n", numCouldntCreate, m_numBrushes );
	}
	else if( g_bPhysLog )
	{
		Msg( "Created %u brushes\n", m_numBrushes );
	}
}


void CPhysLevelHavokEmitter::AddBrushes( int nNode, CVarBitVec &isBrushAdded, int contentsMask )
{
	if ( nNode < 0 )
	{
		int leafIndex = -1 - nNode;
		for ( int i = 0; i < m_pLeafs[leafIndex].numleafbrushes; ++i )
		{
			int brushIndex = m_pLeafBrushes[m_pLeafs[leafIndex].firstleafbrush + i];
			if ( m_pBrushes[brushIndex].contents & contentsMask )
				isBrushAdded.Set( brushIndex );
		}
	}
	else
	{
		dnode_t *pNode = m_pNodes + nNode;

		AddBrushes( pNode->children[0], isBrushAdded , contentsMask );
		AddBrushes( pNode->children[1], isBrushAdded , contentsMask );
	}
}




// This is the only public entry to this file.
// The global data touched in the file is:
// from bsplib.h:
//		g_pPhysLevel		: This is an output from this file.
//		g_PhysLevelSize	: This is set in this file.
//		g_dispinfo			: This is an input to this file.
//		int  nummodels;
//      dmodel_t dmodels[MAX_MAP_MODELS];
//		numleafwaterdata (was numnodewaterdata)	: This is an input to this file from EmitPhysCollision()
//		dleafwaterdata		: This is an input to this file from EmitPhysCollision()
// from vbsp.h:
//		g_SurfaceProperties : This is an input to this file.
void EmitPhysLevel()
{
	if ( g_pPhysLevel )
		MemAlloc_FreeAligned( g_pPhysLevel );
	CPhysLevelHavokEmitter emitter;
	emitter.Emit();

	g_PhysLevelSize = emitter.GetTotalSize();
	g_pPhysLevel = ( byte* )MemAlloc_AllocAligned( g_PhysLevelSize, 16 );
	if ( !emitter.Compile( g_pPhysLevel ) )
	{
		free( g_pPhysLevel );
		g_pPhysLevel = NULL;
		g_PhysLevelSize = 0;
	}
	else
	{//	Msg("Compiled PhysLevel: %.1fk\n", g_PhysLevelSize / 1024.0);
		emitter.PrintStats();
	}
}
