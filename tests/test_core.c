/*
 * 核心回归测试：Prim/Kruskal 最小生成森林、随机图与数据结构不变量。
 * 由 tests/run_tests.py 编译并运行（MSVC）。
 */
#include "net.h"

static int g_checks = 0;
static int g_fail = 0;

static void Check(int cond, const char *name)
{
    g_checks++;
    if (!cond) {
        g_fail++;
        printf("FAIL: %s\n", name);
    }
}

static int SameEdges(const Line a[], int na, const Line b[], int nb)
{
    int used[MAXV] = { 0 };
    int i, j;
    if (na != nb) return 0;
    for (i = 0; i < na; i++) {
        int found = 0;
        for (j = 0; j < nb; j++) {
            if (!used[j] && a[i].city1 == b[j].city1 &&
                a[i].city2 == b[j].city2 && a[i].cost == b[j].cost) {
                used[j] = 1;
                found = 1;
                break;
            }
        }
        if (!found) return 0;
    }
    return 1;
}

static int ValidForest(const Line tree[], int n)
{
    int parent[MAXV];
    int i, ra, rb;
    if (G.cityNum <= 0 || n < 0 || n >= G.cityNum) return 0;
    for (i = 0; i < G.cityNum; i++) parent[i] = i;
    for (i = 0; i < n; i++) {
        int a = tree[i].city1;
        int b = tree[i].city2;
        if (a < 0 || a >= G.cityNum || b < 0 || b >= G.cityNum || a >= b)
            return 0;
        if (G.arc[a][b] == INF || G.arc[a][b] != tree[i].cost)
            return 0;
        ra = a;
        while (parent[ra] != ra) ra = parent[ra];
        rb = b;
        while (parent[rb] != rb) rb = parent[rb];
        if (ra == rb) return 0;
        parent[ra] = rb;
    }
    return 1;
}

static void AddNamedCities(int n)
{
    char name[16];
    int i;
    for (i = 0; i < n; i++) {
        sprintf(name, "V%d", i + 1);
        AddCity(name);
    }
}

static void TestSample(void)
{
    Line tp[MAXV], tk[MAXV];
    int i, nP, nK;
    CreateSample();
    Check(G.cityNum == 9 && G.lineNum == 13, "sample city/line counts");
    Check(g_changed == 0, "CreateSample clears g_changed");
    for (i = 0; i < G.cityNum; i++) {
        nP = Prim(tp, i);
        Check(nP == 8 && SumCost(tp, nP) == 850, "sample Prim total cost/n for every start");
        Check(ValidForest(tp, nP), "sample Prim tree is a valid forest");
    }
    nK = Kruskal(tk);
    Check(nK == 8 && SumCost(tk, nK) == 850, "sample Kruskal total cost/n");
    Check(ValidForest(tk, nK), "sample Kruskal tree is a valid forest");
    nP = Prim(tp, 0);
    Check(SameEdges(tp, nP, tk, nK), "sample Prim(0) edge set equals Kruskal");
}

static void TestDisconnected(void)
{
    Line tp[MAXV], tk[MAXV];
    int i, nP, nK, costP, costK;
    InitGraph();
    AddNamedCities(7);
    AddLine(0, 1, 1);
    AddLine(1, 2, 2);
    AddLine(0, 2, 3);
    AddLine(3, 4, 4);
    AddLine(4, 5, 5);
    AddLine(3, 5, 6);
    Check(CountComponents() == 3, "disconnected graph has 3 components");
    nK = Kruskal(tk);
    costK = SumCost(tk, nK);
    Check(nK == 4 && costK == 12, "disconnected Kruskal forest cost/n");
    Check(ValidForest(tk, nK), "disconnected Kruskal forest valid");
    for (i = 0; i < G.cityNum; i++) {
        nP = Prim(tp, i);
        costP = SumCost(tp, nP);
        Check(nP == 4 && costP == 12, "disconnected Prim cost/n for every start");
        Check(ValidForest(tp, nP), "disconnected Prim forest valid");
        Check(G.cityNum - nP == CountComponents(), "disconnected Prim V-n == components");
        Check(SameEdges(tp, nP, tk, nK), "disconnected Prim edge set equals Kruskal");
    }
    printf("--- ShowTree on disconnected forest ---\n");
    ShowTree("Prim test", tp, nP);
    printf("--- end ShowTree ---\n");
}

static void TestNoEdges(void)
{
    Line tp[MAXV], tk[MAXV];
    int nP, nK;
    InitGraph();
    AddNamedCities(4);
    nP = Prim(tp, 2);
    nK = Kruskal(tk);
    Check(nP == 0 && nK == 0, "no-edge forest has 0 edges");
    Check(CountComponents() == 4, "no-edge graph has 4 components");
    Check(G.cityNum - nP == 4, "no-edge Prim V-n == components");
    printf("--- ShowTree on isolated vertices ---\n");
    ShowTree("Prim test", tp, nP);
    printf("--- end ShowTree ---\n");
}

static void TestTwoAndOrientation(void)
{
    Line tp[MAXV], tk[MAXV];
    int nP, nK;
    InitGraph();
    AddNamedCities(2);
    AddLine(0, 1, 7);
    nP = Prim(tp, 1);
    nK = Kruskal(tk);
    Check(nP == 1 && tp[0].city1 == 0 && tp[0].city2 == 1 && tp[0].cost == 7,
          "two-vertex Prim normalized edge");
    Check(SameEdges(tp, nP, tk, nK), "two-vertex Prim equals Kruskal");

    InitGraph();
    AddNamedCities(3);
    AddLine(0, 2, 1);
    AddLine(1, 2, 2);
    nP = Prim(tp, 0);
    nK = Kruskal(tk);
    Check(nP == 2 && SumCost(tp, nP) == 3, "orientation graph Prim cost/n");
    Check(tp[0].city1 < tp[0].city2 && tp[1].city1 < tp[1].city2,
          "Prim keeps city1 < city2 when closest > k");
    Check(SameEdges(tp, nP, tk, nK), "orientation graph Prim equals Kruskal");
}

static unsigned long g_seed = 20261229UL;

static unsigned int NextRand(void)
{
    g_seed = g_seed * 1664525UL + 1013904223UL;
    return (unsigned int)(g_seed >> 16);
}

static void TestRandomGraphs(void)
{
    int tc, connected = 0, disconnected = 0;
    for (tc = 0; tc < 300; tc++) {
        Line tp[MAXV], tk[MAXV];
        int n = 2 + (int)(NextRand() % 11);
        int start;
        int density = 15 + (int)(NextRand() % 70);
        int i, j, nP, nK, c;
        InitGraph();
        AddNamedCities(n);
        for (i = 0; i < n; i++)
            for (j = i + 1; j < n; j++)
                if ((int)(NextRand() % 100) < density)
                    AddLine(i, j, 1 + (int)(NextRand() % 100));
        start = (int)(NextRand() % (unsigned int)n);
        c = CountComponents();
        if (c == 1) connected++; else disconnected++;
        nP = Prim(tp, start);
        nK = Kruskal(tk);
        Check(nP == nK, "random: Prim/Kruskal edge count");
        Check(nP == G.cityNum - c, "random: Prim V-n == components");
        Check(SumCost(tp, nP) == SumCost(tk, nK), "random: Prim/Kruskal total cost");
        Check(ValidForest(tp, nP), "random: Prim forest valid");
        Check(ValidForest(tk, nK), "random: Kruskal forest valid");
        if (g_fail) {
            printf("first failing random case=%d n=%d start=%d density=%d\n",
                   tc, n, start, density);
            return;
        }
    }
    printf("RANDOM_CASES=300 CONNECTED=%d DISCONNECTED=%d\n", connected, disconnected);
}

int main(void)
{
    TestSample();
    TestDisconnected();
    TestNoEdges();
    TestTwoAndOrientation();
    TestRandomGraphs();
    printf("CHECKS=%d FAILURES=%d\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
