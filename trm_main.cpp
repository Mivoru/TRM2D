#include "trm.h"
#include <direct.h>
using namespace std;

int main(int argc, char** argv)
{
  

    _mkdir ("log");
    _mkdir ("results");
    _mkdir ("results/transport");
    trm_main trm;
    #if 0
    try {
    #endif
        string input_file;
        if (argc > 1) {
            input_file = argv[1];
        }
        else {
            //throw trm_error("No input XML specified as program argument.");
            //input_file = "TRMexample10x.xml"; // prechodne pro ladeni
            input_file = "TRM_calcite.xml";
        }
        trm.load_inputs(input_file);
        trm.calculate();
        trm.save_results();
    #if 0
    }
    catch (exception &exc) {
        if (trm.log.is_active) {
            log(WARNINGS) << exc.what();
        }
        cerr << exc.what() << endl;
    }
    catch (trm_error &error) {
        if (trm.log.is_active) {
            log(WARNINGS) << "TRM error: " << error.descr;
        }
        if (error.type == trm_error::PHREEQCRM_CALCULATION) {
            trm.save_results();
        }
        cerr << "TRM error: " << error.descr << endl;
    }
    catch (...) {
        if (trm.log.is_active) {
            log(WARNINGS) << "Unhandled exception";
        }
        cerr << "Unhandled exception" << endl;
    }
    #endif
    return 0;
}
