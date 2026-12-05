// ALL SKIP STATEMENTS THAT AFFECT THIS SHADER!!!
// defined $LIGHTING_PREVIEW && defined $FASTPATHENVMAPTINT && $LIGHTING_PREVIEW && $FASTPATHENVMAPTINT
// defined $LIGHTING_PREVIEW && defined $FASTPATHENVMAPCONTRAST && $LIGHTING_PREVIEW && $FASTPATHENVMAPCONTRAST
// defined $LIGHTING_PREVIEW && defined $FASTPATH && $LIGHTING_PREVIEW && $FASTPATH
// ($FLASHLIGHT || $FLASHLIGHTSHADOWS) && $LIGHTING_PREVIEW
// defined $LIGHTING_PREVIEW && ( $LIGHTING_PREVIEW == 2 )
// defined $LIGHTING_PREVIEW && ( $LIGHTING_PREVIEW == 3 ) 
// ( $DETAIL_BLEND_MODE == 1 ) || ( $DETAIL_BLEND_MODE == 4 ) || ( $DETAIL_BLEND_MODE == 6 )
#include "shaderlib/cshader.h"
class splinerope_ps20_Static_Index
{
private:
	int m_nSHADER_SRGB_READ;
#ifdef _DEBUG
	bool m_bSHADER_SRGB_READ;
#endif
public:
	void SetSHADER_SRGB_READ( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nSHADER_SRGB_READ = i;
#ifdef _DEBUG
		m_bSHADER_SRGB_READ = true;
#endif
	}
	void SetSHADER_SRGB_READ( bool i )
	{
		Assert( ( i ? 1 : 0 ) >= 0 && ( i ? 1 : 0 ) <= 0 );
		m_nSHADER_SRGB_READ = i ? 1 : 0;
#ifdef _DEBUG
		m_bSHADER_SRGB_READ = true;
#endif
	}
private:
	int m_nSHADOWDEPTH;
#ifdef _DEBUG
	bool m_bSHADOWDEPTH;
#endif
public:
	void SetSHADOWDEPTH( int i )
	{
		Assert( i >= 0 && i <= 1 );
		m_nSHADOWDEPTH = i;
#ifdef _DEBUG
		m_bSHADOWDEPTH = true;
#endif
	}
	void SetSHADOWDEPTH( bool i )
	{
		Assert( ( i ? 1 : 0 ) >= 0 && ( i ? 1 : 0 ) <= 1 );
		m_nSHADOWDEPTH = i ? 1 : 0;
#ifdef _DEBUG
		m_bSHADOWDEPTH = true;
#endif
	}
public:
	// CONSTRUCTOR
	splinerope_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
#ifdef _DEBUG
		m_bSHADER_SRGB_READ = false;
#endif // _DEBUG
		m_nSHADER_SRGB_READ = 0;
#ifdef _DEBUG
		m_bSHADOWDEPTH = false;
#endif // _DEBUG
		m_nSHADOWDEPTH = 0;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllStaticVarsDefined = m_bSHADER_SRGB_READ && m_bSHADOWDEPTH;
		Assert( bAllStaticVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nSHADER_SRGB_READ ) + ( 1 * m_nSHADOWDEPTH ) + 0;
	}
};
#define shaderStaticTest_splinerope_ps20 psh_forgot_to_set_static_SHADER_SRGB_READ + psh_forgot_to_set_static_SHADOWDEPTH + 0
class splinerope_ps20_Dynamic_Index
{
private:
	int m_nPIXELFOGTYPE;
#ifdef _DEBUG
	bool m_bPIXELFOGTYPE;
#endif
public:
	void SetPIXELFOGTYPE( int i )
	{
		Assert( i >= 0 && i <= 0 );
		m_nPIXELFOGTYPE = i;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
	void SetPIXELFOGTYPE( bool i )
	{
		Assert( ( i ? 1 : 0 ) >= 0 && ( i ? 1 : 0 ) <= 0 );
		m_nPIXELFOGTYPE = i ? 1 : 0;
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif
	}
public:
	// CONSTRUCTOR
	splinerope_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
#ifdef _DEBUG
		m_bPIXELFOGTYPE = true;
#endif // _DEBUG
		m_nPIXELFOGTYPE = 0 ;
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
		bool bAllDynamicVarsDefined = m_bPIXELFOGTYPE;
		Assert( bAllDynamicVarsDefined );
#endif // _DEBUG
		return ( 1 * m_nPIXELFOGTYPE ) + 0;
	}
};
#define shaderDynamicTest_splinerope_ps20 0

static const ShaderComboInformation_t s_DynamicComboArray_splinerope_ps20[1] = 
{
	{ "PIXELFOGTYPE", 0, 0 },
};

static const ShaderComboInformation_t s_StaticComboArray_splinerope_ps20[2] = 
{
	{ "SHADER_SRGB_READ", 0, 0 },
	{ "SHADOWDEPTH", 0, 1 },
};
static const ShaderComboSemantics_t splinerope_ps20_combos =
{
	"splinerope_ps20", s_DynamicComboArray_splinerope_ps20, 1, s_StaticComboArray_splinerope_ps20, 2 
};

class ConstructMe_splinerope_ps20
{
public:
	ConstructMe_splinerope_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &splinerope_ps20_combos );
	}
};

static ConstructMe_splinerope_ps20 s_ConstructMe_splinerope_ps20;
