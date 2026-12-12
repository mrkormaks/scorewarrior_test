#pragma once

#include "Core/World.hpp"
#include "Features/Components/Movement.hpp"
#include "Features/Components/MovementTarget.hpp"
#include "Features/Components/Position.hpp"
#include "Features/Map/BattleMap.hpp"
#include "Features/Map/SpatialQueries.hpp"

#include <algorithm>

namespace sw::features
{
	class MoveAction
	{
	public:
		MoveAction(core::World& world, const BattleMap& battleMap, const SpatialQueries& queries) :
				_world(world),
				_battleMap(battleMap),
				_queries(queries)
		{}

		bool TryExecute(core::EntityID id)
		{
			if (!_world.HasEntity(id))
			{
				return false;
			}

			auto* position = _world.TryGetComponent<Position>(id);
			const auto* movement = _world.TryGetComponent<Movement>(id);
			const auto* target = _world.TryGetComponent<MovementTarget>(id);

			if (!position || !movement || !target)
			{
				return false;
			}

			bool moved = false;

			for (int step = 0; step < movement->velocity; ++step)
			{
				if (position->x == target->x && position->y == target->y)
				{
					break;
				}

				const int dx = std::clamp(target->x - position->x, -1, 1);
				const int dy = std::clamp(target->y - position->y, -1, 1);
				const int nextX = position->x + dx;
				const int nextY = position->y + dy;

				if (!_battleMap.IsInside(nextX, nextY))
				{
					break;
				}

				if (_queries.IsCellOccupied(nextX, nextY))
				{
					break;
				}

				position->x = nextX;
				position->y = nextY;

				moved = true;
			}

			return moved;
		}

	private:
		core::World& _world;
		const BattleMap& _battleMap;
		const SpatialQueries& _queries;
	};
}
