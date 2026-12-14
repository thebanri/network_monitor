#include "packet.h"
#include "utils.h"
#include <arpa/inet.h>
#include <locale.h>
#include <ncurses.h>
#include <net/if.h>
#include <netinet/if_ether.h>
#include <netpacket/packet.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define MAX_KAYIT 1000
#define BIT_SAYISI (sizeof(struct data_frame) * 8) // 176

enum { BEYAZ = 1, YESIL, KIRMIZI, SARI, MAVI };

// Listedeki bir satır = yakalanan bir paket
// BUL: paket kaydi - listedeki her satir icin sakladigim bilgiler
struct kayit {
  int no;
  double zaman;    // ilk paketten beri geçen saniye
  int boy;         // paketin toplam boyu
  uint8_t ham[64]; // paketin ilk 64 baytı, başlıklar burada
  int sinyal;      // 1: içinde çerçeve var (5001 ve 5002)
  struct data_frame f;
  uint8_t bits[176];
  uint8_t temiz[176]; // gönderilen bitler, bozulanı bulmak için
  int bit_hata;
  int renk;
  char durum[64];
};

struct kayit kayitlar[MAX_KAYIT];
int adet = 0, toplam = 0;

int kod = 0; // 0 NRZ-L, 1 NRZI, 2 Manchester
const char *kod_adi[3] = {"NRZ-L", "NRZI", "Manchester"};

// İstatistik
// BUL: sayaclar - istatistik satirindaki sayilar
int gonderim, tekrar, bozuk, kayip;
long bit_toplam, bit_bozuk, faydali;
double ilk_zaman, son_zaman;

// Son gönderilen çerçeve
struct data_frame son_f;
uint8_t son_bits[176];
int ack_bekliyor;

// BUL: sifirlama - r tusu bunu cagirir
void sifirla(void) {
  adet = toplam = gonderim = tekrar = bozuk = kayip = ack_bekliyor = 0;
  bit_toplam = bit_bozuk = faydali = 0;
  ilk_zaman = son_zaman = 0;
  memset(&son_f, 0, sizeof(son_f));
}

// 5001: sender'ın yolladığı temiz sinyal
void gonderilen(struct kayit *k) {
  gonderim++;
  if (crc32((uint8_t *)&k->f, 18) != k->f.crc) {
    k->renk = KIRMIZI;
    snprintf(k->durum, sizeof(k->durum), "COZULEMEDI, kod farkli (k'ye bas)");
  } else if (ack_bekliyor && memcmp(&k->f, &son_f, sizeof(son_f)) == 0) {
    // BUL: tekrar - ayni cerceve ACK gelmeden yine geldiyse tekrardir
    tekrar++;
    k->renk = SARI;
    snprintf(k->durum, sizeof(k->durum), "TEKRAR   %.15s", k->f.payload);
  } else {
    // BUL: kayip - yeni pakete gecildi ama oncekinin ACK'i hic gelmedi
    if (ack_bekliyor)
      kayip++; // öncekinin ACK'i hiç gelmedi, sender vazgeçti
    k->renk = BEYAZ;
    snprintf(k->durum, sizeof(k->durum), "YENI     %.15s", k->f.payload);
  }
  son_f = k->f;
  memcpy(son_bits, k->bits, sizeof(son_bits));
  ack_bekliyor = 1;
}

// 5002: kanaldan çıkan gürültülü sinyal
void gurultulu(struct kayit *k) {
  // BUL: bozuk bitler - temiz sinyalin bitleriyle gurultulununkini
  // karsilastirip sayar
  for (size_t i = 0; i < BIT_SAYISI; i++) {
    if (k->bits[i] != son_bits[i])
      k->bit_hata++;
  }
  bit_toplam += BIT_SAYISI;
  bit_bozuk += k->bit_hata;

  // BUL: crc kontrol - tutarsa SAGLAM, tutmazsa BOZUK
  if (crc32((uint8_t *)&k->f, 18) == k->f.crc) {
    k->renk = YESIL;
    snprintf(k->durum, sizeof(k->durum), "SAGLAM   %.15s", k->f.payload);
  } else {
    bozuk++;
    k->renk = KIRMIZI;
    snprintf(k->durum, sizeof(k->durum), "BOZUK    %d bit hatali", k->bit_hata);
  }
}

// Yakalanan ham baytları çözüp listeye ekler
void paket_isle(uint8_t *buf, ssize_t n, int lo) {
  // BUL: ethernet - ilk 14 bayt, 0x0800 ise icinde IPv4 var
  struct eth_hdr *eth = (struct eth_hdr *)buf;
  if (n < 42 || ntohs(eth->ethertype) != 0x0800) // 0x0800 = IPv4
    return;

  // BUL: ip basligi - ethernet'ten sonra baslar
  struct ipv4_hdr *ip = (struct ipv4_hdr *)(buf + 14); // Ethernet'i atla
  int ip_len = (ip->ver_ihl & 0x0F) * 4;
  // BUL: udp tcp - 17 UDP, 6 TCP
  if (ip->protocol != 17 || ip_len < 20 || n < 14 + ip_len + 8) // 17 = UDP
    return;

  // BUL: port - UDP basliginin icinden okunur
  struct udp_hdr *udp = (struct udp_hdr *)(buf + 14 + ip_len);
  uint8_t *veri = buf + 14 + ip_len + 8;
  ssize_t veri_len = n - (14 + ip_len + 8);
  int port = ntohs(udp->dst_port);

  // BUL: port filtresi - lo'da sadece 5001, 5002, 5003
  if (lo && (port < 5001 || port > 5003)) // lo'da sadece bizim programlar
    return;

  if (adet == MAX_KAYIT) { // liste dolduysa en eskiyi at
    memmove(kayitlar, kayitlar + 1, sizeof(kayitlar[0]) * (MAX_KAYIT - 1));
    adet--;
  }
  struct kayit *k = &kayitlar[adet++];
  memset(k, 0, sizeof(*k));

  struct timeval tv;
  gettimeofday(&tv, NULL);
  double simdi = tv.tv_sec + tv.tv_usec / 1000000.0;
  if (toplam == 0)
    ilk_zaman = simdi;
  son_zaman = simdi;

  k->no = ++toplam;
  k->zaman = simdi - ilk_zaman;
  k->boy = (int)n;
  k->renk = BEYAZ;
  memcpy(k->ham, buf, n < 64 ? (size_t)n : 64);

  // BUL: sinyal cozme - ornekler -> bitler -> cerceve, reciever ile ayni
  double samples[BIT_SAYISI * 2];
  if (lo && veri_len == sizeof(samples)) { // sinyal taşıyor: reciever gibi çöz
    memcpy(samples, veri, sizeof(samples));
    coz(kod, samples, BIT_SAYISI * 2, k->bits);
    bits_to_bytes(k->bits, sizeof(k->f), (uint8_t *)&k->f);
    k->sinyal = 1;
    if (port == 5001)
      gonderilen(k);
    else
      gurultulu(k);
    memcpy(k->temiz, son_bits, sizeof(son_bits));
  } else if (lo && port == 5003 && veri_len == 1) {
    // BUL: ack - 5003'e gelen 1 bayt, icinde seq var
    k->renk = MAVI;
    snprintf(k->durum, sizeof(k->durum), "ACK      seq=%d", veri[0]);
    if (ack_bekliyor && veri[0] == son_f.seq) {
      faydali += son_f.len * 8;
      ack_bekliyor = 0;
    }
  } else {
    snprintf(k->durum, sizeof(k->durum), "UDP      %zd bayt veri", veri_len);
  }
}

// BUL: program isimleri - hangi port hangi program
const char *isim(int port) {
  if (port == 5001)
    return "channel";
  if (port == 5002)
    return "reciever";
  if (port == 5003)
    return "sender";
  return "";
}

void baslik(int y, const char *yazi) {
  attron(A_DIM);
  mvhline(y, 0, ACS_HLINE, COLS);
  attroff(A_DIM);
  attron(A_BOLD);
  mvprintw(y, 2, " %s ", yazi);
  attroff(A_BOLD);
}

void detay_ciz(int y, struct kayit *k) {
  struct eth_hdr *eth = (struct eth_hdr *)k->ham;
  struct ipv4_hdr *ip = (struct ipv4_hdr *)(k->ham + 14);
  int ip_len = (ip->ver_ihl & 0x0F) * 4;
  struct udp_hdr *udp = (struct udp_hdr *)(k->ham + 14 + ip_len);
  char src[INET_ADDRSTRLEN], dst[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &ip->src_ip, src, sizeof(src));
  inet_ntop(AF_INET, &ip->dst_ip, dst, sizeof(dst));

  baslik(y, "Detay");
  uint8_t *s = eth->src_mac, *d = eth->dst_mac;
  mvprintw(y + 1, 1,
           "Ethernet  %02x:%02x:%02x:%02x:%02x:%02x -> "
           "%02x:%02x:%02x:%02x:%02x:%02x",
           s[0], s[1], s[2], s[3], s[4], s[5], d[0], d[1], d[2], d[3], d[4],
           d[5]);
  mvprintw(y + 2, 1, "IPv4      %s -> %s  TTL %d  checksum 0x%04x ", src, dst,
           ip->ttl, ntohs(ip->checksum));
  // BUL: checksum - IP basligini yeniden toplar, 0 cikarsa DOGRU
  int dogru = internet_checksum((uint8_t *)ip, ip_len) == 0;
  attron(COLOR_PAIR(dogru ? YESIL : KIRMIZI) | A_BOLD);
  printw("%s", dogru ? "DOGRU" : "HATALI");
  attroff(COLOR_PAIR(dogru ? YESIL : KIRMIZI) | A_BOLD);
  mvprintw(y + 3, 1, "UDP       %d -> %d  uzunluk %d", ntohs(udp->src_port),
           ntohs(udp->dst_port), ntohs(udp->length));
  if (k->sinyal) {
    // BUL: crc goster - gelen ve hesaplanan CRC yan yana
    uint32_t crc = crc32((uint8_t *)&k->f, 18);
    dogru = crc == k->f.crc;
    mvprintw(y + 4, 1,
             "Cerceve   seq %d  len %d  crc gelen %08x hesaplanan "
             "%08x ",
             k->f.seq, k->f.len, k->f.crc, crc);
    attron(COLOR_PAIR(dogru ? YESIL : KIRMIZI) | A_BOLD);
    printw("%s", dogru ? "DOGRU" : "HATALI");
    attroff(COLOR_PAIR(dogru ? YESIL : KIRMIZI) | A_BOLD);
  }

  // BUL: hex - paketin ilk 48 bayti
  baslik(y + 5, "Hex (ilk 48 bayt)");
  for (int i = 0; i < 48 && i < k->boy; i++) {
    if (i % 16 == 0)
      mvprintw(y + 6 + i / 16, 1, "%04x  ", i);
    printw("%02x ", k->ham[i]);
  }

  // BUL: bozuk bitler ekran - bozulan biti kirmizi yazar
  baslik(y + 9, "Bitler (kirmizi = bozulan)");
  for (int i = 0; k->sinyal && i < (int)BIT_SAYISI; i++) {
    int hata = k->bits[i] != k->temiz[i];
    if (i % 64 == 0)
      move(y + 10 + i / 64, 1);
    if (hata)
      attron(COLOR_PAIR(KIRMIZI) | A_REVERSE | A_BOLD);
    printw("%d", k->bits[i]);
    if (hata)
      attroff(COLOR_PAIR(KIRMIZI) | A_REVERSE | A_BOLD);
    if (i % 8 == 7)
      printw(" ");
  }
}

void ekran_ciz(const char *kart, int secili) {
  erase();
  if (LINES < 24 || COLS < 80) {
    mvprintw(0, 0, "Pencereyi buyut (en az 80x24)");
    refresh();
    return;
  }

  attron(A_REVERSE | A_BOLD);
  mvhline(0, 0, ' ', COLS);
  mvprintw(0, 1, "Networking Monitor   kart: %s   kod: %s", kart, kod_adi[kod]);
  attroff(A_REVERSE | A_BOLD);

  attron(A_BOLD);
  mvprintw(1, 1, "No");
  mvprintw(1, 7, "Zaman");
  mvprintw(1, 17, "Kimden -> Kime");
  mvprintw(1, 42, "Boy");
  mvprintw(1, 49, "Durum");
  attroff(A_BOLD);

  // BUL: paket listesi - ustteki satirlar
  int satir = LINES - 18; // alttaki paneller 16 satır, üst 2 satır
  int bas = secili - satir + 1 > 0 ? secili - satir + 1 : 0;
  for (int i = 0; i < satir && bas + i < adet; i++) {
    struct kayit *k = &kayitlar[bas + i];
    struct ipv4_hdr *ip = (struct ipv4_hdr *)(k->ham + 14);
    struct udp_hdr *udp =
        (struct udp_hdr *)(k->ham + 14 + (ip->ver_ihl & 0x0F) * 4);
    int src = ntohs(udp->src_port), dst = ntohs(udp->dst_port);
    int stil = COLOR_PAIR(k->renk) | (bas + i == secili ? A_REVERSE : 0);

    attron(stil);
    mvhline(2 + i, 0, ' ', COLS);
    mvprintw(2 + i, 1, "%d", k->no);
    mvprintw(2 + i, 7, "%.3f", k->zaman);
    // paketi yollayan, kendi dinlediği portu kaynak olarak kullanıyor
    if (isim(src)[0] && isim(dst)[0])
      mvprintw(2 + i, 17, "%s -> %s", isim(src), isim(dst));
    else
      mvprintw(2 + i, 17, "%d -> %d", src, dst);
    mvprintw(2 + i, 42, "%d", k->boy);
    mvprintw(2 + i, 49, "%s", k->durum);
    attroff(stil);
  }

  int y = LINES - 16;
  if (adet > 0)
    detay_ciz(y, &kayitlar[secili]);
  else
    mvprintw(4, 3, "Paket bekleniyor...");

  // BUL: istatistik ber fer net verim - en alttaki satir
  double sure = son_zaman - ilk_zaman;
  baslik(LINES - 3, "Istatistik");
  mvprintw(LINES - 2, 1,
           "gonderim %d  tekrar %d  bozuk %d  kayip %d  BER %.4f  FER %.3f  "
           "net %.0f bit/s",
           gonderim, tekrar, bozuk, kayip,
           bit_toplam ? (double)bit_bozuk / bit_toplam : 0.0,
           gonderim ? (double)bozuk / gonderim : 0.0,
           sure > 0 ? faydali / sure : 0.0);
  attron(A_DIM);
  mvprintw(LINES - 1, 1,
           "yukari/asagi: sec   end: sona git   k: kod degistir   r: sifirla   "
           "q: cik");
  attroff(A_DIM);
  refresh();
}

int main(int argc, char *argv[]) {
  if (argc > 1)
    kod = atoi(argv[1]);
  if (kod < 0 || kod > 2) {
    fprintf(stderr, "Kullanim: sudo ./monitor [0|1|2] [ag karti]\n");
    return 1;
  }
  const char *kart = (argc > 2) ? argv[2] : "lo";
  int lo = strcmp(kart, "lo") == 0;

  // BUL: ham soket - karttan gecen butun paketleri alir
  int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL)); // giden ve gelen
  if (fd < 0) {
    perror("socket (sudo ile calistir)");
    return 1;
  }

  struct sockaddr_ll ll = {0};
  ll.sll_family = AF_PACKET;
  ll.sll_protocol = htons(ETH_P_ALL);
  // BUL: ag karti - varsayilan lo, ikinci parametreyle degisir
  ll.sll_ifindex = if_nametoindex(kart);
  if (ll.sll_ifindex == 0) {
    perror(kart);
    close(fd);
    return 1;
  }
  if (bind(fd, (struct sockaddr *)&ll, sizeof(ll)) < 0) {
    perror("bind");
    close(fd);
    return 1;
  }
  // BUL: tampon - paketler hizli gelince kaybolmasin
  int tampon = 4 * 1024 * 1024; // paketler hızlı gelirse çekirdek düşürmesin
  setsockopt(fd, SOL_SOCKET, SO_RCVBUF, &tampon, sizeof(tampon));

  setlocale(LC_CTYPE, "");
  initscr();
  noecho();
  curs_set(0);
  keypad(stdscr, TRUE);
  timeout(50); // getch en fazla 50 ms beklesin
  start_color();
  use_default_colors();
  // BUL: renkler - durum renkleri
  init_pair(BEYAZ, -1, -1);
  init_pair(YESIL, COLOR_GREEN, -1);
  init_pair(KIRMIZI, COLOR_RED, -1);
  init_pair(SARI, COLOR_YELLOW, -1);
  init_pair(MAVI, COLOR_CYAN, -1);

  static uint8_t buf[65536];
  int secili = 0, takip = 1, tus = 0;

  // BUL: ana dongu - paketleri al, ekrani ciz, tusa bak
  while (tus != 'q') {
    // 1) bekleyen bütün paketleri al
    while (1) {
      struct sockaddr_ll kimden;
      socklen_t len = sizeof(kimden);
      ssize_t n = recvfrom(fd, buf, sizeof(buf), MSG_DONTWAIT,
                           (struct sockaddr *)&kimden, &len);
      if (n < 0)
        break; // bekleyen paket kalmadı
      // BUL: cift paket - lo'da her paket iki kez gorunur, gideni atla
      if (lo && kimden.sll_pkttype == PACKET_OUTGOING)
        continue; // lo'da her paket iki kez görünür: giderken ve gelirken
      paket_isle(buf, n, lo);
    }

    // 2) ekranı çiz
    if (takip || secili >= adet)
      secili = adet > 0 ? adet - 1 : 0;
    ekran_ciz(kart, secili);

    // 3) tuşa bak
    // BUL: tuslar - yukari, asagi, end, r, k, q
    tus = getch();
    if (tus == KEY_UP && secili > 0) {
      secili--;
      takip = 0;
    } else if (tus == KEY_DOWN && secili < adet - 1) {
      secili++;
    } else if (tus == KEY_END) {
      takip = 1;
    } else if (tus == 'r') {
      sifirla();
      takip = 1;
    } else if (tus == 'k') {
      kod = (kod + 1) % 3;
      sifirla();
      takip = 1;
    }
  }

  endwin();
  close(fd);
  return 0;
}
