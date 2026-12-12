#pragma once

#include "Core/World.hpp"
#include "Features/Components/Health.hpp"

namespace sw::features
{
	inline bool IsAlive(const core::World& world, core::EntityID id)
	{
		const auto* health = world.TryGetComponent<Health>(id);
		return health && health->hp > 0;
	}
}
