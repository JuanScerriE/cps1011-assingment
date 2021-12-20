#ifndef CPS1011_TASK2_QA_H_
#define CPS1011_TASK2_QA_H_

#include <stddef.h>

#define MAX_CELLS_PER_COL 1000
#define MAX_COLS 6
#define MAX_STRING_LEN 64
#define BUFF_SIZE 1024

extern size_t erow;
extern size_t ecol;

typedef enum {
    EFILE = 0,        // error because: file operation
    ETYPE = 1,        // error because: invalid column data type
    EPARSE = 2,       // error because: parsing failure
    ELEN = 3,         // error because: maximum string length reached
    EESC = 4,         // error because: undefined escape sequence
    EBUFF = 5,        // error because: maximum input buffer size reached
    EMCOL = 6,        // error because: maximum column reached
    EAROW = 7,        // error because: last active row reached
    EINEQUALITY = 8,  // error because: m > n or x > y in projectDT
    ETABLE = 9,       // error because: DataTable_t pointer is NULL
} Error_t;

extern Error_t errnoDT;

typedef enum {
    DOUBLE,
    STRING,
} Type_t;

typedef union {
    char string[MAX_STRING_LEN];
    double decimal;
} Cell_t;

typedef struct {
    char label[MAX_STRING_LEN];
    Type_t type;
} Field_t;

typedef struct {
    Cell_t cells[MAX_COLS][MAX_CELLS_PER_COL];
    Field_t fields[MAX_COLS];
    size_t max_cols;  // maximum number of columns
    size_t act_rows;  // active number of rows
} DataTable_t;

/*
 * Operation: initialize an array with the required size
 *
 * Pre-conditions: fields must be smaller than or equal to 6. Plus it requires
 * enough physical memory.
 *
 * Parameters: fields is an array of Field_t type, size is the size of said
 * array
 *
 * Post-condition: function will return a valid DataTable pointer if the labels
 * for the field length is smaller than 64 and the size is smaller than or
 * equal to 6. If two of these conditions fail or malloc returns a NULL pointer
 * the function itself will return a NULL pointer.
 */
DataTable_t *initDT(Field_t *fields, size_t size);

/*
 * Operation: frees any allocated table.
 *
 * Pre-condition: a table must be allocated. i.e. a DataTable_t must not have
 * been freed or is not NULL.
 *
 * Parameters: it takes in a DataTable_t pointer
 *
 * Post-condition: the memory allocated to the table is freed.
 */
void deinitDT(DataTable_t *table);

/*
 * Operation: parse a csv file and populates the DataTable_t struct
 *
 * Pre-condition: a table must be allocated, a csv file which is readable needs
 * to exist and the data within the csv must respect the bounds of the
 * originally allocated table along with respecting column type and parsing
 * rules (see Error_t enum for possible errors).
 *
 * Parameters: the initialized table and the the csv file
 *
 * Post-condition: if the function fails it returns one indicating that the the
 * errnoDT, erow and ecol variables where which will allow the user of the api
 * to identify the location of the error and what the error is. If successful
 * the function returns 0.
 */
int loadDT(DataTable_t *table, char *csv_file);

/*
 * Operation: the function is suppose to serialize the DataTable_t data
 * structure into a storage compatible format i.e. a csv file.
 *
 * Pre-condition: the table needs to be initialized and that csv file can be
 * created. Importantly make sure that the file does not already exist. If so
 * the data will be overwritten.
 *
 * Parameters: the populated table and the the csv file
 *
 * Post-condition: the function will return 0, if writing was successful.
 * Otherwise the function will return 1 and set the errnoDT to either ETABLE or
 * EFILE.
 *
 */
int exportDT(DataTable_t *table, char *csv_file);

/*
 * Operation: this function prints any initialized table in a tabular fashion.
 * Each column width is 10 characters long.
 *
 * Pre-condition: table must not be NULL.
 *
 * Parameters: an initialized table
 *
 * Post-condition: if return 0, then the function is succesful. Othewise it
 * returns 1 and sets errnoDT to ETABLE.
 */
int showDT(DataTable_t *table);

/*
 * Operation: this function will return a pointer to a newely allocated subset
 * of an already existing table.
 *
 * Pre-condition: m <= n and x <= y, and the table needs to be initialized
 *
 * Parameters: m,n are the bounds for the columns which you want to project
 * example 2 to 4. This means that m <= n. Similarly, x,y are the bounds for
 * the rows which you want to project. All, m,n,x,y start from 0. Then they
 * need an initialize table.
 *
 * Post-condition: if the the function is successful, it will return the
 * pointer to the newely allocated otherwise it returns a NULL pointer and sets
 * errnoDT to either ETABLE, EINEQUALITY, EMCOL, EAROW
 */
DataTable_t *projectDT(DataTable_t *table, size_t m, size_t n, size_t x, size_t y);

/*
 * Operation: this function will change a specific column by subjecting the
 * column to a function developed by the user of the API.
 *
 * Pre-condition: the table must be initialized, the column must must be within
 * the possible range for columns. And the function must have that specific
 * signature. That specific signature is important because it allows the
 * programmer using the API to check the type of column.
 *
 * Parameters: initialized table, valid column index and valid function pointer
 *
 * Post-condition: the mutate function will return a valid DataTable_t pointer
 * if mutation was succesful. Otherwise it might return NULL and set the
 * errnoDT to either ETABLE or EMCOL. However, the the user of the API must
 * ensure that he does not exceed the allocate memory space especially for
 * strings when desiging a function (See MAX_STRING_LEN).
 */
DataTable_t *mutateDT(DataTable_t *table, size_t col, Cell_t (*fpt)(Cell_t, Type_t));

#endif /* CPS1011_TASK2_QA_H_ */
