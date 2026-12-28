/*
 * 接口级回归测试：输入边界、Dijkstra、密码文件、数据文件与 ReadLine。
 * 用法：test_review.exe misc | password | files；由 tests/run_tests.py 调用。
 */
#include "net.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <string.h>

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

static int FileExists(const char *name)
{
    return GetFileAttributesA(name) != INVALID_FILE_ATTRIBUTES;
}

static void WriteText(const char *name, const char *text)
{
    FILE *fp = fopen(name, "wb");
    if (fp == NULL) {
        Check(0, "open test input file");
        return;
    }
    fwrite(text, 1, strlen(text), fp);
    fclose(fp);
}

static int FileEquals(const char *name, const char *text)
{
    char buf[4096];
    size_t n;
    FILE *fp = fopen(name, "rb");
    if (fp == NULL) return 0;
    n = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    return n == strlen(text) && memcmp(buf, text, n) == 0;
}

static int MatrixConsistent(void)
{
    int i, j, count = 0;
    for (i = 0; i < MAXV; i++) {
        if (G.arc[i][i] != INF) return 0;
        for (j = i + 1; j < MAXV; j++) {
            if (G.arc[i][j] != G.arc[j][i]) return 0;
            if (i < G.cityNum && j < G.cityNum && G.arc[i][j] != INF) count++;
        }
    }
    if (count != G.lineNum) return 0;
    for (i = 0; i < G.lineNum; i++) {
        int a = G.line[i].city1;
        int b = G.line[i].city2;
        if (a < 0 || a >= G.cityNum || b < 0 || b >= G.cityNum || a >= b)
            return 0;
        if (G.arc[a][b] == INF || G.arc[a][b] != G.line[i].cost)
            return 0;
    }
    return 1;
}

static void AddNamedCities(int n)
{
    char name[16];
    int i;
    for (i = 0; i < n; i++) {
        sprintf(name, "V%d", i + 1);
        if (AddCity(name) != OK) Check(0, "setup AddCity");
    }
}

static void TestWhitespaceAndBounds(void)
{
    char name[8] = "A B";
    const unsigned char ws[] = { ' ', '\t', '\n', '\r', '\v', '\f' };
    char s15[16], s16[17];
    int i, added;

    InitGraph();
    Check(CheckName("") == ERR_EMPTY, "empty city name rejected");
    Check(CheckName("福州") == OK, "Chinese city name accepted");
    Check(CheckName("123") == ERR_NUM, "pure numeric city name rejected");
    for (i = 0; i < (int)sizeof(ws); i++) {
        name[1] = (char)ws[i];
        Check(CheckName(name) == ERR_SPACE, "all whitespace rejected in city name");
    }
    Check(AddCity("A\tB") == ERR_SPACE && G.cityNum == 0, "AddCity rejects tab name");
    Check(AddCity("A") == OK && AddCity("A") == ERR_DUP, "duplicate city rejected");
    memset(s15, 'x', 15); s15[15] = '\0';
    memset(s16, 'x', 16); s16[16] = '\0';
    Check(CheckName(s15) == OK, "15-byte city name accepted");
    Check(CheckName(s16) == ERR_LONG, "16-byte city name rejected");

    InitGraph();
    for (i = 0; i < MAXV; i++) {
        sprintf(name, "C%d", i + 1);
        if (AddCity(name) != OK) Check(0, "setup 20 cities");
    }
    Check(G.cityNum == MAXV && AddCity("C21") == ERR_FULL, "city limit 20 enforced");

    InitGraph();
    AddCity("A"); AddCity("B"); AddCity("C");
    Check(AddLine(0, 0, 1) == ERR_SAME, "AddLine rejects self loop");
    Check(AddLine(0, 1, 0) == ERR_COST, "AddLine rejects zero cost");
    Check(AddLine(0, 1, MAXCOST + 1) == ERR_COST, "AddLine rejects high cost");
    Check(AddLine(0, 1, MAXCOST) == OK, "AddLine accepts max cost");
    Check(AddLine(1, 0, 5) == ERR_EXIST, "AddLine rejects duplicate undirected line");
    Check(ModifyLine(0, 1, 0) == ERR_COST, "ModifyLine rejects zero cost");
    Check(ModifyLine(0, 1, MAXCOST + 1) == ERR_COST, "ModifyLine rejects high cost");
    Check(ModifyLine(0, 1, 25) == OK && G.arc[0][1] == 25 && G.arc[1][0] == 25,
          "ModifyLine syncs matrix");
    Check(ModifyLine(0, 2, 5) == ERR_NOLINE, "ModifyLine rejects missing line");
    Check(DeleteLine(0, 2) == ERR_NOLINE, "DeleteLine rejects missing line");
    Check(DeleteLine(0, 1) == OK && G.lineNum == 0 && G.arc[0][1] == INF,
          "DeleteLine clears matrix and edge array");
    Check(DeleteLine(0, 1) == ERR_NOLINE, "DeleteLine second call fails");

    InitGraph();
    AddNamedCities(MAXV);
    added = 0;
    for (i = 0; i < MAXV && added <= MAXE; i++) {
        int j;
        for (j = i + 1; j < MAXV && added <= MAXE; j++) {
            int r = AddLine(i, j, 1);
            if (added < MAXE) {
                if (r != OK) Check(0, "setup 100 lines");
                added++;
            } else {
                Check(r == ERR_FULL && G.lineNum == MAXE, "line limit 100 enforced");
                added++;
            }
        }
    }
    Check(G.lineNum == MAXE, "100 lines stored");
}

static void TestDeleteCity(void)
{
    int idxs[] = { 0, 1, 4, 8 };
    int k;
    for (k = 0; k < 4; k++) {
        int idx = idxs[k];
        int deg, beforeLines, removed;
        CreateSample();
        deg = Degree(idx);
        beforeLines = G.lineNum;
        removed = DeleteCity(idx);
        Check(removed == deg && G.lineNum == beforeLines - deg,
              "DeleteCity removes all incident lines");
        Check(G.cityNum == 8, "DeleteCity decrements city count");
        Check(MatrixConsistent(), "DeleteCity keeps matrix/line consistency");
    }
    CreateSample();
    while (G.cityNum > 0) {
        int idx = G.cityNum / 2;
        int deg = Degree(idx);
        int removed = DeleteCity(idx);
        Check(removed == deg && MatrixConsistent(), "DeleteCity repeated consistency");
    }
    Check(G.lineNum == 0 && G.cityNum == 0, "DeleteCity all leaves empty graph");
    Check(MatrixConsistent(), "empty graph matrix consistent");
}

static int ValidPath(int s, int t, const int path[], int n, int cost)
{
    int i, total = 0;
    if (n <= 0 || path[0] != s || path[n - 1] != t) return 0;
    for (i = 0; i + 1 < n; i++) {
        int u = path[i], v = path[i + 1];
        if (u < 0 || u >= G.cityNum || v < 0 || v >= G.cityNum) return 0;
        if (G.arc[u][v] == INF) return 0;
        total += G.arc[u][v];
    }
    return total == cost;
}

static void TestDijkstra(void)
{
    int path[MAXV], n, cost;
    InitGraph();
    AddNamedCities(6);
    AddLine(0, 1, 2);
    AddLine(0, 2, 5);
    AddLine(1, 2, 1);
    AddLine(1, 3, 6);
    AddLine(2, 3, 2);
    AddLine(2, 4, 4);
    AddLine(1, 4, 5);

    n = ShortestPath(0, 3, path, &cost);
    Check(n == 4 && cost == 5 && ValidPath(0, 3, path, n, cost),
          "Dijkstra normal path 0-1-2-3 cost 5");
    n = ShortestPath(0, 2, path, &cost);
    Check(n == 3 && cost == 3 && ValidPath(0, 2, path, n, cost),
          "Dijkstra prefers 0-1-2 (3) over direct 0-2 (5)");
    n = ShortestPath(0, 4, path, &cost);
    Check(n > 0 && cost == 7 && ValidPath(0, 4, path, n, cost),
          "Dijkstra returns a valid cost-7 path among equal-cost shortest paths");
    n = ShortestPath(2, 2, path, &cost);
    Check(n == 1 && path[0] == 2 && cost == 0, "Dijkstra same city");
    n = ShortestPath(0, 5, path, &cost);
    Check(n == -1, "Dijkstra unreachable returns -1");
    Check(IsConnected(0, 3) == 1 && IsConnected(0, 5) == 0,
          "DFS connected/disconnected");
    Check(CountComponents() == 2, "DFS component count");
}

static void TestPassword(void)
{
    Check(!FileExists("admin.pwd"), "password: no file initially");
    Check(CheckPassword("123456") == 1, "password: missing file initializes default");
    Check(FileExists("admin.pwd"), "password: default file created");
    Check(CheckPassword("wrong") == 0, "password: wrong rejected");
    Check(ChangePassword("bad") == ERR_PWD, "password: too short rejected");
    Check(ChangePassword("Abc 123") == ERR_PWD, "password: invalid char rejected");
    Check(ChangePassword("AbcZ12") == OK, "password: change incl Z succeeds");
    Check(CheckPassword("AbcZ12") == 1, "password: password incl Z works");
    Check(CheckPassword("123456") == 0, "password: old password rejected");

    WriteText("admin.pwd", "6B68696E6F6C\n");
    Check(CheckPassword("123456") == 1, "password: known valid hex accepted");
    WriteText("admin.pwd", "6B68696E6F6C junk\n");
    Check(CheckPassword("123456") == 0, "password: trailing junk rejected");
    WriteText("admin.pwd", "");
    Check(CheckPassword("123456") == 0, "password: empty file rejected");
    WriteText("admin.pwd", "123\n");
    Check(CheckPassword("123456") == 0, "password: odd hex rejected");
    WriteText("admin.pwd", "0Z\n");
    Check(CheckPassword("123456") == 0, "password: invalid hex char rejected");
    WriteText("admin.pwd", "00\n");
    Check(CheckPassword("Z") == 0, "password: decoded too-short password rejected");
    WriteText("admin.pwd", "ZZZZ\n");
    Check(CheckPassword("123456") == 0 && CheckPassword("AbcZ12") == 0,
          "password: corrupt file does not fall back to default");
    Check(FileEquals("admin.pwd", "ZZZZ\n"), "password: corrupt file not rewritten");
    WriteText("admin.pwd", "6B68696E6F6C\n");
    Check(CheckPassword("123456") == 1, "password: valid hex still accepted after corrupt cases");

    Check(remove("admin.pwd") == 0, "password: remove test file");
    Check(CreateDirectoryA("admin.pwd", NULL) != 0, "password: make directory in place of file");
    Check(CheckPassword("123456") == 0, "password: unreadable directory path rejected");
    Check((GetFileAttributesA("admin.pwd") & FILE_ATTRIBUTE_DIRECTORY) != 0,
          "password: blocked path still a directory");
    Check(ChangePassword("Abc123") == ERR_WRITE, "password: failed save returns ERR_WRITE");
    Check(!FileExists("admin.pwd.tmp"), "password: no temp file left after failure");
    Check((GetFileAttributesA("admin.pwd") & FILE_ATTRIBUTE_DIRECTORY) != 0,
          "password: failed save does not replace blocked path");
    RemoveDirectoryA("admin.pwd");
}

static void SetBaseline(void)
{
    CreateSample();
    AddCity("TMP");
    g_changed = 1;
}

static void ExpectFormatReject(const char *text, const char *label)
{
    Graph before = G;
    int changed = g_changed;
    WriteText("badcase.txt", text);
    Check(LoadFromFile("badcase.txt") == ERR_FORMAT, label);
    Check(memcmp(&G, &before, sizeof(G)) == 0 && g_changed == changed,
          "format reject keeps graph and g_changed unchanged");
}

static void TestFiles(void)
{
    int r, n, i;
    Line tree[MAXV];
    char line[512];
    char text[1024];
    HANDLE h;

    SetBaseline();
    {
        Graph before = G;
        int changed = g_changed;
        Check(LoadFromFile("no_such_file_12345.txt") == ERR_NOFILE,
              "missing file returns ERR_NOFILE");
        Check(memcmp(&G, &before, sizeof(G)) == 0 && g_changed == changed,
              "missing file leaves graph unchanged");
    }
    ExpectFormatReject("C 3 extra\n1 A\n2 B\n3 C\nL 0\n", "extra token in C line");
    ExpectFormatReject("C 2\n1 A extra\n2 B\nL 0\n", "extra field in city line");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 1 extra\n1 2 3\n", "extra token in L line");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 1\n1 2 3 junk\n", "extra field in line record");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 1\n1 2 3\n1 2 4\n", "extra record after expected lines");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 1\n1 2 3x\n", "numeric trailing garbage");
    ExpectFormatReject("C two\n1 A\n2 B\nL 0\n", "non-numeric C count");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 1\n1 2\n", "line record missing cost");
    ExpectFormatReject("C 2\n1 A\tB\n2 C\nL 0\n", "city name containing tab in file");
    ExpectFormatReject("C 2\n1 A\n2 B\nL 0\n \n", "whitespace-only trailing line rejected");

    strcpy(line, "1 2 3");
    for (i = (int)strlen(line); i < 127; i++) line[i] = ' ';
    line[127] = '\0';
    sprintf(text, "C 2\n1 A\n2 B\nL 1\n%s#junk\n", line);
    ExpectFormatReject(text, "overlong data line whose next fragment starts with # rejected");
    strcpy(line, "#");
    for (i = 1; i < 200; i++) line[i] = 'x';
    line[200] = '\0';
    strcat(line, "\n");
    sprintf(text, "C 2\n1 A\n2 B\nL 0\n%s", line);
    ExpectFormatReject(text, "overlong comment line rejected");

    strcpy(line, "C 2");
    for (i = (int)strlen(line); i < 127; i++) line[i] = ' ';
    line[127] = '\0';
    strcat(line, "\n");
    sprintf(text, "%s1 A\n2 B\nL 0\n", line);
    WriteText("boundary_127.txt", text);
    Check(LoadFromFile("boundary_127.txt") == OK && G.cityNum == 2 && G.lineNum == 0,
          "127-byte line followed by newline accepted");
    strcpy(line, "#");
    for (i = 1; i < 127; i++) line[i] = 'x';
    line[127] = '\0';
    sprintf(text, "C 2\n1 A\n2 B\nL 0\n%s", line);
    WriteText("boundary_eof.txt", text);
    Check(LoadFromFile("boundary_eof.txt") == OK && G.cityNum == 2 && G.lineNum == 0,
          "127-byte comment line ending at EOF accepted");

    WriteText("valid.txt",
              "# header comment\nC 3\n 1 福州 \n\t2\t莆田\t\n3 泉州\n\n"
              "L 2\n1 2 90\n2 3 80\n# tail comment\n\n");
    r = LoadFromFile("valid.txt");
    Check(r == OK && G.cityNum == 3 && G.lineNum == 2 && g_changed == 0,
          "valid file with whitespace/comments accepted");
    Check(strcmp(G.city[0].name, "福州") == 0 && G.arc[0][1] == 90,
          "valid file content loaded");

    CreateSample();
    AddCity("EXTRA");
    Check(SaveToFile("saved.txt") == OK && g_changed == 0,
          "SaveToFile success clears g_changed");
    Check(FileExists("saved.txt") && !FileExists("saved.txt.tmp"),
          "SaveToFile final file present and temp cleaned");
    CreateSample();
    Check(LoadFromFile("saved.txt") == OK && G.cityNum == 10 && G.lineNum == 13,
          "saved file can be loaded back");
    AddCity("SECOND");
    Check(SaveToFile("saved.txt") == OK && g_changed == 0,
          "SaveToFile replaces an existing file");
    Check(!FileExists("saved.txt.tmp"), "replace success cleans temp");
    CreateSample();
    Check(LoadFromFile("saved.txt") == OK && G.cityNum == 11,
          "replacement file has new content and loads back");

    Check(CreateDirectoryA("blocked.txt", NULL) != 0, "make blocking directory");
    {
        Graph before = G;
        int changed = g_changed;
        Check(LoadFromFile("blocked.txt") == ERR_OPEN,
              "directory path returns ERR_OPEN, not ERR_NOFILE");
        Check(memcmp(&G, &before, sizeof(G)) == 0 && g_changed == changed,
              "ERR_OPEN leaves graph unchanged");
    }
    AddCity("EXTRA2");
    Check(SaveToFile("blocked.txt") == ERR_WRITE, "SaveToFile blocked directory returns ERR_WRITE");
    Check(g_changed == 1, "failed save keeps g_changed");
    Check(!FileExists("blocked.txt.tmp"), "failed save cleans temp for blocked directory");
    Check((GetFileAttributesA("blocked.txt") & FILE_ATTRIBUTE_DIRECTORY) != 0,
          "failed save keeps blocking directory");

    WriteText("locked.txt", "OLD DATA\n");
    h = CreateFileA("locked.txt", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(h != INVALID_HANDLE_VALUE, "open locked.txt without sharing");
    Check(SaveToFile("locked.txt") == ERR_WRITE, "SaveToFile locked target returns ERR_WRITE");
    CloseHandle(h);
    Check(FileEquals("locked.txt", "OLD DATA\n"), "failed replace preserves old file bytes");
    Check(!FileExists("locked.txt.tmp"), "failed replace cleans temp");
    Check(g_changed == 1, "failed locked replace keeps g_changed");
    Check(SaveToFile("missing_dir\\save.txt") == ERR_WRITE,
          "cannot create temp file for save returns ERR_WRITE");
    Check(g_changed == 1, "failed temp create keeps g_changed");

    CreateSample();
    n = Prim(tree, 0);
    Check(SaveResult("Prim test", tree, n) == OK, "SaveResult success");
    Check(FileExists("result.txt") && !FileExists("result.txt.tmp"), "SaveResult final present");
    Check(remove("result.txt") == 0, "remove result file for failure test");
    Check(CreateDirectoryA("result.txt", NULL) != 0, "make result.txt directory");
    Check(SaveResult("Prim test", tree, n) == ERR_WRITE, "SaveResult blocked returns ERR_WRITE");
    Check(!FileExists("result.txt.tmp"), "SaveResult failed cleans temp");
    Check((GetFileAttributesA("result.txt") & FILE_ATTRIBUTE_DIRECTORY) != 0,
          "SaveResult failed keeps directory");
}

static void TestReadLine(void)
{
    FILE *fp;
    char buf[16];
    int ok;
    fp = fopen("readline_input.txt", "w");
    if (fp == NULL) { Check(0, "write readline input"); return; }
    fputs("ABCDEFGHIJKLMNO\nABCDEFGHIJKLMNOP\nX\n", fp);
    fclose(fp);
    Check(freopen("readline_input.txt", "r", stdin) != NULL, "redirect stdin");
    ok = ReadLine("", buf, sizeof(buf));
    Check(ok == 1 && strcmp(buf, "ABCDEFGHIJKLMNO") == 0,
          "ReadLine accepts exactly size-1 chars");
    ok = ReadLine("", buf, sizeof(buf));
    Check(ok == 0, "ReadLine rejects size chars as too long");
    ok = ReadLine("", buf, sizeof(buf));
    Check(ok == 1 && strcmp(buf, "X") == 0, "ReadLine recovers after too-long line");
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "misc";
    if (strcmp(mode, "password") == 0) {
        TestPassword();
    } else if (strcmp(mode, "files") == 0) {
        TestFiles();
    } else {
        TestWhitespaceAndBounds();
        TestDeleteCity();
        TestDijkstra();
        TestReadLine();
    }
    printf("MODE=%s CHECKS=%d FAILURES=%d\n", mode, g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
