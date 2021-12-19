#ifndef CPS1011_TASK2_QA_H_
#define CPS1011_TASK2_QA_H_

#include <stdio.h>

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

DataTable_t *initDT(Field_t *fields, size_t num);
void deinitDT(DataTable_t *table);
int loadDT(DataTable_t *table, char *csv_file);
int exportDT(DataTable_t *table, char *csv_file);
int showDT(DataTable_t *table);
DataTable_t *projectDT(DataTable_t *table, size_t m, size_t n, size_t x, size_t y);
DataTable_t *mutateDT(DataTable_t *table, size_t col, Cell_t (*fpt)(Cell_t, Type_t));

static int fgetw(char *str, int nitems, FILE *stream);
static void printec(FILE *stream, char *string);
static void printen(FILE *stream, char *string);
static void seterrno(Error_t err, size_t row, size_t col);

#endif /* CPS1011_TASK2_QA_H_ */
