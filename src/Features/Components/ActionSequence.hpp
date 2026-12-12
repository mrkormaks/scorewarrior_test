#pragma once

#include <vector>

namespace sw::features
{
	enum class Action
	{
		RangedAttack,
		MeleeAttack,
		Move
	};

	struct ActionSequence
	{
		std::vector<Action> actions;
	};
}
