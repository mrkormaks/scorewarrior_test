#include "Simulation.hpp"

#include "Features/Combat/AttackResult.hpp"
#include "Features/Components/Agility.hpp"
#include "Features/Components/AttackRange.hpp"
#include "Features/Components/BlocksCell.hpp"
#include "Features/Components/Health.hpp"
#include "Features/Components/Movement.hpp"
#include "Features/Components/MovementTarget.hpp"
#include "Features/Components/Strength.hpp"

#include <optional>
#include <stdexcept>
#include <utility>

namespace sw::features
{
	Simulation::Simulation(int width, int height, IBattleEvents& events) :
			_events(events),
			_map(width, height),
			_queries(_world),
			_rangedAttack(_world, _queries),
			_meleeAttack(_world, _queries),
			_move(_world, _map, _queries)
	{
		if (width <= 0 || height <= 0)
		{
			throw std::invalid_argument("Map dimensions must be positive");
		}
	}

	void Simulation::SpawnSwordsman(core::EntityID id, Position position, int hp, int strength)
	{
		SpawnUnit(id, position, hp, strength, {{Action::MeleeAttack, Action::Move}});
	}

	void Simulation::SpawnHunter(core::EntityID id, Position position, int hp, int agility, int strength, int range)
	{
		SpawnUnit(id, position, hp, strength, {{Action::RangedAttack, Action::MeleeAttack, Action::Move}});
		_world.TryAddComponent<Agility>(id, {agility});
		_world.TryAddComponent<AttackRange>(id, {range});
	}

	void Simulation::SpawnUnit(core::EntityID id, Position position, int hp, int strength, ActionSequence sequence)
	{
		if (!_map.IsInside(position.x, position.y))
		{
			throw std::invalid_argument("Spawn position is outside the map");
		}
		if (_queries.IsCellOccupied(position.x, position.y))
		{
			throw std::invalid_argument("Spawn position is occupied");
		}
		if (!_world.TryCreateEntity(id))
		{
			throw std::invalid_argument("Unit ID already exists");
		}

		_world.TryAddComponent<Position>(id, position);
		_world.TryAddComponent<Health>(id, {hp});
		_world.TryAddComponent<Strength>(id, {strength});
		_world.TryAddComponent<Movement>(id, {1});
		_world.TryAddComponent<BlocksCell>(id, {});
		_world.TryAddComponent<ActionSequence>(id, std::move(sequence));
	}

	Position Simulation::StartMarch(core::EntityID id, Position target)
	{
		if (!_map.IsInside(target.x, target.y))
		{
			throw std::invalid_argument("March target is outside the map");
		}

		const auto* position = _world.TryGetComponent<Position>(id);
		if (!position || !_world.TryGetComponent<Movement>(id))
		{
			throw std::invalid_argument("March requires an existing movable unit");
		}

		const MovementTarget newTarget{target.x, target.y};
		if (auto* currentTarget = _world.TryGetComponent<MovementTarget>(id))
		{
			*currentTarget = newTarget;
		}
		else
		{
			_world.TryAddComponent<MovementTarget>(id, newTarget);
		}
		return *position;
	}

	bool Simulation::Step()
	{
		const auto& units = _world.GetEntities();
		if (units.size() < 2)
		{
			return true;
		}

		bool madeProgress = false;
		for (core::EntityID id : units)
		{
			ActUnit(id, madeProgress);
			CompleteMarchIfReached(id);
		}

		const auto defeated = CollectDefeated();
		for (core::EntityID id : defeated)
		{
			_world.DestroyEntity(id);
			_events.OnUnitDied(id);
		}

		const bool stalled = !madeProgress && defeated.empty();
		return units.size() < 2 || stalled;
	}

	void Simulation::ActUnit(core::EntityID id, bool& madeProgress)
	{
		const auto& sequence = *_world.TryGetComponent<ActionSequence>(id);
		for (Action action : sequence.actions)
		{
			std::optional<AttackResult> attack;
			switch (action)
			{
				case Action::RangedAttack:
					attack = _rangedAttack.TryExecute(id);
					break;
				case Action::MeleeAttack:
					attack = _meleeAttack.TryExecute(id);
					break;
				case Action::Move:
					if (!_move.TryExecute(id))
					{
						continue;
					}
					_events.OnUnitMoved(id, *_world.TryGetComponent<Position>(id));
					madeProgress = true;
					return;
			}

			if (attack)
			{
				_events.OnUnitAttacked(*attack);
				madeProgress = madeProgress || attack->damage > 0;
				return;
			}
		}
	}

	void Simulation::CompleteMarchIfReached(core::EntityID id)
	{
		const auto& position = *_world.TryGetComponent<Position>(id);
		const auto targets = _world.GetStorage<MovementTarget>();
		const auto* target = targets ? targets->GetComponent(id) : nullptr;
		if (target && position.x == target->x && position.y == target->y)
		{
			targets->RemoveComponent(id);
			_events.OnMarchEnded(id, position);
		}
	}

	std::vector<core::EntityID> Simulation::CollectDefeated() const
	{
		std::vector<core::EntityID> defeated;
		for (core::EntityID id : _world.GetEntities())
		{
			const auto* health = _world.TryGetComponent<Health>(id);
			if (health && health->hp <= 0)
			{
				defeated.push_back(id);
			}
		}
		return defeated;
	}
}
