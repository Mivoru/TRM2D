#ifndef TRM_TRANS_H_INCLUDED
#define TRM_TRANS_H_INCLUDED

#define TRM_VERSION "2020.01.13"

#include "trm_module.h"

/**
 * - TRM transport module
 **/
class transport_module : public trm_module
{
public:
    transport_module();
    ~transport_module() {}
    void set_metadata(const std::string& name, const std::string& version, const std::string& type, double num_tolerance); //!< sets name, version and other module metadata
    void check_version(); //!< checks match between input file and TRM version
    component* get_variable(const std::string& var_name, const int bc_time); //!< gets component of given variable
    virtual void set_grid_size(unsigned nrows, unsigned ncols); //!< resizes the grid
    virtual void add_component(component& comp, const std::string& category, unsigned time_step); //!< adds one component
    virtual void set_component_char(const std::string& category, const std::string& component_name, const std::string& char_id, double value); //!< sets one characteristics value for given component
    virtual double get_component_char(const std::string& category, const std::string& component_name, const std::string& char_id); //!< gets one characteristics value for given component
    virtual std::vector<std::string> get_component_names(const std::string& component_category); //!< gets names of components from a category
    virtual std::vector<unsigned> get_component_times(const std::string& component_category); //!< gets times from a category
    virtual std::vector<double> get_component_data(const std::string& component_category, const std::string& component_name, unsigned time_id); //!< gets particual data from a category
    virtual void set_component_data(const std::vector<double>& data, const std::string& component_category, const std::string& component_name, unsigned time_id); //!< sets data for a category and time step
    void create_component(const std::string& category, unsigned time_id, double time, const std::string& id, const std::string& name, const std::string& type, const std::string& data_type, const std::string& quantity_id, arma::mat data); //!< creates a new component
    void init_position(); //!< calculates position matrix if not given
    void init_volume(); //!< calculates volume matrix for transport calculation
    void init_distances(); //!< calculates distances between adjacent cells
    void check_conductivity(); //!< checks conductivity and initializes it if needed
    void init_hydraulic_head(unsigned bc_time_id); //!< calculates hydraulic head vector if not given
    void init_grid_flow(unsigned bc_time); //!< calculates grid flow if not given
    void modify_grid_flow(unsigned bc_time_id); //!< modifies grid flow for run
    void init(std::vector<double>& concentrations, std::vector<std::string> &component_names, unsigned initial_time_index); //!< initializes the transport components
    void activate(); //!< initializes positions, head and grid flow
    void set_boundary_conditions(std::vector<std::string>& component_names, std::map<unsigned, std::vector<double>>& boundary_concs, unsigned bc_time); //!< sets values of boundary conditions (InComponents)
    void calculate(unsigned t_index, double time, std::vector<double>& concentrations, std::vector<std::string>& component_names, unsigned curr_bc_time, std::vector<double>& mapping, double curr_time_step); //!< calculates given time step
    void serialize_transport_components(tinyxml2::XMLDocument *xmldoc, tinyxml2::XMLElement *parent); //!< serializes transport components
    void serialize_in_components(tinyxml2::XMLElement *before_elem); //!< serializes in components
    void serialize_grid_components(tinyxml2::XMLElement *parent_elem, bool replace_elems); //!< serializes grid components
    void serialize(); //!< serializes whole component
    component& get_first_component(); //!< gets the first transport component
    component& get_first_component_of_id(std::string id); //!< gets the first transport component of given ID
    void remove_results(); //!< removes calculated transport components
    void remove_activation(); //!< resets variables from activation
    arma::mat get_component_data(const std::string& component_category, unsigned time_index, std::string component_id); //!< gets data for transport component


    component volume, porosity; //!< initial volume (including solid part) and porosity
    arma::sp_mat volume_diag_inverse; //!< volume (recalculated from initial volume and porosity) prepared for calculation
    component conductivity_long, conductivity_trans; //!< longitudinal and transverse conductivity
    std::map<unsigned, component> hydraulic_head; //!< hydraulic head for each boundary conditions change
    std::map<unsigned, component> in_out_flow; //!< in and outflow for each boundary conditions change
    arma::sp_mat in_out_flow_modif;
    component position;
    std::map<unsigned, component> grid_flow ; //!< grid flow for each boundary conditions change
    arma::sp_mat grid_flow_modif;

    arma::sp_mat diff_flow_mat;  //novy radek
   // double diff_flow_coeff = 2.07142857142857e-4; //8.7/4.2e4; //novy radek
    component deltaX, deltaY, in_out_diff;
    arma::sp_mat distances_inverse, cell_side_sizes;
    std::map<std::string, double> diff_coeffs;
    arma::sp_mat diff_coeffs_mat, diff_flows_mat, in_out_diff_mat;
    double exponent_n;
    double water_density;

    void init_cell_side_sizes();
    void init_diff_flows_mat();
    void init_in_out_diff_mat();
    void load_diff_coeffs(tinyxml2::XMLElement* diff_coeffs_elem);

    void update_porosity(const std::vector<double>& new_porosity);

    

private:
    arma::sp_mat position1, position2, position3, position4; //!< temporary for initialization of

    std::map<unsigned, std::map<std::string, component>> in_components; //!< input components for each boundary conditions change and component name
    arma::mat transport_components_mat; //!< matrix with each transport components per column, used only for current time step

    std::map<unsigned, std::map<std::string, component>> transport_components; //!< transport components for individual times
    std::map<std::string, std::map<std::string, double>> transport_components_chars; //!< characteristics of transport components (for ID and char name)

    bool save_csv_debug; //!< whether extra variables are outputted to CSV files
    double numerical_tolerance; //!< tolerance value used when checking sum of inflows/outflows

    void calc_positions(unsigned side_size); //!< calculates temporary position matrices
    void serialize_grid_component(const std::string& var_name, int bc_time, const std::string& xml_path); //!< serializes individual grid elements
    bool set_grid_size_component(unsigned nrows, unsigned ncols, const std::string& var_name, int bc_time); //!< sets grid size for individual grid elements
    std::map<unsigned, std::map<std::string, component>>* get_components(const std::string& category); //!< gets variable with all components of given category
    arma::sp_mat conv_sp_imat_to_sp_mat(arma::sp_imat sp_imatrix); //!< converts sp_imat to sp_mat
    void check_in_out_flow(unsigned bc_time); //!< checks if inflow/outflow values are correct


};

#endif // TRM_TRANS_H_INCLUDED
