#pragma once
#include <cmath>
#include <cstdint>
#include <limits>

namespace XWe::World {
struct WorldScaleProfile final {
 double areaKm2=3000.0, terrainChunkMeters=250.0, sectorMeters=1000.0, regionMeters=11000.0;
 std::uint32_t settlementCount=2000;
 bool IsValid() const noexcept { return std::isfinite(areaKm2)&&areaKm2>0&&std::isfinite(terrainChunkMeters)&&terrainChunkMeters>0&&std::isfinite(sectorMeters)&&sectorMeters>0&&std::isfinite(regionMeters)&&regionMeters>0; }
 double EquivalentSquareSideKm() const noexcept { return IsValid()?std::sqrt(areaKm2):0.0; }
 double SettlementDensityPerKm2() const noexcept { return IsValid()?static_cast<double>(settlementCount)/areaKm2:0.0; }
 std::uint64_t ApproximateTerrainChunks() const noexcept { if(!IsValid()) return 0; const double n=areaKm2*1'000'000.0/(terrainChunkMeters*terrainChunkMeters); return n>=static_cast<double>(std::numeric_limits<std::uint64_t>::max())?std::numeric_limits<std::uint64_t>::max():static_cast<std::uint64_t>(std::ceil(n)); }
 std::uint64_t ApproximateSectors() const noexcept { if(!IsValid()) return 0; const double n=areaKm2*1'000'000.0/(sectorMeters*sectorMeters); return n>=static_cast<double>(std::numeric_limits<std::uint64_t>::max())?std::numeric_limits<std::uint64_t>::max():static_cast<std::uint64_t>(std::ceil(n)); }
 std::uint64_t ApproximateRegions() const noexcept { if(!IsValid()) return 0; const double n=areaKm2*1'000'000.0/(regionMeters*regionMeters); return n>=static_cast<double>(std::numeric_limits<std::uint64_t>::max())?std::numeric_limits<std::uint64_t>::max():static_cast<std::uint64_t>(std::ceil(n)); }
};
enum class WorldLod : std::uint8_t { L0,L1,L2,L3,L4 };
struct WorldLodPolicy final {
 double l0Meters=300,l1Meters=1000,l2Meters=3000,l3Meters=8000;
 WorldLod Select(double d) const noexcept { if(!std::isfinite(d)||d<0) return WorldLod::L4; if(d<=l0Meters)return WorldLod::L0; if(d<=l1Meters)return WorldLod::L1; if(d<=l2Meters)return WorldLod::L2; if(d<=l3Meters)return WorldLod::L3; return WorldLod::L4; }
};
} // namespace XWe::World
