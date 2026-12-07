// Flappy Bird Terminal - Tugas UAS Pengenalan Pemrograman (C++)
// Kompilasi (Linux/CoCalc): g++ -std=c++17 -O0 -Wall -Wextra flappy_term.cpp -o flappy_term
// Kompilasi (Windows)     : g++ -std=c++17 -O0 -static flappy_term.cpp -o flappy_term.exe -lwinmm
//
// Kontrol: Spasi / Panah Atas / W = lompat | Panah Bawah / S = turun cepat
//          R = main lagi (saat Game Over) | Q = ke menu

#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <csignal>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
  #include <conio.h>
  #include <mmsystem.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif

using namespace std;

#define LEBAR 50
#define TINGGI 20
#define BURUNG_X 10
#define LEBAR_PIPA 4
#define JARAK_PIPA 18
#define TINGGI_CELAH 7
#define MAKS_PIPA 10
#define TICK_MS 100
#define HITUNG_MUNDUR 30
#define MAKS_TOP 5
#define MAKS_RIWAYAT 100

const float GRAVITASI   = 0.12f;
const float LONCAT      = -0.95f;
const float JATUH_MAKS  = 0.70f;
const float TURUN_CEPAT = 1.00f;

const int LAYAR_AWAL   = 0;
const int LAYAR_HITUNG = 1;
const int LAYAR_MAIN   = 2;
const int LAYAR_KALAH  = 3;

const char* FILE_LOMPAT = "flap.wav";
const char* FILE_SIAP   = "ready.wav";
const char* FILE_KALAH  = "gameover.wav";
const char* FILE_SKOR   = "skor.txt";
const bool  PAKAI_FILE_SENDIRI = false;   

int   layar = LAYAR_AWAL;
float burungY = TINGGI / 2.0f;
float burungV = 0;
int   skor = 0;
int   highScore = 0;
int   rekorSebelum = 0;
int   hitungMundur = 0;
string namaPemain;

int  pipaX[MAKS_PIPA];
int  pipaCelah[MAKS_PIPA];
bool pipaLewat[MAKS_PIPA];
int  jumlahPipa = 0;

string namaTop[MAKS_TOP];
int    skorTop[MAKS_TOP];
int    jumlahTop = 0;
int    riwayat[MAKS_RIWAYAT];
int    jumlahRiwayat = 0;

char gambar[TINGGI][LEBAR];
char gaya[TINGGI][LEBAR];

char sprite[] = {'O', 'X'};

bool inLompat, inTurun, inRestart, inKeluar, inEnter;

void jeda(int ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

short dataSuara[30000];
int   jumlahSampel = 0;

void tulis32(FILE* f, unsigned int v)   { fwrite(&v, 4, 1, f); }
void tulis16(FILE* f, unsigned short v) { fwrite(&v, 2, 1, f); }

void simpanWav(const char* namaFile) {
    FILE* f = fopen(namaFile, "wb");
    if (f == NULL) return;
    unsigned int bytes = jumlahSampel * 2;
    fwrite("RIFF", 1, 4, f); tulis32(f, 36 + bytes);
    fwrite("WAVE", 1, 4, f);
    fwrite("fmt ", 1, 4, f); tulis32(f, 16); tulis16(f, 1); tulis16(f, 1);
    tulis32(f, 22050); tulis32(f, 44100); tulis16(f, 2); tulis16(f, 16);
    fwrite("data", 1, 4, f); tulis32(f, bytes);
    fwrite(dataSuara, 2, jumlahSampel, f);
    fclose(f);
}

void buatKicau() {
    const double PI = 3.14159265358979;
    double dasar[] = {2600, 0, 3000, 0, 2700};     
    double tinggi[] = {1500, 0, 1600, 0, 1800};    
    double lama[]  = {0.05, 0.02, 0.05, 0.02, 0.06};
    double fase = 0;
    jumlahSampel = 0;
    for (int k = 0; k < 5; k++) {
        int n = (int)(22050 * lama[k]);
        for (int i = 0; i < n; i++) {
            if (dasar[k] == 0) {           
                dataSuara[jumlahSampel] = 0;
                jumlahSampel += 1;
                continue;
            }
            double p    = (double)i / n;
            double frek = dasar[k] + tinggi[k] * sin(PI * p) + 120 * sin(2 * PI * 60 * i / 22050);
            fase += 2 * PI * frek / 22050;
            double suara = sin(fase) + 0.3 * sin(2 * fase);     
            dataSuara[jumlahSampel] = (short)(7500 * sin(PI * p) * suara);
            jumlahSampel += 1;
        }
    }
    simpanWav(FILE_LOMPAT);
}

void buatNada(const char* namaFile, double frek[], double durasi[], int jumlahNada) {
    const double PI = 3.14159265358979;
    jumlahSampel = 0;
    for (int k = 0; k < jumlahNada; k++) {
        int n = (int)(22050 * durasi[k]);
        for (int i = 0; i < n; i++) {
            double volume = 1.0 - (double)i / n;
            dataSuara[jumlahSampel] = (short)(14000 * volume * sin(2 * PI * frek[k] * i / 22050));
            jumlahSampel += 1;
        }
    }
    simpanWav(namaFile);
}

void buatSemuaSuara() {
    if (PAKAI_FILE_SENDIRI) return;        
    buatKicau();
    double siapF[] = {523, 659, 784};
    double siapD[] = {0.15, 0.15, 0.30};
    buatNada(FILE_SIAP, siapF, siapD, 3);
    double kalahF[] = {587, 494, 415, 330};
    double kalahD[] = {0.20, 0.20, 0.20, 0.50};
    buatNada(FILE_KALAH, kalahF, kalahD, 4);
}

void mainkanSuara(const char* namaFile) {
#ifdef _WIN32
    PlaySoundA(namaFile, NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#else
    string f = namaFile;
    string perintah = "(paplay " + f + " || aplay -q " + f + " || afplay " + f +
                      " || ffplay -nodisp -autoexit -loglevel quiet " + f + ") >/dev/null 2>&1 &";
    int hasil = system(perintah.c_str());
    (void)hasil;
#endif
}

void bunyiSiap() {
    mainkanSuara(FILE_SIAP);
}

void bunyiKalah() {
    mainkanSuara(FILE_KALAH);
}

bool fileAda(const char* namaFile) {
    FILE* f = fopen(namaFile, "rb");
    if (f == NULL) return false;
    fclose(f);
    return true;
}

void tesSuara() {
    cout << "=== TES SUARA ===" << endl;
    cout << "File flap.wav     : " << (fileAda(FILE_LOMPAT) ? "ada" : "TIDAK ADA") << endl;
    cout << "File ready.wav    : " << (fileAda(FILE_SIAP) ? "ada" : "TIDAK ADA") << endl;
    cout << "File gameover.wav : " << (fileAda(FILE_KALAH) ? "ada" : "TIDAK ADA") << endl;
    cout << endl << "1. Suara lompat (kicau)..." << endl;
    mainkanSuara(FILE_LOMPAT);
    jeda(900);
    cout << "2. Suara siap..." << endl;
    bunyiSiap();
    jeda(3000);
    cout << "3. Suara game over..." << endl;
    bunyiKalah();
    jeda(3000);
    cout << "Selesai. Jika ada yang tidak bunyi, cek volume laptop." << endl;
}

#ifndef _WIN32
termios terminalAsli;
bool    adaTerminalAsli = false;
#endif
bool terminalAktif = false;
bool sudahDaftar   = false;

void pulihkanTerminal() {
    if (!terminalAktif) return;
    terminalAktif = false;
    const char perintah[] = "\x1b[0m\x1b[?25h\x1b[2J\x1b[H";
#ifdef _WIN32
    fputs(perintah, stdout);
    fflush(stdout);
#else
    ssize_t r = write(STDOUT_FILENO, perintah, sizeof(perintah) - 1);
    (void)r;
    if (adaTerminalAsli) tcsetattr(STDIN_FILENO, TCSANOW, &terminalAsli);
#endif
}

void saatSinyal(int) {
    pulihkanTerminal();
    _Exit(1);
}

void aktifkanTerminal() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | 0x0004);
#else
    if (tcgetattr(STDIN_FILENO, &terminalAsli) == 0) {
        adaTerminalAsli = true;
        termios mentah = terminalAsli;
        mentah.c_lflag &= ~(ICANON | ECHO);
        mentah.c_cc[VMIN]  = 0;
        mentah.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &mentah);
    }
#endif
    terminalAktif = true;
    if (!sudahDaftar) {
        atexit(pulihkanTerminal);
        signal(SIGINT, saatSinyal);
        signal(SIGTERM, saatSinyal);
        sudahDaftar = true;
    }
    cout << "\x1b[?25l\x1b[2J" << flush;    
}

void prosesHuruf(int c) {
    switch (c) {
    case ' ': case 'w': case 'W': inLompat = true;  break;
    case 's': case 'S':           inTurun = true;   break;
    case 'r': case 'R':           inRestart = true; break;
    case 'q': case 'Q':           inKeluar = true;  break;
    case 10: case 13:             inEnter = true;   break;
    default: break;
    }
}

void bacaTombol() {
    inLompat = false; inTurun = false; inRestart = false; inKeluar = false; inEnter = false;
#ifdef _WIN32
    while (_kbhit()) {
        int c = _getch();
        if (c == 0 || c == 224) {              
            int d = _getch();
            if (d == 72) inLompat = true;
            if (d == 80) inTurun = true;
        } else {
            prosesHuruf(c);
        }
    }
#else
    unsigned char buf[64];
    ssize_t n;
    while ((n = read(STDIN_FILENO, buf, sizeof(buf))) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            if (buf[i] == 0x1b && i + 2 < n && (buf[i + 1] == '[' || buf[i + 1] == 'O')) {
                if (buf[i + 2] == 'A') inLompat = true;
                if (buf[i + 2] == 'B') inTurun = true;
                i += 2;
            } else {
                prosesHuruf(buf[i]);
            }
        }
    }
#endif
}

void urutkanSkor() {
    for (int i = 0; i < jumlahTop - 1; i++) {
        for (int j = 0; j < jumlahTop - i - 1; j++) {
            if (skorTop[j] < skorTop[j + 1]) {
                int temp = skorTop[j];
                skorTop[j] = skorTop[j + 1];
                skorTop[j + 1] = temp;

                string tempNama = namaTop[j];
                namaTop[j] = namaTop[j + 1];
                namaTop[j + 1] = tempNama;
            }
        }
    }
}


int cariNama(string target) {
    bool find = false;
    int posisi = -1;
    for (int i = 0; i < jumlahTop; i++) {
        if (namaTop[i] == target) {
            posisi = i;
            find = true;
            break;
        }
    }
    return find ? posisi : -1;
}

void simpanSkor() {
    ofstream berkas(FILE_SKOR);
    for (int i = 0; i < jumlahTop; i++) {
        berkas << namaTop[i] << " " << skorTop[i] << endl;
    }
}

void muatSkor() {
    ifstream berkas(FILE_SKOR);
    string nama;
    int nilai;
    jumlahTop = 0;
    while (jumlahTop < MAKS_TOP && berkas >> nama >> nilai) {
        namaTop[jumlahTop] = nama;
        skorTop[jumlahTop] = nilai;
        jumlahTop += 1;
    }
    urutkanSkor();
}

void tambahSkor(string nama, int nilai) {
    if (nilai <= 0) return;
    if (jumlahTop < MAKS_TOP) {
        namaTop[jumlahTop] = nama;
        skorTop[jumlahTop] = nilai;
        jumlahTop += 1;
    } else if (nilai > skorTop[jumlahTop - 1]) {
        namaTop[jumlahTop - 1] = nama;
        skorTop[jumlahTop - 1] = nilai;
    } else {
        return;
    }
    urutkanSkor();
    simpanSkor();
}


string julukan(int nilai) {
    if (nilai >= 20) {
        return "Legenda Langit";
    } else if (nilai >= 10) {
        return "Master Terbang";
    } else if (nilai >= 5) {
        return "Pilot Handal";
    } else if (nilai >= 1) {
        return "Burung Pemula";
    } else {
        return "Belum Terbang";
    }
}


double rataRata(long total, int jumlah) {
    return (jumlah > 0) ? (double)total / jumlah : 0;
}

double simpanganBaku(double rata) {
    double jumlahKuadrat = 0;
    for (int i = 0; i < jumlahTop; i++) {
        jumlahKuadrat += pow(skorTop[i] - rata, 2);
    }
    return sqrt(jumlahKuadrat / jumlahTop);
}


int acakCelah() {
    return 2 + rand() % (TINGGI - TINGGI_CELAH - 3);
}

int barisBurung() {
    return (int)round(burungY);
}

void resetGame() {
    burungY = TINGGI / 2.0f;
    burungV = 0;
    jumlahPipa = 1;
    pipaX[0] = LEBAR;
    pipaCelah[0] = acakCelah();
    pipaLewat[0] = false;
    skor = 0;
    rekorSebelum = highScore;
}

void mulaiHitungMundur() {
    resetGame();
    hitungMundur = HITUNG_MUNDUR;
    layar = LAYAR_HITUNG;
}

void updateBurung(bool lompat, bool turun) {
    if (lompat) {
        burungV = LONCAT;
    } else if (turun) {
        burungV = TURUN_CEPAT;
    } else {
        burungV += GRAVITASI;
        if (burungV > JATUH_MAKS) burungV = JATUH_MAKS;
    }
    burungY += burungV;
}


bool kenaPipa(int i) {
    int baris = barisBurung();
    if (BURUNG_X >= pipaX[i] && BURUNG_X < pipaX[i] + LEBAR_PIPA) {
        if (baris < pipaCelah[i] || baris >= pipaCelah[i] + TINGGI_CELAH) {
            return true;
        }
    }
    return false;
}

void langkahMain() {
    updateBurung(inLompat, inTurun);

    for (int i = 0; i < jumlahPipa; i++) {
        pipaX[i] -= 1;
    }

    
    if (jumlahPipa < MAKS_PIPA && pipaX[jumlahPipa - 1] <= LEBAR - JARAK_PIPA) {
        pipaX[jumlahPipa] = LEBAR;
        pipaCelah[jumlahPipa] = acakCelah();
        pipaLewat[jumlahPipa] = false;
        jumlahPipa += 1;
    }

   
    int i = 0;
    while (i < jumlahPipa) {
        if (pipaX[i] + LEBAR_PIPA < 0) {
            for (int j = i; j < jumlahPipa - 1; j++) {
                pipaX[j] = pipaX[j + 1];
                pipaCelah[j] = pipaCelah[j + 1];
                pipaLewat[j] = pipaLewat[j + 1];
            }
            jumlahPipa -= 1;
        } else {
            i += 1;
        }
    }

    
    for (int k = 0; k < jumlahPipa; k++) {
        if (pipaLewat[k]) continue;
        if (pipaX[k] + LEBAR_PIPA <= BURUNG_X) {
            pipaLewat[k] = true;
            skor += 1;
            if (skor > highScore) highScore = skor;
        }
    }

   
    int baris = barisBurung();
    bool mati = (baris < 0 || baris >= TINGGI);
    for (int k = 0; k < jumlahPipa; k++) {
        if (kenaPipa(k)) {
            mati = true;
            break;
        }
    }
    if (mati) layar = LAYAR_KALAH;
}


void perbaruiLayar() {
    switch (layar) {
    case LAYAR_AWAL:
        if (inLompat) mulaiHitungMundur();
        break;
    case LAYAR_HITUNG:
        hitungMundur -= 1;
        if (hitungMundur <= 0) layar = LAYAR_MAIN;
        break;
    case LAYAR_MAIN:
        langkahMain();
        break;
    case LAYAR_KALAH:
        if (inRestart) mulaiHitungMundur();
        break;
    }
}


void tulisTengah(int baris, string teks, char warna) {
    if (baris < 0 || baris >= TINGGI) return;
    int panjang = teks.length();
    int mulai = (LEBAR - panjang) / 2;
    if (mulai < 0) mulai = 0;
    for (int c = mulai - 2; c < mulai + panjang + 2; c++) {
        if (c < 0 || c >= LEBAR) continue;
        gambar[baris][c] = ' ';
        gaya[baris][c] = '.';
    }
    for (int i = 0; i < panjang && mulai + i < LEBAR; i++) {
        gambar[baris][mulai + i] = teks[i];
        gaya[baris][mulai + i] = warna;
    }
}

const char* kodeWarna(char kode) {
    switch (kode) {
    case 'p': return "\x1b[32m";     
    case 'b': return "\x1b[1;33m";   
    case 'x': return "\x1b[1;31m";    
    case 'g': return "\x1b[1;32m";   
    case 'y': return "\x1b[1;33m";    
    case 'r': return "\x1b[1;31m";    
    case 'w': return "\x1b[1;37m";    
    default:  return "\x1b[0m";
    }
}

void gambarLayar() {
    for (int r = 0; r < TINGGI; r++) {
        for (int c = 0; c < LEBAR; c++) {
            gambar[r][c] = ' ';
            gaya[r][c] = '.';
        }
    }

    
    for (int i = 0; i < jumlahPipa; i++) {
        for (int c = 0; c < LEBAR_PIPA; c++) {
            int kolom = pipaX[i] + c;
            if (kolom < 0 || kolom >= LEBAR) continue;
            for (int r = 0; r < TINGGI; r++) {
                if (r < pipaCelah[i] || r >= pipaCelah[i] + TINGGI_CELAH) {
                    gambar[r][kolom] = '#';
                    gaya[r][kolom] = 'p';
                }
            }
        }
    }

    
    int baris = barisBurung();
    if (baris >= 0 && baris < TINGGI) {
        bool mati = (layar == LAYAR_KALAH);
        gambar[baris][BURUNG_X] = mati ? sprite[1] : sprite[0];
        gaya[baris][BURUNG_X]   = mati ? 'x' : 'b';
    }

    
    string status;
    switch (layar) {
    case LAYAR_AWAL:
        tulisTengah(3, "S T A R T   G A M E", 'g');
        tulisTengah(5, "Tekan SPASI atau PANAH ATAS", 'w');
        tulisTengah(6, "untuk memulai", 'w');
        status = "  Siap? Tekan SPASI / PANAH ATAS   (Q = menu)";
        break;
    case LAYAR_HITUNG: {
        int detik = (hitungMundur * TICK_MS + 999) / 1000;
        tulisTengah(3, "B E R S I A P !", 'g');
        tulisTengah(5, "- " + to_string(detik) + " -", 'y');
        status = "  Game dimulai dalam " + to_string(detik) + " detik...   (Q = menu)";
        break;
    }
    case LAYAR_MAIN:
        status = "  Atas/Spasi = lompat | Bawah = turun cepat | Q = menu";
        break;
    case LAYAR_KALAH:
        tulisTengah(3, "G A M E   O V E R", 'r');
        tulisTengah(5, "Skor: " + to_string(skor), 'w');
        tulisTengah(6, "High Score: " + to_string(highScore), 'y');
        tulisTengah(7, "Julukan: " + julukan(skor), 'g');
        if (skor > rekorSebelum) tulisTengah(8, "** REKOR BARU! **", 'y');
        tulisTengah(10, "R = main lagi   Q = menu", 'w');
        status = "  GAME OVER! Skor akhir: " + to_string(skor) + "  - Tekan R untuk restart, Q ke menu";
        break;
    }

    
    string out = "\x1b[H";
    out += "  FLAPPY BIRD   Skor: " + to_string(skor) + "   High Score: " + to_string(highScore) + "\x1b[K\n";
    out += "+" + string(LEBAR, '-') + "+\x1b[K\n";
    for (int r = 0; r < TINGGI; r++) {
        out += '|';
        char sekarang = '.';
        for (int c = 0; c < LEBAR; c++) {
            if (gaya[r][c] != sekarang) {
                sekarang = gaya[r][c];
                out += kodeWarna(sekarang);
            }
            out += gambar[r][c];
        }
        if (sekarang != '.') out += "\x1b[0m";
        out += "|\x1b[K\n";
    }
    out += "+" + string(LEBAR, '=') + "+\x1b[K\n";
    out += status + "\x1b[K\n";
    cout << out << flush;
}


void animasiLoading() {
    string pesan[3] = {"Menyiapkan suara...", "Membaca skor.txt...", "Menyiapkan game..."};
    const int PANJANG_BAR = 20;
    cout << "\x1b[2J";
    for (int tahap = 0; tahap < 3; tahap++) {
        switch (tahap) {
        case 0: buatSemuaSuara(); break;
        case 1: muatSkor(); break;
        case 2: srand((unsigned)time(NULL)); break;
        }
        for (int f = 0; f <= PANJANG_BAR; f++) {
            string bar = "[" + string(f, '>') + string(PANJANG_BAR - f, ' ') + "]";
            int persen = (tahap * PANJANG_BAR + f) * 100 / (3 * PANJANG_BAR);
            cout << "\x1b[3;5H\x1b[1;36mLOADING...\x1b[0m"
                 << "\x1b[4;5H\x1b[1;32m" << bar << "\x1b[0m " << persen << "%\x1b[K"
                 << "\x1b[6;5H" << pesan[tahap] << "\x1b[K" << flush;
            jeda(25);
        }
    }
}


int menuInteraktif(string judul, string opsi[], int jumlahOpsi) {
    int dipilih = 0;
    bool selesai = false;
    while (!selesai) {
        string out = "\x1b[H";
        out += "\x1b[1;36m=== " + judul + " ===\x1b[0m\x1b[K\n\x1b[K\n";
        for (int i = 0; i < jumlahOpsi; i++) {
            if (i == dipilih) {
                out += "\x1b[7m  > " + opsi[i] + "  \x1b[0m\x1b[K\n";   
            } else {
                out += "    " + opsi[i] + "\x1b[K\n";
            }
        }
        out += "\x1b[K\n  Panah Atas/Bawah = pilih | Enter = OK\x1b[K\n\x1b[J";
        cout << out << flush;

        jeda(60);
        bacaTombol();
        if (inLompat) dipilih = (dipilih <= 0) ? jumlahOpsi - 1 : dipilih - 1;
        if (inTurun)  dipilih = (dipilih >= jumlahOpsi - 1) ? 0 : dipilih + 1;
        if (inEnter)  selesai = true;
    }
    return dipilih;
}

void tungguEnter() {
    cout << "\nTekan Enter untuk kembali...";
    string sisa;
    getline(cin, sisa);
}

void tampilPapanSkor() {
    cout << "=== PAPAN SKOR TOP " << MAKS_TOP << " ===" << endl;
    if (jumlahTop == 0) cout << "(belum ada data)" << endl;
    for (int i = 0; i < jumlahTop; i++) {
        cout << i + 1 << ". " << namaTop[i] << " - " << skorTop[i]
             << " (" << julukan(skorTop[i]) << ")" << endl;
    }
}

void tampilCariPemain() {
    cout << "=== CARI PEMAIN (Sequential Search) ===" << endl;
    cout << "Nama yang dicari : ";
    string cari;
    getline(cin, cari);
    int posisi = cariNama(cari);
    if (posisi >= 0) {
        cout << cari << " ditemukan di peringkat " << posisi + 1
             << " dengan skor " << skorTop[posisi] << endl;
    } else {
        cout << cari << " tidak ditemukan di papan skor." << endl;
    }
}

void tampilStatistik() {
    cout << "=== STATISTIK SKOR ===" << endl;
    if (jumlahTop == 0) {
        cout << "(belum ada data)" << endl;
        return;
    }
    long total = 0;
    int tertinggi = skorTop[0];
    int terendah  = skorTop[0];
    for (int i = 0; i < jumlahTop; i++) {
        total += skorTop[i];
        if (skorTop[i] > tertinggi) tertinggi = skorTop[i];
        if (skorTop[i] < terendah)  terendah = skorTop[i];
    }
    double rata = rataRata(total, jumlahTop);
    cout << "Jumlah data   : " << jumlahTop << endl;
    cout << "Total skor    : " << total << endl;
    cout << "Rata-rata     : " << rata << endl;
    cout << "Simpangan baku: " << simpanganBaku(rata) << endl;
    cout << "Tertinggi     : " << tertinggi << endl;
    cout << "Terendah      : " << terendah << endl;
}

void tampilRiwayat() {
    cout << "=== RIWAYAT SKOR SESI INI ===" << endl;
    if (jumlahRiwayat == 0) cout << "(belum bermain)" << endl;
    for (int i = 0; i < jumlahRiwayat; i++) {
        cout << "Main ke-" << i + 1 << " : " << riwayat[i] << endl;
    }
}


bool menuAkhir() {
    string opsi[] = {"Main lagi", "Papan skor Top 5", "Cari pemain", "Statistik skor",
                     "Riwayat sesi ini", "Tes suara", "Keluar"};
    int jumlahOpsi = sizeof(opsi) / sizeof(opsi[0]);
    bool selesai = false;
    bool lagi = false;

    cout << "\x1b[2J";
    while (!selesai) {
        int pilihan = menuInteraktif("MENU", opsi, jumlahOpsi);
        switch (pilihan) {
        case 0:
            lagi = true;
            selesai = true;
            break;
        case 1:
            pulihkanTerminal();
            tampilPapanSkor();
            tungguEnter();
            aktifkanTerminal();
            break;
        case 2:
            pulihkanTerminal();
            tampilCariPemain();
            tungguEnter();
            aktifkanTerminal();
            break;
        case 3:
            pulihkanTerminal();
            tampilStatistik();
            tungguEnter();
            aktifkanTerminal();
            break;
        case 4:
            pulihkanTerminal();
            tampilRiwayat();
            tungguEnter();
            aktifkanTerminal();
            break;
        case 5:
            pulihkanTerminal();
            tesSuara();
            tungguEnter();
            aktifkanTerminal();
            break;
        case 6:
            selesai = true;
            break;
        }
    }
    return lagi;
}

void jalankanGame() {
    layar = LAYAR_AWAL;
    highScore = (jumlahTop > 0) ? skorTop[0] : 0;
    resetGame();
    bool tersimpan = false;
    bool keluar = false;
    gambarLayar();

    while (!keluar) {
        bacaTombol();
        if (inKeluar) break;

        int layarSebelum = layar;
        perbaruiLayar();

        if (layar == LAYAR_KALAH && !tersimpan) {
            bunyiKalah();
            tambahSkor(namaPemain, skor);
            if (jumlahRiwayat < MAKS_RIWAYAT) {
                riwayat[jumlahRiwayat] = skor;
                jumlahRiwayat += 1;
            }
            tersimpan = true;
        } else if (layar != LAYAR_KALAH) {
            tersimpan = false;
            if (layarSebelum != LAYAR_HITUNG && layar == LAYAR_HITUNG) {
                bunyiSiap();
            } else if ((inLompat || inTurun) && (layarSebelum == LAYAR_AWAL || layarSebelum == LAYAR_MAIN)) {
                mainkanSuara(FILE_LOMPAT);
            }
        }

        gambarLayar();
        jeda(TICK_MS);
    }
}

int main() {
    
    do {
        cout << "Masukkan nama pemain: ";
        if (!getline(cin, namaPemain)) namaPemain = "Pemain";
        if (namaPemain.empty()) cout << "Nama tidak boleh kosong." << endl;
    } while (namaPemain.empty());

    for (int i = 0; i < (int)namaPemain.length(); i++) {
        if (namaPemain[i] == ' ') namaPemain[i] = '_';
    }

    aktifkanTerminal();
    animasiLoading();

    bool mainLagi = true;
    while (mainLagi) {
        jalankanGame();
        mainLagi = menuAkhir();
    }

    pulihkanTerminal();
    cout << "Terima kasih sudah bermain, " << namaPemain << "!" << endl;
    return 0;
}