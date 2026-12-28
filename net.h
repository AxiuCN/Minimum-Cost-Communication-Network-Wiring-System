/************************************************************
 *  文件名：net.h
 *  功  能：通信网络最小造价布线系统 —— 公共头文件。
 *          定义系统用到的常量、数据结构、操作结果代码，以及
 *          各模块的函数原型。所有 .c 文件都要包含本文件。
 ************************************************************/
#ifndef NET_H
#define NET_H

#ifdef _MSC_VER
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- 常量定义 ---------------- */
#define MAXV        20          /* 最多可容纳的城市数（顶点数上限） */
#define MAXE        100         /* 最多可容纳的线路数（边数上限）   */
#define MAXNAME     16          /* 城市名称最大字节数（含结束符）   */
#define MAXCOST     1000000     /* 线路造价上限（万元）             */
#define INF         0x3f3f3f3f  /* 邻接矩阵中用 INF 表示"两城市之间没有线路" */

#define DATA_FILE   "network.txt"      /* 数据文件   */
#define BACKUP_FILE "network_bak.txt"  /* 备份文件   */
#define RESULT_FILE "result.txt"       /* 布线结果文件 */
#define PWD_FILE    "admin.pwd"        /* 管理员密码文件 */
#define DEFAULT_PWD "123456"           /* 首次运行时的默认密码 */
#define UI_WIDTH    72                 /* 界面面板总宽度（列） */

/* ---------------- 操作结果代码 ----------------
 * 数据层的函数不直接打印提示信息，而是返回下面的代码，
 * 由菜单层根据代码输出对应的提示，这样职责划分更清楚。 */
#define OK           0   /* 操作成功 */
#define ERR_EMPTY    1   /* 名称为空 */
#define ERR_LONG     2   /* 名称过长 */
#define ERR_SPACE    3   /* 名称中含有空白字符 */
#define ERR_NUM      4   /* 城市名称是纯数字（会和编号混淆） */
#define ERR_DUP      5   /* 该城市已存在 */
#define ERR_FULL     6   /* 城市数或线路数已达上限 */
#define ERR_COST     7   /* 造价不合法 */
#define ERR_SAME     8   /* 一条线路的两个城市相同 */
#define ERR_EXIST    9   /* 该线路已存在 */
#define ERR_NOLINE   10  /* 该线路不存在 */
#define ERR_NOFILE   11  /* 文件不存在 */
#define ERR_FORMAT   12  /* 文件内容格式错误 */
#define ERR_PWD      13  /* 密码不合法 */
#define ERR_NODATA   14  /* 当前没有数据 */
#define ERR_WRITE    15  /* 文件写入失败 */
#define ERR_OPEN     16  /* 文件存在但无法打开 */

/* ---------------- 数据结构定义 ---------------- */

/* 城市信息（图的顶点） */
typedef struct
{
    int  no;             /* 城市编号，从 1 开始，显示时使用 */
    char name[MAXNAME];  /* 城市名称 */
} City;

/* 线路信息（图的边）。city1、city2 为两端城市在顶点表中的下标，
   约定 city1 < city2 */
typedef struct
{
    int city1, city2;    /* 线路两端城市在顶点表中的下标 */
    int cost;            /* 线路造价（万元） */
} Line;

/* 带权无向图：同时使用邻接矩阵和边集数组存储
   （1）邻接矩阵：判断两城市之间有无线路、取线路造价都是 O(1)，
                 供 Prim 算法、DFS、Dijkstra 算法使用；
   （2）边集数组：按录入顺序保存全部线路，供排序和 Kruskal 算法使用。 */
typedef struct
{
    City city[MAXV];         /* 顶点表 */
    int  arc[MAXV][MAXV];    /* 邻接矩阵，元素为线路造价，无边时为 INF */
    int  cityNum;            /* 当前城市数 */
    Line line[MAXE];         /* 边集数组 */
    int  lineNum;            /* 当前线路数 */
} Graph;

/* ---------------- 全局变量 ---------------- */
extern Graph G;         /* 系统中唯一的一张图，是整个程序的数据核心 */
extern int  g_admin;    /* 当前是否以管理员身份登录：1 是，0 否       */
extern int  g_changed;  /* 数据修改后置 1，保存或读取后清 0           */

/* ---------------- menu.c  输入输出工具 ---------------- */
int   IsNumber(const char *s);          /* 判断字符串是否为纯数字 */
int   ToNumber(const char *s, int *v);  /* 把整数字符串转成整数，失败返回 0 */
void  PrintPad(const char *s, int width);  /* 输出字符串并用空格补齐到指定宽度 */
int   ReadLine(const char *prompt, char *buf, int size);      /* 读入一行 */
void  ReadString(const char *prompt, char *buf, int size);    /* 读入非空字符串 */
int   ReadInt(const char *prompt, int min, int max);          /* 读入指定范围内的整数 */
void  ReadPassword(const char *prompt, char *buf, int size);  /* 读入密码（不回显） */
int   ReadCity(const char *prompt);      /* 读入城市（编号或名称），返回下标，找不到返回 -1 */
int   Confirm(const char *prompt);       /* 询问确认，返回 1 表示确认 */
void  Pause(void);                       /* 等待用户按回车 */
void  ShowError(int code);               /* 根据结果代码输出错误提示 */

/* ---------------- menu.c  菜单 ---------------- */
void  Login(void);       /* 登录 */
void  MainMenu(void);    /* 主菜单 */
void  PrintUiRule(void);                                  /* 输出面板横线 */
void  PrintUiTitle(const char *title);                    /* 输出带居中标题的面板头 */
void  PrintUiLine(const char *text);                      /* 输出面板内左对齐一行 */
void  PrintUiPair(const char *left, const char *right);   /* 输出左右对齐一行 */
void  ShowStartupBanner(void);                            /* 输出启动横幅 */

/* ---------------- graph.c  图的基本操作 ---------------- */
void  InitGraph(void);                           /* 初始化（清空）图 */
int   FindCity(const char *key);                 /* 按编号或名称查找城市，返回下标，找不到返回 -1 */
int   CheckName(const char *name);               /* 检查城市名称是否合法、是否重复 */
int   AddCity(const char *name);                 /* 添加城市 */
int   DeleteCity(int idx);                       /* 删除城市及其所有线路，返回一并删除的线路数 */
int   AddLine(int i, int j, int cost);           /* 添加线路 */
int   DeleteLine(int i, int j);                  /* 删除线路 */
int   ModifyLine(int i, int j, int cost);        /* 修改线路造价 */
int   Degree(int idx);                           /* 求城市的线路数（顶点的度） */
void  ShowCities(void);                          /* 显示城市表 */
void  ShowLines(const Line a[], int n);          /* 按给定顺序显示线路表 */
void  ShowAdj(int idx);                          /* 显示与某城市相连的所有线路 */

/* ---------------- mst.c  排序与最小生成树 ---------------- */
void  QuickSortLine(Line a[], int low, int high);  /* 快速排序：线路按造价从小到大 */
int   Prim(Line tree[], int start);                /* Prim 算法，返回选中的线路数 */
int   Kruskal(Line tree[]);                        /* Kruskal 算法，返回选中的线路数 */
int   SumCost(const Line a[], int n);              /* 求一组线路的总造价 */
void  ShowTree(const char *algo, const Line tree[], int n);      /* 输出布线方案 */
int   SaveResult(const char *algo, const Line tree[], int n);    /* 把布线方案写入结果文件 */

/* ---------------- path.c  连通性与最短路径 ---------------- */
int   IsConnected(int i, int j);                  /* 判断两个城市是否连通 */
int   CountComponents(void);                      /* 求连通分量个数 */
int   ShortestPath(int s, int t, int path[], int *cost);  /* Dijkstra 算法求造价最低的路径 */

/* ---------------- file.c  文件操作 ---------------- */
int   SaveToFile(const char *fname);       /* 把图保存到文件 */
int   LoadFromFile(const char *fname);     /* 从文件读取图，失败时不影响当前数据 */
int   BackupFile(void);                    /* 备份数据 */
int   CommitTempFile(const char *tmpName, const char *targetName);  /* 用临时文件原子替换 */
void  CreateSample(void);                  /* 建立示例数据 */
int   CheckPassword(const char *pwd);      /* 校验管理员密码 */
int   ChangePassword(const char *pwd);     /* 修改管理员密码 */

#endif
