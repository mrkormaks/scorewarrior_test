#pragma once

#include "Core/World.hpp"
#include "Features/Combat/AttackResult.hpp"
#include "Features/Combat/TryHitRandomTarget.hpp"
#include "Features/Components/Agility.hpp"
#include "Features/Components/AttackRange.hpp"
#include "Features/Map/SpatialQueries.hpp"

#include <optional>
#include <random>

namespace sw::features
{
	class RangedAttackAction
	{
	public:
		RangedAttackAction(core::World& world, const SpatialQueries& queries) :
				_world(world),
				_queries(queries)
		{}

		std::optional<AttackResult> TryExecute(core::EntityID id)
		{
			constexpr int minRange = 2;
			if (!_world.HasEntity(id))
			{
				return std::nullopt;
			}

			const auto* agility = _world.TryGetComponent<Agility>(id);
			const auto* range = _world.TryGetComponent<AttackRange>(id);
			if (!agility || !range || range->value < minRange)
			{
				return std::nullopt;
			}

			const auto neighbours = _queries.FindEntitiesInRange(id, 1, 1);
			if (!neighbours.empty())
			{
				return std::nullopt;
			}

			return detail::TryHitRandomTarget(
				_world, id, _queries.FindEntitiesInRange(id, minRange, range->value), agility->value, _random);
		}

	private:
		core::World& _world;
		const SpatialQueries& _queries;
		std::mt19937 _random{std::random_device{}()};
	};
}
