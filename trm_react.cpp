#include "trm_react.h"
#include "trm.h"

using namespace std;
using namespace tinyxml2;



/**
 * - initiales the vector with data
 * @param orig_values input values
 */
vector_values::vector_values(vector<double> orig_values)
{
    values = orig_values;
    values_size = values.size();

    vector<unsigned> indexes(values_size);
    iota(indexes.begin(), indexes.end(), 0);

    sort(
        indexes.begin(), indexes.end(),
        [&orig_values](unsigned i1, unsigned i2) { return orig_values[i1] < orig_values[i2] - orig_values[i2] * NUMERIC_EPS * orig_values[i2]; });
    sorted_indexes = indexes;
    for (unsigned i = 0; i < values_size; i++) {
        sorted_values.push_back(values[sorted_indexes[i]]);
    }
}

/**
 * - finds the indexes of values equal to the given value
 * @param value value to be compared
 * @return vector of indexes
 */
vector<unsigned> vector_values::find_which_equals(double value)
{
    pair<vector<double>::iterator, vector<double>::iterator> bounds;
    bounds = equal_range(
        sorted_values.begin(), sorted_values.end(), value,
        [](double value1, double value2) { return value1 < value2 - value2 * NUMERIC_EPS; });

    unsigned first_index = bounds.first - sorted_values.begin();
    unsigned last_index = bounds.second - sorted_values.begin();

    vector<unsigned> indexes_of_equal;
    for (unsigned i = first_index; i < last_index; i++) {
        indexes_of_equal.push_back(sorted_indexes[i]);
    }
    return indexes_of_equal;
}

/**
 * - checks if a given string can be converted to a number
 * @param str string to be checked
 */
string settings::is_number_string(const string& str)
{
    if (!str.empty() && str.find_first_not_of("0123456789.-e") == string::npos) {
        return str;
    }
    else {
        throw trm_error("String '" + str + "' cannot be converted to number");
    }
}

/**
 * - gets setting item
 * @param key setting name
 */
string settings::get(const string& key)
{
    if (sett.find(key) == sett.end()) {
        throw trm_error("Reaction setting '" + key + "' has not been defined in the input file.");
    }
    else {
        return sett[key];
    }
}

/**
 * - gets setting item as double
 * @param key setting name
 * @return setting value as double
 */
double settings::get_double(const string& key)
{
    string value = get(key);
    is_number_string(value);
    double number;
    istringstream iss(value);
    iss >> number;
    return number;
}

/**
 * - gets setting item as integer
 * @param key setting name
 * @return setting value as integer
 */
int settings::get_int(const string& key)
{
    string value = get(key);
    is_number_string(value);
    int number;
    istringstream iss(value);
    iss >> number;
    return number;
}

/**
 * - gets setting item as boolean
 * @param key setting name
 * @return setting value as boolean
 */
bool settings::get_bool(const string& key)
{
    string value = get(key);
    if (value == "true") {
        return true;
    }
    else {
        return false;
    }
}

/**
 * - sets setting item
 * @param key setting name
 * @param value setting value
 */
void settings::set(const std::string& key, const std::string& value)
{
    sett[key] = value;
}

/**
 * - sets name, version and whether the reaction part is enabled
 * @param name module name
 * @param version module version
 * @param loop_step reaction will be run in multiples of this (0 not at all, 1 every time step)
 */
void reaction_module::set_metadata(const string& name, const string& version, unsigned loop_step)
{
    trm_module::set_metadata(name, version);
    this->loop_step = loop_step;
    if (loop_step == 0) {
        set_state(trm_module::DISABLED);
    }
}

/**
 * - determines if reaction is to be calculated for given step
 * @param step time step beginning at zero
 * @return whether reaction is calculated for the step
 */
bool reaction_module::is_calculated_step(unsigned step)
{
    return loop_step != 0 && step % loop_step == 0;
}

/**
 * - sets number of threads
 * @param number number of threads
 */
void reaction_module::set_nthreads(string number)
{
    istringstream(number) >> this->nthreads;
}

/**
 * - sets number of cells, resizes corresponding matrices and removes results
 * @param nrows number of rows
 * @param ncols number of columns
 */
void reaction_module::set_grid_size(unsigned nrows, unsigned ncols)
{
    remove_results();
    for (auto& sol_comp_for_time : solution_components) {
        for (auto& sol_comp : sol_comp_for_time.second) {
            sol_comp.second.resize(nrows * ncols, 1);
        }
    }
    for (auto& sel_comp_for_time : selected_outputs) {
        for (auto& sel_comp : sel_comp_for_time.second) {
            sel_comp.second.resize(nrows * ncols, 1);
        }
    }
    for (auto& cm : cell_mapping) {
        // if no mapping used, each cell will be set as independent in set_cell_mapping
        if (cm.second.get_data().n_elem > 0) {
            cm.second.resize(nrows * ncols, 1);
        }
    }

    this->nrows = nrows;
    this->ncols = ncols;
    ncells = nrows * ncols;
}

/**
 * - adds path to file with boundary or initial condition
 * @param condition_type "BorderCond" or "InitCond"
 * @param id condition ID
 * @param file_path file with the condition including the path
 */
void reaction_module::add_condition(const string& condition_type, const string& id, const string& file_path)
{
    if (condition_type == "BorderCond") {
        boundary_conditions[id] = file_path;
    }
    else if (condition_type == "InitCond") {
        initial_conditions[id] = file_path;
    }
    else {
        throw trm_error("Invalid name of condition '" + condition_type + "'.");
    }
}

/**
 * - gets all initial or boundary conditions
 * @param condition_type "BorderCond" or "InitCond"
 * @return IDs and file paths for the conditions
 */
map<string, string> reaction_module::get_conditions(const string condition_type)
{
    if (condition_type == "BorderCond") {
        return boundary_conditions;
    }
    else if (condition_type == "InitCond") {
        return initial_conditions;
    }
    else {
        throw trm_error("Invalid name of condition '" + condition_type + "'.");
    }
}

/**
 * - sets individual initial or boundary condition
 * @param condition_type "BorderCond" or "InitCond"
 * @param id condition ID
 * @param file_path file with the condition including the path
 */
void reaction_module::set_condition(const std::string& condition_type, const std::string& id, const std::string& file_path)
{
    map<string, string> *conditions;
    if (condition_type == "BorderCond") {
        conditions = &boundary_conditions;
    }
    else if (condition_type == "InitCond") {
        conditions = &initial_conditions;
    }
    else {
        throw trm_error("Invalid name of condition '" + condition_type + "'.");
    }
    if (conditions->find(id) != conditions->end()) {
        (*conditions)[id] = file_path;
    }
    else {
        throw trm_error("Invalid condition ID '" + id + "'.");
    }
}

/**
 * - sets one characteristics value for given component
 * @param category component category ("SolutionComponents" or "SelectedOutputs")
 * @param component_name name of component
 * @param char_id ID of characteristics
 * @param value characteristics value to be set
 */
void reaction_module::set_component_char(const std::string& category, const std::string& component_name, const std::string& char_id, double value)
{
    string component_id;
    if (category == "SolutionComponents") {
        component_id = find_id_for_component_name(solution_components.begin()->second, component_name);
        solution_components_chars[component_id][char_id] = value;
    }
    else if (category == "SelectedOutputs") {
        component_id = find_id_for_component_name(selected_outputs.begin()->second, component_name);
        selected_outputs_chars[component_id][char_id] = value;
    }
    else {
        throw trm_error("Invalid name of component '" + category + "' for characteristics.");
    }
}

/**
 * - gets one characteristics value for given component
 * @param category component category ("SolutionComponents" or "SelectedOutputs")
 * @param component_name name of component
 * @param char_id ID of characteristics
 * @return characteristics value
 */
double reaction_module::get_component_char(const std::string& category, const std::string& component_name, const std::string& char_id)
{
    map<string, map<string, double>> *chars;
    map<string, component> components;
    if (category == "SolutionComponents") {
        chars = &solution_components_chars;
        components = solution_components.begin()->second;
    }
    else if (category == "SelectedOutputs") {
        chars = &selected_outputs_chars;
        components = selected_outputs.begin()->second;
    }
    else {
        throw trm_error("Invalid name of component '" + category + "' for characteristics.");
    }
    string component_id = find_id_for_component_name(components, component_name);
    if (chars->find(component_id) != chars->end() && (*chars)[component_id].find(char_id) != (*chars)[component_id].end()) {
        return (*chars)[component_id][char_id];
    }
    else {
        throw trm_error("Characteristics '" + char_id + "' for component '" + component_id + "' and category '" + category + "' does not exist.");
    }
}

/**
 * - adds component
 * @param comp component instance
 * @param category component category ("SolutionComponents", "SelectedOutputs" or "Run" for mapping)
 * @param time_step time step for the instance, not relevant for every type of component
 */
void reaction_module::add_component(component& comp, const string& category, unsigned time_step)
{
    if (category == "SolutionComponents") {
        solution_components[time_step][comp.get_id()] = comp;
    }
    else if (category == "SelectedOutputs") {
        selected_outputs[time_step][comp.get_id()] = comp;
    }
    else if (category == "Run") {
        ostringstream oss;
        oss << time_step;
        cell_mapping[oss.str()].set_from_double_component(comp);
    }
    else {
        throw trm_error("Invalid name of component '" + category + "'.");
    }
}

/**
 * - adds component with integers
 * @param comp component instance
 * @param category component category (only "Run" for mapping)
 * @param time_step time step for the instance
 */
void reaction_module::add_component_int(component_int &comp, const string& category, unsigned time_step)
{
    if (category == "Run") {
        ostringstream oss;
        oss << time_step;
        cell_mapping[oss.str()] = comp;
    }
    else {
        throw trm_error("Invalid name of component '" + category + "'.");
    }
}

/**
 * - gets names of all components from given category belonging to the first time (if relevant)
 * @param comp component_category category of reaction module ("SolutionComponents", "SelectedOutputs", "Run")
 * @return component names
 */
vector<string> reaction_module::get_component_names(const string& component_category)
{
    vector<string> comp_names;
    if (component_category == "Run") {
        for (auto& run_comp : cell_mapping) {
            comp_names.push_back(run_comp.second.get_name());
        }
    }
    else if (component_category == "SolutionComponents") {
        if (!solution_components.empty()) {
            for (auto& sol_comp : solution_components.begin()->second) {
                comp_names.push_back(sol_comp.second.get_name());
            }
        }
    }
    else if (component_category == "SelectedOutputs") {
        if (!selected_outputs.empty()) {
            for (auto& sel_out_comp : selected_outputs.begin()->second) {
                comp_names.push_back(sel_out_comp.second.get_name());
            }
        }
    }
    else {
        throw trm_error("Invalid component category '" + component_category + "'.");
    }
    return comp_names;
}

/**
 * - gets times for given component category
 * @param comp component_category category of reaction module ("SolutionComponents", "SelectedOutputs", "Run")
 * @return time IDs
 */
vector<unsigned> reaction_module::get_component_times(const string& component_category)
{
    vector<unsigned> time_ids;
    if (component_category == "Run") {
        return time_ids; // cell mapping not related to time (yet?)
    }
    else if (component_category == "SolutionComponents") {
        for (auto& sol_comp : solution_components) {
            time_ids.push_back(sol_comp.first);
        }
    }
    else if (component_category == "SelectedOutputs") {
        for (auto& sel_out_comp : selected_outputs) {
            time_ids.push_back(sel_out_comp.first);
        }
    }
    else {
        throw trm_error("Invalid component category '" + component_category + "'.");
    }
    return time_ids;
}

/**
 * - gets data for given component
 * @param component_category category of reaction module ("Run" for cell mapping, "SolutionComponents", "SelectedOutputs")
 * @param component_name name of particular component (dummy for "Run")
 * @param time_id ID of required time
 * @return required data as a simple vector
 */
vector<double> reaction_module::get_component_data(const string& component_category, const string& component_name, unsigned time_id)
{
    string comp_id;
    arma::mat tmp_data;
    if (component_category == "Run") {
        ostringstream oss; // time key is string for cell mapping
        oss << time_id;
        string time_id_str = oss.str();
        if (cell_mapping.find(time_id_str) == cell_mapping.end()) {
            throw trm_error("Invalid time '" + time_id_str + "' for cell mapping.");
        }
        else {
            tmp_data = arma::conv_to<arma::mat>::from(cell_mapping[time_id_str].get_data());
            // int does not have NaN, negative values are instead - convert them to -999
            for (unsigned c = 0; c < tmp_data.n_elem; c++) {
                if (tmp_data[c] < 0) {
                    tmp_data[c] = -999;
                }
            }
        }
    }
    else if (component_category == "SolutionComponents" || component_category == "SelectedOutputs") {
        map<unsigned, map<string, component>> *components;
        if (component_category == "SolutionComponents") {
            components = &solution_components;
        }
        else {
            components = &selected_outputs;
        }
        comp_id = trm_module::find_id_for_component_name((*components)[time_id], component_name);
        if (components->find(time_id) == components->end()) {
            ostringstream oss;
            oss << "Invalid time '" << time_id << "' for component '" << component_name << "' of reaction module.";
            throw trm_error(oss.str());
        }
        else if ((*components)[time_id].find(comp_id) == (*components)[time_id].end()) {
            throw trm_error("Invalid name '" + component_name + "' for component of reaction module.");
        }
        tmp_data = (*components)[time_id][comp_id].get_data();
    }
    else {
        throw trm_error("Invalid reaction component category '" + component_category + "'.");
    }
    return arma::conv_to<vector<double>>::from(tmp_data);
}

/**
 * - sets data for given component
 * @param data data to be set as a simple vector
 * @param component_category category of reaction module ("Run" for cell maping, "SolutionComponents" and "SelectedOutputs" supported)
 * @param component_name name of particular component (dummy for "Run")
 * @param time_id ID of required time
 */
void reaction_module::set_component_data(const vector<double>& data, const string& component_category, const string& component_name, unsigned time_id)
{
    string comp_id;
    if (data.size() != nrows * ncols) {
        throw trm_error("Provided data size does not match with the component size.");
    }
    if (component_category == "Run") {
        ostringstream oss;
        oss << time_id;
        string time_id_str = oss.str();
        if (cell_mapping.find(time_id_str) == cell_mapping.end()) {
            throw trm_error("Invalid time '" + time_id_str + "' for cell mapping of reaction module.");
        }
        arma::imat new_mapping_data(arma::conv_to<arma::imat>::from(data));
        cell_mapping[time_id_str].set_data(new_mapping_data, false);
    }
    else if (component_category == "SolutionComponents" || component_category == "SelectedOutputs") {
        map<unsigned, map<string, component>> *components;
        if (component_category == "SolutionComponents") {
            components = &solution_components;
        }
        else {
            components = &selected_outputs;
        }
        comp_id = trm_module::find_id_for_component_name((*components)[time_id], component_name);
        if (components->find(time_id) == components->end()) {
            ostringstream oss;
            oss << "Invalid time '" << time_id << "' for component '" << component_name << "' of reaction module.";
            throw trm_error(oss.str());
        }
        else if ((*components)[time_id].find(comp_id) == (*components)[time_id].end()) {
            throw trm_error("Invalid name '" + component_name + "' for component of reaction module.");
        }

        arma::mat new_data = arma::mat(data);
        (*components)[time_id][comp_id].set_data(new_data, false);
    }
    else {
        throw trm_error("Invalid reaction component category '" + component_category + "'.");
    }
}

/**
 * - creates a new component from scratch
 * @param category component category ("SolutionComponents" only)
 * @param time_id time ID (for in component boundary conditions change time)
 * @param time actual value of time
 * @param id component ID
 * @param name component name
 * @param type matrix type
 * @param data_type data type
 * @param quantity_id not used
 * @param data component data
 */
void reaction_module::create_component(const string& category, unsigned time_id, double time, const string& id, const string& name, const string& type, const string& data_type, const string& quantity_id, arma::mat data)
{
    map<unsigned, map<std::string, component>> *components;
    if (category == "SolutionComponents") {
        components = &solution_components;
    }
    else {
        throw trm_error("Invalid reaction component category '" + category + "'.");
    }
    (*components)[time_id][id].set_metadata(id, name, type, data_type, quantity_id);
    (*components)[time_id][id].set_data(data, true);
    (*components)[time_id][id].set_time(time);
}

/**
 * - initializes the reaction module and checks if provided files for it (database, initial and boundary conditions) are valid
 */
void reaction_module::init()
{
    if (has_state(DISABLED)) {
        return;
    }
    #if 0
    try {
    #endif
        log(BASIC) << "Initialization of the reaction module started.";
        set_time_end_id();

        phreeq = make_unique<PhreeqcRM>(ncells, nthreads);
        phreeq->SetErrorHandlerMode(sett.get_int("errorHandlerMode")); // 1 = use exceptions instead of returned status code
        phreeq->LoadDatabase(database);
        log(BASIC) << "Database '" << database << "' loaded.";

        phreeq->SetComponentH2O(sett.get_bool("componentH2O"));
        phreeq->SetRebalanceFraction(sett.get_double("rebalanceFraction"));
        phreeq->SetRebalanceByCell(sett.get_bool("rebalanceByCell"));
        phreeq->UseSolutionDensityVolume(sett.get_bool("useSolutionDensityVolume"));
        phreeq->SetPartitionUZSolids(sett.get_bool("setPartitionUZSolids"));

        phreeq->SetUnitsSolution(sett.get_int("unitsSolution"));
        phreeq->SetUnitsPPassemblage(sett.get_int("unitsPPassemblage"));
        phreeq->SetUnitsExchange(sett.get_int("unitsExchange"));
        phreeq->SetUnitsSurface(sett.get_int("unitsSurface"));
        phreeq->SetUnitsGasPhase(sett.get_int("unitsGasPhase"));
        phreeq->SetUnitsSSassemblage(sett.get_int("unitsSSassemblage"));
        phreeq->SetUnitsKinetics(sett.get_int("unitsKinetics"));
        phreeq->SetTimeConversion(sett.get_double("timeConversion"));

        phreeq->SetFilePrefix(output_phreeq->get_dir_file_name());
        phreeq->OpenFiles();
        phreeq->SetPrintChemistryOn(false, sett.get_bool("writeOutput"), false);

        vector<double> tmp_volume(ncells, sett.get_double("representativeVolume"));
        phreeq->SetRepresentativeVolume(tmp_volume);

        phreeq->SetPorosity(porosity);
        vector<double> tmp_sat(ncells, run_sett["0"].get_double("saturation"));
        phreeq->SetSaturation(tmp_sat);

        phreeq->RunString(false, true, false, "DELETE; -all");
        // collect components from both initial and boundary conditions (FindComponents works cumulatively)
        // they will be obtained by GetComponents() in activate()
        for (auto& bcond : boundary_conditions) {
            phreeq->RunFile(true, true, false, bcond.second);
            phreeq->FindComponents();
            log(BASIC) << "Boundary conditions file '" + bcond.second + "' checked.";
        }
        for (auto& icond : initial_conditions) {
            phreeq->RunFile(true, true, false, icond.second);
            phreeq->FindComponents();
            log(BASIC) << "Initial condition file '" + icond.second + "' checked.";
        }
        log(BASIC) << "Initialization of the reaction module ended.";
    #if 0
    }
    catch (PhreeqcRMStop& stop) {
        throw trm_error("PhreeqcRM error:\n" + phreeq->GetErrorString() + "Initialization of the reaction module failed.");
    }
    #endif
}

/**
 * - sets setting item
 * @param key setting name
 * @param value setting value
 */
void reaction_module::set_setting(const std::string& key, const std::string& value)
{
    sett.set(key, value);
}

/**
 * - gets run setting item
 * @param id map key (time)
 * @param key setting name
 * @return setting value
 */
string reaction_module::get_run_setting(const string& id, const string& key)
{
    if (run_sett.find(id) == run_sett.end()) {
        throw trm_error("Run setting for time '" + id + "' has not been defined.");
    }
    else {
        return run_sett[id].get(key);
    }
}

/**
 * - sets run setting item
 * @param id map key
 * @param key setting name
 * @param value setting value
 */
void reaction_module::set_run_setting(const string& id, const string& key, const string& value)
{
    if (run_sett.find(id) == run_sett.end()) {
        settings sett;
        sett.set(key, value);
        run_sett[id] = sett;
    }
    else {
        run_sett[id].set(key, value);
    }
}

/**
 * - sets cell mapping by values from component for given time
 * @param time_id time ID
 */
void reaction_module::set_cell_mapping(const string& time_id)
{
    bool has_mapping = cell_mapping.find(time_id) != cell_mapping.end();
    arma::imat mapping_mat;
    if (has_mapping) {
        mapping_mat = cell_mapping[time_id].get_data(false);
        has_mapping = mapping_mat.n_elem > 0;
    }
    if (!has_mapping) {
        mapping_mat.set_size(ncells, 1);
    }
    vector<int> tmp_mapping(ncells, -1);
    for (unsigned c = 0; c < ncells; c++) {
        if (has_mapping) {
            tmp_mapping[c] = static_cast<int>(mapping_mat(c));
        }
        else { // each cell represents a group by default
            tmp_mapping[c] = mapping_mat[c] = static_cast<int>(c);
        }
    }
    unsigned time;
    istringstream iss(time_id);
    iss >> time;
    if (!has_mapping && output->is_step_for_output(time, time_init_id)) {
        component_int tmp_comp;
        tmp_comp.set_type("denseVector");
        tmp_comp.set_data_type("int");
        tmp_comp.set_id(time_id);
        tmp_comp.set_data(mapping_mat, true);
        add_component_int(tmp_comp, "Run", time);
    }
    // CreateMapping is not dynamic, it can be set only during Phreeq initialization
    // TODO: any workaround
    // http://phreeqcusers.org/index.php?topic=325.0
    if (time == time_init_id) {
        phreeq->CreateMapping(tmp_mapping);
    }
    log(BASIC) << "Cell mapping for time " << time_id << " set.";
}

/**
 * - calculates values of factors (those not from Phreeq) based on clustering coefficients
 * - also removes a factor if all its values are equal
 * @param is_activation whether this is activation phase when factors are initialized and Phreeq factors are not considered (because they correspond with the mapping)
 * @param mapping values of mapping (Pas2Phr), other variables are constant in time and are available in components_for_factors
 * @param concentrations values of calculated concentrations to be used to calculate Phreeq factors (not relevant for activation)
 * @param component_names names of components corresponding with concentrations
 */
void reaction_module::set_factors(bool is_activation, vector<double>& mapping, vector<double>& concentrations, vector<string>& component_names)
{
    if (clustering_coeffs.empty()) {
        return;
    }

    if (is_activation) {
        factors.clear();
    }

    // fill factor vectors with current values
    for (auto& clustering_coeff : clustering_coeffs) {
        // initialize factors once during activation
        if (is_activation) {
            vector<double> tmp_vec(ncells);
            factors[clustering_coeff.first] = tmp_vec;
        }
        vector<double> tmp_data =
            clustering_coeff.first == "mapping" ? mapping
            : arma::conv_to<vector<double>>::from(components_for_factors[clustering_coeff.first]->get_data());
        for (unsigned c = 0; c < ncells; c++) {
            factors[clustering_coeff.first][c] = tmp_data[c];
        }
    }

    if (!is_activation) {
        // factors recalculated by using current concentrations whose values have to be after the transport step
        // based on formulas given in Phreeq input files
        // now hardcoded Cl only, reading and applying the formulas to be done
        unsigned com = 0;
        for (auto const& component_name : component_names) {
            if (component_name == "Cl") {
                if (factors.find("V_factor3") == factors.end()) {
                    vector<double> tmp_vec(ncells);
                    factors["V_factor3"] = tmp_vec;
                }
                for (unsigned c = 0; c < ncells; c++) {
                    factors["V_factor3"][c] = trunc(concentrations[com * ncells + c] / 1e-3) * 1e-3;
                }
                break;
            }
            com++;
        }

        for (int osel = 0; osel < phreeq->GetSelectedOutputCount(); osel++) {
            phreeq->SetCurrentSelectedOutputUserNumber(phreeq->GetNthSelectedOutputUserNumber(osel));
            vector<double> sel_output;
            phreeq->GetSelectedOutput(sel_output);

            // TODO: do not take the factors from selected outputs at all
            string curr_heading;
            int so_cols = phreeq->GetSelectedOutputColumnCount();
            for (int col = 0; col < so_cols; col++) {
                phreeq->GetSelectedOutputHeading(col, curr_heading);
                if (curr_heading.find("V_factor") != string::npos) {
                    // hardcoded Cl
                    if (curr_heading == "V_factor3") {
                    }
                    else {
                        if (factors.find(curr_heading) == factors.end()) {
                            vector<double> tmp_vec(ncells);
                            factors[curr_heading] = tmp_vec;
                        }

                        for (unsigned c = 0; c < ncells; c++) {
                            factors[curr_heading][c] = sel_output[col * ncells + c];
                        }
                    }
                }
            }
        }
    }

    // round factor values according to clustering coefficients (already done for Phreeqc factors when they were calculated)
    for (auto& clustering_coeff : clustering_coeffs) {
        if (clustering_coeff.second > 0) {
            string factor_name = clustering_coeff.first;
            for (unsigned c = 0; c < ncells; c++) {
                factors[factor_name][c] = trunc(factors[factor_name][c] / clustering_coeff.second) * clustering_coeff.second;
            }
        }
    }
    log(BASIC) << "All factors for cluster analysis including all equal: " << factors.size();

    // use only factors whose values are not equal
    effective_factors.clear();
    for (auto& factor : factors) {
        if (!equal(factor.second.begin() + 1, factor.second.end(), factor.second.begin())) {
            effective_factors.push_back(factor.first);
        }
    }
    log(BASIC) << "Actual total factors for cluster analysis: " << effective_factors.size();
}

/**
 * - sets Phreeqc mapping based on factor values
 */
void reaction_module::set_mapping()
{
    vector<double> tmp(effective_factors.size());
    vector<vector<double>> factor_orig(ncells);
    unsigned c;
    for (c = 0; c < ncells; c++) {
        factor_orig[c] = tmp;
        for (unsigned f = 0; f < effective_factors.size(); f++) {
            factor_orig[c][f] = factors[effective_factors[f]][c];
        }
    }

    vector<vector<double>> factor_v(factor_orig);
    vector<int> factor_index(ncells);
    vector<int> factor_index_old(ncells);

    sort(factor_v.begin(), factor_v.end());

    if (effective_factors.size() > 1) {
        unsigned i, j;
        for (unsigned f = 1; f < effective_factors.size(); f++) {
            j = 0;
            do {
                i = j;
                vector<double> subVectorI(factor_v[i].begin(), factor_v[i].begin() + f);
                vector<double> subVectorJ;
                do {
                    j++;
                    subVectorJ.assign(factor_v[j].begin(), factor_v[j].begin() + f);
                } while (j < ncells - 1 && subVectorI == subVectorJ);
                if (j == ncells - 1) j++;
                if (i + 1 != j) {
                    sort(
                        factor_v.begin() + i, factor_v.begin() + j,
                        [f](const vector<double>& a, const vector<double>& b) { return a[f] < b[f]; });
                }
            } while (j < ncells);
        }
    }

    factor_v.erase(
        unique(factor_v.begin(), factor_v.end(), [](const vector<double>& a, const vector<double>& b) { return a == b; }),
        factor_v.end());

    for (c = 0; c < ncells; c++) {
        for (unsigned c2 = 0; c2 < factor_v.size(); c2++) {
            if (factor_orig[c] == factor_v[c2]) {
                factor_index[c] = c2;
                break;
            }
        }
    }

    unsigned chem_cells_count_old = static_cast<unsigned>(phreeq->GetChemistryCellCount());
    unsigned chem_cells_count_new(factor_v.size());
    const vector<vector<int>> &back = phreeq->GetBackwardMapping();
    unsigned chco, chcn;
    for (chco = 0; chco < chem_cells_count_old; chco++) {
        for (int i : back[chco]) {
            factor_index_old[i] = chco;
        }
    }

    vector<vector<int>> frequency_matrix(chem_cells_count_new);
    for (chcn = 0; chcn < chem_cells_count_new; chcn++) {
        frequency_matrix[chcn].resize(chem_cells_count_old);
    }
    for (c = 0; c < ncells; c++) {
        frequency_matrix[factor_index[c]][factor_index_old[c]] += 1;
    }

    vector<vector<int>> frequency_matrix_max(chem_cells_count_new);
    vector<int> index_col_max(chem_cells_count_new);
    vector<int> index_trans(chem_cells_count_new);
    iota(index_trans.begin(), index_trans.end(), 0);
    for (unsigned chcn = 0; chcn < chem_cells_count_new; chcn++) {
        frequency_matrix_max[chcn].resize(chem_cells_count_old);
    }
    for (unsigned chcn = 0; chcn < chem_cells_count_new; chcn++) {
        index_col_max[chcn] = max_element(frequency_matrix[chcn].begin(), frequency_matrix[chcn].end()) - frequency_matrix[chcn].begin();
        frequency_matrix_max[chcn][index_col_max[chcn]] = *max_element(frequency_matrix[chcn].begin(), frequency_matrix[chcn].end());
    }
    vector<int> row_temp(chem_cells_count_new);
    int index_max, value_max;
    for (unsigned i = 0; i < min(chem_cells_count_old, chem_cells_count_new); i++) {
        fill(row_temp.begin(), row_temp.end(), 0);
        for (unsigned j = 0; j < chem_cells_count_new; j++) {
            row_temp[j] = frequency_matrix_max[j][i];
        }
        index_max = max_element(row_temp.begin(), row_temp.end()) - row_temp.begin();
        value_max = *max_element(row_temp.begin(), row_temp.end());
        if (value_max > 0) {
            swap(frequency_matrix_max[i], frequency_matrix_max[index_max]);
            swap(index_col_max[i], index_col_max[index_max]);
            swap(index_trans[i], index_trans[index_max]);
        }
    }

    vector<int> index_new_factor_v(chem_cells_count_new);
    for (unsigned j = 0; j < chem_cells_count_new; j++) {
        index_new_factor_v[j] = find(index_trans.begin(), index_trans.end(), j) - index_trans.begin();
    }

    vector<int> grid2chem(ncells);
    for (c = 0; c < ncells; c++) {
        grid2chem[c] = index_new_factor_v[factor_index[c]];
    }

    vector<int> copy_cell(index_col_max); // copy_cell[j] = I; COPY cell source_number destination_number ... COPY cell I j

    while (chem_cells_count_new < nthreads) {
        copy_cell.push_back(0);
        c = 0;
        while (grid2chem[c] != 0) {
            ++c;
        }
        grid2chem[c] = chem_cells_count_new;
        ++chem_cells_count_new;
    }

    string str_to_run;
    for (chcn = 0; chcn < chem_cells_count_new; chcn++) {
        if (copy_cell[chcn] != chcn) {
            str_to_run = "DELETE; -cells " + to_string(chcn);
            phreeq->RunString(true, false, false, str_to_run);
            str_to_run = "COPY cell " + to_string(copy_cell[chcn]) + " " + to_string(chcn);
            phreeq->RunString(true, false, false, str_to_run);
        }
    }

    if (chem_cells_count_new < chem_cells_count_old) {
        str_to_run = "DELETE; -cells " + to_string(chem_cells_count_new) + "-" + to_string(chem_cells_count_old - 1);
        phreeq->RunString(true, false, false, str_to_run);
    }

    std::vector<int> end_cell(phreeq->GetEndCell());

    phreeq->CreateMapping(grid2chem);

    if (nthreads > 1) {
        int one_worker_cells_no = trunc(chem_cells_count_new / nthreads);
        int fragment = fmod(chem_cells_count_new, nthreads);
        std::vector<int> end_cell_new(nthreads);
        int end_cell_no(-1);
        for (unsigned t = 0; t < nthreads; t++) {
            if (fragment > 0) {
                end_cell_no += one_worker_cells_no + 1;
                --fragment;
            }
            else {
                end_cell_no += one_worker_cells_no;
            }
            end_cell_new[t] = end_cell_no;
        }
        const std::vector<IPhreeqcPhast*>& w = phreeq->GetWorkers();
        int nnew = 0;
        int change = 0;
        for (chcn = 0; chcn < chem_cells_count_new; chcn++) {
            int old = 0;
            while (copy_cell[chcn] > end_cell[old]) {
                old++;
            }
            while (chcn > static_cast<unsigned>(end_cell_new[nnew])) {
                nnew++;
            }

            if (old == nnew)
                continue;
            change++;
            cxxStorageBin temp_bin;
            w[old]->Get_PhreeqcPtr()->phreeqc2cxxStorageBin(temp_bin, chcn);
            w[nnew]->Get_PhreeqcPtr()->cxxStorageBin2phreeqc(temp_bin, chcn);
            str_to_run = "DELETE; -cell " + to_string(chcn);
            w[old]->RunString(str_to_run.c_str());
        }
    }
}

/**
 * - obtains values of selected factor within a given cell range
 * @param factor_name name of the factor
 * @param first_cell first cell for which the factor is obtained
 * @param last_cell last cell for which the factor is obtained
 * @return factor values
 */
const vector<double> reaction_module::get_factor(string factor_name, unsigned first_cell, unsigned last_cell)
{
    if (factors.size() == 0) {
        throw trm_error("Factors are not used in the calculation.");
    }
    if (factors.find(factor_name) == factors.end()) {
        throw trm_error("Invalid factor name to get.");
    }

    unsigned factor_size = factors[factor_name].size();
    first_cell = first_cell > factor_size - 1 ? factor_size - 1 : first_cell;
    last_cell = last_cell > factor_size - 1 ? factor_size - 1 : last_cell;
    vector<double> selected_factor;
    for (unsigned c = first_cell; c < last_cell; c++) {
        selected_factor.push_back(factors[factor_name][c]);
    }
    return selected_factor;
}

/**
 * - sets pointers to components from transport to be used in reaction part
 * @param porosity component with porosity
 * @param volume component with volume
 * @param conductivity_long component with longitudinal hydraulic conductivity
 * @param conductivity_trans component with transverse hydraulic conductivity
 */
void reaction_module::set_components_for_factors(component *porosity, component *volume, component *conductivity_long,
    component* conductivity_trans)
{
    components_for_factors["porosity"] = porosity;
    components_for_factors["volume"] = volume;
    components_for_factors["conductivity_long"] = conductivity_long;
    components_for_factors["conductivity_trans"] = conductivity_trans;
}

/**
 * - activates the reaction module
 * @param concentrations concentrations of transport components to be filled by Phreeq, sequence of values for cells grouped by components
 * @param component_names names of transport components to be filled by Phreeq
 * @param init_cond_vec vector with IDs of files of initial conditions for corresponding cells
 * @param bc_time current time index, i.e. boundary conditions change time
 * @param time current time
 * @param mapping mapping component Pas2Phr (containing clustering factor if needed)
 */
void reaction_module::activate(
    vector<double>& concentrations, vector<string>& component_names, vector_values& init_cond_vec,
    arma::mat in_component_data, unsigned bc_time, double time, component &mapping_component)
{
    if (has_state(DISABLED)) {
        return;
    }
    try {
        log(BASIC) << "Activation of the reaction module started.";

        if (bc_time == 0) {
            clustering_coeffs.clear();
            // getting values of clustering coefficients
            // mapping is not included in components_for_factors because it is variable in time
            // coefficients for factors in Phreeq set in the file with factors definition
            double curr_coeff = mapping_component.get_clustering_coeff();
            if (!isnan(mapping_component.get_clustering_coeff())) {
                clustering_coeffs["mapping"] = curr_coeff;
            }
            for (auto& comp_for_factors : components_for_factors) {
                curr_coeff = comp_for_factors.second->get_clustering_coeff();
                if (!isnan(curr_coeff)) {
                    clustering_coeffs[comp_for_factors.first] = curr_coeff;
                }
            }

            vector<double> empty_vec;
            vector<double> mapping_vec = arma::conv_to<vector<double>>::from(mapping_component.get_data());
            vector<string> empty;
            set_factors(true, mapping_vec, empty_vec, empty);

            phreeq->RunString(true, true, true, "DELETE; -all");
            for (auto& icond : initial_conditions) {
                phreeq->RunFile(false, true, false, icond.second);
                istringstream iss(icond.first);
                double cond_id;
                iss >> cond_id;
                vector<unsigned> indexes_for_cond = init_cond_vec.find_which_equals(cond_id);
                vector<int> indexes_for_cond_int(indexes_for_cond.begin(), indexes_for_cond.end());
                if (!indexes_for_cond.empty()) {
                    phreeq->InitialPhreeqcCell2Module(-1, indexes_for_cond_int);
                    log(BASIC) << "Initial conditions set from file '" + icond.second + "'.";
                }
                phreeq->RunString(false, true, false, "DELETE; -all"); // clear initial_phreeqc
            }

            set_properties("0");

            vector<int> chem_mask(ncells, 0);
            for (unsigned c = 0; c < ncells; c++) {
                if (output_phreeq->is_cell_for_output(c)) {
                    chem_mask[c] = 1;
                }
            }
            phreeq->SetPrintChemistryMask(chem_mask);

            phreeq->SetTime(0.0);
            phreeq->SetTimeStep(0.0);
            phreeq->RunCells();

            component_names = phreeq->GetComponents();
            unsigned comps_input_count = solution_components.size();
            if (comps_input_count > 1) {
                throw trm_error("Only one solution component is expected in the input.");
            }
            component tmp_empty_comp = solution_components[bc_time][map_component_id];
            // take input components from transport components
            solution_components[bc_time][map_component_id].set_data(in_component_data, true);
            for (unsigned id = comps_input_count; id < comps_input_count + component_names.size(); id++) {
                ostringstream oss;
                oss << id;
                tmp_empty_comp.set_name(component_names[id - comps_input_count]);
                tmp_empty_comp.set_id(oss.str());
                tmp_empty_comp.set_data_type("double");
                tmp_empty_comp.set_time(time);
                add_component(tmp_empty_comp, "SolutionComponents", bc_time);
            }
            phreeq->GetConcentrations(concentrations);

            // store initial values calculated during the activation
            if (output->is_step_for_output(bc_time, time_end_id)) {
                store_results(bc_time, time, concentrations, component_names);
            }
            log(BASIC) << "Cells concentrations calculated for time zero.";

            // determine component IDs corresponding with names in observation output
            if (output_observation->get_is_available()) {
                if (solution_components.find(bc_time) == solution_components.end() || selected_outputs.find(bc_time) == selected_outputs.end()) {
                    ostringstream oss;
                    oss << "Reaction output is not set for time step " << bc_time << " and observation output cannot be initialized.";
                    throw trm_error(oss.str());
                }
                for (auto solution_comp : solution_components[bc_time]) {
                    output_observation->check_name_assign_id(solution_comp.second.get_id(), solution_comp.second.get_name(), "SolutionComponents");
                }
                for (auto selected_output : selected_outputs[bc_time]) {
                    output_observation->check_name_assign_id(selected_output.second.get_id(), selected_output.second.get_name(), "SelectedOutputs");
                }
                output_observation->check_ids();
            }
            if (output_observation->is_step_for_output(bc_time, time_end_id)) {
                save_observations(bc_time);
            }
        }

        log(BASIC) << "Activation of the reaction module ended.";
    }
    catch (PhreeqcRMStop& stop) {
        throw trm_error("PhreeqcRM error:\n" + phreeq->GetErrorString() + "Activation of the reaction module failed.");
    }
}

/**
 * - activates boundary conditions, i.e. reaction module calculates concentrations of them
 * @param component_names names of transport components to be filled by Phreeq
 * @param bound_cond_vec vector with IDs of files of boundary conditions for corresponding cells
 * @param boundary_concs map of boundary concentrations (key is cell index) to be filled
 * @param bc_time current time index, i.e. boundary conditions change time
 */
void reaction_module::activate_boundary_conditions(
    vector<string>& component_names, vector_values& bound_cond_vec,
    map<unsigned, vector<double>>& boundary_concs, unsigned bc_time)
{
    if (has_state(DISABLED)) {
        return;
    }
    try {
        log(BASIC) << "Activation of boundary conditions by the reaction module started.";

        // needs to be after FindComponents()
        for (auto& bcond : boundary_conditions) {
            phreeq->RunString(false, true, false, "DELETE; -all"); // clear initial_phreeqc
            phreeq->RunFile(false, true, false, bcond.second);
            istringstream iss(bcond.first);
            double bound_id;
            iss >> bound_id;
            vector<unsigned> indexes_for_bound = bound_cond_vec.find_which_equals(bound_id);
            vector<int> indexes_for_bound_int(indexes_for_bound.begin(), indexes_for_bound.end());
            if (!indexes_for_bound.empty()) {
                vector<double> boundary_concentrations;
                vector<int> boundary_cond(1, -1);
                phreeq->InitialPhreeqc2Concentrations(boundary_concentrations, boundary_cond);
                phreeq->RunString(false, true, false, "DELETE; -all"); // clear initial_phreeqc
                for (auto& index : indexes_for_bound_int) {
                    boundary_concs[index] = boundary_concentrations;
                }
                log(BASIC) << "Boundary conditions set from file '" << bcond.second << "' for time " << bc_time << ".";
            }

        }
        component_names = phreeq->GetComponents();
        log(BASIC) << "Activation of boundary conditions by the reaction module ended.";
    }
    catch (PhreeqcRMStop& stop) {
        throw trm_error("PhreeqcRM error:\n" + phreeq->GetErrorString() + "Activation of the reaction module failed.");
    }
}

/**
 * - calculates the reaction module for given time
 * @param t_index index of time to be calculated
 * @param time corresponding time
 * @param time_step length of time step
 * @param concentrations concentrations of transport components
 * @param names names of all components
 * @param values of mapping component
 */
void reaction_module::calculate(unsigned t_index, double time, double time_step, vector<double>& concentrations, vector<string>& names, vector<double>& mapping)
{
    if (has_state(DISABLED) || has_state(DISABLED_CALCULATION)) {
        return;
    }
    try {
        set_factors(false, mapping, concentrations, names);

        ostringstream oss;
        oss << t_index;
        string t_index_str = oss.str();
        set_properties(t_index_str);

        phreeq->SetPrintChemistryOn(sett.get_bool("writeOutput") && output_phreeq->is_step_for_output(t_index, time_end_id), false, false);
        phreeq->SetSelectedOutputOn(output->is_step_for_output(t_index, time_end_id) || !clustering_coeffs.empty());

        if (!clustering_coeffs.empty()) {
            set_mapping();
        }

        fstream tiskmatice;
        if (!tiskmatice.is_open()) { tiskmatice.open("maticr.txt", fstream::app); }
        if (tiskmatice.is_open())       //if is used to writing out to text file
        {
            tiskmatice << "concentrations pred:" << endl;
            for (int ijkl = 0; ijkl < concentrations.size(); ijkl++)
            {
                tiskmatice << concentrations[ijkl] << endl;

            }
        }
        if (tiskmatice.is_open()) { tiskmatice.close(); }
        phreeq->SetConcentrations(concentrations);
        //por_vot pøidáno phreeq->SetPorosity(porosity); 
        phreeq->SetPorosity(porosity);
        // times and time steps in seconds, effective if kinetics in Phreeq input file is set
        // time step factor 1 assumed -> units of inflow in inputs have to correspond with units in times there
        phreeq->SetTimeStep(time_step);
        phreeq->SetTime(time);
        phreeq->RunCells();
        phreeq->GetConcentrations(concentrations);
		
    
        if (!tiskmatice.is_open()) { tiskmatice.open("maticrpo.txt", fstream::app); }
        if (tiskmatice.is_open())       //if is used to writing out to text file
        {
            tiskmatice << "concentrations po:" << endl;
            for (int ijkl = 0; ijkl < concentrations.size(); ijkl++)
            {
                tiskmatice << concentrations[ijkl] << endl;

            }
        }
        if (tiskmatice.is_open()) { tiskmatice.close(); }

        // save reaction components only if needed for output
        if (output->is_step_for_output(t_index, time_end_id)) {
            store_results(t_index, time, concentrations, names);
        }
        if (output_observation->is_step_for_output(t_index, time_end_id)) {
            save_observations(t_index);
        }
    }
    catch (PhreeqcRMStop& stop) {
        ostringstream oss;
        oss << "PhreeqcRM error:\n" + phreeq->GetErrorString() + "Calculation of the reaction module failed in time step '"
            << t_index << "' (time " << time << ").";
        throw trm_error(oss.str(), trm_error::PHREEQCRM_CALCULATION);
    }
}

/**
 * - makes module closing steps
 */
void reaction_module::close()
{
    if (has_state(DISABLED)) {
        return;
    }
    phreeq->CloseFiles();
}

/**
 * - sets properties (saturation, temperature etc. and cell mapping) for given time step (if they were provided in input file)
 * @param t_index_str time step index as a string
 */
void reaction_module::set_properties(string t_index_str)
{
    if (run_sett.find(t_index_str) != run_sett.end()) {
        vector<double> sat(ncells, run_sett[t_index_str].get_double("saturation"));
        phreeq->SetSaturation(sat);
        vector<double> temp(ncells, run_sett[t_index_str].get_double("temperature"));
        phreeq->SetTemperature(temp);
        vector<double> press(ncells, run_sett[t_index_str].get_double("pressure"));
        phreeq->SetPressure(press);
        vector<double> dens(ncells, run_sett[t_index_str].get_double("density"));
        phreeq->SetDensity(dens);
    }
    set_cell_mapping(t_index_str);
}

/**
 * - stores calculatated values into map of solution components and selected outputs
 * @param t_index index of time to be stored
 * @param concentrations calculated concentrations
 * @param names names of all components
 */
void reaction_module::store_results(unsigned t_index, double time, vector<double>& concentrations, vector<string>& names)
{
    for (int osel = 0; osel < phreeq->GetSelectedOutputCount(); osel++) {
        phreeq->SetCurrentSelectedOutputUserNumber(phreeq->GetNthSelectedOutputUserNumber(osel));
        vector<double> sel_output;
        phreeq->GetSelectedOutput(sel_output);

        string curr_heading;
        component output_comp;
        int so_cols = phreeq->GetSelectedOutputColumnCount();
        for (int col = 0; col < so_cols; col++) {
            phreeq->GetSelectedOutputHeading(col, curr_heading);
            replace(curr_heading.begin(), curr_heading.end(), '/', '-'); // to eliminate mol/kgw etc.

            ostringstream oss;
            oss << col;
            output_comp.set_name(curr_heading);
            output_comp.set_id(oss.str());
            output_comp.set_data_type("double");

            arma::mat so_mat(ncells, 1);
            for (unsigned c = 0; c < ncells; c++) {
                so_mat(c) = sel_output[col * ncells + c];
            }
            output_comp.set_data(so_mat, true);
            output_comp.set_time(time);
            add_component(output_comp, "SelectedOutputs", t_index);
        }
    }

    if (t_index > 0) { // to initialize all components for the current time step
        solution_components[t_index] = solution_components[0];
        // change of time is needed because serializing time is based on value of mapping component (Pas2Phr) which is not updated below
        for (auto& comp : solution_components[t_index]) {
            comp.second.set_time(time);
        }
    }
    unsigned cell_count = get_nrows() * get_ncols();
    unsigned com = 0;
    for (auto const& name : names) {
        for (auto& comp : solution_components[t_index]) {
            if (comp.second.get_name() == name) {
                arma::mat tmp_conc(ncells, 1);
                for (unsigned c = 0; c < ncells; c++) {
                    tmp_conc(c) = concentrations[cell_count * com + c];
                }
                solution_components[t_index][comp.first].set_data(tmp_conc, true);
                com++;
                break;
            }
        }
    }
}

/**
 * - outputs observation for given time to CSV file
 * @param t_index index for time to be outputted
 */
void reaction_module::save_observations(unsigned t_index)
{
    ostringstream oss;
    if (solution_components.find(t_index) == solution_components.end()) {
        oss << "Reaction output is not set for time step " << t_index << " and corresponding observation cannot be outputted.";
        throw trm_error(oss.str());
    }

    oss << "ObservationTimeStep_" << t_index << ".csv";
    string csv_file_path = oss.str();

    string tmp_directory = output_observation->get_directory();
    if (output_observation->get_use_csv_subdirs()) {
        if (!tmp_directory.empty()) {
            tmp_directory += "/";
        }
        tmp_directory += "observation";
    }
    if (!tmp_directory.empty()) {
        csv_file_path = tmp_directory + "/" + csv_file_path;
    }

    ofstream csv_stream;
    csv_stream.open(csv_file_path);
    if (!csv_stream) {
        throw trm_error("The observation CSV file '" + csv_file_path + "' cannot be opened.");
    }
    for (unsigned c = 0; c < ncells; c++) {
        if (output_observation->is_cell_for_output(c)) {
            csv_stream << setprecision(15) << "Cell_ID, " << c + 1 << "\n";
            csv_stream << "ComponentID, ComponentName, ObservedValue\n";
            vector<observation> observations = output_observation->get_observations();
            for (auto& obser : observations) {
                map<unsigned, map<string, component>> *components;
                if (obser.category == "SolutionComponents") {
                    components = &solution_components;
                }
                else {
                    components = &selected_outputs;
                }
                csv_stream << obser.id << ", " << obser.name << ", " << (*components)[t_index][obser.id].get_data()[c] << "\n";
            }
        }
    }
    csv_stream.close();
}

/**
 * - removes solution components and selected outputs generated during reaction activation and run
 */
void reaction_module::remove_results()
{
    if (solution_components.size() > 0) {
        auto sci = solution_components.begin();
        // keep the first component
        sci++;
        solution_components.erase(sci, solution_components.end());
    }
    auto soi = selected_outputs.begin();
    selected_outputs.erase(soi, selected_outputs.end());
}

/**
 * - serializes all solution components and selected outputs to XML tree
 * @param xmldoc document for appending new nodes
 * @param before_elem serialized components will be added after this element
 * @param parent_element if before_elem is nullptr, components will be added as children of this element
 */
void reaction_module::serialize_solution_components(tinyxml2::XMLDocument *xmldoc, XMLElement *before_elem, XMLElement *parent_elem)
{
    serialize_components(xmldoc, before_elem, solution_components, "Run", "reaction", parent_elem);
    serialize_components(xmldoc, before_elem, selected_outputs, "SelectedOutputs", "reaction", parent_elem);
}

/**
 * - serializes whole reaction module XML tree to the document associated with the reaction part (xmldoc attribute)
 */
void reaction_module::serialize()
{
    tinyxml2::XMLDocument *xmldoc = output->get_xmldoc();
    XMLElement *react_module_elem = output->create_element(xmldoc->FirstChildElement("TRM"), "ReactionModule", true);
    react_module_elem->SetAttribute("name", name.c_str());
    react_module_elem->SetAttribute("version", version.c_str());
    react_module_elem->SetAttribute("runReactionStep", loop_step);
    output->create_element(react_module_elem, "Nthreads", true)->SetText(nthreads);
    vector<string> database_file_path = output->split_file_name_path(database);
    XMLElement *database_elem = output->create_element(react_module_elem, "PhreeqcDatabase", true);
    database_elem->SetText(database_file_path[1].c_str());
    database_elem->SetAttribute("directoryPath", database_file_path[0].c_str());

    XMLElement *on_init_elem = output->create_element(react_module_elem, "OnInit", true);
    vector<string> tmp_sett = {
        "writeOutput", "errorHandlerMode", "componentH2O", "rebalanceFraction", "rebalanceByCell", "useSolutionDensityVolume",
        "setPartitionUZSolids", "unitsSolution", "unitsPPassemblage", "unitsExchange", "unitsSurface", "unitsGasPhase",
        "unitsSSassemblage", "unitsKinetics" };

    if (!factors_file.empty()) {
        XMLElement *factors_file_elem = output->create_element(on_init_elem, "ClusterAnalysisFactors", true);
        vector<string> factors_file_path = output->split_file_name_path(factors_file);
        factors_file_elem->SetText(factors_file_path[1].c_str());
        factors_file_elem->SetAttribute("directoryPath", factors_file_path[0].c_str());
    }

    for (unsigned s = 0; s < tmp_sett.size(); s++) {
        on_init_elem->SetAttribute(tmp_sett[s].c_str(), sett.get(tmp_sett[s]).c_str());
    }
    for (unsigned ct = 0; ct < 2; ct++) {
        string tag_name = ct == 0 ? "InitCond" : "BorderCond";
        map<string, string> *conditions = ct == 0 ? &initial_conditions : &boundary_conditions;
        for (auto& cond : *conditions) {
            XMLElement *cond_elem = output->create_element(on_init_elem, tag_name, false);
            cond_elem->SetAttribute("mapValue", cond.first.c_str());
            vector<string> cond_file_path = output->split_file_name_path(cond.second);
            cond_elem->SetAttribute("directoryPath", cond_file_path[0].c_str());
            cond_elem->SetText(cond_file_path[1].c_str());
        }
    }

    XMLElement *on_activation_elem = output->create_element(react_module_elem, "OnActivation", true);
    on_activation_elem->SetAttribute("initFrom", activation_type.c_str());
    on_activation_elem->SetAttribute("borderCondChange", use_bc_changes);
    XMLElement *init_cond_elem = output->create_element(on_activation_elem, "InitCond", true);
    XMLElement *bcond_elem = output->create_element(on_activation_elem, "BorderCond", true);
    XMLElement *map_comp_elem = output->create_element(init_cond_elem, "MapComponent", true);
    map_comp_elem->SetAttribute("componentID", map_component_id.c_str());
    for (auto bc_time_step : bc_times_steps) {
        XMLElement *time_elem = output->create_element(bcond_elem, "IDTimeStep", false);
        time_elem->SetText(bc_time_step.first);
    }

    XMLElement *run_cells_elem = output->create_element(react_module_elem, "RunCells", true);
    run_cells_elem->SetAttribute("timeConversion", sett.get("timeConversion").c_str());
    run_cells_elem->SetAttribute("representativeVolume", sett.get("representativeVolume").c_str());
    serialize_run_settings(run_cells_elem, "0");

    serialize_solution_components(xmldoc, nullptr, run_cells_elem);

    XMLElement *outputs_elem = output->create_element(react_module_elem, "PhreeqcOutputs", true);
    XMLElement *run_outputs_elem = output->create_element(outputs_elem, "RunOutputs", true);
    run_outputs_elem->SetAttribute("directoryPath", output_phreeq->get_directory().c_str());
    run_outputs_elem->SetAttribute("prefixFilename", output_phreeq->get_file_name().c_str());
    output_phreeq->serialize_output_settings(run_outputs_elem);

    output->create_element(outputs_elem, "DumpFile", true);
}

/**
 * - serializes run settings
 * @param elem element to which settings as attributes are added
 * @param time_id ID of time step
 */
void reaction_module::serialize_run_settings(XMLElement *elem, string time_id)
{
    vector<string> tmp_run_sett = {
        "time", "saturation", "density", "pressure", "temperature" };
    if (run_sett.find(time_id) != run_sett.end()) {
        for (unsigned rs = 0; rs < tmp_run_sett.size(); rs++) {
            // try because maybe not all settings are defined
            try {
                elem->SetAttribute(tmp_run_sett[rs].c_str(), run_sett[time_id].get(tmp_run_sett[rs]).c_str());
            }
            catch (...) {
            }
        }
    }
}

/**
 * - saves components data for selected component and time
 * @param category component category ("SelectedOutputs" or "Run")
 * @param name component name
 * @param time_index time index for data
 */
void reaction_module::save_solution_components_data(const string& category, const string& name, unsigned time_index)
{
    if (category == "SolutionComponents") {
        save_components_data(solution_components, name, time_index, "reaction");
    }
    else if (category == "SelectedOutputs") {
        save_components_data(selected_outputs, name, time_index, "reaction");
    }
    else {
        throw trm_error("Invalid category name.");
    }
}

/**
 * - loads activation settings from XML element
 * @param on_activation_elem element OnActivation
 */
void reaction_module::load_activation_setting(XMLElement *on_activation_elem)
{
    XMLElement *init_cond_elem = output->get_child_elem(on_activation_elem, "InitCond", true);
    XMLElement *map_comp_elem = output->get_child_elem(init_cond_elem, "MapComponent", true);
    set_activation_setting(
        output->get_attr(on_activation_elem, "initFrom"),
        output->get_attr_boolean(on_activation_elem, "borderCondChange", true),
        output->get_attr(map_comp_elem, "componentID"));
    // only check if BC change times correspond with times loaded previously from transport components
    XMLElement *bcond_elem = output->get_child_elem(on_activation_elem, "BorderCond", true);
    for (XMLElement *ts_elem = bcond_elem->FirstChildElement("IDTimeStep"); ts_elem != nullptr; ts_elem = ts_elem->NextSiblingElement("IDTimeStep")) {
        unsigned tmp_bc_change_time = output->get_elem_unsigned(ts_elem);
        if (!is_bc_change_time(tmp_bc_change_time)) {
            ostringstream oss;
            oss << tmp_bc_change_time;
            throw trm_error("Invalid boundary conditions change time '" + oss.str() + "' in reaction module.");
        }
    }
}

/**
 * - sets activation settings
 * @param type activation type
 * @param use_bc_changes whether to use changes of boundary conditions
 * @param map_component_id ID of mapping component
 */
void reaction_module::set_activation_setting(const string& type, bool use_bc_changes, string map_component_id)
{
    if (type != "MapComponent") {
        throw trm_error("Invalid activation type '" + type + "'.");
    }
    activation_type = type;
    this->use_bc_changes = use_bc_changes;
    this->map_component_id = map_component_id;
}

/**
 * @brief Aktualizuje porozitu bunìk na základì zmìny objemu køemene vypoèteného PhreeqcRM.
 *
 * Tato metoda ète sloupec "VOLUME" ze zvolených výstupù PhreeqcRM, spoèítá zmìnu objemu køemene
 * mezi aktuálním a pøedchozím èasovým krokem a pøepoèítá hodnoty porozity podle vzorce:
 * `n_new = n_old - deltaV / V_cell`, kde `V_cell` je reprezentativní objem buòky.
 *
 * Metoda ukládá ladicí výstupy o objemech, zmìnì objemu a nové porozitì do textových souborù
 * a zároveò vypisuje základní informace do konzole pro ladìní.
 *
 * @param t_index Èasový krok, pro který se aktualizace provádí.
 */
void reaction_module::update_porosity_from_quartz_volume(unsigned t_index) {
    static std::vector<double> volume_quartz_prev;
    std::vector<double> selected_output;
    phreeq->GetSelectedOutput(selected_output);

    int ncols = phreeq->GetSelectedOutputColumnCount();
    int volume_col_index = -1;
    std::string heading;

    for (int col = 0; col < ncols; ++col) {
        phreeq->GetSelectedOutputHeading(col, heading);
        if (heading.find("VOLUME") != std::string::npos) {
            volume_col_index = col;
            break;
        }
    }

    if (volume_col_index == -1) {
        std::cerr << "[WARNING] VOLUME column not found in selected output." << std::endl;
        return;
    }

    std::vector<double> volume_quartz(ncells);
    for (unsigned c = 0; c < ncells; ++c) {
        volume_quartz[c] = selected_output[volume_col_index * ncells + c];
    }
    /*
    std::ofstream vol_log1("volume_quartz.txt", std::ios::app);
    vol_log1 << "t_index: " << t_index << "\n";
    for (size_t i = 0; i < volume_quartz.size(); ++i) {
        vol_log1 << "cell " << i << ": " << std::setprecision(12) << volume_quartz[i] << "\n";
    }
    vol_log1 << "\n";
    vol_log1.close();
    */
    if (volume_quartz_prev.empty()) {
        volume_quartz_prev = volume_quartz;
        return;
    }
    
    std::vector<double> delta_volume(ncells);
    for (unsigned c = 0; c < ncells; ++c) {
        delta_volume[c] = volume_quartz[c] - volume_quartz_prev[c];
    }
    volume_quartz_prev = volume_quartz;

    //arma::mat cell_volume_mat = components_for_factors["volume"]->get_data();
    //arma::mat cell_volume_mat = components_for_factors["representativeVolume"]->get_data();
    //std::vector<double> cell_volume = arma::conv_to<std::vector<double>>::from(cell_volume_mat);
    std::vector<double> cell_volume(ncells, sett.get_double("representativeVolume"));
    /*
    std::ofstream vol_log("volume_debug.txt", std::ios::app);
    vol_log << "t_index: " << t_index << "\n";
    for (size_t i = 0; i < cell_volume.size(); ++i) {
        vol_log << "cell " << i << ": " << std::setprecision(12) << cell_volume[i] << "\n";
    }
    vol_log << "\n";
    vol_log.close();
    */
    std::vector<double> delta_n(ncells);
    for (unsigned c = 0; c < ncells; ++c) {
        delta_n[c] = delta_volume[c] / cell_volume[c];
    }
    /*
	std::ofstream delta_log("delta_debug.txt", std::ios::app);
	delta_log << "t_index: " << t_index << "\n";
	for (size_t i = 0; i < delta_n.size(); ++i) {
		delta_log << "cell " << i << ": " << std::setprecision(12) << delta_n[i] << "\n";
	}
	delta_log << "\n";
	delta_log.close();
    */
    arma::mat porosity_mat = components_for_factors["porosity"]->get_data();
    std::vector<double> porosity_old = arma::conv_to<std::vector<double>>::from(porosity_mat);
    std::vector<double> porosity_new(ncells);
    for (unsigned c = 0; c < ncells; ++c) {
        porosity_new[c] = porosity_old[c] - delta_n[c];
        if (porosity_new[c] > 1.0) porosity_new[c] = 1.0;
        if (porosity_new[c] < 1e-8) {
            porosity_new[c] = 1e-8;
        }
        
    }

    arma::mat porosity_new_mat(ncells, 1);
    for (unsigned c = 0; c < ncells; ++c) {
        porosity_new_mat(c, 0) = porosity_new[c];
    }
    components_for_factors["porosity"]->set_data(porosity_new_mat, false);

    
    std::ofstream porosity_log("porosity_over_time.txt", std::ios::app);
    if (t_index == 0) {
        porosity_log << "t_index";
        for (unsigned c = 0; c < ncells; ++c)
            porosity_log << ",cell_" << c;
        porosity_log << "\n";
    }
    porosity_log << t_index;
    for (double n : porosity_new)
        porosity_log << "," << std::setprecision(12) << n;
    porosity_log << "\n";
    porosity_log.close();
    
    std::cout << "[DEBUG] t_index = " << t_index
        << ", delta_volume[0] = " << delta_volume[0]
        << ", delta_n[0] = " << delta_n[0]
        << ", porosity_new[0] = " << porosity_new[0] << std::endl;
}
/**
 * - returns porosity values
 * @return vector of porosity values
 */
std::vector<double> reaction_module::get_porosity() const {
    arma::mat porosity_mat = components_for_factors.at("porosity")->get_data();
    return arma::conv_to<std::vector<double>>::from(porosity_mat);
}




