// Records the reference results. This was compiled once against the ORIGINAL,
// unmodified engine. Run it again only if the expected results change on purpose.
// Usage: record_baseline <output file> <max words>   (run in the folder that contains data/)
#include <cstdlib>
#include "regression_dump.h"

int main(int argc, char** argv){
    if(argc < 3){
        return 1;
    }
    SearchEngine engine;
    engine.initializeSystem();
    std::ofstream out(argv[1]);
    regression::dump(engine, out, std::atoi(argv[2]));
    return out.good() ? 0 : 1;
}
