// REAL is set by the host via SessionDesc::preprocessorMacros ("float" or "double").
#ifndef REAL
#define REAL float
#endif
typealias Real  = REAL;
typealias Real2 = vector<Real, 2>;

struct Orbit {
	int iter;    // iterations to escape
	Real2 z;     // z after escape
}

static const Real bailout = 65536;

interface IFractal {
	Orbit iterate(Real2 c, int maxIter);
}

interface IFunction {
	float apply(Orbit o, int maxIter);
}

interface IFilter {
	float4 shade(float iter);
}
