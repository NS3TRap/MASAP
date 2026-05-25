#pragma once

namespace masap::interfaces::cstructure
{
	class CStructure
	{
	public:
		virtual ~CStructure() = default;
		bool empty() const;
	};
}