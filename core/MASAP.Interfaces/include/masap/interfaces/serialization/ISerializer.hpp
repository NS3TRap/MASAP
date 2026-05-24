#pragma once

#include <string>

namespace masap::interfaces::serialization
{
	template<typename _Ty1, typename _Ty2>
	class ISerializer
	{
	public:
		virtual ~ISerializer() = default;
		virtual _Ty2 Serialize(const _Ty1& data) = 0;
		virtual _Ty1 Deserialize(const _Ty2& data) = 0;
	};
}

