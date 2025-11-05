#ifndef TRM_MODULE_H_INCLUDED
#define TRM_MODULE_H_INCLUDED

#define ARMA_DONT_USE_SUPERLU // for this moment
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <list>
#include <map>
#include <chrono>
#include <memory>
#include <armadillo>
#include "tinyxml2.h"
#include "PhreeqcRM.h"
#include "IPhreeqcPhast.h"
// header files needed for cxxStorageBin used in set_mapping are not in PhreeqcRM installed header files
// they were copied to phreeqcrm_src/ from phreeqcrm-3.3.12-12704/src/IPhreeqcPhast/IPhreeqc/phreeqcpp/
#include "phreeqcrm_src/Phreeqc.h"
#include "trm_inout.h"

#ifdef _MSC_VER
   #include <numeric>
   #undef min
   #undef max
#endif

// typedef long long integer;
// typedef unsigned long long unsigned_integer;

/**
 * - component with data of double type
 */
class component
{
public:
    component() { default_value = 0.0; clustering_coeff = std::numeric_limits<double>::quiet_NaN(); }
    void set_values(const std::string& id, const std::string& name, const std::string& type, const std::string& data_type, const std::string& quantity_id, const arma::vec& vec); //!< sets component metadata and data
    void set_metadata(const std::string& id, const std::string& name, const std::string& type, const std::string& data_type, const std::string& quantity_id); //!< sets component metadata
    void copy_metadata(component& comp); //!< copies metadata from another component
    std::string get_id() { return id; }
    void set_id(std::string id) { this->id = id; }
    double get_time() { return time; }
    void set_time(double time) { this->time = time; }
    std::string get_name() { return name; }
    void set_name(std::string name) { this->name = name; }
    std::string get_type() { return type; }
    void set_type(std::string type) { this->type = type; }
    std::string get_data_type() { return data_type; }
    void set_data_type(std::string data_type) { this->data_type = data_type; }
    double get_clustering_coeff() { return clustering_coeff; }
    void set_clustering_coeff(double coeff) { clustering_coeff = coeff; }
    std::string get_input_file_name() { return input_file_name; }
    std::string get_quantity_id() { return quantity_id; }
    void set_quantity_id(std::string quantity_id) { this->quantity_id = quantity_id; }
    void set_default_value(double value) { default_value = value; } //!< sets default value
    void set_column_in_csv_file(std::string column) { column_in_csv_file = column; } //!< sets column in CSV output file
    arma::mat get_data(bool required = true); //!< gets dense data
    void set_data(arma::mat data_to_set, bool set_new, bool resize = false); //!< sets dense data
    arma::sp_mat get_data_sparse(); //!< gets sparse data
    void set_data_sparse(arma::sp_mat data_to_set, bool set_new, bool resize = false); //!< sets sparse data
    void set_matrix_cell(unsigned row, unsigned col, double value); //!< set one value in matrix
    virtual void set_size(unsigned new_nrows, unsigned new_ncols); //!< resizes data without preserving values
    virtual void resize(unsigned new_nrows, unsigned new_ncols); //!< resizes data with preserving values
    void resize_vector(unsigned old_nrows, unsigned old_ncols, unsigned new_nrows, unsigned new_ncols); //!< resizes vector filling the grid
    virtual bool is_sparse_type();
    virtual bool is_empty();
    double get_constant_value();
    arma::vec init_from_string_inner(std::string values, const std::string& data_type, const std::string& directory,
        const std::string& var_name, const std::string& type_id, unsigned ncells, outputter *output,
        double clustering_coeff, const std::vector<unsigned>& fill_indexes = std::vector<unsigned>(),
        const std::string &component_name = ""); //!< sets data from string
    virtual void init_from_string(std::string values, const std::string& data_type, const std::string& directory,
        const std::string& var_name, const std::string& type_id, unsigned nrows, unsigned ncols, outputter *output,
        double clustering_coeff, const std::vector<unsigned>& fill_indexes = std::vector<unsigned>()); //!< sets data from string
    virtual void serialize(const std::string& file_name, tinyxml2::XMLElement *parent_elem, outputter *output, const std::string& csv_subdir, const std::string& csv_or_xml_output, const std::string &tag_name = "Component", int bc_time = -1, bool delete_existing_elem = true); //!< serializes component and its data
    void change_to_vector(); //!< sets type to vector

protected:
    std::string id;
    std::string name;
    std::string type;
    std::string data_type;
    std::string quantity_id;
    std::string column_in_csv_file; //!< position of this component within columns of exported CSV file; if empty, it is not defined
    double time; //!< time which is component related to
    double clustering_coeff; //!< coefficient used for clustering of this component
    std::string input_file_name; //!< name of file which component data was loaded from

private:
    arma::sp_mat data_sparse;
    arma::mat data;
    double default_value; //!< value of items used when data are extended
};

/**
 * - component with data of int type
 */
class component_int : public component
{
public:
    component_int() { default_value = 0; clustering_coeff = std::numeric_limits<int>::quiet_NaN(); }
    void set_default_value(int value) { default_value = value; } //!< sets default value
    arma::imat get_data(bool required = true); //!< gets dense data
    void set_data(arma::imat data_to_set, bool set_new, bool resize = false); //!< sets dense data
    arma::sp_imat get_data_sparse(); //!< gets sparse data
    void set_data_sparse(arma::sp_imat data_to_set, bool set_new, bool resize = false); //!< sets sparse data
    void set_from_double_component(component &comp); //!< sets the component by values in component with double data
    virtual void set_size(unsigned new_nrows, unsigned new_ncols); //!< resizes data without preserving values
    virtual void resize(unsigned new_nrows, unsigned new_ncols); //!< resizes data with preserving values
    virtual bool is_sparse_type();
    virtual bool is_empty();
    int get_constant_value();
    virtual void init_from_string(std::string values, const std::string& data_type, const std::string& directory,
        const std::string& var_name, const std::string& type_id, unsigned nrows, unsigned ncols, outputter *output,
        double clustering_coeff, const std::vector<unsigned>& fill_indexes = std::vector<unsigned>()); //!< sets data from string
    virtual void serialize(const std::string& file_name, tinyxml2::XMLElement *parent_elem, outputter *output, const std::string &csv_subdir,
        const std::string &csv_or_xml_output, const std::string &tag_name = "Component", int bc_time = -1, bool delete_existing_elem = true); //!< serializes component and its data

private:
    void set_matrix_cell(unsigned row, unsigned col, int value); //!< set one value in matrix

    arma::sp_imat data_sparse;
    arma::imat data;
    int default_value; //!< value of items used when data are extended
};

/**
 * - base for TRM module
 **/
class trm_module
{
public:
    trm_module() { enabled_state = ENABLED; is_time_init_end = false; use_all_times_in_csv = true; }
    virtual ~trm_module() {}
    double get_time_init() { return time_init; } //!< gets initial time
    unsigned get_time_init_id() { return time_init_id; } //!< gets initial time index
    double get_time_step(unsigned bc_change_time) { return bc_times_steps[bc_change_time]; } //!< gets time step for given boundary condition change time
    void set_time(unsigned ID, double init, double end);
    void set_time_init_id(); //!< determines ID of first time step
    void set_time_end_id(); //!< determines ID of last time step
    std::map<unsigned, double> get_time_steps() { return bc_times_steps; } //!< gets time steps for all BC change times
    void set_time_steps(std::map<unsigned, double> steps); //!< sets boundary conditions change times and steps for them
    //!< returns true if given time ID is in boundary conditions change times
    bool is_bc_change_time(unsigned time) { return bc_times_steps.find(time) != bc_times_steps.end(); }
    void set_metadata(const std::string& name, const std::string& version); //!< sets module name and version
    std::string get_name() { return name; } //!< gets module name
    std::string get_version() { return version; } //!< gets module version
    std::string get_type() { return type; } //!< gets module type
    std::string get_next_config() { return next_config; } //!< gets name of next configuration file
    unsigned get_time_unit() { return time_unit; } //!< gets time unit ID
    void set_use_all_times_in_csv(bool use_all) { use_all_times_in_csv = use_all; } //!< determines ID of last time step
    bool get_use_all_times_in_csv() { return use_all_times_in_csv; } //!< gets if CSV files contain all times
    unsigned get_nrows() { return nrows; } //!< get number of rows
    unsigned get_ncols() { return ncols; } //!< get number of columns
    unsigned get_cell_count(const std::string& var_name = ""); //!< gets number of cells for a variable
    virtual void set_grid_size(unsigned nrows, unsigned ncols) = 0; //!< sets number of cells
    enum module_state { ENABLED, DISABLED, DISABLED_CALCULATION }; //!< state of module - whether it parts will be used
    bool has_state(module_state state) { return state == enabled_state; } //!< checks if the module is in a state
    void set_state(module_state state) { enabled_state = state; } //!< enables or disables the module or its parts
    virtual void add_component(component& comp, const std::string& category, unsigned time_step) = 0;
    virtual void set_component_char(const std::string& category, const std::string& component_name, const std::string& char_id, double value) = 0;
    virtual double get_component_char(const std::string& category, const std::string& component_name, const std::string& char_id) = 0;
    virtual std::vector<std::string> get_component_names(const std::string& component_category) = 0;
    virtual std::vector<unsigned> get_component_times(const std::string& component_category) = 0;
    virtual std::vector<double> get_component_data(const std::string& component_category, const std::string& component_name, unsigned time_id) = 0;
    virtual void set_component_data(const std::vector<double>& data, const std::string& component_category, const std::string& component_name, unsigned time_id) = 0;
    void calc_component_chars(const std::string& category); //!< calculates characteristics of components
    outputter* get_output() { return output; } //!< gets outputter
    void set_output(outputter *out) { output = out; } //!< sets outputter
    void init_vec_from_string(arma::vec& variable, std::string values, const std::string& data_type, const std::string& directory,
        const std::string& var_name, const std::string& type_id, double clustering_coeff,
        const std::vector<unsigned>& fill_indexes = std::vector<unsigned>(), const std::string &component_name = ""); //!< initializes vector from given string
    void load_time(tinyxml2::XMLElement *time_elem); //!< loads time settings from XML file
    void check_bc_change_times(); //!< checks and adjusts boundary conditions change times
    void serialize_time(tinyxml2::XMLDocument *xmldoc, tinyxml2::XMLElement *elem); //!< serializes time setting
    void serialize_grid_size(tinyxml2::XMLElement *elem); //!< serializes grid_size setting
    void serialize_components(tinyxml2::XMLDocument *xmldoc, tinyxml2::XMLElement *before_elem, std::map<unsigned, std::map<std::string, component>> components,
        std::string new_element_name, std::string csv_subdir, tinyxml2::XMLElement *parent_elem = nullptr); //!< serializes components to XML and CSV
    void save_components_data(std::map<unsigned, std::map<std::string, component>> components, const std::string& component_name, unsigned time_index,
        std::string csv_subdir); //!< saves only data to CSV file
    std::string find_id_for_component_name(std::map<std::string, component>& comp_map, const std::string& comp_name); //!< finds ID for component name

    double time_init, time_end; //!< time interval and step
    unsigned time_init_id; //!< initial index of time (idTimeStep attribute), affects keeping results from input file for lower values
    unsigned time_end_id; //!< last index of time

protected:
    unsigned nrows, ncols; //!< grid size
    unsigned ncells; //!< number of grid cells
    outputter *output; //!< outputter for exporting values
    unsigned time_unit; //!< unit identification for time
    std::map<unsigned, double> bc_times_steps; //!< time steps for boundary condition change times
    bool use_all_times_in_csv; //!< whether CSV files with component data will contain values for all times (in individual columns)
    std::string name; //!< module name (not used)
    std::string version; //!< module version (not used)
    std::string type; //!< module type (not used)
    std::string next_config; //!< next config (not used)
    module_state enabled_state; //!< whether calculations of the module will be enabled
    bool is_time_init_end; //!< whether initial and end time was set
};

#endif // TRM_MODULE_H_INCLUDED
