# Çift Clicker

Windows için hızlı ve hafif bir auto clicker. İstediğin kadar yer seçersin, program sırayla tıklar. İstersen 1. yere sen tıklarsın, gerisine o devam eder.

![Çift Clicker ekranı](ekran.png)

## Neler yapıyor?

- **Üç çalışma şekli:** farenin olduğu yere tıklama, seçtiğin yerlere sırayla tıklama, sen 1'e tıklayınca 2, 3, 4... diye devam etme.
- **Her yere ayrı ayar:** bekleme süresi, fare tuşu, tek ya da çift tıklama.
- **Sıra değiştirme:** ▲ ▼ ile. Yerin ayarı da onunla taşınır.
- **Profiller:** ayrı listeler kaydedip aralarında geçiş yapma.
- **Oyun modu:** tuşu kısa süre basılı tutar, çok kısa tıklamaları kaçıran oyunlar için.
- **5 dil:** Türkçe, İngilizce, Almanca, İspanyolca, Fransızca.
- Tek exe, kurulum yok. Yaklaşık 2 MB bellek kullanır.

## Kullanım

1. **Yer ekle**'ye bas, ekranda istediğin noktaya tıkla. Kaç yer istiyorsan tekrarla.
2. **Başlat**'a ya da kısayola bas (ilk açılışta Alt+D). Durdurmak için aynı kısayola yine bas.

Ayarlar exe'nin yanındaki `.ini` dosyasında durur.

## Oyunlar

Oyun tıklamaları görmüyorsa **Oyun modu**'nu aç. Tuş durumuna her karede bir bakan bir test penceresinde, gönderilen 30 tıklamadan görülenler:

| Oyunun hızı | Kapalı | 30 ms | 50 ms |
|---|---|---|---|
| 30 kare/sn | 1 | 29 | 30 |
| 60 kare/sn | 4 | 30 | 30 |
| 144 kare/sn | 10 | 30 | 30 |

Oyun modu tıklamayı yavaşlatır: 30 ms ile saniyede en fazla 16 civarı.

## Bilinen sınırlar

- Yönetici olarak çalışan pencerelere tıklayamaz. Windows engeller, program da bunu fark etmez.
- Gerçek bir oyunda ve ölçeği farklı ikinci bir ekranda henüz denenmedi.
- Bazı online oyunlar auto clicker kullananları banlar. Önce oyunun kurallarına bak.

## Derleme

Visual Studio 2022 Community ve "C++ ile masaüstü geliştirme" paketi gerekir.

```
derle.bat
```

Visual Studio başka yerdeyse `derle.bat` içindeki `vcvars64.bat` yolunu değiştir.

| Dosya | İçerik |
|---|---|
| `clicker.c` | Programın tamamı |
| `diller.h` | Çeviriler ve yeni dil ekleme notu |
| `clicker.rc`, `clicker.ico` | Simge |

## Lisans

[MIT](LICENSE)
