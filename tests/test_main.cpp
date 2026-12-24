#include "test_support.h"
#include <chrono>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;

std::vector<TestCase>& allTests(){
    static std::vector<TestCase> tests;
    return tests;
}

int& failureCount(){
    static int failures = 0;
    return failures;
}

Sandbox::Sandbox(bool withFixture){
    static int number = 0;
    long long stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    previousFolder = fs::current_path();
    folder = fs::temp_directory_path() / ("mse_test_" + std::to_string(stamp) + "_" + std::to_string(number++));
    fs::create_directories(folder);
    if(withFixture){
        fs::copy(testSource("fixture/data"), folder / "data", fs::copy_options::recursive);
    }
    fs::current_path(folder);
}

Sandbox::~Sandbox(){
    std::error_code ignored;
    fs::current_path(previousFolder, ignored);
    fs::remove_all(folder, ignored);
}

fs::path Sandbox::path() const{
    return folder;
}

std::string readText(const fs::path& file){
    std::ifstream in(file, std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string text;
    for(char c : buffer.str()){
        if(c != '\r'){
            text += c;
        }
    }
    return text;
}

void writeText(const fs::path& file, const std::string& text){
    std::ofstream out(file, std::ios::binary);
    out << text;
}

void appendText(const fs::path& file, const std::string& text){
    std::ofstream out(file, std::ios::binary | std::ios::app);
    out << text;
}

fs::path testSource(const std::string& relative){
    return fs::path(TEST_SOURCE_DIR) / relative;
}

// Usage: engine_tests [group]
int main(int argc, char** argv){
    std::string wanted = argc > 1 ? argv[1] : "";
    int ran = 0;
    int failedTests = 0;
    for(const TestCase& test : allTests()){
        if(!wanted.empty() && test.group != wanted){
            continue;
        }
        int before = failureCount();
        try{
            test.body();
        }
        catch(const std::exception& error){
            failureCount()++;
            std::cout << "    FAILED with exception: " << error.what() << "\n";
        }
        bool passed = failureCount() == before;
        std::cout << (passed ? "[ ok ] " : "[FAIL] ") << test.group << "." << test.name << "\n";
        ran++;
        failedTests += passed ? 0 : 1;
    }
    std::cout << ran - failedTests << " of " << ran << " tests passed\n";
    return (ran > 0 && failedTests == 0) ? 0 : 1;
}
