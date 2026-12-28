/************************************************************
 *  文件名：file.c
 *  功  能：文件操作。
 *          图数据的保存、读取、备份，示例数据的建立，
 *          以及管理员密码文件的管理。
 *
 *  数据文件为文本文件，格式如下（以 # 开头的行是注释）：
 *      C 9                <- C 行：城市数
 *      1 福州             <- 每行一个城市：编号 名称
 *      ...
 *      L 13               <- L 行：线路数
 *      1 2 90             <- 每行一条线路：城市编号 城市编号 造价
 *      ...
 ************************************************************/
#include "net.h"

#define PWD_KEY 0x5A     /* 密码加密用的异或密钥 */

/* 把图 G 的内容写入文件 fname。成功返回 OK，无法建立文件返回 ERR_NOFILE。 */
static int WriteFile(const char *fname)
{
    FILE *fp;
    int i;
    fp = fopen(fname, "w");                      /* 文件不存在时自动创建 */
    if (fp == NULL) return ERR_NOFILE;
    fprintf(fp, "# 通信网络数据文件：C 行为城市数，L 行为线路数\n");
    fprintf(fp, "C %d\n", G.cityNum);
    for (i = 0; i < G.cityNum; i++)
        fprintf(fp, "%d %s\n", i + 1, G.city[i].name);
    fprintf(fp, "L %d\n", G.lineNum);
    for (i = 0; i < G.lineNum; i++)
        fprintf(fp, "%d %d %d\n", G.line[i].city1 + 1, G.line[i].city2 + 1, G.line[i].cost);
    fclose(fp);
    return OK;
}

/* 保存到数据文件 DATA_FILE，并清除"未保存"标志 */
int SaveToFile(const char *fname)
{
    int r = WriteFile(fname);
    if (r == OK) g_changed = 0;
    return r;
}

/* 从文件读取下一行有效内容（跳过空行和注释行），并存入 buf。
   文件结束时返回 NULL。 */
static char *GetLine(FILE *fp, char *buf, int size)
{
    while (fgets(buf, size, fp) != NULL) {
        if (buf[0] == '#' || buf[0] == '\n' || buf[0] == '\r') continue;
        return buf;
    }
    return NULL;
}

/* 读取形如 "C 9"、"L 13" 的统计行，并把数值存入 *value。成功返回 1。 */
static int ReadCount(FILE *fp, const char *tag, int *value)
{
    char buf[128], word[16];
    if (GetLine(fp, buf, sizeof(buf)) == NULL) return 0;
    if (sscanf(buf, "%15s %d", word, value) != 2) return 0;
    return strcmp(word, tag) == 0;
}

/* 从文件 fname 读取图数据。成功返回 OK；
   文件不存在返回 ERR_NOFILE；内容格式错误返回 ERR_FORMAT，
   这时内存中的数据保持为读取前的状态，不会被破坏。 */
int LoadFromFile(const char *fname)
{
    FILE *fp;
    Graph backup;        /* 保存读取前的图，以便读取出错时恢复 */
    char buf[128], name[MAXNAME], extra[8];
    int i, n, m, no, c1, c2, cost, changed, r = ERR_FORMAT;

    fp = fopen(fname, "r");
    if (fp == NULL) return ERR_NOFILE;

    backup = G;
    changed = g_changed;
    InitGraph();
    if (!ReadCount(fp, "C", &n) || n < 0 || n > MAXV) goto fail;
    for (i = 0; i < n; i++) {                    /* 读入 n 个城市 */
        if (GetLine(fp, buf, sizeof(buf)) == NULL) goto fail;
        if (sscanf(buf, "%d %15s %7s", &no, name, extra) != 2 || no != i + 1) goto fail;
        if (AddCity(name) != OK) goto fail;      /* 名称过长、重复或不合法 */
    }
    if (!ReadCount(fp, "L", &m) || m < 0 || m > MAXE) goto fail;
    for (i = 0; i < m; i++) {                    /* 读入 m 条线路 */
        if (GetLine(fp, buf, sizeof(buf)) == NULL) goto fail;
        if (sscanf(buf, "%d %d %d", &c1, &c2, &cost) != 3) goto fail;
        if (c1 < 1 || c1 > n || c2 < 1 || c2 > n) goto fail;   /* 城市编号越界 */
        if (AddLine(c1 - 1, c2 - 1, cost) != OK) goto fail;    /* 线路重复或造价非法 */
    }
    fclose(fp);
    g_changed = 0;
    return OK;

fail:
    fclose(fp);
    G = backup;                                  /* 恢复为读取前的数据 */
    g_changed = changed;
    return r;
}

/* 把当前数据备份到文件 BACKUP_FILE，成功返回 OK */
int BackupFile(void)
{
    if (G.cityNum == 0) return ERR_NODATA;
    return WriteFile(BACKUP_FILE);
}

/* 建立示例数据：福建省 9 个地级市、13 条可选线路，供首次运行时演示 */
void CreateSample(void)
{
    static const char *name[9] = { "福州", "莆田", "泉州", "厦门", "漳州",
                                    "龙岩", "三明", "南平", "宁德" };
    /* 每条线路的两个端点（城市下标）和造价（万元） */
    static const int e[13][3] = {
        {0, 1,  90}, {0, 8, 110}, {0, 7, 160}, {0, 6, 170}, {1, 2, 100},
        {2, 3,  80}, {2, 6, 150}, {3, 4,  60}, {4, 5, 140}, {5, 6, 170},
        {6, 7, 120}, {7, 8, 150}, {1, 3, 160} };
    int i;
    InitGraph();
    for (i = 0; i < 9;  i++) AddCity(name[i]);
    for (i = 0; i < 13; i++) AddLine(e[i][0], e[i][1], e[i][2]);
    g_changed = 0;               /* 示例数据是新装入的，不算未保存的修改 */
}

/* ======================= 管理员密码 ======================= */

/* 密码加密/解密：每个字符与密钥异或一次。加密和解密用的是同一个函数。 */
static void CodePwd(const char *in, char *out)
{
    while (*in != '\0') *out++ = *in++ ^ PWD_KEY;
    *out = '\0';
}

/* 把密码加密后以十六进制形式写入密码文件。成功返回 1。 */
static int SavePwd(const char *pwd)
{
    FILE *fp;
    char code[32];
    int i;
    CodePwd(pwd, code);
    fp = fopen(PWD_FILE, "w");
    if (fp == NULL) return 0;
    for (i = 0; code[i] != '\0'; i++)
        fprintf(fp, "%02X", (unsigned char)code[i]);
    fprintf(fp, "\n");
    fclose(fp);
    return 1;
}

/* 从密码文件读出密码存入 pwd。文件不存在时建立默认密码；
   文件内容损坏时返回 0。 */
static int LoadPwd(char *pwd)
{
    FILE *fp;
    char buf[64], code[32];
    int i, len;
    unsigned int v;      /* sscanf 的 %x 要求用 unsigned int 接收 */
    fp = fopen(PWD_FILE, "r");
    if (fp == NULL) {                            /* 第一次运行：建立默认密码 */
        strcpy(pwd, DEFAULT_PWD);
        return SavePwd(DEFAULT_PWD);
    }
    if (fscanf(fp, "%63s", buf) != 1) { fclose(fp); return 0; }
    fclose(fp);
    len = (int)strlen(buf);
    if (len == 0 || len % 2 != 0 || len / 2 >= (int)sizeof(code)) return 0;
    for (i = 0; i < len / 2; i++) {
        if (sscanf(buf + 2 * i, "%2x", &v) != 1) return 0;
        code[i] = (char)v;
    }
    code[len / 2] = '\0';
    CodePwd(code, pwd);
    return 1;
}

/* 校验密码 pwd 是否与密码文件中的密码一致 */
int CheckPassword(const char *pwd)
{
    char saved[32];
    if (!LoadPwd(saved)) strcpy(saved, DEFAULT_PWD);   /* 密码文件损坏时按默认密码处理 */
    return strcmp(pwd, saved) == 0;
}

/* 修改管理员密码：要求是 6~12 位的字母或数字。成功返回 OK。 */
int ChangePassword(const char *pwd)
{
    int i, len = (int)strlen(pwd);
    if (len < 6 || len > 12) return ERR_PWD;
    for (i = 0; i < len; i++)
        if (!((pwd[i] >= '0' && pwd[i] <= '9') || (pwd[i] >= 'a' && pwd[i] <= 'z') ||
              (pwd[i] >= 'A' && pwd[i] <= 'Z'))) return ERR_PWD;
    if (!SavePwd(pwd)) return ERR_NOFILE;
    return OK;
}
