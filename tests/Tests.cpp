#include "Core/World.hpp"
#include "Features/Actions/MeleeAttackAction.hpp"
#include "Features/Actions/MoveAction.hpp"
#include "Features/Actions/RangedAttackAction.hpp"
#include "Features/Components/Agility.hpp"
#include "Features/Components/AttackRange.hpp"
#include "Features/Components/BlocksCell.hpp"
#include "Features/Components/Health.hpp"
#include "Features/Components/Movement.hpp"
#include "Features/Components/MovementTarget.hpp"
#include "Features/Components/Position.hpp"
#include "Features/Components/Strength.hpp"
#include "Features/IBattleEvents.hpp"
#include "Features/Map/BattleMap.hpp"
#include "Features/Map/SpatialQueries.hpp"
#include "Features/Simulation.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace core = sw::core;
namespace features = sw::features;

void Check(bool condition, const char* message)
{
	if (!condition)
	{
		throw std::runtime_error(message);
	}
}

void TestWorld()
{
	core::World world;
	Check(world.TryCreateEntity(5), "Cannot create entity 5");
	Check(world.TryCreateEntity(2), "Cannot create entity 2");
	Check(world.TryCreateEntity(8), "Cannot create entity 8");
	Check(!world.TryCreateEntity(5), "Duplicate entity accepted");
	Check(world.HasEntity(5), "Missing entity 5");
	Check(!world.HasEntity(100), "Unexpected entity 100");

	const auto& entities = world.GetEntities();
	Check(entities == std::vector<core::EntityID>{5, 2, 8}, "Wrong creation order");

	auto healths = world.GetOrCreateStorage<features::Health>();
	auto positions = world.GetOrCreateStorage<features::Position>();
	Check(healths != nullptr && positions != nullptr, "Missing component storage");
	Check(healths == world.GetOrCreateStorage<features::Health>(), "Health storage was replaced");

	Check(healths->TryAddComponent(5, {100}), "Cannot add health");
	Check(positions->TryAddComponent(5, {1, 2}), "Cannot position entity 5");
	Check(positions->TryAddComponent(2, {3, 4}), "Cannot position entity 2");
	Check(!healths->TryAddComponent(5, {200}), "Duplicate health accepted");
	Check(healths->HasComponent(5), "Missing health");
	Check(!healths->HasComponent(2), "Unexpected health");
	Check(healths->GetComponent(2) == nullptr, "Found health for entity 2");

	auto* health = healths->GetComponent(5);
	Check(health != nullptr && health->hp == 100, "Wrong initial health");
	health->hp -= 30;
	Check(healths->GetComponent(5)->hp == 70, "Health change lost");

	world.DestroyEntity(5);
	Check(!world.HasEntity(5), "Entity 5 still exists");
	Check(!healths->HasComponent(5), "Health not removed");
	Check(!positions->HasComponent(5), "Position not removed");
	Check(world.HasEntity(2) && positions->HasComponent(2), "Entity 2 affected by removal");
	Check(entities == std::vector<core::EntityID>{2, 8}, "Wrong order after removal");

	world.DestroyEntity(100);
	Check(entities == std::vector<core::EntityID>{2, 8}, "Removing unknown ID changed the world");
}

void TestMap()
{
	features::BattleMap map(10, 8);
	Check(map.IsInside(0, 0), "Origin outside map");
	Check(map.IsInside(9, 7), "Last cell outside map");
	Check(!map.IsInside(-1, 0), "Negative x accepted");
	Check(!map.IsInside(0, -1), "Negative y accepted");
	Check(!map.IsInside(10, 0), "Map width accepted as x");
	Check(!map.IsInside(0, 8), "Map height accepted as y");

	core::World world;
	features::SpatialQueries queries(world);
	Check(!queries.IsCellOccupied(2, 3), "Occupied cell in empty world");

	world.TryCreateEntity(1);
	world.TryAddComponent<features::Position>(1, {2, 3});
	world.TryAddComponent<features::BlocksCell>(1, {});

	world.TryCreateEntity(2);
	world.TryAddComponent<features::Position>(2, {4, 5});

	Check(queries.IsCellOccupied(2, 3), "Blocking entity ignored");
	Check(!queries.IsCellOccupied(4, 5), "Non-blocking entity blocks cell");
	Check(!queries.IsCellOccupied(0, 0), "Empty cell blocked");

	world.DestroyEntity(1);
	Check(!queries.IsCellOccupied(2, 3), "Cell still occupied after removal");
}

void TestMovement()
{
	core::World world;
	features::BattleMap map(10, 10);
	features::SpatialQueries queries(world);
	features::MoveAction move(world, map, queries);

	world.TryCreateEntity(1);
	world.TryAddComponent<features::Position>(1, {1, 1});
	world.TryAddComponent<features::Movement>(1, {0});
	world.TryAddComponent<features::MovementTarget>(1, {5, 5});
	world.TryAddComponent<features::BlocksCell>(1, {});

	const auto* position = world.TryGetComponent<features::Position>(1);
	auto* movement = world.TryGetComponent<features::Movement>(1);
	Check(position && movement, "Missing movement components");
	Check(!move.TryExecute(1), "Moved with zero velocity");
	Check(position->x == 1 && position->y == 1, "Position changed with zero velocity");

	movement->velocity = 2;
	Check(move.TryExecute(1), "Diagonal movement failed");
	Check(position->x == 3 && position->y == 3, "Wrong diagonal distance");

	world.TryCreateEntity(2);
	world.TryAddComponent<features::Position>(2, {4, 4});
	world.TryAddComponent<features::BlocksCell>(2, {});
	Check(!move.TryExecute(1), "Moved into an occupied cell");
	Check(position->x == 3 && position->y == 3, "Blocked unit changed position");
}

void TestAttacks()
{
	core::World world;
	features::SpatialQueries queries(world);
	features::RangedAttackAction ranged(world, queries);
	features::MeleeAttackAction melee(world, queries);

	world.TryCreateEntity(1);
	world.TryAddComponent<features::Position>(1, {0, 0});
	world.TryAddComponent<features::Agility>(1, {5});
	world.TryAddComponent<features::AttackRange>(1, {3});
	world.TryAddComponent<features::Strength>(1, {2});

	world.TryCreateEntity(2);
	world.TryAddComponent<features::Position>(2, {1, 1});
	world.TryAddComponent<features::Health>(2, {2});

	world.TryCreateEntity(3);
	world.TryAddComponent<features::Position>(3, {3, 0});
	world.TryAddComponent<features::Health>(3, {5});

	Check(!ranged.TryExecute(1), "Living neighbour should block the shot");

	const auto hit = melee.TryExecute(1);
	Check(hit && hit->targetId == 2 && hit->targetHp == 0, "Expected lethal melee hit");
	Check(!melee.TryExecute(1), "Hit a defeated neighbour");

	Check(!ranged.TryExecute(1), "Defeated neighbour should block the shot until removal");

	world.DestroyEntity(2);
	const auto shot = ranged.TryExecute(1);
	Check(shot && shot->targetId == 3 && shot->targetHp == 0, "Expected lethal shot");
	Check(!ranged.TryExecute(1), "Shot a defeated target");
}

struct BattleTrace final : features::IBattleEvents
{
	std::ostringstream log;

	void OnUnitAttacked(const features::AttackResult& attack) override
	{
		log << "attack " << attack.attackerId << " -> " << attack.targetId
			<< " damage=" << attack.damage << " hp=" << attack.targetHp << '\n';
	}

	void OnUnitMoved(core::EntityID id, features::Position position) override
	{
		log << "move " << id << " to " << position.x << ',' << position.y << '\n';
	}

	void OnMarchEnded(core::EntityID id, features::Position position) override
	{
		log << "arrive " << id << " at " << position.x << ',' << position.y << '\n';
	}

	void OnUnitDied(core::EntityID id) override
	{
		log << "death " << id << '\n';
	}
};

void TestMarchAndShot()
{
	BattleTrace trace;
	features::Simulation battle(5, 1, trace);
	battle.SpawnSwordsman(9, {0, 0}, 3, 7);
	battle.SpawnHunter(2, {3, 0}, 4, 3, 1, 2);
	battle.StartMarch(9, {1, 0});
	battle.StartMarch(2, {4, 0});

	Check(battle.Step(), "Battle should end");
	Check(trace.log.str() ==
		"move 9 to 1,0\n"
		"arrive 9 at 1,0\n"
		"attack 2 -> 9 damage=3 hp=0\n"
		"death 9\n",
		"Expected a move, march completion, shot and death");
}

void TestDefeatedUnitCanAttack()
{
	BattleTrace trace;
	features::Simulation battle(4, 1, trace);
	battle.SpawnHunter(1, {1, 0}, 5, 7, 2, 3);
	battle.SpawnSwordsman(2, {0, 0}, 2, 0);
	battle.SpawnSwordsman(3, {3, 0}, 5, 1);
	battle.StartMarch(1, {2, 0});
	battle.StartMarch(2, {1, 0});

	Check(!battle.Step(), "Battle ended too early");
	Check(trace.log.str() ==
		"attack 1 -> 2 damage=2 hp=0\n"
		"attack 2 -> 1 damage=0 hp=5\n"
		"death 2\n",
		"Expected melee and a reply from the defeated swordsman");
}

void TestMutualKill()
{
	BattleTrace trace;
	features::Simulation battle(2, 1, trace);
	battle.SpawnSwordsman(9, {0, 0}, 1, 5);
	battle.SpawnSwordsman(2, {1, 0}, 1, 7);

	Check(battle.Step(), "Battle should end");
	Check(trace.log.str() ==
		"attack 9 -> 2 damage=5 hp=0\n"
		"attack 2 -> 9 damage=7 hp=0\n"
		"death 9\n"
		"death 2\n",
		"Expected both attacks before deaths in spawn order");
}

void TestMarchOverSeveralTurns()
{
	BattleTrace trace;
	features::Simulation battle(6, 1, trace);
	battle.SpawnSwordsman(1, {0, 0}, 5, 1);
	battle.SpawnSwordsman(2, {5, 0}, 5, 1);
	battle.StartMarch(1, {2, 0});

	Check(!battle.Step(), "Battle ended before arrival");
	Check(trace.log.str() == "move 1 to 1,0\n", "Wrong first step");

	Check(!battle.Step(), "Expected a final idle turn after arrival");
	Check(battle.Step(), "Battle should stop when neither unit can act");
	Check(trace.log.str() ==
		"move 1 to 1,0\n"
		"move 1 to 2,0\n"
		"arrive 1 at 2,0\n",
		"Expected two moves and one march completion");
}

void TestZeroDamage()
{
	BattleTrace trace;
	features::Simulation battle(2, 1, trace);
	battle.SpawnSwordsman(1, {0, 0}, 5, 0);
	battle.SpawnSwordsman(2, {1, 0}, 5, 0);

	Check(battle.Step(), "Battle with zero damage should stop");
	Check(trace.log.str() ==
		"attack 1 -> 2 damage=0 hp=5\n"
		"attack 2 -> 1 damage=0 hp=5\n",
		"Expected two attacks without health loss");
}

int main()
{
	try
	{
		TestWorld();
		TestMap();
		TestMovement();
		TestAttacks();
		TestMarchAndShot();
		TestDefeatedUnitCanAttack();
		TestMutualKill();
		TestMarchOverSeveralTurns();
		TestZeroDamage();
	}
	catch (const std::exception& error)
	{
		std::cerr << "FAIL: " << error.what() << '\n';
		return 1;
	}

	std::cout << "All tests passed!\n";
	return 0;
}
