#pragma once

#include <masap/interfaces/analysis/IAnalyzer.hpp>

using namespace masap::interfaces::analysis;

namespace masap::analyzers::capo
{
	class CAPO : public IAnalyzer< >
	{
	public:
		CAPO() = default;
		~CAPO() = default;
		_STD string Analyze(const  ) override;
	};
}