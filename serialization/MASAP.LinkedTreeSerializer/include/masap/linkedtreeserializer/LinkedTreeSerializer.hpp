#pragma once

#include <masap/interfaces/serialization/ISerializer.hpp>
#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/schemes/NodeMetaData.h>

#include <vector>
#include <queue>
#include <unordered_map>
#include <limits>

using namespace masap::structures::linkedtree;
using namespace masap::interfaces::serialization;
using namespace masap::mlmodel::decisiontree;
using namespace masap::schemes;

namespace masap::serialization::linkedtreeserializer
{
	class LinkedTreeSerializer : public ISerializer<LinkedTree<_DTNodeData>, _STD vector<_STD vector<NodeMetaData>>>
	{
	public:
		LinkedTreeSerializer() = default;
		~LinkedTreeSerializer() = default;
        _STD vector<_STD vector<NodeMetaData>> Serialize(const LinkedTree<_DTNodeData>& data) override;
        LinkedTree<_DTNodeData> Deserialize(const _STD vector<_STD vector<NodeMetaData>>& data) override;
	};
}