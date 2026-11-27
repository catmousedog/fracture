import base;

export struct Fractal : IFractal {

    Real2 c = Real2(-0.8, 0.156);

    Orbit iterate(Real2 z0, int maxIter) {
        Real2 z = z0;  int i;
        for (i = 0; i < maxIter; i++) {
            z = Real2(z.x*z.x - z.y*z.y, 2.0*z.x*z.y) + c; // z = z^2 + c
            if (dot(z, z) > bailout) break;
        }
        Orbit o; o.iter = i; o.z = z; return o;
    }
};