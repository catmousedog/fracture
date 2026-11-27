import base;

export struct Function : IFunction {
	
	float apply(Orbit o, int maxIter) {
		return (float) o.iter / (float)maxIter;
	}
	
};
