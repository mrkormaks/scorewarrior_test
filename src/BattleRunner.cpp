#include "BattleRunner.hpp"

#include "IO/Commands/CreateMap.hpp"
#include "IO/Commands/March.hpp"
#include "IO/Commands/SpawnHunter.hpp"
#include "IO/Commands/SpawnSwordsman.hpp"
#include "IO/Events/MapCreated.hpp"
#include "IO/Events/MarchEnded.hpp"
#include "IO/Events/MarchStarted.hpp"
#include "IO/Events/UnitAttacked.hpp"
#include "IO/Events/UnitDied.hpp"
#include "IO/Events/UnitMoved.hpp"
#include "IO/Events/UnitSpawned.hpp"
#include "IO/System/CommandParser.hpp"

#include <stdexcept>
#include <utility>

namespace
{
	int ToSimulationValue(std::uint32_t value)
	{
		if (!std::in_range<int>(value))
		{
			throw std::invalid_argument("Scenario value exceeds the supported range");
		}
		return static_cast<int>(value);
	}
}

namespace sw
{
	void BattleRunner::Run(std::istream& input)
	{
		_tick = 1;
		_simulation.reset();
		ReadScenario(input);

		auto& battle = RequireSimulation();
		do
		{
			++_tick;
		} while (!battle.Step());
	}

	features::Simulation& BattleRunner::RequireSimulation()
	{
		if (!_simulation)
		{
			throw std::invalid_argument("The scenario must start with CREATE_MAP");
		}
		return *_simulation;
	}

	void BattleRunner::ReadScenario(std::istream& input)
	{
		io::CommandParser parser;
		parser
			.add<io::CreateMap>(
				[this](io::CreateMap command)
				{
					if (_simulation)
					{
						throw std::invalid_argument("The map has already been created");
					}
					_simulation.emplace(ToSimulationValue(command.width), ToSimulationValue(command.height), *this);
					_eventLog.log(_tick, io::MapCreated{command.width, command.height});
				})
			.add<io::SpawnSwordsman>(
				[this](io::SpawnSwordsman command)
				{
					auto& battle = RequireSimulation();
					const features::Position position{ToSimulationValue(command.x), ToSimulationValue(command.y)};
					battle.SpawnSwordsman(
						command.unitId, position, ToSimulationValue(command.hp), ToSimulationValue(command.strength));
					_eventLog.log(_tick, io::UnitSpawned{command.unitId, "Swordsman", command.x, command.y});
				})
			.add<io::SpawnHunter>(
				[this](io::SpawnHunter command)
				{
					auto& battle = RequireSimulation();
					const features::Position position{ToSimulationValue(command.x), ToSimulationValue(command.y)};
					battle.SpawnHunter(
						command.unitId,
						position,
						ToSimulationValue(command.hp),
						ToSimulationValue(command.agility),
						ToSimulationValue(command.strength),
						ToSimulationValue(command.range));
					_eventLog.log(_tick, io::UnitSpawned{command.unitId, "Hunter", command.x, command.y});
				})
			.add<io::March>(
				[this](io::March command)
				{
					auto& battle = RequireSimulation();
					const features::Position target{ToSimulationValue(command.targetX), ToSimulationValue(command.targetY)};
					const features::Position start = battle.StartMarch(command.unitId, target);
					_eventLog.log(
						_tick,
						io::MarchStarted{
							command.unitId,
							static_cast<std::uint32_t>(start.x),
							static_cast<std::uint32_t>(start.y),
							command.targetX,
							command.targetY});
				});

		parser.parse(input);
	}

	void BattleRunner::OnUnitAttacked(const features::AttackResult& attack)
	{
		_eventLog.log(
			_tick,
			io::UnitAttacked{
				attack.attackerId,
				attack.targetId,
				static_cast<std::uint32_t>(attack.damage),
				static_cast<std::uint32_t>(attack.targetHp)});
	}

	void BattleRunner::OnUnitMoved(core::EntityID id, features::Position position)
	{
		_eventLog.log(
			_tick, io::UnitMoved{id, static_cast<std::uint32_t>(position.x), static_cast<std::uint32_t>(position.y)});
	}

	void BattleRunner::OnMarchEnded(core::EntityID id, features::Position position)
	{
		_eventLog.log(
			_tick, io::MarchEnded{id, static_cast<std::uint32_t>(position.x), static_cast<std::uint32_t>(position.y)});
	}

	void BattleRunner::OnUnitDied(core::EntityID id)
	{
		_eventLog.log(_tick, io::UnitDied{id});
	}
}
