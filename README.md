# CSM-Perantara: Cost Supply Method with Intermediate-Row Transfer untuk IBFS Masalah Transportasi

> Laporan Proyek Riset Operasi (RISOP) - Kelompok 4

| Nama | NRP |
|------|-----|
| Mochamad Kolbi Nuron | 5025231183 |
| Bradley Widjaja | 5025231036 |
| Hafidz Panji Ashari | 5025231278 |
| Izzudin Ali Akbari | 5025231313 |
| Indhira Ayu Puspita Ningrum | 5025231316 |

Repositori ini berisi implementasi **CSM-Perantara** (*Cost Supply Method with Intermediate-Row Transfer*), yaitu modifikasi **Cost Supply Method (CSM)** untuk mencari **Initial Basic Feasible Solution (IBFS)** pada masalah transportasi seimbang. CSM-Perantara mengizinkan unit keluar dari *Excess Row* melalui satu baris *Satisfied* sebagai **baris perantara** sebelum sampai ke *Need Supply Row*, dan membatasi pencarian rute dengan **aturan batas biaya** serta **aturan seri** yang eksplisit.

Metode diuji pada **69 dataset** dan dibandingkan dengan CSM asli serta 18 metode IBFS lain. Ringkasan hasil:

| Metrik | CSM | CSM-Perantara |
|---|---:|---:|
| Dataset optimal | 43 / 69 | **66 / 69** |
| Accuracy Percentage (AP) | 62,32% | **95,65%** |
| Deviation Percentage (Dv) rata-rata | 3,79% | **0,09%** |
| Total iterasi Stepping-Stone | 148 | **54** |

---

## Daftar Isi

1. [Latar Belakang dan Formulasi Masalah](#1-latar-belakang-dan-formulasi-masalah)
2. [Metode Dasar: Cost Supply Method (CSM)](#2-metode-dasar-cost-supply-method-csm)
3. [Modifikasi: CSM-Perantara](#3-modifikasi-csm-perantara)
4. [Flowchart](#4-flowchart)
5. [Langkah-Langkah CSM-Perantara](#5-langkah-langkah-csm-perantara)
6. [Pseudocode](#6-pseudocode)
7. [Implementasi Program](#7-implementasi-program)
8. [Contoh Perhitungan Langkah demi Langkah](#8-contoh-perhitungan-langkah-demi-langkah)
9. [Cara Menjalankan Program](#9-cara-menjalankan-program)
10. [Hasil Pengujian](#10-hasil-pengujian)
11. [Analisis dan Pembahasan](#11-analisis-dan-pembahasan)
12. [Kompleksitas](#12-kompleksitas)
13. [Kesimpulan](#13-kesimpulan)
14. [Struktur Repositori](#14-struktur-repositori)
15. [Referensi](#15-referensi)

---

## 1. Latar Belakang dan Formulasi Masalah

Masalah transportasi (*Transportation Problem*, TP) adalah model pemrograman linear untuk mencari cara termurah mengirim barang dari sejumlah titik supply ke sejumlah titik demand [1, 2]. TP muncul pada perencanaan produksi, penugasan personel, penjadwalan, dan alokasi sumber daya dalam rantai pasok dan logistik [3, 4].

TP ditulis sebagai tabel biaya: baris adalah supply $S_i$ ($i = 1, \dots, m$), kolom adalah demand $D_j$ ($j = 1, \dots, n$), dan tiap sel berisi biaya per unit $C_{ij}$ serta jumlah unit yang dikirim $X_{ij}$.

| | Demand 1 | Demand 2 | ... | Demand n | Supply |
|---|---|---|---|---|---|
| **Supply 1** | $C_{11}\,[X_{11}]$ | $C_{12}\,[X_{12}]$ | ... | $C_{1n}\,[X_{1n}]$ | $S_1$ |
| **Supply 2** | $C_{21}\,[X_{21}]$ | $C_{22}\,[X_{22}]$ | ... | $C_{2n}\,[X_{2n}]$ | $S_2$ |
| ... | ... | ... | ... | ... | ... |
| **Supply m** | $C_{m1}\,[X_{m1}]$ | $C_{m2}\,[X_{m2}]$ | ... | $C_{mn}\,[X_{mn}]$ | $S_m$ |
| **Demand** | $D_1$ | $D_2$ | ... | $D_n$ | |

Fungsi tujuan:

$$
\min Z = \sum_{i=1}^{m}\sum_{j=1}^{n} C_{ij}\,X_{ij}
$$

dengan kendala:

$$
\sum_{j=1}^{n} X_{ij} = S_i \;\; \forall i, \qquad
\sum_{i=1}^{m} X_{ij} = D_j \;\; \forall j, \qquad
X_{ij} \ge 0
$$

Penyelesaian TP sampai optimal biasanya terdiri dari dua fase. Fase pertama mencari **IBFS**, yaitu alokasi yang memenuhi semua kendala supply dan demand tetapi belum tentu termurah. Fase kedua memperbaiki alokasi tersebut, misalnya dengan metode **Stepping-Stone** [8], sampai tidak ada lagi penghematan. Semakin dekat IBFS dengan biaya optimal, semakin sedikit iterasi fase kedua yang dibutuhkan [9]. IBFS yang baik bahkan bisa langsung optimal sehingga fase kedua tidak diperlukan [1].

> **Asumsi:** semua masalah pada proyek ini seimbang (total supply sama dengan total demand). Masalah tidak seimbang tidak dibahas.

---

## 2. Metode Dasar: Cost Supply Method (CSM)

CSM [30] termasuk keluarga heuristik yang **berangkat dari alokasi murah tetapi belum layak, lalu memperbaikinya**. CSM mengirim seluruh demand tiap kolom ke sel *First Least Cost* (FLC). Alokasi ini memenuhi demand tetapi belum tentu memenuhi supply, sehingga ada baris yang kelebihan alokasi (*Excess Row*, ER) dan ada yang kekurangan (*Need Supply Row*, NR). Tahap berikutnya adalah memindahkan unit dari baris ER ke baris NR dengan tambahan biaya terkecil.

### 2.1 Istilah

| Istilah | Arti |
|---|---|
| **TC** (*Total Cost*) | Jumlah biaya semua sel pada satu baris: $TC_i = \sum_j C_{ij}$ |
| **TCS** (*Total Cost Supply*) | $TCS_i = TC_i \times S_i$ |
| **FLC** (*First Least Cost*) | Sel dengan biaya terkecil pada suatu kolom (alokasi awal) |
| **SLC** (*Second Least Cost*) | Sel tujuan pemindahan unit pada kolom yang sama, yaitu baris NR |
| **TA** (*Total Allocation*) | Jumlah alokasi satu baris: $TA_i = \sum_j X_{ij}$ |
| **ER** (*Excess Row*) | Baris dengan $TA_i > S_i$ |
| **NR** (*Need Supply Row*) | Baris dengan $TA_i < S_i$ |
| **Satisfied** | Baris dengan $TA_i = S_i$ |
| **Diff** | Tambahan biaya per unit bila unit dipindah |
| **SDiff** (*Smallest Diff*) | Diff terkecil di antara semua sel ER |
| **TU** (*Total Unit*) | Jumlah unit yang dipindahkan |
| **TCC** (*Total Transportation Cost*) | Total biaya transportasi akhir, yaitu nilai IBFS |

### 2.2 Langkah CSM asli

1. Hitung TC dan TCS tiap baris.
2. Untuk tiap kolom, alokasikan seluruh demand ke sel FLC. Jika ada lebih dari satu FLC, pilih baris dengan TC terbesar.
3. Hitung TA tiap baris dan tentukan status ER, NR, atau Satisfied.
4. Untuk tiap sel FLC pada baris ER, hitung $\text{Diff} = SLC - FLC$, dengan SLC adalah sel baris NR pada kolom yang sama.
5. Pilih SDiff. Jika seri, pilih pemindahan dengan tambahan biaya terkecil ($TU \times$ biaya sel SLC), lalu biaya per unit terkecil.
6. Pindahkan unit dari FLC ke SLC. TU ditentukan dengan memuaskan baris FLC bila supply kedua baris sama, selain itu baris dengan TCS terbesar.
7. Ulangi langkah 3 sampai 6 sampai tidak ada baris ER.

### 2.3 Celah pada CSM

1. CSM hanya memindahkan unit **langsung**, dari baris ER ke baris NR pada satu kolom. Baris yang sudah Satisfied tidak dipakai lagi, sehingga sisa kelebihan hanya bisa dikirim ke baris NR yang tersisa. Bila baris NR tersebut mahal pada kolom tempat unit ER berada, CSM terpaksa menerima Diff besar pada iterasi akhir.
2. Baris Satisfied sering memiliki sel murah pada kolom yang sama dengan sel ER, dan sekaligus memegang unit di kolom lain yang bisa diambil baris NR dengan tambahan biaya kecil. CSM tidak memiliki aturan untuk memanfaatkan kombinasi ini, walaupun rute yang lebih murah sebenarnya ada.

---

## 3. Modifikasi: CSM-Perantara

CSM-Perantara mempertahankan kerangka CSM: persiapan yang sama (TC, TCS, alokasi FLC), status ER / NR / Satisfied yang sama, dan pemilihan Diff terkecil yang sama. Yang ditambahkan adalah **rute berantai melalui satu baris perantara**.

### 3.1 Ide utama: rute berantai

Pada CSM, tambahan biaya memindahkan unit dari sel ER $(i,j)$ ke baris NR $k$ pada kolom yang sama adalah:

$$
\text{Diff}_{\text{direct}} = C_{kj} - C_{ij}, \qquad B = \min(\text{Diff}_{\text{direct}})
$$

Pada CSM-Perantara, unit juga boleh **dititipkan** dulu ke baris Satisfied $p$ (baris perantara) pada kolom $j$. Baris $p$ lalu **menyerahkan** jumlah unit yang sama kepada baris NR $k$ pada kolom lain $j_2$ tempat $p$ memegang unit:

$$
\text{Diff}_{\text{chain}} = \underbrace{(C_{pj} - C_{ij})}_{\text{titip}} + \underbrace{(C_{kj_2} - C_{pj_2})}_{\text{serah}}, \qquad p \in \text{Satisfied},\; j_2 \neq j,\; X_{pj_2} > 0
$$

Diff sel adalah nilai terkecil dari rute langsung dan semua rute berantai:

$$
\text{Diff}_{\text{cell}} = \min(B,\ \text{Diff}_{\text{chain}})
$$

Contoh pada dataset `G3_P13`: rute langsung dari S1 ke S2 pada kolom D4 menambah $12 - 2 = 10$ per unit, sedangkan rute berantai lewat S3 hanya $(6 - 2) + (6 - 4) = 6$ per unit. Untuk 60 unit yang tersisa, tambahan biayanya 360, bukan 600.

### 3.2 Pemindahan unit berantai dan kelayakan solusi

Jika rute berantai terpilih, **empat sel** diperbarui dengan jumlah $TU$:

| Sel | Perubahan | Arti |
|---|---|---|
| $X_{ij}$ | $-TU$ | Baris ER melepas unit |
| $X_{pj}$ | $+TU$ | Baris perantara menerima titipan |
| $X_{pj_2}$ | $-TU$ | Baris perantara menyerahkan unit di kolom lain |
| $X_{kj_2}$ | $+TU$ | Baris NR menerima unit |

$$
TU = \min(TA_i - S_i,\ S_k - TA_k,\ X_{ij},\ X_{pj_2})
$$

Untuk rute langsung, suku $X_{pj_2}$ tidak dipakai.

**Mengapa tetap layak?** Pada kolom $j$ dan $j_2$, satu sel berkurang $TU$ dan satu sel bertambah $TU$, sehingga **demand tidak berubah**. Baris perantara menerima dan melepas jumlah unit yang sama, sehingga **TA-nya tetap sama dengan supply** dan statusnya tetap Satisfied. Karena rute langsung selalu menjadi salah satu kandidat, Diff yang dipilih pada tiap iterasi **tidak pernah lebih besar** dari Diff yang akan dipilih CSM pada kondisi yang sama. Ide ini mirip *loop* pada metode Stepping-Stone [8], tetapi dipakai pada tahap IBFS dan dibatasi satu baris perantara agar dapat dihitung manual.

### 3.3 Aturan batas biaya (*cost-bound*)

Agar tidak perlu memeriksa semua baris perantara, untuk tiap sel ER $(i,j)$ nilai $B$ (Diff langsung terkecil) dipakai sebagai batas. Baris Satisfied $p$ **dicoret** untuk sel tersebut bila:

$$
(C_{pj} - C_{ij}) + s_{\min}(p) > B, \qquad s_{\min}(p) = \min_{j_2,\,k}\,(C_{kj_2} - C_{pj_2})
$$

dengan $j_2$ adalah kolom yang berisi unit baris $p$ ($X_{pj_2} > 0$) dan $k$ adalah baris NR. Karena Diff berantai $=$ titip $+$ serah $\ge$ titip $+ s_{\min}(p)$, rute lewat baris yang dicoret selalu lebih mahal dari rute langsung. Aturan ini **hanya menghemat perhitungan** dan tidak mengubah rute yang terpilih.

Suku $s_{\min}(p)$ diperlukan karena biaya serah bisa **negatif** setelah ada pemindahan sebelumnya. Pada iterasi pertama semua unit berada di sel FLC (sel termurah tiap kolom), sehingga biaya serah tidak negatif dan aturannya menjadi titip $> B$. Pencoretan hanya berlaku untuk sel $(i,j)$ yang sedang diperiksa, sehingga baris yang sama tetap diperiksa untuk sel ER lain.

### 3.4 Perbandingan aturan CSM-Perantara dan CSM

| CSM-Perantara | CSM |
|---|---|
| Baris Satisfied boleh dipakai lagi sebagai baris perantara untuk meneruskan unit dari baris ER ke baris NR. | Baris Satisfied tidak dipakai lagi pada iterasi berikutnya. |
| Unit dapat dipindah langsung (ER ke NR pada kolom yang sama, 2 sel) atau lewat satu baris perantara (ER ke Satisfied ke NR pada dua kolom, 4 sel). | Unit hanya dapat dipindah langsung dari sel FLC ke sel SLC pada kolom yang sama. |
| Diff sel $= \min(\text{Diff langsung}, \text{Diff berantai})$, dengan Diff berantai $= (C_{pj} - C_{ij}) + (C_{kj_2} - C_{pj_2})$. | $\text{Diff} = SLC - FLC$. |
| Baris perantara dicoret bila biaya titip ($C_{pj} - C_{ij}$) ditambah biaya serah terkecil ($s_{\min}$) lebih besar dari Diff langsung terbaik ($B$) sel tersebut. | Tidak ada aturan ini. |
| Bila ada lebih dari satu Diff terkecil: pilih rute dengan baris tujuan ber-TC terbesar, lalu rute yang lebih pendek (langsung), lalu baris ER dengan indeks terkecil. | Bila ada lebih dari satu Diff terkecil: pilih pemindahan dengan tambahan biaya terkecil ($TU \times$ biaya sel SLC), lalu biaya per unit terkecil. |
| $TU = \min$(kelebihan baris ER, kekurangan baris NR, isi tiap sel yang melepas unit pada rute). | TU ditentukan dengan memuaskan baris FLC bila supply kedua baris sama, selain itu baris dengan TCS terbesar. |

---

## 4. Flowchart

Flowchart terdiri atas dua panel. Panel (a) adalah prosedur utama, panel (b) merinci Langkah 6 sampai 8 yang diulang untuk setiap sel ER. Langkah baru CSM-Perantara ditandai warna biru dan bingkai tebal (kotak proses baru digambar berbingkai ganda). Nomor langkah pada flowchart sama dengan nomor pada daftar langkah (bagian 5) dan pseudocode (bagian 6).

**(a) Prosedur utama**

```mermaid
flowchart TD
    START([Mulai]) --> S1["Langkah 1: Input m, n, C, S, D"]
    S1 --> S2["Langkah 2: Hitung TC_i dan TCS_i"]
    S2 --> S3["Langkah 3: Alokasikan D_j ke sel FLC (seri: TC terbesar)"]
    S3 --> S4["Langkah 4: Hitung TA_i dan status baris (ER / NR / Satisfied)"]
    S4 --> S5{"Langkah 5: Ada baris ER?"}
    S5 -- Tidak --> S14["Langkah 14: Hitung TCC"]
    S14 --> FINISH([Selesai])
    S5 -- Ya --> S68[["Langkah 6 sampai 8: Evaluasi Diff setiap sel ER (panel b)"]]
    S68 --> S9["Langkah 9: SDiff = Diff_cell terkecil"]
    S9 --> Q9{"Beberapa sel memiliki SDiff yang sama?"}
    Q9 -- Ya --> S9A["Langkah 9a: TC baris tujuan terbesar, lalu rute langsung, lalu indeks baris ER terkecil"]
    S9A --> S10
    Q9 -- Tidak --> S10["Langkah 10: Pilih sel dan rutenya"]
    S10 --> S11["Langkah 11: TU = min(TA_i − S_i, S_k − TA_k, X_ij, X_pj2)"]
    S11 --> S12{"Langkah 12: Rute berantai?"}
    S12 -- Ya --> S13A[["Langkah 13A: Pindahkan TU lewat 4 sel (ER → perantara → NR)"]]
    S12 -- Tidak --> S13B["Langkah 13B: Pindahkan TU langsung lewat 2 sel (FLC → SLC)"]
    S13A --> S4
    S13B --> S4

    classDef baru fill:#cfe0f7,stroke:#3b6fb6,stroke-width:3px,color:#000
    class S68,S12,S13A baru
```

**(b) Langkah 6 sampai 8 untuk satu sel ER**

```mermaid
flowchart TD
    FROM([Dari Langkah 5]) --> S6["Langkah 6: Diff langsung = C_kj − C_ij ke setiap baris NR k, untuk sel ER (i,j) dengan X_ij > 0; B = Diff langsung terkecil"]
    S6 --> Q{"Masih ada baris Satisfied p yang belum diperiksa untuk sel ini?"}
    Q -- Ya --> S7[["Langkah 7: Hitung titip = C_pj − C_ij dan s_min(p)"]]
    S7 --> S7A{"Langkah 7a: titip + s_min(p) > B?"}
    S7A -- Ya --> CORET[["Coret baris p"]]
    CORET --> Q
    S7A -- Tidak --> S7B[["Langkah 7b: Diff_chain = titip + (C_kj2 − C_pj2), j2 ≠ j, X_pj2 > 0, k = baris NR"]]
    S7B --> Q
    Q -- Tidak --> S8[["Langkah 8: Diff_cell = min(B, semua Diff_chain)"]]
    S8 --> TO([Ke Langkah 9])

    classDef baru fill:#cfe0f7,stroke:#3b6fb6,stroke-width:3px,color:#000
    class S7,S7A,CORET,S7B,S8 baru
```

---

## 5. Langkah-Langkah CSM-Perantara

Nomor langkah di bawah sama dengan nomor kotak pada flowchart (bagian 4) dan label baris pada pseudocode (bagian 6).

**Langkah 1:** Buat matriks TP seimbang berukuran $m \times n$.

**Langkah 2:** Hitung TC dan TCS tiap baris:

$$
TC_i = \sum_{j=1}^{n} C_{ij}, \qquad TCS_i = TC_i \times S_i
$$

TC juga dipakai untuk memutus seri. TCS dihitung seperti pada CSM, tetapi pada CSM-Perantara jumlah unit yang dipindah ditentukan pada Langkah 11.

**Langkah 3:** Alokasikan demand tiap kolom ke sel FLC. Jika ada lebih dari satu FLC, pilih baris dengan TC terbesar.

**Langkah 4:** Hitung $TA_i = \sum_{j} X_{ij}$, lalu tentukan status tiap baris: ER bila $TA > S_i$, NR bila $TA < S_i$, Satisfied bila $TA = S_i$.

**Langkah 5:** Jika tidak ada baris ER, lanjut ke Langkah 14. Jika ada, lanjut ke Langkah 6.

**Langkah 6:** Untuk tiap sel $(i,j)$ pada baris ER yang berisi unit ($X_{ij} > 0$), hitung Diff langsung ke setiap baris NR $k$ pada kolom yang sama: $\text{Diff}_{\text{direct}} = C_{kj} - C_{ij}$. Diff langsung terkecil sel tersebut disebut $B$. $B$ adalah Diff yang akan dipakai CSM, sehingga menjadi batas atas rute berantai.

**Langkah 7:** Untuk tiap baris Satisfied $p$, hitung biaya titip $= C_{pj} - C_{ij}$ dan biaya serah terkecil $s_{\min}(p) = \min(C_{kj_2} - C_{pj_2})$ atas semua kolom $j_2$ dengan $X_{pj_2} > 0$ dan semua baris NR $k$. Bandingkan titip $+ s_{\min}(p)$ dengan $B$.

- **Langkah 7a:** Jika titip $+ s_{\min}(p) > B$, baris $p$ dicoret untuk sel $(i,j)$ ini.
- **Langkah 7b:** Jika titip $+ s_{\min}(p) \le B$, hitung biaya serah pada setiap kolom lain $j_2 \neq j$ yang berisi unit baris $p$ ke setiap baris NR $k$: $\text{Diff}_{\text{chain}} = (C_{pj} - C_{ij}) + (C_{kj_2} - C_{pj_2})$.

**Langkah 8:** $\text{Diff}_{\text{cell}} = \min(B, \text{Diff}_{\text{chain}})$ atas semua Diff berantai yang lolos Langkah 7b.

**Langkah 9:** Tentukan SDiff, yaitu $\text{Diff}_{\text{cell}}$ terkecil di antara semua sel ER. Jika seri (**Langkah 9a**), pilih rute dengan baris tujuan ber-TC terbesar, lalu rute yang lebih pendek (langsung), lalu baris ER dengan indeks terkecil.

**Langkah 10:** Ambil sel terpilih beserta rutenya (langsung atau berantai).

**Langkah 11:** Hitung $TU = \min(TA_i - S_i,\ S_k - TA_k,\ X_{ij},\ X_{pj_2})$. Untuk rute langsung, suku terakhir tidak dipakai.

**Langkah 12:** Jika rute terpilih berantai, lanjut ke Langkah 13A. Jika tidak, lanjut ke Langkah 13B.

- **Langkah 13A:** Pindahkan TU lewat 4 sel: $X_{ij} - TU$, $X_{pj} + TU$, $X_{pj_2} - TU$, dan $X_{kj_2} + TU$.
- **Langkah 13B:** Pindahkan TU langsung lewat 2 sel: $X_{ij} - TU$ dan $X_{kj} + TU$.

Setelah unit dipindah, kembali ke Langkah 4. TA baris perantara tidak berubah karena menerima dan melepas TU unit.

**Langkah 14:** Hitung $TCC = \sum_i \sum_j C_{ij} \times X_{ij}$. TCC adalah IBFS metode ini.

---

## 6. Pseudocode

Setiap baris pseudocode diberi label nomor langkah yang sama dengan flowchart (bagian 4) dan daftar langkah (bagian 5). Bagian A (Langkah 1 sampai 3) dijalankan sekali di awal, bagian B (Langkah 4 sampai 13) diulang sampai tidak ada baris ER, dan bagian C (Langkah 14) menghitung hasil akhir.

```text
INPUT  : matriks biaya C[i][j], supply S[i], demand D[j]
OUTPUT : alokasi X[i][j] dan total biaya TCC

A. PERSIAPAN (Langkah 1 sampai 3, sama seperti CSM)
Langkah 1:  BACA m, n, C, S, D
Langkah 2:  UNTUK setiap baris i
                TC[i]  <- jumlah biaya pada baris i
                TCS[i] <- TC[i] x S[i]
Langkah 3:  UNTUK setiap kolom j
                FLC[j] <- baris dengan biaya terkecil di kolom j
                          (jika seri, pilih baris dengan TC terbesar)
                X[FLC[j]][j] <- D[j]          // seluruh demand kolom j ke sel FLC

B. ITERASI (Langkah 4 sampai 13)
Langkah 4:  UNTUK setiap baris i
                TA[i] <- jumlah alokasi baris i
                status[i] <- ER jika TA[i] > S[i], NR jika TA[i] < S[i],
                             SATISFIED jika TA[i] = S[i]
Langkah 5:  JIKA tidak ada baris ER MAKA lanjut ke Langkah 14
            // Langkah 6 sampai 8 diulang untuk setiap sel ER (Flowchart panel b)
Langkah 6:  UNTUK setiap sel (i, j) dengan status[i] = ER dan X[i][j] > 0
                UNTUK setiap baris k = NR
                    Diff <- C[k][j] - C[i][j]          // rute langsung
                B <- Diff langsung terkecil sel ini
Langkah 7:      UNTUK setiap baris p = SATISFIED
                    titip <- C[p][j] - C[i][j]
                    smin  <- min (C[k][j2] - C[p][j2])  // X[p][j2] > 0, k = NR
Langkah 7a:         JIKA titip + smin > B MAKA coret baris p (lewati)
Langkah 7b:         UNTUK setiap kolom j2 != j dengan X[p][j2] > 0
                        UNTUK setiap baris k = NR
                            Diff <- titip + (C[k][j2] - C[p][j2])   // rute berantai
Langkah 8:      Diff_cell <- min (B, semua Diff berantai)
Langkah 9:  SDiff <- Diff_cell terkecil di antara semua sel ER
Langkah 9a: JIKA seri MAKA pilih baris tujuan k dengan TC terbesar,
            lalu rute langsung, lalu baris ER dengan indeks terkecil
Langkah 10: Ambil sel terpilih beserta rutenya
Langkah 11: TU <- min (TA[i] - S[i], S[k] - TA[k], X[i][j],
                       X[p][j2] jika rute berantai)
Langkah 12: JIKA rute terpilih langsung MAKA lanjut ke Langkah 13B
            SELAIN ITU lanjut ke Langkah 13A
Langkah 13A: X[i][j]  <- X[i][j]  - TU     // baris ER melepas
             X[p][j]  <- X[p][j]  + TU     // dititipkan ke baris perantara
             X[p][j2] <- X[p][j2] - TU     // baris perantara menyerahkan
             X[k][j2] <- X[k][j2] + TU     // diterima baris NR
Langkah 13B: X[i][j] <- X[i][j] - TU
             X[k][j] <- X[k][j] + TU
            KEMBALI ke Langkah 4   // TA baris perantara tidak berubah: masuk TU, keluar TU

C. SELESAI (Langkah 14)
Langkah 14: TCC <- jumlah C[i][j] x X[i][j] untuk semua sel
            CETAK alokasi X dan TCC
```

---

## 7. Implementasi Program

Implementasi ada pada [`CSMPerantara.c`](CSMPerantara.c) (bahasa C). Komponen utamanya:

| Fungsi | Peran |
|---|---|
| `compute()` | Membaca input, menghitung TC dan TCS, menjalankan alokasi FLC, lalu mengulang iterasi sampai semua baris Satisfied |
| `minimumCell()` | Menentukan FLC tiap kolom (seri: TC terbesar) dan mengalokasikan demand |
| `updateStatus()` | Menentukan status baris: 1 = Satisfied, 2 = Need Supply, 3 = Excess Row |
| `chooseMove()` | Untuk tiap sel ER menghitung Diff langsung dan Diff berantai, memilih rute terbaik, dan mencetak tabelnya |
| `dfs()` | Mencari rute dari baris ER ke baris NR dengan maksimal `MAXHOP` langkah. Langkah pertama dikunci pada kolom $j$ sel ER, langkah berikutnya hanya lewat baris Satisfied |
| `sminRow()` | Menghitung $s_{\min}(p)$, biaya serah terkecil dari baris perantara $p$ ke baris NR, untuk aturan batas biaya |
| `record()` | Menghitung $TU$ suatu rute dan menyimpannya bila lebih baik |
| `better()` | Aturan pembanding rute: Diff terkecil, TC baris tujuan terbesar, rute terpendek, baris ER terkecil |
| `runFolder()` | Menjalankan semua file `.txt` dalam satu folder dan menulis hasil serta ringkasan ke `csmBaruBatas.txt` |

Potongan inti penghitungan Diff berantai:

```c
/* dfs(): dari baris r, coba semua kolom j berisi unit, ke semua baris k yang belum dipakai */
for (j = 0; j < col; j++) {
    if (forcedCol >= 0 && j != forcedCol) continue;   /* langkah pertama: kolom sel ER */
    if (!supply[r][j]) continue;                      /* harus ada unit untuk dipindah */
    for (k = 0; k < row; k++) {
        if (used & (1 << k)) continue;
        /* unit di (r,j) pindah ke (k,j) -> biaya C[k][j] - C[r][j] */
        dfs(k, cost + matrix[k][j] - matrix[r][j], used | (1 << k), src, -1);
    }
}
```

Jika baris tujuan berstatus NR, rute dicatat. Jika berstatus Satisfied dan jumlah langkah belum mencapai `MAXHOP`, pencarian dilanjutkan. Total Diff adalah jumlah biaya tiap langkah, sehingga untuk rute dua langkah hasilnya persis $(C_{pj}-C_{ij}) + (C_{kj_2}-C_{pj_2})$.

Catatan kesesuaian dengan metode pada bagian 3:

- Aturan seri (`better()`) dan rumus $TU$ (`record()`) sama dengan bagian 3.4.
- Aturan batas biaya (bagian 3.3) diatur dengan konstanta `BATAS` (default `1`, aktif). Untuk tiap sel ER, program lebih dulu menghitung $B$ dari rute langsung, lalu mencoret baris perantara $p$ bila titip $+\ s_{\min}(p) > B$ (fungsi `sminRow()`). Pada `MAXHOP=3`, $s_{\min}(p)$ juga memperhitungkan serah lewat baris Satisfied kedua, sehingga tetap menjadi batas bawah. Karena itu hasil dengan `BATAS=1` dan `BATAS=0` selalu sama; aturan ini hanya mengurangi rute yang diperiksa. Nilai $B$ dan baris yang dicoret dicetak pada `STEP 4`. Kompilasi dengan `-DBATAS=0` untuk mematikan aturan ini.
- Konstanta `MAXHOP` mengatur panjang rute: `1` hanya rute langsung, `2` satu baris perantara, `3` sampai dua baris perantara (default). Hasil pada bagian 10 diperoleh dengan pengaturan default.

---

## 8. Contoh Perhitungan Langkah demi Langkah

Contoh memakai dataset [`G3_P13.txt`](69/G3_P13.txt) berukuran 3×4. Contoh ini membutuhkan tiga iterasi: iterasi pertama dan kedua memakai rute langsung, iterasi ketiga memakai rute berantai.

Setiap langkah pada contoh diberi nomor yang sama dengan langkah pada daftar langkah (bagian 5), kotak pada flowchart (bagian 4), dan baris pada pseudocode (bagian 6), sehingga pembaca dapat mengikuti langkah yang sama di ketiganya. Langkah 6 sampai 8 digambarkan pada panel (b) flowchart dan diterapkan pada setiap sel ER.

### 8.1 Iterasi 1

**Langkah 1:** matriks TP 3×4. Total supply dan total demand sama-sama 600.

| | D1 | D2 | D3 | D4 | Supply |
|---|---:|---:|---:|---:|---:|
| **S1** | 7 | 3 | 8 | 2 | 100 |
| **S2** | 5 | 6 | 11 | 12 | 200 |
| **S3** | 10 | 4 | 7 | 6 | 300 |
| **Demand** | 80 | 170 | 190 | 160 | 600 |

**Langkah 2:** $TC_1 = 7+3+8+2 = 20$, $TCS_1 = 20 \times 100 = 2.000$. $TC_2 = 34$, $TCS_2 = 6.800$. $TC_3 = 27$, $TCS_3 = 8.100$.

**Langkah 3:** FLC D1 = 5 (S2), D2 = 3 (S1), D3 = 7 (S3), D4 = 2 (S1). Tidak ada seri.

**Langkah 4:**

| | D1 | D2 | D3 | D4 | Supply | TA | Status |
|---|---:|---:|---:|---:|---:|---:|:--|
| **S1** | 7 | 3 [170] | 8 | 2 [160] | 100 | 330 | ER (lebih 230) |
| **S2** | 5 [80] | 6 | 11 | 12 | 200 | 80 | NR (kurang 120) |
| **S3** | 10 | 4 | 7 [190] | 6 | 300 | 190 | NR (kurang 110) |
| **Demand** | 80 | 170 | 190 | 160 | 600 | | |

**Langkah 5-6:** masih ada ER (S1). Sel ER yang berisi unit adalah (1,2) dan (1,4). Baris NR adalah S2 dan S3.

- Sel (1,2): ke S2 $= 6 - 3 = 3$, ke S3 $= 4 - 3 = 1$, sehingga $B = 1$.
- Sel (1,4): ke S2 $= 12 - 2 = 10$, ke S3 $= 6 - 2 = 4$, sehingga $B = 4$.

**Langkah 7-8:** belum ada baris Satisfied, jadi belum ada rute berantai.

| Sel ER | Diff langsung | Diff berantai | Diff sel |
|---|---|---|---:|
| (1,2), biaya 3 | S2: 3, S3: 1 ($B = 1$) | - | 1 |
| (1,4), biaya 2 | S2: 10, S3: 4 ($B = 4$) | - | 4 |

**Langkah 9-13B:** SDiff = 1 tanpa seri. Pilih sel (1,2) dengan rute langsung ke S3. $TU = \min(230, 110, 170) = 110$. Pindahkan 110 unit dari $X_{12}$ ke $X_{32}$. Biaya bertambah $110 \times 1 = 110$.

| | D1 | D2 | D3 | D4 | Supply | TA | Status |
|---|---:|---:|---:|---:|---:|---:|:--|
| **S1** | 7 | 3 [60] | 8 | 2 [160] | 100 | 220 | ER (lebih 120) |
| **S2** | 5 [80] | 6 | 11 | 12 | 200 | 80 | NR (kurang 120) |
| **S3** | 10 | 4 [110] | 7 [190] | 6 | 300 | 300 | Satisfied |

### 8.2 Iterasi 2

**Langkah 6:** baris NR tinggal S2. Sel (1,2): $B = 6 - 3 = 3$. Sel (1,4): $B = 12 - 2 = 10$.

**Langkah 7:** S3 sudah Satisfied sehingga dapat menjadi baris perantara. S3 berisi unit di D2 (110) dan D3 (190), jadi $s_{\min}(S3) = \min(C_{22} - C_{32},\ C_{23} - C_{33}) = \min(6-4,\ 11-7) = 2$.

- Sel (1,2): titip $= C_{32} - C_{12} = 4 - 3 = 1$. Karena $1 + 2 = 3$ tidak lebih besar dari $B = 3$, S3 tidak dicoret. Serah hanya bisa lewat D3 (D2 adalah kolom sel itu sendiri): $11 - 7 = 4$. Diff berantai $= 1 + 4 = 5$.
- Sel (1,4): titip $= C_{34} - C_{14} = 6 - 2 = 4$. Karena $4 + 2 = 6 \le B = 10$, S3 tidak dicoret. Serah lewat D2: $6 - 4 = 2$, Diff berantai $= 6$. Serah lewat D3: $11 - 7 = 4$, Diff berantai $= 8$.

**Langkah 8:**

| Sel ER | Diff langsung ($B$) | Diff berantai (lewat S3) | Diff sel |
|---|---|---|---:|
| (1,2), biaya 3 | S2: 3 | serah di D3: $1 + 4 = 5$ | 3 (langsung) |
| (1,4), biaya 2 | S2: 10 | serah di D2: $4 + 2 = 6$; serah di D3: $4 + 4 = 8$ | 6 (berantai) |

**Langkah 9-13B:** SDiff = 3 tanpa seri. Pilih sel (1,2) dengan rute langsung ke S2. $TU = \min(120, 120, 60) = 60$. Biaya bertambah $60 \times 3 = 180$.

| | D1 | D2 | D3 | D4 | Supply | TA | Status |
|---|---:|---:|---:|---:|---:|---:|:--|
| **S1** | 7 | 3 | 8 | 2 [160] | 100 | 160 | ER (lebih 60) |
| **S2** | 5 [80] | 6 [60] | 11 | 12 | 200 | 140 | NR (kurang 60) |
| **S3** | 10 | 4 [110] | 7 [190] | 6 | 300 | 300 | Satisfied |

### 8.3 Iterasi 3

**Langkah 6:** satu-satunya sel ER yang masih berisi unit adalah (1,4) dengan 160 unit. Baris NR hanya S2, sehingga $B = 12 - 2 = 10$. Inilah Diff yang akan dipakai CSM.

**Langkah 7:** $s_{\min}(S3) = \min(2, 4) = 2$. Titip ke S3 $= C_{34} - C_{14} = 6 - 2 = 4$. Karena $4 + 2 = 6 \le 10$, S3 tidak dicoret. Serah lewat D2: $6 - 4 = 2$, Diff berantai $= 6$. Serah lewat D3: $11 - 7 = 4$, Diff berantai $= 8$.

**Langkah 8:** Diff sel $= \min(10, 6, 8) = 6$, dengan rute berantai S1 ke S3 di D4, lalu S3 ke S2 di D2.

| Sel ER | Diff langsung ($B$) | Diff berantai (lewat S3) | Diff sel |
|---|---|---|---:|
| (1,4), biaya 2 | S2: 10 | serah di D2: $4 + 2 = 6$; serah di D3: $4 + 4 = 8$ | 6 (berantai) |

**Langkah 9-11:** SDiff = 6 tanpa seri. $TU = \min(\text{kelebihan S1} = 60,\ \text{kekurangan S2} = 60,\ X_{14} = 160,\ X_{32} = 110) = 60$.

**Langkah 12-13A:** rute berantai, pindahkan 60 unit lewat 4 sel: $X_{14}$ 160 menjadi 100 (S1 melepas), $X_{34}$ 0 menjadi 60 (titip ke S3), $X_{32}$ 110 menjadi 50 (S3 menyerahkan), dan $X_{22}$ 60 menjadi 120 (S2 menerima). TA S3 tetap 300. Biaya bertambah $60 \times 6 = 360$.

### 8.4 Hasil akhir

| | D1 | D2 | D3 | D4 | Supply | TA | Status |
|---|---:|---:|---:|---:|---:|---:|:--|
| **S1** | 7 | 3 | 8 | 2 [100] | 100 | 100 | Satisfied |
| **S2** | 5 [80] | 6 [120] | 11 | 12 | 200 | 200 | Satisfied |
| **S3** | 10 | 4 [50] | 7 [190] | 6 [60] | 300 | 300 | Satisfied |
| **Demand** | 80 | 170 | 190 | 160 | 600 | | |

Semua baris Satisfied, sehingga lanjut ke Langkah 14:

$$
TCC = (5 \times 80) + (6 \times 120) + (2 \times 100) + (4 \times 50) + (7 \times 190) + (6 \times 60) = 3{.}210
$$

Hasil ini sama dengan solusi optimal (3.210). **CSM** melakukan pemindahan yang sama pada iterasi pertama dan kedua, tetapi pada iterasi ketiga hanya bisa memindahkan 60 unit langsung dari $X_{14}$ ke $X_{24}$ dengan Diff = 10:

| | D1 | D2 | D3 | D4 | Supply |
|---|---:|---:|---:|---:|---:|
| **S1** | 7 | 3 | 8 | 2 [100] | 100 |
| **S2** | 5 [80] | 6 [60] | 11 | 12 [60] | 200 |
| **S3** | 10 | 4 [110] | 7 [190] | 6 | 300 |
| **Demand** | 80 | 170 | 190 | 160 | 600 |

$TCC_{\text{CSM}} = (5 \times 80) + (6 \times 60) + (12 \times 60) + (2 \times 100) + (4 \times 110) + (7 \times 190) = 3{.}450$. Selisihnya 240, yaitu $60 \times (10 - 6)$.

### 8.5 Contoh pencoretan baris perantara

Contoh 3×4 di atas tidak memerlukan pencoretan karena hanya ada satu baris Satisfied. Tabel berikut adalah kondisi di tengah proses sebuah TP 7×4 dengan 2 baris ER (S1, S2), 2 baris Satisfied (S3, S4), dan 3 baris NR (S5, S6, S7). Kondisi ini hanya muncul setelah ada pemindahan sebelumnya, karena pada alokasi awal semua unit berada di sel FLC dan biaya serah tidak negatif.

| | D1 | D2 | D3 | D4 | Supply | TA | Status |
|---|---:|---:|---:|---:|---:|---:|:--|
| **S1** | 4 [10] | 6 [5] | 9 | 9 | 12 | 15 | ER (lebih 3) |
| **S2** | 8 | 5 [6] | 4 [4] | 9 | 8 | 10 | ER (lebih 2) |
| **S3** | 9 | 13 | 11 | 10 [8] | 8 | 8 | Satisfied |
| **S4** | 6 | 7 | 5 [7] | 9 | 7 | 7 | Satisfied |
| **S5** | 8 [3] | 10 | 8 | 7 | 5 | 3 | NR (kurang 2) |
| **S6** | 9 | 10 [1] | 9 | 9 | 3 | 1 | NR (kurang 2) |
| **S7** | 9 | 10 | 9 | 9 | 1 | 0 | NR (kurang 1) |
| **Demand** | 13 | 12 | 11 | 8 | 44 | | |

**Langkah 6:** untuk sel (1,1) berisi 10 unit, Diff langsung ke S5 $= 8 - 4 = 4$, ke S6 $= 9 - 4 = 5$, ke S7 $= 9 - 4 = 5$, sehingga $B = 4$.

**Langkah 7:** periksa kedua baris Satisfied.

- **S3:** titip $= C_{31} - C_{11} = 9 - 4 = 5$. S3 hanya berisi unit di D4, sehingga $s_{\min}(S3) = \min(7-10,\ 9-10,\ 9-10) = -3$. Karena $5 - 3 = 2 \le B = 4$, S3 tidak dicoret (Langkah 7b). Diff berantai ke S5 lewat D4 $= 5 + (7 - 10) = 2$.
- **S4:** titip $= C_{41} - C_{11} = 6 - 4 = 2$. S4 hanya berisi unit di D3, sehingga $s_{\min}(S4) = \min(8-5,\ 9-5,\ 9-5) = 3$. Karena $2 + 3 = 5 > B = 4$, S4 dicoret (Langkah 7a).

**Langkah 8-11:** Diff sel (1,1) $= \min(4, 2) = 2$ dengan rute berantai S1 ke S3 di D1, lalu S3 ke S5 di D4. $TU = \min(3, 2, 10, 8) = 2$, sehingga biaya bertambah $2 \times 2 = 4$. Jika S3 dicoret hanya karena titip $> B$ ($5 > 4$), rute ini akan hilang dan metode memakai rute langsung dengan tambahan biaya $2 \times 4 = 8$. Contoh ini menunjukkan mengapa pencoretan memakai titip $+ s_{\min}$, bukan titip saja.

---

## 9. Cara Menjalankan Program

### 9.1 Kompilasi

Dibutuhkan GCC (MinGW pada Windows).

```bash
# CSM-Perantara (default: MAXHOP=3, aturan batas biaya aktif)
gcc -O2 -o csm_perantara CSMPerantara.c

# Hanya rute langsung (MAXHOP=1)
gcc -O2 -DMAXHOP=1 -o csm_langsung CSMPerantara.c

# Satu baris perantara (MAXHOP=2)
gcc -O2 -DMAXHOP=2 -o csm_hop2 CSMPerantara.c

# Tanpa aturan batas biaya (semua rute diperiksa)
gcc -O2 -DBATAS=0 -o csm_tanpa_batas CSMPerantara.c
```

### 9.2 Menjalankan

```bash
./csm_perantara
```

Menu program:

```text
1 = Default (input.txt)
2 = Custom (ketik nama file)
3 = Semua file .txt dalam satu folder (hasil -> csmBaruBatas.txt)
4 = Exit
```

Untuk menjalankan seluruh 69 dataset sekaligus, pilih `3`, lalu ketik nama folder, misalnya `69`. Hasil lengkap semua iterasi dan ringkasan TCC tiap file ditulis ke `csmBaruBatas.txt`.

> **Penting:** nama folder/file **tidak boleh mengandung spasi** dan jangan diberi tanda kutip. Jalankan dari folder yang berisi folder `69`.

### 9.3 Format input

```text
m n

c[1][1] c[1][2] ... c[1][n]
...
c[m][1] c[m][2] ... c[m][n]

s[1] s[2] ... s[m]

d[1] d[2] ... d[n]

(opsional) nilai TCC referensi
```

`m` adalah jumlah supply, `n` jumlah demand, `c` matriks biaya, `s` supply, dan `d` demand. Angka terakhir pada file adalah nilai referensi dan **tidak dibaca** oleh program.

Contoh `G1_N01.txt`:

```text
3 3

32 40 120
60 68 104
200 80 60

20 30 45
30 35 30

5600
```

### 9.4 Format output

Pada tiap iterasi program mencetak tabel biaya dan alokasi (`biaya [alokasi]`), supply, TC, TCS, TA, dan status tiap baris. Baris `STEP 4` memperlihatkan Diff langsung dan Diff berantai tiap sel ER, serta nilai $B$ dan baris perantara yang dicoret. Baris `STEP 5` dan `STEP 6` menyebut sel terpilih, rute, dan jumlah unit. Pada akhir, program mencetak `TCC`.

---

## 10. Hasil Pengujian

### 10.1 Dataset

Evaluasi memakai 69 dataset TP seimbang dari empat sumber: 29 dataset dari jurnal (N01-N34), enam dataset dari studi IBFS terbaru (`G1_P17`-`G1_P19`, `G3_P02`, `G3_P13`, `G3_P20`) [11, 13, 15], tujuh dataset dari studi *Supply Average Method* (`G8_RBSM3`, `G8_RBSM5`, dan lima dataset industri `G9_R1`-`G9_R5`) [31], serta 27 dataset penulis dari kompilasi dataset [32]. Dataset dikelompokkan menjadi sembilan grup (G1 sampai G9) dari matriks kecil ke besar, dengan ukuran 3×2 sampai 30×32 dan 2×94, sehingga mencakup 18 ukuran matriks. Solusi optimal diperoleh dengan pemrograman linear. Semua dataset ada di folder [`69/`](69) dan di kompilasi dataset [32].

<details>
<summary><b>Tabel daftar 69 dataset</b> (klik untuk membuka)</summary>

| No | Sumber | Nama | Ukuran | Solusi Optimal |
|:-:|:--|:--|:-:|--:|
| 1 | Ramadan & Ramadan [20] | `G1_N01` | 3×3 | 5.600 |
| 2 | Amaliah dkk. [5] | `G1_N12` | 3×3 | 425 |
| 3 | Amreen & Venkateswarlu [24] | `G1_N21` | 3×3 | 4.205 |
| 4 | Dataset penulis [32] | `G1_P07` | 3×3 | 291 |
| 5 | Dataset penulis [32] | `G1_P11` | 3×2 | 600 |
| 6 | Wireko dkk. [13] | `G1_P17` | 3×3 | 475 |
| 7 | Wireko dkk. [13] | `G1_P18` | 3×3 | 555 |
| 8 | Wireko dkk. [13] | `G1_P19` | 3×3 | 1.390 |
| 9 | Edward Samuel [21] | `G2_N02` | 3×4 | 28 |
| 10 | Juman & Hoque [9] | `G2_N14` | 3×4 | 920 |
| 11 | Ahmed dkk. [11] | `G2_N15` | 3×4 | 156 |
| 12 | Rafi & Islam [2] | `G2_N22` | 3×4 | 12.075 |
| 13 | Kaur dkk. [22] | `G2_N23` | 3×4 | 23 |
| 14 | Dataset penulis [32] | `G2_P12` | 3×4 | 180 |
| 15 | Ji & Chu [28] | `G3_N31` | 3×4 | 1.480 |
| 16 | Amreen dkk. [25] | `G3_N33` | 3×3 | 1.250 |
| 17 | Dataset penulis [32] | `G3_N35` | 3×4 | 280 |
| 18 | Ahmed dkk. [11] | `G3_P02` | 3×4 | 2.850 |
| 19 | Dataset penulis [32] | `G3_P03` | 3×4 | 149 |
| 20 | Dataset penulis [32] | `G3_P04` | 3×4 | 450 |
| 21 | Dataset penulis [32] | `G3_P09` | 3×3 | 845 |
| 22 | Boah dkk. [15] | `G3_P13` | 3×4 | 3.210 |
| 23 | Wireko dkk. [13] | `G3_P20` | 3×4 | 3.320 |
| 24 | Dataset penulis [32] | `G3_S07` | 3×4 | 305 |
| 25 | Das dkk. [23] | `G4_N07` | 3×4 | 1.160 |
| 26 | Amaliah dkk. [5] | `G4_N10` | 3×4 | 910 |
| 27 | Amaliah dkk. [5] | `G4_N11` | 3×4 | 2.460 |
| 28 | Amreen & Venkateswarlu [24] | `G4_N16` | 3×4 | 1.510 |
| 29 | Amreen & Venkateswarlu [24] | `G4_N17` | 3×4 | 743 |
| 30 | Juman & Hoque [9] | `G4_N25` | 3×4 | 809 |
| 31 | Kousalya & Malarvizhi [12] | `G4_N29` | 3×4 | 3.857 |
| 32 | Dataset penulis [32] | `G4_P01` | 3×4 | 605 |
| 33 | Wireko dkk. [13] | `G5_N06` | 4×4 | 7.750 |
| 34 | Amreen & Venkateswarlu [24] | `G5_N13` | 3×3 | 4.525 |
| 35 | Dataset penulis [32] | `G5_N18` | 3×4 | 1.650 |
| 36 | Juman & Hoque [9] | `G5_N24` | 3×4 | 3.460 |
| 37 | Korukoğlu & Balli [7] | `G5_N27` | 5×5 | 59.356 |
| 38 | Dataset penulis [32] | `G5_N28` | 4×4 | 2.090 |
| 39 | Ahmed dkk. [27] | `G5_N30` | 3×3 | 465 |
| 40 | Kaur dkk. [22] | `G6_N04` | 3×5 | 1.580 |
| 41 | Das dkk. [23] | `G6_N09` | 4×4 | 111 |
| 42 | Babu dkk. [6] | `G6_N32` | 4×5 | 1.780 |
| 43 | Sahito [29] | `G6_N34` | 4×5 | 510 |
| 44 | Dataset penulis [32] | `G6_P05` | 3×5 | 290 |
| 45 | Dataset penulis [32] | `G6_P10` | 4×6 | 212 |
| 46 | Dataset penulis [32] | `G6_RBSM1` | 5×5 | 18.855 |
| 47 | Dataset penulis [32] | `G6_RBSM2` | 5×5 | 153.500 |
| 48 | Dataset penulis [32] | `G6_S04` | 5×7 | 3.125 |
| 49 | Karagul & Sahin [1] | `G7_N03` | 5×5 | 1.102 |
| 50 | Ahmed dkk. [3] | `G7_N05` | 4×4 | 410 |
| 51 | Patel dkk. [26] | `G7_N26` | 4×5 | 490 |
| 52 | Dataset penulis [32] | `G7_P06` | 4×4 | 49 |
| 53 | Dataset penulis [32] | `G7_P08` | 4×6 | 10.625 |
| 54 | Dataset penulis [32] | `G7_P14` | 3×5 | 175 |
| 55 | Dataset penulis [32] | `G7_P15` | 3×6 | 10.830 |
| 56 | Dataset penulis [32] | `G7_P16` | 4×3 | 325 |
| 57 | Amaliah dkk. [31] | `G8_RBSM3` | 11×12 | 1.044.180 |
| 58 | Dataset penulis [32] | `G8_RBSM4` | 11×12 | 92.212 |
| 59 | Amaliah dkk. [31] | `G8_RBSM5` | 11×12 | 116.020 |
| 60 | Dataset penulis [32] | `G8_S01` | 10×10 | 5.067 |
| 61 | Dataset penulis [32] | `G8_S02` | 15×15 | 1.080 |
| 62 | Dataset penulis [32] | `G8_S03` | 13×13 | 885 |
| 63 | Dataset penulis [32] | `G8_S05` | 22×21 | 1.586 |
| 64 | Dataset penulis [32] | `G8_S06` | 30×32 | 4.702 |
| 65 | Amaliah dkk. [31] | `G9_R1` | 2×94 | 12.928.429 |
| 66 | Amaliah dkk. [31] | `G9_R2` | 2×94 | 13.657.053 |
| 67 | Amaliah dkk. [31] | `G9_R3` | 2×94 | 12.296.587 |
| 68 | Amaliah dkk. [31] | `G9_R4` | 2×94 | 14.117.586 |
| 69 | Amaliah dkk. [31] | `G9_R5` | 2×94 | 14.017.419 |

</details>

### 10.2 Metode pembanding dan metrik

CSM-Perantara dibandingkan dengan CSM asli dan 18 metode IBFS lain. **Seluruh tabel pada bagian ini memakai 20 metode yang sama dengan urutan yang sama:**

> NWCM, LCM, VAM, TOCM-MT, BCE, SSM, SAM, RBSM, JHM, Avg-LCM, AMM, EXP-ICHW, Fractional VAM, IHW, MRM, PowerRank, RBS-CS, RCWMCAM, CSM, dan CSM-Perantara.

Pengecualian hanya pada tabel *Improvement Percentage*, yang membandingkan CSM-Perantara terhadap 19 metode lain dengan urutan yang sama, serta tabel yang khusus membandingkan CSM dengan CSM-Perantara.

Lima metrik yang dipakai:

| Metrik | Rumus / arti |
|---|---|
| **Accuracy Percentage (AP)** | $AP = \dfrac{\text{jumlah dataset dengan IBFS optimal}}{\text{jumlah dataset}} \times 100\%$ |
| **Deviation Percentage (Dv)** | $Dv = \dfrac{IBFS - \text{Solusi Optimal}}{\text{Solusi Optimal}} \times 100\%$ |
| **Improvement Percentage (IP)** | $IP = \dfrac{IBFS_{\text{pembanding}} - IBFS_{\text{CSM-Perantara}}}{IBFS_{\text{pembanding}}} \times 100\%$. Positif berarti CSM-Perantara lebih baik |
| **FNOCS** | *Frequency of the Number of Optimal Cost Solutions*: jumlah dataset optimal per ukuran matriks |
| **Jumlah Iterasi** | Jumlah iterasi Stepping-Stone dari IBFS sampai solusi optimal |

Tanda `*` berarti hasil sama dengan solusi optimal. Tanda `†` berarti metode tidak menghasilkan solusi yang valid (solusi tidak layak untuk BCE, atau program tidak selesai untuk JHM). Hasil bertanda `†` tidak dihitung optimal dan tidak ikut rata-rata.

### 10.3 Hasil IBFS tiap metode

<details>
<summary><b>Tabel IBFS 20 metode pada 69 dataset</b> (klik untuk membuka)</summary>

| No | Nama | NWCM | LCM | VAM | TOCM-MT | BCE | SSM | SAM | RBSM | JHM | Avg-LCM | AMM | EXP-ICHW | Fractional VAM | IHW | MRM | PowerRank | RBS-CS | RCWMCAM | CSM | CSM-Perantara | Optimal |
|:-:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | `G1_N01` | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | 5.600\* | **5.600\*** | 5.600 |
| 2 | `G1_N12` | 545 | 433 | 425\* | 439 | 439 | 425\* | 425\* | 425\* | 439 | 425\* | 425\* | 425\* | 433 | 425\* | 425\* | 425\* | 425\* | 439 | 439 | **425\*** | 425 |
| 3 | `G1_N21` | 5.295 | 4.329 | 4.205\* | 4.205\* | 4.429 | 4.205\* | 4.205\* | 4.205\* | 4.429 | 4.205\* | 4.205\* | 4.205\* | 4.205\* | 4.205\* | 4.205\* | 4.205\* | 4.205\* | 4.429 | 4.429 | **4.205\*** | 4.205 |
| 4 | `G1_P07` | 329 | 319 | 327 | 291\* | 291\* | 291\* | 291\* | 327 | 327 | 291\* | 291\* | 291\* | 327 | 291\* | 319 | 291\* | 291\* | 327 | 327 | **291\*** | 291 |
| 5 | `G1_P11` | 1.185 | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | 600\* | **600\*** | 600 |
| 6 | `G1_P17` | 770 | 605 | 490 | 475\* | 490 | 490 | 475\* | 490 | 475\* | 475\* | 475\* | 475\* | 490 | 475\* | 475\* | 475\* | 475\* | 475\* | 490 | **475\*** | 475 |
| 7 | `G1_P18` | 730 | 555\* | 555\* | 555\* | 555\* | 555\* | 555\* | 555\* | 555\* | 555\* | 555\* | 610 | 555\* | 555\* | 555\* | 555\* | 555\* | 610 | 555\* | **555\*** | 555 |
| 8 | `G1_P19` | 1.500 | 1.450 | 1.500 | 1.440 | 1.450 | 1.450 | 1.450 | 1.450 | 1.390\* | 1.390\* | 1.390\* | 1.390\* | 1.390\* | 1.390\* | 1.390\* | 1.440 | 1.390\* | 1.500 | 1.450 | **1.390\*** | 1.390 |
| 9 | `G2_N02` | 42 | 28\* | 28\* | 28\* | 28\* | 28\* | 28\* | 28\* | 28\* | 28\* | 28\* | 34 | 38 | 28\* | 28\* | 38 | 28\* | 38 | 28\* | **28\*** | 28 |
| 10 | `G2_N14` | 980 | 960 | 960 | 930 | 920\* | 920\* | 920\* | 920\* | 920\* | 920\* | 960 | 920\* | 960 | 920\* | 960 | 920\* | 920\* | 920\* | 920\* | **920\*** | 920 |
| 11 | `G2_N15` | 226 | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 156\* | 164 | 156\* | **156\*** | 156 |
| 12 | `G2_N22` | 12.200 | 12.825 | 12.075\* | 12.200 | 12.700 | 12.075\* | 12.075\* | 12.075\* | † | 12.075\* | 12.200 | 12.075\* | 12.825 | 12.200 | 12.200 | 12.200 | 12.075\* | 12.700 | 12.075\* | **12.075\*** | 12.075 |
| 13 | `G2_N23` | 33 | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 23\* | 24 | 23\* | 23\* | 23\* | **23\*** | 23 |
| 14 | `G2_P12` | 220 | 200 | 180\* | 180\* | † | 180\* | 180\* | 180\* | 180\* | 180\* | 180\* | 200 | 180\* | 180\* | 180\* | 200 | 180\* | 180\* | 180\* | **180\*** | 180 |
| 15 | `G3_N31` | 1.990 | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | 1.480\* | **1.480\*** | 1.480 |
| 16 | `G3_N33` | 1.430 | 1.310 | 1.430 | 1.250\* | 1.310 | 1.310 | 1.310 | 1.310 | 1.430 | 1.250\* | 1.250\* | 1.250\* | 1.430 | 1.250\* | 1.250\* | 1.250\* | 1.250\* | 1.430 | 1.310 | **1.250\*** | 1.250 |
| 17 | `G3_N35` | 330 | 320 | 320 | 280\* | 280\* | 280\* | 280\* | 280\* | 280\* | 280\* | 280\* | 280\* | 320 | 280\* | 280\* | 280\* | 280\* | 320 | 280\* | **280\*** | 280 |
| 18 | `G3_P02` | 4.400 | 2.900 | 2.850\* | 2.850\* | 2.850\* | 2.900 | 2.850\* | 2.850\* | 2.850\* | 2.850\* | 2.850\* | 3.400 | 2.850\* | 2.850\* | 2.850\* | 2.850\* | 2.850\* | 3.400 | 2.850\* | **2.850\*** | 2.850 |
| 19 | `G3_P03` | 176 | 150 | 149\* | 149\* | 149\* | 149\* | 149\* | 150 | 149\* | 149\* | 149\* | 150 | 149\* | 149\* | 149\* | 150 | 149\* | 150 | 150 | **149\*** | 149 |
| 20 | `G3_P04` | 600 | 450\* | 450\* | 450\* | 590 | 450\* | 450\* | 450\* | 590 | 450\* | 450\* | 450\* | 450\* | 450\* | 570 | 450\* | 450\* | 450\* | 450\* | **450\*** | 450 |
| 21 | `G3_P09` | 1.460 | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 845\* | 1.265 | 845\* | **845\*** | 845 |
| 22 | `G3_P13` | 4.010 | 3.450 | 3.210\* | 3.210\* | 3.450 | 3.450 | 3.450 | 3.450 | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.210\* | 3.450 | 3.450 | **3.210\*** | 3.210 |
| 23 | `G3_P20` | 4.160 | 3.620 | 3.320\* | 3.620 | 3.320\* | 3.500 | 3.500 | 3.500 | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.320\* | 3.500 | **3.320\*** | 3.320 |
| 24 | `G3_S07` | 446 | 326 | 326 | 305\* | 305\* | 326 | 326 | 334 | 305\* | 305\* | 326 | 326 | 326 | 305\* | 305\* | 326 | 326 | 334 | 334 | **305\*** | 305 |
| 25 | `G4_N07` | 1.265 | 1.165 | 1.220 | 1.160\* | 1.170 | 1.165 | 1.165 | 1.160\* | 1.170 | 1.165 | 1.165 | 1.165 | 1.165 | 1.165 | 1.165 | 1.165 | 1.160\* | 1.280 | 1.160\* | **1.160\*** | 1.160 |
| 26 | `G4_N10` | 1.140 | 990 | 990 | 910\* | 910\* | 960 | 960 | 910\* | 960 | 910\* | 990 | 960 | 990 | 1.080 | 990 | 990 | 910\* | 960 | 910\* | **910\*** | 910 |
| 27 | `G4_N11` | 3.040 | 2.980 | 2.980 | 2.500 | 2.460\* | 2.500 | 2.500 | 2.460\* | 2.500 | 2.460\* | 2.980 | 2.500 | 2.980 | 3.280 | 2.500 | 2.980 | 2.460\* | 2.500 | 2.460\* | **2.460\*** | 2.460 |
| 28 | `G4_N16` | 1.650 | 1.650 | 1.590 | 1.530 | 1.530 | 1.510\* | 1.510\* | 1.590 | 1.530 | 1.590 | 1.590 | 1.510\* | 1.650 | 1.650 | 1.510\* | 1.650 | 1.510\* | 1.510\* | 1.510\* | **1.510\*** | 1.510 |
| 29 | `G4_N17` | 1.015 | 814 | 779 | 743\* | 743\* | 743\* | 743\* | 779 | 743\* | 743\* | 779 | 743\* | 779 | 814 | 781 | 743\* | 743\* | 743\* | 779 | **743\*** | 743 |
| 30 | `G4_N25` | 985 | 894 | 849 | 809\* | 809\* | 809\* | 809\* | 849 | 809\* | 809\* | 809\* | 809\* | 849 | 849 | 809\* | 809\* | 809\* | 809\* | 849 | **809\*** | 809 |
| 31 | `G4_N29` | 3.983 | 4.504 | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 3.857\* | 4.409 | 4.445 | 4.504 | 3.857\* | 3.857\* | 3.857\* | 4.389 | 3.857\* | **3.857\*** | 3.857 |
| 32 | `G4_P01` | 935 | 615 | 605\* | 605\* | 615 | 605\* | 605\* | 615 | 605\* | 605\* | 605\* | 605\* | 605\* | 605\* | 605\* | 615 | 605\* | 755 | 615 | **605\*** | 605 |
| 33 | `G5_N06` | 18.800 | 8.800 | 8.350 | 7.750\* | 8.350 | 7.750\* | 7.750\* | 7.750\* | 8.350 | 7.750\* | 7.950 | 9.700 | 7.750\* | 10.300 | 10.150 | 10.150 | 7.750\* | 7.750\* | 7.750\* | **7.750\*** | 7.750 |
| 34 | `G5_N13` | 5.925 | 4.550 | 5.125 | 5.225 | 4.525\* | 4.525\* | 4.525\* | 4.525\* | 4.525\* | 4.525\* | 4.550 | 4.525\* | 4.525\* | 4.525\* | 4.550 | 4.550 | 4.525\* | 5.125 | 4.525\* | **4.525\*** | 4.525 |
| 35 | `G5_N18` | 1.815 | 1.885 | 1.745 | 1.650\* | 1.695 | 1.650\* | 1.695 | 1.650\* | 1.695 | 1.650\* | 1.650\* | 1.850 | 1.695 | 1.885 | 1.650\* | 1.695 | 1.650\* | 1.705 | 1.650\* | **1.650\*** | 1.650 |
| 36 | `G5_N24` | 3.680 | 3.670 | 3.520 | 3.460\* | 3.460\* | 3.460\* | 3.460\* | 3.460\* | 3.460\* | 3.460\* | 3.570 | 3.520 | 3.640 | 3.510 | 3.710 | 3.520 | 3.460\* | 3.460\* | 3.460\* | **3.460\*** | 3.460 |
| 37 | `G5_N27` | 68.969 | 72.174 | 68.804 | 59.356\* | 64.499 | 59.356\* | 59.356\* | 59.356\* | 64.499 | 59.362 | 68.559 | 62.484 | 64.499 | 72.174 | 66.587 | 71.544 | 59.356\* | 69.862 | 59.356\* | **59.356\*** | 59.356 |
| 38 | `G5_N28` | 3.830 | 2.330 | 2.090\* | 2.090\* | 2.090\* | 2.090\* | 2.540 | 2.090\* | 2.540 | 2.090\* | 2.540 | 3.490 | 2.090\* | 3.490 | 2.280 | 2.330 | 2.090\* | 2.090\* | 2.090\* | **2.090\*** | 2.090 |
| 39 | `G5_N30` | 566 | 473 | 473 | 475 | 475 | 465\* | 465\* | 465\* | 475 | 465\* | 473 | 475 | 473 | 483 | 473 | 465\* | 465\* | 475 | 475 | **465\*** | 465 |
| 40 | `G6_N04` | 1.950 | 1.825 | 1.580\* | 1.580\* | 1.580\* | 1.625 | 1.580\* | 1.625 | 1.580\* | 1.580\* | 1.595 | 1.655 | 1.580\* | 1.625 | 1.685 | 1.595 | 1.580\* | 1.580\* | 1.580\* | **1.580\*** | 1.580 |
| 41 | `G6_N09` | 202 | 129 | 114 | 111\* | 111\* | 111\* | 111\* | 111\* | 114 | 111\* | 129 | 111\* | 114 | 129 | 129 | 111\* | 111\* | 114 | 111\* | **111\*** | 111 |
| 42 | `G6_N32` | 2.510 | 1.820 | 1.820 | 1.780\* | 1.780\* | 1.820 | 1.820 | 1.780\* | 1.780\* | 1.780\* | 1.820 | 1.780\* | 1.820 | 1.940 | 1.780\* | 1.820 | 1.780\* | 1.780\* | 1.780\* | **1.780\*** | 1.780 |
| 43 | `G6_N34` | 635 | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | 510\* | **510\*** | 510 |
| 44 | `G6_P05` | 363 | 295 | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 290\* | 295 | 290\* | 290\* | 303 | 290\* | **290\*** | 290 |
| 45 | `G6_P10` | 245 | 214 | 212\* | 212\* | 214 | 212\* | 212\* | 212\* | 214 | 212\* | 221 | 212\* | 212\* | 218 | 221 | 212\* | 221 | 243 | 221 | **212\*** | 212 |
| 46 | `G6_RBSM1` | 25.110 | 19.260 | 18.855\* | 18.855\* | 19.035 | 20.925 | 18.855\* | 18.855\* | 19.260 | 18.855\* | 18.855\* | 20.835 | 19.440 | 19.440 | 18.855\* | 18.855\* | 18.855\* | 19.665 | 18.855\* | **18.855\*** | 18.855 |
| 47 | `G6_RBSM2` | 211.000 | 156.000 | 153.500\* | 153.500\* | 153.500\* | 176.500 | 153.500\* | 153.500\* | 156.000 | 153.500\* | 153.500\* | 156.500 | 159.000 | 159.000 | 153.500\* | 153.500\* | 153.500\* | 167.000 | 153.500\* | **153.500\*** | 153.500 |
| 48 | `G6_S04` | 4.390 | 3.245 | 3.150 | 3.230 | † | 3.285 | 3.285 | 3.205 | 3.185 | 3.190 | 3.175 | 3.140 | 3.150 | 3.125\* | 3.230 | 3.230 | 3.125\* | 3.250 | 3.335 | **3.125\*** | 3.125 |
| 49 | `G7_N03` | 1.994 | 1.123 | 1.104 | 1.127 | 1.137 | 1.134 | 1.134 | 1.127 | 1.128 | 1.103 | 1.103 | 1.182 | 1.104 | 1.102\* | 1.102\* | 1.123 | 1.104 | 1.167 | 1.134 | **1.102\*** | 1.102 |
| 50 | `G7_N05` | 540 | 435 | 470 | 435 | 410\* | 430 | 430 | 430 | 420 | 430 | 435 | 415 | 430 | 410\* | 415 | 435 | 410\* | 470 | 430 | **410\*** | 410 |
| 51 | `G7_N26` | 1.286 | 748 | 490\* | 508 | 490\* | 490\* | 490\* | 490\* | 490\* | 502 | 490\* | 508 | 492 | 532 | 532 | 492 | 490\* | 535 | 490\* | **490\*** | 490 |
| 52 | `G7_P06` | 112 | 49\* | 49\* | 53 | 49\* | 49\* | 49\* | 53 | 49\* | 53 | 49\* | 49\* | 55 | 49\* | 49\* | 53 | 49\* | 63 | 91 | **49\*** | 49 |
| 53 | `G7_P08` | 14.050 | 10.750 | 11.000 | 10.750 | 10.850 | 10.625\* | 10.625\* | 10.625\* | 10.750 | 10.625\* | 10.750 | 10.850 | 11.000 | 10.625\* | 10.625\* | 11.050 | 10.625\* | 12.050 | 10.625\* | **10.625\*** | 10.625 |
| 54 | `G7_P14` | 234 | 176 | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 175\* | 176 | 176 | 175\* | 175\* | 175\* | **175\*** | 175 |
| 55 | `G7_P15` | 14.860 | 10.930 | 12.810 | 12.810 | 10.830\* | 10.830\* | 10.830\* | 10.830\* | 10.830\* | 10.830\* | 10.930 | 10.830\* | 10.830\* | 10.830\* | 10.930 | 11.070 | 10.830\* | 13.020 | 10.830\* | **10.830\*** | 10.830 |
| 56 | `G7_P16` | 490 | 325\* | 340 | 325\* | 325\* | 355 | 355 | 355 | 325\* | 325\* | 325\* | 325\* | 325\* | 325\* | 325\* | 325\* | 325\* | 340 | 355 | **325\*** | 325 |
| 57 | `G8_RBSM3` | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | 1.044.180\* | **1.044.180\*** | 1.044.180 |
| 58 | `G8_RBSM4` | 113.008 | 93.966 | 93.351 | 92.431 | 94.264 | 95.301 | 94.263 | 95.440 | 93.049 | 92.822 | 94.786 | 94.333 | 92.761 | 94.120 | 93.499 | 93.270 | 92.212\* | 95.798 | 95.440 | **92.212\*** | 92.212 |
| 59 | `G8_RBSM5` | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | 116.020\* | **116.020\*** | 116.020 |
| 60 | `G8_S01` | 9.616 | 6.421 | 5.148 | 5.129 | † | 5.420 | 5.420 | 5.531 | 5.187 | 5.246 | 5.129 | 5.346 | 5.247 | 5.067\* | 6.354 | 5.184 | 5.139 | 5.267 | 5.425 | **5.067\*** | 5.067 |
| 61 | `G8_S02` | 1.917 | 1.215 | 1.089 | 1.125 | † | 1.266 | 1.194 | 1.122 | 1.185 | 1.143 | 1.179 | 1.221 | 1.146 | 1.080\* | 1.164 | 1.212 | 1.110 | 1.194 | 1.164 | **1.080\*** | 1.080 |
| 62 | `G8_S03` | 2.520 | 966 | 948 | 1.020 | 1.104 | 1.089 | 1.020 | 1.071 | † | 951 | 1.092 | 1.008 | 1.047 | 885\* | 978 | 1.083 | 993 | 999 | 1.071 | **918** | 885 |
| 63 | `G8_S05` | 5.464 | 1.936 | 1.801 | 2.012 | 2.157 | 1.811 | 1.799 | 1.971 | 2.075 | 1.619 | 1.777 | 1.865 | 1.776 | 1.683 | 1.847 | 1.747 | 1.637 | 1.741 | 1.954 | **1.621** | 1.586 |
| 64 | `G8_S06` | 17.108 | 5.837 | 5.409 | 5.399 | 5.497 | 5.532 | 5.287 | 5.380 | 5.532 | 5.201 | 5.188 | 5.307 | 5.511 | 5.248 | 5.550 | 5.138 | 4.917 | 5.459 | 5.420 | **4.729** | 4.702 |
| 65 | `G9_R1` | 13.064.128 | 13.053.652 | 12.928.429\* | 12.965.785 | 12.928.429\* | 12.928.429\* | 12.928.429\* | 12.928.429\* | 12.928.429\* | 12.928.429\* | 13.006.080 | 12.972.557 | 12.955.542 | 13.033.924 | 13.013.818 | 12.949.363 | 12.928.429\* | 12.942.225 | 12.928.429\* | **12.928.429\*** | 12.928.429 |
| 66 | `G9_R2` | 13.784.886 | 13.809.464 | 13.657.053\* | 13.700.907 | 13.657.053\* | 13.657.053\* | 13.657.053\* | 13.657.053\* | 13.657.053\* | 13.657.053\* | 13.775.787 | 13.710.029 | 13.687.416 | 13.758.420 | 13.741.695 | 13.680.237 | 13.657.053\* | 13.687.999 | 13.657.053\* | **13.657.053\*** | 13.657.053 |
| 67 | `G9_R3` | 12.423.976 | 12.352.965 | 12.296.587\* | 12.322.885 | 12.296.587\* | 12.296.587\* | 12.296.587\* | 12.296.587\* | 12.296.587\* | 12.296.587\* | 12.324.912 | 12.326.115 | 12.313.501 | 12.509.016 | 12.403.008 | 12.317.782 | 12.296.587\* | 12.300.168 | 12.296.587\* | **12.296.587\*** | 12.296.587 |
| 68 | `G9_R4` | 14.252.225 | 14.274.203 | 14.117.586\* | 14.166.940 | 14.117.586\* | 14.117.586\* | 14.117.586\* | 14.117.586\* | 14.117.586\* | 14.117.586\* | 14.236.337 | 14.164.970 | 14.153.504 | 14.233.231 | 14.194.146 | 14.137.170 | 14.117.586\* | 14.125.779 | 14.117.586\* | **14.117.586\*** | 14.117.586 |
| 69 | `G9_R5` | 14.153.781 | 14.177.901 | 14.017.419\* | 14.074.887 | 14.017.419\* | 14.017.419\* | 14.017.419\* | 14.017.419\* | 14.017.419\* | 14.017.419\* | 14.148.941 | 14.073.708 | 14.065.856 | 14.202.967 | 14.095.538 | 14.040.471 | 14.017.419\* | 14.027.983 | 14.017.419\* | **14.017.419\*** | 14.017.419 |

</details>

CSM-Perantara mencapai solusi optimal pada **66 dari 69 dataset**. Contohnya pada `G3_P13`, IBFS CSM-Perantara adalah 3.210 (sama dengan optimal), sedangkan CSM asli menghasilkan 3.450.

### 10.4 Accuracy Percentage (AP)

| No | Metode | Optimal | Akurasi (%) |
|:-:|:--|--:|--:|
| 1 | NWCM | 3 | 4,35 |
| 2 | LCM | 14 | 20,29 |
| 3 | VAM | 36 | 52,17 |
| 4 | TOCM-MT | 42 | 60,87 |
| 5 | BCE | 42 | 60,87 |
| 6 | SSM | 45 | 65,22 |
| 7 | SAM | 48 | 69,57 |
| 8 | RBSM | 45 | 65,22 |
| 9 | JHM | 40 | 57,97 |
| 10 | Avg-LCM | 55 | 79,71 |
| 11 | AMM | 35 | 50,72 |
| 12 | EXP-ICHW | 34 | 49,28 |
| 13 | Fractional VAM | 28 | 40,58 |
| 14 | IHW | 40 | 57,97 |
| 15 | MRM | 35 | 50,72 |
| 16 | PowerRank | 30 | 43,48 |
| 17 | RBS-CS | 61 | 88,41 |
| 18 | RCWMCAM | 21 | 30,43 |
| 19 | CSM | 43 | 62,32 |
| 20 | **CSM-Perantara** | **66** | **95,65** |

CSM-Perantara memiliki akurasi tertinggi (95,65%), diikuti RBS-CS (88,41%) dan Avg-LCM (79,71%). Dibanding CSM asli (62,32%), CSM-Perantara menambah 23 solusi optimal pada 69 dataset yang sama.

### 10.5 Deviation Percentage (Dv)

Dv bernilai 0 bila IBFS sama dengan solusi optimal dan positif bila tidak optimal. Dv tidak mungkin negatif untuk solusi layak.

| No | Metode | Dv rata-rata (%) |
|:-:|:--|--:|
| 1 | NWCM | 44,04 |
| 2 | LCM | 6,80 |
| 3 | VAM | 3,57 |
| 4 | TOCM-MT | 2,11 |
| 5 | BCE | 2,72 |
| 6 | SSM | 2,56 |
| 7 | SAM | 2,12 |
| 8 | RBSM | 2,47 |
| 9 | JHM | 2,92 |
| 10 | Avg-LCM | 0,78 |
| 11 | AMM | 2,81 |
| 12 | EXP-ICHW | 4,40 |
| 13 | Fractional VAM | 3,98 |
| 14 | IHW | 4,44 |
| 15 | MRM | 3,56 |
| 16 | PowerRank | 3,78 |
| 17 | RBS-CS | 0,51 |
| 18 | RCWMCAM | 7,04 |
| 19 | CSM | 3,79 |
| 20 | **CSM-Perantara** | **0,09** |

<details>
<summary><b>Tabel Dv tiap dataset</b> (klik untuk membuka)</summary>

| No | Nama | NWCM | LCM | VAM | TOCM-MT | BCE | SSM | SAM | RBSM | JHM | Avg-LCM | AMM | EXP-ICHW | Fractional VAM | IHW | MRM | PowerRank | RBS-CS | RCWMCAM | CSM | CSM-Perantara |
|:-:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | `G1_N01` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 2 | `G1_N12` | 28,24 | 1,88 | 0,00 | 3,29 | 3,29 | 0,00 | 0,00 | 0,00 | 3,29 | 0,00 | 0,00 | 0,00 | 1,88 | 0,00 | 0,00 | 0,00 | 0,00 | 3,29 | 3,29 | **0,00** |
| 3 | `G1_N21` | 25,92 | 2,95 | 0,00 | 0,00 | 5,33 | 0,00 | 0,00 | 0,00 | 5,33 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 5,33 | 5,33 | **0,00** |
| 4 | `G1_P07` | 13,06 | 9,62 | 12,37 | 0,00 | 0,00 | 0,00 | 0,00 | 12,37 | 12,37 | 0,00 | 0,00 | 0,00 | 12,37 | 0,00 | 9,62 | 0,00 | 0,00 | 12,37 | 12,37 | **0,00** |
| 5 | `G1_P11` | 97,50 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 6 | `G1_P17` | 62,11 | 27,37 | 3,16 | 0,00 | 3,16 | 3,16 | 0,00 | 3,16 | 0,00 | 0,00 | 0,00 | 0,00 | 3,16 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,16 | **0,00** |
| 7 | `G1_P18` | 31,53 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 9,91 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 9,91 | 0,00 | **0,00** |
| 8 | `G1_P19` | 7,91 | 4,32 | 7,91 | 3,60 | 4,32 | 4,32 | 4,32 | 4,32 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,60 | 0,00 | 7,91 | 4,32 | **0,00** |
| 9 | `G2_N02` | 50,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 21,43 | 35,71 | 0,00 | 0,00 | 35,71 | 0,00 | 35,71 | 0,00 | **0,00** |
| 10 | `G2_N14` | 6,52 | 4,35 | 4,35 | 1,09 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,35 | 0,00 | 4,35 | 0,00 | 4,35 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 11 | `G2_N15` | 44,87 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 5,13 | 0,00 | **0,00** |
| 12 | `G2_N22` | 1,04 | 6,21 | 0,00 | 1,04 | 5,18 | 0,00 | 0,00 | 0,00 | † | 0,00 | 1,04 | 0,00 | 6,21 | 1,04 | 1,04 | 1,04 | 0,00 | 5,18 | 0,00 | **0,00** |
| 13 | `G2_N23` | 43,48 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,35 | 0,00 | 0,00 | 0,00 | **0,00** |
| 14 | `G2_P12` | 22,22 | 11,11 | 0,00 | 0,00 | † | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 11,11 | 0,00 | 0,00 | 0,00 | 11,11 | 0,00 | 0,00 | 0,00 | **0,00** |
| 15 | `G3_N31` | 34,46 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 16 | `G3_N33` | 14,40 | 4,80 | 14,40 | 0,00 | 4,80 | 4,80 | 4,80 | 4,80 | 14,40 | 0,00 | 0,00 | 0,00 | 14,40 | 0,00 | 0,00 | 0,00 | 0,00 | 14,40 | 4,80 | **0,00** |
| 17 | `G3_N35` | 17,86 | 14,29 | 14,29 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 14,29 | 0,00 | 0,00 | 0,00 | 0,00 | 14,29 | 0,00 | **0,00** |
| 18 | `G3_P02` | 54,39 | 1,75 | 0,00 | 0,00 | 0,00 | 1,75 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 19,30 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 19,30 | 0,00 | **0,00** |
| 19 | `G3_P03` | 18,12 | 0,67 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,67 | 0,67 | **0,00** |
| 20 | `G3_P04` | 33,33 | 0,00 | 0,00 | 0,00 | 31,11 | 0,00 | 0,00 | 0,00 | 31,11 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 26,67 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 21 | `G3_P09` | 72,78 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 49,70 | 0,00 | **0,00** |
| 22 | `G3_P13` | 24,92 | 7,48 | 0,00 | 0,00 | 7,48 | 7,48 | 7,48 | 7,48 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 7,48 | 7,48 | **0,00** |
| 23 | `G3_P20` | 25,30 | 9,04 | 0,00 | 9,04 | 0,00 | 5,42 | 5,42 | 5,42 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 5,42 | **0,00** |
| 24 | `G3_S07` | 46,23 | 6,89 | 6,89 | 0,00 | 0,00 | 6,89 | 6,89 | 9,51 | 0,00 | 0,00 | 6,89 | 6,89 | 6,89 | 0,00 | 0,00 | 6,89 | 6,89 | 9,51 | 9,51 | **0,00** |
| 25 | `G4_N07` | 9,05 | 0,43 | 5,17 | 0,00 | 0,86 | 0,43 | 0,43 | 0,00 | 0,86 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,00 | 10,34 | 0,00 | **0,00** |
| 26 | `G4_N10` | 25,27 | 8,79 | 8,79 | 0,00 | 0,00 | 5,49 | 5,49 | 0,00 | 5,49 | 0,00 | 8,79 | 5,49 | 8,79 | 18,68 | 8,79 | 8,79 | 0,00 | 5,49 | 0,00 | **0,00** |
| 27 | `G4_N11` | 23,58 | 21,14 | 21,14 | 1,63 | 0,00 | 1,63 | 1,63 | 0,00 | 1,63 | 0,00 | 21,14 | 1,63 | 21,14 | 33,33 | 1,63 | 21,14 | 0,00 | 1,63 | 0,00 | **0,00** |
| 28 | `G4_N16` | 9,27 | 9,27 | 5,30 | 1,32 | 1,32 | 0,00 | 0,00 | 5,30 | 1,32 | 5,30 | 5,30 | 0,00 | 9,27 | 9,27 | 0,00 | 9,27 | 0,00 | 0,00 | 0,00 | **0,00** |
| 29 | `G4_N17` | 36,61 | 9,56 | 4,85 | 0,00 | 0,00 | 0,00 | 0,00 | 4,85 | 0,00 | 0,00 | 4,85 | 0,00 | 4,85 | 9,56 | 5,11 | 0,00 | 0,00 | 0,00 | 4,85 | **0,00** |
| 30 | `G4_N25` | 21,76 | 10,51 | 4,94 | 0,00 | 0,00 | 0,00 | 0,00 | 4,94 | 0,00 | 0,00 | 0,00 | 0,00 | 4,94 | 4,94 | 0,00 | 0,00 | 0,00 | 0,00 | 4,94 | **0,00** |
| 31 | `G4_N29` | 3,27 | 16,77 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 14,31 | 15,25 | 16,77 | 0,00 | 0,00 | 0,00 | 13,79 | 0,00 | **0,00** |
| 32 | `G4_P01` | 54,55 | 1,65 | 0,00 | 0,00 | 1,65 | 0,00 | 0,00 | 1,65 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 1,65 | 0,00 | 24,79 | 1,65 | **0,00** |
| 33 | `G5_N06` | 142,58 | 13,55 | 7,74 | 0,00 | 7,74 | 0,00 | 0,00 | 0,00 | 7,74 | 0,00 | 2,58 | 25,16 | 0,00 | 32,90 | 30,97 | 30,97 | 0,00 | 0,00 | 0,00 | **0,00** |
| 34 | `G5_N13` | 30,94 | 0,55 | 13,26 | 15,47 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,55 | 0,00 | 0,00 | 0,00 | 0,55 | 0,55 | 0,00 | 13,26 | 0,00 | **0,00** |
| 35 | `G5_N18` | 10,00 | 14,24 | 5,76 | 0,00 | 2,73 | 0,00 | 2,73 | 0,00 | 2,73 | 0,00 | 0,00 | 12,12 | 2,73 | 14,24 | 0,00 | 2,73 | 0,00 | 3,33 | 0,00 | **0,00** |
| 36 | `G5_N24` | 6,36 | 6,07 | 1,73 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,18 | 1,73 | 5,20 | 1,45 | 7,23 | 1,73 | 0,00 | 0,00 | 0,00 | **0,00** |
| 37 | `G5_N27` | 16,20 | 21,60 | 15,92 | 0,00 | 8,66 | 0,00 | 0,00 | 0,00 | 8,66 | 0,01 | 15,50 | 5,27 | 8,66 | 21,60 | 12,18 | 20,53 | 0,00 | 17,70 | 0,00 | **0,00** |
| 38 | `G5_N28` | 83,25 | 11,48 | 0,00 | 0,00 | 0,00 | 0,00 | 21,53 | 0,00 | 21,53 | 0,00 | 21,53 | 66,99 | 0,00 | 66,99 | 9,09 | 11,48 | 0,00 | 0,00 | 0,00 | **0,00** |
| 39 | `G5_N30` | 21,72 | 1,72 | 1,72 | 2,15 | 2,15 | 0,00 | 0,00 | 0,00 | 2,15 | 0,00 | 1,72 | 2,15 | 1,72 | 3,87 | 1,72 | 0,00 | 0,00 | 2,15 | 2,15 | **0,00** |
| 40 | `G6_N04` | 23,42 | 15,51 | 0,00 | 0,00 | 0,00 | 2,85 | 0,00 | 2,85 | 0,00 | 0,00 | 0,95 | 4,75 | 0,00 | 2,85 | 6,65 | 0,95 | 0,00 | 0,00 | 0,00 | **0,00** |
| 41 | `G6_N09` | 81,98 | 16,22 | 2,70 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 2,70 | 0,00 | 16,22 | 0,00 | 2,70 | 16,22 | 16,22 | 0,00 | 0,00 | 2,70 | 0,00 | **0,00** |
| 42 | `G6_N32` | 41,01 | 2,25 | 2,25 | 0,00 | 0,00 | 2,25 | 2,25 | 0,00 | 0,00 | 0,00 | 2,25 | 0,00 | 2,25 | 8,99 | 0,00 | 2,25 | 0,00 | 0,00 | 0,00 | **0,00** |
| 43 | `G6_N34` | 24,51 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 44 | `G6_P05` | 25,17 | 1,72 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 1,72 | 0,00 | 0,00 | 4,48 | 0,00 | **0,00** |
| 45 | `G6_P10` | 15,57 | 0,94 | 0,00 | 0,00 | 0,94 | 0,00 | 0,00 | 0,00 | 0,94 | 0,00 | 4,25 | 0,00 | 0,00 | 2,83 | 4,25 | 0,00 | 4,25 | 14,62 | 4,25 | **0,00** |
| 46 | `G6_RBSM1` | 33,17 | 2,15 | 0,00 | 0,00 | 0,95 | 10,98 | 0,00 | 0,00 | 2,15 | 0,00 | 0,00 | 10,50 | 3,10 | 3,10 | 0,00 | 0,00 | 0,00 | 4,30 | 0,00 | **0,00** |
| 47 | `G6_RBSM2` | 37,46 | 1,63 | 0,00 | 0,00 | 0,00 | 14,98 | 0,00 | 0,00 | 1,63 | 0,00 | 0,00 | 1,95 | 3,58 | 3,58 | 0,00 | 0,00 | 0,00 | 8,79 | 0,00 | **0,00** |
| 48 | `G6_S04` | 40,48 | 3,84 | 0,80 | 3,36 | † | 5,12 | 5,12 | 2,56 | 1,92 | 2,08 | 1,60 | 0,48 | 0,80 | 0,00 | 3,36 | 3,36 | 0,00 | 4,00 | 6,72 | **0,00** |
| 49 | `G7_N03` | 80,94 | 1,91 | 0,18 | 2,27 | 3,18 | 2,90 | 2,90 | 2,27 | 2,36 | 0,09 | 0,09 | 7,26 | 0,18 | 0,00 | 0,00 | 1,91 | 0,18 | 5,90 | 2,90 | **0,00** |
| 50 | `G7_N05` | 31,71 | 6,10 | 14,63 | 6,10 | 0,00 | 4,88 | 4,88 | 4,88 | 2,44 | 4,88 | 6,10 | 1,22 | 4,88 | 0,00 | 1,22 | 6,10 | 0,00 | 14,63 | 4,88 | **0,00** |
| 51 | `G7_N26` | 162,45 | 52,65 | 0,00 | 3,67 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 2,45 | 0,00 | 3,67 | 0,41 | 8,57 | 8,57 | 0,41 | 0,00 | 9,18 | 0,00 | **0,00** |
| 52 | `G7_P06` | 128,57 | 0,00 | 0,00 | 8,16 | 0,00 | 0,00 | 0,00 | 8,16 | 0,00 | 8,16 | 0,00 | 0,00 | 12,24 | 0,00 | 0,00 | 8,16 | 0,00 | 28,57 | 85,71 | **0,00** |
| 53 | `G7_P08` | 32,24 | 1,18 | 3,53 | 1,18 | 2,12 | 0,00 | 0,00 | 0,00 | 1,18 | 0,00 | 1,18 | 2,12 | 3,53 | 0,00 | 0,00 | 4,00 | 0,00 | 13,41 | 0,00 | **0,00** |
| 54 | `G7_P14` | 33,71 | 0,57 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,57 | 0,57 | 0,00 | 0,00 | 0,00 | **0,00** |
| 55 | `G7_P15` | 37,21 | 0,92 | 18,28 | 18,28 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,92 | 0,00 | 0,00 | 0,00 | 0,92 | 2,22 | 0,00 | 20,22 | 0,00 | **0,00** |
| 56 | `G7_P16` | 50,77 | 0,00 | 4,62 | 0,00 | 0,00 | 9,23 | 9,23 | 9,23 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,62 | 9,23 | **0,00** |
| 57 | `G8_RBSM3` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 58 | `G8_RBSM4` | 22,55 | 1,90 | 1,24 | 0,24 | 2,23 | 3,35 | 2,22 | 3,50 | 0,91 | 0,66 | 2,79 | 2,30 | 0,60 | 2,07 | 1,40 | 1,15 | 0,00 | 3,89 | 3,50 | **0,00** |
| 59 | `G8_RBSM5` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | **0,00** |
| 60 | `G8_S01` | 89,78 | 26,72 | 1,60 | 1,22 | † | 6,97 | 6,97 | 9,16 | 2,37 | 3,53 | 1,22 | 5,51 | 3,55 | 0,00 | 25,40 | 2,31 | 1,42 | 3,95 | 7,07 | **0,00** |
| 61 | `G8_S02` | 77,50 | 12,50 | 0,83 | 4,17 | † | 17,22 | 10,56 | 3,89 | 9,72 | 5,83 | 9,17 | 13,06 | 6,11 | 0,00 | 7,78 | 12,22 | 2,78 | 10,56 | 7,78 | **0,00** |
| 62 | `G8_S03` | 184,75 | 9,15 | 7,12 | 15,25 | 24,75 | 23,05 | 15,25 | 21,02 | † | 7,46 | 23,39 | 13,90 | 18,31 | 0,00 | 10,51 | 22,37 | 12,20 | 12,88 | 21,02 | **3,73** |
| 63 | `G8_S05` | 244,51 | 22,07 | 13,56 | 26,86 | 36,00 | 14,19 | 13,43 | 24,27 | 30,83 | 2,08 | 12,04 | 17,59 | 11,98 | 6,12 | 16,46 | 10,15 | 3,22 | 9,77 | 23,20 | **2,21** |
| 64 | `G8_S06` | 263,85 | 24,14 | 15,04 | 14,82 | 16,91 | 17,65 | 12,44 | 14,42 | 17,65 | 10,61 | 10,34 | 12,87 | 17,21 | 11,61 | 18,03 | 9,27 | 4,57 | 16,10 | 15,27 | **0,57** |
| 65 | `G9_R1` | 1,05 | 0,97 | 0,00 | 0,29 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,60 | 0,34 | 0,21 | 0,82 | 0,66 | 0,16 | 0,00 | 0,11 | 0,00 | **0,00** |
| 66 | `G9_R2` | 0,94 | 1,12 | 0,00 | 0,32 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,87 | 0,39 | 0,22 | 0,74 | 0,62 | 0,17 | 0,00 | 0,23 | 0,00 | **0,00** |
| 67 | `G9_R3` | 1,04 | 0,46 | 0,00 | 0,21 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,23 | 0,24 | 0,14 | 1,73 | 0,87 | 0,17 | 0,00 | 0,03 | 0,00 | **0,00** |
| 68 | `G9_R4` | 0,95 | 1,11 | 0,00 | 0,35 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,84 | 0,34 | 0,25 | 0,82 | 0,54 | 0,14 | 0,00 | 0,06 | 0,00 | **0,00** |
| 69 | `G9_R5` | 0,97 | 1,14 | 0,00 | 0,41 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,94 | 0,40 | 0,35 | 1,32 | 0,56 | 0,16 | 0,00 | 0,08 | 0,00 | **0,00** |
| | **Rata-rata** | **44,04** | **6,80** | **3,57** | **2,11** | **2,72** | **2,56** | **2,12** | **2,47** | **2,92** | **0,78** | **2,81** | **4,40** | **3,98** | **4,44** | **3,56** | **3,78** | **0,51** | **7,04** | **3,79** | **0,09** |

</details>

CSM-Perantara memiliki Dv rata-rata terendah (0,09%), diikuti RBS-CS (0,51%) dan Avg-LCM (0,78%). Dibanding CSM asli, Dv rata-rata turun dari 3,79% menjadi 0,09%. CSM-Perantara hanya menyimpang dari optimal pada tiga dataset besar: `G8_S03` (3,73%), `G8_S05` (2,21%), dan `G8_S06` (0,57%). Dv terbesar CSM asli adalah 85,71% pada `G7_P06`, sedangkan CSM-Perantara optimal pada dataset tersebut.

### 10.6 Improvement Percentage (IP)

<details>
<summary><b>Tabel IP CSM-Perantara terhadap 19 metode pembanding</b> (klik untuk membuka)</summary>

| No | Nama | NWCM | LCM | VAM | TOCM-MT | BCE | SSM | SAM | RBSM | JHM | Avg-LCM | AMM | EXP-ICHW | Fractional VAM | IHW | MRM | PowerRank | RBS-CS | RCWMCAM | CSM |
|:-:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | `G1_N01` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 2 | `G1_N12` | 22,02 | 1,85 | 0,00 | 3,19 | 3,19 | 0,00 | 0,00 | 0,00 | 3,19 | 0,00 | 0,00 | 0,00 | 1,85 | 0,00 | 0,00 | 0,00 | 0,00 | 3,19 | 3,19 |
| 3 | `G1_N21` | 20,59 | 2,86 | 0,00 | 0,00 | 5,06 | 0,00 | 0,00 | 0,00 | 5,06 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 5,06 | 5,06 |
| 4 | `G1_P07` | 11,55 | 8,78 | 11,01 | 0,00 | 0,00 | 0,00 | 0,00 | 11,01 | 11,01 | 0,00 | 0,00 | 0,00 | 11,01 | 0,00 | 8,78 | 0,00 | 0,00 | 11,01 | 11,01 |
| 5 | `G1_P11` | 49,37 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 6 | `G1_P17` | 38,31 | 21,49 | 3,06 | 0,00 | 3,06 | 3,06 | 0,00 | 3,06 | 0,00 | 0,00 | 0,00 | 0,00 | 3,06 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,06 |
| 7 | `G1_P18` | 23,97 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 9,02 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 9,02 | 0,00 |
| 8 | `G1_P19` | 7,33 | 4,14 | 7,33 | 3,47 | 4,14 | 4,14 | 4,14 | 4,14 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,47 | 0,00 | 7,33 | 4,14 |
| 9 | `G2_N02` | 33,33 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 17,65 | 26,32 | 0,00 | 0,00 | 26,32 | 0,00 | 26,32 | 0,00 |
| 10 | `G2_N14` | 6,12 | 4,17 | 4,17 | 1,08 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,17 | 0,00 | 4,17 | 0,00 | 4,17 | 0,00 | 0,00 | 0,00 | 0,00 |
| 11 | `G2_N15` | 30,97 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,88 | 0,00 |
| 12 | `G2_N22` | 1,02 | 5,85 | 0,00 | 1,02 | 4,92 | 0,00 | 0,00 | 0,00 | † | 0,00 | 1,02 | 0,00 | 5,85 | 1,02 | 1,02 | 1,02 | 0,00 | 4,92 | 0,00 |
| 13 | `G2_N23` | 30,30 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,17 | 0,00 | 0,00 | 0,00 |
| 14 | `G2_P12` | 18,18 | 10,00 | 0,00 | 0,00 | † | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 10,00 | 0,00 | 0,00 | 0,00 | 10,00 | 0,00 | 0,00 | 0,00 |
| 15 | `G3_N31` | 25,63 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 16 | `G3_N33` | 12,59 | 4,58 | 12,59 | 0,00 | 4,58 | 4,58 | 4,58 | 4,58 | 12,59 | 0,00 | 0,00 | 0,00 | 12,59 | 0,00 | 0,00 | 0,00 | 0,00 | 12,59 | 4,58 |
| 17 | `G3_N35` | 15,15 | 12,50 | 12,50 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 12,50 | 0,00 | 0,00 | 0,00 | 0,00 | 12,50 | 0,00 |
| 18 | `G3_P02` | 35,23 | 1,72 | 0,00 | 0,00 | 0,00 | 1,72 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 16,18 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 16,18 | 0,00 |
| 19 | `G3_P03` | 15,34 | 0,67 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,00 | 0,00 | 0,67 | 0,00 | 0,67 | 0,67 |
| 20 | `G3_P04` | 25,00 | 0,00 | 0,00 | 0,00 | 23,73 | 0,00 | 0,00 | 0,00 | 23,73 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 21,05 | 0,00 | 0,00 | 0,00 | 0,00 |
| 21 | `G3_P09` | 42,12 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 33,20 | 0,00 |
| 22 | `G3_P13` | 19,95 | 6,96 | 0,00 | 0,00 | 6,96 | 6,96 | 6,96 | 6,96 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 6,96 | 6,96 |
| 23 | `G3_P20` | 20,19 | 8,29 | 0,00 | 8,29 | 0,00 | 5,14 | 5,14 | 5,14 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 5,14 |
| 24 | `G3_S07` | 31,61 | 6,44 | 6,44 | 0,00 | 0,00 | 6,44 | 6,44 | 8,68 | 0,00 | 0,00 | 6,44 | 6,44 | 6,44 | 0,00 | 0,00 | 6,44 | 6,44 | 8,68 | 8,68 |
| 25 | `G4_N07` | 8,30 | 0,43 | 4,92 | 0,00 | 0,85 | 0,43 | 0,43 | 0,00 | 0,85 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,43 | 0,00 | 9,38 | 0,00 |
| 26 | `G4_N10` | 20,18 | 8,08 | 8,08 | 0,00 | 0,00 | 5,21 | 5,21 | 0,00 | 5,21 | 0,00 | 8,08 | 5,21 | 8,08 | 15,74 | 8,08 | 8,08 | 0,00 | 5,21 | 0,00 |
| 27 | `G4_N11` | 19,08 | 17,45 | 17,45 | 1,60 | 0,00 | 1,60 | 1,60 | 0,00 | 1,60 | 0,00 | 17,45 | 1,60 | 17,45 | 25,00 | 1,60 | 17,45 | 0,00 | 1,60 | 0,00 |
| 28 | `G4_N16` | 8,48 | 8,48 | 5,03 | 1,31 | 1,31 | 0,00 | 0,00 | 5,03 | 1,31 | 5,03 | 5,03 | 0,00 | 8,48 | 8,48 | 0,00 | 8,48 | 0,00 | 0,00 | 0,00 |
| 29 | `G4_N17` | 26,80 | 8,72 | 4,62 | 0,00 | 0,00 | 0,00 | 0,00 | 4,62 | 0,00 | 0,00 | 4,62 | 0,00 | 4,62 | 8,72 | 4,87 | 0,00 | 0,00 | 0,00 | 4,62 |
| 30 | `G4_N25` | 17,87 | 9,51 | 4,71 | 0,00 | 0,00 | 0,00 | 0,00 | 4,71 | 0,00 | 0,00 | 0,00 | 0,00 | 4,71 | 4,71 | 0,00 | 0,00 | 0,00 | 0,00 | 4,71 |
| 31 | `G4_N29` | 3,16 | 14,37 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 12,52 | 13,23 | 14,37 | 0,00 | 0,00 | 0,00 | 12,12 | 0,00 |
| 32 | `G4_P01` | 35,29 | 1,63 | 0,00 | 0,00 | 1,63 | 0,00 | 0,00 | 1,63 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 1,63 | 0,00 | 19,87 | 1,63 |
| 33 | `G5_N06` | 58,78 | 11,93 | 7,19 | 0,00 | 7,19 | 0,00 | 0,00 | 0,00 | 7,19 | 0,00 | 2,52 | 20,10 | 0,00 | 24,76 | 23,65 | 23,65 | 0,00 | 0,00 | 0,00 |
| 34 | `G5_N13` | 23,63 | 0,55 | 11,71 | 13,40 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,55 | 0,00 | 0,00 | 0,00 | 0,55 | 0,55 | 0,00 | 11,71 | 0,00 |
| 35 | `G5_N18` | 9,09 | 12,47 | 5,44 | 0,00 | 2,65 | 0,00 | 2,65 | 0,00 | 2,65 | 0,00 | 0,00 | 10,81 | 2,65 | 12,47 | 0,00 | 2,65 | 0,00 | 3,23 | 0,00 |
| 36 | `G5_N24` | 5,98 | 5,72 | 1,70 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 3,08 | 1,70 | 4,95 | 1,42 | 6,74 | 1,70 | 0,00 | 0,00 | 0,00 |
| 37 | `G5_N27` | 13,94 | 17,76 | 13,73 | 0,00 | 7,97 | 0,00 | 0,00 | 0,00 | 7,97 | 0,01 | 13,42 | 5,01 | 7,97 | 17,76 | 10,86 | 17,04 | 0,00 | 15,04 | 0,00 |
| 38 | `G5_N28` | 45,43 | 10,30 | 0,00 | 0,00 | 0,00 | 0,00 | 17,72 | 0,00 | 17,72 | 0,00 | 17,72 | 40,11 | 0,00 | 40,11 | 8,33 | 10,30 | 0,00 | 0,00 | 0,00 |
| 39 | `G5_N30` | 17,84 | 1,69 | 1,69 | 2,11 | 2,11 | 0,00 | 0,00 | 0,00 | 2,11 | 0,00 | 1,69 | 2,11 | 1,69 | 3,73 | 1,69 | 0,00 | 0,00 | 2,11 | 2,11 |
| 40 | `G6_N04` | 18,97 | 13,42 | 0,00 | 0,00 | 0,00 | 2,77 | 0,00 | 2,77 | 0,00 | 0,00 | 0,94 | 4,53 | 0,00 | 2,77 | 6,23 | 0,94 | 0,00 | 0,00 | 0,00 |
| 41 | `G6_N09` | 45,05 | 13,95 | 2,63 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 2,63 | 0,00 | 13,95 | 0,00 | 2,63 | 13,95 | 13,95 | 0,00 | 0,00 | 2,63 | 0,00 |
| 42 | `G6_N32` | 29,08 | 2,20 | 2,20 | 0,00 | 0,00 | 2,20 | 2,20 | 0,00 | 0,00 | 0,00 | 2,20 | 0,00 | 2,20 | 8,25 | 0,00 | 2,20 | 0,00 | 0,00 | 0,00 |
| 43 | `G6_N34` | 19,69 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 44 | `G6_P05` | 20,11 | 1,69 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 1,69 | 0,00 | 0,00 | 4,29 | 0,00 |
| 45 | `G6_P10` | 13,47 | 0,93 | 0,00 | 0,00 | 0,93 | 0,00 | 0,00 | 0,00 | 0,93 | 0,00 | 4,07 | 0,00 | 0,00 | 2,75 | 4,07 | 0,00 | 4,07 | 12,76 | 4,07 |
| 46 | `G6_RBSM1` | 24,91 | 2,10 | 0,00 | 0,00 | 0,95 | 9,89 | 0,00 | 0,00 | 2,10 | 0,00 | 0,00 | 9,50 | 3,01 | 3,01 | 0,00 | 0,00 | 0,00 | 4,12 | 0,00 |
| 47 | `G6_RBSM2` | 27,25 | 1,60 | 0,00 | 0,00 | 0,00 | 13,03 | 0,00 | 0,00 | 1,60 | 0,00 | 0,00 | 1,92 | 3,46 | 3,46 | 0,00 | 0,00 | 0,00 | 8,08 | 0,00 |
| 48 | `G6_S04` | 28,82 | 3,70 | 0,79 | 3,25 | † | 4,87 | 4,87 | 2,50 | 1,88 | 2,04 | 1,57 | 0,48 | 0,79 | 0,00 | 3,25 | 3,25 | 0,00 | 3,85 | 6,30 |
| 49 | `G7_N03` | 44,73 | 1,87 | 0,18 | 2,22 | 3,08 | 2,82 | 2,82 | 2,22 | 2,30 | 0,09 | 0,09 | 6,77 | 0,18 | 0,00 | 0,00 | 1,87 | 0,18 | 5,57 | 2,82 |
| 50 | `G7_N05` | 24,07 | 5,75 | 12,77 | 5,75 | 0,00 | 4,65 | 4,65 | 4,65 | 2,38 | 4,65 | 5,75 | 1,20 | 4,65 | 0,00 | 1,20 | 5,75 | 0,00 | 12,77 | 4,65 |
| 51 | `G7_N26` | 61,90 | 34,49 | 0,00 | 3,54 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 2,39 | 0,00 | 3,54 | 0,41 | 7,89 | 7,89 | 0,41 | 0,00 | 8,41 | 0,00 |
| 52 | `G7_P06` | 56,25 | 0,00 | 0,00 | 7,55 | 0,00 | 0,00 | 0,00 | 7,55 | 0,00 | 7,55 | 0,00 | 0,00 | 10,91 | 0,00 | 0,00 | 7,55 | 0,00 | 22,22 | 46,15 |
| 53 | `G7_P08` | 24,38 | 1,16 | 3,41 | 1,16 | 2,07 | 0,00 | 0,00 | 0,00 | 1,16 | 0,00 | 1,16 | 2,07 | 3,41 | 0,00 | 0,00 | 3,85 | 0,00 | 11,83 | 0,00 |
| 54 | `G7_P14` | 25,21 | 0,57 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,57 | 0,57 | 0,00 | 0,00 | 0,00 |
| 55 | `G7_P15` | 27,12 | 0,91 | 15,46 | 15,46 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,91 | 0,00 | 0,00 | 0,00 | 0,91 | 2,17 | 0,00 | 16,82 | 0,00 |
| 56 | `G7_P16` | 33,67 | 0,00 | 4,41 | 0,00 | 0,00 | 8,45 | 8,45 | 8,45 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 4,41 | 8,45 |
| 57 | `G8_RBSM3` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 58 | `G8_RBSM4` | 18,40 | 1,87 | 1,22 | 0,24 | 2,18 | 3,24 | 2,18 | 3,38 | 0,90 | 0,66 | 2,72 | 2,25 | 0,59 | 2,03 | 1,38 | 1,13 | 0,00 | 3,74 | 3,38 |
| 59 | `G8_RBSM5` | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 |
| 60 | `G8_S01` | 47,31 | 21,09 | 1,57 | 1,21 | † | 6,51 | 6,51 | 8,39 | 2,31 | 3,41 | 1,21 | 5,22 | 3,43 | 0,00 | 20,25 | 2,26 | 1,40 | 3,80 | 6,60 |
| 61 | `G8_S02` | 43,66 | 11,11 | 0,83 | 4,00 | † | 14,69 | 9,55 | 3,74 | 8,86 | 5,51 | 8,40 | 11,55 | 5,76 | 0,00 | 7,22 | 10,89 | 2,70 | 9,55 | 7,22 |
| 62 | `G8_S03` | 63,57 | 4,97 | 3,16 | 10,00 | 16,85 | 15,70 | 10,00 | 14,29 | † | 3,47 | 15,93 | 8,93 | 12,32 | -3,73 | 6,13 | 15,24 | 7,55 | 8,11 | 14,29 |
| 63 | `G8_S05` | 70,33 | 16,27 | 9,99 | 19,43 | 24,85 | 10,49 | 9,89 | 17,76 | 21,88 | -0,12 | 8,78 | 13,08 | 8,73 | 3,68 | 12,24 | 7,21 | 0,98 | 6,89 | 17,04 |
| 64 | `G8_S06` | 72,36 | 18,98 | 12,57 | 12,41 | 13,97 | 14,52 | 10,55 | 12,10 | 14,52 | 9,08 | 8,85 | 10,89 | 14,19 | 9,89 | 14,79 | 7,96 | 3,82 | 13,37 | 12,75 |
| 65 | `G9_R1` | 1,04 | 0,96 | 0,00 | 0,29 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,60 | 0,34 | 0,21 | 0,81 | 0,66 | 0,16 | 0,00 | 0,11 | 0,00 |
| 66 | `G9_R2` | 0,93 | 1,10 | 0,00 | 0,32 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,86 | 0,39 | 0,22 | 0,74 | 0,62 | 0,17 | 0,00 | 0,23 | 0,00 |
| 67 | `G9_R3` | 1,03 | 0,46 | 0,00 | 0,21 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,23 | 0,24 | 0,14 | 1,70 | 0,86 | 0,17 | 0,00 | 0,03 | 0,00 |
| 68 | `G9_R4` | 0,94 | 1,10 | 0,00 | 0,35 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,83 | 0,33 | 0,25 | 0,81 | 0,54 | 0,14 | 0,00 | 0,06 | 0,00 |
| 69 | `G9_R5` | 0,96 | 1,13 | 0,00 | 0,41 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,00 | 0,93 | 0,40 | 0,34 | 1,31 | 0,55 | 0,16 | 0,00 | 0,08 | 0,00 |

</details>

Contoh: pada `G1_P17`, IP terhadap LCM adalah 21,49 karena IBFS LCM 605 sedangkan CSM-Perantara 475 (optimal). Pada `G8_S03`, IP terhadap IHW adalah -3,73 karena IHW mencapai 885 sedangkan CSM-Perantara hanya 918.

Ringkasan jumlah IP positif, negatif, dan nol:

| No | Metode | Positif | Negatif | Nol |
|:-:|:--|--:|--:|--:|
| 1 | NWCM | 66 | 0 | 3 |
| 2 | LCM | 55 | 0 | 14 |
| 3 | VAM | 33 | 0 | 36 |
| 4 | TOCM-MT | 27 | 0 | 42 |
| 5 | BCE | 23 | 0 | 42 |
| 6 | SSM | 24 | 0 | 45 |
| 7 | SAM | 21 | 0 | 48 |
| 8 | RBSM | 24 | 0 | 45 |
| 9 | JHM | 27 | 0 | 40 |
| 10 | Avg-LCM | 13 | 1 | 55 |
| 11 | AMM | 34 | 0 | 35 |
| 12 | EXP-ICHW | 35 | 0 | 34 |
| 13 | Fractional VAM | 41 | 0 | 28 |
| 14 | IHW | 29 | 1 | 39 |
| 15 | MRM | 34 | 0 | 35 |
| 16 | PowerRank | 39 | 0 | 30 |
| 17 | RBS-CS | 8 | 0 | 61 |
| 18 | RCWMCAM | 48 | 0 | 21 |
| 19 | CSM | 26 | 0 | 43 |

Nilai negatif hanya muncul terhadap dua metode, yaitu Avg-LCM (satu dataset, `G8_S05`) dan IHW (satu dataset, `G8_S03`). CSM-Perantara menghasilkan lebih banyak IP positif daripada negatif terhadap **setiap** metode pembanding, dan tidak ada IP negatif terhadap CSM asli. Dataset yang hasil metode pembandingnya `†` tidak dihitung.

### 10.7 Dataset yang belum optimal

Tabel ini hanya memuat dataset tempat CSM-Perantara belum optimal.

| Dataset | Ukuran | CSM-Perantara | Optimal | Dv | Metode yang mencapai optimal |
|:--|:-:|--:|--:|--:|:--|
| `G8_S03` | 13×13 | 918 | 885 | 3,73% | IHW |
| `G8_S05` | 22×21 | 1.621 | 1.586 | 2,21% | Tidak ada (semua metode gagal) |
| `G8_S06` | 30×32 | 4.729 | 4.702 | 0,57% | Tidak ada (semua metode gagal) |

Catatan iterasi program menunjukkan penyebab ketiga selisih ini. Biaya IBFS sama dengan biaya alokasi FLC awal ditambah $\sum \text{Diff} \times TU$ dari semua pemindahan, sehingga selisih muncul dari pemindahan ber-Diff besar.

- **`G8_S03`** (13×13, 15 iterasi): tujuh pemindahan pertama ber-Diff 0 atau 1. Baris NR 3 masih kekurangan 30 unit, sehingga iterasi 12 sampai 15 memindahkan unit dengan Diff 6, 6, 6, dan 8. Keempat pemindahan ini menyumbang 204 dari 279 satuan $\text{Diff} \times TU$ (73%). Pemilihan *greedy* tidak dapat mengantisipasi hal ini.
- **`G8_S05`** (22×21, 22 iterasi): lima pemindahan terakhir ber-Diff 3 sampai 5 dan menyumbang 85 dari 182 satuan (47%). Tiga di antaranya menuju baris 9.
- **`G8_S06`** (30×32, 38 iterasi): empat pemindahan terakhir menuju baris 4 dengan Diff 8, 8, 9, dan 11.

Selisih ini ditutup oleh sedikit iterasi Stepping-Stone, yaitu 2 iterasi perbaikan untuk `G8_S03`, 5 untuk `G8_S05`, dan 5 untuk `G8_S06`. Hal ini menunjukkan bahwa IBFS CSM-Perantara tetap dekat dengan solusi optimal.

### 10.8 Frequency of the Number of Optimal Cost Solutions (FNOCS)

Tiap sel berisi jumlah dataset pada ukuran tersebut yang mencapai solusi optimal.

| No | Ukuran | Jumlah | NWCM | LCM | VAM | TOCM-MT | BCE | SSM | SAM | RBSM | JHM | Avg-LCM | AMM | EXP-ICHW | Fractional VAM | IHW | MRM | PowerRank | RBS-CS | RCWMCAM | CSM | CSM-Perantara |
|:-:|:-:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | 3×2 | 1 | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | **1** |
| 2 | 3×3 | 11 | 1 | 3 | 5 | 7 | 5 | 8 | 9 | 7 | 6 | 11 | 9 | 9 | 6 | 10 | 8 | 9 | 11 | 2 | 4 | **11** |
| 3 | 3×4 | 24 | 0 | 5 | 13 | 19 | 16 | 17 | 17 | 16 | 17 | 22 | 15 | 13 | 10 | 14 | 16 | 11 | 23 | 10 | 17 | **24** |
| 4 | 4×3 | 1 | 0 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 0 | **1** |
| 5 | 3×5 | 3 | 0 | 0 | 3 | 3 | 3 | 2 | 3 | 2 | 3 | 3 | 2 | 2 | 3 | 2 | 0 | 1 | 3 | 2 | 3 | **3** |
| 6 | 4×4 | 5 | 0 | 1 | 2 | 3 | 4 | 4 | 3 | 3 | 1 | 3 | 1 | 2 | 2 | 2 | 1 | 1 | 5 | 2 | 3 | **5** |
| 7 | 3×6 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 1 | 1 | 1 | 0 | 0 | 1 | 0 | 1 | **1** |
| 8 | 4×5 | 3 | 0 | 1 | 2 | 2 | 3 | 2 | 2 | 3 | 3 | 2 | 2 | 2 | 1 | 1 | 2 | 1 | 3 | 2 | 3 | **3** |
| 9 | 4×6 | 2 | 0 | 0 | 1 | 1 | 0 | 2 | 2 | 2 | 0 | 2 | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 1 | **2** |
| 10 | 5×5 | 4 | 0 | 0 | 2 | 3 | 1 | 1 | 3 | 3 | 0 | 2 | 2 | 0 | 0 | 1 | 3 | 2 | 3 | 0 | 3 | **4** |
| 11 | 5×7 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 | **1** |
| 12 | 10×10 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | **1** |
| 13 | 11×12 | 3 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 3 | 2 | 2 | **3** |
| 14 | 13×13 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | **0** |
| 15 | 2×94 | 5 | 0 | 0 | 5 | 0 | 5 | 5 | 5 | 5 | 5 | 5 | 0 | 0 | 0 | 0 | 0 | 0 | 5 | 0 | 5 | **5** |
| 16 | 15×15 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | **1** |
| 17 | 22×21 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |
| 18 | 30×32 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |

CSM-Perantara menyelesaikan semua dataset pada 15 ukuran matriks (3×2, 3×3, 3×4, 4×3, 3×5, 4×4, 3×6, 4×5, 4×6, 5×5, 5×7, 10×10, 11×12, 2×94, dan 15×15). Pada 3×4, ukuran dengan dataset terbanyak (24), CSM-Perantara menyelesaikan semuanya, di atas RBS-CS (23), Avg-LCM (22), dan TOCM-MT (19). Pada 3×3, CSM-Perantara, Avg-LCM, dan RBS-CS menyelesaikan 11 dari 11, IHW 10, dan CSM asli hanya 4. Pada dua ukuran terbesar (22×21 dan 30×32) tidak ada metode yang mencapai optimal, dan pada 13×13 hanya IHW.

### 10.9 Jumlah iterasi

Jumlah iterasi Stepping-Stone yang diperlukan dari IBFS tiap metode sampai solusi optimal. Semakin sedikit iterasi, semakin dekat IBFS dengan optimal.

| No | Metode | Total Iterasi |
|:-:|:--|--:|
| 1 | NWCM | 551 |
| 2 | LCM | 362 |
| 3 | VAM | 135 |
| 4 | TOCM-MT | 179 |
| 5 | BCE | 150 |
| 6 | SSM | 138 |
| 7 | SAM | 125 |
| 8 | RBSM | 125 |
| 9 | JHM | 148 |
| 10 | Avg-LCM | 97 |
| 11 | AMM | 253 |
| 12 | EXP-ICHW | 232 |
| 13 | Fractional VAM | 205 |
| 14 | IHW | 214 |
| 15 | MRM | 229 |
| 16 | PowerRank | 178 |
| 17 | RBS-CS | 82 |
| 18 | RCWMCAM | 234 |
| 19 | CSM | 148 |
| 20 | **CSM-Perantara** | **54** |

<details>
<summary><b>Tabel jumlah iterasi tiap dataset</b> (klik untuk membuka)</summary>

| No | Nama | NWCM | LCM | VAM | TOCM-MT | BCE | SSM | SAM | RBSM | JHM | Avg-LCM | AMM | EXP-ICHW | Fractional VAM | IHW | MRM | PowerRank | RBS-CS | RCWMCAM | CSM | CSM-Perantara |
|:-:|:--|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|--:|
| 1 | `G1_N01` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |
| 2 | `G1_N12` | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | **0** |
| 3 | `G1_N21` | 1 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | **0** |
| 4 | `G1_P07` | 2 | 1 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 | 1 | 1 | **0** |
| 5 | `G1_P11` | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |
| 6 | `G1_P17` | 2 | 3 | 1 | 0 | 1 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | **0** |
| 7 | `G1_P18` | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | **0** |
| 8 | `G1_P19` | 2 | 2 | 2 | 1 | 2 | 2 | 2 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 2 | 2 | **0** |
| 9 | `G2_N02` | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 2 | 0 | 0 | 3 | 0 | 2 | 0 | **0** |
| 10 | `G2_N14` | 2 | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 1 | 0 | 0 | 0 | 0 | **0** |
| 11 | `G2_N15` | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | **0** |
| 12 | `G2_N22` | 1 | 1 | 0 | 1 | 1 | 0 | 0 | 0 | † | 0 | 1 | 0 | 1 | 1 | 1 | 1 | 0 | 1 | 0 | **0** |
| 13 | `G2_N23` | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | **0** |
| 14 | `G2_P12` | 1 | 1 | 0 | 0 | † | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | **0** |
| 15 | `G3_N31` | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |
| 16 | `G3_N33` | 2 | 2 | 2 | 0 | 2 | 2 | 2 | 2 | 2 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 2 | 2 | **0** |
| 17 | `G3_N35` | 2 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 0 | **0** |
| 18 | `G3_P02` | 2 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | **0** |
| 19 | `G3_P03` | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | **0** |
| 20 | `G3_P04` | 3 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 2 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | **0** |
| 21 | `G3_P09` | 3 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | **0** |
| 22 | `G3_P13` | 3 | 1 | 0 | 0 | 1 | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | **0** |
| 23 | `G3_P20` | 2 | 1 | 0 | 1 | 0 | 1 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | **0** |
| 24 | `G3_S07` | 4 | 1 | 1 | 0 | 0 | 1 | 1 | 2 | 0 | 0 | 1 | 1 | 1 | 0 | 0 | 1 | 1 | 2 | 2 | **0** |
| 25 | `G4_N07` | 2 | 1 | 1 | 0 | 1 | 1 | 1 | 0 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 0 | 3 | 0 | **0** |
| 26 | `G4_N10` | 2 | 1 | 1 | 0 | 0 | 1 | 1 | 0 | 1 | 0 | 1 | 1 | 1 | 2 | 1 | 1 | 0 | 1 | 0 | **0** |
| 27 | `G4_N11` | 2 | 1 | 1 | 1 | 0 | 1 | 1 | 0 | 1 | 0 | 1 | 1 | 1 | 2 | 1 | 1 | 0 | 1 | 0 | **0** |
| 28 | `G4_N16` | 2 | 2 | 1 | 1 | 1 | 0 | 0 | 1 | 1 | 1 | 1 | 0 | 2 | 2 | 0 | 2 | 0 | 0 | 0 | **0** |
| 29 | `G4_N17` | 2 | 2 | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 1 | 2 | 1 | 0 | 0 | 0 | 1 | **0** |
| 30 | `G4_N25` | 2 | 2 | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 0 | 1 | **0** |
| 31 | `G4_N29` | 1 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 3 | 2 | 0 | 0 | 0 | 1 | 0 | **0** |
| 32 | `G4_P01` | 5 | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 2 | 1 | **0** |
| 33 | `G5_N06` | 7 | 2 | 1 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 4 | 0 | 3 | 3 | 3 | 0 | 0 | 0 | **0** |
| 34 | `G5_N13` | 3 | 1 | 1 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 1 | 0 | 1 | 0 | **0** |
| 35 | `G5_N18` | 3 | 4 | 2 | 0 | 2 | 0 | 2 | 0 | 2 | 0 | 0 | 3 | 2 | 4 | 0 | 2 | 0 | 2 | 0 | **0** |
| 36 | `G5_N24` | 1 | 4 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 2 | 3 | 1 | 2 | 2 | 0 | 0 | 0 | **0** |
| 37 | `G5_N27` | 3 | 4 | 4 | 0 | 3 | 0 | 0 | 0 | 3 | 1 | 4 | 4 | 3 | 4 | 4 | 4 | 0 | 3 | 0 | **0** |
| 38 | `G5_N28` | 3 | 2 | 0 | 0 | 0 | 0 | 2 | 0 | 2 | 0 | 2 | 3 | 0 | 3 | 2 | 2 | 0 | 0 | 0 | **0** |
| 39 | `G5_N30` | 3 | 1 | 1 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | 1 | 2 | 1 | 0 | 0 | 1 | 1 | **0** |
| 40 | `G6_N04` | 4 | 3 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 | 1 | 2 | 0 | 1 | 2 | 1 | 0 | 0 | 0 | **0** |
| 41 | `G6_N09` | 5 | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 1 | 1 | 1 | 0 | 0 | 1 | 0 | **0** |
| 42 | `G6_N32` | 4 | 1 | 1 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 2 | 0 | 1 | 0 | 0 | 0 | **0** |
| 43 | `G6_N34` | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | **0** |
| 44 | `G6_P05` | 4 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | **0** |
| 45 | `G6_P10` | 5 | 2 | 1 | 0 | 2 | 0 | 1 | 1 | 2 | 1 | 1 | 1 | 1 | 3 | 1 | 0 | 1 | 4 | 1 | **0** |
| 46 | `G6_RBSM1` | 6 | 2 | 0 | 0 | 1 | 2 | 0 | 0 | 2 | 0 | 0 | 3 | 2 | 2 | 0 | 0 | 0 | 2 | 0 | **0** |
| 47 | `G6_RBSM2` | 6 | 2 | 0 | 0 | 0 | 2 | 0 | 0 | 2 | 0 | 0 | 2 | 2 | 2 | 0 | 0 | 0 | 2 | 0 | **0** |
| 48 | `G6_S04` | 8 | 4 | 1 | 4 | † | 3 | 3 | 2 | 2 | 2 | 2 | 1 | 1 | 0 | 4 | 2 | 0 | 2 | 4 | **0** |
| 49 | `G7_N03` | 8 | 1 | 1 | 1 | 2 | 1 | 1 | 1 | 2 | 1 | 1 | 4 | 1 | 0 | 0 | 4 | 1 | 4 | 1 | **0** |
| 50 | `G7_N05` | 4 | 2 | 3 | 2 | 0 | 1 | 1 | 1 | 1 | 1 | 2 | 1 | 1 | 0 | 1 | 2 | 0 | 3 | 1 | **0** |
| 51 | `G7_N26` | 9 | 4 | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 2 | 1 | 2 | 2 | 1 | 0 | 2 | 0 | **0** |
| 52 | `G7_P06` | 7 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 0 | 0 | 1 | 0 | 0 | 1 | 0 | 3 | 2 | **0** |
| 53 | `G7_P08` | 5 | 1 | 1 | 1 | 1 | 0 | 0 | 0 | 1 | 0 | 1 | 1 | 1 | 0 | 0 | 2 | 0 | 2 | 0 | **0** |
| 54 | `G7_P14` | 4 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | **0** |
| 55 | `G7_P15` | 4 | 1 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 0 | 0 | 0 | 1 | 1 | 0 | 2 | 0 | **0** |
| 56 | `G7_P16` | 4 | 1 | 1 | 1 | 1 | 2 | 2 | 2 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 2 | **1** |
| 57 | `G8_RBSM3` | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | **9** |
| 58 | `G8_RBSM4` | 18 | 10 | 9 | 5 | 14 | 10 | 5 | 5 | 11 | 9 | 10 | 12 | 8 | 9 | 11 | 11 | 0 | 10 | 5 | **0** |
| 59 | `G8_RBSM5` | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | 9 | **9** |
| 60 | `G8_S01` | 15 | 6 | 1 | 2 | † | 4 | 4 | 5 | 3 | 3 | 2 | 5 | 1 | 0 | 3 | 1 | 1 | 3 | 4 | **0** |
| 61 | `G8_S02` | 30 | 16 | 1 | 6 | † | 13 | 8 | 9 | 14 | 6 | 9 | 14 | 7 | 0 | 12 | 15 | 7 | 7 | 10 | **0** |
| 62 | `G8_S03` | 26 | 5 | 7 | 7 | 8 | 12 | 9 | 8 | † | 3 | 7 | 7 | 4 | 2 | 8 | 11 | 5 | 10 | 8 | **5** |
| 63 | `G8_S05` | 73 | 22 | 12 | 13 | 26 | 20 | 22 | 19 | 25 | 6 | 20 | 20 | 12 | 10 | 15 | 9 | 10 | 17 | 27 | **7** |
| 64 | `G8_S06` | 125 | 43 | 31 | 36 | 38 | 18 | 18 | 19 | 25 | 23 | 39 | 38 | 22 | 25 | 28 | 28 | 19 | 30 | 30 | **5** |
| 65 | `G9_R1` | 14 | 32 | 5 | 14 | 5 | 5 | 5 | 5 | 5 | 5 | 22 | 13 | 17 | 21 | 21 | 9 | 5 | 18 | 5 | **5** |
| 66 | `G9_R2` | 12 | 34 | 3 | 11 | 3 | 3 | 3 | 3 | 3 | 3 | 22 | 15 | 15 | 20 | 21 | 7 | 3 | 17 | 3 | **3** |
| 67 | `G9_R3` | 15 | 29 | 4 | 12 | 4 | 4 | 4 | 4 | 4 | 4 | 23 | 13 | 16 | 22 | 20 | 8 | 4 | 11 | 4 | **4** |
| 68 | `G9_R4` | 10 | 34 | 3 | 15 | 3 | 3 | 3 | 3 | 3 | 3 | 23 | 14 | 20 | 20 | 17 | 7 | 3 | 13 | 3 | **3** |
| 69 | `G9_R5` | 10 | 37 | 3 | 18 | 3 | 3 | 3 | 3 | 3 | 3 | 27 | 15 | 21 | 23 | 19 | 7 | 3 | 14 | 3 | **3** |
| | **Total** | **551** | **362** | **135** | **179** | **150** | **138** | **125** | **125** | **148** | **97** | **253** | **232** | **205** | **214** | **229** | **178** | **82** | **234** | **148** | **54** |

</details>

Dengan total 54 iterasi, CSM-Perantara paling sedikit di antara 20 metode, diikuti RBS-CS (82) dan Avg-LCM (97). Dibanding CSM asli (148), total iterasi berkurang 94 atau 63,5%. CSM-Perantara tidak memerlukan iterasi pada 58 dari 69 dataset, sedangkan CSM asli hanya pada 36. Pada 11 dataset sisanya (`G7_P16`, `G8_RBSM3`, `G8_RBSM5`, `G8_S03`, `G8_S05`, `G8_S06`, dan `G9_R1`-`G9_R5`), CSM-Perantara memerlukan paling banyak 9 iterasi. Pada `G8_RBSM3` dan `G8_RBSM5` semua metode memerlukan 9 iterasi. Total BCE dan JHM dihitung atas 65 dan 67 dataset karena keduanya gagal pada empat dataset (`G2_P12`, `G6_S04`, `G8_S01`, `G8_S02`) dan dua dataset (`G2_N22`, `G8_S03`), sehingga totalnya tidak sepenuhnya setara dengan metode lain.

---

## 11. Analisis dan Pembahasan

### 11.1 Mengapa CSM-Perantara lebih akurat

Rute berantai memungkinkan kelebihan unit baris ER sampai ke baris NR dengan tambahan biaya lebih kecil dari rute langsung CSM. Karena rute langsung selalu menjadi kandidat, Diff yang dipilih pada tiap iterasi tidak pernah lebih besar dari Diff CSM pada kondisi yang sama. Hasilnya, CSM-Perantara menghasilkan IBFS yang sama atau lebih baik dari CSM asli pada **seluruh 69 dataset** (26 lebih baik, 43 sama, 0 lebih buruk), dan optimal pada 66 dataset dibanding 43 dataset pada CSM.

> Jaminan "tidak lebih besar" berlaku per iterasi. Karena iterasi berikutnya bergantung pada alokasi sebelumnya, hasil akhir secara teori tidak dijamin selalu lebih baik. Pada 69 dataset yang diuji, hal itu tidak terjadi.

### 11.2 Hubungan kualitas IBFS dan usaha optimasi

Fase Stepping-Stone dapat dipersingkat atau dilewati bila IBFS sudah optimal. Metode yang menghasilkan IBFS lebih baik mengurangi total biaya komputasi, walaupun fase IBFS-nya sedikit lebih rumit. CSM-Perantara menghasilkan IBFS optimal pada 66 dari 69 dataset, sehingga fase Stepping-Stone tidak diperlukan pada kasus tersebut, dan total iterasinya paling kecil (54).

### 11.3 Keterbatasan

- Ketiga dataset yang belum optimal (`G8_S03`, `G8_S05`, `G8_S06`) berukuran besar, 13×13 ke atas. Pada `G8_S05` dan `G8_S06` tidak ada metode pembanding yang optimal, sehingga konfigurasi ini tampaknya sulit bagi heuristik IBFS yang bersifat *greedy*. Pada `G8_S03` hanya IHW yang optimal.
- Penyebabnya (bagian 10.7): pemindahan dipilih hanya berdasarkan Diff terkecil pada kondisi saat ini, sehingga pemindahan murah di awal menyisakan kekurangan baris NR yang hanya dapat dipenuhi dengan Diff besar pada iterasi terakhir.
- Metode ini **heuristik**: IBFS tidak dijamin optimal.
- Program hanya menangani masalah **seimbang**. Untuk masalah tidak seimbang perlu baris atau kolom *dummy*.
- Program membatasi iterasi sampai 200 dan jumlah baris sampai 31 (penanda baris pada `used` memakai `int` 32 bit). Batas matriks adalah 100×100.

---

## 12. Kompleksitas

Misalkan $m$ baris, $n$ kolom, dan $K$ jumlah iterasi. Perkiraan berikut berdasarkan struktur kode `CSMPerantara.c` dan hanya membandingkan CSM (rute langsung) dengan CSM-Perantara.

| Tahap | CSM (rute langsung) | CSM-Perantara (satu baris perantara) |
|---|---|---|
| Pra-iterasi (TC, FLC, alokasi, status) | $O(mn)$ | sama |
| Evaluasi satu sel ER | $O(m)$ | $O(m + m \cdot n \cdot m) = O(m^2 n)$ |
| Satu iterasi (maksimal $mn$ sel ER) | $O(m^2 n)$ | $O(m^3 n^2)$ pada kasus terburuk |
| Total | $O(K\, m^2 n)$ | $O(K\, m^3 n^2)$ |
| Ruang | $O(mn)$ | $O(mn)$ |

Pada praktiknya jumlah sel ER yang berisi unit jauh lebih kecil dari $mn$, rute berantai hanya melalui baris Satisfied, dan aturan batas biaya mencoret baris perantara yang tidak mungkin lebih murah, sehingga waktu nyatanya sangat kecil. Menjalankan seluruh 69 dataset (termasuk menulis jejak iterasi ke `csmBaruBatas.txt`) memerlukan sekitar 160-175 milidetik pada mesin kami.

---

## 13. Kesimpulan

1. CSM-Perantara mempertahankan kerangka CSM (TC, TCS, alokasi FLC, status ER / NR / Satisfied, Diff terkecil) dan menambahkan **pemindahan lewat baris perantara**: unit keluar dari baris ER melalui baris Satisfied sebelum sampai ke baris NR pada kolom lain, dengan biaya rute sama dengan jumlah dua tahap pemindahan.
2. CSM-Perantara juga menambahkan **aturan batas biaya** yang mencoret baris perantara yang tidak mungkin lebih murah dari rute langsung, serta **aturan seri** yang eksplisit untuk rute berantai. Keduanya tidak ada pada CSM asli.
3. Pada 69 dataset, CSM-Perantara optimal pada **66 dataset** dengan akurasi tertinggi **95,65%**, di atas RBS-CS (88,41%), Avg-LCM (79,71%), dan CSM asli (62,32%). Dv rata-ratanya hanya **0,09%**, dibanding 3,79% pada CSM asli.
4. CSM-Perantara menghasilkan lebih banyak IP positif daripada negatif terhadap setiap metode pembanding, tanpa IP negatif terhadap CSM asli. CSM-Perantara menyelesaikan semua dataset pada 15 dari 18 ukuran matriks dan mencatat total iterasi terkecil (**54**, dibanding 148 pada CSM asli dan 82 pada RBS-CS), dengan 58 dari 69 dataset sudah optimal setelah tahap IBFS.
5. Tiga dataset yang belum optimal (`G8_S03`, `G8_S05`, `G8_S06`) berukuran 13×13 ke atas, sehingga perbaikan aturan pemilihan untuk matriks persegi yang sangat besar masih terbuka. Penelitian lanjutan juga dapat memperluas CSM-Perantara untuk masalah tidak seimbang dan dataset domain khusus seperti kesehatan, distribusi rantai dingin, dan logistik perkotaan.

---

## 14. Struktur Repositori

```text
.
├── 69/                 # 69 file dataset (G1_N01.txt ... G9_R5.txt)
├── img/                # gambar versi sebelumnya (belum memuat aturan batas biaya)
├── CSMPerantara.c      # implementasi CSM-Perantara (MAXHOP dan BATAS dapat diatur)
└── README.md           # laporan ini
```

---

## 15. Referensi

1. Karagul, K., & Sahin, Y. (2020). A novel approximation method to obtain initial basic feasible solution of transportation problem. *Journal of King Saud University - Engineering Sciences*, 32(3), 211-218. doi:10.1016/j.jksues.2019.03.003.
2. Rafi, F. S., & Islam, S. (2020). A Comparative Study of Solving Methods of Transportation Problem in Linear Programming Problem. *Journal of Advances in Mathematics and Computer Science*, 35(5), 45-67. doi:10.9734/jamcs/2020/v35i530281.
3. Ahmed, M. M., Khan, A. R., Ahmed, F., & Uddin, M. S. (2016). Incessant Allocation Method for Solving Transportation Problems. *American Journal of Operations Research*, 6(3), 236-244. doi:10.4236/ajor.2016.63024.
4. Amaliah, B., Fatichah, C., & Suryani, E. (2022). A supply selection method for better feasible solution of balanced transportation problem. *Expert Systems with Applications*, 203, 117399. doi:10.1016/j.eswa.2022.117399.
5. Amaliah, B., Fatichah, C., & Suryani, E. (2019). Total opportunity cost matrix - Minimal total: A new approach to determine initial basic feasible solution of a transportation problem. *Egyptian Informatics Journal*, 20(2), 131-141. doi:10.1016/j.eij.2019.01.002.
6. Babu, M. A., Hoque, M. A., & Uddin, M. S. (2020). A heuristic for obtaining better initial feasible solution to the transportation problem. *Opsearch*, 57(1), 221-245. doi:10.1007/s12597-019-00429-5.
7. Korukoğlu, S., & Balli, S. (2011). An improved Vogel's approximation method for the transportation problem. *Mathematical and Computational Applications*, 16(2), 370-381. doi:10.3390/mca16020370.
8. Charnes, A., & Cooper, W. W. (1954). The Stepping Stone Method of Explaining Linear Programming Calculations in Transportation Problems. *Management Science*, 1(1), 49-69. doi:10.1287/mnsc.1.1.49.
9. Juman, Z. A. M. S., & Hoque, M. A. (2015). An efficient heuristic to obtain a better initial feasible solution to the transportation problem. *Applied Soft Computing*, 34, 813-826. doi:10.1016/j.asoc.2015.05.009.
10. Goyal, S. K. (1984). Improving VAM for unbalanced transportation problems. *Journal of the Operational Research Society*, 35(12), 1113-1114. doi:10.1057/jors.1984.217.
11. Ahmed, M. M., Khan, A. R., Uddin, M. S., & Ahmed, F. (2016). A New Approach to Solve Transportation Problems. *Open Journal of Optimization*, 5(1), 22-30. doi:10.4236/ojop.2016.51003.
12. Kousalya, P., & Malarvizhi, P. (2016). A new technique for finding initial basic feasible solution to transportation problem. *International Journal of Engineering and Management Research*, 6(3), 25-29.
13. Wireko, F. A., Mensah, I. D. K., Aborhey, E. N. A., Appiah, S. A., Sebil, C., & Ackora-Prah, J. (2025). The maximum range method for finding initial basic feasible solution for transportation problems. *Results in Control and Optimization*, 19, 100551. doi:10.1016/j.rico.2025.100551.
14. Amreen, M., & Venkateswarlu, B. (2025). A New Strategy for Solving the Initial Basic Feasible Solution of the Transportation Problem Using Exponential Distribution and a New Penalty Model. *Baghdad Science Journal*, 22(9), 3067-3079. doi:10.21123/2411-7986.5064.
15. Boah, D. K., Fiele, S. A., & Etwire, C. J. (2026). A New Algorithm for Finding Initial Basic Feasible Solutions of Transportation Problems. *AppliedMath*, 6(4), 58. doi:10.3390/appliedmath6040058.
16. Pradhan, A., Karan, A., Das, S., & Biswal, M. P. (2025). Avoid Maximum Cost Method for Solving Linear Fractional Transshipment Problem. *International Journal of Mathematical, Engineering and Management Sciences*, 10(3), 654-675. doi:10.33889/IJMEMS.2025.10.3.034.
17. Kirupavathi, S., & Sandhiya, S. (2025). An enhanced framework for fuzzy transportation problems using enneadecagon fuzzy numbers with dual ranking and stepping stone optimization. *International Journal of Applied Mathematics*, 38(4S), 672-682. doi:10.12732/ijam.v38i4s.260.
18. Kaur, S., Dahiya, K., & Sharma, A. (2025). Two-phase time minimization transportation problem with the restricted flow. *Mathematics and Computers in Simulation*, 229, 611-635. doi:10.1016/j.matcom.2024.09.030.
19. Amaliah, B., Fatichah, C., & Suryani, E. (2022). A new heuristic method of finding the initial basic feasible solution to solve the transportation problem. *Journal of King Saud University - Computer and Information Sciences*, 34(5), 2298-2307. doi:10.1016/j.jksuci.2020.07.007.
20. Ramadan, S. Z., & Ramadan, I. Z. (2012). Hybrid two-stage algorithm for solving transportation problem. *Modern Applied Science*, 6(4), 12-22. doi:10.5539/mas.v6n4p12.
21. Edward Samuel, A. (2012). Improved zero point method (IZPM) for the transportation problems. *Applied Mathematical Sciences*, 6(109-112), 5421-5426.
22. Kaur, L., Rakshit, M., & Singh, S. (2018). An Improvement in Maximum Difference Method to Find Initial Basic Feasible Solution for Transportation Problem. *International Journal of Computer Sciences and Engineering*, 6(9), 533-535. doi:10.26438/ijcse/v6i9.533535.
23. Das, U. K., Babu, M. A., Khan, A. R., Helal, M. A., & Uddin, M. S. (2014). Logical development of Vogel's approximation method (LD-VAM): an approach to find basic feasible solution of transportation problem. *International Journal of Scientific & Technology Research (IJSTR)*, 3(2), 42-48.
24. Amreen, M., & Venkateswarlu, B. (2024). A new way for solving transportation issues based on the exponential distribution and the contraharmonic mean. *Journal of Applied Mathematics and Informatics*, 42(3), 647-661. doi:10.14317/jami.2024.647.
25. Amreen, M., Bio, A. J., & Venkateswarlu, B. (2024). An innovative method to develop the initial basic feasible solution to a transportation issue. *African Journal of Biological Sciences*, 6(14), 348-363. doi:10.48047/AFJBS.6.14.2024.
26. Patel, R. G., Bhathawala, P. H., & Patel, B. S. (2017). An Alternate Approach to Find an Optimal Solution of a Transportation Problem. *IOSR Journal of Mathematics*, 13(1), 1-5. doi:10.9790/5728-1301030105.
27. Ahmed, M. M., Islam, M. A., Katun, M., Yesmin, S., & Uddin, M. S. (2015). New Procedure of Finding an Initial Basic Feasible Solution of the Time Minimizing Transportation Problems. *Open Journal of Applied Sciences*, 5(10), 634-640. doi:10.4236/ojapps.2015.510062.
28. Ji, P., & Chu, K. F. (2002). A dual-matrix approach to the transportation problem. *Asia-Pacific Journal of Operational Research*, 19(1), 35.
29. Sahito, S. (2021). Modification of Vogel's Approximation Method for Optimality of Transportation Problem by Statistical Technique. *Quaid-e-Awam University Research Journal of Engineering, Science & Technology*, 19(2), 42. doi:10.52584/qrj.1902.07.
30. Referensi Cost Supply Method (CSM) asli (akan dilengkapi).
31. Amaliah, B., Adillion, I. G., Nuralamsyah, B., Alzamzami, M. N., Dhaifullah, D. D., Basori, A. H., & Bunyamin, R. F. (2026). Supply Average Method for Finding the Initial Basic Feasible Solution of Transportation Problem. *Emerging Science Journal*, 10(5), 2835-2851. doi:10.28991/ESJ-2026-010-05-012.
32. Dataset compilation of Transportation Problem for TMA-VAM (2026). Tersedia daring: https://its.id/m/Lampiran_Dataset_TMA-VAM (diakses Desember 2026).
