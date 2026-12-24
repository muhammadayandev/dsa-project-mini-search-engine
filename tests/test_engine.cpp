#include "test_support.h"
#include "../include/PathUtil.h"
#include "../include/SearchEngine.h"
#include <map>
namespace fs = std::filesystem;

static int hits(SearchEngine& engine, const std::string& word){
    return (int)engine.searchSingleWord(word, false).size();
}

static std::map<std::string, std::string> readAll(const fs::path& folder){
    std::map<std::string, std::string> files;
    for(const fs::directory_entry& entry : fs::recursive_directory_iterator(folder)){
        if(entry.is_regular_file()){
            files[entry.path().generic_string()] = readText(entry.path());
        }
    }
    return files;
}

TEST(engine, first_start_leaves_every_original_file_unchanged){
    Sandbox sandbox;
    std::map<std::string, std::string> before = readAll("data");
    {
        SearchEngine engine;
        CHECK(engine.initializeSystem());
        CHECK(engine.wasLastSaveSuccessful());
    }
    std::map<std::string, std::string> after = readAll("data");
    CHECK_EQUAL(after.count("data/index.meta"), (size_t)1);
    after.erase("data/index.meta");
    CHECK(before == after);
}

TEST(engine, a_document_from_another_folder_survives_a_restart){
    Sandbox sandbox;
    fs::create_directories("outside");
    writeText("outside/zebra notes.txt", "zebra stripes");
    {
        SearchEngine engine;
        engine.initializeSystem();
        CHECK(engine.addDocument("outside/zebra notes.txt") == AddDocumentResult::Added);
        CHECK_EQUAL(hits(engine, "zebra"), 1);
    }
    CHECK_EQUAL(readText("outside/zebra notes.txt"), std::string("zebra stripes"));
    fs::remove_all("outside");
    SearchEngine engine;
    engine.initializeSystem();
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 7);
    CHECK_EQUAL(hits(engine, "zebra"), 1);
}

TEST(engine, adding_reports_the_reason_and_changes_nothing_on_failure){
    Sandbox sandbox;
    fs::create_directories("outside");
    writeText("outside/doc1_data_structures.txt", "different text");
    writeText("outside/orphan.txt", "mine");
    writeText("data/docs/orphan.txt", "already here but not listed");
    SearchEngine engine;
    engine.initializeSystem();
    std::map<std::string, std::string> before = readAll("data");
    CHECK(engine.addDocument("outside/missing.txt") == AddDocumentResult::FileNotReadable);
    CHECK(engine.addDocument("") == AddDocumentResult::FileNotReadable);
    CHECK(engine.addDocument("outside") == AddDocumentResult::FileNotReadable);
    CHECK(engine.addDocument("outside/doc1_data_structures.txt") == AddDocumentResult::DuplicateName);
    CHECK(engine.addDocument("outside/orphan.txt") == AddDocumentResult::DuplicateName);
    CHECK(!engine.addNewDocument("outside/missing.txt"));
    CHECK(before == readAll("data"));
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 6);
    CHECK(engine.addDocument("data/docs/orphan.txt") == AddDocumentResult::Added);
    CHECK_EQUAL(hits(engine, "listed"), 1);
}

TEST(engine, adding_several_documents_indexes_once){
    Sandbox sandbox;
    fs::create_directories("outside");
    fs::create_directories("other");
    writeText("outside/a.txt", "zebra one");
    writeText("outside/b.txt", "zebra two");
    writeText("other/a.txt", "a second file with the same name");
    std::map<std::string, std::string> originals = readAll("outside");
    {
        SearchEngine engine;
        engine.initializeSystem();
        std::vector<AddDocumentResult> results;
        int calls = 0;
        CHECK(engine.addDocuments({"outside/a.txt", "outside/missing.txt", "other/a.txt", "outside/b.txt", "outside/doc1_data_structures.txt"}, results,
            [&](int, int total){ calls++; return total == 8; }));
        CHECK_EQUAL(calls, 8);
        CHECK_EQUAL((int)results.size(), 5);
        CHECK(results[0] == AddDocumentResult::Added && results[3] == AddDocumentResult::Added);
        CHECK(results[1] == AddDocumentResult::FileNotReadable && results[2] == AddDocumentResult::DuplicateName);
        CHECK(results[4] == AddDocumentResult::FileNotReadable);
        CHECK_EQUAL(hits(engine, "zebra"), 2);
        CHECK_EQUAL(hits(engine, "hash"), 2);
    }
    CHECK(originals == readAll("outside"));

    // One by one must give the same index
    std::string together = readText("data/index.dat");
    Sandbox second;
    fs::create_directories("outside");
    writeText("outside/a.txt", "zebra one");
    writeText("outside/b.txt", "zebra two");
    SearchEngine engine;
    engine.initializeSystem();
    CHECK(engine.addNewDocument("outside/a.txt") && engine.addNewDocument("outside/b.txt"));
    CHECK(readText("data/index.dat") == together);
}

TEST(engine, cancelling_while_adding_leaves_no_trace){
    Sandbox sandbox;
    fs::create_directories("outside");
    writeText("outside/a.txt", "zebra one");
    writeText("data/docs/orphan.txt", "zebra in the folder but not in the list");
    SearchEngine engine;
    engine.initializeSystem();
    std::map<std::string, std::string> before = readAll("data");
    std::vector<AddDocumentResult> results;
    CHECK(!engine.addDocuments({"outside/a.txt", "data/docs/orphan.txt"}, results, [](int done, int){ return done < 7; }));
    CHECK(before == readAll("data"));
    CHECK_EQUAL(hits(engine, "zebra"), 0);
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 6);
    CHECK(engine.addNewDocument("outside/a.txt"));
}

TEST(engine, a_list_that_cannot_be_saved_undoes_the_adding){
    Sandbox sandbox;
    writeText("note.txt", "kiwi");
    SearchEngine engine;
    engine.initializeSystem();
    std::map<std::string, std::string> before = readAll("data");
    fs::create_directories("data/doc_list.txt.tmp/blocked");   // Makes writing the list impossible
    CHECK(engine.addDocument("note.txt") == AddDocumentResult::CopyFailed);
    CHECK(!engine.wasLastSaveSuccessful());
    fs::remove_all("data/doc_list.txt.tmp");
    CHECK(before == readAll("data"));
    CHECK_EQUAL(hits(engine, "kiwi"), 0);
}

TEST(engine, adding_keeps_list_entries_that_cannot_be_read_now){
    Sandbox sandbox;
    writeText("note.txt", "kiwi");
    std::string text = readText("data/docs/doc2_hash_tables.txt");
    fs::remove("data/docs/doc2_hash_tables.txt");
    {
        SearchEngine engine;
        engine.initializeSystem();
        CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 5);
        CHECK(engine.addNewDocument("note.txt"));
    }
    writeText("data/docs/doc2_hash_tables.txt", text);
    SearchEngine engine;
    engine.initializeSystem();
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 7);
    CHECK_EQUAL(hits(engine, "kiwi"), 1);
}

TEST(engine, a_removed_history_can_be_put_back){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    std::string before = readText("data/history.txt");
    std::vector<HistoryEntry> entries = engine.getHistoryStack().getAllFromTop();
    engine.clearSearchHistory();
    CHECK_EQUAL(readText("data/history.txt"), std::string());
    engine.setSearchHistory(entries);
    CHECK_EQUAL(readText("data/history.txt"), before);
    CHECK_EQUAL(engine.getHistoryStack().getSize(), (int)entries.size());
}

TEST(engine, a_document_with_an_accented_name_can_be_added){
    Sandbox sandbox;
    std::string name = "caf\xC3\xA9_\xD8\xA7\xD8\xB1\xD8\xAF\xD9\x88.txt";
    fs::create_directories("outside");
    writeText(PathUtil::toPath("outside/" + name), "espresso");
    {
        SearchEngine engine;
        engine.initializeSystem();
        CHECK(engine.addDocument("outside/" + name) == AddDocumentResult::Added);
    }
    SearchEngine engine;
    engine.initializeSystem();
    CHECK_EQUAL(hits(engine, "espresso"), 1);
}

TEST(engine, rebuild_picks_up_an_edit_in_the_same_session){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    appendText("data/docs/doc1_data_structures.txt", "\nquokka\n");
    CHECK_EQUAL(hits(engine, "quokka"), 0);
    CHECK(engine.rebuildIndex());
    CHECK_EQUAL(hits(engine, "quokka"), 1);
}

TEST(engine, an_edit_made_while_closed_is_noticed_at_start){
    Sandbox sandbox;
    { SearchEngine engine; engine.initializeSystem(); }
    std::string text = readText("data/docs/doc1_data_structures.txt");
    // Same number of words, so only the text itself gives the change away
    text.replace(text.find("Data"), 4, "Wombat");
    writeText("data/docs/doc1_data_structures.txt", text);
    SearchEngine engine;
    engine.initializeSystem();
    CHECK_EQUAL(hits(engine, "wombat"), 1);
}

TEST(engine, a_damaged_index_is_repaired_with_the_same_results){
    Sandbox sandbox;
    std::string whole = readText("data/index.dat");
    for(bool withInfo : {false, true}){
        writeText("data/index.dat", whole);
        fs::remove("data/index.meta");
        if(withInfo){
            SearchEngine engine;
            engine.initializeSystem();
        }
        writeText("data/index.dat", whole.substr(0, whole.size() / 3));
        SearchEngine engine;
        engine.initializeSystem();
        CHECK_EQUAL(engine.getUniqueVocabularyCount(), 233);
        CHECK_EQUAL(hits(engine, "hash"), 2);
        SearchEngine next;
        next.initializeSystem();
        CHECK_EQUAL(next.getUniqueVocabularyCount(), 233);
    }
}

TEST(engine, works_from_any_folder_with_a_chosen_data_folder){
    Sandbox sandbox;
    std::string data = PathUtil::toText(sandbox.path() / "data");
    fs::create_directories("elsewhere");
    fs::current_path("elsewhere");
    SearchEngine engine(data);
    engine.initializeSystem();
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 6);
    CHECK_EQUAL(engine.getDataDirectory(), data);
    CHECK_EQUAL(hits(engine, "hash"), 2);
    CHECK(!fs::exists("data"));
    fs::current_path(sandbox.path());
}

TEST(engine, an_empty_folder_starts_empty_and_accepts_documents){
    Sandbox sandbox(false);
    fs::create_directories("fresh");
    writeText("note.txt", "kiwi");
    SearchEngine engine("fresh");
    CHECK(engine.initializeSystem());
    CHECK_EQUAL(engine.getDocumentManager().getDocumentCount(), 0);
    CHECK(!fs::exists("fresh/doc_list.txt"));
    CHECK(engine.addDocument("note.txt") == AddDocumentResult::Added);
    SearchEngine next("fresh");
    next.initializeSystem();
    CHECK_EQUAL(hits(next, "kiwi"), 1);
}

TEST(engine, progress_counts_every_document){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    std::string seen;
    CHECK(engine.rebuildIndex([&](int done, int total){ seen += std::to_string(done) + "/" + std::to_string(total) + " "; return true; }));
    CHECK_EQUAL(seen, std::string("1/6 2/6 3/6 4/6 5/6 6/6 "));
}

TEST(engine, a_cancelled_rebuild_changes_nothing){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    appendText("data/docs/doc6_sorting_and_searching.txt", "\nquokka\n");
    std::map<std::string, std::string> before = readAll("data");
    CHECK(!engine.rebuildIndex([](int done, int){ return done < 3; }));
    CHECK(before == readAll("data"));
    CHECK_EQUAL(engine.getUniqueVocabularyCount(), 233);
    CHECK_EQUAL(hits(engine, "hash"), 2);
    CHECK_EQUAL(engine.getDocumentManager().getTotalWordsAcrossDocs(), 475);
}

TEST(engine, a_cancelled_start_can_be_repeated){
    Sandbox sandbox;
    SearchEngine engine;
    CHECK(!engine.initializeSystem([](int, int){ return false; }));
    CHECK_EQUAL(engine.getUniqueVocabularyCount(), 0);
    CHECK(engine.initializeSystem());
    CHECK_EQUAL(engine.getUniqueVocabularyCount(), 233);
}

TEST(engine, history_still_works_and_survives_a_restart){
    Sandbox sandbox;
    {
        SearchEngine engine;
        engine.initializeSystem();
        engine.searchSingleWord("heap");
        HistoryEntry removed;
        CHECK(engine.undoLastHistoryEntry(removed));
        CHECK_EQUAL(removed.queryText, std::string("heap"));
        engine.searchSingleWord("trie");
        CHECK(engine.wasLastSaveSuccessful());
    }
    SearchEngine engine;
    engine.initializeSystem();
    CHECK_EQUAL(engine.getHistoryStack().getSize(), 18);
    engine.clearSearchHistory();
    CHECK(engine.getHistoryStack().isEmpty());
}

TEST(engine, a_refused_save_is_reported){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    fs::create_directories("data/history.txt.tmp");
    engine.searchSingleWord("hash");
    CHECK(!engine.wasLastSaveSuccessful());
    fs::remove("data/history.txt.tmp");
    engine.searchSingleWord("hash");
    CHECK(engine.wasLastSaveSuccessful());
}
