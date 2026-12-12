#pragma once

#include "Core/EntityID.hpp"
#include "Features/Combat/AttackResult.hpp"
#include "Features/Components/Position.hpp"

namespace sw::features
{
	// Step вызывает обработчики синхронно. Слушатель должен жить дольше симуляции.
	// В обработчике нельзя повторно вызывать Step или менять состав участников боя.
	class IBattleEvents
	{
	public:
		virtual ~IBattleEvents() = default;

		virtual void OnUnitAttacked(const AttackResult& attack) = 0;
		virtual void OnUnitMoved(core::EntityID id, Position position) = 0;
		virtual void OnMarchEnded(core::EntityID id, Position position) = 0;
		virtual void OnUnitDied(core::EntityID id) = 0;
	};
}
