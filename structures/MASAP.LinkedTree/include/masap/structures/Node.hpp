#pragma once

namespace masap::structures::linkedtree {

    template<typename _Ty>
    class _Node
    {
    protected:
        _Ty _value;
        size_t _depth;

        size_t _generation;
        bool _alive;

        _Node* _ptrLeft;
        _Node* _ptrRight;
        _Node* _ptrParent;

    public:
        // --- CONSTRUCTORS ---
        _Node(const _Ty& value, _Node* parent = nullptr)
            : _value(value),
            _depth(0),
            _ptrLeft(nullptr),
            _ptrRight(nullptr),
            _ptrParent(parent)
        {
        }

        _Node(const _Ty& value, _Node* left, _Node* right, _Node* parent)
            : _value(value),
            _depth(0),
            _ptrLeft(left),
            _ptrRight(right),
            _ptrParent(parent)
        {
        }

        // --- DESTRUCTOR ---
        ~_Node() = default;

        // --- VALUE ---
        void setValue(const _Ty& value) { _value = value; }

        const _Ty& getValue() const { return _value; }
        _Ty& getValue() { return _value; }

        // --- DEPTH ---
        void setDepth(size_t depth) { _depth = depth; }

        size_t getDepth() const { return _depth; }
        size_t getDepth() { return _depth; }

        // --- LEFT ---
        void setLeft(_Node* left)
        {
            _ptrLeft = left;
            if (left) {
                left->_ptrParent = this;
            }
        }

        _Node* getLeft() { return _ptrLeft; }
        const _Node* getLeft() const { return _ptrLeft; }

        // --- RIGHT ---
        void setRight(_Node* right)
        {
            _ptrRight = right;
            if (right) {
                right->_ptrParent = this;
            }
        }

        _Node* getRight() { return _ptrRight; }
        const _Node* getRight() const { return _ptrRight; }

        // --- PARENT ---
        void setParent(_Node* parent) { _ptrParent = parent; }

        _Node* getParent() { return _ptrParent; }
        const _Node* getParent() const { return _ptrParent; }

        // --- SAFE ITERATOR SUPPORT ---
        size_t generation() const { return _generation; }
        bool alive() const { return _alive; }

        void invalidate()
        {
            _alive = false;
            ++_generation;
        }
    };
}