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

/* Prim 算法：从顶点 start 出发构造最小生成树，选中的线路依次存入 tree[]。
   返回选中的线路数。若返回值等于城市数减 1，说明图连通，得到的是最小生成树；
   否则说明图不连通，得到的只是最小生成森林。 */
int Prim(Line tree[], int start)
{
    int lowcost[MAXV];    /* lowcost[i]：候选顶点 i 到集合 U 的最短线路造价 */
    int closest[MAXV];    /* closest[i]：上述最短线路在 U 中的那一端 */
    int used[MAXV];       /* used[i] 为 1 表示顶点 i 已并入 U */
    int i, j, k, min, n = 0, left;

    for (i = 0; i < G.cityNum; i++) {          /* 初始化：U 中只有 start */
        lowcost[i] = G.arc[start][i];
        closest[i] = start;
        used[i] = 0;
    }
    used[start] = 1;

    while (left > 0) {                           /* 还有 left 个顶点没有并入 U */
        min = INF;
        k = -1;
        for (j = 0; j < G.cityNum; j++)          /* 在 U 之外找 lowcost 最小的顶点 k */
            if (!used[j] && lowcost[j] < min) { min = lowcost[j]; k = j; }
        if (k == -1) {                           /* 剩余顶点与 U 之间都没有线路：图不连通 */
            for (k = 0; k < G.cityNum; k++)      /* 从剩余顶点中任取一个，另起一个连通分量 */
                if (!used[k]) break;
            used[k] = 1;
            left--;
            continue;
        }
        tree[n].city1 = closest[k];              /* 选中线路 (closest[k], k) */
        tree[n].city2 = k;
        tree[n].cost = lowcost[k];
        n++;
        used[k] = 1;                             /* 把 k 并入 U */
        left--;
        for (j = 0; j < G.cityNum; j++)          /* 用 k 更新其余顶点的 lowcost */
            if (!used[j] && G.arc[k][j] < lowcost[j]) {
                lowcost[j] = G.arc[k][j];
                closest[j] = k;
            }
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
    printf("\n ********** %s求得的布线方案 **********\n", algo);
    if (n == 0) printf("  没有选中任何线路。\n");
    else ShowLines(tree, n);
    if (G.cityNum == 0)
        printf("  结论：图中没有城市，无法求解。\n");
    else if (n == G.cityNum - 1)
        printf("  结论：共选中 %d 条线路，%d 个城市全部连通，总造价最低。\n", n, G.cityNum);
    else
        printf("  结论：图不连通！%d 个城市分成了 %d 个连通分量，以上只是各连通分量\n"
               "        内的最小生成森林，不能把全部城市连通。\n", G.cityNum, G.cityNum - n);
}

/* 把布线方案写入结果文件 RESULT_FILE，成功返回 OK */
int SaveResult(const char *algo, const Line tree[], int n)
{
    FILE *fp;
    int i;
    fp = fopen(RESULT_FILE, "w");
    if (fp == NULL) return ERR_NOFILE;
    fprintf(fp, "# 布线结果文件（由通信网络最小造价布线系统生成）\n");
    fprintf(fp, "算法：%s\n", algo);
    fprintf(fp, "城市数：%d  线路数：%d\n", G.cityNum, G.lineNum);
    fprintf(fp, "A %d\n", n);                             /* A 行：选中的线路数 */
    for (i = 0; i < n; i++)
        fprintf(fp, "%s %s %d\n", G.city[tree[i].city1].name,
                G.city[tree[i].city2].name, tree[i].cost);
    fprintf(fp, "总造价：%d 万元\n", SumCost(tree, n));
    if (G.cityNum > 0 && n == G.cityNum - 1)
        fprintf(fp, "结论：最小生成树，所有城市连通。\n");
    else
        fprintf(fp, "结论：图不连通，只是最小生成森林。\n");
    fclose(fp);
    return OK;
}
