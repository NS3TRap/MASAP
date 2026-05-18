#pragma once

#include <masap/interfaces/cstructure/IIterator.hpp>

namespace masap::interfaces::cstructure
{
	template<typename ValueType>
	class CStructure
	{
	public:
		using iterator = IIterator<ValueType>;
		using const_iterator = IIterator<const ValueType>;

		virtual ~CStructure() = default;

		// --- Операции над структурой данных ---
		// Вставка элемента в структуру данных
		virtual iterator insert(ValueType) = 0;
		// Вставка элемента в структуру данных по определенной позиции
		virtual iterator insertAt() = 0;
		// Удаление элемента из структуры данных
		virtual iterator remove() = 0;
		// Очистка структуры данных от всех элементов
		virtual void clear() = 0;

		virtual iterator begin() = 0;
		virtual iterator end() = 0;

		virtual const_iterator cbegin() = 0;
		virtual const_iterator cend() = 0;

		// --- Поиск элемента в структуре данных ---
		virtual iterator find(ValueType) = 0;
		virtual const_iterator cfind(ValueType) = 0;
	};
}