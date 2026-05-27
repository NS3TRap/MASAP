#pragma once
#include <masap\interfaces\cstructure\CStructure.hpp>
#include <masap/structures/Node.hpp>
#include <functional>
#include <stdexcept>

using namespace masap::interfaces::cstructure;
#define _BINARY_TREE [](const _Ty& a, const _Ty& b) { return a < b; }

namespace masap::structures::linkedtree
{
    template<class _Tree, class _Base = _STD _Iterator_base0>
    class _ConstTreeIterator : public _Base {
    public:
        using iterator_category = _STD bidirectional_iterator_tag;

        using _Nodeptr = typename _Tree::_Nodeptr;
        using value_type = typename _Tree::value_type;
        using difference_type = typename _STD ptrdiff_t;
        using pointer = typename _Tree::const_pointer;
        using reference = const value_type&;


        _Nodeptr current;
        size_t generation;

        _ConstTreeIterator() noexcept : current(nullptr), generation(0) {}

        _ConstTreeIterator(_Nodeptr nodeptr) noexcept
            : current(nodeptr),
            generation(nodeptr ? nodeptr->generation() : 0)
        {
        }

    private:
        bool valid() const
        {
            return current &&
                current->alive() &&
                current->generation() == generation;
        }

        void decay_to_end() const
        {
            const_cast<_ConstTreeIterator*>(this)->current = nullptr;
        }

    public:

        reference operator*() const {
            if (!current)
                throw std::out_of_range("Iterator is null");
            return current->getValue();
        }

        pointer operator->() {
            return &this->current->getValue();
        }

        _ConstTreeIterator& operator++() {
            if (!current) return *this;

            if (current->getRight()) {
                current = current->getRight();
                while (current->getLeft())
                    current = current->getLeft();
            }
            else {
                auto parent = current->getParent();
                while (parent && current == parent->getRight()) {
                    current = parent;
                    parent = parent->getParent();
                }
                current = parent;
            }

            return *this;
        }

        _ConstTreeIterator& operator--() {
            if (!current) return *this;

            if (current->getLeft()) {
                current = current->getLeft();
                while (current->getRight())
                    current = current->getRight();
            }
            else {
                auto parent = current->getParent();
                while (parent && current == parent->getLeft()) {
                    current = parent;
                    parent = parent->getParent();
                }
                current = parent;
            }

            return *this;
        }

        bool operator==(const _ConstTreeIterator& other) const {
            return current == other.current;
        }

        bool operator!=(const _ConstTreeIterator& other) const {
            return current != other.current;
        }
    };

    template<class _Tree>
    class _TreeIterator : public _ConstTreeIterator<_Tree> {
    public:
        using iterator_category = _STD bidirectional_iterator_tag;
        using _Base = _ConstTreeIterator<_Tree>;

        using _Nodeptr = typename _Tree::_Nodeptr;
        using value_type = typename _Tree::value_type;
        using difference_type = typename _STD ptrdiff_t;
        using pointer = typename _Tree::pointer;
        using reference = value_type&;

        using _Base::_Base;

        reference operator*() const { return const_cast<reference>(_Base::operator*()); }
        pointer operator->() { return _STD pointer_traits<pointer>::pointer_to(**this); }

        _TreeIterator& operator++() { _Base::operator++(); return *this; }
        _TreeIterator operator++(int) { _TreeIterator tmp = *this; _Base::operator++(); return tmp; }

        _TreeIterator& operator--() { _Base::operator--(); return *this; }
        _TreeIterator operator--(int) { _TreeIterator tmp = *this; _Base::operator--(); return tmp; }
    };

    /**
     * @brief Шаблонный класс бинарного дерева.
     * @tparam T Тип данных, хранимых в узлах дерева.
     */
    template<typename _Ty>
    class LinkedTree : public CStructure {
    public:
        using value_type = typename _Ty;
        using _Nodeptr = typename _Node<_Ty>*;

        enum InsertDirection {
            LEFT,
            RIGHT
        };

    protected:
        using _lambda = _STD function<bool(_Ty, _Ty)>;
        using _lambda_find = _STD function<bool(_Ty)>;

        _Nodeptr _root; ///< Корень дерева.
        size_t _size; ///< Количество элементов в дереве.
        size_t _depth; ///< Глубина дерева.
        _STD vector<size_t> _depthCounts;
        _lambda _cmp; ///< Компаратор для сравнения элементов.

        /**
         * @brief Рекурсивная функция для удаления всех узлов дерева.
         * @param node — Текущий узел.
         */
        void deleteTree(_Nodeptr node) {
            if (!node) return;

            size_t nodeDepth = node->getDepth();

            deleteTree(node->getLeft());
            deleteTree(node->getRight());
            delete node;

            _size--;
            if (nodeDepth == _depth) {
                _depthCounts[nodeDepth - 1]--;

                // Если последний узел на максимальной глубине
                if (_depthCounts[nodeDepth - 1] == 0) {
                    _depthCounts.pop_back();
                    _depth = _depthCounts.size();
                }
            }
            else {
                _depthCounts[nodeDepth - 1]--;
            }
        }


        void _processSubTree(_Nodeptr node, size_t parent_level) {
            if (!node) return;

            size_t newNodeLevel = parent_level + 1;
            node->setDepth(newNodeLevel);

            // Обновление счетчиков глубины
            if (newNodeLevel > _depth) {
                _depthCounts.push_back(1);
                _depth = newNodeLevel;
            }
            else {
                _depthCounts[newNodeLevel - 1]++;
            }
            _size++;

            _processSubTree(node->getLeft(), newNodeLevel);
            _processSubTree(node->getRight(), newNodeLevel);
        }

    public:
        using iterator = _TreeIterator<LinkedTree<_Ty>>;
        using const_iterator = _ConstTreeIterator<LinkedTree<_Ty>>;
        using pointer = _Ty*;
        using const_pointer = const _Ty*;
        /**
         * @brief Конструктор по умолчанию (бинарное дерево).
         */
        LinkedTree() : LinkedTree(_BINARY_TREE) {}
        /**
         * @brief Конструктор с компаратором.
         */
        LinkedTree(_lambda comparator) : _root(nullptr), _size(0), _depth(0), _cmp(comparator) {}

        /** @brief Деструктор. */
        ~LinkedTree() { clear(); }
        LinkedTree(const LinkedTree&) = delete;
        LinkedTree& operator=(const LinkedTree&) = delete;
        LinkedTree(LinkedTree&& other) noexcept
        {
            _root = other._root;
            _size = other._size;
            _depth = other._depth;
            _depthCounts = std::move(other._depthCounts);
            _cmp = std::move(other._cmp);

            other._root = nullptr;
            other._size = 0;
            other._depth = 0;
        }
        LinkedTree& operator=(LinkedTree&& other) noexcept
        {
            if (this != &other)
            {
                clear();

                _root = other._root;
                _size = other._size;
                _depth = other._depth;
                _depthCounts = std::move(other._depthCounts);
                _cmp = std::move(other._cmp);

                other._root = nullptr;
                other._size = 0;
                other._depth = 0;
            }

            return *this;
        }
        /** @brief Очистка дерева. */
        void clear() {
            deleteTree(_root);
            _root = nullptr;
            _size = 0;
            _depthCounts.clear();
            _depth = 0;
        }

        /** @brief Получение кол-ва узлов. */
        size_t size() const {
            return _size;
        }

        /** @brief Получение глубины дерева. */
        size_t depth() const {
            return _depth;
        }

        iterator root() {
            return iterator(_root);
        }

        const_iterator croot() const {
            return const_iterator(_root);
        }

        bool empty() const {
            return _root == nullptr ? true : false;
        }

        /**
         * @brief Добавляет новый узел в дерево.
         * @param data — Данные для вставки.
         */
        iterator append(_Ty data) {
            if (!_root) {
                _root = new _Node<_Ty>(data);
                _root->setDepth(1);
                _depth = 1;
                _depthCounts.push_back(1);
                _size++;
                return iterator(_root);
            }
            else {
                _Nodeptr current = _root;
                _Nodeptr parent = nullptr;
                size_t newDepth = 0;

                while (current) {
                    parent = current;
                    if (_cmp(data, current->getValue())) {
                        current = current->getLeft();
                    }
                    else {
                        current = current->getRight();
                    }
                }

                // Создание нового узла
                newDepth = parent->getDepth() + 1;
                _Nodeptr newNode = new _Node<_Ty>(data, parent);
                newNode->setDepth(newDepth);

                // Обновление счетчиков глубины
                if (newDepth > _depth) {
                    _depthCounts.push_back(1);
                    _depth = newDepth;
                }
                else {
                    _depthCounts[newDepth - 1]++;
                }

                if (_cmp(data, parent->getValue())) {
                    parent->setLeft(newNode);
                }
                else {
                    parent->setRight(newNode);
                }

                _size++;
                return iterator(newNode);
            }
        }
        /**
         * @brief Вставляет узел в указанное место без учета компаратора.
         * @param parent Узел-родитель, к которому будет добавлен новый узел.
         * @param data Данные для нового узла.
         * @param direction Направление вставки (InsertDirection::LEFT или InsertDirection::RIGHT).
         */
        iterator insert(iterator parent, _Ty data, InsertDirection direction) {
            if (!parent.current) return iterator();

            _Nodeptr oldChild = (direction == LEFT) ? parent.current->getLeft() : parent.current->getRight();
            if (oldChild) {
                deleteTree(oldChild);
            }

            _Nodeptr newNode = new _Node<_Ty>(data, parent.current);
            size_t newDepth;
            if (direction == InsertDirection::LEFT) {
                parent.current->setLeft(newNode);
            }
            else {
                parent.current->setRight(newNode);
            }
            newDepth = parent.current->getDepth() + 1;
            newNode->setDepth(newDepth);

            // Обновление счетчиков глубины
            if (newDepth > _depth) {
                _depthCounts.push_back(1);
                _depth = newDepth;
            }
            else {
                _depthCounts[newDepth - 1]++;
            }

            _size++;
            return iterator(newNode);
        }

        const_iterator insert(iterator parent, _Ty data, InsertDirection direction) const {
            return const_cast<LinkedTree*>(this)->insert(parent, data, direction);
        }

        iterator find(const _Ty& data) {
            _Nodeptr current = _root;
            while (current) {
                if (current->getValue() == data) return iterator(current);
                current = _cmp(data, current->getValue()) ? current->getLeft() : current->getRight();
            }
            return end();
        }

        const_iterator find(const _Ty& data) const {
            return const_cast<LinkedTree*>(this)->find(data);
        }

        /**
         * @brief Ищет узел по переданному компаратору.
         * @param cmp — Функция сравнения, принимающая T и возвращающая bool.
         * @return Найденный узел(итератор) или nullptr.
         */
        iterator find(_lambda_find cmp) {
            _Nodeptr current = _root;
            while (current) {
                if (cmp(current->getValue())) return iterator(current);
                current = cmp(current->getValue()) ? current->getLeft() : current->getRight();
            }
            return end();
        }

        const_iterator find(_lambda_find cmp) const {
            return const_cast<LinkedTree*>(this)->find(cmp);
        }

        _Nodeptr (minNode)(_Nodeptr node) {
            if (!node) return nullptr;
            _Nodeptr minNode = node;

            while (node) {
                if (_cmp(node->getValue(), minNode->getValue())) {
                    minNode = node; // Обновляем минимум
                }
                node = node->getLeft(); // Идем дальше
            }

            return minNode;
        }

        iterator minNode(iterator node) {
            return iterator(minNode(node.current));
        }

        const_iterator (minNode)(iterator node) const {
            return const_cast<LinkedTree*>(this)->minNode(node);
        }

        _Nodeptr (maxNode)(_Nodeptr node) {
            if (!node) return nullptr;
            _Nodeptr maxNode = node;

            while (node) {
                if (_cmp(maxNode->getValue(), node->getValue())) {
                    maxNode = node; // Обновляем максимум
                }
                node = node->getRight(); // Идем дальше
            }

            return maxNode;
        }

        iterator (maxNode)(iterator node) {
            return iterator(maxNode(node.current));
        }

        const_iterator (maxNode)(iterator node) const {
            return const_cast<LinkedTree*>(this)->maxNode(node);
        }

        void remove(_Nodeptr node, bool removeChildren) {
            if (!node) return;

            if (removeChildren) {
                _Nodeptr parent = node->getParent();

                if (parent) {
                    if (parent->getLeft() == node)
                        parent->setLeft(nullptr);
                    else if (parent->getRight() == node)
                        parent->setRight(nullptr);
                }
                else {
                    _root = nullptr;
                }

                deleteTree(node);
                return;
            }

            _Nodeptr parent = node->getParent();

            // CASE 1: leaf
            if (!node->getLeft() && !node->getRight()) {
                if (parent) {
                    if (parent->getLeft() == node)
                        parent->setLeft(nullptr);
                    else
                        parent->setRight(nullptr);
                }
                else {
                    _root = nullptr;
                }

                delete node;
                _size--;
                return;
            }

            // CASE 2: one child (left)
            if (node->getLeft() && !node->getRight()) {
                _Nodeptr child = node->getLeft();

                if (parent) {
                    if (parent->getLeft() == node)
                        parent->setLeft(child);
                    else
                        parent->setRight(child);
                }
                else {
                    _root = child;
                }

                child->setParent(parent);

                delete node;
                _size--;
                return;
            }

            // CASE 3: one child (right)
            if (!node->getLeft() && node->getRight()) {
                _Nodeptr child = node->getRight();

                if (parent) {
                    if (parent->getLeft() == node)
                        parent->setLeft(child);
                    else
                        parent->setRight(child);
                }
                else {
                    _root = child;
                }

                child->setParent(parent);

                delete node;
                _size--;
                return;
            }

            // CASE 4: two children
            _Nodeptr successor = minNode(node->getRight());
            node->setValue(successor->getValue());

            remove(successor, false);
        }

        void remove(const _Ty& data, bool removeChildren = false) {
            iterator it = find(data);
            _Nodeptr node = const_cast<_Nodeptr>(it.current);
            remove(node, removeChildren);
        }

        void remove(_lambda_find cmp, bool removeChildren = false) {
            iterator it = find(cmp);
            _Nodeptr node = const_cast<_Nodeptr>(it.current);
            remove(node, removeChildren);
        }

        iterator begin() { return iterator(minNode(_root)); }
        iterator end() { return iterator(); }
        const_iterator cbegin() { return const_iterator(minNode(_root)); }
        const_iterator cend() { return const_iterator(); }
    };
}

