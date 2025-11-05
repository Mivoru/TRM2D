#ifndef TRM_H_INCLUDED
#define TRM_H_INCLUDED

#include "trm_module.h"
#include "trm_trans.h"
#include "trm_react.h"
#include "trm_inout.h"

/**
 * - TRM
 */
class trm_main
{
public:
    trm_main() { progress_value = 0; current_bc_time = 0; }
    ~trm_main() {}

    unsigned get_progress() { return progress_value; } //!< gets current progress value
    unsigned get_current_bc_time() { return current_bc_time; } //!< gets current BC change time
    //!< initializes list of quantities and their units
    void init_quantities(tinyxml2::XMLElement *parent_elem);
    //!< initializes variable by data defined in input XML file
    void init_variable(const std::string& var_name, tinyxml2::XMLElement *var_elem, int bc_time = -1);
    //!< checks component size defined in XML attributes
    void check_cell_count(tinyxml2::XMLElement *comp_elem, unsigned cell_count);
    //!< initializes component by data defined in input XML file
    void init_components(const std::string& tag_name, tinyxml2::XMLElement *parent_elem);
    //!< calculates boundary conditions
    void activate_boundary_conditions();
    //!< calculates transport components
    void calculate();
    //!< loads input data and settings from XML file
    void load_inputs(std::string input_file, bool require_all_comps = true);
    //!< initializes settings by default values
    void set_default_settings();
    //!< saves input data and settings to XML file
    void save_inputs(const std::string &input_file);
    //!< saves results to XML result file and data CSV files
    void save_results();
    void update_porosity(unsigned t_index); //!< pøipravená funkce pro aktualizaci pórovitosti


    transport_module trans;
    reaction_module react;
    log_file log;
    outputter out; //!< output for transport part
    outputter out_react; //!< output for reaction part
    outputter out_phreeq; //!< output done by PhreeqcRM
    outputter_observation out_observation; //!< output for observation points
    std::map<std::string, std::string> quantities;
    tinyxml2::XMLDocument xmldoc; //!< parsed XML document with all settings

private:
    std::string result_file; //!< output file including path
    unsigned progress_value; //!< progress of currently running calculation in percents
    unsigned current_bc_time; //!< boundary conditions change time ID currently used in running calculation

    void init_var_for_bc_times(tinyxml2::XMLElement* parent_elem, std::string var_name); //!< initializes variable for boundary conditions change times
    void serialize_result_file(tinyxml2::XMLElement *root_elem); //!< serializes all output settings
};

#endif // TRM_H_INCLUDED
