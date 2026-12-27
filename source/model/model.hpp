// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Brandon Connell
#pragma once

#include <cmath>
#include <limits>
#include <stdexcept>

namespace cgx1 {

struct CardGeometry
{
    double lengthMm;
    double heightMm;
    double thicknessMm;
};

struct ThermalInputs
{
    double powerWatts;
    double coolantLitersPerMinute;
    double ambientC;
    double junctionToCoolantCPerW;
    double radiatorToAmbientCPerW;
};

inline constexpr double kTargetLengthMm = 167.5;
inline constexpr double kTargetHeightMm = 68.5;
inline constexpr double kTargetThicknessMm = 39.5;
inline constexpr double kTargetFp32Lanes = 25600.0;
inline constexpr double kTargetPeakClockGhz = 2.80;
inline constexpr double kTargetPeakFp32Tflops = 143.36;
inline constexpr double kTargetMemoryTbps = 6.6;
inline constexpr double kTargetBoardPowerWatts = 360.0;
inline constexpr double kTargetVramGb = 72.0;

inline constexpr int kComputeTiles = 4;
inline constexpr int kSimdPartitionsPerCu = 4;
inline constexpr int kLanesPerSimdPartition = 32;
inline constexpr int kNativeWaveSize = 32;
inline constexpr int kTextureBlocksPerTile = 25;
inline constexpr int kTextureBlocksTotal = 100;
inline constexpr int kBilinearSamplesPerTextureBlockPerCycle = 4;
inline constexpr int kRasterPartitionsPerTile = 4;
inline constexpr int kRopLanesPerTile = 64;
inline constexpr double kFabricAggregateReadTbps = 7.2;
inline constexpr int kResidentHardwareQueueContexts = 64;
inline constexpr int kSchedulerPriorityLevels = 8;
inline constexpr int kPreferredVramPageBytes = 65536;
inline constexpr int kL1SharedKbPerComputeUnit = 128;
inline constexpr int kL2MbPerTile = 16;
inline constexpr int kL2TotalMb = 64;
inline constexpr int kPackageCacheMb = 512;

namespace detail {

inline bool NonnegativeFinite(double value)
{
    return std::isfinite(value) && value >= 0.0;
}

inline bool PositiveFinite(double value)
{
    return std::isfinite(value) && value > 0.0;
}

inline double CheckedResult(double value)
{
    if (!std::isfinite(value))
        throw std::overflow_error("analytical model result exceeds finite range");
    return value;
}

inline int CheckedCountProduct(int tiles, int perTile)
{
    if (tiles < 0 || perTile < 0)
        throw std::invalid_argument("hardware counts must not be negative");
    if (perTile != 0 && tiles > std::numeric_limits<int>::max() / perTile)
        throw std::overflow_error("hardware count exceeds int range");
    return tiles * perTile;
}

} // namespace detail

inline double Fp32PeakTflops(double lanes, double clockGhz)
{
    if (!detail::NonnegativeFinite(lanes) || !detail::PositiveFinite(clockGhz))
        throw std::invalid_argument("lane count must be nonnegative and clock must be positive and finite");
    // Scale the larger factor before multiplying to avoid intermediate
    // overflow when the final TFLOPS value remains representable.
    return detail::CheckedResult(lanes >= clockGhz
        ? (lanes / 500.0) * clockGhz : lanes * (clockGhz / 500.0));
}

inline double TexturePeakGtex(int blocks, int samplesPerBlockPerCycle, double clockGhz)
{
    if (blocks <= 0 || samplesPerBlockPerCycle <= 0 || !detail::PositiveFinite(clockGhz))
        throw std::invalid_argument("texture throughput inputs must be positive and finite");
    return detail::CheckedResult(static_cast<double>(blocks)
        * static_cast<double>(samplesPerBlockPerCycle) * clockGhz);
}

inline double FabricReadHeadroom(double fabricTbps, double memoryTbps)
{
    if (!detail::PositiveFinite(fabricTbps) || !detail::PositiveFinite(memoryTbps))
        throw std::invalid_argument("bandwidth inputs must be positive and finite");
    return detail::CheckedResult(fabricTbps / memoryTbps);
}

inline int TotalRasterPartitions(int tiles, int perTile)
{
    return detail::CheckedCountProduct(tiles, perTile);
}

inline int TotalRopLanes(int tiles, int perTile)
{
    return detail::CheckedCountProduct(tiles, perTile);
}

inline double CoolantRiseC(double watts, double litersPerMinute)
{
    constexpr double densityKgPerLiter = 0.997;
    constexpr double waterHeatCapacityJPerKgK = 4186.0;
    constexpr double conversion = densityKgPerLiter * waterHeatCapacityJPerKgK / 60.0;
    if (!detail::NonnegativeFinite(watts) || !detail::PositiveFinite(litersPerMinute))
        throw std::invalid_argument("power must be nonnegative and coolant flow positive and finite");
    // For enormous but finite flow, divide in two stages rather than
    // overflowing the denominator and falsely returning zero.
    const double rise = litersPerMinute > std::numeric_limits<double>::max() / conversion
        ? (watts / litersPerMinute) / conversion
        : watts / (litersPerMinute * conversion);
    return detail::CheckedResult(rise);
}

inline double EstimatedJunctionC(const ThermalInputs& input)
{
    if (!std::isfinite(input.ambientC)
        || !detail::NonnegativeFinite(input.junctionToCoolantCPerW)
        || !detail::NonnegativeFinite(input.radiatorToAmbientCPerW))
        throw std::invalid_argument("temperature must be finite and thermal resistance nonnegative and finite");
    const double coolantRise = CoolantRiseC(input.powerWatts, input.coolantLitersPerMinute);
    return detail::CheckedResult(input.ambientC
        + input.powerWatts * input.radiatorToAmbientCPerW
        + coolantRise * 0.5
        + input.powerWatts * input.junctionToCoolantCPerW);
}

inline bool FitsTargetEnvelope(const CardGeometry& geometry)
{
    return detail::PositiveFinite(geometry.lengthMm) && geometry.lengthMm <= kTargetLengthMm
        && detail::PositiveFinite(geometry.heightMm) && geometry.heightMm <= kTargetHeightMm
        && detail::PositiveFinite(geometry.thicknessMm) && geometry.thicknessMm <= kTargetThicknessMm;
}

inline double PeakFp32PerWatt(double tflops, double watts)
{
    if (!detail::NonnegativeFinite(tflops) || !detail::PositiveFinite(watts))
        throw std::invalid_argument("throughput must be nonnegative and power positive and finite");
    return detail::CheckedResult(tflops / watts);
}

} // namespace cgx1
