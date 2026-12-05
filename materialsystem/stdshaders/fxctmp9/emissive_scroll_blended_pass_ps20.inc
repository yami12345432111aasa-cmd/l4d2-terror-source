// ALL SKIP STATEMENTS THAT AFFECT THIS SHADER!!!
// defined $LIGHTING_PREVIEW && defined $FASTPATHENVMAPTINT && $LIGHTING_PREVIEW && $FASTPATHENVMAPTINT
// defined $LIGHTING_PREVIEW && defined $FASTPATHENVMAPCONTRAST && $LIGHTING_PREVIEW && $FASTPATHENVMAPCONTRAST
// defined $LIGHTING_PREVIEW && defined $FASTPATH && $LIGHTING_PREVIEW && $FASTPATH
// ($FLASHLIGHT || $FLASHLIGHTSHADOWS) && $LIGHTING_PREVIEW
// defined $LIGHTING_PREVIEW && ( $LIGHTING_PREVIEW == 2 )
// defined $LIGHTING_PREVIEW && ( $LIGHTING_PREVIEW == 3 ) 
// ( $DETAIL_BLEND_MODE == 1 ) || ( $DETAIL_BLEND_MODE == 4 ) || ( $DETAIL_BLEND_MODE == 6 )
#include "shaderlib/cshader.h"
class emissive_scroll_blended_pass_ps20_Static_Index
{
public:
	// CONSTRUCTOR
	emissive_scroll_blended_pass_ps20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderStaticTest_emissive_scroll_blended_pass_ps20 0
class emissive_scroll_blended_pass_ps20_Dynamic_Index
{
public:
	// CONSTRUCTOR
	emissive_scroll_blended_pass_ps20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderDynamicTest_emissive_scroll_blended_pass_ps20 0
static const ShaderComboSemantics_t emissive_scroll_blended_pass_ps20_combos =
{
	"emissive_scroll_blended_pass_ps20", NULL, 0, NULL, 0 
};

class ConstructMe_emissive_scroll_blended_pass_ps20
{
public:
	ConstructMe_emissive_scroll_blended_pass_ps20()
	{
		GetShaderDLL()->AddShaderComboInformation( &emissive_scroll_blended_pass_ps20_combos );
	}
};

static ConstructMe_emissive_scroll_blended_pass_ps20 s_ConstructMe_emissive_scroll_blended_pass_ps20;
