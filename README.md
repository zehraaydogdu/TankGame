# TankGame

![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML%202.5.1-8CC445?logo=sfml&logoColor=white)

Seni takip eden düşman tanklarına karşı oynanan 2D oyun. C++ ve SFML ile, nesne yönelimli programlamayı öğrenirken yazıldı.

![Oynanış görüntüsü](gorseller/oynanis.gif)

## Nasıl oynanır?

| Tuş | Ne yapar |
|---|---|
| `W` `A` `S` `D` | Tankı hareket ettirir |
| Fare | Nişan alır |
| Sol tık | Ateş eder |
| Sayı takımı `1` `2` `3` | Silah değiştirir |

Bulutları topladıkça yeni silahlar açılır; hepsi açıldıysa bulut can verir. Vurulan her düşman 10 puan.

## Silahlar

| Silah | Hasar | Bekleme | Özelliği |
|---|---|---|---|
| Top | 38 | 0,65 sn | Yavaş ama güçlü |
| Hızlı silah | 8 | 0,11 sn | Seri ateş |
| Pompalı | 7 × 11 | 0,95 sn | 7 mermiyi yelpaze gibi saçar |

## Sınıf yapısı

```mermaid
classDiagram
    Entity <|-- MovingEntity
    Entity <|-- PowerUp
    Entity <|-- Explosion
    MovingEntity <|-- Tank
    MovingEntity <|-- Projectile
    Tank <|-- PlayerTank
    Tank <|-- EnemyTank
    Weapon <|-- CannonWeapon
    Weapon <|-- RapidWeapon
    Weapon <|-- ShotgunWeapon
    PlayerTank o-- Weapon
```

- **Kalıtım:** Oyuncu ve düşman tankı gövde, namlu ve can kodunu `Tank` sınıfından alır.
- **Polimorfizm:** Oyun hangi silahın seçili olduğunu bilmeden `shoot()` çağırır, her silah kendi bildiği gibi ateş eder.

## Çalıştırmak için

1. Depoyu indir ve `TankGame.slnx` dosyasını Visual Studio 2026 ile aç.
2. SFML, NuGet ile geliyor. İnmezse çözüme sağ tıkla, **Restore NuGet Packages** de.
3. Üstten **x64** seç ve `Ctrl + F5` ile çalıştır.

Kod: [MIT](LICENSE.txt).
