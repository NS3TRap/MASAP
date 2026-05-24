#pragma once

#include <masap/interfaces/analysis/IAnalyzer.hpp>
#include <masap/schemes/NodeMetaData.h>
#include <vector>

using namespace masap::interfaces::analysis;
using namespace masap::schemes;

namespace masap::analyzers::capo
{
	class CAPO : public IAnalyzer<_STD vector<_STD vector<NodeMetaData>>>
	{
	private:
		using vecNodeMetaData = _STD vector<_STD vector<NodeMetaData>>;
	public:
		CAPO() = default;
		~CAPO() = default;
		_STD string Analyze(const vecNodeMetaData&) override;
	};
}