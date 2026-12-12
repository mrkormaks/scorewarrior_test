#pragma once

#include "EntityID.hpp"

namespace sw::core
{
	class IComponentStorage
	{
	public:
		virtual ~IComponentStorage() = default;

		virtual bool RemoveComponent(EntityID id) = 0;
	};
}
