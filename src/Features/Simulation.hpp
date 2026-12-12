#pragma once

#include "Core/World.hpp"
#include "Features/Actions/MeleeAttackAction.hpp"
#include "Features/Actions/MoveAction.hpp"
#include "Features/Actions/RangedAttackAction.hpp"
#include "Features/Components/ActionSequence.hpp"
#include "Features/Components/Position.hpp"
#include "Features/IBattleEvents.hpp"
#include "Features/Map/BattleMap.hpp"
#include "Features/Map/SpatialQueries.hpp"

#include <vector>

namespace sw::features
{
	class Simulation
	{
	public:
		Simulation(int width, int height, IBattleEvents& events);
		Simulation(const Simulation&) = delete;
		Simulation& operator=(const Simulation&) = delete;

		void SpawnSwordsman(core::EntityID id, Position position, int hp, int strength);
		void SpawnHunter(core::EntityID id, Position position, int hp, int agility, int strength, int range);
		Position StartMarch(core::EntityID id, Position target);
		// Возвращает true, если бой завершён.
		[[nodiscard]] bool Step();

	private:
		void SpawnUnit(core::EntityID id, Position position, int hp, int strength, ActionSequence sequence);
		void ActUnit(core::EntityID id, bool& madeProgress);
		void CompleteMarchIfReached(core::EntityID id);
		std::vector<core::EntityID> CollectDefeated() const;

		IBattleEvents& _events;
		core::World _world;
		BattleMap _map;
		SpatialQueries _queries;
		RangedAttackAction _rangedAttack;
		MeleeAttackAction _meleeAttack;
		MoveAction _move;
	};
}
