#include "gtest/gtest.h"
#include <masap/structures/LinkedTree.hpp>

using namespace masap::structures::linkedtree;

TEST(TreeTest, AppendAndSize) {
    LinkedTree<int> tree;
    EXPECT_EQ(tree.size(), 0);

    tree.append(10);
    EXPECT_EQ(tree.size(), 1);

    tree.append(5);
    tree.append(15);
    EXPECT_EQ(tree.size(), 3);
}

TEST(TreeTest, FindExistingElement) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);

    auto it = tree.find(10);
    EXPECT_NE(it, tree.end());
    EXPECT_EQ(*it, 10);
}

TEST(TreeTest, FindNonExistingElement) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);

    auto it = tree.find(7);
    EXPECT_EQ(it, tree.end());
}

TEST(TreeTest, RemoveElement) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(12);
    EXPECT_EQ(tree.size(), 4);

    tree.remove(5);
    EXPECT_EQ(tree.size(), 3);
    EXPECT_EQ(tree.find(5), tree.end());
}

TEST(TreeTest, TreeDepth) {
    LinkedTree<int> tree;
    EXPECT_EQ(tree.depth(), 0);

    tree.append(10);
    EXPECT_EQ(tree.depth(), 1);

    tree.append(5);
    tree.append(15);
    EXPECT_EQ(tree.depth(), 2);

    tree.append(3);
    EXPECT_EQ(tree.depth(), 3);
}

TEST(TreeTest, IteratorTraversal) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);

    auto it = tree.begin();
    EXPECT_EQ(*it, 5);
    ++it;
    EXPECT_EQ(*it, 10);
    ++it;
    EXPECT_EQ(*it, 15);
    ++it;
    EXPECT_EQ(it, tree.end());
}

TEST(TreeTest, ClearTree) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    EXPECT_EQ(tree.size(), 3);

    tree.clear();
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(tree.depth(), 0);
    EXPECT_EQ(tree.find(10), tree.end());
}

TEST(TreeTest, InsertNodeAtSpecificLocation) {
    LinkedTree<int> tree;
    tree.append(10);

    auto root = tree.find(10);
    tree.insert(root, 5, LinkedTree<int>::InsertDirection::LEFT);
    tree.insert(root, 15, LinkedTree<int>::InsertDirection::RIGHT);

    EXPECT_EQ(tree.size(), 3);
    EXPECT_NE(tree.find(5), tree.end());
    EXPECT_NE(tree.find(15), tree.end());
}

TEST(TreeTest, FindUsingCustomComparator) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);

    auto cmp = [](int val) { return val == 15; };
    auto it = tree.find(cmp);
    EXPECT_NE(it, tree.end());
    EXPECT_EQ(*it, 15);
}

TEST(TreeTest, RemoveLeafNode) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(12);
    EXPECT_EQ(tree.size(), 4);

    tree.remove(12);
    EXPECT_EQ(tree.size(), 3);
    EXPECT_EQ(tree.find(12), tree.end());
}

TEST(TreeTest, RemoveNodeWithOneChild) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(12);

    tree.remove(15);
    EXPECT_EQ(tree.size(), 3);
    EXPECT_EQ(tree.find(15), tree.end());
    EXPECT_NE(tree.find(12), tree.end());
}

TEST(TreeTest, RemoveNodeWithTwoChildren) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(12);
    tree.append(18);

    tree.remove(15);
    EXPECT_EQ(tree.size(), 4);
    EXPECT_EQ(tree.find(15), tree.end());
    EXPECT_NE(tree.find(12), tree.end());
    EXPECT_NE(tree.find(18), tree.end());
}

TEST(TreeTest, MinMaxFunctions) {
    LinkedTree<int> tree;
    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(3);
    tree.append(18);

    EXPECT_EQ(*(tree.minNode(tree.root())), 3);
    EXPECT_EQ(*(tree.maxNode(tree.root())), 18);
}

TEST(TreeTest, EmptyTreeBehavior) {
    LinkedTree<int> tree;
    EXPECT_EQ(tree.size(), 0);
    EXPECT_EQ(tree.depth(), 0);
    EXPECT_EQ(tree.find(10), tree.end());
}

TEST(TreeTest, CustomComparator) {
    auto reverseComparator = [](int a, int b) { return a > b; };
    LinkedTree<int> tree(reverseComparator);

    tree.append(10);
    tree.append(5);
    tree.append(15);
    tree.append(20);

    EXPECT_EQ(*tree.begin(), 20);
}

TEST(TreeTest, UseAfterFree_DetectedBySanitizer) {
    LinkedTree<int> tree;

    auto a = tree.append(10);
    auto b = tree.append(5);

    tree.insert(b, 3, LinkedTree<int>::LEFT);
    tree.insert(b, 7, LinkedTree<int>::RIGHT);

    tree.remove(b.current, true);

    // ? намеренно используем потенциально мёртвый указатель
    volatile int x = b.current->getValue();
    (void)x;
}