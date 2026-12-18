#include "FFGLDuoColor.h"
#include <math.h>
using namespace ffglex;

enum ParamType : FFUInt32
{
	PT_R1, PT_G1, PT_B1, PT_A1,
	PT_R2, PT_G2, PT_B2, PT_A2,
	PT_R3, PT_G3, PT_B3, PT_A3,
	PT_R4, PT_G4, PT_B4, PT_A4,
	PT_COUNT,
	PT_MODE,
	PT_POSITION,
	PT_SHIFT,
	PT_SOFTNESS,
	PT_HT_AMOUNT,
	PT_HT_SIZE,
	PT_HT_ANGLE
};

// Nilai elemen dropdown Mode
enum ModeType
{
	MODE_SPLIT_LR = 0,   // warna 1 kiri, warna 2 kanan
	MODE_SPLIT_TB = 1,   // warna 1 atas, warna 2 bawah
	MODE_GRAD_LR  = 2,   // gradient kiri -> kanan
	MODE_GRAD_TB  = 3    // gradient atas -> bawah
};

static CFFGLPluginInfo PluginInfo(
	PluginFactory< FFGLDuoColor >,
	"DCHT",
	"Duo Color Halftone",
	2, 1,
	1, 0,
	FF_SOURCE,
	"Solid 2-4 warna (kiri/kanan, atas/bawah, gradient) + halftone",
	"Putrajaya Production" );

static const char vertexShaderCode[] = R"(#version 410 core
layout( location = 0 ) in vec4 vPosition;
layout( location = 1 ) in vec2 vUV;
out vec2 uv;
void main()
{
	gl_Position = vPosition;
	uv = vUV;
}
)";

static const char fragmentShaderCode[] = R"(#version 410 core
uniform vec4  Color1;
uniform vec4  Color2;
uniform vec4  Color3;
uniform vec4  Color4;
uniform int   ColorCount;
uniform int   Mode;
uniform float Position;
uniform float Shift;
uniform float Softness;
uniform float HalftoneAmount;
uniform float DotSize;
uniform float Angle;
uniform vec2  Resolution;

in vec2 uv;
out vec4 fragColor;

void main()
{
	// sumbu: 0 = sisi pertama (kiri / atas), 1 = sisi kedua (kanan / bawah)
	bool vertical = ( Mode == 1 || Mode == 3 );
	float axis = vertical ? ( 1.0 - uv.y ) : uv.x;
	bool gradientMode = ( Mode >= 2 );

	// Geser: split berputar (wrap), gradient bolak-balik (ping-pong) supaya mulus.
	// Shift 0 = posisi awal, Shift 1 = satu siklus penuh (kembali ke awal, cocok untuk animasi loop).
	if( gradientMode )
	{
		float pp = fract( ( axis + Shift * 2.0 ) * 0.5 ) * 2.0;
		axis = pp < 1.0 ? pp : 2.0 - pp;
	}
	else
	{
		axis = fract( axis + Shift );
	}

	int n = clamp( ColorCount, 2, 4 );
	vec4 cols[4] = vec4[4]( Color1, Color2, Color3, Color4 );
	vec4 base;

	if( gradientMode )
	{
		if( n == 2 )
		{
			float p = clamp( Position, 0.001, 0.999 );
			float t = axis < p ? 0.5 * axis / p : 0.5 + 0.5 * ( axis - p ) / ( 1.0 - p );
			base = mix( Color1, Color2, t );
		}
		else
		{
			float x = clamp( axis, 0.0, 1.0 ) * float( n - 1 );
			int i = min( int( floor( x ) ), n - 2 );
			base = mix( cols[ i ], cols[ i + 1 ], x - float( i ) );
		}
	}
	else
	{
		float s = max( Softness * 0.5, 0.0005 );
		base = Color1;
		for( int k = 1; k < n; k++ )
		{
			float edge = ( n == 2 ) ? Position : float( k ) / float( n );
			base = mix( base, cols[ k ], smoothstep( edge - s, edge + s, axis ) );
		}
	}

	if( HalftoneAmount > 0.0 )
	{
		float cell = max( DotSize * Resolution.y, 2.0 );
		vec2 p = uv * Resolution;
		float a = Angle * 6.28318530718;
		mat2 rot = mat2( cos( a ), -sin( a ), sin( a ), cos( a ) );
		vec2 q = rot * p / cell;
		vec2 f = fract( q ) - 0.5;
		float lum = dot( base.rgb, vec3( 0.299, 0.587, 0.114 ) );
		float radius = sqrt( clamp( lum, 0.0, 1.0 ) ) * 0.7071;
		float d = length( f );
		float aa = 1.0 / cell;
		float dotMask = 1.0 - smoothstep( radius - aa, radius + aa, d );
		vec3 ht = base.rgb * dotMask;
		base.rgb = mix( base.rgb, ht, HalftoneAmount );
	}

	fragColor = base;
}
)";

FFGLDuoColor::FFGLDuoColor() :
	c1{ 1.0f, 0.0f, 0.0f, 1.0f },
	c2{ 0.0f, 0.0f, 1.0f, 1.0f },
	c3{ 0.0f, 1.0f, 0.0f, 1.0f },
	c4{ 1.0f, 1.0f, 0.0f, 1.0f },
	colorCount( 0.0f ),
	mode( 0.0f ), position( 0.5f ), shift( 0.0f ), softness( 0.0f ),
	halftoneAmount( 0.0f ), dotSize( 0.02f ), angle( 0.125f ),
	locShift( -1 ), loc3( -1 ), loc4( -1 ), locCount( -1 ), loc1( -1 ), loc2( -1 ), locMode( -1 ), locPos( -1 ), locSoft( -1 ),
	locHT( -1 ), locDot( -1 ), locAngle( -1 ), locRes( -1 )
{
	SetMinInputs( 0 );
	SetMaxInputs( 0 );

	SetParamInfof( PT_R1, "Red 1", FF_TYPE_RED );
	SetParamInfof( PT_G1, "Green 1", FF_TYPE_GREEN );
	SetParamInfof( PT_B1, "Blue 1", FF_TYPE_BLUE );
	SetParamInfof( PT_A1, "Alpha 1", FF_TYPE_ALPHA );

	SetParamInfof( PT_R2, "Red 2", FF_TYPE_RED );
	SetParamInfof( PT_G2, "Green 2", FF_TYPE_GREEN );
	SetParamInfof( PT_B2, "Blue 2", FF_TYPE_BLUE );
	SetParamInfof( PT_A2, "Alpha 2", FF_TYPE_ALPHA );

	SetParamInfof( PT_R3, "Red 3", FF_TYPE_RED );
	SetParamInfof( PT_G3, "Green 3", FF_TYPE_GREEN );
	SetParamInfof( PT_B3, "Blue 3", FF_TYPE_BLUE );
	SetParamInfof( PT_A3, "Alpha 3", FF_TYPE_ALPHA );

	SetParamInfof( PT_R4, "Red 4", FF_TYPE_RED );
	SetParamInfof( PT_G4, "Green 4", FF_TYPE_GREEN );
	SetParamInfof( PT_B4, "Blue 4", FF_TYPE_BLUE );
	SetParamInfof( PT_A4, "Alpha 4", FF_TYPE_ALPHA );

	SetOptionParamInfo( PT_COUNT, "Jumlah Warna", 3, colorCount );
	SetParamElementInfo( PT_COUNT, 0, "2 Warna", 0.0f );
	SetParamElementInfo( PT_COUNT, 1, "3 Warna", 1.0f );
	SetParamElementInfo( PT_COUNT, 2, "4 Warna", 2.0f );

	SetOptionParamInfo( PT_MODE, "Mode", 4, mode );
	SetParamElementInfo( PT_MODE, 0, "Split Kiri-Kanan", 0.0f );
	SetParamElementInfo( PT_MODE, 1, "Split Atas-Bawah", 1.0f );
	SetParamElementInfo( PT_MODE, 2, "Gradient Kiri-Kanan", 2.0f );
	SetParamElementInfo( PT_MODE, 3, "Gradient Atas-Bawah", 3.0f );

	SetParamInfof( PT_POSITION, "Position", FF_TYPE_STANDARD );
	SetParamInfof( PT_SHIFT, "Geser", FF_TYPE_STANDARD );
	SetParamInfof( PT_SOFTNESS, "Softness", FF_TYPE_STANDARD );
	SetParamInfof( PT_HT_AMOUNT, "Halftone", FF_TYPE_STANDARD );
	SetParamInfof( PT_HT_SIZE, "Dot Size", FF_TYPE_STANDARD );
	SetParamInfof( PT_HT_ANGLE, "Dot Angle", FF_TYPE_STANDARD );

	FFGLLog::LogToHost( "Created Duo Color Halftone" );
}

FFResult FFGLDuoColor::InitGL( const FFGLViewportStruct* vp )
{
	if( !shader.Compile( vertexShaderCode, fragmentShaderCode ) )
	{
		DeInitGL();
		return FF_FAIL;
	}
	if( !quad.Initialise() )
	{
		DeInitGL();
		return FF_FAIL;
	}

	ScopedShaderBinding binding( shader.GetGLID() );
	loc1     = shader.FindUniform( "Color1" );
	locShift = shader.FindUniform( "Shift" );
	loc3     = shader.FindUniform( "Color3" );
	loc4     = shader.FindUniform( "Color4" );
	locCount = shader.FindUniform( "ColorCount" );
	loc2     = shader.FindUniform( "Color2" );
	locMode  = shader.FindUniform( "Mode" );
	locPos   = shader.FindUniform( "Position" );
	locSoft  = shader.FindUniform( "Softness" );
	locHT    = shader.FindUniform( "HalftoneAmount" );
	locDot   = shader.FindUniform( "DotSize" );
	locAngle = shader.FindUniform( "Angle" );
	locRes   = shader.FindUniform( "Resolution" );

	return CFFGLPlugin::InitGL( vp );
}

FFResult FFGLDuoColor::ProcessOpenGL( ProcessOpenGLStruct* pGL )
{
	ScopedShaderBinding binding( shader.GetGLID() );

	glUniform4f( loc1, c1.r, c1.g, c1.b, c1.a );
	glUniform4f( loc2, c2.r, c2.g, c2.b, c2.a );
	glUniform4f( loc3, c3.r, c3.g, c3.b, c3.a );
	glUniform4f( loc4, c4.r, c4.g, c4.b, c4.a );
	glUniform1i( locCount, 2 + (int)floorf( colorCount + 0.5f ) );
	glUniform1i( locMode, (int)floorf( mode + 0.5f ) );
	glUniform1f( locPos, position );
	glUniform1f( locShift, shift );
	glUniform1f( locSoft, softness );
	glUniform1f( locHT, halftoneAmount );
	// Dot Size 0..1 -> 0.5%..15% dari tinggi layar
	glUniform1f( locDot, 0.005f + dotSize * 0.145f );
	glUniform1f( locAngle, angle );
	glUniform2f( locRes, (float)currentViewport.width, (float)currentViewport.height );

	quad.Draw();
	return FF_SUCCESS;
}

FFResult FFGLDuoColor::DeInitGL()
{
	shader.FreeGLResources();
	quad.Release();
	locShift = loc1 = loc2 = loc3 = loc4 = locCount = locMode = locPos = locSoft = locHT = locDot = locAngle = locRes = -1;
	return FF_SUCCESS;
}

FFResult FFGLDuoColor::SetFloatParameter( unsigned int i, float v )
{
	switch( i )
	{
	case PT_R1: c1.r = v; break;
	case PT_G1: c1.g = v; break;
	case PT_B1: c1.b = v; break;
	case PT_A1: c1.a = v; break;
	case PT_R2: c2.r = v; break;
	case PT_G2: c2.g = v; break;
	case PT_B2: c2.b = v; break;
	case PT_A2: c2.a = v; break;
	case PT_R3: c3.r = v; break;
	case PT_G3: c3.g = v; break;
	case PT_B3: c3.b = v; break;
	case PT_A3: c3.a = v; break;
	case PT_R4: c4.r = v; break;
	case PT_G4: c4.g = v; break;
	case PT_B4: c4.b = v; break;
	case PT_A4: c4.a = v; break;
	case PT_COUNT: colorCount = v; break;
	case PT_MODE: mode = v; break;
	case PT_POSITION: position = v; break;
	case PT_SHIFT: shift = v; break;
	case PT_SOFTNESS: softness = v; break;
	case PT_HT_AMOUNT: halftoneAmount = v; break;
	case PT_HT_SIZE: dotSize = v; break;
	case PT_HT_ANGLE: angle = v; break;
	default: return FF_FAIL;
	}
	return FF_SUCCESS;
}

float FFGLDuoColor::GetFloatParameter( unsigned int i )
{
	switch( i )
	{
	case PT_R1: return c1.r;
	case PT_G1: return c1.g;
	case PT_B1: return c1.b;
	case PT_A1: return c1.a;
	case PT_R2: return c2.r;
	case PT_G2: return c2.g;
	case PT_B2: return c2.b;
	case PT_A2: return c2.a;
	case PT_R3: return c3.r;
	case PT_G3: return c3.g;
	case PT_B3: return c3.b;
	case PT_A3: return c3.a;
	case PT_R4: return c4.r;
	case PT_G4: return c4.g;
	case PT_B4: return c4.b;
	case PT_A4: return c4.a;
	case PT_COUNT: return colorCount;
	case PT_MODE: return mode;
	case PT_POSITION: return position;
	case PT_SHIFT: return shift;
	case PT_SOFTNESS: return softness;
	case PT_HT_AMOUNT: return halftoneAmount;
	case PT_HT_SIZE: return dotSize;
	case PT_HT_ANGLE: return angle;
	}
	return 0.0f;
}
