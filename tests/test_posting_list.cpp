#include "test_support.h"
#include "../include/PostingList.h"
#include <sstream>

static std::string describe(const PostingList& list){
    std::stringstream out;
    out << list.getDocCount() << ":";
    for(PostingNode* n = list.getHead(); n != nullptr; n = n->next){
        out << " " << n->docId << "x" << n->frequency << "(";
        for(int p : n->positions){ out << p << ","; }
        out << ")";
    }
    return out.str();
}

TEST(posting_list, documents_in_increasing_order){
    PostingList list;
    list.addOccurrence(1, 0);
    list.addOccurrence(1, 5);
    list.addOccurrence(3, 2);
    CHECK_EQUAL(describe(list), std::string("2: 1x2(0,5,) 3x1(2,)"));
}

TEST(posting_list, documents_in_any_order_are_never_duplicated){
    PostingList list;
    list.addOccurrence(5, 0);
    list.addOccurrence(2, 1);
    list.addOccurrence(5, 2);
    list.addOccurrence(9, 3);
    list.addOccurrence(2, 4);
    list.addOccurrence(7, 5);
    list.addOccurrence(7, 6);
    CHECK_EQUAL(describe(list), std::string("4: 5x2(0,2,) 2x2(1,4,) 9x1(3,) 7x2(5,6,)"));
}

TEST(posting_list, loaded_and_added_entries_mix){
    PostingList list;
    list.addLoadedNode(4, 2, {1, 8});
    list.addLoadedNode(2, 1, {3});
    list.addOccurrence(4, 9);
    list.addOccurrence(6, 0);
    CHECK_EQUAL(describe(list), std::string("3: 4x3(1,8,9,) 2x1(3,) 6x1(0,)"));
}

TEST(posting_list, can_be_reused_after_clear){
    PostingList list;
    list.addOccurrence(8, 1);
    list.clear();
    CHECK_EQUAL(describe(list), std::string("0:"));
    list.addOccurrence(1, 2);
    list.addOccurrence(2, 3);
    CHECK_EQUAL(describe(list), std::string("2: 1x1(2,) 2x1(3,)"));
}

TEST(posting_list, zero_and_negative_ids_behave){
    PostingList list;
    list.addOccurrence(-5, 1);
    list.addOccurrence(-5, 2);
    list.addOccurrence(-7, 3);
    list.addOccurrence(0, 4);
    list.addOccurrence(-7, 5);
    CHECK_EQUAL(describe(list), std::string("3: -5x2(1,2,) -7x2(3,5,) 0x1(4,)"));
}
