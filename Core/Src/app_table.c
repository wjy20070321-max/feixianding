#include "app_config.h"

/* * 附录 A：任务1 搬运方案表 
 * 行下标对应二维码数字 (1-16)
 * 列对应搬运顺序：第1个, 第2个, 第3个, 第4个, 第5个
 */
static const BlockColor_e Task1_Table[17][5] = {
    {COLOR_NONE}, // 0号占位，不用
    {COLOR_BLACK, COLOR_WHITE, COLOR_RED,   COLOR_GREEN, COLOR_BLUE}, // 1
    {COLOR_WHITE, COLOR_BLACK, COLOR_RED,   COLOR_GREEN,COLOR_BLUE}, // 2
    {COLOR_WHITE, COLOR_BLACK, COLOR_GREEN, COLOR_RED,   COLOR_BLUE}, // 3
    {COLOR_BLUE,  COLOR_WHITE, COLOR_BLACK, COLOR_RED,  COLOR_GREEN},// 4
    {COLOR_WHITE, COLOR_RED,   COLOR_BLUE,  COLOR_BLACK,COLOR_GREEN},// 5
    {COLOR_BLACK, COLOR_RED,   COLOR_BLUE,  COLOR_WHITE, COLOR_GREEN},// 6
    {COLOR_BLUE,  COLOR_GREEN, COLOR_BLACK, COLOR_WHITE,COLOR_RED},  // 7
    {COLOR_GREEN, COLOR_WHITE, COLOR_BLUE,  COLOR_BLACK, COLOR_RED},  // 8
    {COLOR_WHITE, COLOR_GREEN, COLOR_BLACK, COLOR_BLUE,  COLOR_RED},  // 9
    {COLOR_BLACK,COLOR_RED,   COLOR_BLUE,  COLOR_GREEN, COLOR_WHITE},// 10
    {COLOR_RED,   COLOR_BLUE,  COLOR_GREEN, COLOR_BLACK, COLOR_WHITE},// 11
    {COLOR_GREEN, COLOR_RED,   COLOR_BLACK, COLOR_BLUE,  COLOR_WHITE},// 12
    {COLOR_WHITE, COLOR_RED,   COLOR_BLUE,  COLOR_GREEN, COLOR_BLACK},// 13
    {COLOR_RED,   COLOR_GREEN, COLOR_WHITE, COLOR_BLUE,  COLOR_BLACK},// 14
    {COLOR_BLUE,  COLOR_WHITE, COLOR_GREEN, COLOR_RED,  COLOR_BLACK},// 15
    {COLOR_GREEN, COLOR_BLUE,  COLOR_RED,   COLOR_WHITE, COLOR_BLACK} // 16
};

/* * 附录 B：任务2 搬运方案表 
 * 行下标对应二维码数字 (1-6)
 * 列对应放置位置：冠军台(中间), 亚军台(左边), 季军台(右边)
 * 注意：你的规则里是“亚军、冠军、季军”的顺序放置，还是“左中右”？
 * 这里我按照PDF附录B的原始顺序：1->A, 2->B, 3->C 存储
 */
static const BlockColor_e Task2_Table[7][3] = {
    {COLOR_NONE}, // 0号占位
    {BLOCK_A, BLOCK_B, BLOCK_C}, // 1
    {BLOCK_A, BLOCK_C, BLOCK_B}, // 2
    {BLOCK_B, BLOCK_A, BLOCK_C}, // 3
    {BLOCK_B, BLOCK_C, BLOCK_A}, // 4
    {BLOCK_C, BLOCK_A, BLOCK_B}, // 5
    {BLOCK_C, BLOCK_B, BLOCK_A}  // 6
};

// --- 功能函数实现 ---

/**
  * @brief  根据任务1二维码获取5个物块的搬运顺序
  * @param  qr_code_num: 树莓派识别到的数字 (1-16)
  * @param  output_array: 用来接收结果的数组指针 (至少长度为5)
  */
void Get_Task1_Sequence(uint8_t qr_code_num,BlockColor_e *output_array)
{
    // 安全检查：防止树莓派发来个 "20" 导致数组越界崩盘
    if(qr_code_num < 1 || qr_code_num > 16) {
        // 错误处理：默认按第1种方案走，总比死机强
        qr_code_num = 1; 
    }

    for(int i = 0; i < 5; i++) {
        output_array[i] = Task1_Table[qr_code_num][i];
    }
}

/**
  * @brief  根据任务2二维码获取A/B/C物块的放置顺序
  * @param  qr_code_num: 树莓派识别到的数字 (1-6)
  * @param  output_array: 用来接收结果的数组指针 (至少长度为3)
  */
void Get_Task2_Sequence(uint8_t qr_code_num, BlockColor_e *output_array)
{
    if(qr_code_num < 1 || qr_code_num > 6) {
        qr_code_num = 1; // 默认容错
    }

    for(int i = 0; i < 3; i++) {
        output_array[i] = Task2_Table[qr_code_num][i];
    }
}
