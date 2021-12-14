#include "question_a.h"

#include <stddef.h>

#define MAX_ARRAY_SIZE 200

int main(int argc, char *argv[])
{
    int    nums[MAX_ARRAY_SIZE];
    int    nums_rev[MAX_ARRAY_SIZE];
    size_t count = init_array(nums, MAX_ARRAY_SIZE);

    display(nums, count);
    reverse(nums_rev, nums, count);
    display(nums_rev, count);

    val_freq_t list[count];
    size_t     count2 = frequency(list, nums, count);

    display_freq(list, count2);

    return 0;
}
