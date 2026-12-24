#pragma once
#include <array>
#include <initializer_list>
#include "XComplex.h"

namespace xmath
{
	namespace equation
	{
		enum class LinearStatus
		{
			Unique, InfiniteSolutions, NoSolution, IllConditioned, InvalidInput, NumericalFailure
		};

		// Solve a1*x + b1*y = c1, a2*x + b2*y = c2 for finite coefficients.
		// Only Unique writes {x, y}. IllConditioned means the scaled pivots
		// are too disparate to trust a unique solution in double precision.
		[[nodiscard]] LinearStatus SolveLinear2x2(
			double a1, double b1, double c1,
			double a2, double b2, double c2, std::array<double, 2>& solution);

		// Legacy spelling. Returns two quiet NaNs for any status other than Unique.
		std::array<double, 2> SolveLiner(
			double a1, double b1, double c1,
			double a2, double b2, double c2);

		enum class PolynomialStatus
		{
			Solved, NoRoots, AllNumbers, InvalidInput, NumericalFailure
		};

		struct PolynomialResult
		{
			PolynomialStatus status = PolynomialStatus::InvalidInput;
			int degree = -1; // Undefined for the zero polynomial and invalid input.
			int count = 0; // Only roots[0..count) are valid, including multiplicities.
			std::array<Complex, 4> roots{};
		};

		// One to five finite coefficients in descending order. Strip exact leading
		// zeros only. A nonzero constant has no roots, zero admits all numbers.
		[[nodiscard]] PolynomialResult SolvePolynomial(std::initializer_list<double> coefficients);

		// Fixed-size solvers require finite coefficients. Invalid inputs return
		// an array of NaNs. Use SolvePolynomial for automatic degree reduction.
		// solve: a x^2 + b x + c = 0, a and b cannot both be zero.
		// a == 0, b != 0 repeats the linear root for compatibility.
		std::array<Complex, 2> SolveQuadratic(double a, double b, double c);
		// solve: a x^3 + b x^2 + c x + d = 0, a != 0, scaled Shengjin method
		std::array<Complex, 3> SolveCubic(double a, double b, double c, double d);
		// Alternative scaled Cardano / trigonometric method (same preconditions).
		std::array<Complex, 3> SolveCubic2(double a, double b, double c, double d);
		// solve: a x^4 + b x^3 + c x^2 + d x + e = 0, a != 0, scaled Ferrari method
		// Precision limit: when root magnitudes differ greatly (e.g. x^4 + 399980x^3 + 20x - 1),
		// cancellation can corrupt small roots or give real roots spurious imaginary parts.
		// Scaling alone cannot guarantee relative accuracy. Check residuals before using these roots.
		std::array<Complex, 4> SolveQuartic(double a, double b, double c, double d, double e);
	}
}
