#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_CELLS_PER_COL 1000
#define MAX_COLS          6
#define MAX_STRING_LEN    64
#define BUFF_SIZE         1024
/* #define BUFF_SIZE 62 */

typedef union {
    char string[MAX_STRING_LEN];
    double decimal;
} Cell_t;

typedef struct {
    char label[MAX_STRING_LEN];
    char type;
} Field_t;

// TODO(juan): improve meta-data so code need not change so much for the full version
/*
 * The issue with this is that it would require rethinking how the data type is actually
 * defined for every column. Effectively it is either defined by the type of
 * the first meaningful row of data or it is provided at initialization. However,
 * Then we'd have to handle how to deal with labels
 * Plus the number of rows and types is dynamic which means it can grow.
 * So then you have that question how do you figure out which one needs to be added.
 *
 * Specifically, load is a very big pain.
 */

typedef struct {
    Cell_t cells[MAX_COLS][MAX_CELLS_PER_COL];
    /* char m_labels[MAX_COLS][MAX_STRING_LEN]; */
    Field_t fields[MAX_COLS];
    size_t m_cols;
    size_t m_rows;
} DataTable_t;

DataTable_t *initDT(Field_t *fields, size_t num);
void deinitDT(DataTable_t *table);
void loadDT(DataTable_t *table, char *csv);
void exportDT(DataTable_t *table, char *csv);
void showDT(DataTable_t *table);
DataTable_t *projectDT(DataTable_t *table, size_t m, size_t n, size_t x, size_t y);
DataTable_t *mutateDT(DataTable_t *table, size_t col, Cell_t (*fpt)(Cell_t, char));

static int fgetw(char *str, int nitems, FILE *stream);
static void printec(FILE *stream, char *string);
static void printen(FILE *stream, char *string);

Cell_t test(Cell_t cell, char type);

int main(void)
{
    Field_t labels[MAX_COLS] = {{"hello", 'd'}, {"world", 'd'}, {"I", 'd'},
                                {"am", 's'},    {"six", 's'},   {"paths", 's'}};

    DataTable_t *table = initDT(labels, MAX_COLS);

    /* printf("%lu\n", sizeof(Cell_t)); */
    /* printf("%lu\n", sizeof(DataTable_t)); */

    /* for (size_t i = 0; i < MAX_COLS; i++) { */
    /*     printf("%s\n", table->fields[i].label); */
    /* } */

    loadDT(table, "data.csv");
    showDT(table);
    exportDT(table, "output.csv");

    DataTable_t *table2 = projectDT(table, 2, 4, 5, 7);
    showDT(table2);

    table = mutateDT(table, 0, test);
    table = mutateDT(table, 4, test);
    showDT(table);

    deinitDT(table);
    deinitDT(table2);

    return 0;
}

Cell_t test(Cell_t cell, char type)
{
    Cell_t ret_cell;

    if (type == 'd') {
        ret_cell.decimal = cell.decimal * 0.0;
    } else if (type == 's') {
        for (size_t i = 0; i < strlen(cell.string); i++) {
            ret_cell.string[i] = cell.string[i] + 2;
        }
    } else {
        return cell;
    }

    return ret_cell;
}

DataTable_t *initDT(Field_t *fields, size_t num)
{
    DataTable_t *table = (DataTable_t *)malloc(sizeof(DataTable_t));

    if (table == NULL) {
        fprintf(stderr, "ERROR: allocation failure\n");
        exit(EXIT_FAILURE);
    }

    size_t string_len;

    for (size_t i = 0; i < num; i++) {
        // assuming that labels are correct strings
        string_len = strlen(fields[i].label);

        if (string_len >= MAX_STRING_LEN) {
            fprintf(stderr, "ERROR: label length reached maximum of %d\n",
                    MAX_STRING_LEN);
            exit(EXIT_FAILURE);
        }

        strncpy(table->fields[i].label, fields[i].label, string_len);

        table->fields[i].type = fields[i].type;
    }

    table->m_rows = 0;
    table->m_cols = num;

    return table;
}

void deinitDT(DataTable_t *table)
{
    /* for (size_t i = 0; i < table->m_cols; i++) { */
    /*     free(table->m_labels[i]); */
    /* } */

    free(table);
}

// again suppose csv is a valid string
void loadDT(DataTable_t *table, char *csv_file)
{
    FILE *fp = fopen(csv_file, "r");

    char lbuff[BUFF_SIZE];

    if (fp == NULL) {
        fprintf(stderr, "ERROR: failed to open file %s\n", csv_file);
        exit(EXIT_FAILURE);
    }

    // if you are going to make use of fgets we need to be careful with regards to
    // when an end of file is reached because and end of file is reached when
    // fgets is set to NULL and feof returns a number which is greater than 0

    char ch;
    size_t size;

    size_t col = 0;
    size_t row = 0;

    double dtmp = 0;
    char stmp[MAX_STRING_LEN];

    int eof;

    do {
        eof = fgetw(lbuff, BUFF_SIZE, fp);

        // so effectively if strlen(lbuff) is 0
        // that implies that something could not fit
        // within the stipulated buffer size for now we will
        // crash
        size = strlen(lbuff);

        if (size == 0) {
            fprintf(stderr,
                    "ERROR: parsing failure at row %lu, column %lu; buffer not large "
                    "enough\n",
                    row + 1, col + 1);
            deinitDT(table);
            fclose(fp);
            exit(EXIT_FAILURE);
        }

        for (size_t i = 0; i < size;) {
            ch = lbuff[i];
            /* fprintf(stderr, "ch: %c\n", ch); */

            if (ch == '\n') {  // new row
                row++;
                col = 0;
                i++;
            } else if (ch == ',') {  // new column
                col++;
                i++;
            } else if (ch == '+' || ch == '-' || ch == '.' || isnumber(ch)) {  // double
                char *offset = 0;
                dtmp = strtod(lbuff + i, &offset);

                // TODO(juan): make sure to check for ERANGE later on
                if (*offset != ',' && *offset != '\n' && *offset != '\0') {
                    fprintf(
                        stderr,
                        "ERROR: parsing failure at row %lu, column %lu; found %c (%x)\n",
                        row + 1, col + 1, *offset, *offset);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                } else {
                    i = offset - lbuff;
                }

                /* fprintf(stderr, "col: %lu\n", col); */
                /* printf("Double: %lf\n", dtmp); */

                if (col >= MAX_COLS) {
                    fprintf(stderr, "ERROR: assignment failure column limit exceeded\n");
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                } else if (table->fields[col].type == 'd') {  // double
                    table->cells[col][row].decimal = dtmp;
                } else {
                    fprintf(stderr,
                            "ERROR: assignment failure at row %lu, column %lu; column is "
                            "of type double\n",
                            row + 1, col + 1);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                }

                // do stuff with the parse value
                /* printf("Double: %lf\n", dtmp); */

            } else {  // string
                int offset = 0;
                int full_char_i = 0;

                while ((ch = lbuff[i + offset]) != ',' && ch != '\n' && ch != '\0' &&
                       full_char_i < MAX_STRING_LEN - 1) {
                    if (ch == '\\') {
                        ch = lbuff[i + ++offset];

                        if (ch == ',') {
                            stmp[full_char_i++] = ',';
                        } else if (ch == '\\') {
                            stmp[full_char_i++] = '\\';
                        } else {
                            fprintf(stderr,
                                    "ERROR: parsing failure at row %lu, column %lu; "
                                    "escape sequence \\%c not defined\n",
                                    row + 1, col + 1, ch);
                            deinitDT(table);
                            fclose(fp);
                            exit(EXIT_FAILURE);
                        }
                    } else {
                        stmp[full_char_i++] = ch;
                    }

                    offset++;
                }

                i = i + offset;
                stmp[full_char_i++] = '\0';

                if (full_char_i >= MAX_STRING_LEN) {
                    fprintf(stderr,
                            "ERROR: parsing failure at row %lu, column %lu; maximum "
                            "string length reached (%d)\n",
                            row + 1, col + 1, MAX_STRING_LEN - 1);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                }

                /* fprintf(stderr, "col: %lu\n", col); */
                /* printf("String: %s\n", stmp); */

                if (col >= MAX_COLS) {
                    fprintf(stderr, "ERROR: assignment failure column limit exceeded\n");
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                } else if (table->fields[col].type == 's') {
                    strncpy(table->cells[col][row].string, stmp, MAX_STRING_LEN);
                } else {
                    fprintf(stderr,
                            "ERROR: assignment failure at row %lu, column %lu; column is "
                            "of type string\n",
                            row + 1, col + 1);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                }

                // do stuff with the parse value
                /* printf("String: %s\n", stmp); */
            }
        }

    } while (eof == 0);

    // the number of meaningful rows
    table->m_rows = row;

    fclose(fp);
}

void exportDT(DataTable_t *table, char *csv_file)
{
    FILE *fp = fopen(csv_file, "w");

    if (fp == NULL) {
        fprintf(stderr, "ERROR: failed to open file %s\n", csv_file);
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < table->m_rows; i++) {
        for (size_t j = 0; j < table->m_cols; j++) {
            if (table->fields[j].type == 'd') {
                if (j == table->m_cols - 1) {
                    fprintf(fp, "%lf\n", table->cells[j][i].decimal);
                } else {
                    fprintf(fp, "%lf,", table->cells[j][i].decimal);
                }
            } else if (table->fields[j].type == 's') {
                if (j == table->m_cols - 1) {
                    printen(fp, table->cells[j][i].string);
                } else {
                    printec(fp, table->cells[j][i].string);
                }
            }
        }
    }

    /* for (size_t i = 0; i < table->m_rows; i++) { */
    /*     fprintf(fp, "%lf,%lf,%lf,%s,%s,%s\n", table->cells[0][i].decimal, */
    /*             table->cells[1][i].decimal, table->cells[2][i].decimal, */
    /*             table->cells[3][i].string, table->cells[4][i].string, */
    /*             table->cells[5][i].string); */
    /* } */

    fclose(fp);
}

static void printec(FILE *stream, char *string)
{
    for (size_t i = 0; i < strlen(string); i++) {
        if (string[i] == ',') {
            fputs("\\,", stream);
        } else if (string[i] == '\\') {
            fputs("\\\\", stream);
        } else {
            fputc(string[i], stream);
        }
    }

    fputc(',', stream);
}

static void printen(FILE *stream, char *string)
{
    for (size_t i = 0; i < strlen(string); i++) {
        if (string[i] == ',') {
            fputs("\\,", stream);
        } else if (string[i] == '\\') {
            fputs("\\\\", stream);
        } else {
            fputc(string[i], stream);
        }
    }

    fputc('\n', stream);
}

void showDT(DataTable_t *table)
{
    int max = 12;
    size_t max_rows = 10;
    char output[max];

    char seps[max];
    char dots[max];

    for (size_t i = 0; i < max; i++) {
        seps[i] = '-';
        dots[i] = '.';
    }

    for (size_t i = 0; i < table->m_cols; i++) {
        if (snprintf(output, max, "\"%s\"", table->fields[i].label) >= max) {
            output[max - 1 - 1] = '\"';
            output[max - 1 - 2] = '.';
            output[max - 1 - 3] = '.';
            output[max - 1 - 4] = '.';
        }

        if (i == table->m_cols - 1) {
            fprintf(stderr, "%*s\n", max, output);
        } else {
            fprintf(stderr, "%*s\t", max, output);
        }
    }

    for (size_t i = 0; i < table->m_cols; i++) {
        if (i == table->m_cols - 1) {
            fprintf(stderr, "%*s\n", max, seps);
        } else {
            fprintf(stderr, "%*s\t", max, seps);
        }
    }

    for (size_t i = 0; i < table->m_rows && i < max_rows; i++) {
        for (size_t j = 0; j < table->m_cols; j++) {
            if (table->fields[j].type == 'd') {
                if (snprintf(output, max, "%.2lf", table->cells[j][i].decimal) >= max) {
                    // 1.(2 digit)e(+/-)(4 digits)
                    // 1 + 1 + 2 + 1 + 1 + 4 = 10
                    snprintf(output, max, "%.*e", max - 8, table->cells[j][i].decimal);
                }
            } else if (table->fields[j].type == 's') {
                if (snprintf(output, max, "\"%s\"", table->cells[j][i].string) >= max) {
                    output[max - 1 - 1] = '\"';
                    output[max - 1 - 2] = '.';
                    output[max - 1 - 3] = '.';
                    output[max - 1 - 4] = '.';
                }
            }

            if (j == table->m_cols - 1) {
                fprintf(stderr, "%*s\n", max, output);
            } else {
                fprintf(stderr, "%*s\t", max, output);
            }
        }
    }

    if (table->m_rows > max_rows) {
        for (size_t i = 0; i < table->m_cols; i++) {
            if (i == table->m_cols - 1) {
                fprintf(stderr, "%*s\n", max, dots);
            } else {
                fprintf(stderr, "%*s\t", max, dots);
            }
        }

        for (size_t j = 0; j < table->m_cols; j++) {
            if (table->fields[j].type == 'd') {
                if (snprintf(output, max, "%.2lf",
                             table->cells[j][table->m_rows - 1].decimal) >= max) {
                    snprintf(output, max, "%.*e", max - 8,
                             table->cells[j][table->m_rows - 1].decimal);
                }
            } else if (table->fields[j].type == 's') {
                if (snprintf(output, max, "\"%s\"",
                             table->cells[j][table->m_rows - 1].string) >= max) {
                    output[max - 1 - 1] = '\"';
                    output[max - 1 - 2] = '.';
                    output[max - 1 - 3] = '.';
                    output[max - 1 - 4] = '.';
                }
            }

            if (j == table->m_cols - 1) {
                fprintf(stderr, "%*s\n", max, output);
            } else {
                fprintf(stderr, "%*s\t", max, output);
            }
        }
    }
}

static int fgetw(char *str, int nitems, FILE *stream)
{
    size_t nread = fread(str, sizeof(char), nitems - 1, stream);
    str[nread] = '\0';

    int eof = feof(stream);

    if ((str[nread - 1] != ',' || str[nread - 1] != '\n' ||
         (str[nread - 2] == '\\' && str[nread - 1] == ',')) &&
        eof == 0) {
        long back = 1;
        // this thing functions corretctly it was enetering
        // an infinite loop not because of the while loop itself
        // but because it could not fit the string in question
        // into the array so it would just return an empty
        // string to which the while loop in the caller
        // would call this method again causing an kind of
        // infinite loop.
        while (back < nread &&
               (str[nread - (1 + back)] != ',' ||
                (str[nread - (2 + back)] == '\\' && str[nread - (1 + back)] == ',')) &&
               str[nread - (1 + back)] != '\n') {
            back++;
        }

        fseek(stream, -back, SEEK_CUR);
        str[nread - back] = '\0';
    }

    return eof;
}

DataTable_t *projectDT(DataTable_t *table, size_t m, size_t n, size_t x, size_t y)
{
    if (m > n || x > y || m < 0 || n < 0 || x < 0 || y < 0 || m >= table->m_cols ||
        n >= table->m_cols || x >= table->m_rows || y >= table->m_rows) {
        return NULL;
    }

    Field_t fields[n - m + 1];

    for (size_t i = m, j = 0; i <= n; i++, j++) {
        fields[j] = table->fields[i];
    }

    DataTable_t *projection = initDT(fields, n - m + 1);

    for (size_t i = x, r = 0; i <= y; i++, r++) {
        for (size_t j = m, c = 0; j <= n; j++, c++) {
            // unions similar to structs are treated as vairables,
            // so the whole union is copied.
            projection->cells[c][r] = table->cells[j][i];
        }
    }

    projection->m_cols = n - m + 1;
    projection->m_rows = y - x + 1;

    return projection;
}

DataTable_t *mutateDT(DataTable_t *table, size_t col, Cell_t (*fpt)(Cell_t, char))
{
    if (col < 0 || col >= table->m_cols) {
        return NULL;
    }

    // this is effectively it the only issue that I have is if it is to treat
    // this a double or a string. I guess that would be left up to the
    // developer implementing the api to ensure that his function checks what
    // kind of data there in the specified column. Or that at least he know
    // that the data can have multiple types.
    for (size_t i = 0; i < table->m_rows; i++) {
        table->cells[col][i] = fpt(table->cells[col][i], table->fields[col].type);
    }

    return table;
}
