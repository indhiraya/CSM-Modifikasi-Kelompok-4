#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include <dirent.h>

/* semua keluaran program lewat OUT (layar atau file csmBaruBatas.txt) */
static FILE * OUT;
#define printf(...) fprintf(OUT, __VA_ARGS__)

/*
 * CSM (Cost Supply Method) dengan modifikasi "SLC BERANTAI" (Chain-SLC).
 *
 * TIDAK ada look-ahead / nested CSM, TIDAK ada MODI. Kerangka CSM tetap:
 *   TC, TCS, FLC per kolom (alokasi awal), status ER / NR / Satisfied,
 *   pilih Diff terkecil, pindahkan unit dari FLC ke SLC, ulangi sampai semua baris Satisfied.
 *
 * Yang dimodifikasi hanya cara menghitung Diff (biaya relokasi satu unit):
 *
 *   CSM asli : Diff = c[SLC] - c[FLC]  -> unit hanya boleh pindah LANGSUNG ke baris NR.
 *
 *   Modifikasi: unit dari sel (ER) boleh juga pindah lewat SATU baris perantara
 *               (baris yang sudah Satisfied), yang lalu mengembalikan unitnya ke baris NR
 *               pada kolom lain:
 *
 *        Diff langsung = c[k][j]  - c[i][j]                         (i = ER, k = NR)
 *        Diff berantai = (c[m][j] - c[i][j]) + (c[k][j2] - c[m][j2]) (m = Satisfied, k = NR, j2 != j)
 *
 *   Diff sel = min(Diff langsung, Diff berantai). Sel dengan Diff terkecil dipilih
 *   (seri: baris tujuan dengan TC lebih besar, lalu rute lebih pendek, lalu baris ER lebih kecil).
 *   Jumlah unit = min(kelebihan baris ER, kebutuhan baris NR, isi tiap sel pada rute).
 *
 *   MAXHOP = 1 -> sama seperti CSM asli (hanya langsung)
 *   MAXHOP = 2 -> ada 1 baris perantara (disarankan, mudah dihitung manual)
 *   MAXHOP = 3 -> ada 2 baris perantara (hampir selalu optimal, hitung manual lebih panjang)
 *
 * ATURAN BATAS BIAYA (BATAS = 1):
 *   Untuk setiap sel ER (i, j):
 *     B = Diff langsung terkecil dari sel tersebut (rute ER -> NR di kolom yang sama).
 *   Untuk setiap baris Satisfied m yang akan dipakai sebagai perantara:
 *     titip   = c[m][j] - c[i][j]
 *     smin(m) = min(c[k][j2] - c[m][j2])  untuk semua kolom j2 dengan X[m][j2] > 0
 *               dan semua baris NR k (biaya serah terkecil baris m)
 *     JIKA titip + smin(m) > B -> baris m dicoret untuk sel (i, j) ini, serahnya tidak dihitung.
 *   Biaya serah bisa negatif setelah ada pemindahan, sehingga titip saja tidak cukup:
 *   titip + smin(m) adalah batas bawah semua Diff berantai lewat m, jadi rute yang dicoret
 *   tidak mungkin lebih murah dari B dan hasilnya sama dengan BATAS = 0.
 *   Pada MAXHOP = 3, smin(m) juga memperhitungkan serah ke baris Satisfied lain q
 *   (c[q][j2] - c[m][j2] + smin(q)), sehingga batasnya tetap batas bawah.
 *   Tanda yang dipakai ">" (bukan ">="), sehingga rute berantai yang seri dengan B tetap diperiksa
 *   dan aturan seri better() tetap berlaku. BATAS = 0 -> aturan dimatikan (semua rute dicoba).
 */
#ifndef MAXHOP
#define MAXHOP 3
#endif
#ifndef BATAS
#define BATAS 1
#endif

char inputName[100];
int row, col, matrix[100][100], s[100];
int TC[100] = {}, CS[100] = {}, supply[100][100], sumRow[100] = {};
int status[100];
int demand[100];
int demand_index = 0;

typedef struct {
  int ok, cost, len, src, dst, amt;
  int from[4], to[4], cl[4];
} Route;

void minimumCell(FILE * inFile) {
  int i, j, minimum;
  for (j = 0; j < col; j++) {
    minimum = 0;
    for (i = 1; i < row; i++) {
      if (matrix[minimum][j] > matrix[i][j]) minimum = i;
      else if (matrix[minimum][j] == matrix[i][j]) {
        if (TC[i] > TC[minimum]) minimum = i;
      }
    }
    fscanf(inFile, "%d", & supply[minimum][j]);
    demand[demand_index++] = supply[minimum][j];
  }
  for (i = 0; i < row; i++)
    for (j = 0; j < col; j++) sumRow[i] += supply[i][j];
}

// 1 = Satisfied, 2 = Need Supply, 3 = Excess Row
void updateStatus() {
  int i;
  for (i = 0; i < row; i++) {
    if (sumRow[i] == s[i]) status[i] = 1;
    else if (sumRow[i] < s[i]) status[i] = 2;
    else status[i] = 3;
  }
}

int allSatisfied() {
  int i;
  for (i = 0; i < row; i++)
    if (sumRow[i] != s[i]) return 0;
  return 1;
}

int totalCost() {
  int i, j, t = 0;
  for (i = 0; i < row; i++)
    for (j = 0; j < col; j++) t += matrix[i][j] * supply[i][j];
  return t;
}

/* a lebih baik dari b ? (biaya kecil, TC tujuan besar, rute pendek, baris sumber kecil) */
int better(Route * a, Route * b) {
  if (!b -> ok) return 1;
  if (a -> cost != b -> cost) return a -> cost < b -> cost;
  if (TC[a -> dst] != TC[b -> dst]) return TC[a -> dst] > TC[b -> dst];
  if (a -> len != b -> len) return a -> len < b -> len;
  return a -> src < b -> src;
}

static Route cur;
static Route * target; /* tempat menyimpan rute terbaik dari pencarian saat ini */
static int maxhopNow = MAXHOP; /* batas panjang rute pada pencarian yang sedang berjalan */
static int curB = 0, curBvalid = 0; /* batas B untuk sel ER yang sedang diperiksa */
static int pruned[100], nPruned = 0; /* baris perantara yang dicoret oleh aturan batas */

#define INF 1000000000

/* biaya serah terkecil dari baris p (perantara) ke baris NR, paling banyak 'hops' langkah lagi.
 * hops = 1 -> smin(p) pada paper: min(c[k][j2] - c[p][j2]), X[p][j2] > 0, k = NR.
 * hops > 1 -> boleh lewat baris Satisfied lain q yang belum dipakai (MAXHOP = 3). */
static int sminRow(int p, int used, int hops) {
  int j2, k, best = INF;
  for (j2 = 0; j2 < col; j2++) {
    if (!supply[p][j2]) continue;
    for (k = 0; k < row; k++) {
      int c, rest;
      if (used & (1 << k)) continue;
      c = matrix[k][j2] - matrix[p][j2];
      if (status[k] == 2) {
        if (c < best) best = c;
      } else if (status[k] == 1 && hops > 1) {
        rest = sminRow(k, used | (1 << k), hops - 1);
        if (rest < INF && c + rest < best) best = c + rest;
      }
    }
  }
  return best;
}

static void markPruned(int k) {
  int x;
  for (x = 0; x < nPruned; x++)
    if (pruned[x] == k) return;
  pruned[nPruned++] = k;
}

void record(int src, int dst) {
  int h, a;
  a = sumRow[src] - s[src];
  if (s[dst] - sumRow[dst] < a) a = s[dst] - sumRow[dst];
  for (h = 0; h < cur.len; h++)
    if (supply[cur.from[h]][cur.cl[h]] < a) a = supply[cur.from[h]][cur.cl[h]];
  if (a <= 0) return;
  cur.src = src;
  cur.dst = dst;
  cur.amt = a;
  cur.ok = 1;
  if (better( & cur, target)) * target = cur;
}

/* DFS rute: dari baris 'r' (sudah ada len hop). forcedCol >= 0 hanya untuk hop pertama. */
void dfs(int r, int cost, int used, int src, int forcedCol) {
  int j, k;
  if (cur.len > 0 && status[r] == 2) {
    int c0 = cur.cost;
    cur.cost = cost;
    record(src, r);
    cur.cost = c0;
    return;
  }
  if (cur.len >= maxhopNow) return;
  if (cur.len > 0 && status[r] != 1) return;
  for (j = 0; j < col; j++) {
    int h, dup = 0;
    if (forcedCol >= 0 && j != forcedCol) continue;
    if (!supply[r][j]) continue;
    for (h = 0; h < cur.len; h++)
      if (cur.cl[h] == j) dup = 1;
    if (dup) continue;
    for (k = 0; k < row; k++) {
      if (used & (1 << k)) continue;
      /* ATURAN BATAS: baris Satisfied k dicoret jika titip + smin(k) > B */
      if (BATAS && curBvalid && status[k] == 1 && cur.len + 1 < maxhopNow) {
        int sm = sminRow(k, used | (1 << k), maxhopNow - cur.len - 1);
        if (sm >= INF || cost + matrix[k][j] - matrix[r][j] + sm > curB) {
          markPruned(k);
          continue;
        }
      }
      cur.from[cur.len] = r;
      cur.to[cur.len] = k;
      cur.cl[cur.len] = j;
      cur.len++;
      dfs(k, cost + matrix[k][j] - matrix[r][j], used | (1 << k), src, -1);
      cur.len--;
    }
  }
}

void printRoute(Route * R) {
  int h;
  for (h = 0; h < R -> len; h++) {
    if (h) printf(" , ");
    printf("baris %d -> baris %d (kolom %d)", R -> from[h] + 1, R -> to[h] + 1, R -> cl[h] + 1);
  }
}

int chooseMove(Route * best) {
  int i, j, any = 0;
  best -> ok = 0;
  printf("STEP 4: Diff setiap sel di baris ER (langsung / berantai)\n");
  for (i = 0; i < row; i++) {
    if (status[i] != 3) continue;
    for (j = 0; j < col; j++) {
      Route cell, direct, chain;
      int found = 0;
      if (!supply[i][j]) continue;
      memset( & cell, 0, sizeof(cell));
      memset( & direct, 0, sizeof(direct));
      memset( & chain, 0, sizeof(chain));
      memset( & cur, 0, sizeof(cur));
      target = & cell;
      nPruned = 0;
      curBvalid = 0;
      curB = 0;
      if (BATAS && MAXHOP >= 2) {
        /* tahap 1: hanya rute langsung -> B = Diff langsung terkecil sel ini */
        maxhopNow = 1;
        dfs(i, 0, 1 << i, i, j);
        if (cell.ok) {
          curBvalid = 1;
          curB = cell.cost;
        }
        memset( & cur, 0, sizeof(cur));
      }
      /* tahap 2: rute langsung + berantai, baris dengan titip + smin > B dicoret */
      maxhopNow = MAXHOP;
      dfs(i, 0, 1 << i, i, j);
      /* tampilan: hitung ulang terbaik langsung (len=1) dan berantai (len>=2) */
      {
        int k;
        for (k = 0; k < row; k++) {
          if (k == i || status[k] != 2) continue;
          int a = sumRow[i] - s[i];
          if (s[k] - sumRow[k] < a) a = s[k] - sumRow[k];
          if (supply[i][j] < a) a = supply[i][j];
          if (a <= 0) continue;
          Route t;
          memset( & t, 0, sizeof(t));
          t.ok = 1; t.cost = matrix[k][j] - matrix[i][j]; t.len = 1; t.src = i; t.dst = k; t.amt = a;
          t.from[0] = i; t.to[0] = k; t.cl[0] = j;
          if (better( & t, & direct)) direct = t;
        }
      }
      if (cell.ok && cell.len >= 2) chain = cell;
      printf("  Sel baris %d kolom %d (biaya %d, isi %d): ", i + 1, j + 1, matrix[i][j], supply[i][j]);
      if (direct.ok) printf("langsung ke baris %d Diff=%d", direct.dst + 1, direct.cost);
      else printf("langsung = -");
      if (MAXHOP >= 2) {
        if (chain.ok) {
          printf(" | berantai Diff=%d [", chain.cost);
          printRoute( & chain);
          printf("]");
        } else printf(" | berantai = -");
        if (BATAS) {
          int x;
          if (curBvalid) {
            printf(" | B=%d, dicoret:", curB);
            if (!nPruned) printf(" -");
            for (x = 0; x < nPruned; x++) printf(" baris %d", pruned[x] + 1);
          } else printf(" | B=- (tidak ada rute langsung, tanpa batas)");
        }
      }
      if (cell.ok) {
        printf("  => Diff sel = %d\n", cell.cost);
        found = 1;
      } else printf("\n");
      if (found) {
        any = 1;
        if (better( & cell, best)) * best = cell;
      }
    }
  }
  return any;
}

void check() {
  int i, j;
  char stat[][20] = {
    "SATISFIED",
    "NEED SUPPLY",
    "EXCESS ROW"
  };
  for (j = 0; j < col; j++) printf("\t");
  printf("\t\t\tsupply\t\tTC\tTCS\tTOTAL ALLOC\tSTATUS\n");
  for (j = 0; j < col; j++) printf("\t");
  printf("\t\t\t---------------------------------------------------------\n");
  for (i = 0; i < row; i++) {
    printf("Row ke %d\t", i + 1);
    for (j = 0; j < col; j++) printf("%d [%d]\t", matrix[i][j], supply[i][j]);
    printf("||\t%d\t\t%d\t%d\t%d\t\t%s\n\n", s[i], TC[i], CS[i], sumRow[i], stat[status[i] - 1]);
  }
  printf("Demand\t\t");
  for (j = 0; j < col; j++) printf("%d\t", demand[j]);
  printf("\n\n\n");
}

int compute() {
  FILE * inFile = fopen(inputName, "r");
  if (inFile == NULL) {
    printf("Error! Could not open file\n");
    return -1;
  }
  demand_index = 0;
  fscanf(inFile, "%d %d", & row, & col);
  int i, j;
  for (i = 0; i < row; i++) {
    TC[i] = 0;
    for (j = 0; j < col; j++) {
      fscanf(inFile, "%d", & matrix[i][j]);
      supply[i][j] = 0;
      TC[i] += matrix[i][j];
    }
    status[i] = 0;
    sumRow[i] = 0;
  }
  for (i = 0; i < row; i++) {
    fscanf(inFile, "%d", & s[i]);
    CS[i] = s[i] * TC[i];
  }
  minimumCell(inFile);
  fclose(inFile);

  updateStatus();
  int iteration = 1;
  check();
  while (!allSatisfied()) {
    Route best;
    int h;
    if (iteration > 200) {
      printf("CSM tidak konvergen (cek total supply = total demand)\n");
      return -1;
    }
    printf("=== Iterasi ke-%d ===\n", iteration++);
    if (!chooseMove( & best)) {
      printf("Soal Salah / tidak ada rute dari baris ER ke baris NR\n");
      return -1;
    }
    printf("\nSTEP 5: Sel dengan Diff terkecil = %d (baris ER %d, tujuan akhir baris %d)\n", best.cost, best.src + 1, best.dst + 1);
    printf("STEP 6: Pindahkan unit sepanjang rute: ");
    printRoute( & best);
    printf("\n        Jumlah unit = min(kelebihan baris %d = %d, kebutuhan baris %d = %d, isi sel rute) = %d\n\n",
      best.src + 1, sumRow[best.src] - s[best.src], best.dst + 1, s[best.dst] - sumRow[best.dst], best.amt);
    for (h = 0; h < best.len; h++) {
      supply[best.from[h]][best.cl[h]] -= best.amt;
      supply[best.to[h]][best.cl[h]] += best.amt;
      sumRow[best.from[h]] -= best.amt;
      sumRow[best.to[h]] += best.amt;
    }
    /* sumRow baris perantara: keluar & masuk sama banyak, jadi tetap */
    updateStatus();
    check();
  }
  {
    int t = totalCost();
    printf("TCC = %d\n\n", t);
    return t;
  }
}

void custom() {
  printf("Name = ");
  scanf("%s", inputName);
}

int cmpName(const void * a, const void * b) {
  return strcmp((const char * ) a, (const char * ) b);
}

/* jalankan semua file .txt di sebuah folder, tulis semua langkah + ringkasan ke csmBaruBatas.txt */
void runFolder() {
  char folder[200], names[1000][100], path[320];
  int cnt = 0, i;
  DIR * d;
  struct dirent * e;
  FILE * f;
  int tcc[1000];
  printf("Folder = ");
  scanf("%199s", folder);
  d = opendir(folder);
  if (d == NULL) {
    printf("Folder tidak ditemukan\n");
    return;
  }
  while ((e = readdir(d)) != NULL && cnt < 1000) {
    size_t L = strlen(e -> d_name);
    if (L > 4 && L < 100 && strcmp(e -> d_name + L - 4, ".txt") == 0 && strcmp(e -> d_name, "csmBaru.txt") != 0 && strcmp(e -> d_name, "csmBaruBatas.txt") != 0)
      strcpy(names[cnt++], e -> d_name);
  }
  closedir(d);
  if (cnt == 0) {
    printf("Tidak ada file .txt di folder tersebut\n");
    return;
  }
  qsort(names, cnt, 100, cmpName);
  f = fopen("csmBaruBatas.txt", "w");
  if (f == NULL) {
    printf("Tidak bisa membuat csmBaruBatas.txt\n");
    return;
  }
  for (i = 0; i < cnt; i++) {
    sprintf(path, "%s/%s", folder, names[i]);
    strcpy(inputName, path);
    OUT = f;
    fprintf(f, "################ FILE: %s ################\n", names[i]);
    tcc[i] = compute();
    OUT = stdout;
    printf("(%d/%d) %s -> %s\n", i + 1, cnt, names[i], tcc[i] < 0 ? "ERROR" : "selesai");
  }
  fprintf(f, "################ RINGKASAN ################\n");
  for (i = 0; i < cnt; i++) {
    if (tcc[i] < 0) fprintf(f, "%-30s ERROR\n", names[i]);
    else fprintf(f, "%-30s TCC = %d\n", names[i], tcc[i]);
  }
  fclose(f);
  printf("Selesai. Hasil ada di csmBaruBatas.txt\n");
}

int main() {
  int option = 0;
  OUT = stdout;
  printf("What is your input-file's name?\n1 = Default (input.txt)\n2 = Custom\n3 = Semua file .txt dalam satu folder (hasil -> csmBaruBatas.txt)\n4 = Exit\n");
  printf("Option = ");
  scanf("%d", & option);
  if (option == 4) return 0;
  do {
    if (option == 1) {
      strcpy(inputName, "input.txt");
      compute();
    } else if (option == 2) {
      custom();
      compute();
    } else if (option == 3) {
      runFolder();
    } else if (option != 4) printf("Not Valid\n");
    printf("Option = ");
    scanf("%d", & option);
  } while (option != 4);
  printf("Program Stop\n\n");
  return 0;
}
