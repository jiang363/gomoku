#include "movelist.h"

void MoveList::append(int row, int col, Protocol::Stone s) {
    MoveNode* node = new MoveNode(row, col, s);
    if (tail_) {
        tail_->next = node;
        tail_ = node;
    } else {
        head_ = tail_ = node;
    }
    ++size_;
}

bool MoveList::removeLast() {
    if (!head_) {
        return false;
    }
    if (head_ == tail_) {
        // 只有一个节点
        delete head_;
        head_ = tail_ = nullptr;
    } else {
        // 找到倒数第二个节点
        MoveNode* p = head_;
        while (p->next != tail_) {
            p = p->next;
        }
        delete tail_;
        tail_ = p;
        tail_->next = nullptr;
    }
    --size_;
    return true;
}

void MoveList::clear() {
    MoveNode* p = head_;
    while (p) {
        MoveNode* next = p->next;
        delete p;
        p = next;
    }
    head_ = tail_ = nullptr;
    size_ = 0;
}

const MoveNode* MoveList::at(int index) const {
    if (index < 0 || index >= size_) {
        return nullptr;
    }
    MoveNode* p = head_;
    for (int i = 0; i < index; ++i) {
        p = p->next;
    }
    return p;
}
