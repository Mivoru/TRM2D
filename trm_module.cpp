#include "trm_module.h"

using namespace std;
using namespace tinyxml2;

/**
 * - sets values of component metadata
 * @param id component ID
 * @param name component name
 * @param type matrix type, "sparseMatrix" or "denseMatrix"
 * @param data_type data type, not used, double assumed
 * @param quantity_id not used
 */
void component::set_metadata(const string& id, const string& name, const string& type, const string& data_type, const string& quantity_id)
{
    this->id = id;
    this->name = name;
    this->type = type;
    this->data_type = data_type;
    this->quantity_id = quantity_id;
}

/**
 * - copies metadata from another component
 * @param comp component with metadata to be copied
 */
void component::copy_metadata(component& comp)
{
    set_metadata(comp.get_id(), comp.get_name(), comp.get_type(), comp.get_data_type(), comp.get_quantity_id());
}

/**
 * - initializes component with values
 * @param id component ID
 * @param name component name
 * @param type matrix type, "sparseMatrix", "denseMatrix" or "denseVector"
 * @param data_type data type, not used, double assumed
 * @param quantity_id not used
 * @param vec vector with values
 */
void component::set_values(const string& id, const string& name, const string& type, const string& data_type, const string& quantity_id, const arma::vec& vec)
{
    set_metadata(id, name, type, data_type, quantity_id);
    arma::mat values(vec);
    if (type == "sparseMatrix" || type == "sparseVector") {
        set_data_sparse(arma::sp_mat(values), true);
    }
    else if (type == "denseMatrix" || type == "denseVector") {
        set_data(values, true);
    }
    else {
        throw trm_error("Invalid matrix type '" + type + "'.");
    }
}

/**
 * - gets component dense data
 * @param required if data matrix is empty, throws an error, otherwise empty matrix is returned
 * @return data matrix
 */
arma::mat component::get_data(bool required)
{
    if (type == "") {
        if (required) {
            throw trm_error("No data available for component.");
        }
        else {
            return arma::mat();
        }
    }
    else if (is_sparse_type()) {
        throw trm_error("Data getting: dense matrix is required, but only sparse is available.");
    }
    return data;
}

/**
 * - checks if the component is sparse or dense (regardless of matrix/vector type)
 * @return true if it is sparse
 */
bool component::is_sparse_type()
{
    return type.find("sparse") == 0;
}

/**
 * - checks if the component data are empty vector/matrix
 * @return true if the data are empty
 */
bool component::is_empty()
{
    if (is_sparse_type()) {
        return data_sparse.is_empty();
    }
    else {
        return data.is_empty();
    }
}

/**
 * - checks if all component values are the same
 * @return a value if all values are the same, otherwise NaN
 */
double component::get_constant_value()
{
    if (is_sparse_type()) {
        if (data_sparse.n_elem > 0 && data_sparse.n_nonzero == data_sparse.n_elem) {
            for (unsigned c = 1; c < data_sparse.n_elem; c++) {
                if (data_sparse[c] < data_sparse[0] - data_sparse[0] * NUMERIC_EPS
                    || data_sparse[c] > data_sparse[0] + data_sparse[0] * NUMERIC_EPS) {
                    return numeric_limits<double>::quiet_NaN();
                }
                return data_sparse[0];
            }
        }
        return numeric_limits<double>::quiet_NaN();
    }
    else {
        arma::mat mat_of_uniques = unique(data);
        if (mat_of_uniques.n_elem == 1) {
            return data[0];
        }
        else {
            return numeric_limits<double>::quiet_NaN();
        }
    }
}

/**
 * - sets data values for the component
 * @param data_to_set dense matrix data
 * @param set_new whether new data will be set ignoring the current type and data
 * @param resize whether new data will be resized if set_new is true and the size of given matrix does not match
 */
void component::set_data(arma::mat data_to_set, bool set_new, bool resize)
{
    if (!set_new) {
        if (type == "") {
            throw trm_error("No data available for component.");
        }
        else if (is_sparse_type()) {
            throw trm_error("Data setting: dense matrix is required, but only sparse is available.");
        }
        else if ((data.n_rows != data_to_set.n_rows || data.n_cols != data_to_set.n_cols) && !resize) {
            ostringstream oss;
            oss << "Data setting: incompatible size of given matrix (expected " << data.n_rows << " x " << data.n_cols
                << ", tried to set " << data_to_set.n_rows << " x " << data_to_set.n_cols << ").";
            throw trm_error(oss.str());
        }
    }
    else if (type == "") {
        type = "denseMatrix";
    }
    data = data_to_set;
}

arma::sp_mat component::get_data_sparse()
{
    if (type == "") {
        throw trm_error("No data available for component.");
    }
    else if (!is_sparse_type()) {
        throw trm_error("Sparse matrix is required, but only dense is available.");
    }
    return data_sparse;
}

/**
 * - sets sparse data values for the component
 * @param data_to_set sparse matrix data
 * @param set_new whether new data will be set ignoring the current type and data
 * @param resize whether new data will be resized if set_new is true and the size of given matrix does not match
 */
void component::set_data_sparse(arma::sp_mat data_to_set, bool set_new, bool resize)
{
    if (!set_new) {
        if (type == "") {
            throw trm_error("No data available for component.");
        }
        else if (!is_sparse_type()) {
            throw trm_error("Data setting: sparse matrix is required, but only dense is available.");
        }
        else if ((data_sparse.n_rows != data_to_set.n_rows || data_sparse.n_cols != data_to_set.n_cols) && !resize) {
            ostringstream oss;
            oss << "Data setting: incompatible size of given matrix (expected " << data_sparse.n_rows << " x " << data_sparse.n_cols
                << ", tried to set " << data_to_set.n_rows << " x " << data_to_set.n_cols << ").";
            throw trm_error(oss.str());
        }
    }
    else if (type == "") {
        type = "sparseMatrix";
    }
    data_sparse = data_to_set;
}

/**
 * - changes size of data matrix while does not preserve the data values
 * @param new_nrows number of matrix rows after the change
 * @param new_ncols number of matrix columns after the change
 */
void component::set_size(unsigned new_nrows, unsigned new_ncols)
{
    if (is_sparse_type()) {
        data_sparse.set_size(new_nrows, new_ncols);
    }
    else {
        data.set_size(new_nrows, new_ncols);
    }
}

/**
 * - sets value of one matrix cell
 * @param row row
 * @param new_ncols number of matrix columns after the change
 */
void component::set_matrix_cell(unsigned row, unsigned col, double value)
{
    if (is_sparse_type()) {
        data_sparse(row, col) = value;
    }
    else {
        data(row, col) = value;
    }
}

/**
 * - changes size of data matrix while preserves the data values
 * - when extending, new cells are filled by default value of the component
 * @param new_nrows number of matrix rows after the change
 * @param new_ncols number of matrix columns after the change
 */
void component::resize(unsigned new_nrows, unsigned new_ncols)
{
    unsigned old_nrows, old_ncols;
    if (is_sparse_type()) {
        old_nrows = static_cast<unsigned>(data_sparse.n_rows);
        old_ncols = static_cast<unsigned>(data_sparse.n_cols);
        data_sparse.resize(new_nrows, new_ncols);
    }
    else {
        old_nrows = static_cast<unsigned>(data.n_rows);
        old_ncols = static_cast<unsigned>(data.n_cols);
        data.resize(new_nrows, new_ncols);
    }
    unsigned r, c;
    for (r = old_nrows; r < new_nrows; r++) {
        for (c = 0; c < new_ncols; c++) {
            set_matrix_cell(r, c, default_value);
        }
    }
    unsigned last_row = old_nrows > new_nrows ? new_nrows : old_nrows;
    for (c = old_ncols; c < new_ncols; c++) {
        // new rows were already filled in the loop before
        for (r = 0; r < last_row; r++) {
            set_matrix_cell(r, c, default_value);
        }
    }
}

/**
 * - changes size of matrix which actually represents a vector that fills the grid row-wisely
 * -> the old grid, not the vector needs to be resized
 * - but Armadillo resize is column-wise, so transposed matrixed used
 * @param old_nrows current number of grid rows
 * @param old_ncols current number of grid columns
 * @param new_nrows number of grid rows after the change
 * @param new_ncols number of grid columns after the change
 */
void component::resize_vector(unsigned old_nrows, unsigned old_ncols, unsigned new_nrows, unsigned new_ncols)
{
    if (!is_sparse_type()) {
        data.reshape(old_ncols, old_nrows);
        resize(new_ncols, new_nrows);
        data.reshape(1, new_nrows * new_ncols);
        data = data.t();
    }
    // reshape with different number of elements is not supported for SpMat by Armadillo
    else if (old_nrows * old_ncols != new_nrows * new_ncols) {
        arma::mat tmp_mat(data_sparse);
        tmp_mat.reshape(old_ncols, old_nrows);
        data_sparse = tmp_mat;
        resize(new_ncols, new_nrows);
        data_sparse.reshape(1, new_nrows * new_ncols);
        data_sparse = data_sparse.t();
    }
    else {
        data_sparse.reshape(old_ncols, old_nrows);
        resize(new_ncols, new_nrows);
        data_sparse.reshape(1, new_nrows * new_ncols);
        data_sparse = data_sparse.t();
    }
}

/**
 * - initializes component from given string which can be also a CSV file name
 * @param values values given as string or file name for the FileCSV type
 * @param data_type "Data", "IndexData" or "FileCSV"
 * @param directory directory for the FileCSV type
 * @param var_name variable name, only for reporting
 * @param type_id type of data needed to determine if CSV data includes all values (dense) or values by indexes (sparse)
 * @param ncells number of cells for the data taken from the module settings
 * @param output outputter used only for trimming strings
 * @param fill_indexes vector of indexes (1-based) which will be used for assigning values; other values will be set to NaN
 * @param component_name for reporting only
 * @return vector of values
 */
arma::vec component::init_from_string_inner(string values, const string& data_type, const string& directory,
    const string& var_name, const string& type_id, unsigned ncells, outputter *output, double clustering_coeff,
    const vector<unsigned>& fill_indexes, const string& component_name)
{
    type = type_id;
    this->clustering_coeff = clustering_coeff;
    arma::vec variable;

    if (values.empty()) {
        return arma::vec();
    }
    variable = arma::vec(ncells);
    if (!fill_indexes.empty()) {
        variable.fill(numeric_limits<double>::quiet_NaN());
    }
    else {
        variable.fill(0);
    }
    double tmp_value;
    values = output->trim_string(values);
    istringstream iss;
    if (data_type == "Data" || data_type == "IndexData") {
        iss.str(values);
    }
    if (data_type == "Data") {
        if (values.find_first_of("\t\n ") == string::npos) {
            iss >> tmp_value;
            variable.fill(tmp_value);
        }
        else {
            for (unsigned c = 0; c < ncells; c++) {
                iss >> tmp_value;
                variable(c) = tmp_value;
                if (iss.eof() && c != ncells - 1) {
                    throw trm_error("Not enough data to initialize all cells for '" + var_name + "' ('" + component_name + "').");
                }
            }
            if (!iss.eof()) {
                throw trm_error("Too many data values to initialize cells for '" + var_name + "' ('" + component_name + "').");
            }
        }
    }
    else if (data_type == "IndexData") {
        unsigned tmp_index;
        variable.fill(0);
        while (!iss.eof()) {
            iss >> tmp_index >> tmp_value;
            // indexing in input file starts at 0
            if (tmp_index > ncells || tmp_index == 0) {
                throw trm_error("Invalid index for initialization of " + var_name + "' ('" + component_name + "').");
            }
            else {
                variable(tmp_index - 1) = tmp_value;
            }
        }
    }
    else {
        input_file_name = values;
        if (directory.size() > 0) {
            input_file_name = directory + "/" + input_file_name;
        }
        ifstream csv_file(input_file_name.c_str());
        if (!csv_file) {
            throw trm_error("The input data file '" + input_file_name + "' does not exist.");
        }
        string line;
        unsigned c = 0;
        while(getline(csv_file, line)) {
            iss.str(line);
            string value;
            double value_from_csv;
            int prev_value_from_csv = 1;
            string prev_value_from_csv_string;
            while(getline(iss, value, ',')) {
                istringstream(output->trim_string(value)) >> value_from_csv;
                if (is_sparse_type()) {
                    if (c % 2 == 1) {
                        // indexes in CSV file are 1-based
                        if (prev_value_from_csv <= 0 || prev_value_from_csv > static_cast<int>(ncells)) {
                            throw trm_error("Invalid index '" + prev_value_from_csv_string + "' in the file '" + input_file_name + "'.");
                        }
                        variable(static_cast<unsigned>(prev_value_from_csv) - 1) = value_from_csv;
                    }
                    prev_value_from_csv_string = value;
                    prev_value_from_csv = static_cast<int>(value_from_csv);
                }
                else if (!fill_indexes.empty()) {
                    if (c > fill_indexes.size() - 1) {
                        throw trm_error("Too many data values for the given indexes in the file '" + input_file_name + "'.");
                    }
                    variable(fill_indexes[c] - 1) = value_from_csv;
                }
                else {
                    if (c > ncells - 1) {
                        throw trm_error("Too many data values in the file '" + input_file_name + "'.");
                    }
                    variable(c) = value_from_csv;
                }
                c++;
            }
            iss.clear();
        }
        if (!is_sparse_type() && ((fill_indexes.empty() && c != ncells) || (!fill_indexes.empty() && c != fill_indexes.size()))) {
            throw trm_error("Not enough data values in the file '" + input_file_name + "'.");
        }
        csv_file.close();
    }
    return variable;
}


/**
 * - initializes component from given string which can be also a CSV file name
 * @param values values given as string or file name for the FileCSV type
 * @param data_type "Data", "IndexData" or "FileCSV"
 * @param directory directory for the FileCSV type
 * @param var_name variable name, only for reporting
 * @param type_id type of data needed to determine if CSV data includes all values (dense) or values by indexes (sparse)
 * @param nrows number of rows for the data taken from the module settings
 * @param ncols number of columns for the data taken from the module settings
 * @param output outputter used only for trimming strings
 * @param fill_indexes vector of indexes (1-based) which will be used for assigning values; other values will be set to NaN
 */
void component::init_from_string(string values, const string& data_type, const string& directory,
    const string& var_name, const string& type_id, unsigned nrows, unsigned ncols, outputter *output,
    double clustering_coeff, const vector<unsigned>& fill_indexes)
{
    arma::vec variable = init_from_string_inner(
        values, data_type, directory, var_name, type_id, nrows * ncols, output, clustering_coeff, fill_indexes, "");
    if (var_name == "GridFlow" || var_name == "Position") {
        arma::sp_mat tmp_variable = arma::sp_mat(variable);
        tmp_variable.reshape(ncols, nrows); // because reshape is column wise
        tmp_variable = tmp_variable.t();
        set_data_sparse(tmp_variable, true);
    }
    else {
        if (is_sparse_type()) {
            set_data_sparse(arma::sp_mat(variable), false, true);
        }
        else {
            set_data(arma::mat(variable), false, true);
        }
    }
}

/**
 * - serializes the component including its data
 * @param file_name file name for exported data, component name will be prefixed to it
 * @param parent parent element for serialized result
 * @param output outputter for serialization
 * @param csv_subdir subdirectory for CSV of component data
 * @param csv_or_xml_output whether to save data to CSV file, reference and attributes to the data to XML or to both files; one of "csv", "xml" or "both" (ignored for sparse data type)
 * @param tag_name name used in XML file
 * @param bc_time boundary conditions change time (negative means that it is not relevant for component)
 */
void component::serialize(
        const string& file_name, XMLElement *parent_elem, outputter *output, const string& csv_subdir, const string& csv_or_xml_output,
        const string& tag_name, int bc_time, bool delete_existing_elem)
{
    vector<string> attr_names = { "id", "name", "typeID", "dataTypeID", "quantityID" };
    vector<string> attr_values = { get_id(), get_name(), get_type(), get_data_type(), get_quantity_id() };
    if (!isnan(clustering_coeff)) {
        attr_names.push_back("clusteringCoefficient");
        ostringstream oss;
        oss << clustering_coeff;
        attr_values.push_back(oss.str());
    }
    if (bc_time >= 0) {
        attr_names.push_back("idTimeStep");
        ostringstream oss;
        oss << bc_time;
        attr_values.push_back(oss.str());
    }
    string complete_file_name = name == "" ? file_name : name + "_" + file_name;
    if (is_sparse_type()) {
        output->serialize_variable(get_data_sparse(), tag_name, attr_names, attr_values, parent_elem, complete_file_name, csv_subdir, delete_existing_elem);
    }
    else {
        output->serialize_variable(get_data(false), tag_name, attr_names, attr_values, parent_elem, complete_file_name, csv_subdir, csv_or_xml_output, delete_existing_elem, column_in_csv_file);
    }
}

/**
 * - change type of the component from matrix to vector, preserves if it is sparse or dense
 */
void component::change_to_vector() {
    // available types are dense/sparse Matrix/Vector
    if (type.find_first_not_of("M") != string::npos) {
        type = type.replace(type.end() - 6, type.end(), "Vector");
    }
}

/**
 * - checks if the component is sparse or dense (regardless of matrix/vector type)
 * @return true if it is sparse
 */
bool component_int::is_sparse_type()
{
    return component::type.find("sparse") == 0;
}

/**
 * - checks if the component data are empty vector/matrix
 * @return true if the data are empty
 */
bool component_int::is_empty()
{
    if (is_sparse_type()) {
        return data_sparse.is_empty();
    }
    else {
        return data.is_empty();
    }
}

/**
 * - checks if all component values are the same
 * @return a value if all values are the same, otherwise NaN
 */
int component_int::get_constant_value()
{
    if (is_sparse_type()) {
        if (data_sparse.n_elem > 0 && data_sparse.n_nonzero == data_sparse.n_elem) {
            for (unsigned c = 1; c < data_sparse.n_elem; c++) {
                if (data_sparse[c] != data_sparse[0]) {
                    return numeric_limits<int>::quiet_NaN();
                }
                return data_sparse[0];
            }
        }
        return numeric_limits<int>::quiet_NaN();
    }
    else {
        arma::imat mat_of_uniques = unique(data);
        if (mat_of_uniques.n_elem == 1) {
            return data[0];
        }
        else {
            return numeric_limits<int>::quiet_NaN();
        }
    }
}


/**
 * - sets sparse data values for the component
 * @param data_to_set sparse matrix data
 * @param set_new whether new data will be set ignoring the current type and data
 * @param resize whether new data will be resized if set_new is true and the size of given matrix does not match
 */
void component_int::set_data_sparse(arma::sp_imat data_to_set, bool set_new, bool resize)
{
    if (!set_new) {
        if (component::type == "") {
            throw trm_error("No data available for component.");
        }
        else if (!is_sparse_type()) {
            throw trm_error("Data setting: sparse matrix is required, but only dense is available.");
        }
        else if ((data_sparse.n_rows != data_to_set.n_rows || data_sparse.n_cols != data_to_set.n_cols) && !resize) {
            ostringstream oss;
            oss << "Data setting: incompatible size of given matrix (expected " << data_sparse.n_rows << " x " << data_sparse.n_cols
                << ", tried to set " << data_to_set.n_rows << " x " << data_to_set.n_cols << ").";
            throw trm_error(oss.str());
        }
    }
    else if (component::type == "") {
        type = "sparseMatrix";
    }
    data_sparse = data_to_set;
}

arma::sp_imat component_int::get_data_sparse()
{
    if (component::type == "") {
        throw trm_error("No data available for component.");
    }
    else if (!is_sparse_type()) {
        throw trm_error("Sparse matrix is required, but only dense is available.");
    }
    return data_sparse;
}

/**
 * - sets data values for the component
 * @param data_to_set dense matrix data
 * @param set_new whether new data will be set ignoring the current type and data
 * @param resize whether new data will be resized if set_new is true and the size of given matrix does not match
 */
void component_int::set_data(arma::imat data_to_set, bool set_new, bool resize)
{
    if (!set_new) {
        if (component::type == "") {
            throw trm_error("No data available for component.");
        }
        else if (is_sparse_type()) {
            throw trm_error("Data setting: dense matrix is required, but only sparse is available.");
        }
        else if ((data.n_rows != data_to_set.n_rows || data.n_cols != data_to_set.n_cols) && !resize) {
            ostringstream oss;
            oss << "Data setting: incompatible size of given matrix (expected " << data.n_rows << " x " << data.n_cols
                << ", tried to set " << data_to_set.n_rows << " x " << data_to_set.n_cols << ").";
            throw trm_error(oss.str());
        }
    }
    else if (component::type == "") {
        type = "denseMatrix";
    }
    data = data_to_set;
}

arma::imat component_int::get_data(bool required)
{
    if (component::type == "") {
        if (required) {
            throw trm_error("No data available for component.");
        }
        else {
            return arma::imat();
        }
    }
    else if (is_sparse_type()) {
        throw trm_error("Data getting: dense matrix is required, but only sparse is available.");
    }
    return data;
}

/**
 * - changes size of data matrix while does not preserve the data values
 * @param new_nrows number of matrix rows after the change
 * @param new_ncols number of matrix columns after the change
 */
void component_int::set_size(unsigned new_nrows, unsigned new_ncols)
{
    if (is_sparse_type()) {
        data_sparse.set_size(new_nrows, new_ncols);
    }
    else {
        data.set_size(new_nrows, new_ncols);
    }
}

/**
 * - sets value of one matrix cell
 * @param row row
 * @param new_ncols number of matrix columns after the change
 */
void component_int::set_matrix_cell(unsigned row, unsigned col, int value)
{
    if (is_sparse_type()) {
        data_sparse(row, col) = value;
    }
    else {
        data(row, col) = value;
    }
}

/**
 * - sets component from component with double values
 * @param comp component with double values
 */
void component_int::set_from_double_component(component& comp)
{
    set_metadata(comp.get_id(), comp.get_name(), comp.get_type(), comp.get_data_type(), comp.get_quantity_id());
    if (!is_sparse_type()) {
        set_data(arma::conv_to<arma::imat>::from(comp.get_data()), true);
    }
    else {
        arma::mat tmp_mat(comp.get_data_sparse());
        arma::imat tmp_imat = arma::conv_to<arma::imat>::from(tmp_mat);
        arma::sp_imat tmp_sp_imat(tmp_imat);
        set_data_sparse(tmp_sp_imat, true);
    }
}

/**
 * - changes size of data matrix while preserves the data values
 * - when extending, new cells are filled by default value of the component
 * @param new_nrows number of matrix rows after the change
 * @param new_ncols number of matrix columns after the change
 */
void component_int::resize(unsigned new_nrows, unsigned new_ncols)
{
    unsigned old_nrows, old_ncols;
    if (is_sparse_type()) {
        old_nrows = static_cast<unsigned>(data_sparse.n_rows);
        old_ncols = static_cast<unsigned>(data_sparse.n_cols);
        data_sparse.resize(new_nrows, new_ncols);
    }
    else {
        old_nrows = static_cast<unsigned>(data.n_rows);
        old_ncols = static_cast<unsigned>(data.n_cols);
        data.resize(new_nrows, new_ncols);
    }
    unsigned r, c;
    for (r = old_nrows; r < new_nrows; r++) {
        for (c = 0; c < new_ncols; c++) {
            set_matrix_cell(r, c, default_value);
        }
    }
    unsigned last_row = old_nrows > new_nrows ? new_nrows : old_nrows;
    for (c = old_ncols; c < new_ncols; c++) {
        // new rows were already filled in the loop before
        for (r = 0; r < last_row; r++) {
            set_matrix_cell(r, c, default_value);
        }
    }
}

/**
 * - initializes component from given string which can be also a CSV file name
 * @param values values given as string or file name for the FileCSV type
 * @param data_type "Data", "IndexData" or "FileCSV"
 * @param directory directory for the FileCSV type
 * @param var_name variable name, only for reporting
 * @param type_id type of data needed to determine if CSV data includes all values (dense) or values by indexes (sparse)
 * @param nrows number of rows for the data taken from the module settings
 * @param ncols number of columns for the data taken from the module settings
 * @param output outputter used only for trimming strings
 * @param fill_indexes vector of indexes (1-based) which will be used for assigning values; other values will be set to NaN
 */
void component_int::init_from_string(string values, const string& data_type, const string& directory,
    const string& var_name, const string& type_id, unsigned nrows, unsigned ncols, outputter *output,
    double clustering_coeff, const vector<unsigned>& fill_indexes)
{
    arma::vec variable = component::init_from_string_inner(
        values, data_type, directory, var_name, type_id, nrows * ncols, output, clustering_coeff, fill_indexes, "");
    arma::mat tmp_mat(variable);
    arma::imat tmp_imat = arma::conv_to<arma::imat>::from(tmp_mat);
    if (is_sparse_type()) {
        arma::sp_imat tmp_sp_imat(tmp_imat);
        set_data_sparse(tmp_sp_imat, false, true);
    }
    else {
        set_data(tmp_imat, false, true);
    }
}

/**
 * - serializes the component including its data
 * @param file_name file name for exported data, component name will be prefixed to it
 * @param parent parent element for serialized result
 * @param output outputter for serialization
 * @param csv_subdir subdirectory for CSV of component data
 * @param csv_or_xml_output whether to save data to CSV file, reference and attributes to the data to XML or to both files; one of "csv", "xml" or "both" (ignored for sparse data type)
 * @param tag_name name used in XML file
 * @param delete_existing_elem whether existing element of the same name will be deleted
 */
void component_int::serialize(
        const string& file_name, XMLElement *parent_elem, outputter *output, const string& csv_subdir, const string& csv_or_xml_output,
        const string& tag_name, int bc_time, bool delete_existing_elem)
{
    vector<string> attr_names = { "id", "name", "typeID", "dataTypeID", "quantityID" };
    vector<string> attr_values = { get_id(), get_name(), get_type(), get_data_type(), get_quantity_id() };
    if (!isnan(clustering_coeff)) {
        attr_names.push_back("clusteringCoefficient");
        ostringstream oss;
        oss << clustering_coeff;
        attr_values.push_back(oss.str());
    }
    if (bc_time >= 0) {
        attr_names.push_back("idTimeStep");
        ostringstream oss;
        oss << bc_time;
        attr_values.push_back(oss.str());
    }
    string complete_file_name = name == "" ? file_name : name + "_" + file_name;
    if (is_sparse_type()) {
        output->serialize_variable(get_data_sparse(), tag_name, attr_names, attr_values, parent_elem, complete_file_name, csv_subdir, delete_existing_elem);
    }
    else {
        output->serialize_variable(get_data(false), tag_name, attr_names, attr_values, parent_elem, complete_file_name, csv_subdir, csv_or_xml_output, delete_existing_elem);
    }
}

/**
 * - sets metadata common for all modules
 * @param name module name
 * @param version module version
 */
void trm_module::set_metadata(const string& name, const string& version)
{
    this->name = name;
    this->version = version;
}

/**
 * - sets number of cells
 * @param nrows number of rows
 * @param ncols number of columns
 */
void trm_module::set_grid_size(unsigned nrows, unsigned ncols)
{
    this->nrows = nrows;
    this->ncols = ncols;
    ncells = nrows * ncols;
}

/**
 * - initializes vector of variable data from given string
 * @param variable vector to be initialized
 * @param values values given as string or file name for the FileCSV type
 * @param data_type "Data", "IndexData" or "FileCSV"
 * @param directory directory for the FileCSV type
 * @param var_name variable name, for reporting and finding cell count
 * @param type_id type of data needed to determine if CSV data includes all values (dense) or values by indexes (sparse)
 * @param fill_indexes vector of indexes (1-based) which will be used for assigning values; other values will be set to NaN
 * @param component_name for reporting only
 */
void trm_module::init_vec_from_string(arma::vec& variable, string values, const string& data_type, const string& directory,
    const string& var_name, const string& type_id, double clustering_coeff, const vector<unsigned>& fill_indexes,
    const string& component_name)
{
    component tmp_component;
    tmp_component.set_metadata("", "", "denseMatrix", "double", "0");
    variable = tmp_component.init_from_string_inner(
        values, data_type, directory, var_name, type_id, get_cell_count(""), output, clustering_coeff, fill_indexes, component_name);
}

/**
 * - gets number of cells for given variable - grid size or doubled grid size
 * @param var_name variable name (empty returns normal grid size)
 * @return number of cells
 */
unsigned trm_module::get_cell_count(const string& var_name)
{
    unsigned cell_count = ncells;
    if (var_name == "Position" || var_name == "GridFlow") {
        cell_count = cell_count * cell_count;
    }
    return cell_count;
}

/**
 * - sets properties of time interval for calculation
 * @param unit time unit
 * @param init initial time
 * @param end end time
 */
void trm_module::set_time(unsigned unit, double init, double end)
{
    time_unit = unit;
    time_init = init;
    time_end = end;
    is_time_init_end = true;
}

/**
 * - sets time steps for individual boundary conditions change times
 * @param steps map with time steps (values) for BC change times (keys)
 */
void trm_module::set_time_steps(map<unsigned, double> steps)
{
    bc_times_steps = steps;
    set_time_init_id();
    set_time_end_id();
    check_bc_change_times();
}

/**
 * - determines ID of the first time step to use it in loops
 */
void trm_module::set_time_init_id()
{
    if (!is_time_init_end) {
        throw trm_error("Initial time ID cannot be determined because initial and end times are not set.");
    }
    time_init_id = 0;
    double curr_time_step = bc_times_steps[0];
    for (double time = 0; time < time_end + time_end * NUMERIC_EPS; time = time + curr_time_step) {
        if (time < time_init - time_init * NUMERIC_EPS) {
            time_init_id++;
            if (is_bc_change_time(time_init_id)) {
                curr_time_step = bc_times_steps[time_init_id];
            }
        }
        else {
            break;
        }
    }
    // time step is not set for determined init ID because init is not at BC time -> take the step for previous BC time
    if (!is_bc_change_time(time_init_id)) {
        double tmp_step = bc_times_steps[0];
        for (auto bc_time_step : bc_times_steps) {
            if (time_init_id >= bc_time_step.first) {
                tmp_step = bc_time_step.second;
            }
        }
        bc_times_steps[time_init_id] = tmp_step;
    }
}

/**
 * - determines ID of last time step to use it in loops
 */
void trm_module::set_time_end_id()
{
    if (!is_time_init_end) {
        throw trm_error("End time ID cannot be determined because initial and end times are not set.");
    }
    unsigned t_index = time_init_id;
    double curr_time_step = bc_times_steps[t_index];
    for (double t = time_init; t < time_end + time_end * NUMERIC_EPS; t = t + curr_time_step) {
        t_index++;
        if (is_bc_change_time(t_index)) {
            curr_time_step = bc_times_steps[t_index];
        }
    }
    time_end_id = t_index - 1;
}

string trm_module::find_id_for_component_name(map<string, component>& comp_map, const string& comp_name)
{
    for (auto& comp : comp_map) {
        if (comp.second.get_name() == comp_name) {
            return comp.first;
        }
    }
    throw trm_error("Component with the name '" + comp_name + "' does not exist.");
}


/**
 * - loads time settings given in XML file
 * @param time_elem time element from the file
 */
void trm_module::load_time(XMLElement *time_elem)
{
    set_time(
        output->get_attr_unsigned(time_elem, "quantityID"), output->get_child_elem_double(time_elem, "Init"), output->get_child_elem_double(time_elem, "End"));

    XMLElement *step_zero_elem = output->get_child_elem(time_elem, "Step");
    unsigned zero_time_id;
    if (output->get_attr(step_zero_elem, "idTimeStep", false) == "") {
        zero_time_id = 0;
        log(BASIC) << "Time ID for the first time step was set to " << zero_time_id << ", as no ID was specified as idTimeStep attribute of Step element.";
    }
    else {
        zero_time_id = output->get_attr_unsigned(step_zero_elem, "idTimeStep");
    }

    bc_times_steps.clear();
    bc_times_steps[zero_time_id] = output->get_elem_double(step_zero_elem);

    XMLElement *bc_changes_elem = output->get_child_elem(time_elem, "BorderCondChanges", false);
    if (bc_changes_elem != nullptr) {
        vector<XMLElement*> bc_step_elems = output->get_child_elems(bc_changes_elem, "Step", false);
        for (auto step_elem : bc_step_elems) {
            unsigned curr_bc_time = output->get_attr_unsigned(step_elem, "idTimeStep");
            bc_times_steps[curr_bc_time] = output->get_elem_double(step_elem);
        }
    }
    check_bc_change_times();
    set_time_init_id();
    set_time_end_id();
}

/**
 * - checks current boundary conditions change times and adjusts them if needed
 */
void trm_module::check_bc_change_times()
{
    if (bc_times_steps.size() == 0) {
        bc_times_steps[0] = 1.0;
        log(BASIC) << "Time with ID 0 and step 1 was set as only boundary conditions change time, as no such times were defined.";
    }
    else if (!is_bc_change_time(0)) {
        throw trm_error("Time with ID 0 is missing in the list of boundary conditions change times.");
    }
}

/**
 * - serializes time settings to the XML tree
 * @param xmldoc document for creating new nodes
 * @param elem to which element the setting will be added as children
 */
void trm_module::serialize_time(tinyxml2::XMLDocument *xmldoc, tinyxml2::XMLElement *elem)
{
    elem->SetAttribute("quantityID", time_unit);
    elem->InsertEndChild(xmldoc->NewElement("Init"));
    elem->LastChildElement()->SetText(time_init);
    elem->InsertEndChild(xmldoc->NewElement("End"));
    elem->LastChildElement()->SetText(time_end);
    tinyxml2::XMLElement *step_elem;
    if (bc_times_steps.size() > 0) {
        step_elem = elem->InsertEndChild(xmldoc->NewElement("Step"))->ToElement();
        step_elem->SetAttribute("idTimeStep", bc_times_steps.begin()->first);
        step_elem->SetText(bc_times_steps.begin()->second);
    }
    if (bc_times_steps.size() > 1) {
        XMLNode *bc_elem = elem->InsertEndChild(xmldoc->NewElement("BorderCondChanges"));
        for (auto bc_time_step : bc_times_steps) {
            // first time has been already outputted above
            if (bc_time_step.first == bc_times_steps.begin()->first) {
                continue;
            }
            step_elem = xmldoc->NewElement("Step");
            step_elem->SetAttribute("idTimeStep", bc_time_step.first);
            step_elem->SetText(bc_time_step.second);
            bc_elem->InsertEndChild(step_elem);
        }
    }
}

/**
 * - serializes grid size settings to the XML tree
 * @param elem to which element the setting will be added as children
 */
void trm_module::serialize_grid_size(tinyxml2::XMLElement *elem)
{
    output->create_element(elem, "Nrows", false)->SetText(nrows);
    output->create_element(elem, "Ncols", false)->SetText(ncols);
}

/**
 * - serializes given components to the XML tree
 * @param xmldoc document for appending new nodes
 * @param before_elem if it is not nullptr, serialized components will be added after this element
 * @param components components to be serialized
 * @param new_element_name name of elements with components
 * @param csv_subdir subdirectory for storing files with results
 * @param parent_element if before_elem is nullptr, components will be added as children of this element
 */
void trm_module::serialize_components(tinyxml2::XMLDocument *xmldoc, XMLElement *before_elem, map<unsigned, map<string, component>> components,
    string new_element_name, string csv_subdir, XMLElement *parent_elem)
{
    map<string, arma::mat> data_all_times;
    map<string, component> components_all_times;
    unsigned column_in_file = 0;
    for (auto& comps_for_time : components) {
        unsigned ts_index = comps_for_time.first;
        if (output->is_step_for_output(ts_index, time_end_id)) {
            auto comps = comps_for_time.second;
            XMLElement *comps_elem = xmldoc->NewElement(new_element_name.c_str());
            comps_elem->SetAttribute("idTimeStep", ts_index);
            double curr_time = comps.begin()->second.get_time();
            if (comps.size() > 0) {
                comps_elem->SetAttribute("Time", curr_time);
            }
            if (before_elem != nullptr) {
                before_elem->Parent()->InsertAfterChild(before_elem, comps_elem);
            }
            else if (parent_elem != nullptr) {
                parent_elem->InsertEndChild(comps_elem);
            }
            else {
                throw trm_error("Before or parent element must be given for component serialization.");
            }
            ostringstream oss;
            oss << "Results" << ts_index << ".csv";
            for (auto& comp_pair : comps) {
                if (use_all_times_in_csv) {
                    string comp_id = comp_pair.first;
                    arma::mat time_mat(1, 1);
                    time_mat[0] = curr_time;
                    arma::mat time_and_data = join_cols(time_mat, comp_pair.second.get_data());
                    if (data_all_times[comp_id].n_elem == 0) {
                        components_all_times[comp_id] = comp_pair.second;
                        data_all_times[comp_id] = time_and_data;
                    }
                    else {
                        data_all_times[comp_id] = join_rows(data_all_times[comp_id], time_and_data);
                    }
                    ostringstream tmp_oss;
                    tmp_oss << column_in_file;
                    comp_pair.second.set_column_in_csv_file(tmp_oss.str());
                    comp_pair.second.change_to_vector();
                    comp_pair.second.serialize("Results.csv", comps_elem, output, csv_subdir, "xml");
                }
                else {
                    comp_pair.second.change_to_vector();
                    comp_pair.second.serialize(oss.str(), comps_elem, output, csv_subdir, "both");
                }
            }
            if (before_elem != nullptr) {
                before_elem = before_elem->NextSiblingElement();
            }
            column_in_file++;
        }
    }

    if (use_all_times_in_csv) {
        for (auto comp_all_times : components_all_times) {
            string comp_id = comp_all_times.first;
            comp_all_times.second.set_data(data_all_times[comp_id], true, true);
            comp_all_times.second.serialize("Results.csv", nullptr, output, csv_subdir, "csv");
        }
    }
}

/**
 * - saves data of chosen component only to CSV files (serialize_components without XML output and for particular time)
 * @param components components whose data will be saved
 * @param component_name name of required component
 * @param time_index time index for data
 * @param csv_subdir part of CSV file path
 */
void trm_module::save_components_data(
    map<unsigned, map<string, component>> components, const string& component_name, unsigned time_index, string csv_subdir)
{
    for (auto& comps_for_time : components) {
        unsigned ts_index = comps_for_time.first;
        if (ts_index == time_index) {
            if (output->is_step_for_output(ts_index, time_end_id)) {
                auto comps = comps_for_time.second;
                ostringstream oss;
                oss << "Results" << ts_index << ".csv";
                for (auto& comp_pair : comps) {
                    if (comp_pair.second.get_name() == component_name) {
                        comp_pair.second.serialize(oss.str(), nullptr, output, csv_subdir, "csv");
                    }
                }
            }
        }
    }
}

/**
 * - calculates characteristics (currently "min" and "max" values) for all components of given category
 * @param category component category ("SolutionComponents" or "SelectedOutputs")
 */
void trm_module::calc_component_chars(const std::string& category)
{
    vector<unsigned> times = get_component_times(category);
    vector<string> names = get_component_names(category);
    for (auto& name : names) {
        double tmp_min = numeric_limits<double>::max();
        double tmp_max = numeric_limits<double>::lowest();
        for (auto time : times) {
            arma::mat data = get_component_data(category, name, time);
            double data_min = data.min();
            double data_max = data.max();
            if (data_min < tmp_min) {
                tmp_min = data.min();
            }
            if (data_max > tmp_max) {
                tmp_max = data.max();
            }
        }
        set_component_char(category, name, "min", tmp_min);
        set_component_char(category, name, "max", tmp_max);
    }
}

