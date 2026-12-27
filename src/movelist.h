#pragma once

#include "protocol.h"

// ============================================================================
// 手写单链表 —— 用于游戏回放功能
// 每个节点记录一步棋（行、列、颜色），按落子顺序串成链表。
// 之所以不直接使用 std::list，是为了体现课程"链表"技术点的掌握。
// ============================================================================

// 链表节点：一步棋
struct MoveNode {
    int row;
    int col;
    Protocol::Stone stone;
    MoveNode* next;

    MoveNode(int r, int c, Protocol::Stone s, MoveNode* n = nullptr)
        : row(r), col(c), stone(s), next(n) {}
};

// 单链表：维护头尾指针，便于 O(1) 追加、O(n) 删除尾部
class MoveList {
public:
    MoveList() : head_(nullptr), tail_(nullptr), size_(0) {}
    ~MoveList() { clear(); }

    // 禁止拷贝（链表含裸指针，避免浅拷贝导致重复释放）
    MoveList(const MoveList&) = delete;
    MoveList& operator=(const MoveList&) = delete;

    // 尾部追加一步棋
    void append(int row, int col, Protocol::Stone s);

    // 删除最后一步棋（悔棋用）；空链表返回 false
    bool removeLast();

    // 清空整个链表
    void clear();

    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
    MoveNode* head() const { return head_; }
    MoveNode* tail() const { return tail_; }

    // 取第 index 步（从 0 开始），越界返回 nullptr；回放时顺序遍历用
    const MoveNode* at(int index) const;

private:
    MoveNode* head_;
    MoveNode* tail_;
    int size_;
};
