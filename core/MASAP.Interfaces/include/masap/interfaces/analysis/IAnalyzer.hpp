#pragma once
#include <string>
#include <vector>
#include <masap/interfaces/mlmodel/MLModel.hpp>

using namespace masap::interfaces::mlmodel;

namespace masap::interfaces::analysis
{
    template<typename TData>
    class IAnalyzer
    {
    public:
        virtual ~IAnalyzer() = default;
		virtual _STD string Analyze(const TData& data, const _STD vector<Sample>&) = 0;
    };
}