/************************************************************
 *  文件名：menu.c
 *  功  能：菜单与输入输出。包括登录、主菜单和各子菜单，
 *          以及带校验功能的输入函数和提示信息的输出。
 *          所有与用户打交道的代码都集中在这个文件里。
 ************************************************************/
#include "net.h"
#ifdef _WIN32
#include <conio.h>     /* _getch：读密码时不在屏幕上回显 */
#include <io.h>        /* _isatty：判断标准输入是不是键盘 */
#endif

int g_admin = 0;       /* 当前是否以管理员身份登录：1 是，0 否 */

/* ======================= 基本输入输出工具 ======================= */

/* 清屏 */
static void ClearScreen(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}

/* 去掉字符串首尾的空格、制表符、回车符和换行符 */
static void Trim(char *s)
{
    int i = 0, j;
    while (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n') i++;
    if (i > 0) memmove(s, s + i, strlen(s + i) + 1);
    for (j = (int)strlen(s) - 1;
         j >= 0 && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r' || s[j] == '\n'); j--)
        s[j] = '\0';
}

/* 判断字符串是否全由数字组成。空串返回 0。 */
int IsNumber(const char *s)
{
    if (*s == '\0') return 0;
    for (; *s != '\0'; s++)
        if (*s < '0' || *s > '9') return 0;
    return 1;
}

/* 把整数字符串转换成整数，结果存入 *v。
   允许开头有正负号，最多 9 位数字（防止溢出）。成功返回 1，失败返回 0。 */
int ToNumber(const char *s, int *v)
{
    int sign = 1, value = 0, digits = 0;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') s++;
    for (; *s != '\0'; s++) {
        if (*s < '0' || *s > '9') return 0;
        value = value * 10 + (*s - '0');
        digits++;
    }
    if (digits == 0 || digits > 9) return 0;
    *v = sign * value;
    return 1;
}

/* 读入一行，并去掉首尾的空白字符。
   返回 1 表示正常读到一行；返回 0 表示输入超过了缓冲区长度
   （超出部分已被丢弃，buf 中是截断后的内容）。
   如果输入被关闭（Ctrl+Z），程序直接退出，避免陷入死循环。 */
int ReadLine(const char *prompt, char *buf, int size)
{
    int len, ch, tooLong;
    printf("%s", prompt);
    fflush(stdout);                /* 提示信息后面没有换行符，立即送到屏幕上 */
    buf[0] = '\0';
    if (fgets(buf, size, stdin) == NULL) {
        printf("\n\n    输入已结束，程序退出。\n");
        exit(0);
    }
    len = (int)strlen(buf);
    tooLong = 0;
    if (len == size - 1 && buf[len - 1] != '\n') {
        ch = getchar();
        if (ch != '\n' && ch != EOF) {  /* 刚好填满且下一字符是换行/EOF 时不算过长 */
            tooLong = 1;
            while ((ch = getchar()) != EOF && ch != '\n') {}   /* 丢弃剩余部分 */
        }
    }
    Trim(buf);
    return !tooLong;
}

/* 读入一个非空字符串；输入为空或过长时要求重新输入 */
void ReadString(const char *prompt, char *buf, int size)
{
    int ok;
    do {
        ok = ReadLine(prompt, buf, size);
        if (!ok) printf("    输入的内容过长（最多 %d 个字节），请重新输入！\n", size - 1);
        else if (buf[0] == '\0') printf("    输入不能为空，请重新输入！\n");
    } while (!ok || buf[0] == '\0');
}

/* 读入一个 min~max 范围内的整数；
   输入的不是整数或超出范围时，提示并要求重新输入 */
int ReadInt(const char *prompt, int min, int max)
{
    char buf[64];
    int v, ok;
    for (;;) {
        ok = ReadLine(prompt, buf, sizeof(buf)) && ToNumber(buf, &v);
        if (ok && v >= min && v <= max) return v;
        printf("    输入有误，请输入 %d~%d 之间的整数！\n", min, max);
    }
}

/* 读入密码。从键盘输入时屏幕上只显示 * 号，不显示密码本身。 */
void ReadPassword(const char *prompt, char *buf, int size)
{
    int i = 0, ch;
    printf("%s", prompt);
    fflush(stdout);
#ifdef _WIN32
    if (_isatty(0)) {                            /* 0 是标准输入的文件号：是键盘时逐个读字符 */
        for (;;) {
            ch = _getch();
            if (ch == '\r' || ch == '\n') break; /* 回车：输入结束 */
            if (ch == 8) {                       /* 退格：删掉最后一个字符 */
                if (i > 0) { i--; printf("\b \b"); fflush(stdout); }
                continue;
            }
            if (ch == 0 || ch == 224) { _getch(); continue; }   /* 方向键等占两个字节，忽略 */
            if (ch < 32 || ch > 126) continue;   /* 只接受可打印字符 */
            if (i < size - 1) { buf[i++] = (char)ch; printf("*"); fflush(stdout); }
        }
        buf[i] = '\0';
        printf("\n");
        return;
    }
#endif
    ReadLine("", buf, size);                     /* 输入不是来自键盘（如重定向）时按普通字符串读 */
}

/* 读入一个城市（编号或名称），返回它在顶点表中的下标，找不到返回 -1 */
int ReadCity(const char *prompt)
{
    char buf[64];
    ReadString(prompt, buf, sizeof(buf));
    return FindCity(buf);
}

/* 询问用户是否确认某项操作，返回 1 表示确认 */
int Confirm(const char *prompt)
{
    printf("%s", prompt);
    return ReadInt("（1.确认  2.取消）：", 1, 2) == 1;
}

/* 暂停，等待用户按回车键 */
void Pause(void)
{
    char buf[8];
    ReadLine("\n    按回车键继续...", buf, sizeof(buf));
    printf("\n");
}

/* 根据操作结果代码输出相应的提示信息 */
void ShowError(int code)
{
    switch (code) {
    case ERR_EMPTY:  printf("    城市名称不能为空！\n"); break;
    case ERR_LONG:
        printf("    城市名称过长！最多 %d 个字节（%d 个汉字）。\n", MAXNAME - 1, (MAXNAME - 1) / 2);
        break;
    case ERR_SPACE:  printf("    城市名称中不能含有空白字符！\n"); break;
    case ERR_NUM:    printf("    城市名称不能是纯数字，否则会和城市编号混淆！\n"); break;
    case ERR_DUP:    printf("    该城市已经存在，不能重复添加！\n"); break;
    case ERR_FULL:   printf("    城市数或线路数已达上限，不能再添加！\n"); break;
    case ERR_COST:   printf("    造价不合法！必须是 1~%d 之间的整数（万元）。\n", MAXCOST); break;
    case ERR_SAME:   printf("    一条线路的两个城市不能相同！\n"); break;
    case ERR_EXIST:  printf("    这两个城市之间已经有线路了！要调整造价请使用“修改线路造价”。\n"); break;
    case ERR_NOLINE: printf("    这两个城市之间没有线路！\n"); break;
    case ERR_NOFILE: printf("    文件不存在！\n"); break;
    case ERR_FORMAT: printf("    文件内容格式错误！\n"); break;
    case ERR_PWD:    printf("    密码不合法！必须是 6~12 位的字母或数字。\n"); break;
    case ERR_NODATA: printf("    当前没有数据！\n"); break;
    case ERR_WRITE:  printf("    文件写入失败！请检查磁盘空间或目录权限。\n"); break;
    case ERR_OPEN:   printf("    文件已存在，但无法打开或读取！请检查文件权限。\n"); break;
    default:         printf("    操作失败！\n");
    }
}

/* ======================= 界面绘制工具 ======================= */

/* 输出面板横线：宽度为 UI_WIDTH 列，整体向右缩进 4 列 */
void PrintUiRule(void)
{
    int i;
    printf("    +");
    for (i = 0; i < UI_WIDTH - 2; i++) putchar('-');
    printf("+\n");
}

/* 输出面板内居中的一行 */
static void PrintUiCenter(const char *text)
{
    int i, len = (int)strlen(text);
    int left = (UI_WIDTH - 2 - len) / 2;
    printf("    |");
    for (i = 0; i < left; i++) putchar(' ');
    printf("%s", text);
    for (i = left + len; i < UI_WIDTH - 2; i++) putchar(' ');
    printf("|\n");
}

/* 输出带居中标题的面板头 */
void PrintUiTitle(const char *title)
{
    PrintUiRule();
    PrintUiCenter(title);
    PrintUiRule();
}

/* 输出面板内左对齐的一行 */
void PrintUiLine(const char *text)
{
    int i, len = (int)strlen(text);
    printf("    | %s", text);
    for (i = len; i < UI_WIDTH - 3; i++) putchar(' ');
    printf("|\n");
}

/* 输出面板内左右两端对齐的一行 */
void PrintUiPair(const char *left, const char *right)
{
    int i, len = (int)strlen(left) + (int)strlen(right);
    printf("    | %s", left);
    for (i = len; i < UI_WIDTH - 4; i++) putchar(' ');
    printf("%s |\n", right);
}

/* 启动时的程序横幅 */
void ShowStartupBanner(void)
{
    printf("\n");
    PrintUiRule();
    PrintUiCenter("通信网络最小造价布线系统");
    PrintUiCenter("《数据结构与算法》课程设计");
    PrintUiRule();
    printf("\n");
}

/* ======================= 各功能菜单 ======================= */

/* 清屏并显示子菜单的居中标题栏 */
static void SubTitle(const char *title)
{
    ClearScreen();
    printf("\n");
    PrintUiTitle(title);
}

/* 检查当前用户是不是管理员，不是则提示并返回 0 */
static int NeedAdmin(void)
{
    if (g_admin) return 1;
    printf("\n    权限不足！该功能只有管理员才能使用。\n");
    Pause();
    return 0;
}

/* 把线路数组倒序 */
static void ReverseLines(Line a[], int n)
{
    int i;
    Line t;
    for (i = 0; i < n / 2; i++) { t = a[i]; a[i] = a[n - 1 - i]; a[n - 1 - i] = t; }
}

/* 显示当前的身份和数据情况 */
static void PrintStatus(void)
{
    char line[160];
    sprintf(line, "  当前身份：%s  数据：%d 个城市、%d 条线路%s",
            g_admin ? "管理员" : "普通用户", G.cityNum, G.lineNum,
            g_changed ? "（有未保存的修改）" : "");
    PrintUiLine(line);
}

/* 1. 信息浏览与查找 */
static void BrowseMenu(void)
{
    /* choice 为 2、3、4 时对应的排列方式说明 */
    static const char *order[3] = { "按录入顺序", "按造价从小到大", "按造价从大到小" };
    Line a[MAXE];
    char title[120];
    int choice, i, idx;
    for (;;) {
        SubTitle("信息浏览与查找");
        PrintUiLine("  1. 显示城市信息");
        PrintUiLine("  2. 显示线路信息（按录入顺序）");
        PrintUiLine("  3. 显示线路信息（按造价从小到大）");
        PrintUiLine("  4. 显示线路信息（按造价从大到小）");
        PrintUiLine("  5. 查找城市");
        PrintUiLine("  0. 返回主菜单");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-5）：", 0, 5);
        if (choice == 0) return;
        if (choice == 1) {
            ShowCities();
        } else if (choice <= 4) {
            for (i = 0; i < G.lineNum; i++) a[i] = G.line[i];   /* 复制一份，排序不影响原数据 */
            if (choice >= 3) QuickSortLine(a, 0, G.lineNum - 1);
            if (choice == 4) ReverseLines(a, G.lineNum);
            sprintf(title, "线路信息（%s）", order[choice - 2]);
            printf("\n");
            PrintUiTitle(title);
            ShowLines(a, G.lineNum);
        } else {
            idx = ReadCity("    请输入要查找的城市（编号或名称）：");
            if (idx < 0) printf("    没有找到该城市！\n");
            else {
                printf("    编号：%d      名称：%s      线路数：%d\n",
                       G.city[idx].no, G.city[idx].name, Degree(idx));
                printf("    与它相连的线路有：\n");
                ShowAdj(idx);
            }
        }
        Pause();
    }
}

/* 2. 城市管理（管理员） */
static void CityMenu(void)
{
    char name[MAXNAME];
    int choice, idx, r;
    for (;;) {
        SubTitle("城市管理");
        PrintUiLine("  1. 添加城市");
        PrintUiLine("  2. 删除城市");
        PrintUiLine("  0. 返回主菜单");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-2）：", 0, 2);
        if (choice == 0) return;
        if (choice == 1) {
            ReadString("    请输入城市名称：", name, sizeof(name));
            r = AddCity(name);
            if (r == OK) printf("    添加成功！%s 的城市编号为 %d。\n", name, G.cityNum);
            else ShowError(r);
        } else {
            if (G.cityNum == 0) { printf("    还没有城市，无法删除。\n"); Pause(); continue; }
            idx = ReadCity("    请输入要删除的城市（编号或名称）：");
            if (idx < 0) printf("    没有找到该城市！\n");
            else {
                printf("    城市 %s 共有 %d 条线路，删除城市时这些线路会一起删除，\n", G.city[idx].name, Degree(idx));
                printf("    其余城市的编号会自动前移。\n");
                if (Confirm("    确定要删除吗？")) {
                    strcpy(name, G.city[idx].name);        /* 先把名称保存下来 */
                    r = DeleteCity(idx);
                    printf("    删除成功！共删除 1 个城市（%s）和 %d 条线路。\n", name, r);
                } else printf("    已取消删除。\n");
            }
        }
        Pause();
    }
}

/* 3. 线路管理（管理员） */
static void LineMenu(void)
{
    int choice, i, j, cost, r;
    for (;;) {
        SubTitle("线路管理");
        PrintUiLine("  1. 添加线路");
        PrintUiLine("  2. 删除线路");
        PrintUiLine("  3. 修改线路造价");
        PrintUiLine("  0. 返回主菜单");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-3）：", 0, 3);
        if (choice == 0) return;
        if (G.cityNum < 2) { printf("    城市数不足 2 个，请先添加城市。\n"); Pause(); continue; }
        i = ReadCity("    请输入线路一端的城市（编号或名称）：");
        if (i < 0) { printf("    没有找到该城市！\n"); Pause(); continue; }
        j = ReadCity("    请输入线路另一端的城市（编号或名称）：");
        if (j < 0) { printf("    没有找到该城市！\n"); Pause(); continue; }
        if (choice == 1) {
            cost = ReadInt("    请输入线路造价（万元）：", 1, MAXCOST);
            r = AddLine(i, j, cost);
            if (r == OK)
                printf("    添加成功！线路 %s -- %s，造价 %d 万元。\n",
                       G.city[i].name, G.city[j].name, cost);
            else ShowError(r);
        } else if (choice == 2) {
            r = DeleteLine(i, j);
            if (r == OK) printf("    删除成功！线路 %s -- %s 已删除。\n", G.city[i].name, G.city[j].name);
            else ShowError(r);
        } else {
            if (G.arc[i][j] == INF) printf("    这两个城市之间还没有线路，无法修改。\n");
            else {
                printf("    线路 %s -- %s 当前的造价为 %d 万元。\n",
                       G.city[i].name, G.city[j].name, G.arc[i][j]);
                cost = ReadInt("    请输入新的造价（万元）：", 1, MAXCOST);
                r = ModifyLine(i, j, cost);
                if (r == OK)
                    printf("    修改成功！线路 %s -- %s 的造价已改为 %d 万元。\n",
                           G.city[i].name, G.city[j].name, cost);
                else ShowError(r);
            }
        }
        Pause();
    }
}

/* 4. 连通性与路径查询 */
static void PathQuery(void)
{
    int path[MAXV], s, t, n, cost, i, reach;
    SubTitle("连通性与路径查询");
    if (G.cityNum == 0) { printf("    还没有城市，请先添加城市或读取数据。\n"); Pause(); return; }
    printf("    图中共有 %d 个城市、%d 条线路、%d 个连通分量。\n\n", G.cityNum, G.lineNum, CountComponents());
    s = ReadCity("    请输入起点城市（编号或名称）：");
    if (s < 0) { printf("    没有找到起点城市！\n"); Pause(); return; }
    t = ReadCity("    请输入终点城市（编号或名称）：");
    if (t < 0) { printf("    没有找到终点城市！\n"); Pause(); return; }
    if (s == t) printf("    起点和终点是同一个城市，请重新选择。\n");
    else {
        n = ShortestPath(s, t, path, &cost);
        if (n < 0) {
            printf("\n    %s 与 %s 之间不连通，不存在路径。\n", G.city[s].name, G.city[t].name);
            printf("    从 %s 出发能够到达的城市有：", G.city[s].name);
            reach = 0;
            for (i = 0; i < G.cityNum; i++)
                if (i != s && IsConnected(s, i)) { printf("%s  ", G.city[i].name); reach++; }
            if (reach == 0) printf("（无）");
            printf("\n");
        } else {
            printf("\n    %s 与 %s 之间连通。\n", G.city[s].name, G.city[t].name);
            printf("    造价最低的路径为：");
            for (i = 0; i < n; i++) {
                if (i > 0) printf(" -> ");
                printf("%s", G.city[path[i]].name);
            }
            printf("\n");
            printf("    共经过 %d 条线路，路径长度（总造价）为 %d 万元。\n", n - 1, cost);
        }
    }
    Pause();
}

/* 5. 最小生成树（布线方案） */
static void MstMenu(void)
{
    Line tree[MAXV], tree2[MAXV];
    char buf[64];
    int choice, start, n, m, i, j, same, r;
    for (;;) {
        SubTitle("最小生成树（布线方案）");
        PrintUiLine("  1. Prim 算法求最小生成树");
        PrintUiLine("  2. Kruskal 算法求最小生成树");
        PrintUiLine("  3. 两种算法的结果对比");
        PrintUiLine("  0. 返回主菜单");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-3）：", 0, 3);
        if (choice == 0) return;
        if (G.cityNum == 0) { printf("    还没有城市，无法求解，请先添加城市。\n"); Pause(); continue; }
        if (choice == 1) {
            ReadLine("    请输入起始城市（直接回车默认为 1 号城市）：", buf, sizeof(buf));
            start = (buf[0] == '\0') ? 0 : FindCity(buf);
            if (start < 0) { printf("    没有找到该城市！\n"); Pause(); continue; }
            n = Prim(tree, start);
            ShowTree("Prim 算法", tree, n);
            r = SaveResult("Prim 算法", tree, n);
            if (r == OK) printf("    布线方案已写入文件 %s。\n", RESULT_FILE);
            else ShowError(r);
        } else if (choice == 2) {
            n = Kruskal(tree);
            ShowTree("Kruskal 算法", tree, n);
            r = SaveResult("Kruskal 算法", tree, n);
            if (r == OK) printf("    布线方案已写入文件 %s。\n", RESULT_FILE);
            else ShowError(r);
        } else {
            n = Prim(tree, 0);
            m = Kruskal(tree2);
            ShowTree("Prim 算法", tree, n);
            ShowTree("Kruskal 算法", tree2, m);
            printf("\n");
            PrintUiTitle("两种算法对比结论");
            if (SumCost(tree, n) == SumCost(tree2, m))
                printf("    两种算法的总造价相同，都是 %d 万元。\n", SumCost(tree, n));
            else
                printf("    两种算法的总造价不同！\n");
            same = (n == m);                    /* 检查 Prim 选中的每条线路是否也被 Kruskal 选中 */
            for (i = 0; same && i < n; i++) {
                for (j = 0; j < m; j++)
                    if (tree[i].city1 == tree2[j].city1 && tree[i].city2 == tree2[j].city2) break;
                if (j == m) same = 0;
            }
            printf("    两种算法选中的线路%s。\n",
                   same ? "完全相同" : "不完全相同（造价相同的线路可以互相替换，不影响总造价）");
        }
        Pause();
    }
}

/* 6. 数据文件管理 */
static void FileMenu(void)
{
    char fname[64];
    char info[160];
    int choice, r;
    for (;;) {
        SubTitle("数据文件管理");
        sprintf(info, "  当前数据：%d 个城市、%d 条线路 %s", G.cityNum, G.lineNum,
                g_changed ? "（有未保存的修改）" : "");
        PrintUiLine(info);
        PrintUiRule();
        sprintf(info, "  1. 保存数据到文件 %s", DATA_FILE);
        PrintUiLine(info);
        PrintUiLine("  2. 从文件读取数据");
        sprintf(info, "  3. 备份数据到文件 %s", BACKUP_FILE);
        PrintUiLine(info);
        PrintUiLine("  4. 从备份文件恢复数据");
        PrintUiLine("  0. 返回主菜单");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-4）：", 0, 4);
        if (choice == 0) return;
        if (choice == 1) {
            if (G.cityNum == 0) printf("    当前没有数据，无需保存。\n");
            else {
                r = SaveToFile(DATA_FILE);
                if (r == OK)
                    printf("    保存成功！%d 个城市、%d 条线路已写入文件 %s。\n",
                           G.cityNum, G.lineNum, DATA_FILE);
                else ShowError(r);
            }
        } else if (choice == 2) {
            ReadLine("    请输入文件名（直接回车为 " DATA_FILE "）：", fname, sizeof(fname));
            if (fname[0] == '\0') strcpy(fname, DATA_FILE);
            if (g_changed && !Confirm("    当前数据还没有保存，读取后这些修改会丢失，要继续吗？")) { Pause(); continue; }
            r = LoadFromFile(fname);
            if (r == OK) printf("    读取成功！共读入 %d 个城市、%d 条线路。\n", G.cityNum, G.lineNum);
            else if (r == ERR_NOFILE) printf("    文件 %s 不存在！\n", fname);
            else if (r == ERR_FORMAT) printf("    文件 %s 的格式有错误，数据已恢复为读取前的状态。\n", fname);
            else ShowError(r);
        } else if (choice == 3) {
            r = BackupFile();
            if (r == OK) printf("    备份成功！当前数据已写入文件 %s。\n", BACKUP_FILE);
            else if (r == ERR_NODATA) printf("    当前没有数据，无需备份。\n");
            else ShowError(r);
        } else {
            if (g_changed && !Confirm("    当前数据还没有保存，恢复后这些修改会丢失，要继续吗？")) { Pause(); continue; }
            r = LoadFromFile(BACKUP_FILE);
            if (r == OK)
                printf("    恢复成功！已从文件 %s 读入 %d 个城市、%d 条线路。\n",
                       BACKUP_FILE, G.cityNum, G.lineNum);
            else if (r == ERR_NOFILE) printf("    备份文件 %s 不存在，请先备份！\n", BACKUP_FILE);
            else if (r == ERR_FORMAT) printf("    备份文件 %s 的格式有错误，数据已恢复为恢复前的状态。\n", BACKUP_FILE);
            else ShowError(r);
        }
        Pause();
    }
}

/* 7. 修改管理员密码（管理员） */
static void ChangePwd(void)
{
    char old[32], pwd[32], pwd2[32];
    int r;
    SubTitle("修改管理员密码");
    ReadPassword("    请输入原密码：", old, sizeof(old));
    if (!CheckPassword(old)) { printf("    原密码不正确，不能修改！\n"); Pause(); return; }
    ReadPassword("    请输入新密码（6~12 位的字母或数字）：", pwd, sizeof(pwd));
    ReadPassword("    请再输入一次新密码：", pwd2, sizeof(pwd2));
    if (strcmp(pwd, pwd2) != 0) { printf("    两次输入的新密码不一致，修改失败！\n"); Pause(); return; }
    r = ChangePassword(pwd);
    if (r == OK) printf("    密码修改成功！下次登录请使用新密码。\n");
    else ShowError(r);
    Pause();
}

/* 退出系统前询问是否保存修改。返回 1 表示可以退出。 */
static int ExitSystem(void)
{
    int c, r;
    if (g_changed && G.cityNum > 0) {
        printf("\n    数据已修改但还没有保存，要保存后再退出吗？\n");
        c = ReadInt("    1.保存并退出  2.不保存直接退出  3.不退出  请选择：", 1, 3);
        if (c == 3) return 0;
        if (c == 1) {
            r = SaveToFile(DATA_FILE);
            if (r == OK) printf("    数据已保存到文件 %s。\n", DATA_FILE);
            else {
                ShowError(r);
                printf("    保存失败，未退出系统。\n");
                Pause();
                return 0;
            }
        }
    }
    printf("\n    感谢使用，再见！\n");
    return 1;
}

/* ======================= 登录与主菜单 ======================= */

/* 登录：选择身份。管理员需要输入密码，连续 3 次输错则转为普通用户 */
void Login(void)
{
    char pwd[32];
    int i;
    printf("\n");
    PrintUiTitle("用户登录");
    PrintUiLine("  1. 管理员（可以进行城市、线路的增删改）");
    PrintUiLine("  2. 普通用户（只能浏览、查询和求解）");
    PrintUiRule();
    g_admin = 0;
    if (ReadInt("    请选择登录身份（1-2）：", 1, 2) == 2) {
        printf("\n    你已以普通用户身份登录。\n");
        return;
    }
    for (i = 1; i <= 3; i++) {
        ReadPassword("    请输入管理员密码：", pwd, sizeof(pwd));
        if (CheckPassword(pwd)) {
            g_admin = 1;
            printf("\n    密码正确，你已以管理员身份登录。\n");
            return;
        }
        if (i < 3) printf("    密码错误！你还有 %d 次机会。\n", 3 - i);
    }
    printf("    连续 3 次密码错误，已转为普通用户身份。\n");
}

/* 主菜单：根据用户的选择调用相应模块 */
void MainMenu(void)
{
    int choice;
    for (;;) {
        ClearScreen();
        printf("\n");
        PrintUiTitle("通信网络最小造价布线系统");
        PrintStatus();
        PrintUiRule();
        PrintUiLine("  1. 信息浏览与查找");
        PrintUiPair("  2. 城市管理（添加、删除）", "[管理员]");
        PrintUiPair("  3. 线路管理（添加、删除、修改造价）", "[管理员]");
        PrintUiLine("  4. 连通性与路径查询");
        PrintUiLine("  5. 最小生成树（布线方案）");
        PrintUiPair("  6. 数据文件管理（保存、读取、备份）", "[管理员]");
        PrintUiPair("  7. 修改管理员密码", "[管理员]");
        PrintUiLine("  0. 退出系统");
        PrintUiRule();
        choice = ReadInt("    请选择功能编号（0-7）：", 0, 7);
        switch (choice) {
        case 1: BrowseMenu(); break;
        case 2: if (NeedAdmin()) CityMenu(); break;
        case 3: if (NeedAdmin()) LineMenu(); break;
        case 4: PathQuery(); break;
        case 5: MstMenu(); break;
        case 6: if (NeedAdmin()) FileMenu(); break;
        case 7: if (NeedAdmin()) ChangePwd(); break;
        default: if (ExitSystem()) return;
        }
    }
}
