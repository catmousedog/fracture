import base;

/* ======================== INPUT ======================= */
[[vk::push_constant]]
FractalPushConstants pc;

[[vk::binding(0, 0)]]
RWTexture2D<float4> outputImage;

[[vk::binding(1, 0)]]
ConstantBuffer<Flavours> flavours;

struct FractalPushConstants {
	Real2 center; // point in complex plane the view is centered on
    Real zoom;    // scale factor
    float maxIter;  // iterations before convergence
};

// UBO
struct Flavours { Fractal fractal; Function function; Filter filter; };

extern struct Fractal : IFractal;
extern struct Function : IFunction;
extern struct Filter : IFilter;

/* ======================= COMPUTE ====================== */
[shader("compute")] [numthreads(16, 16, 1)]
void compMain(uint3 id : SV_DispatchThreadID)
{
	uint width, height;
    outputImage.GetDimensions(width, height);
    if (id.x >= width || id.y >= height) return;

	// sub-image coordinates -> (x, y) = ([-aspect, aspect], [-1, 1])
    float2 uv = (float2(id.xy) + 0.5) / float2(width, height) * 2.0 - 1.0;
    uv.x *= float(width) / float(height);
	Real2 c = pc.center + Real2(uv) * pc.zoom;

	Orbit o = flavours.fractal.iterate(c, pc.maxIter);
	float f = flavours.function.apply(o, pc.maxIter);
	outputImage[id.xy] = flavours.filter.shade(f);
}