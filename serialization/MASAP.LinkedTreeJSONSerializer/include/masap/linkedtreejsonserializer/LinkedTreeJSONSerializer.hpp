#pragma once

#include <masap/interfaces/serialization/ISerializer.hpp>
#include <masap/decisiontree/DecisionTree.hpp>
#include <masap/schemes/NodeMetaData.h>

#include <nlohmann/json.hpp>

#include <queue>
#include <unordered_map>
#include <limits>

using namespace masap::structures::linkedtree;
using namespace masap::interfaces::serialization;
using namespace masap::mlmodel::decisiontree;
using namespace masap::schemes;

namespace masap::serialization::linkedtreejsonserializer
{
	class LinkedTreeJSONSerializer : public ISerializer<LinkedTree<_DTNodeData>, nlohmann::json>
	{
	public:
		LinkedTreeJSONSerializer() = default;
		~LinkedTreeJSONSerializer() = default;
		nlohmann::json Serialize(const LinkedTree<_DTNodeData>& data) override;
		LinkedTree<_DTNodeData> Deserialize(const nlohmann::json& data) override;
	private:
		using Nodeptr = typename LinkedTree<_DTNodeData>::_Nodeptr;
		void SerializeNode(const _DTNodeData& nodeData, nlohmann::json& jsonNode);
		_DTNodeData DeserializeNode(const nlohmann::json& jsonNode);
	};
}