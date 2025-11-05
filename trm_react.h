#ifndef TRM_REACT_H_INCLUDED
#define TRM_REACT_H_INCLUDED

#include "trm_module.h"

/**
 * - vector with sorted data keeping track of original indexes
 */
class vector_values
{
public:
    vector_values(std::vector<double> orig_values);
    std::vector<double>& get_sorted_values() { return sorted_values; }
    std::vector<unsigned>& get_sorted_indexes() { return sorted_indexes; }
    std::vector<unsigned> find_which_equals(double value); //!< finds indexes with values equal to the given value

private:
    std::vector<double> values; //!< original values
    std::vector<double> sorted_values; //!< sorted values
    std::vector<unsigned> sorted_indexes; //!< original indexes of sorted values

    std::vector<double>::size_type values_size; //!< size of the vector
};

/**
 * - setting as a map of string names and values
 */
class settings
{
public:
    settings() {}
    std::string is_number_string(const std::string& str); //!< checks if a string can be converted to number
    std::string get(const std::string& key); //!< gets setting item as string
    double get_double(const std::string& key); //!< gets setting item as double
    int get_int(const std::string& key); //!< gets setting item as integer
    bool get_bool(const std::string& key); //!< gets setting item as boolean
    void set(const std::string& key, const std::string& value); //!< adds setting item

private:
    std::map<std::string, std::string> sett; //!< map of names and values
};

/**
 * - TRM reaction module
 **/
class reaction_module : public trm_module
{
public:
    reaction_module() { loop_step = 1; }
    ~reaction_module() {}
    void set_database(std::string file) { database = file; } //!< sets database path
    std::string get_database() { return database; } //!< gets database path
    void set_factors_file(std::string file) { factors_file = file; } //!< sets factors file path
    std::string get_factors_file() { return factors_file; } //!< gets factors file path
    virtual void set_grid_size(unsigned nrows, unsigned ncols); //!< resizes the grid
    void set_metadata(const std::string& name, const std::string& version, unsigned loop_step); //!< sets module name, version a whether it is enabled
    bool is_calculated_step(unsigned step); //!< whether reaction is calculated for a step
    void set_nthreads(std::string number); //!< sets number of threads
    unsigned get_nthreads() { return nthreads; } //!< gets number of threads
    void add_condition(const std::string& condition_type, const std::string& id, const std::string& file_path); //!< adds file path to initial or boundary condition
    std::map<std::string, std::string> get_conditions(const std::string condition_type); //!< gets all initial or boundary conditions
    void set_condition(const std::string& condition_type, const std::string& id, const std::string& file_path); //!< sets individual initial or boundary condition
    virtual void add_component(component& comp, const std::string& component_name, unsigned time_step); //!< adds one component
    void add_component_int(component_int& comp, const std::string& category, unsigned time_step); //!< adds one component with integers
    virtual void set_component_char(const std::string& category, const std::string& component_name, const std::string& char_id, double value); //!< sets one characteristics value for given component
    virtual double get_component_char(const std::string& category, const std::string& component_name, const std::string& char_id); //!< gets one characteristics value for given component
    virtual std::vector<std::string> get_component_names(const std::string& component_category); //!< gets names of components from a category
    virtual std::vector<unsigned> get_component_times(const std::string& component_category); //!< get times from a category
    virtual std::vector<double> get_component_data(const std::string& component_category, const std::string& component_name, unsigned time_id); //!< gets particual data from a category
    virtual void set_component_data(const std::vector<double>& data, const std::string& component_category, const std::string& component_name, unsigned time_id); //!< sets data for a category and time step
    void create_component(const std::string& category, unsigned time_id, double time, const std::string& id, const std::string& name, const std::string& type, const std::string& data_type, const std::string& quantity_id, arma::mat data); //!< creates a new component
    void init(); //!< initializes the module
    void activate(std::vector<double>& concentrations, std::vector<std::string>& component_names, vector_values& init_cond_vec,
        arma::mat in_component_data, unsigned bc_time, double curr_time, component& mapping_component); //!< activates initial conditions
    void activate_boundary_conditions(std::vector<std::string>& component_names, vector_values& bound_cond_vec,
        std::map<unsigned, std::vector<double>>& boundary_concs, unsigned bc_time); //!< activates boundary conditions
    void calculate(unsigned t_index, double time, double time_step, std::vector<double>& concentrations, std::vector<std::string> &names, std::vector<double> &mapping); //!< calculates the module
    void close(); //!< make module closing steps
    void set_properties(std::string t_index_str); //!< sets properties for given time step
    void store_results(unsigned t_index, double time, std::vector<double>& concentrations, std::vector<std::string>& names); //!< stores calculated results in maps
    void save_observations(unsigned t_index); //!< saves observation CSV file
    void remove_results(); //!< removes activated solution components
    void serialize_solution_components(tinyxml2::XMLDocument *xmldoc, tinyxml2::XMLElement *before_elem, tinyxml2::XMLElement *parent_elem = nullptr); //!< serializes module components
    void serialize_run_settings(tinyxml2::XMLElement *elem, std::string time_id); //!< serializes run settings
    void serialize(); //!< serializes whole component
    void save_solution_components_data(const std::string& category, const std::string& name, unsigned time_index); //!< saves only data to CSV files
    void set_setting(const std::string& key, const std::string& value); //!< set a setting item
    bool get_setting_bool(const std::string& key) { return sett.get_bool(key); } //!< gets a boolean setting
    double get_setting_double(const std::string& key) { return sett.get_double(key); } //!< gets a double setting
    std::string get_run_setting(const std::string& id, const std::string& key); //!< get a run setting item
    void set_run_setting(const std::string& id, const std::string& key, const std::string& value); //!< set a run setting item
    void set_porosity(std::vector<double>& porosity) { this->porosity = porosity; } //!< initializes porosity
    void set_components_for_factors(component *porosity, component *volume, component *conductivity_long,
        component *conductivity_trans); //!< initializes pointers to components for factors
    void load_activation_setting(tinyxml2::XMLElement *on_activation_elem); //!< loads activation settings from XML element
    void set_activation_setting(const std::string& type, bool use_bc_changes, std::string map_component_id); //!< sets activation settings by values
    std::string get_map_component_id() { return map_component_id; } //!< sets activation settings by values
    outputter* get_output_phreeq() { return output_phreeq; } //!< gets outputter for Phreeq results
    void set_output_phreeq(outputter *out) { output_phreeq = out; } //!< sets outputter for Phreeq results
    outputter_observation* get_output_observation() { return output_observation; } //!< gets outputter for observations
    void set_output_observation(outputter_observation *out) { output_observation = out; } //!< sets outputter for observations
    void set_factors(bool is_activation, std::vector<double> &mapping, std::vector<double> &concentrations, std::vector<std::string> &component_names); //!< calculates values of factors based on clustering coefficients
    const std::vector<double> get_factor(std::string factor_name, unsigned first_cell, unsigned last_cell); //!< gets values of a factor
    unsigned get_factors_count() { return effective_factors.size(); }
    void set_mapping(); //!< sets Phreeqc mapping based on factors
        
    void set_porosity(const std::vector<double>& p);
    std::vector<double> get_porosity() const;
    void update_porosity_from_quartz_volume(unsigned t_index);





private:
    std::unique_ptr<PhreeqcRM> phreeq;
    unsigned nthreads; //!< number of threads
    std::string database; //!< name and path of file with Phreeqc database
    std::string factors_file; //!< name and path of file with definition of factors calculated in Phreeq
    unsigned loop_step; //!< reaction will be run only in steps that are multiple of this; 0 means no reaction (including no activation etc.)
    std::map<unsigned, std::map<std::string, component>> solution_components;
    std::map<unsigned, std::map<std::string, component>> selected_outputs; //!< user-selected outputting data
    std::map<std::string, std::map<std::string, double>> solution_components_chars; //!< characteristics of solution components (for ID and char name)
    std::map<std::string, std::map<std::string, double>> selected_outputs_chars; //!< characteristics of selected outputs (for ID and char name)
    std::map<std::string, component_int> cell_mapping;
    std::map<std::string, std::string> boundary_conditions;
    std::map<std::string, std::string> initial_conditions;
    settings sett; //!< settings for PhreeqcRM
    std::map<std::string, settings> run_sett; //!< PhreeqcRM settings for individual time steps; now used only for time 0 as saturation etc. are constant
    std::vector<double> porosity; //!< porosity for each cell
    bool use_bc_changes; //!< if boundary conditions changes are applied
    std::string activation_type; //!< how to activate reaction part (currently only "MapComponent" available)
    std::string map_component_id; //!< ID of mapping component for boundary conditions
    outputter *output_phreeq; //!< setting of outputs produced by PhreeqcRM
    outputter_observation *output_observation; //!< setting of outputs for observation points
    std::vector<std::string> effective_factors; //!< names of factors which are used in current calculation (i.e. they do not have all values equal)
    std::map<std::string, std::vector<double>> factors; //!< values of factors for clustering
    std::map<std::string, double> clustering_coeffs; //!< coefficients for clustering variables
    std::map<std::string, component*> components_for_factors; //!< pointers to components used for clustering

    void set_cell_mapping(const std::string& time_id); //!< sets cell mapping

    std::vector<double> porosity_vec;
};

#endif // TRM_REACT_H_INCLUDED
