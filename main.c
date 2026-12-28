/************************************************************
 *  文件名：main.c
 *  功  能：主函数。初始化图，登录，读入数据文件，进入主菜单。
 ************************************************************/
#include "net.h"

int main(void)
{
    int r;

    printf("\n  ========================================================\n");
    printf("                通信网络最小造价布线系统\n");
    printf("  ========================================================\n");
    printf("              《数据结构与算法》课程设计\n\n");

    InitGraph();
    Login();

    /* 尝试从数据文件读入数据；只有文件不存在时才装入示例数据 */
    r = LoadFromFile(DATA_FILE);
    if (r == OK)
        printf("\n  已从数据文件 %s 读入 %d 个城市、%d 条线路。\n", DATA_FILE, G.cityNum, G.lineNum);
    else if (r == ERR_NOFILE) {
        CreateSample();
        printf("\n  没有找到数据文件 %s，已装入示例数据（福建省 9 个城市、13 条线路）。\n", DATA_FILE);
    } else if (r == ERR_OPEN) {
        printf("\n  数据文件 %s 存在，但无法打开或读取，请检查文件权限。\n", DATA_FILE);
        printf("  未装入示例数据，当前图为空。\n");
    } else {
        printf("\n  数据文件 %s 存在，但内容格式错误。\n", DATA_FILE);
        printf("  未装入示例数据，当前图为空。请检查并修复该文件后重新运行。\n");
    }
    Pause();
    MainMenu();
    return 0;
}
