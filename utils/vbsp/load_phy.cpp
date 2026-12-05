// phy.cpp : Defines the entry point for the console application.
//

#include "vphysics_interface.h"
#include "vphysics/convexhull.h"
#include "tier1/utlvector.h"
#include "tier1/utlbuffer.h"
#include "tier1/keyvalues.h"
#include "load_phy.h"

#define MAKEID(d,c,b,a)					( ((int)(a) << 24) | ((int)(b) << 16) | ((int)(c) << 8) | ((int)(d)) )
#define VPHYSICS_COLLISION_ID			MAKEID('V','P','H','Y')
#define VPHYSICS_COLLISION_VERSION		0x0100

struct convextriangle_t
{
	int m_nPad;
	short m_nEdges[6];
	int GetVert( int nIndex ) const
	{
		return m_nEdges[ nIndex * 2 ];
	}
};

struct convexleaf_t
{
	int m_nOffsetVerts;
	int m_nPad[2];
	short m_nTriangleCount;
	short m_nUnused;

	const convextriangle_t *GetFirstTriangle() const { return reinterpret_cast<const convextriangle_t *>(this+1); }
	const float *GetVertArray() const { return reinterpret_cast<float *>( ((char *)this) + m_nOffsetVerts); }
};

struct treenode_t
{
	int m_nRightNode;		// if not zero, there are children
	int m_nConvexOffset;	// offset to the convex if this is a leaf
	float m_nFloats[5];
	bool IsLeaf() const { return m_nRightNode == 0 ? true : false; }
	const convexleaf_t *GetConvex() const { return reinterpret_cast<convexleaf_t *>( ((char *)this) + m_nConvexOffset); }
	const treenode_t *GetLeftChild() const { return this + 1; }
	const treenode_t *GetRightChild() const { return reinterpret_cast<const treenode_t *>( ((char *)this) + m_nRightNode ); }
};


struct collisionmodel_t
{
	float m_flVals[7];
	int m_nSurface;
	int m_nOffsetTree;
	int m_nPad[3];
	const treenode_t *GetRoot() const { return reinterpret_cast<const treenode_t *>( ((const char *)this) + m_nOffsetTree); }
};


struct solidheader_t
{
	int		m_nSolidSize;
	int		m_nID;
	short	m_nVersion;
	short	m_nType;
	int		m_nSize;
	float	m_flAreas[3];
	int		m_nAxisMapSize;
	// have to skip 4 more bytes because m_nSolidSize itself is not included in the total
	const solidheader_t *GetNextSolid() const { return reinterpret_cast<const solidheader_t *>( ((const char *)this) + m_nSolidSize + 4); }


	const collisionmodel_t *GetCollisionModel() const { return reinterpret_cast<const collisionmodel_t *>(this+1); }
};

struct phyfileheader_t
{
	int		m_nHeaderSize;
	int		m_nZero;
	int		m_nSolidCount;
	int		m_nCheckSum;
	const solidheader_t *GetFirstSolid() const { return reinterpret_cast<const solidheader_t *>(this+1); }
	int GetCollisionTextOffset() const 
	{
		const solidheader_t *pSolid = GetFirstSolid();
		for ( int i = 0; i < m_nSolidCount; i++ )
		{
			pSolid = pSolid->GetNextSolid();
		}
		return reinterpret_cast<const char *>(pSolid) - reinterpret_cast<const char *>(this);
	}
};


int GetLeaves_r( CUtlVector<const convexleaf_t *> &list, const treenode_t *pNode )
{
	while ( pNode )
	{
		if ( pNode->IsLeaf() )
		{
			list.AddToTail( pNode->GetConvex() );
			return list.Count();
		}
		GetLeaves_r( list, pNode->GetLeftChild() );
		pNode = pNode->GetRightChild();
	}
	return list.Count();

}

const float INCHES_PER_METER = 1.0f / METERS_PER_INCH;


void ParseSolid( const solidheader_t *pSolid, CCollisionModel &out )
{
	if ( pSolid->m_nID == VPHYSICS_COLLISION_ID && pSolid->m_nVersion == VPHYSICS_COLLISION_VERSION && pSolid->m_nType == 0 )
	{
		CUtlVector<const convexleaf_t *> leafList;
		const treenode_t *pNode = pSolid->GetCollisionModel()->GetRoot();
		int nLeafCount = GetLeaves_r( leafList, pNode );
		out.m_hulls.EnsureCount( nLeafCount );
		out.m_tris.EnsureCount( nLeafCount );
		CUtlVector<CUtlVector<int> > vertIndexList;
		vertIndexList.SetCount( nLeafCount );
		CUtlVector<int> indexStart;
		int nTotalVerts = 0;

		indexStart.EnsureCount( nLeafCount );
		for ( int i = 0; i < nLeafCount; i++ )
		{
			int nTriangleCount = leafList[i]->m_nTriangleCount;
			indexStart[i] = out.m_indices.Count();
			for ( int t = 0; t < nTriangleCount; t++ )
			{
				for ( int j = 2; j >= 0; --j )
				{
					int nVert = (leafList[i]->GetFirstTriangle())[t].GetVert(j);
					int nOutVertIndex = vertIndexList[i].Find(nVert);
					if ( nOutVertIndex < 0 )
					{
						nOutVertIndex = vertIndexList[i].AddToTail(nVert);
					}
					out.m_indices.AddToTail( nOutVertIndex );
				}
			}
			nTotalVerts += vertIndexList[i].Count();
		}

		// now allocate and copy the verts
		out.m_verts.EnsureCount( nTotalVerts );
		nTotalVerts = 0;
		for ( int i = 0; i < nLeafCount; i++ )
		{
			const float *pVerts = leafList[i]->GetVertArray();
			// initialize the hull
			out.m_hulls[i].m_nContents = 1;		// UNDONE: Get contents somehow?
			out.m_hulls[i].m_nSurfaceProp = 0;	// UNDONE: Parse surfaceprop name?
			out.m_hulls[i].m_nVertCount = vertIndexList[i].Count();
			out.m_hulls[i].m_nVertStart = nTotalVerts;
			out.m_tris[i].m_nIndexStart = indexStart[i];
			out.m_tris[i].m_nIndexCount = leafList[i]->m_nTriangleCount * 3;

			for ( int v = 0; v < vertIndexList[i].Count(); v++ )
			{
				Vector vPos = *(const Vector *)(&pVerts[vertIndexList[i][v] * 4]);
				vPos.x *= INCHES_PER_METER;
				float tmp = vPos.z * INCHES_PER_METER;
				vPos.z = -vPos.y * INCHES_PER_METER;
				vPos.y = tmp;

				out.m_verts[nTotalVerts + v] = vPos;
			}
			nTotalVerts += vertIndexList[i].Count();
		}
	}
}

void ParseSingleSolid( CUtlBuffer &inputData, CCollisionModel &out )
{

	const phyfileheader_t *pHeader = reinterpret_cast<const phyfileheader_t *>( inputData.Base() );
	if ( pHeader && pHeader->m_nHeaderSize == 16 && pHeader->m_nZero == 0 )
	{
		//printf("Loaded collision model with %d solids\n", pHeader->m_nSolidCount );
		const solidheader_t *pSolid = pHeader->GetFirstSolid();
		for ( int i = 0; i < pHeader->m_nSolidCount; i++ )
		{
			ParseSolid( pSolid, out );
			pSolid = pSolid->GetNextSolid();
		}
		int nOffset = pHeader->GetCollisionTextOffset();
		KeyValues *pParams = new KeyValues( "solid" );
		KeyValues::AutoDelete autodelete( pParams );
		inputData.SeekGet( CUtlBuffer::SEEK_HEAD, nOffset );
		
		// create a text CUtlBuffer to parse the keyvalues
		int nEnd = inputData.TellPut();
		CUtlBuffer textBuffer( inputData.PeekGet(), nEnd - nOffset, CUtlBuffer::TEXT_BUFFER | CUtlBuffer::READ_ONLY );
		
		// parse them and find the "surfaceprop" key
		pParams->LoadFromBuffer( "solid", textBuffer );
		KeyValues *pProp = pParams->FindKey( "surfaceprop" );
		if ( pProp )
		{
			const char *pPropName = pProp->GetString();
			out.m_surfacePropName.Set( pPropName );
			V_strlower( out.m_surfacePropName.Get() );
		}
		else
		{
			out.m_surfacePropName.Set("default");
		}
	}
}
