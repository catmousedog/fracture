import base;

export struct Fractal : IFractal {
	
	Orbit iterate(real2 c, int maxIter) {
		real2 z = c; int i;
		for (i = 0; i < maxIter; i++) {
			real x2 = z.x*z.x;
			real y2 = z.y*z.y;
			z = real2(x2 - y2, 2.0*z.x*z.y) + c; // z = z^2 + c
			if (x2 + y2 > bailout) break;
		}
		Orbit o; o.iter = i; o.z = z; return o;
	}
};