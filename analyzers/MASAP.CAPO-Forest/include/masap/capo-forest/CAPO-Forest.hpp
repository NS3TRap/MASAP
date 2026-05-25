#pragma once
#include <masap/capo/CAPO.hpp>

#include <future>
#include <sstream>

using namespace masap::analyzers::capo;

namespace masap::analyzers::capo_forest
{
	class CAPOForest : public IAnalyzer<_STD vector<_STD vector<_STD vector<NodeMetaData>>>>
	{
	private:
		using vec3NodeMetaData = _STD vector<_STD vector<_STD vector<NodeMetaData>>>;
		_STD vector<CAPO> _capoAnalyzers;
	public:
		CAPOForest(size_t numTrees);
		~CAPOForest() = default;
		_STD string Analyze(const vec3NodeMetaData& forest, const _STD vector<Sample>& samples);
	};
}
