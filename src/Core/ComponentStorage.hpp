#pragma once

#include "IComponentStorage.hpp"

#include <unordered_map>
#include <utility>

namespace sw::core
{
	template <class T>
	class ComponentStorage : public IComponentStorage
	{
	public:
		bool TryAddComponent(EntityID id, T value)
		{
			return _storage.try_emplace(id, std::move(value)).second;
		}

		bool HasComponent(EntityID id) const
		{
			return _storage.contains(id);
		}

		T* GetComponent(EntityID id)
		{
			const auto it = _storage.find(id);
			return it != _storage.end() ? &it->second : nullptr;
		}

		const T* GetComponent(EntityID id) const
		{
			const auto it = _storage.find(id);
			return it != _storage.end() ? &it->second : nullptr;
		}

		bool RemoveComponent(EntityID id) override
		{
			return _storage.erase(id) > 0;
		}

	private:
		std::unordered_map<EntityID, T> _storage;
	};
}
