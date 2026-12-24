#include "test_support.h"
#include "../include/DocumentManager.h"
#include "../include/FileManager.h"
#include "../include/PathUtil.h"
namespace fs = std::filesystem;

TEST(documents, loading_reports_the_reason){
    Sandbox sandbox;
    DocumentManager docs;
    CHECK(docs.loadDocument("data/docs/doc1_data_structures.txt") == DocumentLoadResult::Loaded);
    CHECK(docs.loadDocument("data/docs/doc1_data_structures.txt") == DocumentLoadResult::DuplicateName);
    CHECK(docs.loadDocument("data/docs/missing.txt") == DocumentLoadResult::FileNotReadable);
    CHECK(docs.loadDocument("data/docs") == DocumentLoadResult::FileNotReadable);
    CHECK_EQUAL(docs.getDocumentCount(), 1);
}

TEST(documents, reload_picks_up_edits_and_keeps_ids){
    Sandbox sandbox;
    DocumentManager docs;
    docs.loadDocument("data/docs/doc2_hash_tables.txt");
    docs.loadDocument("data/docs/doc3_trees_and_tries.txt");
    int before = docs.getDocumentById(1)->totalWords;
    appendText("data/docs/doc2_hash_tables.txt", "\nquokka wombat\n");
    CHECK_EQUAL(docs.reloadFromDisk(), 0);
    CHECK_EQUAL(docs.getDocumentById(1)->totalWords, before + 2);
    CHECK_EQUAL(docs.getDocumentById(2)->fileName, std::string("doc3_trees_and_tries.txt"));
}

TEST(documents, reload_keeps_the_text_of_a_file_that_disappeared){
    Sandbox sandbox;
    DocumentManager docs;
    docs.loadDocument("data/docs/doc2_hash_tables.txt");
    std::string text = docs.getDocumentById(1)->content;
    fs::remove("data/docs/doc2_hash_tables.txt");
    CHECK_EQUAL(docs.reloadFromDisk(), 1);
    CHECK(docs.getDocumentById(1)->content == text);
}

TEST(documents, fingerprint_changes_with_content_and_order){
    Sandbox sandbox;
    DocumentManager a, b, c;
    a.loadDocument("data/docs/doc1_data_structures.txt");
    a.loadDocument("data/docs/doc2_hash_tables.txt");
    b.loadDocument("data/docs/doc2_hash_tables.txt");
    b.loadDocument("data/docs/doc1_data_structures.txt");
    c.loadDocument("data/docs/doc1_data_structures.txt");
    c.loadDocument("data/docs/doc2_hash_tables.txt");
    CHECK(a.getContentFingerprint() == c.getContentFingerprint());
    CHECK(a.getContentFingerprint() != b.getContentFingerprint());
    appendText("data/docs/doc2_hash_tables.txt", "x");
    c.reloadFromDisk();
    CHECK(a.getContentFingerprint() != c.getContentFingerprint());
}

TEST(documents, names_with_accents_and_other_scripts){
    Sandbox sandbox;
    std::string name = "r\xC3\xA9sum\xC3\xA9_\xD8\xA7\xD8\xB1\xD8\xAF\xD9\x88.txt";   // "résumé_اردو.txt" in UTF-8
    writeText(PathUtil::toPath("data/docs/" + name), "alpha beta");
    CHECK_EQUAL(PathUtil::toText(PathUtil::toPath(name)), name);
    DocumentManager docs;
    CHECK(docs.loadDocument("data/docs/" + name) == DocumentLoadResult::Loaded);
    CHECK_EQUAL(docs.getDocumentById(1)->fileName, name);
    FileManager files;
    CHECK(files.saveDocumentList({name}));
    CHECK_EQUAL(files.loadDocumentList()[0], name);
}

static bool loadsIndex(int documents, int totalWords){
    FileManager files;
    HashTable table;
    Trie trie;
    bool loaded = files.loadIndexFromFile(table, trie, documents, totalWords);
    if(!loaded){
        CHECK_EQUAL(table.getUniqueWordCount(), 0);
        CHECK(trie.getSuggestions("a").empty());
    }
    return loaded;
}

TEST(storage, original_index_file_is_accepted){
    Sandbox sandbox;
    CHECK(loadsIndex(6, 475));
    CHECK(loadsIndex(6, -1));
    CHECK(!loadsIndex(5, 475));
    CHECK(!loadsIndex(6, 474));
}

TEST(storage, every_shortened_index_is_rejected){
    Sandbox sandbox;
    std::string whole = readText("data/index.dat");
    int accepted = 0;
    for(size_t length = 0; length < whole.size(); length += (length + 60 < whole.size() ? 23 : 1)){
        writeText("data/index.dat", whole.substr(0, length));
        if(loadsIndex(6, 475)){
            accepted++;
            std::cout << "    accepted at " << length << " of " << whole.size() << "\n";
        }
    }
    CHECK_EQUAL(accepted, 0);
}

TEST(storage, damaged_values_are_rejected){
    Sandbox sandbox;
    std::string header = "DOC_COUNT 6\nWORD_COUNT 1\n";
    for(const char* line : {"word 1 2 2000000000 1 2\n", "word 1 -1 -1\n", "word 9 1 1 0\n", "word 0 1 1 0\n",
                            "word 1 1 1 -4\n", "word one 1 1 0\n", "word 1 3 1 0\n", "word 1 2 2 5 5\n", "word 1 1 1 0", "word 2 1 1 0\nword 2 1 1 5\n", "garbage\n", ""}){
        writeText("data/index.dat", header + line);
        CHECK(!loadsIndex(6, -1));
    }
    writeText("data/index.dat", header + "word 1 1 1 0\n");
    CHECK(loadsIndex(6, -1));
    writeText("data/index.dat", std::string("\0\x01\xFF\xFE", 4));
    CHECK(!loadsIndex(6, -1));
}

TEST(storage, index_info_detects_any_change){
    Sandbox sandbox;
    FileManager files;
    CHECK(!files.isIndexCurrent(42));
    CHECK(files.saveIndexInfo(42));
    CHECK(files.isIndexCurrent(42));
    CHECK(!files.isIndexCurrent(43));
    appendText("data/index.dat", " ");
    CHECK(!files.isIndexCurrent(42));
    CHECK(files.saveIndexInfo(42));
    writeText("data/index.meta", "INDEX_META 1\nDOCUMENTS 42\n");
    CHECK(!files.isIndexCurrent(42));
}

TEST(storage, a_failed_save_leaves_the_old_file_alone){
    Sandbox sandbox;
    std::string before = readText("data/history.txt");
    fs::create_directories("data/history.txt.tmp");       // makes writing the temporary file impossible
    HistoryStack history;
    FileManager files;
    CHECK(!files.saveHistoryToFile(history));
    CHECK(readText("data/history.txt") == before);
    files.setDataDirectory("nowhere/at/all");
    CHECK(!files.saveHistoryToFile(history));
}

TEST(storage, saving_leaves_no_temporary_files){
    Sandbox sandbox;
    HistoryStack history;
    FileManager files;
    files.loadHistoryFromFile(history);
    CHECK_EQUAL(history.getSize(), 17);
    std::string before = readText("data/history.txt");
    CHECK(files.saveHistoryToFile(history));
    CHECK(files.saveDocumentList({"a.txt"}));
    CHECK(readText("data/history.txt") == before);
    for(const fs::directory_entry& entry : fs::directory_iterator("data")){
        CHECK(entry.path().extension() != ".tmp");
    }
}
