#pragma once

#include "Core/World.hpp"
#include "Features/Combat/AttackResult.hpp"
#include "Features/Combat/TryHitRandomTarget.hpp"
#include "Features/Components/Strength.hpp"
#include "Features/Map/SpatialQueries.hpp"

#include <optional>
#include <random>

namespace sw::features
{
	class MeleeAttackAction
	{
	public:
		MeleeAttackAction(core::World& world, const SpatialQueries& queries) :
				_world(world),
				_queries(queries)
		{}

		std::optional<AttackResult> TryExecute(core::EntityID id)
		{
			if (!_world.HasEntity(id))
			{
				return std::nullopt;
			}

			const auto* strength = _world.TryGetComponent<Strength>(id);
			if (!strength)
			{
				return std::nullopt;
			}

			return detail::TryHitRandomTarget(
				_world, id, _queries.FindEntitiesInRange(id, 1, 1), strength->value, _random);
		}

	private:
		core::World& _world;
		const SpatialQueries& _queries;
		std::mt19937 _random{std::random_device{}()};
	};
}
