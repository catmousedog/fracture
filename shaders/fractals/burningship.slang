import base;

export struct Fractal : IFractal {

    Orbit iterate(real2 c, int maxIter) {
        real2 z = c; int i;
        for (i = 0; i < maxIter; i++) {
            real x2 = z.x*z.x;
            real y2 = z.y*z.y;
            if (x2 + y2 > bailout) break;
            z = real2(x2 - y2, 2.0*abs(z.x*z.y)) + c; // z = (|Re z| + i|Im z|)^2 + c
        }
        Orbit o; o.iter = i; o.z = z; return o;
    }
};
