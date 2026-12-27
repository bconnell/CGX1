// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Brandon Connell
#include "cgx1_test_check.h"
#include "model.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

template<class Exception, class Function>
bool Rejects(Function&& fn)
{
    try { (void)fn(); }
    catch (const Exception&) { return true; }
    return false;
}

void TestInvalidAndExtremeInputs()
{
    using namespace cgx1;
    const auto maxInt = std::numeric_limits<int>::max();
    const auto max = std::numeric_limits<double>::max();
    const auto tiny = std::numeric_limits<double>::min();
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();

    for (const auto count : {TotalRasterPartitions, TotalRopLanes})
    {
        CGX1_TEST_CHECK(count(maxInt, 1) == maxInt);
        CGX1_TEST_CHECK(count(1, maxInt) == maxInt);
        CGX1_TEST_CHECK(count(maxInt, 0) == 0);
        CGX1_TEST_CHECK(count(0, maxInt) == 0);
        CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return count(maxInt, 2); }));
        CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return count(2, maxInt); }));
        CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return count(50000, 50000); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return count(-1, 1); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return count(1, -1); }));
    }
    for (const auto value : {-1.0, 0.0, nan, inf, -inf})
    {
        CGX1_TEST_CHECK(!FitsTargetEnvelope({value, kTargetHeightMm, kTargetThicknessMm}));
        CGX1_TEST_CHECK(!FitsTargetEnvelope({kTargetLengthMm, value, kTargetThicknessMm}));
        CGX1_TEST_CHECK(!FitsTargetEnvelope({kTargetLengthMm, kTargetHeightMm, value}));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return CoolantRiseC(360, value); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return PeakFp32PerWatt(143.36, value); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return TexturePeakGtex(100, 4, value); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return FabricReadHeadroom(value, 6.6); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return FabricReadHeadroom(7.2, value); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return Fp32PeakTflops(25600, value); }));
    }
    for (const auto value : {-1.0, nan, inf, -inf})
    {
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return CoolantRiseC(value, 1.5); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return PeakFp32PerWatt(value, 360); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] { return Fp32PeakTflops(value, 2.8); }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] {
            return EstimatedJunctionC({360, 1.5, 35, value, .04});
        }));
        CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] {
            return EstimatedJunctionC({360, 1.5, 35, .085, value});
        }));
    }
    CGX1_TEST_CHECK(Rejects<std::invalid_argument>([&] {
        return EstimatedJunctionC({360, 1.5, nan, .085, .04});
    }));
    CGX1_TEST_CHECK(EstimatedJunctionC({0, 1.5, -20, 0, 0}) == -20);
    CGX1_TEST_CHECK(CoolantRiseC(0, 1.5) == 0.0);
    CGX1_TEST_CHECK(PeakFp32PerWatt(0, 360) == 0.0);
    CGX1_TEST_CHECK(Fp32PeakTflops(0, 2.8) == 0.0);
    CGX1_TEST_CHECK(std::isfinite(Fp32PeakTflops(max, 1.0)));
    const auto extremeFlowRise = CoolantRiseC(max, max);
    CGX1_TEST_CHECK(extremeFlowRise > 0.014 && extremeFlowRise < 0.015);
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return Fp32PeakTflops(max, max); }));
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return TexturePeakGtex(100, 4, max); }));
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return FabricReadHeadroom(max, tiny); }));
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return CoolantRiseC(max, tiny); }));
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] { return PeakFp32PerWatt(max, tiny); }));
    CGX1_TEST_CHECK(Rejects<std::overflow_error>([&] {
        return EstimatedJunctionC({max, max, 35, 2, 2});
    }));
}

} // namespace

int main()
{
    using namespace cgx1;

    const CardGeometry card{167.5, 68.5, 39.5};
    CGX1_TEST_CHECK(FitsTargetEnvelope(card));
    CGX1_TEST_CHECK(!FitsTargetEnvelope(CardGeometry{167.6, 68.5, 39.5}));

    const double fp32 = Fp32PeakTflops(25600.0, 2.80);
    CGX1_TEST_CHECK(std::abs(fp32 - 143.36) < 0.001);

    const double rise = CoolantRiseC(360.0, 1.5);
    CGX1_TEST_CHECK(rise > 3.3 && rise < 3.6);

    const ThermalInputs thermal{360.0, 1.5, 35.0, 0.085, 0.040};
    const double junction = EstimatedJunctionC(thermal);
    CGX1_TEST_CHECK(junction > 81.0 && junction < 82.5);
    CGX1_TEST_CHECK(junction < 85.0);

    const double fp32PerWatt = PeakFp32PerWatt(143.36, 360.0);
    CGX1_TEST_CHECK(fp32PerWatt > 0.398 && fp32PerWatt < 0.399);

    static_assert(kSimdPartitionsPerCu * kLanesPerSimdPartition == 128);
    static_assert(kNativeWaveSize == 32);
    static_assert(kTextureBlocksPerTile * kComputeTiles == kTextureBlocksTotal);
    static_assert(kResidentHardwareQueueContexts == 64);
    static_assert(kSchedulerPriorityLevels == 8);
    static_assert(kPreferredVramPageBytes == 65536);
    static_assert(kL1SharedKbPerComputeUnit == 128);
    static_assert(kL2MbPerTile * kComputeTiles == kL2TotalMb);
    static_assert(kPackageCacheMb == 512);

    const double texturePeak = TexturePeakGtex(
        kTextureBlocksTotal,
        kBilinearSamplesPerTextureBlockPerCycle,
        kTargetPeakClockGhz);
    CGX1_TEST_CHECK(std::abs(texturePeak - 1120.0) < 0.001);

    CGX1_TEST_CHECK(TotalRasterPartitions(kComputeTiles, kRasterPartitionsPerTile) == 16);
    CGX1_TEST_CHECK(TotalRopLanes(kComputeTiles, kRopLanesPerTile) == 256);

    const double fabricHeadroom = FabricReadHeadroom(kFabricAggregateReadTbps, kTargetMemoryTbps);
    CGX1_TEST_CHECK(fabricHeadroom > 1.09 && fabricHeadroom < 1.10);

    bool rejectedZeroFlow = false;
    try
    {
        (void)CoolantRiseC(360.0, 0.0);
    }
    catch (const std::invalid_argument&)
    {
        rejectedZeroFlow = true;
    }
    CGX1_TEST_CHECK(rejectedZeroFlow);

    bool rejectedZeroPower = false;
    try
    {
        (void)PeakFp32PerWatt(143.36, 0.0);
    }
    catch (const std::invalid_argument&)
    {
        rejectedZeroPower = true;
    }
    CGX1_TEST_CHECK(rejectedZeroPower);

    TestInvalidAndExtremeInputs();
    std::cout << "CGX 1 analytical model checks passed.\n";
    return 0;
}
