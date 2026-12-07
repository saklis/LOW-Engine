#pragma once

#include <cstdint>
#include "physic/PhysicsOwner.h"

namespace LowEngine::Physic {
    enum class PhysicsEventType : std::uint16_t {
        None = 0,
        ContactHit = 1,
        ContactBegin = 2,
        ContactEnd = 3,
        SensorBegin = 4,
        SensorEnd = 5,
    };

    struct PhysicsEvent {
        PhysicsEventType Type = PhysicsEventType::None;
        PhysicsOwnerKind OtherKind = PhysicsOwnerKind::None;
        std::uintptr_t OtherIndex = 0; // EntityId for Entity, packed cell for TerrainTile
    }
}; // namespace LowEngine::Physic
