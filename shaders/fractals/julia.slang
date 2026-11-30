import base;

export struct Fractal : IFractal {

    [Mouse(MouseModifier.Alt)] [Drag(0.01, DragScaling.Zoom)] real2 c = real2(-0.8, 0.156);

    Orbit iterate(real2 z0, int maxIter) {
        real2 z = z0;  int i;
        for (i = 0; i < maxIter; i++) {
            z = real2(z.x*z.x - z.y*z.y, 2.0*z.x*z.y) + c; // z = z^2 + c
            if (dot(z, z) > bailout) break;
        }
        Orbit o; o.iter = i; o.z = z; return o;
    }
};