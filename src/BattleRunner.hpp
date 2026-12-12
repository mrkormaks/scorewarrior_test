#pragma once

#include "Features/IBattleEvents.hpp"
#include "Features/Simulation.hpp"
#include "IO/System/EventLog.hpp"

#include <cstdint>
#include <iosfwd>
#include <optional>

namespace sw
{
	class BattleRunner final : public features::IBattleEvents
	{
	public:
		void Run(std::istream& input);

	private:
		void ReadScenario(std::istream& input);
		features::Simulation& RequireSimulation();

		void OnUnitAttacked(const features::AttackResult& attack) override;
		void OnUnitMoved(core::EntityID id, features::Position position) override;
		void OnMarchEnded(core::EntityID id, features::Position position) override;
		void OnUnitDied(core::EntityID id) override;

		std::uint64_t _tick = 1;
		io::EventLog _eventLog;
		std::optional<features::Simulation> _simulation;
	};
}
