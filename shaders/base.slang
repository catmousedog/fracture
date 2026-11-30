// REAL is set by the host via SessionDesc::preprocessorMacros ("float" or "double").
#ifndef REAL
#define REAL float
#endif
typealias real  = REAL;
typealias real2 = vector<real, 2>;

struct Orbit {
	int iter;    // iterations to escape
	real2 z;     // z after escape
}

static const real bailout = 65536;

/* ===================== INTERFACES ===================== */

interface IFractal {
	Orbit iterate(real2 c, int maxIter);
}

interface IFunction {
	float apply(Orbit o, int maxIter);
}

interface IFilter {
	float4 shade(float iter);
}

/* ==================== UI COMPONENTS =================== */

[__AttributeUsage(_AttributeTargets.Var)]
struct SliderAttribute { real min; real max; };

enum DragScaling { Fixed = 0, Zoom = 1 }
[__AttributeUsage(_AttributeTargets.Var)]
struct DragAttribute { real speed; DragScaling scale; };

enum MouseModifier { Shift = 0, Alt = 1, Ctrl = 2 }
[__AttributeUsage(_AttributeTargets.Var)]
struct MouseAttribute { MouseModifier mod; };