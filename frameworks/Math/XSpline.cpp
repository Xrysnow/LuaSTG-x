#include "XSpline.h"
#include <cmath>

using namespace cc;
using namespace xmath;
using namespace xmath::spline;

//13 *op, 11 +op, slower
/*float spline::Cardinal(float t, float p1, float p2, float p3, float p4, float alpha)
{
	const auto t2 = t * t;
	const auto t3 = t2 * t;
	const auto m0 = alpha * (p3 - p1);
	const auto m1 = alpha * (p4 - p2);
	return ((2 * t3 - 3 * t2 + 1)*p2) +
		((t3 - 2 * t2 + t)*m0) +
		(t3 - t2)*m1 +
		((-2 * t3 + 3 * t2)*p3);
}*/

//9 *op, 11 +op

float spline::Cardinal(float t, float p1, float p2, float p3, float p4, float alpha)
{
	const auto t2 = t * t;
	const auto t3 = t2 * t;
	const auto m0 = alpha * (p3 - p1);
	const auto m0_add_m1 = m0 + alpha * (p4 - p2);
	const auto c2 = 3 * (p3 - p2) - m0_add_m1 - m0;
	const auto c3 = -2 * (p3 - p2) + m0_add_m1;
	return c3 * t3 + c2 * t2 + m0 * t + p2;
}

float spline::CatmullRom(float t, float p1, float p2, float p3, float p4)
{
	return Cardinal(t, p1, p2, p3, p4, .5f);
}

Vec2 spline::CentripetalCatmullRom(float t, const Vec2& p1, const Vec2& p2, const Vec2& p3, const Vec2& p4)
{
	if (t == 1.f) return p3;
	if (t == 0.f || p2 == p3) return p2;

	const auto dx = double(p3.x) - p2.x;
	const auto dy = double(p3.y) - p2.y;
	const auto length = std::hypot(dx, dy);
	const auto step = std::sqrt(length);

	// Hermite tangent minus the central chord. Use local knot intervals so a
	// short chord cannot disappear when added to a much larger knot value.
	struct Offset { double x, y; };
	const auto tangentOffset = [=](const Vec2& a, const Vec2& b) -> Offset {
		const auto x = double(b.x) - a.x;
		const auto y = double(b.y) - a.y;
		const auto neighbor = std::hypot(x, y);
		if (neighbor == 0.) return {}; // Reflected control gives the chord tangent.
		const auto outerStep = std::sqrt(neighbor);
		const auto outerWeight = outerStep / (outerStep + step);
		const auto innerWeight = step / (outerStep + step);
		return {outerWeight * length * (x / neighbor) - innerWeight * dx,
			outerWeight * length * (y / neighbor) - innerWeight * dy};
	};

	const auto left = tangentOffset(p1, p2);
	const auto right = tangentOffset(p3, p4);
	const auto u = 1. - t;
	return {
		float(u * p2.x + double(t) * p3.x + u * t * (u * left.x - t * right.x)),
		float(u * p2.y + double(t) * p3.y + u * t * (u * left.y - t * right.y))};
}
