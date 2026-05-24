#pragma once

#include <iterator>

namespace masap::interfaces::cstructure
{
	template<class _Structure, class _Node, class _VType, class _TPointer>
	class IIterator
	{
	public:
        using iterator_category = _STD bidirectional_iterator_tag;

        using ptr = _Node;
        using value_type = _VType;
        using difference_type = typename _STD ptrdiff_t;
        using pointer = _TPointer;
        using reference = const value_type&;

        IIterator() noexcept : current() {}
        IIterator(ptr nodeptr) noexcept : current(nodeptr) {}
        virtual ~IIterator() = default;

        virtual reference operator*() const = 0;
        virtual pointer operator->() const = 0;

        virtual IIterator& operator++() = 0;
        virtual IIterator operator++(int) = 0;

        virtual IIterator& operator--() = 0;
        virtual IIterator operator--(int) = 0;

        virtual bool operator==(const IIterator& other) const = 0;
        virtual bool operator!=(const IIterator& other) const = 0;
	};
}