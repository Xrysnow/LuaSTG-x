#include "XEquation.h"
#include "XConstant.h"
#include <algorithm>
#include <cmath>
#include <limits>

using namespace xmath;
using xmath::Complex;

namespace
{
	template<size_t N>
	int ScalePolynomial(std::array<double, N>& c)
	{
		int leadingExponent;
		const auto leading = std::frexp(c[0], &leadingExponent);
		int exponent = std::numeric_limits<int>::min();
		for (size_t i = 1; i < N; ++i)
		{
			if (c[i] == 0.0)continue;
			int e;
			std::frexp(c[i], &e);
			const auto difference = e - leadingExponent;
			const auto degree = static_cast<int>(i);
			const auto candidate = difference >= 0 ?
				(difference + degree - 1) / degree : difference / degree;
			exponent = std::max(exponent, candidate);
		}
		if (exponent == std::numeric_limits<int>::min())exponent = 0;
		for (size_t i = 1; i < N; ++i)
		{
			int e;
			const auto mantissa = std::frexp(c[i], &e);
			c[i] = std::scalbn(mantissa / leading,
				e - leadingExponent - static_cast<int>(i) * exponent);
		}
		c[0] = 1.0;
		return exponent;
	}

	template<size_t N>
	std::array<Complex, N> UnscaleRoots(std::array<Complex, N> roots, int exponent)
	{
		for (auto& root : roots)
			root = Complex(std::scalbn(root.real(), exponent), std::scalbn(root.imag(), exponent));
		return roots;
	}

	double DifferenceOfProducts(double a, double b, double c, double d)
	{
		const auto cd = c * d;
		return std::fma(a, b, -cd) - std::fma(c, d, -cd);
	}

	bool Finite(std::initializer_list<double> values)
	{
		return std::all_of(values.begin(), values.end(), [](double v) { return std::isfinite(v); });
	}

	template<size_t N>
	std::array<Complex, N> InvalidRoots()
	{
		std::array<Complex, N> roots;
		const auto nan = std::numeric_limits<double>::quiet_NaN();
		roots.fill(Complex(nan, nan));
		return roots;
	}

	// Compare a*b and c*d without overflowing or losing a tiny nonzero minor.
	bool EqualProducts(double a, double b, double c, double d)
	{
		const bool lhsZero = a == 0.0 || b == 0.0, rhsZero = c == 0.0 || d == 0.0;
		if (lhsZero || rhsZero)return lhsZero && rhsZero;
		int ae, be, ce, de;
		a = std::frexp(a, &ae);
		b = std::frexp(b, &be);
		c = std::frexp(c, &ce);
		d = std::frexp(d, &de);
		const int shift = ae + be - ce - de;
		// Each nonzero mantissa product has magnitude in [1/4, 1).
		return std::abs(shift) <= 1 && DifferenceOfProducts(std::scalbn(a, shift), b, c, d) == 0.0;
	}

	// Evaluate P(z) / sum |a_i z^i| with Horner's rule, reversing the
	// polynomial for large roots so that powers of z cannot overflow.
	bool SmallResidual(const double* p, int degree, Complex z)
	{
		if (!Finite({ z.real(),z.imag() }))return false;
		if (z == complex_zero)return p[degree] == 0.0;
		const bool reverse = std::abs(z) > 1.0;
		if (reverse)z = 1.0 / z;
		const auto magnitude = std::abs(z);
		double largest = 0.0;
		for (int i = 0; i <= degree; ++i)
			largest = std::max(largest, std::abs(p[i]));
		// Lift subnormal coefficients before forming the residual tolerance.
		const int shift = largest < 1.0 ? -std::ilogb(largest) :
			(largest > std::numeric_limits<double>::max() / 8 ? -3 : 0);
		Complex value{};
		double bound = 0.0;
		for (int i = 0; i <= degree; ++i)
		{
			const auto term = std::scalbn(p[reverse ? degree - i : i], shift);
			value = value * z + term;
			bound = bound * magnitude + std::abs(term);
		}
		return bound > 0.0 && std::abs(value) <= std::sqrt(std::numeric_limits<double>::epsilon()) * bound;
	}
}

equation::LinearStatus equation::SolveLinear2x2(double a1, double b1, double c1,
	double a2, double b2, double c2, std::array<double, 2>& solution)
{
	if (!Finite({ a1,b1,c1,a2,b2,c2 }))return LinearStatus::InvalidInput;
	const auto scale1 = std::max(std::abs(a1), std::abs(b1));
	const auto scale2 = std::max(std::abs(a2), std::abs(b2));
	if (scale1 == 0.0 || scale2 == 0.0)
	{
		if ((scale1 == 0.0 && c1 != 0.0) || (scale2 == 0.0 && c2 != 0.0))
			return LinearStatus::NoSolution;
		return LinearStatus::InfiniteSolutions;
	}

	// Normalize each row by a power of two. Pivot on the largest scaled
	// coefficient, so neither elimination nor back substitution starts small.
	const int e1 = std::ilogb(scale1), e2 = std::ilogb(scale2);
	auto a = std::scalbn(a1, -e1), b = std::scalbn(b1, -e1);
	auto d = std::scalbn(a2, -e2), e = std::scalbn(b2, -e2);
	const bool lostCoefficient = std::scalbn(a, e1) != a1 || std::scalbn(b, e1) != b1 ||
		std::scalbn(d, e2) != a2 || std::scalbn(e, e2) != b2;
	const bool swapXY = std::max(std::abs(b), std::abs(e)) > std::max(std::abs(a), std::abs(d));
	if (swapXY)
	{
		std::swap(a, b);
		std::swap(d, e);
	}
	const bool swapRows = std::abs(d) > std::abs(a);
	if (swapRows)
	{
		std::swap(a, d);
		std::swap(b, e);
	}
	// Eliminate without rounding the multiplier d/a before the subtraction.
	const auto determinant = DifferenceOfProducts(a, e, d, b);
	const auto pivot = determinant / a;
	if (std::abs(pivot) <= 32 * std::numeric_limits<double>::epsilon() * std::abs(a))
	{
		// A small pivot alone cannot distinguish dependence from ill-conditioning.
		if (!EqualProducts(a1, b2, a2, b1))return LinearStatus::IllConditioned;
		return EqualProducts(a1, c2, a2, c1) && EqualProducts(b1, c2, b2, c1) ?
			LinearStatus::InfiniteSolutions : LinearStatus::NoSolution;
	}

	// Leave headroom for subtraction even when the solution approaches DBL_MAX.
	constexpr int limit = std::numeric_limits<double>::max_exponent - 4;
	const int shift = std::max({ 0, c1 == 0.0 ? 0 : std::ilogb(c1) - e1 - limit,
		c2 == 0.0 ? 0 : std::ilogb(c2) - e2 - limit });
	auto u = std::scalbn(c1, -e1 - shift), v = std::scalbn(c2, -e2 - shift);
	if (lostCoefficient || std::scalbn(u, e1 + shift) != c1 || std::scalbn(v, e2 + shift) != c2)
		return LinearStatus::NumericalFailure;
	if (swapRows)std::swap(u, v);
	auto y = DifferenceOfProducts(a, v, d, u) / determinant;
	auto x = std::fma(-b, y, u) / a;
	x = std::scalbn(x, shift);
	y = std::scalbn(y, shift);
	if (!std::isfinite(x) || !std::isfinite(y))return LinearStatus::NumericalFailure;
	if (swapXY)std::swap(x, y);
	if ((x == 0.0 && !EqualProducts(c1, b2, c2, b1)) ||
		(y == 0.0 && !EqualProducts(a1, c2, a2, c1)))
		return LinearStatus::NumericalFailure;
	solution = { x,y };
	return LinearStatus::Unique;
}

std::array<double, 2> equation::SolveLiner(double a1, double b1, double c1, double a2, double b2, double c2)
{
	std::array<double, 2> result;
	if (SolveLinear2x2(a1, b1, c1, a2, b2, c2, result) != LinearStatus::Unique)
		result.fill(std::numeric_limits<double>::quiet_NaN());
	return result;
}

equation::PolynomialResult equation::SolvePolynomial(std::initializer_list<double> coefficients)
{
	if (coefficients.size() == 0 || coefficients.size() > 5 || !Finite(coefficients))return {};
	const auto p = std::find_if(coefficients.begin(), coefficients.end(), [](double x) { return x != 0.0; });
	if (p == coefficients.end())return { PolynomialStatus::AllNumbers };
	const int degree = static_cast<int>(coefficients.end() - p) - 1;
	if (degree == 0)return { PolynomialStatus::NoRoots,0 };

	PolynomialResult result{ PolynomialStatus::Solved,degree,degree };
	// Factor out exact zero roots first. Otherwise a spurious zero could
	// satisfy the full polynomial and conceal a missing nonzero root.
	int remaining = degree;
	while (remaining > 0 && p[remaining] == 0.0)--remaining;
	if (remaining == 0)return result;
	const auto copy = [&](const auto& roots) {
		std::copy(roots.begin(), roots.end(), result.roots.begin());
	};
	switch (remaining)
	{
	case 1: result.roots[0] = -p[1] / p[0]; break;
	case 2: copy(SolveQuadratic(p[0], p[1], p[2])); break;
	case 3: copy(SolveCubic(p[0], p[1], p[2], p[3])); break;
	case 4: copy(SolveQuartic(p[0], p[1], p[2], p[3], p[4])); break;
	}

	const auto valid = [&]() {
		return std::all_of(result.roots.begin(), result.roots.begin() + remaining,
			[&](Complex z) { return SmallResidual(p, remaining, z); });
	};
	if (valid())return result;

	// A tiny but nonzero cubic leading coefficient can separate one real root
	// from the other two. Divide out (1 - x/r) from the constant end to avoid
	// cancelling the leading terms. Check all three roots again.
	if (remaining == 3)
	{
		const auto root = *std::max_element(result.roots.begin(), result.roots.begin() + remaining,
			[](Complex a, Complex b) { return std::abs(a) < std::abs(b); });
		const auto r = root.real();
		const auto a = -p[0] * r;
		if (root.imag() == 0.0 && std::abs(r) > 1.0 && a != 0.0 && SmallResidual(p, remaining, root))
		{
			copy(SolveQuadratic(a, p[2] + p[3] / r, p[3]));
			result.roots[2] = r;
			if (valid())return result;
		}
	}
	return { PolynomialStatus::NumericalFailure,degree };
}

std::array<Complex, 2> equation::SolveQuadratic(double a, double b, double c)
{
	if (!Finite({ a,b,c }) || (a == 0.0 && b == 0.0))return InvalidRoots<2>();
	if (a == 0.0)
	{
		const auto x = Complex(-c / b);
		return { x,x };
	}
	else
	{
		if (c == 0.0)return { Complex(0.0),Complex(-b / a) };
		int ae, be, ce;
		const auto am = std::frexp(a, &ae);
		const auto bm = std::frexp(b, &be);
		const auto cm = std::frexp(c, &ce);
		const auto ace = ae + ce + 2;
		const auto half = ace >= 0 ? (ace + 1) / 2 : ace / 2;
		const auto exponent = b == 0.0 ? half : std::max(be, half);
		const auto bs = std::scalbn(b, -exponent);
		const auto ac = am * cm;
		const auto shift = ace - 2 * exponent;
		const auto delta = std::fma(bs, bs, -std::scalbn(ac, shift)) -
			std::scalbn(std::fma(am, cm, -ac), shift);
		if (delta >= 0.0)
		{
			const auto q = -0.5 * (bs + std::copysign(std::sqrt(delta), b));
			return { Complex(std::scalbn(q / am, exponent - ae)),
				Complex(std::scalbn(cm / q, ce - exponent)) };
		}
		const auto real = std::scalbn(-0.5 * bm / am, be - ae);
		const auto imag = std::scalbn(0.5 * std::sqrt(-delta) / am, exponent - ae);
		return { Complex(real, imag),Complex(real, -imag) };
	}
}

std::array<Complex, 3> equation::SolveCubic(double a, double b, double c, double d)
{
	if (!Finite({ a,b,c,d }) || a == 0.0)return InvalidRoots<3>();
	if (d == 0.0)
	{
		const auto roots = SolveQuadratic(a, b, c);
		return { roots[0],roots[1],Complex(0.0) };
	}
	std::array<double, 4> coefficients{ a,b,c,d };
	const auto exponent = ScalePolynomial(coefficients);
	a = 1.0; b = coefficients[1]; c = coefficients[2]; d = coefficients[3];
	const auto restore = [exponent](std::array<Complex, 3> roots) { return UnscaleRoots(roots, exponent); };
	const auto A = std::fma(b, b, -3 * c);
	const auto B = std::fma(b, c, -9 * d);
	const auto C = DifferenceOfProducts(c, c, 3 * b, d);
	const auto delta = DifferenceOfProducts(B, B, 4 * A, C);
	if (A == 0.0&&B == 0.0)
	{
		const auto r = Complex(-b / (3 * a));
		return restore({ r,r,r });
	}
	else if (delta > 0.0)
	{
		const auto tmp = std::sqrt(delta);
		const auto center = std::fma(A, b, -1.5 * B);
		const auto y1_cbrt = std::cbrt(center + std::copysign(1.5 * tmp, center));
		const auto y2_cbrt = A / y1_cbrt;
		const auto tmp2 = y1_cbrt + y2_cbrt;
		const auto a3 = a * 3;
		const auto x1 = Complex((-b - tmp2) / a3);
		const auto real = (-b + 0.5*tmp2) / a3;
		const auto img = (y1_cbrt - y2_cbrt)*sqrt3_2 / a3;
		const auto x2 = Complex(real, img);
		const auto x3 = Complex(real, -img);
		return restore({ x1,x2,x3 });
	}
	else if (delta == 0.0)
	{
		const auto K = B / A;
		return restore({ Complex(-b / a + K),Complex(-K / 2),Complex(-K / 2) });
	}
	else// if (delta < 0.0)
	{
		const auto A_sqrt = std::sqrt(A);
		const auto T = (2 * A*b - 3 * a*B) / (2 * A*A_sqrt);
		const auto theta_3 = std::acos(std::max(-1.0, std::min(1.0, T))) / 3;
		const auto tcos = std::cos(theta_3);
		const auto tsin = std::sin(theta_3);
		const auto a3 = a * 3;
		const auto x1 = (-b - 2 * A_sqrt*tcos) / a3;
		const auto x2 = (-b + A_sqrt * (tcos + tsin * sqrt3)) / a3;
		const auto x3 = (-b + A_sqrt * (tcos - tsin * sqrt3)) / a3;
		return restore({ x1,x2,x3 });
	}
}

std::array<Complex, 3> equation::SolveCubic2(double a, double b, double c, double d)
{
	if (!Finite({ a,b,c,d }) || a == 0.0)return InvalidRoots<3>();
	if (d == 0.0)
	{
		const auto roots = SolveQuadratic(a, b, c);
		return { roots[0],roots[1],Complex(0.0) };
	}
	std::array<double, 4> coefficients{ a,b,c,d };
	const auto exponent = ScalePolynomial(coefficients);
	b = coefficients[1]; c = coefficients[2]; d = coefficients[3];
	const auto restore = [exponent](std::array<Complex, 3> roots) { return UnscaleRoots(roots, exponent); };
	const auto D = std::fma(b, b, -3 * c);
	const auto R = (std::fma(b, std::fma(-2 * b, b, 9 * c), -27 * d)) / 2;
	const auto delta = DifferenceOfProducts(R, R, D * D, D);
	if (D > 0.0 && delta <= 0.0)
	{
		const auto Dsq = std::sqrt(D);
		const auto r = R / (D * Dsq);
		const auto th = std::acos(std::max(-1.0, std::min(1.0, r))) / 3;
		return restore({
			Complex((-b + 2 * Dsq * std::cos(th)) / 3),
			Complex((-b + 2 * Dsq * std::cos(th + pix2_3)) / 3),
			Complex((-b + 2 * Dsq * std::cos(th - pix2_3)) / 3) });
	}
	const auto u = std::cbrt(R + std::copysign(std::sqrt(std::max(0.0, delta)), R));
	const auto v = u == 0.0 ? 0.0 : D / u;
	const auto sum = u + v;
	const auto real = (-b - 0.5 * sum) / 3;
	const auto imag = (u - v) * sqrt3_2 / 3;
	return restore({ Complex((-b + sum) / 3),Complex(real, imag),Complex(real, -imag) });
}

std::array<Complex, 4> equation::SolveQuartic(double a, double b, double c, double d, double e)
{
	if (!Finite({ a,b,c,d,e }) || a == 0.0)return InvalidRoots<4>();
	if (e == 0.0)
	{
		const auto roots = SolveCubic(a, b, c, d);
		return { roots[0],roots[1],roots[2],Complex(0.0) };
	}
	std::array<double, 5> coefficients{ a,b,c,d,e };
	const auto exponent = ScalePolynomial(coefficients);
	a = 1.0; b = coefficients[1]; c = coefficients[2]; d = coefficients[3]; e = coefficients[4];
	const double P = (c*c + 12 * a*e - 3 * b*d) / 9;
	const auto Q = (27 * a*d*d + 2 * c*c*c + 27 * b*b*e - 72 * a*c*e - 9 * b*c*d) / 54;
	const auto D = std::sqrt(Complex(Q*Q - P*P*P, 0.f));
	Complex u;
	if (D.real() * Q > 0.f)
		u = Q + D;
	else
		u = Q - D;
	u = cbrt(u);
	const auto v = (u == complex_zero) ? complex_zero : P / u;
	double m_abs = -1.f;
	Complex m;
	const auto tmp = b * b - 8.0 / 3.0 * a*c;
	Complex tmp2;
	for (auto k = 1; k < 4; k++)
	{
		const auto t = (std::pow(complex_omiga_3, k - 1)*u + std::pow(complex_omiga_3, 4 - k)*v)*4.0*a;
		const auto mm = std::sqrt(t + tmp);
		const auto mm_abs = std::abs(mm);
		if (mm_abs > m_abs)
		{
			m_abs = mm_abs;
			m = mm;
			tmp2 = t;
		}
	}
	Complex S, T;
	if (m_abs == 0.0)
	{
		m = complex_zero;
		S = tmp;
		T = complex_zero;
	}
	else
	{
		S = tmp * 2 - tmp2;
		T = (8 * a*b*c - 16 * a*a*d - 2 * b*b*b) / m;
	}
	const auto sq1 = std::sqrt(S - T);
	const auto sq2 = std::sqrt(S + T);
	const auto b1 = -b - m;
	const auto b2 = -b + m;
	const auto a4 = a * 4;
	return UnscaleRoots<4>({
		(b1 + sq1) / a4,
		(b1 - sq1) / a4,
		(b2 + sq2) / a4,
		(b2 - sq2) / a4
	}, exponent);
}
