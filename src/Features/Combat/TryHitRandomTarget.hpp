#pragma once

#include "AttackResult.hpp"
#include "Core/EntityID.hpp"
#include "Core/World.hpp"
#include "Features/Components/Health.hpp"
#include "HealthUtils.hpp"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <random>
#include <vector>

namespace sw::features::detail
{
	inline std::optional<AttackResult> TryHitRandomTarget(
		core::World& world, core::EntityID attackerId, std::vector<core::EntityID> targets, int damage, std::mt19937& random)
	{
		const auto healths = world.GetStorage<Health>();
		if (!healths || damage < 0)
		{
			return std::nullopt;
		}

		std::erase_if(targets, [&world](core::EntityID targetId) { return !IsAlive(world, targetId); });
		if (targets.empty())
		{
			return std::nullopt;
		}

		std::uniform_int_distribution<std::size_t> distribution(0, targets.size() - 1);
		const core::EntityID targetId = targets[distribution(random)];
		auto* targetHealth = healths->GetComponent(targetId);
		targetHealth->hp = std::max(0, targetHealth->hp - damage);
		return AttackResult{attackerId, targetId, damage, targetHealth->hp};
	}
}
