#pragma once

#include "Core/EntityID.hpp"

namespace sw::features
{
	struct AttackResult
	{
		core::EntityID attackerId;
		core::EntityID targetId;
		int damage;
		int targetHp;
	};
}
