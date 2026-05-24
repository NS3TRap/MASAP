#pragma once

namespace masap::schemes {
    struct NodeMetaData
    {
        size_t id;
        bool isLeaf;
        int featureIndex;
        double threshold;
        int predictedClass;

        size_t leftChild;
        size_t rightChild;
        size_t depth;
    };
}
