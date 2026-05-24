#pragma once
#include <string>

namespace masap::interfaces::analysis
{
    template<typename TData>
    class IAnalyzer
    {
    public:
        virtual ~IAnalyzer() = default;
		virtual _STD string Analyze(const TData& data) = 0;
    };
}