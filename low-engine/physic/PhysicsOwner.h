#pragma once

#include <cstdint>

namespace LowEngine::Physic {
    /**
     * Type of items stored in PhysicOwner's Index field.
     * Max amount of elements in this enum is 16! (must fit in 4 bites)
     */
    enum class PhysicsOwnerKind : std::uint32_t {
        /**
         * No user data / not owned by the engine
         */
        None = 0,
        /**
         * Owner is an Entity.
         */
        Entity = 1,
        /**
         * Owner is a Terrain Tile.
         */
        TerrainTile = 2,
    };

    /**
     * Bits reserved at the end of userData word to store the kind of item being saved (PhysicsOwnerKind)
     */
    inline constexpr std::uintptr_t OWNER_KIND_BITS = 4;
    inline constexpr std::uintptr_t OWNER_KIND_MASK = (std::uintptr_t{1} << OWNER_KIND_BITS) - 1;

    /**
     * Largest Index that survives a round trip: 2^28-1 on 32-bit builds, 2^60-1 on 64-bit.
     */
    inline constexpr std::uintptr_t OWNER_MAX_INDEX = (std::uintptr_t{1} << (sizeof(std::uintptr_t) * 8 -
        OWNER_KIND_BITS)) - 1;

    /**
     * Simple struct that can be packed into a 'userData' field of Box2D's Body Definition.
     * It stores data that should allow finding the owner of this physical body.
     */
    struct PhysicsOwner {
        PhysicsOwnerKind Kind = PhysicsOwnerKind::None;
        std::uintptr_t Index = 0; // EntityId for Entity, packed cell for TerrainTile
    };

    inline void* EncodeOwner(PhysicsOwner owner) {
        if (owner.Index > OWNER_MAX_INDEX) { return nullptr; }
        return reinterpret_cast<void*>((owner.Index << OWNER_KIND_BITS) | static_cast<std::uintptr_t>(owner.Kind));
    }

    inline PhysicsOwner DecodeOwner(void* userData) {
        const auto raw = reinterpret_cast<std::uintptr_t>(userData);
        return {static_cast<PhysicsOwnerKind>(raw & OWNER_KIND_MASK), raw >> OWNER_KIND_BITS};
    }
}
