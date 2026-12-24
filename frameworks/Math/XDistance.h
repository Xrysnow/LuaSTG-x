#pragma once
#include "math/Vec2.h"
#include <cmath>
#include <limits>

namespace xmath
{
	namespace distance
	{
		inline float Point_Point_squared(const cc::Vec2& p0, const cc::Vec2& p1)
		{
			const auto dx = p0.x - p1.x;
			const auto dy = p0.y - p1.y;
			return dx * dx + dy * dy;
		}
		inline float Point_Point(const cc::Vec2& p0, const cc::Vec2& p1)
		{
			return std::hypot(p0.x - p1.x, p0.y - p1.y);
		}
		/** Signed perpendicular distance, positive to the right of the directed line.
		 * The unit direction (cos, sin) gives the unit normal (sin, -cos).
		 * Normalize before calling. Zero or non-finite directions return NaN.
		 * \param p0 the point
		 * \param p1 a point on the line
		 * \param aCos cos(line angle)
		 * \param aSin sin(line angle)
		 */
		inline float Point_Line_signed(const cc::Vec2& p0, const cc::Vec2& p1, float aCos, float aSin)
		{
			if ((aCos == 0.f && aSin == 0.f) || !std::isfinite(aCos) || !std::isfinite(aSin))
				return std::numeric_limits<float>::quiet_NaN();
			return aSin * (p0.x - p1.x) - aCos * (p0.y - p1.y);
		}
		/** Signed perpendicular distance, positive on the side pointed to by e.
		 * Normalize before calling. Zero or non-finite normals return NaN.
		 * \param p0 the point
		 * \param p1 a point on the line
		 * \param e unit normal of the line
		 */
		inline float Point_Line_signed(const cc::Vec2& p0, const cc::Vec2& p1, const cc::Vec2& e)
		{
			return Point_Line_signed(p0, p1, -e.y, e.x);
		}

		// Absolute perpendicular distance with the same unit direction requirement.
		inline float Point_Line(const cc::Vec2& p0, const cc::Vec2& p1, float aCos, float aSin)
		{
			return std::abs(Point_Line_signed(p0, p1, aCos, aSin));
		}

		// Absolute perpendicular distance with the same unit normal requirement.
		inline float Point_Line(const cc::Vec2& p0, const cc::Vec2& p1, const cc::Vec2& e)
		{
			return std::abs(Point_Line_signed(p0, p1, e));
		}

		inline float Point_Circle(const cc::Vec2& p0, const cc::Vec2& p1, float r)
		{
			if (r == 0.f)
				return Point_Point(p0, p1);
			const auto dx = p0.x - p1.x;
			const auto dy = p0.y - p1.y;
			return std::max(std::sqrt(dx*dx + dy * dy) - r, 0.f);
		}

		// Collinear half-diagonals describe a closed segment, including a single point.
		float Point_Parallelogram(const cc::Vec2& p0,
			const cc::Vec2& p1, const cc::Vec2& halfDiagA, const cc::Vec2& halfDiagB);

		inline float Point_OBB_squared(const cc::Vec2& p0,
			const cc::Vec2& p1, float halfW, float halfH, float aCos, float aSin)
		{
			if (halfW == 0.f || halfH == 0.f)
			{
				const auto d = Point_Parallelogram(p0, p1, { aCos * halfW, aSin * halfW }, { -aSin * halfH, aCos * halfH });
				return d * d;
			}
			const auto d = p0 - p1;
			const auto dw = std::max(0.f, std::abs(aCos * d.x + aSin * d.y) - halfW);
			const auto dh = std::max(0.f, std::abs(-aSin * d.x + aCos * d.y) - halfH);
			return dh * dh + dw * dw;
		}
		inline float Point_OBB(const cc::Vec2& p0,
			const cc::Vec2& p1, float halfW, float halfH, float aCos, float aSin)
		{
			if (halfW == 0.f || halfH == 0.f)
				return Point_Parallelogram(p0, p1, { aCos * halfW, aSin * halfW }, { -aSin * halfH, aCos * halfH });
			return std::sqrt(Point_OBB_squared(p0, p1, halfW, halfH, aCos, aSin));
		}
		// faster when point not in triangle
		float Point_Triangle(const cc::Vec2& p,
			const cc::Vec2& A,const cc::Vec2& B,const cc::Vec2& C);
		// faster when point in triangle
		// reference: https://www.geometrictools.com/Documentation/DistancePoint3Triangle3.pdf
		float Point_Triangle2(const cc::Vec2& p,
			const cc::Vec2& A,const cc::Vec2& B,const cc::Vec2& C);
		float Point_Diamond(const cc::Vec2& p0,
			const cc::Vec2& p1, float halfW, float halfH, float rotation);
		// high accuracy
		float Point_Ellipse(const cc::Vec2& p0,
			const cc::Vec2& p1, float a, float b, float rotation);
		// faster
		float Point_Ellipse2(const cc::Vec2& p0,
			const cc::Vec2& p1, float a, float b, float rotation);
	}
}
