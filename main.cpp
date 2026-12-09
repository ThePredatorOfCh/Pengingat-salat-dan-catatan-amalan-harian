// Prototype konsol: Aplikasi Pengingat Salat dan Catatan Amalan Harian (RPL 52338, Topik 4)
// Ini simulasi di terminal untuk mencoba alur SRS, bukan aplikasi Android sungguhan.
// Compile : g++ -std=c++11 -Wall main.cpp -o pengingat
// Jalankan: ./pengingat
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <ctime>
#include <cstdio>
using namespace std;

// ---------- Data ----------
struct Salat { string nama; int menit; };           // menit sejak 00.00
struct Pengaturan {
    int  bentuk = 2;          // 1 notifikasi biasa, 2 banner (bawaan, FR-09), 3 layar penuh
    int  suara = 1;           // indeks daftar suara (FR-11)
    bool izin = true;         // izin tampil di atas aplikasi lain (simulasi)
    bool awal = false;        // pengingat awal 5 menit (FR-12)
    bool catatan = false;     // pengingat mengisi catatan (FR-18)
    int  jamCatatan = 20 * 60;
};
struct Catatan { int hari; int jenis; };            // hari = nomor hari sejak 1970

const vector<string> JENIS = {"Salat wajib", "Salat sunnah", "Puasa", "Tilawah", "Sedekah", "Dzikir"}; // FR-13
const vector<string> SUARA = {"Adzan pendek", "Beep lembut", "Lonceng"};
// Jadwal contoh (Jakarta). Pada aplikasi nyata diambil dari layanan data publik (FR-01).
const vector<Salat> JADWAL = {{"Subuh", 4*60+35}, {"Zuhur", 11*60+52}, {"Asar", 15*60+14},
                              {"Magrib", 17*60+50}, {"Isya", 19*60+2}};
const string BERKAS = "catatan.txt";

Pengaturan cfg;
vector<Catatan> daftarCatatan;
int target[6] = {0, 0, 0, 0, 0, 0};                 // target per minggu (FR-15)
bool nonaktif[5] = {false, false, false, false, false}; // alarm yang dinonaktifkan hari ini (FR-06)
int jamSimulasi = 11*60 + 47;

// ---------- Utilitas ----------
string hhmm(int m) {
    char b[32]; snprintf(b, sizeof(b), "%02d.%02d", m / 60, m % 60); return b;
}
string baca(const string& prompt) {
    cout << prompt; string s; getline(cin, s); return s;
}
int bacaInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = baca(prompt);
        int v; char x;
        if (sscanf(s.c_str(), "%d %c", &v, &x) == 1 && v >= lo && v <= hi) return v;
        cout << "Masukkan angka " << lo << " sampai " << hi << ".\n";
    }
}
bool parseJam(const string& s, int& m) {
    int h, mm;
    if (sscanf(s.c_str(), "%d%*[.:]%d", &h, &mm) == 2 && h >= 0 && h < 24 && mm >= 0 && mm < 60) { m = h*60 + mm; return true; }
    return false;
}
int nomorHari(int y, int m, int d) {
    tm t = {}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = 12;
    return (int)(mktime(&t) / 86400);
}
int hariIni(string* teks = nullptr) {
    time_t now = time(nullptr); tm* l = localtime(&now);
    if (teks) { char b[48]; snprintf(b, sizeof(b), "%04d-%02d-%02d", l->tm_year + 1900, l->tm_mon + 1, l->tm_mday); *teks = b; }
    return nomorHari(l->tm_year + 1900, l->tm_mon + 1, l->tm_mday);
}
int minggu(int hari) { return (hari + 3) / 7; }     // satu minggu = Senin sampai Minggu
vector<int> hitung(int w) {
    vector<int> c(6, 0);
    for (size_t i = 0; i < daftarCatatan.size(); i++)
        if (minggu(daftarCatatan[i].hari) == w) c[daftarCatatan[i].jenis]++;
    return c;
}
void muatCatatan() {
    ifstream f(BERKAS); string line;
    while (getline(f, line)) {
        int y, m, d, j;
        if (sscanf(line.c_str(), "%d-%d-%d %d", &y, &m, &d, &j) == 4 && j >= 0 && j < 6)
            daftarCatatan.push_back({nomorHari(y, m, d), j});
    }
}

// ---------- UC-02 dan UC-03: pengingat ----------
void tampilPengingat(int i, bool awal) {
    string judul = (awal ? "5 menit lagi " : "Waktu ") + JADWAL[i].nama;
    int bentuk = cfg.bentuk;
    if (!cfg.izin && bentuk != 1) {                  // FR-07: cadangan bila izin belum diberikan
        cout << "(Izin tampil di atas aplikasi lain belum diberikan, memakai notifikasi biasa)\n";
        bentuk = 1;
    }
    cout << "\n";
    if (bentuk == 2) {                               // FR-03: banner di atas aplikasi lain
        cout << "+------------------------------------------+\n";
        cout << "| " << left << setw(40) << judul << " |\n";
        cout << "| [1] Tutup      [2] Nonaktifkan alarm     |\n";
        cout << "+------------------------------------------+\n";
        cout << "|   (aplikasi lain tetap terlihat di bawah) |\n";
    } else if (bentuk == 3) {                        // FR-08: layar penuh
        for (int k = 0; k < 2; k++) cout << "##############################################\n";
        cout << "#                                            #\n";
        cout << "#   " << left << setw(40) << judul << " #\n";
        cout << "#   [1] Tutup      [2] Nonaktifkan alarm     #\n";
        cout << "#                                            #\n";
        for (int k = 0; k < 2; k++) cout << "##############################################\n";
    } else {
        cout << "[NOTIFIKASI] " << judul << "   [1] Tutup  [2] Nonaktifkan alarm\n";
    }
    cout << "(bunyi: " << SUARA[cfg.suara - 1] << " + getar)\n";
    string p = baca("Pilih (Enter = tidak menanggapi): ");
    if (p == "1") {                                  // FR-05
        cout << "Pengingat ditutup. Bunyi dan getaran berhenti.\n";
    } else if (p == "2") {                           // FR-06
        nonaktif[i] = true;
        cout << "Alarm " << JADWAL[i].nama << " dinonaktifkan untuk hari ini. Alarm berikutnya tetap aktif.\n";
    } else {
        cout << "Tidak ada tanggapan. Bunyi dan getaran berhenti setelah 30 detik.\n";
    }
}

void simulasiWaktu() {
    cout << "\n--- Simulasi waktu --- (sekarang " << hhmm(jamSimulasi) << ")\n";
    string s = baca("Jam (HH.MM), 'n' = waktu salat berikutnya, 'a' = 5 menit sebelum berikutnya: ");
    int next = -1;
    for (size_t i = 0; i < JADWAL.size(); i++) if (JADWAL[i].menit > jamSimulasi) { next = (int)i; break; }
    if (s == "n" || s == "a") {
        if (next < 0) { cout << "Tidak ada waktu salat lagi hari ini.\n"; return; }
        jamSimulasi = JADWAL[next].menit - (s == "a" ? 5 : 0);
    } else if (!parseJam(s, jamSimulasi)) { cout << "Format jam salah.\n"; return; }
    cout << "Jam simulasi: " << hhmm(jamSimulasi) << "\n";
    bool ada = false;
    for (size_t i = 0; i < JADWAL.size(); i++) {
        if (nonaktif[i]) continue;
        if (cfg.awal && jamSimulasi == JADWAL[i].menit - 5) { tampilPengingat((int)i, true); ada = true; }
        if (jamSimulasi == JADWAL[i].menit)                 { tampilPengingat((int)i, false); ada = true; }
    }
    if (cfg.catatan && jamSimulasi == cfg.jamCatatan) { cout << "\n[NOTIFIKASI] Isi catatan amalan hari ini\n"; ada = true; }
    if (!ada) cout << "Tidak ada pengingat pada jam ini.\n";
}

// ---------- UC-01: Beranda ----------
void beranda() {
    cout << "\n=== BERANDA === Jakarta (jadwal contoh)\n";
    int next = -1;
    for (size_t i = 0; i < JADWAL.size(); i++) if (JADWAL[i].menit > jamSimulasi) { next = (int)i; break; }
    for (size_t i = 0; i < JADWAL.size(); i++) {
        cout << (int(i) == next ? " > " : "   ") << left << setw(8) << JADWAL[i].nama << hhmm(JADWAL[i].menit)
             << (nonaktif[i] ? "  (alarm nonaktif)" : "") << "\n";
    }
    if (next >= 0) cout << "Berikutnya: " << JADWAL[next].nama << " pukul " << hhmm(JADWAL[next].menit) << "\n";
    string tgl; hariIni(&tgl);
    cout << "\nCatatan hari ini (" << tgl << "):\n";
    bool ada = false; int h = hariIni();
    for (size_t i = 0; i < daftarCatatan.size(); i++)
        if (daftarCatatan[i].hari == h) { cout << "  - " << JENIS[daftarCatatan[i].jenis] << "\n"; ada = true; }
    if (!ada) cout << "  (belum ada)\n";
}

// ---------- UC-04: Pengaturan ----------
void pengaturan() {
    while (true) {
        cout << "\n--- Pengaturan pengingat ---\n";
        cout << "1. Bentuk pengingat : " << (cfg.bentuk == 1 ? "Notifikasi biasa" : cfg.bentuk == 2 ? "Banner (bawaan)" : "Layar penuh") << "\n";
        cout << "2. Suara pengingat  : " << SUARA[cfg.suara - 1] << "\n";
        cout << "3. Pengingat awal 5 menit : " << (cfg.awal ? "aktif" : "nonaktif") << "\n";
        cout << "4. Pengingat isi catatan  : " << (cfg.catatan ? "aktif, jam " + hhmm(cfg.jamCatatan) : string("nonaktif")) << "\n";
        cout << "5. Izin tampil di atas aplikasi lain : " << (cfg.izin ? "diberikan" : "belum diberikan") << " (simulasi)\n";
        cout << "0. Kembali\n";
        int p = bacaInt("Pilih: ", 0, 5);
        if (p == 0) return;
        if (p == 1) { cout << "1) Notifikasi biasa  2) Banner  3) Layar penuh\n"; cfg.bentuk = bacaInt("Bentuk: ", 1, 3); }
        if (p == 2) { for (size_t i = 0; i < SUARA.size(); i++) cout << i + 1 << ") " << SUARA[i] << "\n"; cfg.suara = bacaInt("Suara: ", 1, (int)SUARA.size()); }
        if (p == 3) cfg.awal = !cfg.awal;
        if (p == 4) {
            cfg.catatan = !cfg.catatan;
            if (cfg.catatan) { int m; while (!parseJam(baca("Jam pengingat (HH.MM): "), m)) cout << "Format jam salah.\n"; cfg.jamCatatan = m; }
        }
        if (p == 5) cfg.izin = !cfg.izin;
        cout << "Tersimpan.\n";
    }
}

// ---------- UC-05: Catat amalan ----------
void catatAmalan() {
    cout << "\n--- Catat amalan ---\n";
    for (size_t i = 0; i < JENIS.size(); i++) cout << i + 1 << ". " << JENIS[i] << "\n";
    string s = baca("Pilih nomor (contoh: 3 4), lalu Enter = Selesai: ");
    vector<int> pilih; size_t pos = 0;
    while (pos < s.size()) {
        int v, n = 0;
        if (sscanf(s.c_str() + pos, " %d%n", &v, &n) == 1 && n > 0) { if (v >= 1 && v <= 6) pilih.push_back(v - 1); pos += n; }
        else break;
    }
    if (pilih.empty()) { cout << "Pilih jenis amalan\n"; return; }  // jalur gagal (AC-14.2)
    string tgl; int h = hariIni(&tgl);
    ofstream f(BERKAS, ios::app);
    for (size_t i = 0; i < pilih.size(); i++) {
        daftarCatatan.push_back({h, pilih[i]});
        f << tgl << " " << pilih[i] << "\n";
        cout << "Tersimpan: " << JENIS[pilih[i]] << " (" << tgl << ")\n";
    }
}

// ---------- UC-06: Target dan grafik ----------
void grafik() {
    int w = minggu(hariIni()); vector<int> c = hitung(w);
    cout << "\nGrafik minggu ini (batang = catatan, titik = sisa target)\n";
    bool ada = false;
    for (int j = 0; j < 6; j++) {
        if (target[j] <= 0) continue;
        ada = true;
        string bar = string(min(c[j], target[j]), '#') + string(max(0, target[j] - c[j]), '.');
        cout << left << setw(13) << JENIS[j] << "[" << bar << "] " << c[j] << "/" << target[j];
        if (c[j] > target[j]) cout << "  (+" << c[j] - target[j] << ")";
        cout << "\n";
    }
    if (!ada) cout << "Belum ada target. Atur target dulu.\n";
}
void targetGrafik() {
    while (true) {
        cout << "\n--- Target dan grafik ---\n1. Atur target  2. Lihat grafik  0. Kembali\n";
        int p = bacaInt("Pilih: ", 0, 2);
        if (p == 0) return;
        if (p == 2) grafik();
        if (p == 1) {
            for (size_t i = 0; i < JENIS.size(); i++) cout << i + 1 << ". " << JENIS[i] << " (target " << target[i] << ")\n";
            int j = bacaInt("Jenis amalan: ", 1, 6) - 1;
            target[j] = bacaInt("Target per minggu (0-21): ", 0, 21);
            cout << "Target " << JENIS[j] << " " << target[j] << " per minggu tersimpan.\n";
        }
    }
}

// ---------- UC-07: Rekap mingguan ----------
void rekap() {
    int w = minggu(hariIni()) - 1; vector<int> c = hitung(w);
    cout << "\n=== REKAP MINGGU LALU ===\n";
    bool ada = false;
    for (int j = 0; j < 6; j++) {
        if (c[j] == 0 && target[j] == 0) continue;
        ada = true;
        cout << left << setw(13) << JENIS[j] << c[j];
        if (target[j] > 0) cout << " dari target " << target[j];
        cout << "\n";
    }
    if (!ada) cout << "Belum ada catatan atau target pada minggu lalu.\n";
}

int main() {
    muatCatatan();
    cout << "PROTOTYPE Pengingat Salat dan Catatan Amalan Harian (simulasi konsol)\n";
    while (true) {
        cout << "\n===== MENU =====\n1. Beranda (jadwal salat)\n2. Simulasi waktu dan pengingat\n3. Catat amalan\n"
                "4. Target dan grafik\n5. Rekap mingguan\n6. Pengaturan pengingat\n0. Keluar\n";
        int p = bacaInt("Pilih: ", 0, 6);
        if (p == 0) break;
        if (p == 1) beranda();
        if (p == 2) simulasiWaktu();
        if (p == 3) catatAmalan();
        if (p == 4) targetGrafik();
        if (p == 5) rekap();
        if (p == 6) pengaturan();
    }
    cout << "Sampai jumpa.\n";
    return 0;
}