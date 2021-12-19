#include "question_a.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t erow;
size_t ecol;
Error_t errnoDT;

Cell_t test(Cell_t cell, Type_t type);

int main(void)
{
    Field_t labels[MAX_COLS] = {{"hello", DOUBLE}, {"world", DOUBLE}, {"I", DOUBLE},
                                {"am", STRING},    {"six", STRING},   {"paths", STRING}};

    DataTable_t *table = initDT(labels, MAX_COLS);

    /* printf("%lu\n", sizeof(Cell_t)); */
    /* printf("%lu\n", sizeof(DataTable_t)); */

    /* for (size_t i = 0; i < MAX_COLS; i++) { */
    /*     printf("%s\n", table->fields[i].label); */
    /* } */

    /* FILE *fpr = fopen("data.csv", "r"); */

    if (loadDT(table, "data.csv")) {
        fprintf(stderr, "ERROR: %d\n", errnoDT);
    }

    showDT(table);

    /* FILE *fpw = fopen("output.csv", "r"); */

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

Cell_t test(Cell_t cell, Type_t type)
{
    Cell_t ret_cell;

    if (type == DOUBLE) {
        ret_cell.decimal = cell.decimal * 0.0;
    } else if (type == STRING) {
        for (size_t i = 0; i < strlen(cell.string); i++) {
            ret_cell.string[i] = cell.string[i] + 2;
        }
    } else {
        return cell;
    }

    return ret_cell;
}

DataTable_t *initDT(Field_t *fields, size_t max_cols)
{
    DataTable_t *table = (DataTable_t *)malloc(sizeof(DataTable_t));

    if (table == NULL) {
        return NULL;
    }

    size_t string_len;

    for (size_t i = 0; i < max_cols; i++) {
        // assuming that labels are correct strings
        string_len = strlen(fields[i].label);

        if (string_len >= MAX_STRING_LEN) {
            free(table);
            return NULL;
        }

        strncpy(
            table->fields[i].label, fields[i].label,
            string_len);  // strncpy return need not be checked and the string need not be
                          // null terminated because the label must always be smaller than
                          // MAX_STRING_LEN hence allowing at least one space for a \0
        table->fields[i].type = fields[i].type;
    }

    table->act_rows = 0;
    table->max_cols = max_cols;

    return table;
}

void deinitDT(DataTable_t *table) { free(table); }

int loadDT(DataTable_t *table, char *file)
{
    if (table == NULL) {
        seterrno(ETABLE, 0, 0);
        return 1;
    }

    FILE *csv = fopen(file, "r");

    if (csv == NULL) {
        seterrno(EFILE, 0, 0);
        return 1;
    }

    char lbuff[BUFF_SIZE];  // line buffer

    char ch;
    size_t size;

    size_t col = 0;
    size_t row = 0;

    double dtmp = 0;            // temporary double
    char stmp[MAX_STRING_LEN];  // temporary string

    int eof;

    do {
        eof = fgetw(lbuff, BUFF_SIZE, csv);

        // so effectively if strlen(lbuff) is 0
        // that implies that something could not fit
        // within the stipulated buffer size for now we will
        // crash
        size = strlen(lbuff);

        if (size == 0) {
            seterrno(EBUFF, col, row);
            fclose(csv);
            return 1;
        }

        for (size_t i = 0; i < size;) {
            ch = lbuff[i];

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
                    seterrno(EPARSE, col, row);
                    fclose(csv);
                    return 1;
                } else {
                    i = offset - lbuff;
                }

                if (col >= MAX_COLS) {
                    seterrno(EMCOL, 0, 0);
                    fclose(csv);
                    return 1;
                }

                if (table->fields[col].type == DOUBLE) {
                    table->cells[col][row].decimal = dtmp;
                } else {
                    seterrno(ETYPE, col, row);
                    fclose(csv);
                    return 1;
                }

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
                            seterrno(EESC, col, row);
                            fclose(csv);
                            return 1;
                        }
                    } else {
                        stmp[full_char_i++] = ch;
                    }

                    offset++;
                }

                i = i + offset;
                stmp[full_char_i++] = '\0';

                if (full_char_i >= MAX_STRING_LEN) {
                    seterrno(ELEN, col, row);
                    fclose(csv);
                    return 1;
                }

                if (col >= MAX_COLS) {
                    seterrno(EMCOL, 0, 0);
                    fclose(csv);
                    return 1;
                }

                if (table->fields[col].type == STRING) {
                    strncpy(table->cells[col][row].string, stmp, MAX_STRING_LEN);
                } else {
                    seterrno(ETYPE, col, row);
                    fclose(csv);
                    return 1;
                }
            }
        }

    } while (eof == 0);

    table->act_rows = row;

    fclose(csv);

    return 0;
}

int exportDT(DataTable_t *table, char *file)
{
    if (table == NULL) {
        seterrno(ETABLE, 0, 0);
        return 1;
    }

    FILE *csv = fopen(file, "w");

    if (csv == NULL) {
        seterrno(EFILE, 0, 0);
        return 1;
    }

    for (size_t i = 0; i < table->act_rows; i++) {
        for (size_t j = 0; j < table->max_cols; j++) {
            if (table->fields[j].type == DOUBLE) {
                if (j == table->max_cols - 1) {
                    fprintf(csv, "%lf\n", table->cells[j][i].decimal);
                } else {
                    fprintf(csv, "%lf,", table->cells[j][i].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (j == table->max_cols - 1) {
                    printen(csv, table->cells[j][i].string);
                } else {
                    printec(csv, table->cells[j][i].string);
                }
            }
        }
    }

    fclose(csv);

    return 0;
}

int showDT(DataTable_t *table)
{
    if (table == NULL) {
        seterrno(ETABLE, 0, 0);
        return 1;
    }

    int max = 10;
    // TODO(juan): make max have at least a minimum of 10 characters
    // and that's a minimum.
    size_t max_rows = 10;
    char output[max];

    char seps[max + 1];
    char dots[max + 1];

    for (size_t i = 0; i < max; i++) {
        seps[i] = '-';
        dots[i] = '.';
    }

    seps[max] = '\0';
    dots[max] = '\0';

    for (size_t i = 0; i < table->max_cols; i++) {
        if (snprintf(output, max, "\"%s\"", table->fields[i].label) >= max) {
            output[max - 1 - 1] = '\"';
            output[max - 1 - 2] = '.';
            output[max - 1 - 3] = '.';
            output[max - 1 - 4] = '.';
        }

        if (i == table->max_cols - 1) {
            fprintf(stderr, "%*s\n", max, output);
        } else {
            fprintf(stderr, "%*s\t", max, output);
        }
    }

    for (size_t i = 0; i < table->max_cols; i++) {
        if (i == table->max_cols - 1) {
            fprintf(stderr, "%*s\n", max, seps);
        } else {
            fprintf(stderr, "%*s\t", max, seps);
        }
    }

    for (size_t i = 0; i < table->act_rows && i < max_rows; i++) {
        for (size_t j = 0; j < table->max_cols; j++) {
            if (table->fields[j].type == DOUBLE) {
                if (snprintf(output, max, "%.2lf", table->cells[j][i].decimal) >= max) {
                    // 1.(2 digit)e(+/-)(4 digits)
                    // 1 + 1 + 2 + 1 + 1 + 4 = 10
                    snprintf(output, max, "%.*e", max - 8, table->cells[j][i].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (snprintf(output, max, "\"%s\"", table->cells[j][i].string) >= max) {
                    output[max - 1 - 1] = '\"';
                    output[max - 1 - 2] = '.';
                    output[max - 1 - 3] = '.';
                    output[max - 1 - 4] = '.';
                }
            }

            if (j == table->max_cols - 1) {
                fprintf(stderr, "%*s\n", max, output);
            } else {
                fprintf(stderr, "%*s\t", max, output);
            }
        }
    }

    if (table->act_rows > max_rows) {
        for (size_t i = 0; i < table->max_cols; i++) {
            if (i == table->max_cols - 1) {
                fprintf(stderr, "%*s\n", max, dots);
            } else {
                fprintf(stderr, "%*s\t", max, dots);
            }
        }

        for (size_t j = 0; j < table->max_cols; j++) {
            if (table->fields[j].type == DOUBLE) {
                if (snprintf(output, max, "%.2lf",
                             table->cells[j][table->act_rows - 1].decimal) >= max) {
                    snprintf(output, max, "%.*e", max - 8,
                             table->cells[j][table->act_rows - 1].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (snprintf(output, max, "\"%s\"",
                             table->cells[j][table->act_rows - 1].string) >= max) {
                    output[max - 1 - 1] = '\"';
                    output[max - 1 - 2] = '.';
                    output[max - 1 - 3] = '.';
                    output[max - 1 - 4] = '.';
                }
            }

            if (j == table->max_cols - 1) {
                fprintf(stderr, "%*s\n", max, output);
            } else {
                fprintf(stderr, "%*s\t", max, output);
            }
        }
    }

    return 0;
}

DataTable_t *projectDT(DataTable_t *table, size_t m, size_t n, size_t x, size_t y)
{
    if (table == NULL) {
        seterrno(ETABLE, 0, 0);
        return NULL;
    }

    if (m > n || x > y) {
        seterrno(EINEQUALITY, 0, 0);
        return NULL;
    }

    if (m >= table->max_cols || n >= table->max_cols) {
        seterrno(EMCOL, 0, 0);
        return NULL;
    }

    if (x >= table->act_rows || y >= table->act_rows) {
        seterrno(EAROW, 0, 0);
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

    projection->max_cols = n - m + 1;
    projection->act_rows = y - x + 1;

    return projection;
}

DataTable_t *mutateDT(DataTable_t *table, size_t col, Cell_t (*fpt)(Cell_t, Type_t))
{
    if (table == NULL) {
        seterrno(ETABLE, 0, 0);
        return NULL;
    }

    if (col >= table->max_cols) {
        seterrno(EMCOL, 0, 0);
        return NULL;
    }

    for (size_t i = 0; i < table->act_rows; i++) {
        table->cells[col][i] = fpt(table->cells[col][i], table->fields[col].type);
    }

    return table;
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

static void seterrno(Error_t err, size_t col, size_t row)
{
    errnoDT = err;
    ecol = col;
    erow = row;
}
