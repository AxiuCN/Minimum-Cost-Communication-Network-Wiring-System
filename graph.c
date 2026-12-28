/************************************************************
 *  文件名：graph.c
 *  功  能：图的基本操作。包括图的初始化，城市（顶点）的添加、
 *          删除、查找，线路（边）的添加、删除、造价修改，
 *          以及城市表、线路表的显示。
 ************************************************************/
#include "net.h"
#include <ctype.h>

Graph G;            /* 系统中唯一的一张图，是整个程序的数据核心 */
int  g_changed = 0; /* 数据被修改后置 1，保存或读取后清 0 */

#define W_NAME 16   /* 显示表格时"城市名称"一列的宽度（与 MAXNAME 相同） */

/* 输出字符串 s，再用空格补齐到 width 宽。
   源程序采用 GBK 编码，一个汉字占 2 个字节，在屏幕上也正好占 2 列，
   所以直接按字节数补空格就能让表格对齐。 */
void PrintPad(const char *s, int width)
{
    int i, len = (int)strlen(s);
    printf("%s", s);
    for (i = len; i < width; i++) putchar(' ');
}

/* 初始化：城市数、线路数清零，邻接矩阵的所有元素置为 INF */
void InitGraph(void)
{
    int i, j;
    for (i = 0; i < MAXV; i++)
        for (j = 0; j < MAXV; j++)
            G.arc[i][j] = INF;
    G.cityNum = 0;
    G.lineNum = 0;
}

/* 根据边集数组重新建立邻接矩阵（删除城市后调用） */
static void RebuildMatrix(void)
{
    int i, j;
    for (i = 0; i < MAXV; i++)
        for (j = 0; j < MAXV; j++)
            G.arc[i][j] = INF;
    for (i = 0; i < G.lineNum; i++) {
        G.arc[G.line[i].city1][G.line[i].city2] = G.line[i].cost;
        G.arc[G.line[i].city2][G.line[i].city1] = G.line[i].cost;
    }
}

/* 查找城市。key 为纯数字时按编号查找，否则按名称查找（完全匹配）。
   返回城市在顶点表中的下标，找不到返回 -1。 */
int FindCity(const char *key)
{
    int i, no;
    if (IsNumber(key)) {
        if (!ToNumber(key, &no)) return -1;
        if (no >= 1 && no <= G.cityNum) return no - 1;
        return -1;
    }
    for (i = 0; i < G.cityNum; i++)
        if (strcmp(G.city[i].name, key) == 0) return i;
    return -1;
}

/* 检查城市名称：不能为空、不能过长、不能含空白字符、不能是纯数字、不能重复。
   合法返回 OK，否则返回相应的错误代码。 */
int CheckName(const char *name)
{
    int i, len = (int)strlen(name);
    if (len == 0) return ERR_EMPTY;
    if (len >= MAXNAME) return ERR_LONG;
    for (i = 0; i < len; i++)
        if (isspace((unsigned char)name[i])) return ERR_SPACE;
    if (IsNumber(name)) return ERR_NUM;
    for (i = 0; i < G.cityNum; i++)
        if (strcmp(G.city[i].name, name) == 0) return ERR_DUP;
    return OK;
}

/* 添加城市，成功返回 OK，失败返回错误代码 */
int AddCity(const char *name)
{
    int r = CheckName(name);
    if (r != OK) return r;
    if (G.cityNum >= MAXV) return ERR_FULL;
    G.city[G.cityNum].no = G.cityNum + 1;          /* 编号 = 当前城市数 + 1 */
    strcpy(G.city[G.cityNum].name, name);
    G.cityNum++;
    g_changed = 1;
    return OK;
}

/* 删除下标为 idx 的城市，与它相连的线路一并删除，
   其余城市的编号自动前移。返回被一并删除的线路数。 */
int DeleteCity(int idx)
{
    int i, j, k = 0;
    /* 1. 在边集数组中删除与该城市相连的线路，并把其余线路中
          大于该编号的城市号减 1 */
    for (i = 0; i < G.lineNum; ) {
        if (G.line[i].city1 == idx || G.line[i].city2 == idx) {
            for (j = i; j < G.lineNum - 1; j++) G.line[j] = G.line[j + 1];
            G.lineNum--;
            k++;
        } else {
            if (G.line[i].city1 > idx) G.line[i].city1--;
            if (G.line[i].city2 > idx) G.line[i].city2--;
            i++;
        }
    }
    /* 2. 顶点表中被删城市之后的城市依次前移，并重新编号 */
    for (i = idx; i < G.cityNum - 1; i++) {
        G.city[i] = G.city[i + 1];
        G.city[i].no = i + 1;
    }
    G.cityNum--;
    /* 3. 根据新的边集数组重建邻接矩阵 */
    RebuildMatrix();
    g_changed = 1;
    return k;
}

/* 添加线路：城市 i、j 之间架设一条造价为 cost 的线路。
   成功返回 OK，失败返回错误代码。 */
int AddLine(int i, int j, int cost)
{
    int t;
    if (i == j) return ERR_SAME;
    if (cost < 1 || cost > MAXCOST) return ERR_COST;
    if (G.arc[i][j] != INF) return ERR_EXIST;
    if (G.lineNum >= MAXE) return ERR_FULL;
    if (i > j) { t = i; i = j; j = t; }            /* 约定 city1 < city2 */
    G.arc[i][j] = G.arc[j][i] = cost;              /* 无向图，矩阵对称 */
    G.line[G.lineNum].city1 = i;
    G.line[G.lineNum].city2 = j;
    G.line[G.lineNum].cost = cost;
    G.lineNum++;
    g_changed = 1;
    return OK;
}

/* 删除城市 i、j 之间的线路，成功返回 OK，线路不存在返回 ERR_NOLINE */
int DeleteLine(int i, int j)
{
    int k;
    if (G.arc[i][j] == INF) return ERR_NOLINE;
    G.arc[i][j] = G.arc[j][i] = INF;
    for (k = 0; k < G.lineNum; k++) {
        if ((G.line[k].city1 == i && G.line[k].city2 == j) ||
            (G.line[k].city1 == j && G.line[k].city2 == i)) {
            for (; k < G.lineNum - 1; k++) G.line[k] = G.line[k + 1];
            G.lineNum--;
            break;
        }
    }
    g_changed = 1;
    return OK;
}

/* 把城市 i、j 之间线路的造价改为 cost，成功返回 OK */
int ModifyLine(int i, int j, int cost)
{
    int k;
    if (G.arc[i][j] == INF) return ERR_NOLINE;
    if (cost < 1 || cost > MAXCOST) return ERR_COST;
    G.arc[i][j] = G.arc[j][i] = cost;
    for (k = 0; k < G.lineNum; k++) {
        if ((G.line[k].city1 == i && G.line[k].city2 == j) ||
            (G.line[k].city1 == j && G.line[k].city2 == i)) {
            G.line[k].cost = cost;
            break;
        }
    }
    g_changed = 1;
    return OK;
}

/* 求城市的线路数，即顶点的度 */
int Degree(int idx)
{
    int j, d = 0;
    for (j = 0; j < G.cityNum; j++)
        if (G.arc[idx][j] != INF) d++;
    return d;
}

/* 显示城市表 */
void ShowCities(void)
{
    int i;
    char row[160];

    printf("\n");
    PrintUiTitle("城市信息");
    if (G.cityNum == 0) {
        printf("    （还没有城市，请先添加城市或读取数据文件）\n");
        return;
    }
    sprintf(row, "  %-4s      %-44s      %6s", "编号", "城市名称", "线路数");
    PrintUiLine(row);
    PrintUiRule();
    for (i = 0; i < G.cityNum; i++) {
        sprintf(row, "  %-4d      %-44s      %6d",
                G.city[i].no, G.city[i].name, Degree(i));
        PrintUiLine(row);
    }
    PrintUiRule();
    printf("    共 %d 个城市、%d 条线路。\n", G.cityNum, G.lineNum);
}

/* 按给定的顺序显示线路表，并输出合计造价 */
void ShowLines(const Line a[], int n)
{
    int i;
    char row[160];

    if (n == 0) {
        printf("    （没有线路）\n");
        return;
    }
    sprintf(row, "  %-4s   %-20s   %-20s   %13s",
            "序号", "起点", "终点", "造价(万元)");
    PrintUiLine(row);
    PrintUiRule();
    for (i = 0; i < n; i++) {
        sprintf(row, "  %-4d   %-20s   %-20s   %13d", i + 1,
                G.city[a[i].city1].name, G.city[a[i].city2].name,
                a[i].cost);
        PrintUiLine(row);
    }
    PrintUiRule();
    printf("    共 %d 条线路，合计造价 %d 万元。\n", n, SumCost(a, n));
}

/* 显示与下标为 idx 的城市相连的所有线路 */
void ShowAdj(int idx)
{
    int j, count = 0;
    for (j = 0; j < G.cityNum; j++) {
        if (G.arc[idx][j] != INF) {
            printf("    %-16s <--> %-16s  造价 %d 万元\n",
                   G.city[idx].name, G.city[j].name, G.arc[idx][j]);
            count++;
        }
    }
    if (count == 0) printf("    （该城市还没有线路）\n");
}
