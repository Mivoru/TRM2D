#ifndef TRM_INOUT_H_INCLUDED
#define TRM_INOUT_H_INCLUDED

#include <iostream>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <list>
#include <map>
#include <chrono>
#include <armadillo>
#include "tinyxml2.h"

#define NUMERIC_EPS numeric_limits<double>::epsilon()

/**
 * - TRM exception
 */
class trm_error
{
public:
    enum trm_error_types {PHREEQCRM_CALCULATION, OTHER};

    //!< creates an error from given text
    explicit trm_error(const std::string& text) : descr(text) { type = OTHER; }
    explicit trm_error(const std::string& text, trm_error_types type) : descr(text), type(type) { }
    std::string descr; //!< description of the error
    trm_error_types type; //!< type of error origin
};

enum log_levels {NOTHING, WARNINGS, BASIC, TRANSPORT_STEP, CELL, BASIC_COMPONENT};

/**
 * - thread safe logging
 */
class log_to_file
{
public:
    log_to_file(log_levels log_level = WARNINGS);
    template <typename T>
    log_to_file& operator<<(T const& value)
    {
        buffer << value;
        return *this;
    }
    ~log_to_file();

private:
    std::ostringstream buffer;
};

extern log_levels log_level;
#define log(level) if (level > log_level) ; else log_to_file(level)
extern std::string log_filename;

/**
 * - TRM log file settings
 */
class log_file
{
public:
    log_file() { is_active = false; }
    void set_values(const std::string& file_prefix, const std::string& file_suffix, const std::string& log_details);
    void start_logging(); //!< creates file for logging and sets log level
    bool is_active; //!< whether log file has been created
    std::string get_file_prefix() { return file_prefix; }
    std::string get_file_suffix() { return file_suffix; }
    std::string get_log_details() { return log_details; }

private:
    std::string file_prefix;
    std::string file_suffix;
    std::string log_details;
};

/**
 * - outputter transforming data into XML results
 * - also includes output options
 */
class outputter
{
public:
    outputter() { loop_step = 1; }
    void set_values(const std::string& cell_output_type, const std::string& step_output_type, const std::string& directory, bool use_csv_subdir, bool use_observation, const std::string& file_name); //!< sets output properties
    void set_step_type_dir(const std::string& step_output_type, const std::string& directory); //!< sets steps type and outputting directory
    void set_dir_file(const std::string& directory, const std::string& file_name); //!< sets resulting file properties
    std::list<unsigned>& get_cell_ids() { return cell_ids; }
    void set_cell_ids(const std::list<unsigned>& cell_ids) { this->cell_ids = cell_ids; }
    bool has_cell_id(unsigned id) { return std::find(cell_ids.begin(), cell_ids.end(), id) != cell_ids.end(); } //!< checks if given ID is in the list
    bool is_cell_for_output(unsigned cell_id); //!< checks whether the cell should be outputted
    bool is_step_for_output(unsigned step_id, unsigned last_time_id); //!< checks whether the step should be outputted
    std::list<unsigned>& get_step_ids() { return step_ids; }
    void set_step_ids(const std::list<unsigned>& step_ids) { this->step_ids = step_ids; }
    bool has_step_id(unsigned id) { return std::find(step_ids.begin(), step_ids.end(), id) != step_ids.end(); }
    void set_xmldoc(tinyxml2::XMLDocument *doc) { xmldoc = doc; xmlroot = xmldoc->FirstChildElement("TRM"); }
    tinyxml2::XMLDocument* get_xmldoc() { return xmldoc; } //!< sets type of output
    void set_type(const std::string& type) { this->type = type; }  //!< sets output type
    bool is_transport() { return type == "Transport"; }  //!< check whether this is transport output type
    void set_loop_step(unsigned step) { loop_step = step; } //!< sets loop step
    std::string get_cell_output_type() { return cell_output_type; }
    std::string get_step_output_type() { return step_output_type; }
    std::string get_directory() { return directory; } //!< gets name of directory for output
    std::string get_file_name() { return file_name; } //!< gets name of output file
    std::string get_dir_file_name(); //!< gets output file name including its path
    unsigned get_loop_step() { return loop_step; } //!< gets loop step
    bool get_use_csv_subdirs() { return use_csv_subdirs; } //!< gets whether to use CSV subdirectories
    bool get_use_observation() { return use_observation; } //!< gets whether to output observation
    //! check if given string can be converted to number
    std::string is_number_string(const std::string& str);
    //! checks if string attribute for given element exists and returns it
    std::string get_attr(const tinyxml2::XMLElement *elem, const char *attr_name, bool required = true);
    //! get boolean attribute value
    bool get_attr_boolean(const tinyxml2::XMLElement *elem, const std::string& attr_name, bool required);
    //! get retyped unsigned attribute value
    unsigned get_attr_unsigned(const tinyxml2::XMLElement *elem, const std::string& attr_name);
    //! get retyped double attribute value
    double get_attr_double(const tinyxml2::XMLElement *elem, const char *attr_name, bool required = true);
    //! gets text of child element safely
    std::string get_child_elem_text(tinyxml2::XMLElement *elem, const char *child_name);
    //! gets unsigned value retyped from text of child element
    unsigned get_child_elem_unsigned(tinyxml2::XMLElement *elem, const char *child_name);
    //! gets unsigned value retyped from text of element
    unsigned get_elem_unsigned(tinyxml2::XMLElement *elem);
    //! gets double value retyped from text of given element
    double get_elem_double(tinyxml2::XMLElement *elem);
    //! gets vector of unsigned values from children elements
    std::vector<unsigned> get_child_elems_unsigned(tinyxml2::XMLElement *elem, const char *child_name);
    //! gets double value retyped from text of child element
    double get_child_elem_double(tinyxml2::XMLElement *elem, const char *child_name);
    //! checks if child of element exists and returns it
    tinyxml2::XMLElement* get_child_elem(
            tinyxml2::XMLElement *elem, const std::string& child_name, bool required = true, bool get_last = false);
    //! checks if children of element exists and returns all of them
    std::vector<tinyxml2::XMLElement*> get_child_elems(
            tinyxml2::XMLElement *elem, const std::string& child_name, bool required = true);
    //! deletes children of given name
    void delete_child_elems(tinyxml2::XMLElement *elem, const std::string& child_name);
    std::list<unsigned> get_attrs_from_children_unsigned(tinyxml2::XMLElement *parent, const std::string& child_elem_name, const std::string& attr_name); //!< gets unsigned attributes of children
    std::list<std::string> get_attrs_from_children(tinyxml2::XMLElement *parent, const std::string& child_elem_name, const std::string& attr_name); //!< gets string attributes of children
    //! creates element as the first or last child of the given parent element
    tinyxml2::XMLElement* create_element(tinyxml2::XMLElement *parent_elem, const std::string& elem_name, bool delete_existing, bool create_as_first = false);
    //! replaces child element of the given parent element
    tinyxml2::XMLElement* create_element_replace(tinyxml2::XMLElement *parent_elem, const std::string& elem_name);
    std::string trim_string(std::string& to_trim); //!< trims whitespace from string
    std::string get_file_name_path(tinyxml2::XMLElement *elem, bool file_required = true); //!< gets file name with path from element
    std::vector<std::string> split_file_name_path(const std::string& file_name_path); //!< splits string to file name and its path
    std::string find_in_xml_tree(const std::string& xml_path, tinyxml2::XMLElement **parent, tinyxml2::XMLElement **child); //!< finds element in XML tree
    void load_output_settings(tinyxml2::XMLElement *result_file_elem, const std::string &tag_name); //!< loads output settings
    void serialize_output_settings(tinyxml2::XMLElement *output_elem); //!< serializes output settings
    void serialize_variable(const arma::sp_mat& var_matrix, const std::string& xml_path, const std::vector<std::string>& attr_names, const std::vector<std::string>& attr_values,
        tinyxml2::XMLElement *parent_for_insert, const std::string &csv_file, const std::string &csv_subdir, bool delete_existing_elem = true); //!< serializes given variable
    void serialize_variable(const arma::sp_imat& var_matrix, const std::string& xml_path, const std::vector<std::string>& attr_names, const std::vector<std::string>& attr_values,
        tinyxml2::XMLElement *parent_for_insert, const std::string &csv_name, const std::string &csv_subdir, bool delete_existing_elem = true); //!< serializes given integer sparse variable
    void serialize_variable(const arma::imat& var_matrix, const std::string& xml_path, const std::vector<std::string>& attr_names, const std::vector<std::string>& attr_values,
        tinyxml2::XMLElement *parent_for_insert, const std::string &csv_name, const std::string &csv_subdir, const std::string &csv_or_xml_output, bool delete_existing_elem = true); //!< serializes given integer dense variable
    void serialize_variable(const arma::mat& var_matrix, const std::string& xml_path, const std::vector<std::string>& attr_names, const std::vector<std::string>& attr_values,
        tinyxml2::XMLElement *parent_for_insert, const std::string& csv_file, const std::string& csv_subdir, const std::string& csv_or_xml_output, bool delete_existing_elem = true, const std::string &column_in_file = ""); //!< serializes given dense variable

private:
    tinyxml2::XMLDocument *xmldoc; //!< parsed XML document with all settings and results
    tinyxml2::XMLElement *xmlroot; //!< root element of XML (TRM tag)
    std::string type; //!< type of output corresponding with XML tag (one of "Transport", "Reaction", "Observation")
    std::string cell_output_type; //!< cell IDs whose values will be outputted
    std::string step_output_type; //!< step IDs whose values will be outputted
    std::string directory;
    std::string file_name;
    bool use_csv_subdirs; //!< whether CSV files with results will be saved to subdirectories
    bool use_observation; //!< whether observation files will be outputted
    std::list<unsigned> cell_ids; //!< IDs of cells to be outputted, 1-based index
    std::list<unsigned> step_ids; //!< IDs of steps to be outputted
    unsigned loop_step; //!< only every loop_step-th time steps will be outputted (relevant only for writeSteps "all")

    std::vector<std::string> split_string(const std::string& text, const char delimiter); //!< splits a string
    std::string sp_mat_to_string(const arma::sp_mat& mat); //!< converts sparse matrix to string
    void mat_to_csv(arma::mat mat, std::string file_name, bool adapt_size, unsigned nrows, unsigned ncols); //!< saves component data as CSV file
    void serialize_variable_common(unsigned n_rows, unsigned n_cols, const std::vector<std::string>& attr_names, const std::vector<std::string>& attr_values,
        const std::string& xml_path, tinyxml2::XMLElement *parent_for_insert, const std::string &csv_file, const std::string &csv_with_subdir, bool delete_existing_elem = true, const std::string &column_in_file = ""); //!< common part for serialization
    std::string get_csv_file_path(const std::string& csv_subdir); //!< gets with full path to CSV file
};

/**
 * - components used for observation output
 */
class observation
{
public:
    observation() {}
    observation(const std::string& name) { this->name = name; id_determined = false; }

    std::string category; //!< component category ("SolutionComponents" or "SelectedOutputs")
    std::string name; //!< component name
    std::string id; //!< component ID
    bool id_determined; //!< whether ID and category were determined from the list of components
};

/**
 * - outputter for observation points
 */
class outputter_observation : public outputter
{
public:
    outputter_observation() { is_available = false; }
    void load_output_settings(tinyxml2::XMLElement *result_file_elem, const std::string &tag_name); //!< loads output settings
    void serialize_output_settings(tinyxml2::XMLElement *output_elem); //!< serializes output settings
    bool get_is_available() { return is_available; } //!< gets whether observation were loaded
    const std::vector<observation>& get_observations() { return observations; } //!< gets observations with all properties
    void set_observation_names(const std::vector<std::string> &obser_names); //!< sets observations by their component names
    void check_name_assign_id(const std::string& id, const std::string& name, const std::string& category); //!< checks if given name is in observation and assigns it ID eventually
    void check_ids(); //!< checks if all names have assigned ID

private:
    std::vector<observation> observations; //!< observation names, IDs etc.
    bool is_available; //!< whether the observations were loaded (XML contains "Observations" element)
};

#endif // TRM_INOUT_H_INCLUDED
