#include "trm_inout.h"

using namespace std;
using namespace tinyxml2;

log_levels log_level;
string log_filename;

log_to_file::log_to_file(log_levels log_level)
{
    if (log_level != NOTHING) {
        auto now = chrono::system_clock::now();
        auto ms = chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        auto timer = chrono::system_clock::to_time_t(now);
        tm bt = *localtime(&timer);
        buffer << put_time(&bt, "%Y-%m-%d %H:%M:%S") << '.' << setfill('0') << setw(3) << ms.count() << ":\t";
    }
}

log_to_file::~log_to_file()
{
    if (log_level != NOTHING) {
        buffer << endl;
        ofstream log_stream;
        log_stream.open(log_filename, ios::app);
        if (!log_stream) {
            throw trm_error("The log file '" + log_filename + "' cannot be opened.");
        }
        log_stream << buffer.str();
        log_stream.close();
    }
}

void log_file::set_values(const string& prefix, const string& suffix, const string& log_details)
{
    file_prefix = prefix;
    file_suffix = suffix;
    this->log_details = log_details;
}

void log_file::start_logging()
{
    ostringstream oss;
    time_t now_time = time(nullptr);
    oss << file_prefix << put_time(localtime(&now_time), "%Y%m%d-%H%M%S") << file_suffix;
    log_filename = oss.str();

    if (log_details == "Nothing") {
        log_level = NOTHING;
    }
    else if (log_details == "ErrorsWarnings") {
        log_level = WARNINGS;
    }
    else if (log_details == "BasicMessages") {
        log_level = BASIC;
    }
    else if (log_details == "TransportStepMessages") {
        log_level = TRANSPORT_STEP;
    }
    else if (log_details == "CellMessages") {
        log_level = CELL;
    }
    else {
        log_level = BASIC_COMPONENT;
    }

    if (log_level != NOTHING) {
        ofstream log_stream;
        log_stream.open(log_filename);
        if (!log_stream) {
            throw trm_error("The log file '" + log_filename + "' cannot be opened.");
        }
        is_active = true;
        log_stream << put_time(localtime(&now_time), "%Y-%m-%d %H:%M:%S") << ":\tLog file created for level " << log_details << "\n";
        log_stream.close();
    }
}

/**
 * - sets file name and path for it for resulting XML file
 * @param directory directory of the file
 * @param file_name name of the file
 */
void outputter::set_dir_file(const string& directory, const string& file_name)
{
    this->directory = directory;
    this->file_name = file_name;
}

/**
 * - sets properties for outputting resulting files
 * @param cell_output_type defines which cells will be outputted ("all" or "none", for reaction part also "list")
 * @param step_output_type defines which time steps will be outputted (one of "all", "none", "last", "list")
 * @param directory directory of the file
 * @param use_csv_subdirs whether CSV files with results will be saved to subdirectories
 * @param use_observation whether observation files will be outputted
 * @param file_name name of the file
 */
void outputter::set_values(const string& cell_output_type, const string& step_output_type, const string& directory,
    bool use_csv_subdirs, bool use_observation, const string& file_name)
{
    vector<string> tmp_types { "none", "all" };
    if (!is_transport()) {
        tmp_types.push_back("list");
    }
    if (find(tmp_types.begin(), tmp_types.end(), cell_output_type) == tmp_types.end()) {
        throw trm_error("Invalid cell output type '" + cell_output_type + "'.");
    }
    this->cell_output_type = cell_output_type;

    tmp_types.push_back("list");
    tmp_types.push_back("last");
    if (find(tmp_types.begin(), tmp_types.end(), step_output_type) == tmp_types.end()) {
        throw trm_error("Invalid step output type '" + step_output_type + "'.");
    }
    this->step_output_type = step_output_type;

    this->use_csv_subdirs = use_csv_subdirs;
    this->use_observation = use_observation;
    set_dir_file(directory, file_name);
}

/**
 * - sets step type and directory of output
 * @param step_output_type defines which time steps will be outputted (one of "all", "last", "list")
 * @param directory directory of the output files
 */
void outputter::set_step_type_dir(const string& step_output_type, const string& directory)
{
    this->step_output_type = step_output_type;
    set_dir_file(directory, file_name);
}

/**
 * - gets file name with its path
 * @return file name including path
 */
std::string outputter::get_dir_file_name() {
    if (directory == "") {
        return file_name;
    }
    else {
        return directory + "/" + file_name;
    }
}

/**
 * - check if given cell should be outputted
 * @param cell_id cell index, 0-based
 * @return whether to output the cell
 */
bool outputter::is_cell_for_output(unsigned cell_id)
{
    return cell_output_type == "all" || (cell_output_type == "list" && has_cell_id(cell_id + 1));
}

/**
 * - check if given step should be outputted
 * @param step_id step ID
 * @param last_time_id ID of last time step
 * @return whether to output the step
 */
bool outputter::is_step_for_output(unsigned step_id, unsigned last_time_id)
{
    return (step_output_type == "all" && step_id % loop_step == 0)
        || (step_output_type == "last" && step_id == last_time_id)
        || (step_output_type == "list" && has_step_id(step_id));
}

/**
 * - checks if a given string can be converted to a number
 * @param str string to be checked
 * @return the same input string
 */
string outputter::is_number_string(const string& str)
{
    if (!str.empty() && str.find_first_not_of("0123456789.-e") == string::npos) {
        return str;
    }
    else {
        throw trm_error("String '" + str + "' cannot be converted to number");
    }
}

string outputter::get_attr(const XMLElement *elem, const char *attr_name, bool required)
{
    if (elem->Attribute(attr_name) != nullptr) {
        return elem->Attribute(attr_name);
    }
    else if (!required) {
        return "";
    }
    else {
        throw trm_error("Attribute '" + static_cast<string>(attr_name) + "' not found for element '" + elem->Name() + "' in input XML file.");
    }
}

/**
 * - gets attribute of an element as boolean value
 * @param elem element whose attribute will be returned
 * @param attr_name name of the attribute
 * @param required whether error is thrown if attribute does not exist
 * @return attribute value
 */
bool outputter::get_attr_boolean(const XMLElement *elem, const string& attr_name, bool required)
{
    string tmp = this->get_attr(elem, attr_name.c_str(), required);
    if (tmp == "true") {
        return true;
    }
    else {
        return false;
    }
}

/**
 * - gets attribute of an element as unsigned
 * @param elem element whose attribute will be returned
 * @param attr_name name of the attribute
 * @return attribute value
 */
unsigned outputter::get_attr_unsigned(const XMLElement *elem, const string& attr_name)
{
    unsigned tmp_value;
    istringstream(this->is_number_string(this->get_attr(elem, attr_name.c_str()))) >> tmp_value;
    return tmp_value;
}

/**
 * - gets element attributed retyped to double
 * @param element element whose attribute is to be find
 * @param attr_name name of the attribute
 * @param required whether error is thrown if attribute does not exist
 * @return attribute value, NaN if the attribute does not exist
 */
double outputter::get_attr_double(const XMLElement *elem, const char *attr_name, bool required)
{
    string tmp_attr = this->get_attr(elem, attr_name, required);
    if (tmp_attr == "" && !required) {
        return numeric_limits<double>::quiet_NaN();
    }
    double tmp_value;
    istringstream(this->is_number_string(tmp_attr)) >> tmp_value;
    return tmp_value;
}

/**
 * - gets text of a child element
 * @param elem element whose child will be used for getting the text
 * @param child_name name of the child
 * @return text of the element, can be empty
 */
string outputter::get_child_elem_text(XMLElement *elem, const char *child_name)
{
    const char *text = get_child_elem(elem, static_cast<string>(child_name))->GetText();
    if (text == nullptr) {
        return "";
    }
    else {
        return text;
    }
}

/**
 * - gets text of a child element as unsigned value
 * @param elem element whose child will be used
 * @param child_name name of required child
 * @return value of text of child as unsigned
 */
unsigned outputter::get_child_elem_unsigned(XMLElement *elem, const char *child_name)
{
    unsigned tmp_value;
    istringstream(this->is_number_string(this->get_child_elem_text(elem, child_name))) >> tmp_value;
    return tmp_value;
}

/**
 * - gets text of an element as unsigned value
 * @param elem element whose text will be obtained
 * @return value of text as unsigned
 */
unsigned outputter::get_elem_unsigned(XMLElement *elem)
{
    unsigned tmp_value;
    istringstream(this->is_number_string(static_cast<string>(elem->GetText()))) >> tmp_value;
    return tmp_value;
}

/**
 * - get value of element text retyped to double
 * @param elem element whose text will be retyped
 * @return element text as double
 */
double outputter::get_elem_double(XMLElement *elem)
{
    double tmp_value;
    istringstream(this->is_number_string(elem->GetText())) >> tmp_value;
    return tmp_value;
}

/**
 * - gets unsigned values from child elements
 * @param elem element whose children will be used for getting the values
 * @param child_name name of children that will be used, others are ignored
 * @return vector of values, can be empty
 */
vector<unsigned> outputter::get_child_elems_unsigned(XMLElement *elem, const char *child_name)
{
    vector<unsigned> tmp_vector;
    unsigned tmp_value;
    string tmp_text;
    for (XMLElement *child = elem->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
        if (static_cast<string>(child->Name()) == child_name) {
            tmp_text = static_cast<string>(child->GetText());
            istringstream(this->is_number_string(tmp_text)) >> tmp_value;
            tmp_vector.push_back(tmp_value);
        }
    }
    return tmp_vector;
}

double outputter::get_child_elem_double(XMLElement *elem, const char *child_name)
{
    double tmp_value;
    istringstream(this->is_number_string(this->get_child_elem_text(elem, child_name))) >> tmp_value;
    return tmp_value;
}

/**
 * - trims left and right whitespace from a string
 * @param to_trim string to be trimmed
 */
string outputter::trim_string(string& to_trim)
{
    to_trim.erase(to_trim.begin(), find_if(to_trim.begin(), to_trim.end(), [](int ch) {
        return !isspace(ch);
    }));
    to_trim.erase(find_if(to_trim.rbegin(), to_trim.rend(), [](int ch) {
        return !isspace(ch);
    }).base(), to_trim.end());

    return to_trim;
}

/**
 * - gets file name with path for given element
 * @param elem element whose content is file name and which has the attribute "directoryPath"
 * @param file_required whether file is not allowed to be empty
 * @return file name with path
 */
string outputter::get_file_name_path(XMLElement *elem, bool file_required)
{
    const char *file_char = elem->GetText();
    string file;
    if (file_char == nullptr) {
        if (file_required) {
            string elem_name = elem->Name();
            throw trm_error("Missing file name in element '" + elem_name + "'.");
        }
    }
    else {
        file = elem->GetText();
    }
    file = trim_string(file);
    string path;
    if (file_char != nullptr) {
        path = get_attr(elem, "directoryPath", false);
        if (trim_string(path) != "") {
            return trim_string(path) + "/" + file;
        }
    }
    return file;
}

/**
 * - splits string by the last occurence of given delimiter to two parts
 * @param text file name with path to be splitted
 * @return resulting two strings
 */
vector<string> outputter::split_file_name_path(const string& file_name_path)
{
    vector<string> separated;
    size_t pos_last = file_name_path.find_last_of("/");
    if (pos_last == string::npos) {
        separated.push_back(file_name_path);
        separated.push_back("");
    }
    else {
        separated.push_back(file_name_path.substr(0, pos_last));
        if (pos_last + 1 < file_name_path.length()) {
            separated.push_back(file_name_path.substr(pos_last + 1, file_name_path.length() - 1));
        }
        else {
            separated.push_back("");
        }
    }
    return separated;
}

/**
 * - finds child element with given name
 * @param elem parent element of the child to be find
 * @param child_name name of the child
 * @param required if true, exception will be thrown if child does not exist; otherwise nullptr is returned
 * @param get_last whether the last child element instead of the first one will be returned
 * @return child element or nullptr
 */
XMLElement* outputter::get_child_elem(XMLElement *elem, const string& child_name, bool required, bool get_last)
{
    if (!get_last && elem->FirstChildElement(child_name.c_str()) != nullptr) {
        return elem->FirstChildElement(child_name.c_str());
    }
    else if (get_last && elem->LastChildElement(child_name.c_str()) != nullptr) {
        return elem->LastChildElement(child_name.c_str());
    }
    else if (!required) {
        return nullptr;
    }
    else {
        throw trm_error("Element " + child_name + " not found in input XML file");
    }
}

/**
 * - finds child elements with given name
 * @param elem parent element of the child to be find
 * @param child_name name of child
 * @param required if true, exception will be thrown if any child does not exist; otherwise nullptr is returned
 * @return vector of child elements or nullptr
 */
vector<XMLElement*> outputter::get_child_elems(XMLElement *elem, const string& child_name, bool required)
{
    vector<XMLElement*> tmp_vector;
    for (XMLElement *child = elem->FirstChildElement(child_name.c_str()); child != nullptr; child = child->NextSiblingElement(child_name.c_str())) {
        tmp_vector.push_back(child);
    }
    if (required && tmp_vector.size() == 0) {
        throw trm_error("Element '" + child_name + "' not found as a child of '" + elem->Name() + "' in input XML file");
    }
    return tmp_vector;
}

/**
 * - deletes child elements with given name
 * @param elem parent element of the children to be deleted
 * @param child_name name of child
 */
void outputter::delete_child_elems(XMLElement *elem, const string& child_name)
{
    vector<XMLElement*> children_to_delete;
    for (XMLElement *child = elem->FirstChildElement(child_name.c_str()); child != nullptr; child = child->NextSiblingElement(child_name.c_str())) {
        children_to_delete.push_back(child);
    }
    for (unsigned e = 0; e < children_to_delete.size(); e++) {
        elem->DeleteChild(children_to_delete[e]);
    }
}

/**
 * - gets list of unsigned attributes of child elements
 * @param parent elements whose children will be used
 * @param child_elem_name name of child elements whose attribute will be returned
 * @param attr_name name of attributed to be returned
 * @return list of attributes
 */
list<unsigned> outputter::get_attrs_from_children_unsigned(XMLElement *parent, const string& child_elem_name, const string& attr_name)
{
    list<unsigned> attr_list;
    for (XMLElement *child_elem = parent->FirstChildElement(); child_elem != nullptr; child_elem = child_elem->NextSiblingElement()) {
        if (child_elem->Name() == child_elem_name) {
            attr_list.push_back(get_attr_unsigned(child_elem, attr_name));
        }
    }
    return attr_list;
}

/**
 * - gets list of unsigned attributes of child elements
 * @param parent elements whose children will be used
 * @param child_elem_name name of child elements whose attribute will be returned
 * @param attr_name name of attributed to be returned
 * @return list of attributes
 */
list<string> outputter::get_attrs_from_children(XMLElement *parent, const string& child_elem_name, const string& attr_name)
{
    list<string> attr_list;
    for (XMLElement *child_elem = parent->FirstChildElement(); child_elem != nullptr; child_elem = child_elem->NextSiblingElement()) {
        if (child_elem->Name() == child_elem_name) {
            attr_list.push_back(child_elem->Attribute(attr_name.c_str()));
        }
    }
    return attr_list;
}

/**
 * - creates new empty element as the first or last child of given parent
 * @param parent_elem new element will be child of this
 * @param elem_name name of element to be created
 * @param delete_existing whether child of given parent with the same name (if exists) will be deleted
 * @param create_as_first if the new element will be created as the first child; otherwise it will be the last child
 * @return pointer to the newly created element
 */
XMLElement* outputter::create_element(XMLElement *parent_elem, const string& elem_name, bool delete_existing, bool create_as_first)
{
    if (delete_existing) {
        XMLElement *existing_elem = parent_elem->FirstChildElement(elem_name.c_str());
        if (existing_elem != nullptr) {
            parent_elem->DeleteChild(existing_elem);
        }
    }
    XMLElement *new_elem = xmldoc->NewElement(elem_name.c_str());
    if (create_as_first) {
        parent_elem->InsertFirstChild(new_elem);
    }
    else {
        parent_elem->InsertEndChild(new_elem);
    }
    return new_elem;
}

/**
 * - creates new empty element at the place of existing one (with the same name), the existing will be deleted
 * @param parent_elem new element will be child of this
 * @param elem_name name of element to be created
 */
XMLElement* outputter::create_element_replace(XMLElement *parent_elem, const string& elem_name)
{
    XMLElement *existing_elem = parent_elem->FirstChildElement(elem_name.c_str());
    if (existing_elem == nullptr) {
        throw trm_error("Element '" + elem_name + "' cannot be replaced because no one exists for given parent.");
    }
    XMLElement *new_elem = xmldoc->NewElement(elem_name.c_str());
    parent_elem->InsertAfterChild(existing_elem, new_elem);
    parent_elem->DeleteChild(existing_elem);
    return new_elem;
}

/**
 * - splits string by given delimiter
 * @param text string to be splitted
 * @param delimiter delimiter character
 * @return resulting strings
 */
vector<string> outputter::split_string(const string& text, const char delimiter)
{
    vector<string> separated;
    size_t start = 0, end = 0;
    while (start != string::npos && end != string::npos) {
        start = text.find_first_not_of(delimiter, end);
        if (start != string::npos) {
            end = text.find_first_of(delimiter, start);
            string tmp_separated = end == string::npos ? text.substr(start) : text.substr(start, end - start);
            separated.push_back(tmp_separated);
        }
    }
    return separated;
}

/**
 * - finds XML element corresponding with the given path
 * @param xml_path path to searched element
 * @param parent parent of the searched element
 * @param child resulting searched element
 * @return name of the resulting element
 */
string outputter::find_in_xml_tree(const string& xml_path, XMLElement **parent, XMLElement **child)
{
    vector<string> elem_names = split_string(xml_path, '/');
    *parent = xmlroot;
    for (unsigned el = 0; el < elem_names.size(); el++) {
        bool is_last = el == elem_names.size() - 1;
        *child = get_child_elem(*parent, elem_names[el], !is_last);
        if (!is_last) {
            *parent = *child;
        }
    }
    return elem_names[elem_names.size() - 1];
}

/**
 * - loads output settings from XML element
 * @param result_file_elem result file element whose children is element with tag_name
 * @param tag_name type of output represented by XML tag name (one of "Transport", "Reaction", "Observation")
 */
void outputter::load_output_settings(XMLElement *result_file_elem, const string& tag_name)
{
    XMLElement *output_elem = get_child_elem(result_file_elem, tag_name);
    string filename = get_attr(result_file_elem, "filename");
    type = tag_name;
    string use_observation_str = get_attr(result_file_elem, "useObservation", false);
    bool use_observation = use_observation_str.empty() ? false : get_attr_boolean(result_file_elem, "useObservation", true);
    set_values(get_attr(output_elem, "writeCells"), get_attr(output_elem, "writeSteps"), get_attr(result_file_elem, "directoryPath"),
        get_attr_boolean(result_file_elem, "useCsvSubdirs", false), use_observation, trim_string(filename));
    set_cell_ids(get_attrs_from_children_unsigned(output_elem, "WriteCell", "id"));
    set_step_ids(get_attrs_from_children_unsigned(output_elem, "WriteStep", "id"));
    if (get_child_elem(output_elem, "LoopStep", false) != nullptr) {
        loop_step = get_child_elem_unsigned(output_elem, "LoopStep");
    }
}

/**
 * - serializes output settings to XML element
 * @param output_elem element where the settings will be stored
 */
void outputter::serialize_output_settings(XMLElement *output_elem)
{
    output_elem->SetAttribute("writeCells", cell_output_type.c_str());
    output_elem->SetAttribute("writeSteps", step_output_type.c_str());
    if (loop_step != 1) {
        XMLElement *elem = create_element(output_elem, "LoopStep", false);
        elem->SetText(loop_step);
    }
    for (auto& cell_id : cell_ids) {
        XMLElement *elem = create_element(output_elem, "WriteCell", false);
        elem->SetAttribute("id", cell_id);
    }
    for (auto& step_id : step_ids) {
        XMLElement *elem = create_element(output_elem, "WriteStep", false);
        elem->SetAttribute("id", step_id);
    }
}

/**
 * - converts sparse matrix to list of indices (row wise and starting from 1) and values
 * @param mat the matrix to be converted
 */
string outputter::sp_mat_to_string(const arma::sp_mat& mat)
{
    string mat_string;
    ostringstream oss;
    unsigned index = 1;
    for (unsigned r = 0; r < mat.n_rows; r++) {
        for (unsigned c = 0; c < mat.n_cols; c++) {
            oss.str("");
            if (mat(r, c) < -NUMERIC_EPS || mat(r, c) > NUMERIC_EPS) {
                oss << index << "," << mat(r, c) << "\n";
            }
            mat_string += oss.str();
            index++;
        }
    }
    return mat_string;
}

/**
 * - writes matrix data to a file
 * @param file_name name of the file
 * @param adapt_size whether matrix will be resized for given number rows and columns
 * @param nrow number of rows of resized matrix, effective only if adapt_size is set
 * @param nrow number of columns of resized matrix, effective only if adapt_size is set
 */
void outputter::mat_to_csv(arma::mat mat, string file_name, bool adapt_size, unsigned nrows, unsigned ncols)
{
    arma::mat export_mat(mat);
    if (cell_output_type == "list") {
        export_mat.resize(0, 0);
        for (auto row_id : cell_ids) {
            if (row_id > mat.n_rows) {
                throw trm_error("Cell index for results is out of data range.");
            }
            export_mat = join_cols(export_mat, mat.row(row_id - 1)); // cell_ids are 1-based indexed
        }
    }
    else if (adapt_size) {
        if (nrows * ncols != mat.n_elem) {
            throw trm_error("Number of matrix elements does not fit to the given size.");
        }
        export_mat.resize(nrows, ncols);
        unsigned i = 0;
        for (unsigned r = 0; r < nrows; r++) {
            for (unsigned c = 0; c < ncols; c++) {
                export_mat(r, c) = mat(i, 0);
                i++;
            }
        }
    }
    export_mat.save(file_name, arma::csv_ascii);
}

/**
 * - common part for variable serialization - makes output to XML tree, but not to CSV file
 * @param n_rows number of rows of the data
 * @param n_rows number of columns of the data
 * @param attr_names names of XML attributes (data type etc.)
 * @param attr_values values of XML attributes
 * @param xml_path path to the exported data in XML tree
 * @param parent_for_insert element whose child will be added; if nullptr, element from xml_path will be used
 * @param csv_file name of CSV for serialized data without path
 * @param csv_with_subdir path to the CSV file
 * @param delete_existing_elem whether existing element of the same name will be deleted
 * @param column_in_file number of corresponding column in csv file (to be serialized as XML attribute)
 */
void outputter::serialize_variable_common(unsigned n_rows, unsigned n_cols, const vector<string>& attr_names, const vector<string>& attr_values,
    const string& xml_path, XMLElement *parent_for_insert, const string& csv_file, const string& csv_with_subdir, bool delete_existing_elem, const string& column_in_file)
{
    XMLElement *child = nullptr, *parent = xmlroot;
    string elem_name;
    elem_name = find_in_xml_tree(xml_path, &parent, &child);
    if (child != nullptr && delete_existing_elem) {
        parent->DeleteChild(child);
    }

    XMLElement *new_elem = xmldoc->NewElement(elem_name.c_str());
    if (attr_names.size() == attr_values.size()) {
        for (unsigned a = 0; a < attr_names.size(); a++) {
            if (!attr_values[a].empty()) {
                new_elem->SetAttribute(attr_names[a].c_str(), attr_values[a].c_str());
            }
        }
    }

    ostringstream oss;
    if (n_rows > 0) {
        oss << n_rows;
        new_elem->SetAttribute("Nrows", oss.str().c_str());
    }
    string data_type;
    if (new_elem->Attribute("typeID") != nullptr) {
        data_type = new_elem->Attribute("typeID");
    }
    if (data_type == "sparseMatrix" || data_type == "denseMatrix") {
        oss.str("");
        oss << n_cols;
        new_elem->SetAttribute("Ncols", oss.str().c_str());
    }

    if (parent_for_insert == nullptr) {
        parent->InsertEndChild(new_elem);
    }
    else {
        parent_for_insert->InsertEndChild(new_elem);
    }

    if (n_rows != 0 && n_cols != 0) {
        XMLElement *data_elem = xmldoc->NewElement("FileCSV");
        data_elem->SetAttribute("directoryPath", csv_with_subdir.c_str());
        if (!column_in_file.empty()) {
            data_elem->SetAttribute("column", column_in_file.c_str());
        }
        data_elem->SetText(csv_file.c_str());
        new_elem->InsertEndChild(data_elem);
    }
}

/**
 * - gets full path to CSV file for outputting component data
 * @param csv_subdir subdirectory for CSV of component data
 * @return final path to CSV file (without the file name) to be used for creating that file
 */
string outputter::get_csv_file_path(const string& csv_subdir)
{
    string csv_with_subdir = get_directory();
    if (csv_subdir.size() > 0 && use_csv_subdirs) {
        csv_with_subdir += "/" + csv_subdir;
    }
    return csv_with_subdir;
}

/**
 * - serializes given sparse variable to the XML tree and data to the CSV file
 * @param var_matrix variable matrix to be serialized
 * @param xml_path path to the exported data in XML tree
 * @param attr_names names of XML attributes (data type etc.)
 * @param attr_values values of XML attributes
 * @param parent_for_insert element whose child will be added; if nullptr, element from xml_path will be used
 * @param csv_file name of CSV for serialized data
 * @param csv_subdir subdirectory for CSV of component data
 * @param delete_existing_elem whether existing element of the same name will be deleted
 */
void outputter::serialize_variable(const arma::sp_mat& var_matrix, const string& xml_path, const vector<string>& attr_names, const vector<string>& attr_values,
    XMLElement *parent_for_insert, const string& csv_file, const string& csv_subdir, bool delete_existing_elem)
{
    string csv_with_subdir = get_csv_file_path(csv_subdir);
    string csv_file_path = csv_with_subdir.length() > 0 ? csv_with_subdir + "/" + csv_file : csv_file;
    serialize_variable_common(
        static_cast<unsigned>(var_matrix.n_rows), static_cast<unsigned>(var_matrix.n_cols), attr_names, attr_values, xml_path, parent_for_insert,
        csv_file, csv_with_subdir, delete_existing_elem);

    ofstream csv_stream;
    csv_stream.open(csv_file_path);
    if (!csv_stream) {
        throw trm_error("The CSV file '" + csv_file_path + "' cannot be opened.");
    }
    csv_stream << sp_mat_to_string(var_matrix).c_str();
    csv_stream.close();
}

/**
 * - serializes given sparse variable with integer values to the XML tree and data to the given file
 * @param var_matrix variable matrix to be serialized
 * @param xml_path path to the exported data in XML tree
 * @param attr_names names of XML attributes (data type etc.)
 * @param attr_values values of XML attributes
 * @param parent_for_insert element whose child will be added; if nullptr, element from xml_path will be used
 * @param csv_name name of the resulting file
 * @param csv_subdir subdirectory for CSV of component data
 * @param delete_existing_elem whether existing element of the same name will be deleted
 */
void outputter::serialize_variable(const arma::sp_imat& var_matrix, const string& xml_path, const vector<string>& attr_names, const vector<string>& attr_values,
    XMLElement *parent_for_insert, const string& csv_name, const string& csv_subdir, bool delete_existing_elem)
{
    // not possible to convert sp_imat to sp_mat directly
    arma::imat mat_imat(var_matrix);
    arma::mat mat = arma::conv_to<arma::mat>::from(mat_imat);
    arma::sp_mat sp_mat(mat);
    serialize_variable(sp_mat, xml_path, attr_names, attr_values, parent_for_insert, csv_name, csv_subdir, delete_existing_elem);
}

/**
 * - serializes given variable with integer values to the XML tree and data to the given file
 * @param var_matrix variable matrix to be serialized
 * @param xml_path path to the exported data in XML tree
 * @param attr_names names of XML attributes (data type etc.)
 * @param attr_values values of XML attributes
 * @param parent_for_insert element whose child will be added; if nullptr, element from xml_path will be used
 * @param csv_name name of the resulting file
 * @param csv_subdir subdirectory for CSV of component data
 * @param csv_or_xml_output whether to save data to CSV file, reference and attributes to the data to XML or to both files; one of "csv", "xml" or "both"
 * @param delete_existing_elem whether existing element of the same name will be deleted
 */
void outputter::serialize_variable(const arma::imat& var_matrix, const string& xml_path, const vector<string>& attr_names, const vector<string>& attr_values,
    XMLElement *parent_for_insert, const string& csv_name, const string& csv_subdir, const string& csv_or_xml_output, bool delete_existing_elem)
{
    arma::mat mat = arma::conv_to<arma::mat>::from(var_matrix);
    serialize_variable(mat, xml_path, attr_names, attr_values, parent_for_insert, csv_name, csv_subdir, csv_or_xml_output, delete_existing_elem);
}

/**
 * - serializes given dense variable to the XML tree and data to the CSV file
 * @param var_matrix variable matrix to be serialized
 * @param xml_path path to the exported data in XML tree
 * @param attr_names names of XML attributes (data type etc.)
 * @param attr_values values of XML attributes
 * @param parent_for_insert element whose child will be added; if nullptr, element from xml_path will be used
 * @param csv_file name of CSV for serialized data
 * @param csv_subdir subdirectory for CSV of component data
 * @param csv_or_xml_output whether to save data to CSV file, reference and attributes to the data to XML or to both files; one of "csv", "xml" or "both"
 * @param delete_existing_elem whether existing element of the same name will be deleted
 * @param column_in_file number of corresponding column in CSV file
 */
void outputter::serialize_variable(const arma::mat& var_matrix, const string& xml_path, const vector<string>& attr_names, const vector<string>& attr_values,
    XMLElement *parent_for_insert, const string& csv_file, const string& csv_subdir, const string& csv_or_xml_output, bool delete_existing_elem,
    const string& column_in_file)
{
    string csv_with_subdir = get_csv_file_path(csv_subdir);
    string csv_file_path = csv_with_subdir.length() > 0 ? csv_with_subdir + "/" + csv_file : csv_file;
    if (csv_or_xml_output == "xml" || csv_or_xml_output == "both") {
        serialize_variable_common(
            static_cast<unsigned>(var_matrix.n_rows), static_cast<unsigned>(var_matrix.n_cols), attr_names, attr_values, xml_path, parent_for_insert,
            csv_file, csv_with_subdir, delete_existing_elem, column_in_file);
    }

    if ((csv_or_xml_output == "csv" || csv_or_xml_output == "both") && var_matrix.n_rows != 0 && var_matrix.n_cols != 0) {
        mat_to_csv(var_matrix, csv_file_path, false, static_cast<unsigned>(var_matrix.n_rows), static_cast<unsigned>(var_matrix.n_cols));
    }
}

/**
 * - loads output settings from XML element
 * @param result_file_elem result file element whose children is element with tag_name
 * @param tag_name type of output represented by XML tag name (one of "Transport", "Reaction", "Observation")
 */
void outputter_observation::load_output_settings(XMLElement *result_file_elem, const string& tag_name)
{
    outputter::load_output_settings(result_file_elem, tag_name);
    XMLElement *obser_comp_elem = get_child_elem(get_child_elem(result_file_elem, tag_name), "ObservationComponents");
    list<string> comp_names = get_attrs_from_children(obser_comp_elem, "Component", "name");
    observations.clear();
    for (auto comp_name : comp_names) {
        observation tmp_observation(comp_name);
        observations.push_back(tmp_observation);
    }
    is_available = true;
}

/**
 * - serializes output settings to XML element
 * @param output_elem element where the settings will be stored
 */
void outputter_observation::serialize_output_settings(XMLElement *output_elem)
{
   outputter::serialize_output_settings(output_elem);
   XMLElement *obser_comps_elem = create_element(output_elem, "ObservationComponents", false, true);
   for (auto obser_comp : observations) {
       XMLElement *comp_elem = create_element(obser_comps_elem, "Component", false, false);
       comp_elem->SetAttribute("name", obser_comp.name.c_str());
   }
}

/**
 * - clears observations and creates new with given names
 * @param obser_names component names to be used in the observations
 */
void outputter_observation::set_observation_names(const std::vector<std::string>& obser_names)
{
   observations.clear();
   for (auto obser_name : obser_names) {
       observation tmp_observation(obser_name);
       observations.push_back(tmp_observation);
   }
   is_available = true;
}

/**
 * - checks if given name is in observation and assigns it ID eventually
 * @param id component ID
 * @param name component name
 * @param category component category ("SolutionComponents" or "SelectedOutputs")
 */
void outputter_observation::check_name_assign_id(const string& id, const string& name, const string& category)
{
    for (auto& obser : observations) {
        if (obser.name == name) {
            obser.id = id;
            obser.category = category;
            obser.id_determined = true;
        }
    }
}

/**
 * - checks if all names have assigned ID
 * - throws an error if ID is missing
 */
void outputter_observation::check_ids()
{
    for (auto obser : observations) {
        if (!obser.id_determined) {
            throw trm_error("Observation component '" + obser.name + "' does not exist in the model.");
        }
    }
}
