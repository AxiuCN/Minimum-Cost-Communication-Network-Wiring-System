/************************************************************
 *  文件名：path.c
 *  功  能：图的连通性与路径查询。
 *          用深度优先搜索判断两个城市是否连通、求连通分量个数，
 *          用 Dijkstra 算法求两个城市之间造价最低的路径。
 ************************************************************/
#include "net.h"

/* 从顶点 u 出发做深度优先搜索，访问到的顶点在 visited[] 中标记为 1 */
static void DFS(int u, int visited[])
{
    int v;
    visited[u] = 1;                               /* 访问 u */
    for (v = 0; v < G.cityNum; v++)               /* 依次考察 u 的每一个邻接点 */
        if (G.arc[u][v] != INF && !visited[v]) DFS(v, visited);
}

/* 判断城市 i 与城市 j 之间是否连通：从 i 出发搜索一遍，看 j 是否被访问到 */
int IsConnected(int i, int j)
{
    int visited[MAXV];
    memset(visited, 0, sizeof(visited));
    DFS(i, visited);
    return visited[j];
}

/* 求图中共有多少个连通分量：每从一个没被访问过的顶点搜索一次，分量数加 1 */
int CountComponents(void)
{
    int visited[MAXV], i, count = 0;
    memset(visited, 0, sizeof(visited));
    for (i = 0; i < G.cityNum; i++)
        if (!visited[i]) {
            DFS(i, visited);
            count++;
        }
    return count;
}

/* Dijkstra 算法：求从城市 s 到城市 t 造价最低的路径。
   path[] 返回路径经过的城市下标序列，*cost 返回路径的总造价。
   返回值是路径经过的城市数；s 与 t 不连通时返回 -1。 */
int ShortestPath(int s, int t, int path[], int *cost)
{
    int dist[MAXV];     /* dist[i]：目前找到的从 s 到 i 的最低造价 */
    int prev[MAXV];     /* prev[i]：上述路径上 i 的前一个城市 */
    int done[MAXV];     /* done[i] 为 1 表示到 i 的最低造价已经最终确定 */
    int order[MAXV];    /* 用来把路径倒过来 */
    int i, j, k, min, n;

    for (i = 0; i < G.cityNum; i++) {             /* 初始化 */
        dist[i] = G.arc[s][i];
        prev[i] = s;
        done[i] = 0;
    }
    dist[s] = 0;
    done[s] = 1;

    for (;;) {
        min = INF;
        k = -1;
        for (j = 0; j < G.cityNum; j++)           /* 在未确定的顶点中找 dist 最小的 k */
            if (!done[j] && dist[j] < min) { min = dist[j]; k = j; }
        if (k == -1) break;                       /* 剩余顶点都不可达，结束 */
        done[k] = 1;                              /* k 的最低造价最终确定 */
        for (j = 0; j < G.cityNum; j++)           /* 用 k 松弛它的邻接点 */
            if (!done[j] && G.arc[k][j] != INF && dist[k] + G.arc[k][j] < dist[j]) {
                dist[j] = dist[k] + G.arc[k][j];
                prev[j] = k;
            }
    }

    if (dist[t] == INF) return -1;                /* 不连通 */

    n = 0;                                        /* 从 t 沿前驱回溯到 s */
    for (k = t; ; k = prev[k]) {
        order[n++] = k;
        if (k == s) break;
    }
    for (i = 0; i < n; i++) path[i] = order[n - 1 - i];   /* 倒序后即为正向路径 */
    *cost = dist[t];
    return n;
}
