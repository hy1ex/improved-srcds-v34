#include "mathlib.h"
#include <stdio.h>

static int CheckProjection( const char *label, float base, float fraction, float scale, float expected )
{
	// All coordinates, including the midpoint, are exactly representable as floats.
	const float dx = scale / 512.0f;
	const float dy = scale / 256.0f;
	Vector2D a2( base, base ), b2( base + dx, base + dy );
	Vector2D p2( base + fraction * dx, base + fraction * dy ), result2;
	Vector a3( base, base, 0 ), b3( b2.x, b2.y, 0 ), p3( p2.x, p2.y, 0 ), result3;
	float t2, t3;
	CalcClosestPointOnLineSegment2D( p2, a2, b2, result2, &t2 );
	CalcClosestPointOnLineSegment( p3, a3, b3, result3, &t3 );
	if ( t2 == expected && t3 == expected )
		return 0;
	fprintf( stderr, "%s: expected %g, got 2D %g and 3D %g\n", label, expected, t2, t3 );
	return 1;
}

int main()
{
	int failures = CheckProjection( "midpoint at origin", 0, 0.5f, 1, 0.5f );
	failures += CheckProjection( "translated midpoint", 8192, 0.5f, 1, 0.5f );
	failures += CheckProjection( "past endpoint", 8192, 2, 1, 1 );
	failures += CheckProjection( "before start", 8192, -1, 1, 0 );
	failures += CheckProjection( "zero-length segment", 8192, 0, 0, 0 );
	return failures != 0;
}
