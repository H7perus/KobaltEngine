#pragma once

#include <compare>
#include <concepts>
#include <cstdint>

#include <chrono>

#include "BasicTypeAliases.h"

//Durations can be timestamps, but also be used as intervals and such.
//Signed, so they can also express relative times (negative = before/behind).
namespace KE
{
	struct Duration
	{
		i64 nanos = 0;

		Duration() {};

		template<std::integral T>
		Duration(T durr)
		{
			nanos = static_cast<i64>(durr);
		}

		template<class Rep, class Period>
		Duration(std::chrono::duration<Rep, Period> duration)
		{
			nanos = std::chrono::round<std::chrono::nanoseconds>(duration).count();
		}

		Duration operator+(const Duration& other) const {
			return Duration{ nanos + other.nanos };
		}


		Duration operator-(const Duration& other) const {
			return Duration{ nanos - other.nanos };
		}

		Duration operator/(const float divisor) const
		{
			return Duration{i64(nanos / divisor)};
		}

		Duration& operator+=(const Duration& other)
		{
			nanos += other.nanos;
			return *this;
		}
		Duration& operator-=(const Duration& other)
		{
			nanos -= other.nanos;
			return *this;
		}

		auto operator<=>(const Duration& other) const {
			return nanos <=> other.nanos;
		}

		bool operator==(const Duration& other) const = default;

		template<std::integral T>
		operator T() const {
			return static_cast<T>(nanos);
		}

		template<std::floating_point T>
		operator T() const
		{
			return static_cast<T>(static_cast<f64>(nanos) / 1e9);
		}

		f32 fmsecs() const
		{
			return static_cast<f32>(static_cast<f64>(nanos) / 1e6);
		}
	};
}
