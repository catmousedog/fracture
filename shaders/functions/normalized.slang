import base;

export struct Function : IFunction {

	float apply(Orbit o, int maxIter) {
		if (o.iter >= maxIter) return 1.0;     // converged
		float r2 = float(dot(o.z, o.z));                // |z|^2, log is 32-bit only
		float nu = o.iter + 1.0 - log2(0.5 * log(r2));  // log|z| = 0.5 * log|z|^2
		return nu / maxIter;                   // same scale as Iterative
	}

}