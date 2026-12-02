#include "farmcare.h"

void bacaBaris(const char *prompt, char *buffer, int ukuran) {
    printf("%s", prompt);
    if (fgets(buffer, ukuran, stdin) != NULL) {
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
                buffer[--len] = '\0';
            }
        } else {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
            }
        }
    } else {
        buffer[0] = '\0';
    }
}

int bacaInt(const char *prompt) {
    char buf[64];
    int nilai;
    while (1) {
        bacaBaris(prompt, buf, sizeof(buf));
        if (sscanf(buf, "%d", &nilai) == 1) {
            return nilai;
        }
        printf("Input tidak valid. Masukkan angka bulat.\n");
    }
}

double bacaDouble(const char *prompt) {
    char buf[64];
    double nilai;
    while (1) {
        bacaBaris(prompt, buf, sizeof(buf));
        if (sscanf(buf, "%lf", &nilai) == 1) {
            return nilai;
        }
        printf("Input tidak valid. Masukkan angka yang benar.\n");
    }
}

int ambilBulanDariTanggal(const char *tanggal) {
    int hari = 0, bulan = 0, tahun = 0;
    if (sscanf(tanggal, "%d-%d-%d", &hari, &bulan, &tahun) == 3) {
        if (bulan >= 1 && bulan <= 12) {
            return bulan;
        }
    }
    return 0;
}

void formatRupiah(double nilai, char *out, int ukuran) {
    long long bulat = (long long)(nilai >= 0 ? nilai + 0.5 : nilai - 0.5);
    int negatif = 0;
    if (bulat < 0) {
        negatif = 1;
        bulat = -bulat;
    }

    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%lld", bulat);
    int len = (int)strlen(tmp);

    char hasil[80];
    int pos = 0;
    for (int i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            hasil[pos++] = '.';
        }
        hasil[pos++] = tmp[i];
    }
    hasil[pos] = '\0';

    if (negatif) {
        snprintf(out, ukuran, "-Rp %s", hasil);
    } else {
        snprintf(out, ukuran, "Rp %s", hasil);
    }
}

const char *namaJenisBiaya(JenisBiaya jenis) {
    switch (jenis) {
        case BIAYA_BIBIT: return "Bibit";
        case BIAYA_PUPUK: return "Pupuk";
        case BIAYA_TENAGA_KERJA: return "Tenaga Kerja";
        case BIAYA_PESTISIDA: return "Pestisida";
        case BIAYA_SEWA_ALAT: return "Sewa Alat";
        case BIAYA_LAINNYA: return "Lainnya";
        default: return "Tidak Diketahui";
    }
}

const char *namaStatusDistribusi(StatusDistribusi status) {
    switch (status) {
        case DIST_DIPROSES: return "Diproses";
        case DIST_DIKIRIM: return "Dikirim";
        case DIST_SELESAI: return "Selesai";
        default: return "Tidak Diketahui";
    }
}

/* Mencari node tanaman berdasarkan ID dan mengembalikan alamat node (pointer) */
NodeTanaman *cariTanaman(NodeTanaman *head, int id) {
    NodeTanaman *curr = head;
    while (curr != NULL) {
        if (curr->data.id == id) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

int tanamanPunyaRelasi(const SistemFarmCare *sys, int id_tanaman) {
    const NodePanen *p = sys->head_panen;
    while (p != NULL) {
        if (p->data.id_tanaman == id_tanaman) return 1;
        p = p->next;
    }

    const NodeBiaya *b = sys->head_biaya;
    while (b != NULL) {
        if (b->data.id_tanaman == id_tanaman) return 1;
        b = b->next;
    }

    const NodePenjualan *j = sys->head_penjualan;
    while (j != NULL) {
        if (j->data.id_tanaman == id_tanaman) return 1;
        j = j->next;
    }

    const NodeDistribusi *d = sys->head_distribusi;
    while (d != NULL) {
        if (d->data.id_tanaman == id_tanaman) return 1;
        d = d->next;
    }
    return 0;
}

void catatLogStok(SistemFarmCare *sys, int id_tanaman, const char *tanggal,
                  const char *ket, double perubahan, double stok_sesudah) {
    NodeLogStok *baru = (NodeLogStok *)malloc(sizeof(NodeLogStok));
    if (baru == NULL) {
        return;
    }
    baru->data.id_tanaman = id_tanaman;
    snprintf(baru->data.tanggal, sizeof(baru->data.tanggal), "%s", tanggal);
    snprintf(baru->data.keterangan, sizeof(baru->data.keterangan), "%s", ket);
    baru->data.perubahan = perubahan;
    baru->data.stok_sesudah = stok_sesudah;
    baru->next = NULL;

    if (sys->head_log_stok == NULL) {
        sys->head_log_stok = baru;
    } else {
        NodeLogStok *curr = sys->head_log_stok;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }
}

void tambahTanaman(SistemFarmCare *sys) {
    Tanaman t;
    memset(&t, 0, sizeof(Tanaman));

    printf("\n--- Tambah Data Tanaman ---\n");
    printf("Saran ID berikutnya: %d\n", sys->next_id_tanaman);
    t.id = bacaInt("ID Tanaman (unik)  : ");
    if (t.id <= 0) {
        printf("ID harus lebih besar dari 0.\n");
        return;
    }
    if (cariTanaman(sys->head_tanaman, t.id) != NULL) {
        printf("Gagal: ID Tanaman %d sudah terdaftar.\n", t.id);
        return;
    }

    bacaBaris("Nama Komoditas     : ", t.nama, sizeof(t.nama));
    if (strlen(t.nama) == 0) {
        printf("Nama komoditas tidak boleh kosong.\n");
        return;
    }
    bacaBaris("Kategori           : ", t.kategori, sizeof(t.kategori));
    bacaBaris("Satuan (kg/ton/dll): ", t.satuan, sizeof(t.satuan));
    do {
        t.harga_jual = bacaDouble("Harga Jual (Rp)    : ");
        if (t.harga_jual < 0) {
            printf("Harga jual tidak boleh negatif.\n");
        }
    } while (t.harga_jual < 0);

    do {
        t.stok = bacaDouble("Stok Awal          : ");
        if (t.stok < 0) {
            printf("Stok awal tidak boleh negatif.\n");
        }
    } while (t.stok < 0);

    bacaBaris("Informasi Dasar    : ", t.catatan, sizeof(t.catatan));

    NodeTanaman *baru = (NodeTanaman *)malloc(sizeof(NodeTanaman));
    if (baru == NULL) {
        printf("Gagal mengalokasikan memori.\n");
        return;
    }
    baru->data = t;
    baru->next = NULL;

    if (sys->head_tanaman == NULL) {
        sys->head_tanaman = baru;
    } else {
        NodeTanaman *curr = sys->head_tanaman;
        while (curr->next != NULL) {
            curr = curr->next;
        }
        curr->next = baru;
    }

    if (t.id >= sys->next_id_tanaman) {
        sys->next_id_tanaman = t.id + 1;
    }
    if (t.stok > 0) {
        catatLogStok(sys, t.id, "AWAL", "Stok awal tanaman", t.stok, t.stok);
    }
    sys->ada_perubahan = 1;
    printf("Data tanaman '%s' (ID %d) berhasil ditambahkan.\n", t.nama, t.id);
}

void tampilkanDaftarTanaman(const SistemFarmCare *sys) {
    printf("\n=== Daftar Tanaman ===\n");
    if (sys->head_tanaman == NULL) {
        printf("Belum ada data tanaman.\n");
        return;
    }

    printf("%-5s %-18s %-12s %-8s %-14s %-10s %s\n",
           "ID", "Nama", "Kategori", "Satuan", "Harga Jual", "Stok", "Catatan");
    printf("------------------------------------------------------------------------------------\n");

    const NodeTanaman *curr = sys->head_tanaman;
    char rp[32];
    while (curr != NULL) {
        formatRupiah(curr->data.harga_jual, rp, sizeof(rp));
        printf("%-5d %-18s %-12s %-8s %-14s %-10.2f %s\n",
               curr->data.id,
               curr->data.nama,
               curr->data.kategori,
               curr->data.satuan,
               rp,
               curr->data.stok,
               curr->data.catatan);
        curr = curr->next;
    }
}

void ubahTanaman(SistemFarmCare *sys) {
    printf("\n--- Ubah Data Tanaman ---\n");
    int id = bacaInt("Masukkan ID Tanaman yang akan diubah: ");
    NodeTanaman *node = cariTanaman(sys->head_tanaman, id);
    if (node == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    printf("Mengubah data untuk: %s (Kosongkan jika tidak diubah)\n", node->data.nama);
    char buf[60];

    bacaBaris("Nama baru          : ", buf, sizeof(buf));
    if (strlen(buf) > 0) {
        snprintf(node->data.nama, sizeof(node->data.nama), "%s", buf);
    }

    bacaBaris("Kategori baru      : ", buf, sizeof(buf));
    if (strlen(buf) > 0) {
        snprintf(node->data.kategori, sizeof(node->data.kategori), "%s", buf);
    }

    bacaBaris("Satuan baru        : ", buf, sizeof(buf));
    if (strlen(buf) > 0) {
        snprintf(node->data.satuan, sizeof(node->data.satuan), "%s", buf);
    }

    bacaBaris("Info dasar baru    : ", buf, sizeof(buf));
    if (strlen(buf) > 0) {
        snprintf(node->data.catatan, sizeof(node->data.catatan), "%s", buf);
    }

    sys->ada_perubahan = 1;
    printf("Data tanaman ID %d berhasil diperbarui.\n", id);
}

void hapusTanaman(SistemFarmCare *sys) {
    printf("\n--- Hapus Data Tanaman ---\n");
    int id = bacaInt("Masukkan ID Tanaman yang akan dihapus: ");

    NodeTanaman *curr = sys->head_tanaman;
    NodeTanaman *prev = NULL;
    while (curr != NULL && curr->data.id != id) {
        prev = curr;
        curr = curr->next;
    }

    if (curr == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    if (tanamanPunyaRelasi(sys, id)) {
        printf("Penghapusan ditolak: tanaman '%s' masih memiliki catatan panen/biaya/penjualan/distribusi.\n",
               curr->data.nama);
        return;
    }

    if (prev == NULL) {
        sys->head_tanaman = curr->next;
    } else {
        prev->next = curr->next;
    }
    printf("Tanaman '%s' (ID %d) berhasil dihapus.\n", curr->data.nama, curr->data.id);
    free(curr);
    sys->ada_perubahan = 1;
}

void cariDanTampilkanTanaman(const SistemFarmCare *sys) {
    printf("\n--- Cari Tanaman ---\n");
    int id = bacaInt("Masukkan ID Tanaman: ");
    NodeTanaman *node = cariTanaman(sys->head_tanaman, id);
    if (node == NULL) {
        printf("Tanaman dengan ID %d tidak ditemukan.\n", id);
        return;
    }

    char rp[32];
    formatRupiah(node->data.harga_jual, rp, sizeof(rp));
    printf("ID        : %d\n", node->data.id);
    printf("Nama      : %s\n", node->data.nama);
    printf("Kategori  : %s\n", node->data.kategori);
    printf("Satuan    : %s\n", node->data.satuan);
    printf("Harga Jual: %s / %s\n", rp, node->data.satuan);
    printf("Stok      : %.2f %s\n", node->data.stok, node->data.satuan);
    printf("Info      : %s\n", node->data.catatan);
}

void menuKelolaTanaman(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== KELOLA DATA TANAMAN ===\n");
        printf("1. Tambah Tanaman\n");
        printf("2. Tampilkan Daftar Tanaman\n");
        printf("3. Ubah Data Tanaman\n");
        printf("4. Hapus Data Tanaman\n");
        printf("5. Cari Tanaman (ID)\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        switch (pilih) {
            case 1: tambahTanaman(sys); break;
            case 2: tampilkanDaftarTanaman(sys); break;
            case 3: ubahTanaman(sys); break;
            case 4: hapusTanaman(sys); break;
            case 5: cariDanTampilkanTanaman(sys); break;
            case 0: break;
            default: printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

void menuHargaJual(SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== HARGA JUAL ===\n");
        printf("1. Tampilkan Daftar Harga Jual\n");
        printf("2. Tambah / Perbarui Harga Jual\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        if (pilih == 1) {
            const NodeTanaman *curr = sys->head_tanaman;
            char rp[32];
            if (curr == NULL) {
                printf("Belum ada data tanaman.\n");
            } else {
                printf("%-5s %-20s %-10s %s\n", "ID", "Komoditas", "Satuan", "Harga Jual");
                printf("--------------------------------------------------\n");
                while (curr != NULL) {
                    formatRupiah(curr->data.harga_jual, rp, sizeof(rp));
                    printf("%-5d %-20s %-10s %s\n",
                           curr->data.id, curr->data.nama, curr->data.satuan, rp);
                    curr = curr->next;
                }
            }
        } else if (pilih == 2) {
            int id = bacaInt("ID Tanaman: ");
            NodeTanaman *node = cariTanaman(sys->head_tanaman, id);
            if (node == NULL) {
                printf("Tanaman tidak ditemukan.\n");
            } else {
                char rp_lama[32], rp_baru[32];
                formatRupiah(node->data.harga_jual, rp_lama, sizeof(rp_lama));
                printf("Komoditas: %s | Harga saat ini: %s/%s\n",
                       node->data.nama, rp_lama, node->data.satuan);

                double harga_baru;
                do {
                    harga_baru = bacaDouble("Masukkan harga jual baru (Rp): ");
                    if (harga_baru < 0) {
                        printf("Harga tidak boleh negatif.\n");
                    }
                } while (harga_baru < 0);

                double harga_lama = node->data.harga_jual;
                node->data.harga_jual = harga_baru;
                formatRupiah(harga_baru, rp_baru, sizeof(rp_baru));

                char ket[120];
                snprintf(ket, sizeof(ket), "Ubah harga %s (%s -> %s)",
                         node->data.nama, rp_lama, rp_baru);
                pushRiwayat(sys, AKSI_UBAH_HARGA, id, id, harga_lama, 0.0, 0, ket);
                sys->ada_perubahan = 1;
                printf("Harga jual %s berhasil diperbarui menjadi %s.\n",
                       node->data.nama, rp_baru);
            }
        } else if (pilih != 0) {
            printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}

void menuPersediaan(const SistemFarmCare *sys) {
    int pilih;
    do {
        printf("\n=== PENGELOLAAN PERSEDIAAN ===\n");
        printf("1. Tampilkan Semua Stok\n");
        printf("2. Cari Stok Komoditas\n");
        printf("3. Periksa Stok Minimum (< %.0f)\n", BATAS_STOK_MINIMUM);
        printf("4. Riwayat Perubahan Stok\n");
        printf("0. Kembali\n");
        pilih = bacaInt("Pilih submenu: ");

        switch (pilih) {
            case 1: {
                const NodeTanaman *curr = sys->head_tanaman;
                if (curr == NULL) {
                    printf("Belum ada data tanaman.\n");
                    break;
                }
                printf("%-5s %-20s %-12s %s\n", "ID", "Komoditas", "Stok", "Satuan");
                printf("------------------------------------------------\n");
                while (curr != NULL) {
                    printf("%-5d %-20s %-12.2f %s\n",
                           curr->data.id, curr->data.nama, curr->data.stok, curr->data.satuan);
                    curr = curr->next;
                }
                break;
            }
            case 2: {
                int id = bacaInt("Masukkan ID Tanaman: ");
                NodeTanaman *node = cariTanaman(sys->head_tanaman, id);
                if (node == NULL) {
                    printf("Tanaman tidak ditemukan.\n");
                } else {
                    printf("Stok %s saat ini: %.2f %s\n",
                           node->data.nama, node->data.stok, node->data.satuan);
                }
                break;
            }
            case 3: {
                const NodeTanaman *curr = sys->head_tanaman;
                int ada = 0;
                printf("Daftar komoditas dengan stok di bawah %.0f:\n", BATAS_STOK_MINIMUM);
                while (curr != NULL) {
                    if (curr->data.stok < BATAS_STOK_MINIMUM) {
                        printf("- [ID %d] %s: %.2f %s\n",
                               curr->data.id, curr->data.nama, curr->data.stok, curr->data.satuan);
                        ada = 1;
                    }
                    curr = curr->next;
                }
                if (!ada) {
                    printf("Semua stok komoditas berada di atas batas minimum.\n");
                }
                break;
            }
            case 4: {
                const NodeLogStok *log = sys->head_log_stok;
                if (log == NULL) {
                    printf("Belum ada riwayat perubahan stok.\n");
                    break;
                }
                printf("%-12s %-5s %-28s %-10s %s\n",
                       "Tanggal", "ID", "Keterangan", "Perubahan", "Stok Akhir");
                printf("------------------------------------------------------------------------\n");
                while (log != NULL) {
                    printf("%-12s %-5d %-28s %+-10.2f %.2f\n",
                           log->data.tanggal, log->data.id_tanaman,
                           log->data.keterangan, log->data.perubahan,
                           log->data.stok_sesudah);
                    log = log->next;
                }
                break;
            }
            case 0:
                break;
            default:
                printf("Pilihan tidak valid.\n");
        }
    } while (pilih != 0);
}
