#include "question_b.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

size_t erow;
size_t ecol;
/* Error_t errnoDT; */

static Block_t *fget_block(FILE *stream);
static void print_block(Block_t *block);
static void free_block(Block_t *block);
static void die(int exit_code, char *err_msg);
static DataTable_t *init(Field_t *fields, size_t size, size_t tot_rows);

static int read_double(double *tmp_double, Block_t **ptr_block, size_t *pos, char *ch);
static int read_string(char **tmp_string, Block_t **ptr_block, size_t *pos, char *ch);

/* static int fgetw(char *str, int nitems, FILE *stream); */
void test(Cell_t *cell, Type_t type);
static void printec(FILE *stream, char *string);
static void printen(FILE *stream, char *string);
/* static void seterrno(Error_t err, size_t row, size_t col); */

int main(void)
{
    Field_t labels[7] = {{"Price", DOUBLE},        {"Shipping", DOUBLE},
                         {"Tax", DOUBLE},          {"Brand", STRING},
                         {"Architecture", STRING}, {"Product", STRING},
                         {"Codename", STRING}};

    /* FILE *fp = fopen("some.txt", "r"); */
    /* Block_t *block = fget_block(fp); */
    DataTable_t *table = initDT(labels, 7);
    /* print_block(block); */
    loadDT(table, "test_data.csv");
    exportDT(table, "output2.csv");
    showDT(table);
    DataTable_t *table2 = projectDT(table, 3, 6, 10, 19);
    showDT(table2);
    exportDT(table2, "output3.csv");
    /* free_block(block); */
    mutateDT(table2, 1, test);
    showDT(table2);
    deinitDT(table);
    deinitDT(table2);
    /* fclose(fp); */
    return 1;
}

DataTable_t *initDT(Field_t *fields, size_t size)
{
    return init(fields, size, TABLE_ROWS_SIZE);
}

static DataTable_t *init(Field_t *fields, size_t size, size_t tot_rows)
{
    DataTable_t *table = (DataTable_t *)calloc(1, sizeof(DataTable_t));

    if (table == NULL) {
        die(EMEM, "error: memory allocation failed");
    }

    table->max_cols = size;
    table->act_rows = 0;
    table->tot_rows = tot_rows;

    table->fields = (Field_t *)calloc(table->max_cols, sizeof(Field_t));

    if (table->fields == NULL) {
        deinitDT(table);
        die(EMEM, "error: memory allocation failed");
    }

    size_t string_len;

    for (size_t i = 0; i < table->max_cols; i++) {
        // assuming that labels are correct strings
        string_len = strlen(fields[i].label);

        table->fields[i].label = (char *)malloc(sizeof(char) * (string_len + 1));

        if (table->fields[i].label == NULL) {
            deinitDT(table);
            die(EMEM, "error: memory allocation failed");
        }

        // there is no need to check the return of strncpy because
        // table->fields[i].label is pointing to a location which is
        // string_len + 1 characters and fields[i].label is also
        // string_len + 1 characters.
        strncpy(table->fields[i].label, fields[i].label, string_len + 1);

        table->fields[i].type = fields[i].type;
    }

    table->cells = (Cell_t **)calloc(table->tot_rows, sizeof(Cell_t *));

    if (table->cells == NULL) {
        deinitDT(table);
        die(EMEM, "error: memory allocation failed");
    }

    for (size_t i = 0; i < table->tot_rows; i++) {
        table->cells[i] = (Cell_t *)calloc(sizeof(Cell_t), table->max_cols);

        if (table->cells[i] == NULL) {
            deinitDT(table);
            die(EMEM, "error: memory allocation failed");
        }
    }

    return table;
}

void deinitDT(DataTable_t *table)
{
    if (table != NULL) {
        if (table->cells != NULL) {
            for (size_t i = 0; i < table->tot_rows; i++) {
                if (table->cells[i] != NULL) {
                    for (size_t j = 0; j < table->max_cols; j++) {
                        if (table->fields[j].type == STRING &&
                            table->cells[i][j].string != NULL) {
                            free(table->cells[i][j].string);
                        }
                    }

                    free(table->cells[i]);
                }
            }

            free(table->cells);
        }

        if (table->fields != NULL) {
            for (size_t i = 0; i < table->max_cols; i++) {
                if (table->fields[i].label != NULL) {
                    free(table->fields[i].label);
                }
            }

            free(table->fields);
        }

        free(table);
    }
}

int loadDT(DataTable_t *table, char *file)
{
    if (table == NULL) {
        die(EMEM, "error: null pointer");
    }

    FILE *csv = fopen(file, "r");

    if (csv == NULL) {
        deinitDT(table);
        die(EFILE, "error: opening file failed");
    }

    Block_t *head = fget_block(csv);

    if (head == NULL) {
        deinitDT(table);
        die(EMEM, "error: null pointer");
    }

    Block_t *curr_block = head;
    /* print_block(curr_block); */

    size_t pos = 0;
    char ch = curr_block->buff[pos];

    size_t curr_col = 0;

    double tmp_double = 0;  // temporary double
    char *tmp_string;       // temporary string

    short empty = 0;  // to keep track if there is an empty cell

    while (ch != '\0') {
        switch (ch) {
            /* newline */
            case '\n':
                printf("col: %lu\n", curr_col);

                if (empty == 1) {
                    if (table->fields[curr_col].type == DOUBLE) {
                        table->cells[table->act_rows][curr_col].decimal = 0.0;
                    } else if (table->fields[curr_col].type == STRING) {
                        table->cells[table->act_rows][curr_col].string =
                            (char *)malloc(sizeof(char));
                        table->cells[table->act_rows][curr_col].string[0] = '\0';
                    } else {
                        deinitDT(table);
                        free_block(head);
                        fclose(csv);
                        die(ETYPE, "error: unknown type");
                    }
                }

                while (curr_col < table->max_cols - 1) {
                    curr_col++;

                    if (table->fields[curr_col].type == DOUBLE) {
                        table->cells[table->act_rows][curr_col].decimal = 0.0;
                    } else if (table->fields[curr_col].type == STRING) {
                        table->cells[table->act_rows][curr_col].string =
                            (char *)malloc(sizeof(char));
                        table->cells[table->act_rows][curr_col].string[0] = '\0';
                    } else {
                        deinitDT(table);
                        free_block(head);
                        fclose(csv);
                        die(ETYPE, "error: unknown type");
                    }
                }

                table->act_rows++;

                if (table->act_rows == table->tot_rows) {
                    table->tot_rows += TABLE_ROWS_SIZE;

                    table->cells = (Cell_t **)realloc(table->cells,
                                                      sizeof(Cell_t *) * table->tot_rows);

                    if (table->cells == NULL) {
                        deinitDT(table);
                        free_block(head);
                        fclose(csv);
                        die(EMEM, "error: memory allocation failed");
                    }

                    memset(&(table->cells[table->act_rows]), 0, TABLE_ROWS_SIZE);

                    for (size_t i = table->act_rows; i < table->tot_rows; i++) {
                        table->cells[i] =
                            (Cell_t *)calloc(sizeof(Cell_t), table->max_cols);

                        if (table->cells[i] == NULL) {
                            deinitDT(table);
                            free_block(head);
                            fclose(csv);
                            die(EMEM, "error: memory allocation failed");
                        }
                    }
                }

                curr_col = 0;

                empty = 1;
                break;

            /* comma */
            case ',':
                if (empty == 1) {
                    if (table->fields[curr_col].type == DOUBLE) {
                        table->cells[table->act_rows][curr_col].decimal = 0.0;
                    } else if (table->fields[curr_col].type == STRING) {
                        table->cells[table->act_rows][curr_col].string =
                            (char *)malloc(sizeof(char));
                        table->cells[table->act_rows][curr_col].string[0] = '\0';
                    } else {
                        deinitDT(table);
                        free_block(head);
                        fclose(csv);
                        die(ETYPE, "error: unknown type");
                    }
                }

                curr_col++;

                if (curr_col >= table->max_cols) {
                    deinitDT(table);
                    free_block(head);
                    fclose(csv);
                    die(EBOUND, "error: out of bounds");
                }

                empty = 1;
                break;

            /* white space */
            case ' ':
                /* fallthrough */
            case '\t':
                /* do nothing */
                break;

            /* double */
            case '+':
                /* fallthrough */
            case '-':
                /* fallthrough */
            case '.':
                /* fallthrough */
            case '0':
                /* fallthrough */
            case '1':
                /* fallthrough */
            case '2':
                /* fallthrough */
            case '3':
                /* fallthrough */
            case '4':
                /* fallthrough */
            case '5':
                /* fallthrough */
            case '6':
                /* fallthrough */
            case '7':
                /* fallthrough */
            case '8':
                /* fallthrough */
            case '9':
                if (read_double(&tmp_double, &curr_block, &pos, &ch) != 0) {
                    deinitDT(table);
                    free_block(head);
                    fclose(csv);
                    die(EPARSE, "error: parsing failed");
                }

                if (table->fields[curr_col].type == DOUBLE) {
                    table->cells[table->act_rows][curr_col].decimal = tmp_double;
                } else {
                    deinitDT(table);
                    free_block(head);
                    fclose(csv);
                    die(ETYPE, "error: invalid type");
                }

                empty = 0;
                break;
            default:
                if (read_string(&tmp_string, &curr_block, &pos, &ch) != 0) {
                    deinitDT(table);
                    free_block(head);
                    fclose(csv);
                    die(EPARSE, "error: parsing failed");
                }

                if (table->fields[curr_col].type == STRING) {
                    table->cells[table->act_rows][curr_col].string = tmp_string;
                } else {
                    deinitDT(table);
                    free_block(head);
                    fclose(csv);
                    die(ETYPE, "error: invalid type");
                }

                empty = 0;
                break;
        }

        pos++;

        if (pos == BLOCK_BUFF_SIZE) {
            curr_block = curr_block->next;
            pos = 0;
        }

        ch = curr_block->buff[pos];
    }

    free_block(head);
    fclose(csv);

    return 0;
}

int exportDT(DataTable_t *table, char *file)
{
    if (table == NULL) {
        die(EMEM, "error: null pointer");
    }

    FILE *csv = fopen(file, "w");

    if (csv == NULL) {
        die(EFILE, "error: opening file failed");
    }

    for (size_t i = 0; i < table->act_rows; i++) {
        for (size_t j = 0; j < table->max_cols; j++) {
            if (table->fields[j].type == DOUBLE) {
                if (j == table->max_cols - 1) {
                    fprintf(csv, "%lf\n", table->cells[i][j].decimal);
                } else {
                    fprintf(csv, "%lf,", table->cells[i][j].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (j == table->max_cols - 1) {
                    printen(csv, table->cells[i][j].string);
                } else {
                    printec(csv, table->cells[i][j].string);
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
        die(EMEM, "error: null pointer");
    }

    // TODO(juan): make max have at least a minimum of 10 characters
    // and that's a minimum.

    // since snprintf() reads size - 1 we need 11 to get 10 meaningful characters
    int max = 10 + 1;
    size_t max_rows = 10;
    char output[max];

    char seps[max];
    char dots[max];

    for (size_t i = 0; i < max; i++) {
        seps[i] = '-';
        dots[i] = '.';
    }

    seps[max - 1] = '\0';
    dots[max - 1] = '\0';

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
                if (snprintf(output, max, "%.2lf", table->cells[i][j].decimal) >= max) {
                    // 1.(2 digit)e(+/-)(4 digits)
                    // 1 + 1 + 2 + 1 + 1 + 4 = 10
                    snprintf(output, max, "%.*e", max - 8, table->cells[i][j].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (snprintf(output, max, "\"%s\"", table->cells[i][j].string) >= max) {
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
                             table->cells[table->act_rows - 1][j].decimal) >= max) {
                    snprintf(output, max, "%.*e", max - 8,
                             table->cells[table->act_rows - 1][j].decimal);
                }
            } else if (table->fields[j].type == STRING) {
                if (snprintf(output, max, "\"%s\"",
                             table->cells[table->act_rows - 1][j].string) >= max) {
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
        die(EMEM, "error: null pointer");
    }

    if (m > n || x > y) {
        deinitDT(table);
        die(EBOUND,
            "error: incorrect order of parameters for projectDT (m <= n & x <= y)");
    }

    if (m >= table->max_cols || n >= table->max_cols) {
        deinitDT(table);
        die(EBOUND, "error: beyond maximum number of columns");
    }

    if (x >= table->act_rows || y >= table->act_rows) {
        deinitDT(table);
        die(EBOUND, "error: beyond maximum number of columns");
    }

    Field_t fields[n - m + 1];

    for (size_t i = m, j = 0; i <= n; i++, j++) {
        fields[j] = table->fields[i];
    }

    DataTable_t *projection = init(fields, n - m + 1, y - x + 1);

    if (projection == NULL) {
        deinitDT(table);
        die(EMEM, "error: memory allocation failed");
    }

    for (size_t i = x, r = 0; i <= y; i++, r++) {
        for (size_t j = m, c = 0; j <= n; j++, c++) {
            if (projection->fields[c].type == STRING) {
                projection->cells[r][c].string = (char *)malloc(
                    sizeof(char) * (strlen(table->cells[i][j].string) + 1));

                if (projection->cells[r][c].string == NULL) {
                    deinitDT(projection);
                    deinitDT(table);
                    die(EMEM, "error: memory allocation failed");
                }

                strncpy(projection->cells[r][c].string, table->cells[i][j].string,
                        strlen(table->cells[i][j].string) + 1);
            } else if (projection->fields[c].type == DOUBLE) {
                projection->cells[r][c].decimal = table->cells[i][j].decimal;
            } else {
                deinitDT(projection);
                deinitDT(table);
                die(ETYPE, "error: unknown type");
            }
        }
    }

    projection->act_rows = y - x + 1;

    return projection;
}

void test(Cell_t *cell, Type_t type)
{
    if (type == DOUBLE) {
        cell->decimal = cell->decimal * 0.0;
    } else if (type == STRING) {
        for (size_t i = 0; i < strlen(cell->string); i++) {
            // note when cell.string[i] = 'Z', 'Z' + 2 = '\\' and this is handled
            // properly.
            cell->string[i] = cell->string[i] + 2;
        }
    }
}

DataTable_t *mutateDT(DataTable_t *table, size_t col, void (*fpt)(Cell_t *, Type_t))
{
    if (table == NULL) {
        /* seterrno(ETABLE, 0, 0); */
        return NULL;
    }

    if (col >= table->max_cols) {
        /* seterrno(EMCOL, 0, 0); */
        return NULL;
    }

    for (size_t i = 0; i < table->act_rows; i++) {
        fpt(&(table->cells[i][col]), table->fields[col].type);
    }

    return table;
}

static int read_double(double *tmp_double, Block_t **ptr_block, size_t *pos, char *ch)
{
    size_t tmp_size = STRING_SIZE;
    size_t i = 0;

    char *tmp = (char *)malloc(sizeof(char) * tmp_size);

    if (tmp == NULL) {
        return 1;
    }

    char *offset;

    do {
        tmp[i++] = *ch;

        if (i == tmp_size) {
            tmp_size += STRING_SIZE;

            tmp = (char *)realloc(tmp, sizeof(char) * tmp_size);

            if (tmp == NULL) {
                return 1;
            }
        }

        (*pos)++;

        if (*pos == BLOCK_BUFF_SIZE) {
            *ptr_block = (*ptr_block)->next;
            *pos = 0;
        }

        *ch = (*ptr_block)->buff[*pos];
    } while (*ch != ',' && *ch != '\n' && *ch != '\0');

    (*pos)--;  // go back one because we are going to increment again in the caller
    tmp[i] = '\0';

    *tmp_double = strtod(tmp, &offset);

    if (*offset != ',' && *offset != '\n' && *offset != '\0') {
        free(tmp);
        return 1;
    }

    free(tmp);
    return 0;
}

static int read_string(char **tmp_string, Block_t **ptr_block, size_t *pos, char *ch)
{
    size_t tmp_size = STRING_SIZE;
    size_t i = 0;

    char *tmp = (char *)malloc(sizeof(char) * tmp_size);

    if (tmp == NULL) {
        return 1;
    }

    do {
        if (*ch == '\\') {
            (*pos)++;

            if (*pos == BLOCK_BUFF_SIZE) {
                *ptr_block = (*ptr_block)->next;
                *pos = 0;
            }

            *ch = (*ptr_block)->buff[*pos];

            switch (*ch) {
                case ',':
                    tmp[i++] = ',';
                    break;
                case '\\':
                    tmp[i++] = '\\';
                    break;
                default:
                    free(tmp);
                    return 1;
                    break;
            }
        } else {
            tmp[i++] = *ch;
        }

        if (i == tmp_size) {
            tmp_size += STRING_SIZE;

            tmp = (char *)realloc(tmp, sizeof(char) * tmp_size);

            if (tmp == NULL) {
                return 1;
            }
        }

        (*pos)++;

        if (*pos == BLOCK_BUFF_SIZE) {
            *ptr_block = (*ptr_block)->next;
            *pos = 0;
        }

        *ch = (*ptr_block)->buff[*pos];
    } while (*ch != ',' && *ch != '\n' && *ch != '\0');

    (*pos)--;
    tmp[i] = '\0';

    tmp = (char *)realloc(tmp, sizeof(char) * (strlen(tmp) + 1));

    if (tmp == NULL) {
        return 1;
    }

    *tmp_string = tmp;

    return 0;
}

static void print_block(Block_t *block)
{
    Block_t *curr_block = block;

    while (curr_block != NULL) {
        size_t size =
            (curr_block->next == NULL) ? strlen(curr_block->buff) : BLOCK_BUFF_SIZE;

        for (size_t i = 0; i < size; i++) {
            printf("%c", curr_block->buff[i]);
        }

        curr_block = curr_block->next;
    }
}

static Block_t *fget_block(FILE *stream)  // return NULL to indicate error
{
    Block_t *head = (Block_t *)malloc(sizeof(Block_t));

    if (head == NULL) {
        return NULL;
    }

    head->prev = NULL;
    head->next = NULL;

    Block_t *curr_block = head;  // current block
    size_t nread;                // number of objects read
    int eof;                     // return value of feof

    do {
        nread = fread(curr_block->buff, sizeof(char), BLOCK_BUFF_SIZE, stream);

        if ((eof = feof(stream)) != 0 && nread < BLOCK_BUFF_SIZE) {
            curr_block->buff[nread] = '\0';
        } else if (nread == BLOCK_BUFF_SIZE) {
            curr_block->next = (Block_t *)malloc(sizeof(Block_t));

            if (curr_block->next == NULL) {
                free_block(head);
                return NULL;
            }

            curr_block->next->prev = curr_block;
            curr_block->next->next = NULL;

            curr_block = curr_block->next;
        }
    } while (eof == 0);

    return head;
}

static void free_block(Block_t *block)
{
    Block_t *curr_block = block;
    Block_t *prev_block = block;

    while (curr_block != NULL) {
        prev_block = curr_block;
        curr_block = curr_block->next;

        free(prev_block);
    }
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

/* static void seterrno(Error_t err, size_t col, size_t row) */
/* { */
/*     errnoDT = err; */
/*     ecol = col; */
/*     erow = row; */
/* } */

/* static void *ealloc(size_t size) */
/* { */
/* 	void *ptr = malloc(size); */

/* 	if (ptr == NULL) { */
/* 		exit(EXIT_FAILURE); */
/* 	} */

/* 	return ptr; */
/* } */

static void die(int exit_code, char *err_msg)
{
    fprintf(stderr, "%s\n", err_msg);
    exit(exit_code);
}
