#pragma once

#include "ComponentStorage.hpp"
#include "TypeRegistry.hpp"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace sw::core
{
	class World
	{
	public:
		template <class T>
		std::shared_ptr<ComponentStorage<T>> GetOrCreateStorage()
		{
			auto instance = _registry.get<ComponentStorage<T>>();

			if (instance == nullptr)
			{
				instance = _registry.emplace<ComponentStorage<T>>();
				_storages.push_back(instance);
			}

			return instance;
		}

		template <class T>
		std::shared_ptr<const ComponentStorage<T>> GetStorage() const
		{
			return _registry.get<ComponentStorage<T>>();
		}

		template <class T>
		std::shared_ptr<ComponentStorage<T>> GetStorage()
		{
			return _registry.get<ComponentStorage<T>>();
		}

		template <class T>
		bool TryAddComponent(EntityID id, T value)
		{
			return GetOrCreateStorage<T>()->TryAddComponent(id, std::move(value));
		}

		template <class T>
		T* TryGetComponent(EntityID id)
		{
			const auto storage = GetStorage<T>();
			return storage ? storage->GetComponent(id) : nullptr;
		}

		template <class T>
		const T* TryGetComponent(EntityID id) const
		{
			const auto storage = GetStorage<T>();
			return storage ? storage->GetComponent(id) : nullptr;
		}

		bool HasEntity(EntityID id) const
		{
			return std::find(_entities.begin(), _entities.end(), id) != _entities.end();
		}

		bool TryCreateEntity(EntityID id)
		{
			if (HasEntity(id))
			{
				return false;
			}

			_entities.push_back(id);
			return true;
		}

		void DestroyEntity(EntityID id)
		{
			const auto it = std::find(_entities.begin(), _entities.end(), id);
			if (it == _entities.end())
			{
				return;
			}

			EraseEntityComponents(id);
			_entities.erase(it);
		}

		const std::vector<EntityID>& GetEntities() const
		{
			return _entities;
		}

	private:
		void EraseEntityComponents(EntityID id)
		{
			for (const auto& storage : _storages)
			{
				if (auto instance = storage.lock())
				{
					instance->RemoveComponent(id);
				}
			}
		}

	private:
		TypeRegistry _registry;
		std::vector<std::weak_ptr<IComponentStorage>> _storages;
		std::vector<EntityID> _entities;
	};
}
