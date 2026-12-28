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
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <ctype.h>
#include <errno.h>

#define PWD_KEY 0x5A          /* 密码加密用的异或密钥 */
#define TMP_SUFFIX ".tmp"     /* 临时文件后缀 */

/* 把临时文件替换为正式文件。成功返回 OK；失败时删除临时文件并返回
   ERR_WRITE，原目标文件保持不变。 */
int CommitTempFile(const char *tmpName, const char *targetName)
{
#ifdef _WIN32
    if (!MoveFileExA(tmpName, targetName,
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        remove(tmpName);
        return ERR_WRITE;
    }
#else
    if (rename(tmpName, targetName) != 0) {
        remove(tmpName);
        return ERR_WRITE;
    }
#endif
    return OK;
}

/* 把图 G 的内容写入文件 fname。先写 fname.tmp，全部写入并刷新成功后
   再替换原文件；成功返回 OK，无法建立临时文件返回 ERR_NOFILE，
   写入、刷新、关闭或替换失败返回 ERR_WRITE。 */
static int WriteDataFile(const char *fname)
{
    char tmp[160];
    FILE *fp;
    int i, ok = 1;

    if (strlen(fname) + strlen(TMP_SUFFIX) >= sizeof(tmp)) return ERR_NOFILE;
    strcpy(tmp, fname);
    strcat(tmp, TMP_SUFFIX);
    fp = fopen(tmp, "w");
    if (fp == NULL) return ERR_NOFILE;
    if (fprintf(fp, "# 通信网络数据文件：C 行为城市数，L 行为线路数\n") < 0) ok = 0;
    if (ok && fprintf(fp, "C %d\n", G.cityNum) < 0) ok = 0;
    for (i = 0; ok && i < G.cityNum; i++)
        if (fprintf(fp, "%d %s\n", i + 1, G.city[i].name) < 0) ok = 0;
    if (ok && fprintf(fp, "L %d\n", G.lineNum) < 0) ok = 0;
    for (i = 0; ok && i < G.lineNum; i++)
        if (fprintf(fp, "%d %d %d\n", G.line[i].city1 + 1,
                    G.line[i].city2 + 1, G.line[i].cost) < 0) ok = 0;
    if (fflush(fp) != 0) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp);
        return ERR_WRITE;
    }
    return CommitTempFile(tmp, fname);
}

/* 保存到数据文件 DATA_FILE，并清除"未保存"标志 */
int SaveToFile(const char *fname)
{
    int r = WriteDataFile(fname);
    if (r == OK) g_changed = 0;
    return r;
}

/* 从文件读取下一行有效内容（跳过空行和注释行），并存入 buf。
   返回 1：读到有效行；0：正常到达文件末尾；-1：行过长或读取错误。 */
static int GetLine(FILE *fp, char *buf, int size)
{
    int ch;
    while (fgets(buf, size, fp) != NULL) {
        if (strchr(buf, '\n') == NULL) {
            ch = fgetc(fp);
            if (ch == EOF) {
                if (ferror(fp)) return -1;      /* 读取错误 */
            } else if (ch != '\n') {
                return -1;                      /* 缓冲区装不下一整行 */
            }
        }
        if (buf[0] == '#' || buf[0] == '\n' || buf[0] == '\r') continue;
        return 1;
    }
    return ferror(fp) ? -1 : 0;
}

/* 把 buf 原地按空白拆成 token，最多保存 maxTok 个。
   返回 token 个数；超过 maxTok 返回 -1。 */
static int SplitTokens(char *buf, char *tok[], int maxTok)
{
    char *p;
    int n = 0;
    p = strtok(buf, " \t\r\n\v\f");
    while (p != NULL) {
        if (n >= maxTok) return -1;
        tok[n++] = p;
        p = strtok(NULL, " \t\r\n\v\f");
    }
    return n;
}

/* 读取形如 "C 9"、"L 13" 的统计行，并把数值存入 *value。成功返回 1。
   该行必须恰好有两项，数值必须能完整转换为整数。 */
static int ReadCount(FILE *fp, const char *tag, int *value)
{
    char buf[128];
    char *tok[4];
    if (GetLine(fp, buf, sizeof(buf)) != 1) return 0;
    if (SplitTokens(buf, tok, 4) != 2) return 0;
    if (strcmp(tok[0], tag) != 0) return 0;
    return ToNumber(tok[1], value);
}

/* 从文件 fname 读取图数据。成功返回 OK；文件不存在返回 ERR_NOFILE；
   存在但无法打开返回 ERR_OPEN；内容格式错误、超长行或读取错误返回 ERR_FORMAT。
   失败时内存中的数据保持为读取前的状态，不会被破坏。 */
int LoadFromFile(const char *fname)
{
    FILE *fp;
    Graph backup;        /* 保存读取前的图，以便读取出错时恢复 */
    char buf[128];
    char *tok[4];
    int i, n, m, no, c1, c2, cost, changed, nt, r = ERR_FORMAT;

    errno = 0;
    fp = fopen(fname, "r");
    if (fp == NULL)
        return (errno == ENOENT) ? ERR_NOFILE : ERR_OPEN;

    backup = G;
    changed = g_changed;
    InitGraph();
    if (!ReadCount(fp, "C", &n) || n < 0 || n > MAXV) goto fail;
    for (i = 0; i < n; i++) {                    /* 读入 n 个城市 */
        if (GetLine(fp, buf, sizeof(buf)) != 1) goto fail;
        nt = SplitTokens(buf, tok, 4);
        if (nt != 2) goto fail;                  /* 必须恰好是“编号 名称”两项 */
        if (!ToNumber(tok[0], &no) || no != i + 1) goto fail;
        if (AddCity(tok[1]) != OK) goto fail;    /* 名称过长、重复或不合法 */
    }
    if (!ReadCount(fp, "L", &m) || m < 0 || m > MAXE) goto fail;
    for (i = 0; i < m; i++) {                    /* 读入 m 条线路 */
        if (GetLine(fp, buf, sizeof(buf)) != 1) goto fail;
        nt = SplitTokens(buf, tok, 4);
        if (nt != 3) goto fail;                  /* 必须恰好是“端点 端点 造价”三项 */
        if (!ToNumber(tok[0], &c1) || !ToNumber(tok[1], &c2) ||
            !ToNumber(tok[2], &cost)) goto fail;
        if (c1 < 1 || c1 > n || c2 < 1 || c2 > n) goto fail;   /* 城市编号越界 */
        if (AddLine(c1 - 1, c2 - 1, cost) != OK) goto fail;    /* 线路重复或造价非法 */
    }
    if (GetLine(fp, buf, sizeof(buf)) != 0) goto fail;         /* 末尾不允许多余数据 */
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
    return WriteDataFile(BACKUP_FILE);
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

/* 密码加密/解密：每个字符与密钥异或一次。加密和解密用的是同一个函数。
   用显式长度处理结尾的 '\0'，避免某个密码字符异或后恰为 0 时被截断。 */
static void CodePwd(const char *in, char *out, int len)
{
    int i;
    for (i = 0; i < len; i++) out[i] = (char)(in[i] ^ PWD_KEY);
    out[len] = '\0';
}

/* 密码格式：6~12 位的字母或数字 */
static int ValidPassword(const char *s)
{
    int i, len = (int)strlen(s);
    if (len < 6 || len > 12) return 0;
    for (i = 0; i < len; i++)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'z') ||
              (s[i] >= 'A' && s[i] <= 'Z'))) return 0;
    return 1;
}

/* 十六进制字符转数值；不是十六进制字符返回 -1。 */
static int HexValue(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

/* 把密码加密后以十六进制形式写入密码文件。先写临时文件，检查写入、
   刷新、关闭后再替换正式文件。成功返回 1，失败返回 0。 */
static int SavePwd(const char *pwd)
{
    FILE *fp;
    char code[32];
    char tmp[64];
    int i, len = (int)strlen(pwd), ok = 1;

    if (len >= (int)sizeof(code)) return 0;
    CodePwd(pwd, code, len);
    strcpy(tmp, PWD_FILE);
    strcat(tmp, TMP_SUFFIX);
    fp = fopen(tmp, "w");
    if (fp == NULL) return 0;
    for (i = 0; i < len; i++)
        if (fprintf(fp, "%02X", (unsigned char)code[i]) < 0) { ok = 0; break; }
    if (ok && fprintf(fp, "\n") < 0) ok = 0;
    if (fflush(fp) != 0) ok = 0;
    if (fclose(fp) != 0) ok = 0;
    if (!ok) {
        remove(tmp);
        return 0;
    }
    return CommitTempFile(tmp, PWD_FILE) == OK;
}

/* 从密码文件读出密码存入 pwd。
   返回 1：成功；2：文件不存在，已初始化默认密码；0：无法读取或内容损坏。 */
static int LoadPwd(char *pwd)
{
    FILE *fp;
    char buf[80], code[32];
    int i, len, blen, ch, hi, lo;

    errno = 0;
    fp = fopen(PWD_FILE, "r");
    if (fp == NULL) {
        if (errno != ENOENT) return 0;           /* 文件存在但无法读取 */
        strcpy(pwd, DEFAULT_PWD);                /* 文件确实不存在：首次初始化 */
        return SavePwd(DEFAULT_PWD) ? 2 : 0;
    }
    if (fgets(buf, sizeof(buf), fp) == NULL) { fclose(fp); return 0; }
    while ((ch = fgetc(fp)) != EOF) {            /* 第一行之后只允许空白 */
        if (!isspace((unsigned char)ch)) { fclose(fp); return 0; }
    }
    if (ferror(fp)) { fclose(fp); return 0; }
    if (fclose(fp) != 0) return 0;
    len = (int)strlen(buf);
    while (len > 0 && isspace((unsigned char)buf[len - 1])) buf[--len] = '\0';
    if (len == 0 || len % 2 != 0 || len / 2 >= (int)sizeof(code)) return 0;
    for (i = 0; i < len / 2; i++) {
        hi = HexValue((unsigned char)buf[2 * i]);
        lo = HexValue((unsigned char)buf[2 * i + 1]);
        if (hi < 0 || lo < 0) return 0;
        code[i] = (char)((hi << 4) | lo);
    }
    blen = len / 2;
    CodePwd(code, pwd, blen);
    return ValidPassword(pwd) ? 1 : 0;
}

/* 校验密码 pwd 是否与密码文件中的密码一致。密码文件不存在时允许首次
   初始化默认密码；文件损坏、无法读取或初始化失败时拒绝认证。 */
int CheckPassword(const char *pwd)
{
    char saved[32];
    if (LoadPwd(saved) == 0) {
        printf("  管理员密码文件不可用（损坏、无法读取或无法初始化），"
               "已拒绝认证，请管理员处理。\n");
        return 0;
    }
    return strcmp(pwd, saved) == 0;
}

/* 修改管理员密码：要求是 6~12 位的字母或数字。成功返回 OK。 */
int ChangePassword(const char *pwd)
{
    if (!ValidPassword(pwd)) return ERR_PWD;
    if (!SavePwd(pwd)) return ERR_WRITE;
    return OK;
}
