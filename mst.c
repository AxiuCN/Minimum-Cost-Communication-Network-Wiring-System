/************************************************************
 *  文件名：mst.c
 *  功  能：线路排序与最小生成树。
 *          包括快速排序、并查集、Prim 算法和 Kruskal 算法，
 *          以及布线方案的显示和保存。
 ************************************************************/
#include "net.h"

/* ======================= 快速排序 ======================= */

/* 比较依据：线路 x 是否应排在线路 y 之前。
   造价小的排前面；造价相同时按两端城市的下标从小到大排，保证结果稳定。 */
static int Before(const Line *x, const Line *y)
{
    if (x->cost != y->cost) return x->cost < y->cost;
    if (x->city1 != y->city1) return x->city1 < y->city1;
    return x->city2 < y->city2;
}

/* 对线路数组 a[low..high] 按造价从小到大做快速排序 */
void QuickSortLine(Line a[], int low, int high)
{
    int i, j;
    Line pivot;
    if (low >= high) return;
    i = low;
    j = high;
    pivot = a[low];                            /* 取第一个元素作为基准 */
    while (i < j) {
        while (i < j && !Before(&a[j], &pivot)) j--;   /* 从右向左找第一个比基准小的元素 */
        if (i < j) a[i++] = a[j];
        while (i < j && !Before(&pivot, &a[i])) i++;   /* 从左向右找第一个比基准大的元素 */
        if (i < j) a[j--] = a[i];
    }
    a[i] = pivot;                              /* 基准归位 */
    QuickSortLine(a, low, i - 1);              /* 递归排序左半部分 */
    QuickSortLine(a, i + 1, high);             /* 递归排序右半部分 */
}

/* ======================= Prim 算法 ======================= */

/* Prim 算法：从顶点 start 出发构造最小生成树；若图不连通，则逐个分量继续，
   得到最小生成森林，选中的线路依次存入 tree[]。
   返回选中的线路数：连通时为城市数减 1；不连通时为城市数减连通分量数。 */
int Prim(Line tree[], int start)
{
    int lowcost[MAXV];    /* lowcost[i]：候选顶点 i 到当前生成树的最短线路造价 */
    int closest[MAXV];    /* closest[i]：上述最短线路在已选集合中的那一端 */
    int used[MAXV];       /* used[i] 为 1 表示顶点 i 已并入某个连通分量 */
    int i, j, k, min, n = 0, usedCount = 0;
    int a, b, t;

    if (G.cityNum <= 0 || start < 0 || start >= G.cityNum) return 0;
    for (i = 0; i < G.cityNum; i++) {
        lowcost[i] = INF;
        closest[i] = -1;
        used[i] = 0;
    }

    k = start;                                   /* 第一个分量的根 */
    while (usedCount < G.cityNum) {
        used[k] = 1;
        usedCount++;
        for (j = 0; j < G.cityNum; j++)          /* 从新根开始初始化候选线路 */
            if (!used[j]) {
                lowcost[j] = G.arc[k][j];
                closest[j] = k;
            }
        for (;;) {                               /* 扩展当前连通分量 */
            min = INF;
            k = -1;
            for (j = 0; j < G.cityNum; j++)      /* 找未选顶点中 lowcost 最小者 */
                if (!used[j] && lowcost[j] < min) {
                    min = lowcost[j];
                    k = j;
                }
            if (k == -1) break;                  /* 当前分量不能继续扩展 */
            a = closest[k];
            b = k;
            if (a > b) { t = a; a = b; b = t; }  /* 保持 city1 < city2，便于比较 */
            tree[n].city1 = a;
            tree[n].city2 = b;
            tree[n].cost = lowcost[k];
            n++;
            used[k] = 1;
            usedCount++;
            for (j = 0; j < G.cityNum; j++)      /* 用 k 更新其余顶点的 lowcost */
                if (!used[j] && G.arc[k][j] < lowcost[j]) {
                    lowcost[j] = G.arc[k][j];
                    closest[j] = k;
                }
        }
        if (usedCount == G.cityNum) break;
        for (k = 0; k < G.cityNum; k++)          /* 剩余顶点中任取一个作新根 */
            if (!used[k]) break;
    }
    return n;
}

/* ======================= Kruskal 算法 ======================= */

static int Parent[MAXV];    /* 并查集：Parent[i] 为结点 i 的父结点下标 */

/* 查找结点 x 所在集合的根结点，沿途把经过的结点直接接到根上（路径压缩） */
static int FindRoot(int x)
{
    if (Parent[x] == x) return x;
    Parent[x] = FindRoot(Parent[x]);
    return Parent[x];
}

/* Kruskal 算法：把线路按造价从小到大排序后逐条考察，不构成回路就选中。
   选中的线路依次存入 tree[]，返回选中的线路数。 */
int Kruskal(Line tree[])
{
    Line a[MAXE];
    int i, n = 0, r1, r2;

    for (i = 0; i < G.lineNum; i++) a[i] = G.line[i];   /* 复制一份线路，排序不影响原数据 */
    QuickSortLine(a, 0, G.lineNum - 1);
    for (i = 0; i < G.cityNum; i++) Parent[i] = i;       /* 每个城市自成一个集合 */

    for (i = 0; i < G.lineNum; i++) {
        r1 = FindRoot(a[i].city1);
        r2 = FindRoot(a[i].city2);
        if (r1 == r2) continue;                          /* 两端已连通，选中会形成回路，舍弃 */
        tree[n].city1 = a[i].city1;                      /* 否则选中该线路 */
        tree[n].city2 = a[i].city2;
        tree[n].cost = a[i].cost;
        n++;
        Parent[r1] = r2;                                 /* 合并两个集合 */
        if (n == G.cityNum - 1) break;                   /* 已选中 n-1 条线路，提前结束 */
    }
    return n;
}

/* ======================= 结果的显示与保存 ======================= */

/* 求一组线路的总造价 */
int SumCost(const Line a[], int n)
{
    int i, sum = 0;
    for (i = 0; i < n; i++) sum += a[i].cost;
    return sum;
}

/* 输出由 algo 算法求得的布线方案，并给出图是否连通的结论 */
void ShowTree(const char *algo, const Line tree[], int n)
{
    char title[80];

    sprintf(title, "%s求得的布线方案", algo);
    printf("\n");
    PrintUiTitle(title);
    if (n == 0) printf("    没有选中任何线路。\n");
    else ShowLines(tree, n);
    if (G.cityNum == 0)
        printf("    结论：图中没有城市，无法求解。\n");
    else if (n == G.cityNum - 1)
        printf("    结论：共选中 %d 条线路，%d 个城市全部连通，总造价最低。\n", n, G.cityNum);
    else
        printf("    结论：图不连通！%d 个城市分成了 %d 个连通分量，以上只是各连通分量\n"
               "    内的最小生成森林，不能把全部城市连通。\n", G.cityNum, G.cityNum - n);
}

/* 把布线方案写入结果文件 RESULT_FILE。先写 RESULT_FILE.tmp，检查写入、
   刷新、关闭后再替换正式文件。成功返回 OK，写入失败返回 ERR_WRITE。 */
int SaveResult(const char *algo, const Line tree[], int n)
{
    char tmp[64];
    FILE *fp;
    int i, ok = 1;

    strcpy(tmp, RESULT_FILE);
    strcat(tmp, ".tmp");
    fp = fopen(tmp, "w");
    if (fp == NULL) return ERR_WRITE;
    if (fprintf(fp, "# 布线结果文件（由通信网络最小造价布线系统生成）\n") < 0) ok = 0;
    if (ok && fprintf(fp, "算法：%s\n", algo) < 0) ok = 0;
    if (ok && fprintf(fp, "城市数：%d  线路数：%d\n",
                      G.cityNum, G.lineNum) < 0) ok = 0;
    if (ok && fprintf(fp, "A %d\n", n) < 0) ok = 0;       /* A 行：选中的线路数 */
    for (i = 0; ok && i < n; i++)
        if (fprintf(fp, "%s %s %d\n", G.city[tree[i].city1].name,
                    G.city[tree[i].city2].name, tree[i].cost) < 0) ok = 0;
    if (ok && fprintf(fp, "总造价：%d 万元\n", SumCost(tree, n)) < 0) ok = 0;
    if (ok) {
        if (G.cityNum > 0 && n == G.cityNum - 1) {
            if (fprintf(fp, "结论：最小生成树，所有城市连通。\n") < 0) ok = 0;
        } else {
            if (fprintf(fp, "结论：图不连通，只是最小生成森林。\n") < 0) ok = 0;
        }
    }
    if (fflush(fp) != 0) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp);
        return ERR_WRITE;
    }
    return CommitTempFile(tmp, RESULT_FILE);
}
