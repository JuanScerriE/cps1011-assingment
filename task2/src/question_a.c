#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define MAX_CELLS_PER_COL 1000
#define MAX_COLS          6
#define MAX_STRING_LEN    64
#define BUFF_SIZE         1024

typedef union {
    char   string[MAX_STRING_LEN];
    double decimal;
} Cell_t;

typedef struct {
    Cell_t cells[MAX_COLS][MAX_CELLS_PER_COL];
    char  *m_labels[MAX_COLS];
    size_t m_cols;
    size_t m_rows;
} DataTable_t;

DataTable_t *initDT(char **labels, size_t num);
void         deinitDT(DataTable_t *table);
void         loadDT(DataTable_t *table, char *csv);
size_t       readdouble();
size_t       readline();

int main(void)
{
    char *labels[MAX_COLS] = {"hello", "world", "I", "am", "six", "paths"};

    DataTable_t *table = initDT(labels, MAX_COLS);

    printf("%lu\n", sizeof(Cell_t));
    printf("%lu\n", sizeof(DataTable_t));

    for (size_t i = 0; i < MAX_COLS; i++) {
        printf("%s\n", table->m_labels[i]);
    }
    loadDT(table, "data.csv");

    deinitDT(table);

    return 0;
}

DataTable_t *initDT(char **labels, size_t num)
{
    DataTable_t *table = (DataTable_t *)malloc(sizeof(DataTable_t));

    if (table == NULL) {
        fprintf(stderr, "ERROR: allocation failure\n");
        exit(EXIT_FAILURE);
    }

    size_t string_len;

    for (size_t i = 0; i < num; i++) {
        // assuming that labels are correct strings
        string_len = strlen(labels[i]);

        if ((table->m_labels[i] = (char *)malloc(string_len + 1)) == NULL) {
            fprintf(stderr, "ERROR: allocation failure\n");
            exit(EXIT_FAILURE);
        }

        strncpy(table->m_labels[i], labels[i], string_len);
    }

    table->m_rows = 0;
    table->m_cols = num;

    return table;
}

void deinitDT(DataTable_t *table)
{
    for (size_t i = 0; i < table->m_cols; i++) {
        free(table->m_labels[i]);
    }

    free(table);
}

// again suppose csv is a valid string
void loadDT(DataTable_t *table, char *csv)
{
    FILE *fp = fopen(csv, "r");

    char lbuff[BUFF_SIZE];
    char sbuff[MAX_STRING_LEN];

    if (fp == NULL) {
        fprintf(stderr, "ERROR: failed to open file %s\n", csv);
        exit(EXIT_FAILURE);
    }

    // if you are going to make use of fgets we need to be careful with regards to when an
    // end of file is reached because and end of file is reached when fgets is set to NULL
    // and feof returns a number which is greater than 0

    char   ch;
    size_t size;

    size_t col = 0;
    size_t row = 0;

    char *offset = 0;

    double temp_double = 0;

    while (fgets(lbuff, BUFF_SIZE, fp) != NULL) {
        // we are going to read a good amount of text into our buffer.
        // then I guess what we can do is go over that buffer to check
        // what we need to parse.

        // I am not sure if I should read the whole but it readuces the number of syscalls
        // which are made. So, this is a good move none the less. But know I need to find
        // the best way to tokenize this thing and it means that I am going to need to
        // loop over every single but I need to have also a maximum token size.
        //
        // I could techincally use a scanf, and make that the delimiter for everything
        // with in that

        size = strlen(lbuff);

        for (size_t i = 0; i < size; i++) {
            ch = lbuff[i];
            printf("Char: %c, Index: %lu\n", ch, i);

            if (ch == '\n') {  // new row
                row++;
                fprintf(stderr, "%lu\n", col);
                col = 0;
            } else if (ch == ',') {  // new column
                fprintf(stderr, "%lu\n", col);
                col++;
                // avoiding . because it leads to strange situation where input with .
                // is only treated as decimal whils it can have hex values inside
                // might change my mind about this though
            } else if (ch == '+' || ch == '-' || ch == '.' || isnumber(ch)) {  // double
                temp_double = strtod(lbuff + i, &offset);

                if (*offset != ',' && *offset != '\n') {
                    fprintf(stderr,
                            "ERROR: parsing failure at row %lu, column %lu; found %c\n",
                            row + 1, col + 1, *offset);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                    /* printf("We have error\n"); */
                } else {
                    /* printf("The calculated offset: %lu\n", tmp); */
                    // when calculating this we have to make sure that we counteract the
                    // increment within the for loop it self since we want to stay in the
                    // location offset-lbuff. this is so we properly read the , and \n.
                    //
                    // a continue will not work nor. Maybe a -1 or a goto label.
                    i = offset - lbuff - 1;
                }
                /* offset      = sscanf(lbuff + (i++), "%lf", &temp_double); */

                /* while (lbuff[i] != ',' && lbuff[i] != '\n') { */
                /* i++; */
                /* } */

                printf("Val: %lf, Offset: %s", temp_double, offset);
                /* i--; */
                /* printf("Index: %lu, Val: %lf, Offset: %d\n\n", i, temp_double, offset);
                 */
            } else {  // string
                int offset = 0;
                // MAX_STRING_LEN - 1 since we want to make sure we have enough space for
                // a null character
                while (lbuff[i + offset] != ',' && lbuff[i + offset] != '\n' &&
                       offset < MAX_STRING_LEN - 1) {
                    sbuff[offset] = lbuff[i + offset];
                    offset++;
                }

				// there is a need for a -1 similarly as before because
				// of the i++ of the four loop we need to counteract that.
				// this can be written in a more elegent way and I'll do it as some point
				// but the base alg will not change.
                i = i + offset - 1;

                sbuff[offset++] = '\0';

                if (offset >= MAX_STRING_LEN) {
					// specifically MAX_STRING_LEN - 1 is the maximum number of
					// characters allowed because from 0 - 63 are the characters
					// 63 is the null character therefore from 0-62 are meaningful
					// characters hence we have only 63 meaningful characters.
                    fprintf(stderr,
                            "ERROR: parsing failure at row %lu, column %lu; maximum "
                            "string length reached (%d)\n",
                            row + 1, col + 1, MAX_STRING_LEN - 1);
                    deinitDT(table);
                    fclose(fp);
                    exit(EXIT_FAILURE);
                }

				printf("String: %s: Index: %lu\n", sbuff, i);
                /* readstring(); */
            }
        }
    }

    fclose(fp);
}
