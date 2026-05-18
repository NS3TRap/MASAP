#pragma once

#include <iterator>

namespace masap::interfaces::cstructure
{
	template<typename ValueType>
	class IIterator : public _STD iterator<_STD input_iterator_tag, ValueType>
	{
	public:
		virtual ~IIterator() = default;

		virtual ValueType& operator*() = 0;
		virtual const ValueType& operator*() const = 0;

		virtual bool operator!=(IIterator const& other) const = 0;
		virtual bool operator==(IIterator const& other) const = 0;

		virtual IIterator& operator++() = 0;
	private:
		ValueType* p;
	};
}