#include <stdint.h>
#include "config.h"
#include "src/include/key_layout.h"

const layout_option_state_t key_layout_default_state = {
    .option_count = 0,
    .choices = {0}
};

const key_layout_label_t key_layout_labels[] = {
};

const uint16_t key_layout_label_count = 0;

const key_layout_entry_t key_layout_entries[] = {
    {     4,   1,   0, U_1   ,                    0, 0 },
    {    14,   5,   0, U_1   ,                    0, 0 },
    {    13,   9,   0, U_1   ,                    0, 0 },
    {    12,  13,   0, U_1   ,                    0, 0 },
    {    10,  17,   0, U_1   ,                    0, 0 },
    {    7,  21,   0, U_1   ,                    0, 0 },
    {     5,   1,   4, U_1_5 ,                    0, 0 },
    {   29,   7,   4, U_1   ,                    0, 0 },
    {    11,  11,   4, U_1   ,                    0, 0 },
    {     8,  15,   4, U_1   ,                    0, 0 },
    {    9,  19,   4, U_1   ,                    0, 0 },
    {    6,  23,   4, U_1   ,                    0, 0 },
    {     3,   0,   8, U_1_75,                    0, 0 },
    {   28,   7,   8, U_1   ,                    0, 0 },
    {   26,  11,   8, U_1   ,                    0, 0 },
    {   23,  15,   8, U_1   ,                    0, 0 },
    {   24,  19,   8, U_1   ,                    0, 0 },
    {   21,  23,   8, U_1   ,                    0, 0 },
    {   19,  27,   8, U_1   ,                    0, 0 },
    {     2,   0,  12, U_1_75,                    0, 0 },
    {    0,   8,  12, U_1   ,                    0, 0 },
    {   27,  15,  12, U_1   ,                    0, 0 },
    {   25,  19,  12, U_1   ,                    0, 0 },
    {   22,  23,  12, U_1   ,                    0, 0 },
    {   20,  27,  12, U_1   ,                    0, 0 },
    {     1,   0,  16, U_1_25,                    0, 0 },
    {   15,  16,  16, U_1   ,                    0, 0 },
    {   18,  20,  16, U_1   ,                    0, 0 },
    {   17,  24,  16, U_1   ,                    0, 0 },
    {   16,  28,  16, U_1   ,                    0, 0 },
};

const uint16_t key_layout_entry_count = sizeof(key_layout_entries) / sizeof(key_layout_entries[0]);
