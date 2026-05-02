#include "trm.h"
#include <chrono>
#include <iostream>
#include <fstream> /////////////////////
#include "trm_react.h" 


using namespace std;
using namespace tinyxml2;

void trm_main::init_quantities(XMLElement *parent_elem)
{
    for (XMLElement *child = parent_elem->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
        string quantity_id = out.get_attr(child, "quantityID", false);
        if (quantity_id == "") {
            init_quantities(child);
        }
        else {
            string tmp_text = child->GetText();
            quantities[quantity_id] = out.trim_string(tmp_text);
        }
    }
}

/**
 * - initializes a variable by values given in a XML element
 * @param var_name variable name used in XML as a tag name
 * @param var_elem variable element
 * @param bc_time ID of time for boundary condition; less than zero means that it is not relevant for this variable
 */
void trm_main::init_variable(const string& var_name, XMLElement *var_elem, int bc_time)
{
    if (var_elem == nullptr) {
        log(WARNINGS) << "Variable " << var_name << " was not found in input file and will be calculated or its default value will be used instead.";
        return;
    }

    if (var_name != "DeltaX" && var_name != "DeltaY") {
        check_cell_count(var_elem, trans.get_cell_count(var_name));
    }else if (var_name == "DeltaX") {
        check_cell_count(var_elem, trans.get_ncols());
    }
    else if (var_name == "DeltaY") {
        check_cell_count(var_elem, trans.get_nrows());
    }

    component *curr_component = trans.get_variable(var_name, bc_time);
    unsigned curr_nrows, curr_ncols;
    if (var_name == "Position" || var_name == "GridFlow") {
        // position and grid flow is grid2grid -> number of rows/columns for it is equal to number of all cells for grid
        curr_nrows = curr_ncols = trans.get_cell_count("");
    }
    else if (var_name == "Volume" || var_name == "HydraulicHead" || var_name == "InOutFlow" || var_name == "Porosity" ||
        var_name == "HydraulicConductivityLongitudinal" || var_name == "HydraulicConductivityTransverse" || var_name == "InOutDiff") {
        curr_nrows = trans.get_nrows();
        curr_ncols = trans.get_ncols();
    }
    else if (var_name == "DeltaX") {
        curr_nrows = trans.get_ncols();
        curr_ncols = 1;
    }
    else if (var_name == "DeltaY") {
        curr_nrows = trans.get_nrows();
        curr_ncols = 1;
    }
    else {
        throw trm_error("Invalid variable name '" + var_name + "'.");
    }
    curr_component->init_from_string(
        out.get_child_elem_text(var_elem, var_elem->FirstChildElement()->Name()),
        var_elem->FirstChildElement()->Name(), out.get_attr(var_elem->FirstChildElement(), "directoryPath", false),
        var_name, out.get_attr(var_elem, "typeID"), curr_nrows, curr_ncols, &out,
        out.get_attr_double(var_elem, "clusteringCoefficient", false));
    log(BASIC) << "Variable " << var_name << " read from the input file: " << curr_component->get_input_file_name();
    double tmp_constant = curr_component->get_constant_value();
    if (!isnan(tmp_constant)) {
        log(BASIC) << "/ Domain constant value: " << tmp_constant;
    }
}

/**
 * - checks if component size defined in input file corresponds with the size set for computation
 * @param comp_elem component whose attributes "Nrows" and "Ncols" will be checked
 * @param cell_count number of cell count set for computation
 */
void trm_main::check_cell_count(XMLElement *comp_elem, unsigned cell_count)
{
    int ncols = -1, nrows = -1;
    istringstream(out.get_attr(comp_elem, "Nrows", false)) >> nrows;
    istringstream(out.get_attr(comp_elem, "Ncols", false)) >> ncols;
    // size attribute not set (vector in input)
    nrows = nrows == -1 ? 1 : nrows;
    ncols = ncols == -1 ? 1 : ncols;
    if (nrows * ncols != static_cast<int>(cell_count)) {
        ostringstream oss;
        oss << "Attributes 'Nrows' (" << nrows << ") and 'Ncols' (" << ncols << ") for " << comp_elem->Name() << " does not correspond to the cell count (" << cell_count << ").";
        throw trm_error(oss.str());
    }
}

/**
 * - initializes components by data defined in input XML file
 * @param tag_name name of XML tag corresponding with component category names
 * @param parent_element parent element for components
 */
void trm_main::init_components(const string& tag_name, XMLElement *parent_elem)
{
    bool use_combined_file = false;
    if (tag_name == "TransportComponents") {
        use_combined_file = trans.get_use_all_times_in_csv();
    }
    else if (tag_name == "Run" || tag_name == "SelectedOutputs" || tag_name == "SolutionComponents") {
        use_combined_file = react.get_use_all_times_in_csv();
    }
    map<string, arma::mat> data_all_times;
    // SolutionComponents are under the Run tag (in the past, it was the same tag as cell mapping had)
    XMLElement *first_component;
    string real_tag_name = tag_name;
    if (tag_name == "SolutionComponents") {
        first_component = out.get_child_elem(parent_elem, "Run", false);
        real_tag_name = "Run";
    }
    else {
        first_component = out.get_child_elem(parent_elem, tag_name, tag_name != "SelectedOutputs");
    }
    // RunCells is allowed to be empty, with no SolutionComponents or SelectedOutputs
    if (first_component == nullptr) {
        return;
    }
    // components for different times
    bool first_time = true;
    for (XMLElement *components = first_component;
        components != nullptr; components = components->NextSiblingElement(real_tag_name.c_str())) {
        if (components->NoChildren()) {
            continue;
        }
        unsigned time_step;
        string tmp_time_step = out.get_attr(components, "idTimeStep", false);
        if (tmp_time_step.empty()) {
            throw trm_error("Missing idTimeStep for components " + tag_name);
        }
        else {
            istringstream(tmp_time_step) >> time_step;
        }
        double time = 0;
        string tmp_time = out.get_attr(components, "Time", false);
        if (!tmp_time.empty()) {
            istringstream(tmp_time) >> time;
        }
        for (XMLElement *child = components->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
            trm_module *module;
            if (tag_name == "Run" || tag_name == "SelectedOutputs" || tag_name == "SolutionComponents") {
                module = &react;
            }
            else {
                module = &trans;
            }
            vector<unsigned> cell_ids;
            if (tag_name == "SelectedOutputs" || tag_name == "SolutionComponents" || tag_name == "Run") {
                if (module->get_output()->get_cell_output_type() == "list") {
                    list<unsigned> cell_ids_from_out = module->get_output()->get_cell_ids();
                    for (auto cell_id : cell_ids_from_out) {
                        cell_ids.push_back(cell_id);
                    }
                }
            }

            // skip the category if no data element is available
            if (child->NoChildren()) {
                continue;
            }
            string data_or_file = child->FirstChildElement()->Name(); // "Data", "IndexData", "FileCSV"
            string csv_dir = out.get_attr(child->FirstChildElement(), "directoryPath", false);
            string csv_name = out.get_child_elem_text(child, child->FirstChildElement()->Name());
            string component_id = out.get_attr(child, "id");
            string component_name = out.get_attr(child, "name", false);
            if (first_time && use_combined_file && data_or_file == "FileCSV") {
                string csv_dir_name = out.trim_string(csv_name);
                if (csv_dir.size() > 0) {
                    csv_dir_name = csv_dir + "/" + csv_name;
                }
                arma::mat comp_data_all_times;
                comp_data_all_times.load(csv_dir_name);
                // remove first row containing time
                data_all_times[component_id] = comp_data_all_times.submat(1, 0, comp_data_all_times.n_rows - 1, comp_data_all_times.n_cols - 1);
            }

            string component_type = "Component";
            string type_id = out.get_attr(child, "typeID");
            string data_type_id = out.get_attr(child, "dataTypeID");
            double clustering_coeff = out.get_attr_double(child, "clusteringCoefficient", false);
            check_cell_count(child, trans.get_cell_count(component_type));

            component comp;
            std::string data_for_init, data_or_file_for_init;
            if (use_combined_file && data_or_file == "FileCSV") {
                unsigned column = out.get_attr_unsigned(child->FirstChildElement(), "column");
                arma::mat comp_data = data_all_times[component_id];
                if (column >= comp_data.n_cols) {
                    ostringstream oss;
                    oss << "Data in the file '" << csv_name << "' does not contain column " << column << " which is required to be loaded.";
                    throw trm_error(oss.str());
                }
                comp_data = comp_data.col(column);
                ostringstream oss;
                oss << comp_data;
                data_for_init = oss.str();
                data_or_file_for_init = "Data";
            }
            else {
                data_for_init = csv_name;
                data_or_file_for_init = data_or_file;
            }
            comp.init_from_string(
                data_for_init, data_or_file_for_init, csv_dir,
                component_name, type_id, module->get_nrows(), module->get_ncols(), &out, clustering_coeff, cell_ids);
            comp.set_metadata(component_id, component_name, type_id, data_type_id, out.get_attr(child, "quantityID", false));
            comp.set_clustering_coeff(clustering_coeff);
            comp.set_time(time);
            module->add_component(comp, tag_name, time_step);

            if (first_time && use_combined_file && data_or_file == "FileCSV" &&
                (tag_name == "TransportComponents" || tag_name == "SolutionComponents" || tag_name == "SelectedOutputs")) {
                module->set_component_char(tag_name, component_name, "min", data_all_times[component_id].min());
                module->set_component_char(tag_name, component_name, "max", data_all_times[component_id].max());
            }
            log(BASIC) << "Component " << tag_name << " for time step " << time_step << " read from input file.";
        }
        first_time = false;
    }
}

/**
 * - initialiazes boundary conditions for calculation
 */
void trm_main::activate_boundary_conditions()
{
    log(BASIC) << "Activation of boundary conditions started.";
    vector<string> transport_names;
    map<unsigned, double> steps_for_bc = trans.get_time_steps();
    string map_component_id = react.get_map_component_id();
    for (auto& step_for_bc : steps_for_bc) {
        unsigned t_index = step_for_bc.first;
        vector_values bound_cond(arma::conv_to<vector<double>>::from(trans.get_component_data("InComponents", t_index, map_component_id)));
        map<unsigned, vector<double>> boundary_concs;
        react.activate_boundary_conditions(transport_names, bound_cond, boundary_concs, t_index);
        trans.set_boundary_conditions(transport_names, boundary_concs, t_index);
        log(BASIC) << "Boundary conditions activated for time step " << t_index << ".";
    }
    log(BASIC) << "Activation of boundary conditions ended.";
}

/**
 * - initialiazes and calculates transport and reaction modules for the given time range
 */
void trm_main::calculate()
{
    // *** START MĚŘENÍ ***
    auto start_time = std::chrono::high_resolution_clock::now();
    // ********************
    trans.remove_results();
    react.remove_results();
    
    //por_vot
    std::ofstream volume_log("corner_volumes.csv");
    volume_log << "time,top_left,middle,bottom_right\n";
    //
    
        
    trans.activate();
    vector<double> tmp_porosity = trans.get_component_data("Porosity", "", -1);
    std::cout << "calculate() - tmp_porosity.size() = " << tmp_porosity.size() << std::endl;

    if (tmp_porosity.empty()) {
        std::cout << "WARNING: tmp_porosity in calculate() is empty, using default 0.2" << std::endl;
        tmp_porosity = std::vector<double>(trans.get_nrows() * trans.get_ncols(), 0.2);
    }

    react.set_porosity(tmp_porosity);
    react.set_components_for_factors(&trans.porosity, &trans.volume, &trans.conductivity_long, &trans.conductivity_trans);
    react.init();
    activate_boundary_conditions();

    log(BASIC) << "Calculation of time steps loop started.";
    vector<double> transport_concs;
    vector<double> transport_concs_old;
    arma::rowvec tc;  
    arma::rowvec tc_old;
    double eps = 0.0;// 0.0011;
    /////////////////////////////////////////////////////////////////////////
    // mapping component Pas2Phr to be used in reaction part to calculate factors
    vector<double> mapping;
    vector<string> transport_names;
    current_bc_time = 0;
    unsigned initial_time_index = trans.get_time_init_id();
    unsigned t_index = initial_time_index;
    string map_component_id = react.get_map_component_id();

    double curr_time_step = trans.get_time_step(trans.time_init_id);
    double t;
    unsigned time_steps_count = 0;
    for (t = trans.time_init + curr_time_step; t < trans.time_end + trans.time_end * NUMERIC_EPS; t = t + curr_time_step) {
        time_steps_count++;
    }

    unsigned step_index = 0;

    fstream out;
    out.open("c:\\Trm\\norm.txt", fstream::out);

    for (t = trans.time_init + curr_time_step; t - curr_time_step < trans.time_end - trans.time_end * NUMERIC_EPS; t = t + curr_time_step) {

        progress_value = static_cast<unsigned>(100 * (static_cast<double>(t_index) - static_cast<double>(trans.get_time_init_id())) / static_cast<double>(time_steps_count));
        if (trans.is_bc_change_time(t_index)) {
            current_bc_time = t_index;
            curr_time_step = trans.get_time_step(current_bc_time);
            // initial conditions used only at zero time
            if (t_index == initial_time_index) {
                vector<double> tmp_values = arma::conv_to<vector<double>>::from(trans.get_component_data("TransportComponents", t_index, map_component_id));
                vector_values init_cond(tmp_values);
                react.activate(
                    transport_concs, transport_names, init_cond, trans.get_component_data("InComponents", t_index, map_component_id),
                    t_index, t - curr_time_step, trans.get_first_component_of_id("0"));
                trans.init(transport_concs, transport_names, initial_time_index);

                //BP KLschnko
                trans.diff_coeffs_mat.set_size(transport_names.size()+1, transport_names.size()+1);
                trans.diff_coeffs_mat.zeros();
                trans.diff_coeffs_mat(0, 0) = 1;
                for (int i = 1; i < transport_names.size()+1; i++)
                {
                    if (trans.diff_coeffs.count(transport_names[i-1]) == 1) 
                    {
                        trans.diff_coeffs_mat(i, i) = trans.diff_coeffs[transport_names[i-1]];
                    }
                    else {
                        trans.diff_coeffs_mat(i, i) = trans.diff_coeffs["Default"];
                    }
                }

                /*
                fstream tiskmatice;
                if (!tiskmatice.is_open()) { tiskmatice.open("matice2.txt", fstream::app); }
                if (tiskmatice.is_open())       //if is used to writing out to text file
                {
                    tiskmatice << "components_names:" << endl << trans.get_component_data("TransportComponents", t_index, map_component_id) << endl;
                    tiskmatice << "transport_names:" << endl;
                    for (int ijkl = 0; ijkl < transport_names.size(); ijkl++)
                    {
                        tiskmatice << transport_names[ijkl] << endl;
                       
                    }
                    tiskmatice << "diff_coeffs_mat:" << endl;
                    tiskmatice << trans.diff_coeffs_mat << endl;
                    //                    arma::rowvec tn_print = arma::conv_to<arma::rowvec>::from(transport_names);
                    //                    tiskmatice << "transport_names:" << endl << tn_print << endl;
                }
                if (tiskmatice.is_open()) { tiskmatice.close(); }
                */
            }
            // transport activation follow-up, maybe make modified grid flow BC time dependant and move it to transport activation
            trans.modify_grid_flow(t_index);
        }
        transport_concs_old = transport_concs;    //Transport_concs_old contains data from the previous run
        tc_old = arma::conv_to<arma::rowvec>::from(transport_concs);
        t_index++;
        //por_vot
        react.update_porosity_from_quartz_volume(t_index);
        trans.update_porosity(react.get_porosity()); // získej z reakčního modulu a předej transportnímu
    label:                                           //Restart with shorter "curr_time_step"
        if (t > trans.time_end)
        {
            curr_time_step = trans.time_end - t + curr_time_step;
            t = trans.time_end;
        }
        //por_vot
        unsigned ncells = trans.get_cell_count("");  // ZÍSKÁ POČET BUNĚK
        /*
        // diff_flows_mat
        std::ofstream log_diff("diff_flows_debug.txt", std::ios::app);
        log_diff << "t_index: " << t_index << "\n";
        log_diff << "diff_flows_mat (výřez 5x5):\n";
        log_diff << std::setprecision(12);
        log_diff << trans.diff_flows_mat.submat(
            0, 0,
            std::min(4u, ncells - 1),
            std::min(4u, ncells - 1)
        );
        log_diff << "\n";
        log_diff.close();
        */
        std::vector<double> current_por = trans.get_component_data("Porosity", "", -1);
        if (!current_por.empty()) {
            std::cout << "[DEBUG] t_index = " << t_index << ", porosity[0] = " << current_por[0] << std::endl;
        }
        else {
            std::cout << "[DEBUG] t_index = " << t_index << ", porosity is EMPTY!" << std::endl;
        }
        
        trans.calculate(t_index, t, transport_concs, transport_names, current_bc_time, mapping, curr_time_step);
		//por_vot
        unsigned nrows = trans.get_nrows();
        unsigned ncols = trans.get_ncols();
        unsigned bottom_right_index = nrows * ncols - 1;
        unsigned middle_index = (nrows / 2) * ncols + (ncols / 2);

        // Získání objemu kapaliny (inverzní diagonální matice => přepočítáme zpět)
        double top_left = trans.volume_diag_inverse(0, 0);
        double middle = trans.volume_diag_inverse(middle_index, middle_index);
        double bottom_right =  trans.volume_diag_inverse(bottom_right_index, bottom_right_index);

        volume_log << t << "," << top_left << "," << middle << "," << bottom_right << "\n";


        
        
        if (react.is_calculated_step(step_index)) {
// TOHLE NEMA BYT ZAKOMENTOVANE!!!
            react.calculate(t_index, t, curr_time_step, transport_concs, transport_names, mapping);
        }
        
        

        tc = arma::conv_to<arma::rowvec>::from(transport_concs);           //Variable tc contains concentractions vector, transformated from transport_concs


        arma::rowvec concentrace = ((tc - tc_old) / (tc + tc_old)) * 2;   // concentrace contains the difference between new and old concentrations elements divided by their average
        for (int i = 0; i < concentrace.n_cols; i++)                      //cycle changes every "nan", apperared in vector because of division by "0", to "0"
        {
            if (isnan(concentrace(i)))                                    //checking if vector element is equal to "nan"
            {
                concentrace(i) = 0;                                      //if so, change it to "0"
            }
        }


        if (out.is_open())       //if is used to writing out to text file
        {
            out << arma::norm(concentrace, 2) << "/___/" << curr_time_step << "/___/" << t_index << "/___/" << t << endl;   //writing out "norm<<curr_time_step<<t_index<<t" to text file
        }

        if (eps > 0) {
            if (arma::norm(concentrace, 2) < eps * 0.5)   //if norm of "arma::rowvec concentrace = ((tc - tc_old) / (tc + tc_old)) * 2" is smaller than half of the "eps"
            {                                             // so if norm of "concentrace" is really far from eps         //This helps to avoid the problem with repeating same step
                curr_time_step = curr_time_step * 1.1;   //encrease "curr_time_step" 
            }
            else if (arma::norm(concentrace, 2) > eps)   //else if norm of "arma::rowvec concentrace = ((tc - tc_old) / (tc + tc_old)) * 2" is bigger than "eps"
            {
                curr_time_step = curr_time_step * 0.5;   //decrease curr_time_step and restart calculation
                transport_concs = transport_concs_old;   // Return to variable "transport_concs" concentrations from the start of this run
                t = t - curr_time_step;                  // Return to time from the start of this run
                goto label;                              //Restart with shorter "curr_time_step"
            }
        }
 
        step_index++;
        
    }
    out.close();

	//por_vot
    volume_log.close();

    log(BASIC) << "Calculation of time steps loop ended.";
    react.close();
    // *** KONEC MĚŘENÍ A VÝPIS ***
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end_time - start_time;

    // 1. Výpis do konzole
    std::cout << "\n------------------------------------------------" << std::endl;
    std::cout << " Vypocet dokoncen!" << std::endl;
    std::cout << " Celkovy cas simulace: " << elapsed.count() << " sekund" << std::endl;
    std::cout << "------------------------------------------------\n" << std::endl;

    // 2. Zápis do souboru (režim append - přidává na konec)
    std::ofstream time_file("vysledky_rychlosti.txt", std::ios::app);
    if (time_file.is_open()) {
        // Můžete si sem přidat i poznámku, např. zda je to verze s n=1.0 nebo n=1.2
        time_file << "Simulace dokoncena. Cas: " << elapsed.count() << " s" << std::endl;
        time_file.close();
    }
    // ****************************
} 

/**
 * - initializes a variable for boundary conditions change times
 * @param parent_elem parent element storing defined variable
 * @param var_name variable name
 */
void trm_main::init_var_for_bc_times(XMLElement* parent_elem, string var_name)
{
    bool is_var_mandatory = var_name == "InOutFlow";
    vector<XMLElement*> var_for_bc_times = out.get_child_elems(parent_elem, var_name, is_var_mandatory);
    for (unsigned v = 0; v < var_for_bc_times.size(); v++) {
        component tmp_component;
        if (var_name == "InOutFlow") {
            tmp_component.set_metadata("", "", "sparseVector", "double", "4");
        }
        else if (var_name == "HydraulicHead") {
            tmp_component.set_metadata("", "", "denseVector", "double", "2");
        }
        else if (var_name == "GridFlow") {
            tmp_component.set_metadata("", "", "sparseMatrix", "double", "4");
        }
        unsigned curr_bc_time = out.get_attr_unsigned(var_for_bc_times[v], "idTimeStep");
        if (!trans.is_bc_change_time(curr_bc_time)) {
            ostringstream oss;
            oss << curr_bc_time;
            throw trm_error("Variable '" + var_name + "' is defined for boundary conditions change time " + oss.str() + " which does not exist.");
        }
        if (var_name == "InOutFlow") {
            trans.in_out_flow[curr_bc_time] = tmp_component;
        }
        else if (var_name == "HydraulicHead") {
            trans.hydraulic_head[curr_bc_time] = tmp_component;
        }
        else if (var_name == "GridFlow") {
            trans.grid_flow[curr_bc_time] = tmp_component;
        }
        init_variable(var_name, var_for_bc_times[v], static_cast<int>(curr_bc_time));
    }
}

/**
 * - loads settings and input data from XML file
 * @param input_file name of XML file
 * @param require_all_comps whether error should be thrown in case of missing components
 */
void trm_main::load_inputs(string input_file, bool require_all_comps)
{
    XMLError result = xmldoc.LoadFile(input_file.c_str());
    if (result != tinyxml2::XML_SUCCESS) {
        throw trm_error("Loading of input XML file failed");
    }

    XMLElement *root_elem = xmldoc.FirstChildElement("TRM");
    if (root_elem == nullptr) {
        throw trm_error("No root element in input XML file");
    }
    XMLElement *run_cells = nullptr;
    for (XMLElement *child = root_elem->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
        string tag_name = child->Name();
        if (tag_name == "LogFile") {
            log.set_values(
                out.get_attr(child, "filePrefix"), out.get_attr(child, "fileSuffix"), out.get_attr(child, "logDetails"));
            log.start_logging();
            log(BASIC) << "Input data loaded from the XML file '" + input_file + "'.";
        }
        if (tag_name == "Quantities") {
            init_quantities(child);
        }
        else if (tag_name == "TransportModule") {
            log(BASIC) << "Initialization of the transport module started.";
            trans.set_metadata(
                out.get_attr(child, "name"), out.get_attr(child, "version"), out.get_attr(child, "type"),
                out.get_attr_double(child, "numTolerance", false));
            trans.check_version();
            XMLElement *time_elem = out.get_child_elem(child, "Time");
            trans.load_time(time_elem);

            XMLElement *grid = out.get_child_elem(child, "GridSize");
            trans.set_grid_size(out.get_child_elem_unsigned(grid, "Nrows"), out.get_child_elem_unsigned(grid, "Ncols"));

            if (require_all_comps || out.get_child_elem(child, "GridElements", false) != nullptr) {
                XMLElement *grid_elems = out.get_child_elem(child, "GridElements");
                init_variable("Volume", out.get_child_elem(grid_elems, "Volume", true));                
                init_variable("DeltaX", out.get_child_elem(grid_elems, "DeltaX", true));
                init_variable("DeltaY", out.get_child_elem(grid_elems, "DeltaY", true));
                init_variable("InOutDiff", out.get_child_elem(grid_elems, "InOutDiff", true));
                init_variable("Porosity", out.get_child_elem(grid_elems, "Porosity", false));
                init_variable("HydraulicConductivityLongitudinal", out.get_child_elem(grid_elems, "HydraulicConductivityLongitudinal", false));
                init_variable("HydraulicConductivityTransverse", out.get_child_elem(grid_elems, "HydraulicConductivityTransverse", false));
                vector<string> vars_for_bc_times { "InOutFlow", "HydraulicHead" };
                for (auto var_name : vars_for_bc_times) {
                    init_var_for_bc_times(grid_elems, var_name);
                }
            }
            if (require_all_comps || out.get_child_elem(child, "GridElements2GridElements", false) != nullptr) {
                XMLElement *grid2grid_elems = out.get_child_elem(child, "GridElements2GridElements");
                init_variable("Position", out.get_child_elem(grid2grid_elems, "Position", false));
                init_var_for_bc_times(grid2grid_elems, "GridFlow");
            }
            vector<string> comp_names{"InComponents", "TransportComponents"};
            for (auto comp_name : comp_names) {
                if (require_all_comps || out.get_child_elem(child, comp_name, false) != nullptr) {
                    init_components(comp_name, child);
                }
            }
            XMLElement* diff_coeffs_elem = out.get_child_elem(child, "DiffusionCoefficients");
            trans.load_diff_coeffs(diff_coeffs_elem);

            XMLElement* diff_exp_elem = out.get_child_elem(child, "DiffusionExponent", false);
            if (diff_exp_elem != nullptr) {
                // Načtení textového obsahu tagu jako double
                trans.exponent_n = out.get_elem_double(diff_exp_elem);
                log(BASIC) << "DEBUG: Nacteny exponent n = " << trans.exponent_n;
                log(BASIC) << "Exponent n pro dynamickou difuzi nacten: " << trans.exponent_n << ".";
            }
            else {
                // Nastavení bezpečné výchozí hodnoty (např. 1.0) pro případ, že tag chybí.
                trans.exponent_n = 1.0;
                log(WARNINGS) << "Tag <DiffusionExponent> nebyl nalezen. Pouzita vychozi hodnota n = 1.0.";
            }
            XMLElement* density_elem = out.get_child_elem(child, "WaterDensity", false);
            if (density_elem != nullptr) {
                trans.water_density = out.get_elem_double(density_elem);
                log(BASIC) << "Water density nacteno z XML: " << trans.water_density;
            }
            else {
                trans.water_density = 1.0;
                // Volitelné: logovat, že se používá default
                // log(BASIC) << "Water density nenalezeno, pouzita vychozi hodnota 1.0.";
            }
        }
        else if (tag_name == "ReactionModule") {
            out_react.set_xmldoc(&xmldoc);
            out_react.set_type("Reaction");
            out_phreeq.set_xmldoc(&xmldoc);
            out_phreeq.set_type("Reaction");
            react.set_output(&out_react);
            react.set_output_phreeq(&out_phreeq);

            react.set_time(999, trans.time_init, trans.time_end);
            react.set_time_steps(trans.get_time_steps());

            react.set_grid_size(trans.get_nrows(), trans.get_ncols());
            react.set_metadata(
                out.get_attr(child, "name"), out.get_attr(child, "version"), out.get_attr_unsigned(child, "runReactionStep"));
            react.set_nthreads(out.get_child_elem_text(child, "Nthreads"));
            react.set_database(out.get_file_name_path(out.get_child_elem(child, "PhreeqcDatabase")));

            XMLElement *on_init_elem = out.get_child_elem(child, "OnInit");
            for (const XMLAttribute *attr = on_init_elem->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
                string tmp_name = attr->Name();
                react.set_setting(tmp_name, attr->Value());
            }
            for (XMLElement *curr_elem = on_init_elem->FirstChildElement(); curr_elem != nullptr; curr_elem = curr_elem->NextSiblingElement()) {
                string tmp_tag_name = curr_elem->Value();
                if (tmp_tag_name == "ClusterAnalysisFactors") {
                    react.set_factors_file(out.get_file_name_path(curr_elem, false));
                }
                else {
                    react.add_condition(curr_elem->Value(), out.get_attr(curr_elem, "mapValue"), out.get_file_name_path(curr_elem));
                }
            }
            XMLElement *on_activation = out.get_child_elem(child, "OnActivation");
            react.load_activation_setting(on_activation);
            component map_comp = trans.get_first_component_of_id(react.get_map_component_id());
            map_comp.set_quantity_id("");
            react.add_component(map_comp, "SolutionComponents", 0);

            run_cells = out.get_child_elem(child, "RunCells");
            for (const XMLAttribute *attr = run_cells->FirstAttribute(); attr != nullptr; attr = attr->Next()) {
                string name = attr->Name();
                // run settings not dependent on time anymore, but still keep it there - always for time 0
                if (name == "saturation" || name == "density" || name == "pressure" || name == "temperature") {
                    react.set_run_setting("0", name, attr->Value());
                }
                else {
                    react.set_setting(attr->Name(), attr->Value());
                }
            }

            XMLElement *run_outputs = out.get_child_elem(out.get_child_elem(child, "PhreeqcOutputs"), "RunOutputs");
            out_phreeq.set_values(
                out.get_attr(run_outputs, "writeCells"), out.get_attr(run_outputs, "writeSteps"), out.get_attr(run_outputs, "directoryPath"),
                false, false, out.get_attr(run_outputs, "prefixFilename"));
            out_phreeq.set_cell_ids(out.get_attrs_from_children_unsigned(run_outputs, "WriteCell", "id"));
            out_phreeq.set_step_ids(out.get_attrs_from_children_unsigned(run_outputs, "WriteStep", "id"));

        }
        else if (tag_name == "ResultFile") {
            out.load_output_settings(child, "Transport");
            out.set_xmldoc(&xmldoc);
            out_observation.set_xmldoc(&xmldoc);
            trans.set_output(&out);

            if (out.get_child_elem(child, "Reaction", false) != nullptr) {
                out_react.load_output_settings(child, "Reaction");
                // after output settings to read resulting data (if available) only for relevant cells
                if (run_cells != nullptr) {
                    init_components("SolutionComponents", run_cells);
                    init_components("SelectedOutputs", run_cells);
                }
            }

            react.set_output_observation(&out_observation);
            if (out.get_child_elem(child, "Observation", false) != nullptr) {
                out_observation.load_output_settings(child, "Observation");
            }
        }
    }


    log(BASIC) << "Input data loaded from the XML file '" + input_file + "'.";

}

/**
 * - initializes settings by default values
 */
void trm_main::set_default_settings()
{
    out.set_xmldoc(&xmldoc);
    out.set_type("Transport");
    out.set_values("all", "all", "results", true, false, "results.xml");
    trans.set_output(&out);
    out_react.set_xmldoc(&xmldoc);
    out_react.set_type("Reaction");
    out_react.set_values("all", "all", "results", true, false, "results.xml");
    react.set_output(&out_react);
    out_phreeq.set_xmldoc(&xmldoc);
    out_phreeq.set_type("Reaction");
    out_phreeq.set_values("all", "all", "results", true, false, "results");
    react.set_output_phreeq(&out_phreeq);
    out_observation.set_xmldoc(&xmldoc);
    out_observation.set_type("Observation");
    out_observation.set_values("none", "none", "results", true, false, "results.xml");
    react.set_output_observation(&out_observation);
    log.set_values("trm_", "log", "Nothing");
    trans.set_metadata("TRM", TRM_VERSION, "console", numeric_limits<double>::quiet_NaN());
    trans.set_time(0, 0, 10);
    react.set_time(0, 0, 10);
    map<unsigned, double> tmp_steps;
    tmp_steps[0] = 1;
    trans.set_time_steps(tmp_steps);
    react.set_time_steps(tmp_steps);
    trans.set_grid_size(20, 1);
    react.set_grid_size(trans.get_nrows(), trans.get_ncols());
    trans.volume.init_from_string("5", "Data", "", "Volume", "denseVector", trans.get_nrows(), trans.get_ncols(), &out, numeric_limits<double>::quiet_NaN());
    arma::sp_mat tmp;
    tmp.set_size(20, 1);
    tmp(0, 0) = -1;
    tmp(19, 0) = 1;
    trans.in_out_flow[0].set_metadata("", "", "sparseVector", "double", "4");
    trans.in_out_flow[0].set_data_sparse(tmp, true);
    arma::mat tmp_bc_mapping(20, 1, arma::fill::zeros);
    tmp_bc_mapping(0, 0) = 100;
    trans.create_component("InComponents", 0, 0, "0", "Pas2Phr", "sparseMatrix", "double", "101", tmp_bc_mapping);
    arma::mat tmp_ic_mapping(20, 1, arma::fill::zeros);
    tmp_ic_mapping.fill(3);
    trans.create_component("TransportComponents", 0, 0, "0", "Pas2Phr", "denseMatrix", "double", "101", tmp_ic_mapping);

    react.set_metadata("PhreeqCRM", "3.3.11-12535", 1);
    react.set_nthreads("8");
    react.set_database("inputs/phreeqc.dat");
    react.add_condition("InitCond", "3", "inputs/domain3.phr");
    react.add_condition("BorderCond", "100", "inputs/bc_domain2.phr");
    react.set_activation_setting("MapComponent", true, "0");
    react.create_component("SolutionComponents", 0, 0, "0", "Pas2Phr", "denseMatrix", "double", "101", tmp_ic_mapping);
    vector<string> tmp_sett = {
        "writeOutput", "errorHandlerMode", "componentH2O", "rebalanceFraction", "rebalanceByCell", "useSolutionDensityVolume",
        "setPartitionUZSolids", "unitsSolution", "unitsPPassemblage", "unitsExchange", "unitsSurface", "unitsGasPhase",
        "unitsSSassemblage", "unitsKinetics", "timeConversion", "representativeVolume" };
    for (unsigned s = 0; s < tmp_sett.size(); s++) {
        string sett_value = "1";
        if (tmp_sett[s] == "writeOutput" || tmp_sett[s] == "rebalanceByCell") {
            sett_value = "true";
        }
        else if (tmp_sett[s] == "useSolutionDensityVolume" || tmp_sett[s] == "setPartitionUZSolids" || tmp_sett[s] == "componentH2O") {
            sett_value = "false";
        }
        else if (tmp_sett[s] == "rebalanceFraction") {
            sett_value = "0.5";
        }
        else if (tmp_sett[s] == "timeConversion") {
            sett_value = "1.1574e-5";
        }
        react.set_setting(tmp_sett[s], sett_value);
    }
    vector<string> tmp_run_sett = { "saturation", "temperature", "pressure", "density" };
    vector<string> tmp_values = { "1", "20", "1", "1" };
    for (unsigned s = 0; s < tmp_run_sett.size(); s++) {
        react.set_run_setting("0", tmp_run_sett[s], tmp_values[s]);
    }
    vector<double> tmp_porosity = trans.get_component_data("Porosity", "", -1);
    react.set_porosity(tmp_porosity);
}

/**
 * - saves settings, input data and results to XML file
 * @param input_file name of XML file to be created
 */
void trm_main::save_inputs(const string& input_file)
{
    log(BASIC) << "Saving input/results file '" << input_file << "' started.";
    bool is_xmldoc = !(xmldoc.RootElement() == nullptr);
    if (!is_xmldoc) {
        XMLDeclaration *declaration = xmldoc.NewDeclaration();
        xmldoc.InsertEndChild(declaration);
        XMLElement *new_root = xmldoc.NewElement("TRM");
        xmldoc.InsertEndChild(new_root);
        out.set_xmldoc(&xmldoc);
        out_react.set_xmldoc(&xmldoc);
    }
    XMLElement *root_elem = xmldoc.FirstChildElement("TRM");
    XMLElement *log_file_elem = out.create_element(root_elem, "LogFile", true);
    log_file_elem->SetAttribute("filePrefix", log.get_file_prefix().c_str());
    log_file_elem->SetAttribute("fileSuffix", log.get_file_suffix().c_str());
    log_file_elem->SetAttribute("logDetails", log.get_log_details().c_str());

    XMLElement *quantities_elem = out.create_element(root_elem, "Quantities", true);
    vector<string> tmp_quantities = { "None", "Time", "Length", "Volume", "Flow", "Conductivity", "Temperature", "Pressure", "Mass" };
    vector<string> tmp_quantities_id = { "0", "1", "2", "3", "4", "5", "31", "32", "33" };
    vector<string> tmp_quantities_conc = { "Liquids", "Phases", "Gases" };
    vector<string> tmp_quantities_conc_id = { "101", "102", "103" };
    for (unsigned q = 0; q < tmp_quantities.size(); q++) {
        if (quantities.find(tmp_quantities_id[q]) != quantities.end()) {
            XMLElement *tmp_quant_elem = xmldoc.NewElement(tmp_quantities[q].c_str());
            tmp_quant_elem->SetAttribute("quantityID", tmp_quantities_id[q].c_str());
            tmp_quant_elem->SetText(quantities[tmp_quantities_id[q]].c_str());
            quantities_elem->InsertEndChild(tmp_quant_elem);
        }
    }
    XMLElement *conc_elem = out.create_element(quantities_elem, "Concentration", true);
    for (unsigned qc = 0; qc < tmp_quantities_conc.size(); qc++) {
        if (quantities.find(tmp_quantities_conc_id[qc]) != quantities.end()) {
            XMLElement *tmp_quant_conc_elem = xmldoc.NewElement(tmp_quantities_conc[qc].c_str());
            tmp_quant_conc_elem->SetAttribute("quantityID", tmp_quantities_conc_id[qc].c_str());
            tmp_quant_conc_elem->SetText(quantities[tmp_quantities_conc_id[qc]].c_str());
            conc_elem->InsertEndChild(tmp_quant_conc_elem);
        }
    }

    trans.serialize();
    react.serialize();

    serialize_result_file(root_elem);

    XMLError result = xmldoc.SaveFile(input_file.c_str());
    if (result != tinyxml2::XML_SUCCESS) {
        throw trm_error("Saving of input XML file failed.");
    }
    log(BASIC) << "Saving input/results file '" << input_file << "' ended.";
}

/**
 * - serializes all output settings
 * @param root_elem root element of XML document
 */
void trm_main::serialize_result_file(XMLElement *root_elem)
{
    XMLElement *resul_file_elem = out.create_element(root_elem, "ResultFile", true);
    resul_file_elem->SetAttribute("directoryPath", out.get_directory().c_str());
    resul_file_elem->SetAttribute("filename", out.get_file_name().c_str());
    resul_file_elem->SetAttribute("useCsvSubdirs", out.get_use_csv_subdirs());
    resul_file_elem->SetAttribute("useObservation", out.get_use_observation());
    XMLElement *resul_trans_elem = out.create_element(resul_file_elem, "Transport", true);
    out.serialize_output_settings(resul_trans_elem);
    XMLElement *resul_react_elem = out.create_element(resul_file_elem, "Reaction", true);
    out_react.serialize_output_settings(resul_react_elem);
    if (out_observation.get_is_available()) {
        XMLElement *resul_obser_elem = out.create_element(resul_file_elem, "Observation", true);
        out_observation.serialize_output_settings(resul_obser_elem);
    }
}

/**
 * - saves results, just calls save_inputs() with default output file
 */
void trm_main::save_results()
{
    save_inputs(out.get_dir_file_name().c_str());
}


