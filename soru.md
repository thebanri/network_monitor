1. Soket mimarisi: "Gönderici–Kanal–Alıcı için standart Linux UDP soketleri (AF_INET, SOCK_DGRAM), izleyici içinse libpcap olmadan AF_PACKET ham soketi kullanıyorum. Bu ayrım istediğiniz
   gibi mi?"
2. SNR aralığı ve test boyutu: "AWGN kanalda BER–SNR grafiği için hangi SNR aralığını (ör. -2 dB – 10 dB arası, 2 dB adım) ve kaç paket/bit üzerinden ölçüm almamı önerirsiniz?"
3. Stop-and-Wait hata tespiti: "Dur-bekle (Stop-and-Wait) yeniden gönderiminde bozuk çerçeveyi yakalamak için CRC-32 mi yoksa RFC 1071 checksum mı kullanmamı istersiniz, yoksa ikisini
   karşılaştırmalı raporlamam mı daha iyi olur?"
4. Grafik çizimi: "C kodum BER, FER ve net verim (goodput) sonuçlarını CSV'ye yazsa, BER–SNR grafiğini gnuplot veya Python (matplotlib) ile çizdirip rapora koymam uygun olur mu?"
5. İzleyici (monitor) çıktısı: "AF_PACKET ham soketli izleyicimin terminal çıktısında Ethernet/IPv4/UDP başlık alanları ve checksum doğrulaması dışında özellikle görmek istediğiniz bir
   bilgi var mı?"
