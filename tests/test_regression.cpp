// The current engine must behave exactly like the original one.
// The files in golden/ were recorded from the original, unmodified sources.
#include "test_support.h"
#include "regression_dump.h"
#include <sstream>

static void compareWithGolden(const std::string& actual, const std::string& goldenFile){
    std::stringstream got(actual);
    std::stringstream expected(readText(testSource("golden/" + goldenFile)));
    std::string gotLine, expectedLine;
    int line = 0;
    int differences = 0;
    while(true){
        bool haveGot = (bool)std::getline(got, gotLine);
        bool haveExpected = (bool)std::getline(expected, expectedLine);
        if(!haveGot && !haveExpected){
            break;
        }
        line++;
        if(haveGot != haveExpected || gotLine != expectedLine){
            if(++differences <= 5){
                std::cout << "    " << goldenFile << " line " << line << "\n      got:      " << gotLine
                          << "\n      original: " << expectedLine << "\n";
            }
            if(haveGot != haveExpected){
                break;
            }
        }
    }
    CHECK_EQUAL(differences, 0);
    CHECK(line > 100);
}

static std::string dumpEngine(int maxWords){
    SearchEngine engine;
    engine.initializeSystem();
    std::stringstream out;
    regression::dump(engine, out, maxWords);
    return out.str();
}

TEST(regression, results_from_the_saved_index){
    Sandbox sandbox;
    compareWithGolden(dumpEngine(1000), "original_saved_index.txt");
}

TEST(regression, results_from_a_fresh_index){
    Sandbox sandbox;
    std::filesystem::remove("data/index.dat");
    compareWithGolden(dumpEngine(1000), "original_fresh_index.txt");
}

TEST(regression, fresh_index_file_is_identical){
    Sandbox sandbox;
    std::filesystem::remove("data/index.dat");
    SearchEngine engine;
    engine.initializeSystem();
    // The hash uses unsigned long, which is 32-bit on Windows, so the original engine
    // writes the same words in a different order there. Each system has its own reference.
    std::string reference = sizeof(unsigned long) == 4 ? "golden/original_fresh_index_windows.dat" : "golden/original_fresh_index.dat";
    CHECK(readText("data/index.dat") == readText(testSource(reference)));
}

TEST(regression, results_on_a_generated_collection){
    Sandbox sandbox(false);
    std::filesystem::create_directories("data/docs");
    regression::writeSyntheticCollection("data", 60, 120, 500);
    compareWithGolden(dumpEngine(90), "original_generated.txt");
    CHECK(readText("data/index.dat") == readText(testSource("golden/original_generated_index.dat")));
}

TEST(regression, repeated_words_keep_their_original_order_of_documents){
    Sandbox sandbox;
    SearchEngine engine;
    engine.initializeSystem();
    std::vector<SearchResult> results = engine.searchSingleWord("search", false);
    CHECK_EQUAL((int)results.size(), 6);
    for(int i = 0; i + 1 < (int)results.size(); i++){
        bool ordered = results[i].score > results[i + 1].score
            || (results[i].score == results[i + 1].score && results[i].docId < results[i + 1].docId);
        CHECK(ordered);
    }
}
