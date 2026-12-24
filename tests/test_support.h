#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

// A very small test framework, so the engine tests need no extra library.

#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct TestCase{
    std::string group;
    std::string name;
    std::function<void()> body;
};

std::vector<TestCase>& allTests();
int& failureCount();

struct TestRegistrar{
    TestRegistrar(const char* group, const char* name, std::function<void()> body){
        allTests().push_back({group, name, body});
    }
};

#define TEST(group, name) \
    static void test_##group##_##name(); \
    static TestRegistrar registrar_##group##_##name(#group, #name, test_##group##_##name); \
    static void test_##group##_##name()

#define CHECK(condition) \
    do{ \
        if(!(condition)){ \
            failureCount()++; \
            std::cout << "    FAILED " << __FILE__ << ":" << __LINE__ << "  " << #condition << "\n"; \
        } \
    }while(false)

#define CHECK_EQUAL(actual, expected) \
    do{ \
        auto actualValue = (actual); \
        auto expectedValue = (expected); \
        if(!(actualValue == expectedValue)){ \
            failureCount()++; \
            std::cout << "    FAILED " << __FILE__ << ":" << __LINE__ << "  " << #actual \
                      << "\n      got:      " << actualValue << "\n      expected: " << expectedValue << "\n"; \
        } \
    }while(false)

// A private folder under the system temp folder. It becomes the working folder
// and is removed afterwards, so tests never touch the project's real data.
class Sandbox{
private:
    std::filesystem::path previousFolder;
    std::filesystem::path folder;

public:
    explicit Sandbox(bool withFixture = true);
    ~Sandbox();
    std::filesystem::path path() const;
};

std::string readText(const std::filesystem::path& file);   // line endings normalised to \n
void writeText(const std::filesystem::path& file, const std::string& text);
void appendText(const std::filesystem::path& file, const std::string& text);
std::filesystem::path testSource(const std::string& relative);

#endif
