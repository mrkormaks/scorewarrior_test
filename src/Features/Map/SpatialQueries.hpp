#pragma once

#include "Core/World.hpp"
#include "Features/Components/BlocksCell.hpp"
#include "Features/Components/Position.hpp"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace sw::features
{
	class SpatialQueries
	{
	public:
		explicit SpatialQueries(const core::World& world) :
				_world(world)
		{}

		bool IsCellOccupied(int x, int y) const
		{
			auto positionStorage = _world.GetStorage<Position>();
			auto blocksStorage = _world.GetStorage<BlocksCell>();

			if (!positionStorage || !blocksStorage)
			{
				return false;
			}

			for (const auto& id : _world.GetEntities())
			{
				if (!blocksStorage->HasComponent(id))
				{
					continue;
				}

				const auto* position = positionStorage->GetComponent(id);

				if (position && position->x == x && position->y == y)
				{
					return true;
				}
			}

			return false;
		}

		std::vector<core::EntityID> FindEntitiesInRange(core::EntityID sourceId, int minRange, int maxRange) const
		{
			std::vector<core::EntityID> result;

			const auto* source = _world.TryGetComponent<Position>(sourceId);

			if (!source)
			{
				return result;
			}

			const auto positions = _world.GetStorage<Position>();
			for (const auto& id : _world.GetEntities())
			{
				if (id == sourceId)
				{
					continue;
				}

				const auto* target = positions->GetComponent(id);

				if (!target)
				{
					continue;
				}

				const int dx = std::abs(target->x - source->x);
				const int dy = std::abs(target->y - source->y);

				const int distance = std::max(dx, dy);

				if (distance >= minRange && distance <= maxRange)
				{
					result.push_back(id);
				}
			}

			return result;
		}

	private:
		const core::World& _world;
	};
}
