import base;

export struct Filter : IFilter {

	float4 shade(float f) {
		return float4(f, f, f, 1.0);
	}
	
};