#pragma once
#include <FFGLSDK.h>

// Duo Color Halftone: satu plugin source untuk Resolume.
// 2 warna (split kiri/kanan, split atas/bawah, atau gradient) + efek halftone opsional.
class FFGLDuoColor : public CFFGLPlugin
{
public:
	FFGLDuoColor();

	FFResult InitGL( const FFGLViewportStruct* vp ) override;
	FFResult ProcessOpenGL( ProcessOpenGLStruct* pGL ) override;
	FFResult DeInitGL() override;

	FFResult SetFloatParameter( unsigned int dwIndex, float value ) override;
	float GetFloatParameter( unsigned int index ) override;

private:
	struct RGBA
	{
		float r, g, b, a;
	};
	RGBA c1;
	RGBA c2;
	RGBA c3;
	RGBA c4;
	float colorCount;
	float mode;
	float position;
	float shift;
	float softness;
	float halftoneAmount;
	float dotSize;
	float angle;

	ffglex::FFGLShader shader;
	ffglex::FFGLScreenQuad quad;

	GLint locShift, loc3, loc4, locCount, loc1, loc2, locMode, locPos, locSoft, locHT, locDot, locAngle, locRes;
};
