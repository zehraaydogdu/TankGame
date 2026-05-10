#include <SFML/Graphics.hpp>
#include <cmath>
#include <vector> //Liste sayilar degisiyor diye
#include <string>
#include <algorithm> //Ölü nesneleri silmek için
#include <cstdlib> //Rastgelelik
#include <ctime> //Rastgelelik
#include <memory> //Silahları pointer ile tutmak için, polimorfizmde lazım

float length(sf::Vector2f v) //Bir vektör uzunluğunu hesaplayan fonksiyon
{
    return std::sqrt(v.x * v.x + v.y * v.y);
}

sf::Vector2f normalize(sf::Vector2f v) //Çaprazda hız koruyor 1 hepsi
{
    float len=length(v);
    if (len==0) return { 0.f, 0.f };
    return { v.x / len, v.y / len };
}

float radToDeg(float rad) //Radyandan dereceye çeviren fonksiyon
{
    return rad * 180.f/3.14159265f;
}

float angleOf(sf::Vector2f direction) //Yön vektörünün açısını hesaplayan fonksiyon
{
    return radToDeg(std::atan2(direction.y, direction.x));
}

template <typename T> //T harfi burda fonksiyonun herhangi bir türle çalışmasını sağlıyo
T clampValue(T value, T minValue, T maxValue) //Can değerini maks minde tutuyor
{
    if (value < minValue) return minValue;
    if (value > maxValue) return maxValue;
    return value;
}


class Entity { //Oyundaki tüm nesnelerin temel sınıfı
protected: //Yeni Entity oluşturulunca position = startPos olsun
	sf::Vector2f position; //Entity oluşturulurken başlangıç pozisyonunu constructor ile alıp position değişkenine atıyorum
    bool alive=true; //Nesne hayatta mı

public:
    Entity(sf::Vector2f startPos) : position(startPos) {}
    virtual ~Entity() = default; //Nesne silerken

	virtual void update(float dt) = 0; //Fonk var ama içi boş alt sınıf tarafından doldurulacak
    virtual void draw(sf::RenderWindow& window) = 0;
	virtual sf::FloatRect getBounds() const = 0; //Çarpışma alanını döndüren fonksiyon

    bool isAlive() const { return alive; }
    void destroy() { alive = false; }

    sf::Vector2f getPosition() const { return position; }
    void setPosition(sf::Vector2f p) { position = p; }
};


class MovingEntity : public Entity //Hareket eden nesneler için
{
protected:
	sf::Vector2f velocity; //Hareket yönü ve hız vektörü
    float speed = 0.f; //Nesnelerin hızı

public:
    MovingEntity(sf::Vector2f startPos) : Entity(startPos) {}
};


class HealthBar
{
private:
    sf::RectangleShape background;
    sf::RectangleShape fill; //Can barının dolu kısmı
    float width;
    float height;

public:
	HealthBar(float w = 55.f, float h = 7.f) : width(w), height(h) //Sınıftan nesne oluşturulunca çalışır 
    { //HealthBar constructor’ında genişlik ve yükseklik değerlerini initializer list ile verdim
        background.setSize({ width, height }); //Sonra SFML RectangleShape nesnelerinin boyutunu ve rengini ayarladım
        background.setFillColor(sf::Color(50, 50, 50));
        background.setOutlineColor(sf::Color::Black);
        background.setOutlineThickness(1.f);

        fill.setSize({ width, height });
        fill.setFillColor(sf::Color::Transparent);
    }
	void setOutlineColor(sf::Color color) //Can barının rengini değiştirmek için fonksiyon
	{
        background.setOutlineColor(color);
	}


    void draw(sf::RenderWindow& window, sf::Vector2f pos, float hp, float maxHp) //window = çizim yapılacak pencere
        //pos = can barının konumu / hp = şu anki can / maxHp = maksimum can
    {
		float ratio = clampValue(hp / maxHp, 0.f, 1.f); //Can oranını hesapla ve 0-1 arasında tut

		background.setPosition(pos.x - width / 2.f, pos.y); //Can barı tankın merkezine denk gelsin
        fill.setPosition(pos.x - width / 2.f, pos.y); 
        fill.setSize({ width * ratio, height }); //can azalınca barın küçülmesini sağlayan satır

        if (ratio < 0.35f)
            fill.setFillColor(sf::Color(230, 70, 70));
        else if (ratio < 0.65f)
            fill.setFillColor(sf::Color(230, 190, 60));
        else
            fill.setFillColor(sf::Color(70, 220, 90));

        window.draw(background);
        window.draw(fill);
    }
};

class Projectile : public MovingEntity //Mermi sınıfı
{
private:
    sf::CircleShape shape; //Merminin ekrandaki şekli
    float damage;
	bool fromPlayer; //Mermi oyuncudan mı düşmandan mı geldi

public:
    Projectile(sf::Vector2f startPos, sf::Vector2f direction, float bulletSpeed, float dmg, //Bu sınıf MovingEntityden türediği için
        bool playerBullet, float radius = 5.f, sf::Color color = sf::Color::Yellow) //önce üst sınıfın constructorını çağırıyor
        : MovingEntity(startPos), damage(dmg), fromPlayer(playerBullet) //burda çağırıyo
    {
        speed = bulletSpeed;
        velocity = normalize(direction) * speed;

        shape.setRadius(radius);
		shape.setOrigin(radius, radius); //radius dairenin yarıçapı burda dairenin merkezini konumlandırmak için lazım
        shape.setPosition(position);

        if (fromPlayer)
            shape.setFillColor(color); //Düşman ve oyuncu mermisi renk farkı
        else
            shape.setFillColor(sf::Color(255, 90, 90));
    }

    void update(float dt) override //Entity sınıfında update vardı ama içi boştu burda doldurduk
    {
        position += velocity * dt; //Mermi hareket ediyor
        shape.setPosition(position);

        if (position.x < -50 || position.x > 1330 || position.y < -50 || position.y > 770)
            alive = false; // Ekranın çok dışına çıkarsa silinsin
    }

	void draw(sf::RenderWindow& window) override //Mermiyi ekrana çizmek için fonksiyon çağırıldığında çalışıyo
    {
        window.draw(shape);
    }

	sf::FloatRect getBounds() const override //Merminin çarpışma alanını döndüren fonksiyon
    {
        return shape.getGlobalBounds(); //SFMLde şeklin ekrandaki dikdörtgensel sınırını veriyo
    }

	float getDamage() const { return damage; } //Değişkenlere bu fonk sayesinde erişebiliyoruz getter
    bool isFromPlayer() const { return fromPlayer; }
};


class Weapon //Silahların ortak ana sınıfı
{
protected:
    std::string name; //Silah adı
    float fireCooldown; //Silah kaç saniyede bir ateş edebilir

public:
    Weapon(std::string weaponName, float cooldown)
        : name(weaponName), fireCooldown(cooldown)
    {
    }

    virtual ~Weapon() = default; //Alt sınıflar silinirken sorun olmaması için virtual destructor

    std::string getName() const { return name; }
    float getCooldown() const { return fireCooldown; }

    //Bu fonksiyon soyut fonksiyon.
    //Yani her silah kendi ateş etme şeklini kendi sınıfında yazmak zorunda.
    virtual void shoot(std::vector<Projectile>& bullets,
        sf::Vector2f startPos,
        float baseAngle,
        bool fromPlayer) const = 0;

protected:
    //Açıyı yön vektörüne çeviren yardımcı fonksiyon
    sf::Vector2f directionFromAngle(float angle) const
    {
        float rad = angle * 3.14159265f / 180.f;
        return sf::Vector2f(std::cos(rad), std::sin(rad));
    }
};


class CannonWeapon : public Weapon //Top silahı
{
public:
    CannonWeapon()
        : Weapon("Top", 0.65f)
    {
    }

    void shoot(std::vector<Projectile>& bullets,
        sf::Vector2f startPos,
        float baseAngle,
        bool fromPlayer) const override
    {
        sf::Vector2f dir = directionFromAngle(baseAngle);

        //Top yavaş ama güçlü ve büyük mermi atıyor
        bullets.push_back(Projectile(startPos, dir, 430.f, 38.f, fromPlayer,
            8.f, sf::Color(255, 220, 70)));
    }
};


class RapidWeapon : public Weapon //Hızlı silah
{
public:
    RapidWeapon()
        : Weapon("Hizli Silah", 0.11f)
    {
    }

    void shoot(std::vector<Projectile>& bullets,
        sf::Vector2f startPos,
        float baseAngle,
        bool fromPlayer) const override
    {
        sf::Vector2f dir = directionFromAngle(baseAngle);

        //Hızlı silah seri ateş eder ama hasarı düşüktür
        bullets.push_back(Projectile(startPos, dir, 760.f, 8.f, fromPlayer,
            3.f, sf::Color(120, 220, 255)));
    }
};


class ShotgunWeapon : public Weapon //Pompalı silah
{
public:
    ShotgunWeapon()
        : Weapon("Pompali", 0.95f)
    {
    }

    void shoot(std::vector<Projectile>& bullets,
        sf::Vector2f startPos,
        float baseAngle,
        bool fromPlayer) const override
    {
        int bulletCount = 7; //Pompalı tek seferde 7 mermi atıyor
        float spreadAngle = 10.f; //Mermiler arası açı farkı

        for (int i = 0; i < bulletCount; i++)
        {
            float offset = (i - bulletCount / 2) * spreadAngle;
            sf::Vector2f dir = directionFromAngle(baseAngle + offset);

            //Pompalı mermileri dağınık gider, her birinin hasarı daha düşüktür
            bullets.push_back(Projectile(startPos, dir, 390.f, 11.f, fromPlayer,
                3.5f, sf::Color(255, 150, 70)));
        }
    }
};

class Tank : public MovingEntity //Oyuncu ve düşman tanklarının ortak ana sınıfı
{
protected:
    sf::RectangleShape body; //Tankın gövdesi, namlusu, canı ve atış süresi alt sınıflar tarafından da kullanılacağı için protected
    sf::RectangleShape barrel; //dışarıdan korunuyor ama PlayerTank ve EnemyTank içinde kullanılabiliyor. bu da namlu
    HealthBar healthBar; //Daha önceki can barı sınıfından oluşturduk bu nesneyi

    float hp;
    float maxHp;
	float shootTimer = 0.f; //Ateş süresini takip etmek için zamanlayıcı
	float barrelAngle = 0.f; //Namlu açısı
    sf::Color normalBodyColor; //Tankın normal rengini saklıyoruz
    float damageFlashTimer = 0.f; //Hasar alınca kırmızı yanıp sönme süresi

public:
    Tank(sf::Vector2f startPos, sf::Color bodyColor, float tankHp, float tankSpeed) //Tank sınıfı MovingEntity’den türediği için 
        : MovingEntity(startPos), hp(tankHp), maxHp(tankHp), normalBodyColor(bodyColor) //constructorda önce MovingEntity(startPos) çağrılıyor
    {
        speed = tankSpeed;

        body.setSize({ 50.f, 38.f });
        body.setOrigin(25.f, 19.f); //Gövde kendi merkezinden dönsün diye origin değerini gövdenin yarı genişliği&yarı yüksekliği yaptım
        body.setPosition(position);
        body.setFillColor(bodyColor);
        body.setOutlineColor(sf::Color::Black);
        body.setOutlineThickness(2.f);

        barrel.setSize({ 38.f, 9.f });
        barrel.setOrigin(4.f, 4.5f); //Namlunun origin değerini sol tarafa yakı böylece namlu tankın gövdesinden çıkıyormuş gibi dönüyo
        barrel.setPosition(position);
        barrel.setFillColor(sf::Color(45, 45, 45));
    }

    void takeDamage(float damage) //Bu fonk tank hasar aldığında çalışıcak
    {
        hp -= damage;
        hp = clampValue(hp, 0.f, maxHp); //Belli bir aralıkta tutuyoruz canı

        damageFlashTimer = 0.25f; //Hasar alınca kısa süre kırmızı yanıp sönme başlasın

        if (hp <= 0) alive = false;
    }

    void heal(float amount) 
    {
        hp += amount;
        hp = clampValue(hp, 0.f, maxHp); //Bulutlardan en son +can geliyor ama yine de maksı geçmiyo can
    }

    float getHp() const { return hp; } //Can bilgilerini dışarı veren getterlar
    float getMaxHp() const { return maxHp; }

	sf::FloatRect getBounds() const override //Tankın çarpışma alanını döndüren fonksiyon
    {
        return body.getGlobalBounds();
    }

    void updateShapes() //Güncelliyo tankın konumunu
    {
        body.setPosition(position);
        barrel.setPosition(position);
        barrel.setRotation(barrelAngle);
    }

    void updateDamageFlash(float dt)
    {
        if (damageFlashTimer > 0.f)
        {
            damageFlashTimer -= dt;

            //Timer devam ederken renk bazen kırmızı bazen normal olsun
            int blink = static_cast<int>(damageFlashTimer * 25.f);

            if (blink % 2 == 0)
                body.setFillColor(sf::Color(255, 60, 60));
            else
                body.setFillColor(normalBodyColor);

            if (damageFlashTimer <= 0.f)
                body.setFillColor(normalBodyColor);
        }
    }

    void draw(sf::RenderWindow& window) override //Tankı ekrana çizer
    {
        window.draw(body);
        window.draw(barrel);
        healthBar.draw(window, { position.x, position.y - 35.f }, hp, maxHp);
    }
};


class PlayerTank : public Tank //Oyuncu tankı. Tanktan türettik
{
private:
    std::vector<std::unique_ptr<Weapon>> weapons; //Oyuncunun silahlarını ana sınıf pointerı ile tutuyoruz
    int selectedWeapon = 0;
	bool weaponUnlocked[3] = { true, false, false }; //Hangi silahlar açık tutulacak onu tutan dizi

public:
    PlayerTank(sf::Vector2f startPos) //Oyuncu tankı oluşturulurken önce Tank constructorı çağrılıyo
        : Tank(startPos, sf::Color(80, 155, 240), 150.f, 220.f)
    {
        weapons.push_back(std::make_unique<CannonWeapon>());
        weapons.push_back(std::make_unique<RapidWeapon>());
        weapons.push_back(std::make_unique<ShotgunWeapon>());
		healthBar.setOutlineColor(sf::Color::White);

    }

    void update(float dt) override
    {
        shootTimer += dt; //Ateş zamanlayıcısı zaman geçtikçe oyuncu tekrar ateş edebilir hale gelir

        velocity = { 0.f, 0.f }; //Her frame başında hareket sıfırlanıyor.

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) velocity.y -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) velocity.y += 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) velocity.x -= 1.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) velocity.x += 1.f;

        if (length(velocity) > 0) //Hiçbir tuşa basılmazsa velocity sıfır kalır tank hareket etmez
        {
            velocity = normalize(velocity) * speed; //Oyuncu çapraz giderken hız artmasın diye
            body.setRotation(angleOf(velocity)); //Tankın gövdesi hareket ettiği yöne döner ama namluda durum farklı
        }

        position += velocity * dt; //Oyuncuyu hareket ettiren şey

		position.x = clampValue(position.x, 30.f, 1250.f); //Oyuncunun ekranın dışına çıkmasını engelleyen sınırlar
        position.y = clampValue(position.y, 35.f, 685.f);

        updateDamageFlash(dt);
        updateShapes();
    }

    void aimAt(sf::Vector2f mouseWorldPos) //Namluyu fareye bakacak şekilde döndürür
    {
        sf::Vector2f dir = mouseWorldPos - position;
        barrelAngle = angleOf(dir);
        barrel.setRotation(barrelAngle);
    }

    void selectWeapon(int index)
    {
        if (index >= 0 && index < 3 && weaponUnlocked[index])
            selectedWeapon = index;
    }

    void unlockNextWeapon() //Bu fonksiyon bulut alınca çalışır
    {
        if (!weaponUnlocked[1])
        {
            weaponUnlocked[1] = true;
            selectedWeapon = 1;
        }
        else if (!weaponUnlocked[2])
        {
            weaponUnlocked[2] = true;
            selectedWeapon = 2;
        }
        else
        {
            heal(25.f);
        }
    }

	std::string getWeaponInfo() const //Ekranda gözükecek silah bilgisi
    {
        std::string info = "Silah: " + weapons[selectedWeapon]->getName();
        info += " | 1: Top";
        info += weaponUnlocked[1] ? " | 2: Hizli" : " | 2: Kilitli";
        info += weaponUnlocked[2] ? " | 3: Pompali" : " | 3: Kilitli";
        return info;
    }

    const Weapon& getCurrentWeapon() const //Seçili silahı kopyalamamak için referansla döndürdük 
    { //const kullandık çünkü Game sınıfı silahı sadece okuyacak değiştirmeyecek
        return *weapons[selectedWeapon];
    }

    bool canShoot() const //Oyuncu ateş edebilir minin kontrolü
    {
        return shootTimer >= weapons[selectedWeapon]->getCooldown();
    }

    void resetShootTimer() //Oyuncu ateş edince timerı sıfırlıyor
    {
        shootTimer = 0.f;
    }

    sf::Vector2f getBarrelEnd() const //merminin çıkacağı noktayı hesaplar
    {
        float rad = barrelAngle * 3.14159265f / 180.f;
        return position + sf::Vector2f(std::cos(rad) * 42.f, std::sin(rad) * 42.f); //Namlunun ucunu bulma
    }

    float getBarrelAngle() const //Namlunun açısını döndürür
    {
        return barrelAngle;
    }
};


class EnemyTank : public Tank //Düşman tankı tank sınıfından türedi
{
private:
	float enemyShootCooldown = 1.20f; //Düşman kaç snde bir ateş edecek

public:
    EnemyTank(sf::Vector2f startPos) //Düşman tankı oluşturulurken Tank constructor’ı çağrılıyo
        : Tank(startPos, sf::Color(210, 80, 80), 75.f, 105.f)
    {
    }

    void update(float dt) override
    {
        shootTimer += dt;
        updateDamageFlash(dt);
        updateShapes();
    }

    void followPlayer(sf::Vector2f playerPos, float dt)
    {
		sf::Vector2f dir = playerPos - position; //Düşmandan oyuncuya giden yön vektörünü hesaplama
		float dist = length(dir); //Oyuncu ile düşman arasındaki mesafeyi hesaplama

		barrelAngle = angleOf(dir); //Düşman namlusu oyuncuya bakacak şekilde döner

        if (dist > 190.f) //Düşman oyuncuya çok yapışmasın, orta mesafede kalsın.
        {
			velocity = normalize(dir) * speed; //Düşman oyuncuya doğru hareket eder normalize ile sadece yönü alıp hızını koruyoruz
            position += velocity * dt;
            body.setRotation(angleOf(velocity));
        }

        updateShapes();
    }

	bool canShoot() const //Ateş edebilir mi kontrolü
    {
        return shootTimer >= enemyShootCooldown;
    }

    void resetShootTimer()
    {
        shootTimer = 0.f;
    }

	sf::Vector2f getBarrelEnd() const //Merminin düşman namlusunun ucundan çıkması için gereken nokta hesaplaması
    {
        float rad = barrelAngle * 3.14159265f / 180.f;
        return position + sf::Vector2f(std::cos(rad) * 42.f, std::sin(rad) * 42.f);
    }
};


class PowerUp : public Entity //Bulut buff sınıfı
{
private:
    sf::CircleShape c1, c2, c3, c4; //4 daire üst üste birleşip bulut oluyor
	float pulseTimer = 0.f; //Bulutun hafifçe yukarı-aşağı hareket etmesini sağlayan zamanlayıcı

public:
    PowerUp(sf::Vector2f startPos) : Entity(startPos)
    {
        c1.setRadius(16.f);
        c2.setRadius(20.f);
        c3.setRadius(15.f);
        c4.setRadius(13.f);

        c1.setFillColor(sf::Color(230, 245, 255));
        c2.setFillColor(sf::Color(210, 235, 255));
        c3.setFillColor(sf::Color(235, 250, 255));
        c4.setFillColor(sf::Color(220, 240, 255));

        c1.setOrigin(16.f, 16.f);
        c2.setOrigin(20.f, 20.f);
        c3.setOrigin(15.f, 15.f);
        c4.setOrigin(13.f, 13.f);
    }

    void update(float dt) override
    {
		pulseTimer += dt; //dt iki frame arasındaki süreyi temsil eder pulseTimer bu süreleri toplayarak bulutun hareketini zamanlar
        float y = std::sin(pulseTimer * 2.f) * 3.f; //Yukarı-aşağı salınma maks 3 piksel

        c1.setPosition(position.x - 18.f, position.y + y);
        c2.setPosition(position.x, position.y - 4.f + y);
        c3.setPosition(position.x + 21.f, position.y + 2.f + y);
        c4.setPosition(position.x + 3.f, position.y + 13.f + y);
    }

    void draw(sf::RenderWindow& window) override
    {
        window.draw(c1);
        window.draw(c2);
        window.draw(c3);
        window.draw(c4);
    }

	sf::FloatRect getBounds() const override //Bulutun çevresinde dikdörtgensel bir çarpışma alanı tanımlıyoruz böylece 
    { //oyuncu bu alana girdiğinde bulutu almış sayılacak
        return sf::FloatRect(position.x - 35.f, position.y - 25.f, 70.f, 55.f);
    } //PowerUp’ın etkisini Game sınıfındaki çarpışma kontrolünde uyguladım.
};  //Oyuncu buluta değince PlayerTank içindeki unlockNextWeapon çağrılıyor.


class Explosion : public Entity //Düşman ölünce çıkan kısa patlama efekti
{
private:
    sf::CircleShape ring; //Genişleyen daire
    float timer = 0.f; //Patlamanın ne kadar süredir devam ettiğini tutar
    float duration = 0.35f; //Patlama efekti toplam kaç saniye sürecek

public:
    Explosion(sf::Vector2f startPos) : Entity(startPos)
    {
        ring.setRadius(8.f);
        ring.setOrigin(8.f, 8.f);
        ring.setPosition(position);

        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(4.f);
        ring.setOutlineColor(sf::Color(255, 180, 40, 220));
    }

    void update(float dt) override
    {
        timer += dt;

        float ratio = timer / duration; //0 ile 1 arasında ilerleme oranı
        float radius = 8.f + ratio * 45.f; //Daire zamanla büyür

        ring.setRadius(radius);
        ring.setOrigin(radius, radius);
        ring.setPosition(position);

        int alpha = static_cast<int>(220 * (1.f - ratio));
        alpha = clampValue(alpha, 0, 220);

        ring.setOutlineColor(sf::Color(255, 180, 40, alpha));

        if (timer >= duration)
            alive = false; //Süresi bitince patlama silinsin
    }

    void draw(sf::RenderWindow& window) override
    {
        window.draw(ring);
    }

    sf::FloatRect getBounds() const override
    {
        return ring.getGlobalBounds();
    }
};

class Game
{
private:
    sf::RenderWindow window;
    sf::Font font;
    sf::Text infoText;
    sf::Text gameOverText;
    sf::Text scoreText;
    sf::Text finalScoreText; //Oyun bitince skor tablosu için

	PlayerTank player; //Oyuncu tankı
	std::vector<EnemyTank> enemies; //Düşman tankları, mermileri ve bulutları tutmak için listeler
    std::vector<Projectile> bullets;
    std::vector<PowerUp> powerUps;
    std::vector<Explosion> explosions; //Düşman ölünce çıkan patlama efektleri

    int score = 0;
    int destroyedEnemies = 0; //Yok edilen düşman sayısı
    bool gameOver = false;

	float enemySpawnTimer = 0.f; //Yeni düşmanların ve bulutların ne sıklıkla ortaya çıkacağını kontrol eden zamanlayıcılar
    float powerUpSpawnTimer = 0.f;
    const int maxEnemies = 4;
    const int maxPowerUps = 5;

public:
    Game() //Bu constructor Game nesnesi oluşturulunca çalışır.
        : window(sf::VideoMode(1280, 720), "SFML Tank Oyunu"), player({ 640.f, 360.f })
    { //window ve player nesnelerini initializer list ile oluşturduk. Game nesnesi oluşurken pencere, oyuncu doğrudan başlatılmış oluyo
		window.setFramerateLimit(60); //FPS sınırı koyduk böylece oyun her bilgisayarda aynı hızda çalışır
        std::srand(static_cast<unsigned>(std::time(nullptr))); //Rastgele sayı üretimi

        font.loadFromFile("C:/Windows/Fonts/arial.ttf");

        infoText.setFont(font);
        infoText.setCharacterSize(18);
        infoText.setFillColor(sf::Color::White);
        infoText.setPosition(15.f, 12.f);

        scoreText.setFont(font);
        scoreText.setCharacterSize(20);
        scoreText.setFillColor(sf::Color::White);
        scoreText.setPosition(15.f, 62.f);

        gameOverText.setFont(font);
        gameOverText.setCharacterSize(58);
        gameOverText.setFillColor(sf::Color::White);
        gameOverText.setString("OYUN BITTI");
        gameOverText.setPosition(455.f, 265.f);

        finalScoreText.setFont(font);
        finalScoreText.setCharacterSize(26);
        finalScoreText.setFillColor(sf::Color::White);
        finalScoreText.setPosition(455.f, 365.f);

		spawnEnemy(); //Oyun boş başlamasın diye ikişer tane düşman ve bulut oluşturduk başlangıçta
        spawnEnemy();
        spawnPowerUp();
        spawnPowerUp();
    }

	void run() //Oyun döngüsü burada gerçekleşir
    {
		sf::Clock clock; //Delta time yani iki frame arasındaki süreyi ölçmek için SFML Clock sınıfını kullandık
        //böylece oyun her bilgisayarda aynı hızda çalışır
        while (window.isOpen())
        {
            float dt = clock.restart().asSeconds(); // Son frame’den bu frame’e kadar geçen süreyi ölçer ve saati sıfırlar
            processEvents(); //Pencere olayları ve tuş basmayı kontrol eder

			if (!gameOver) //Oyun bitmediyse güncelleme ve çizim işlemlerini yapar
                update(dt);

			draw(); //Her frame’de tüm nesneleri ekrana çizer
        }
    }

private:
    void processEvents()
    {
		sf::Event event; //Pencere olaylarını kontrol etmek için SFML Event sınıfını kullandık
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed)
            {
                if (event.key.code == sf::Keyboard::Numpad1) player.selectWeapon(0);
                if (event.key.code == sf::Keyboard::Numpad2) player.selectWeapon(1);
                if (event.key.code == sf::Keyboard::Numpad3) player.selectWeapon(2);

                if (gameOver && event.key.code == sf::Keyboard::Escape)
                    window.close();
            }
        }
    }

    void update(float dt)
    {
        sf::Vector2i mousePixel = sf::Mouse::getPosition(window);
        sf::Vector2f mouseWorld = window.mapPixelToCoords(mousePixel);

		player.aimAt(mouseWorld); //Oyuncu namlusu fareye bakacak şekilde döner
        player.update(dt);

        if (sf::Mouse::isButtonPressed(sf::Mouse::Left))
            playerShoot();

		for (auto& enemy : enemies) //Her düşman için oyuncuyu takip etme, ateş etme ve güncelleme işlemleri
        {
            enemy.followPlayer(player.getPosition(), dt);
            enemy.update(dt);

            if (enemy.canShoot())
            {
                sf::Vector2f dir = player.getPosition() - enemy.getPosition();
                bullets.push_back(Projectile(enemy.getBarrelEnd(), dir, 360.f, 12.f, false));
                enemy.resetShootTimer();
            }
        }

        for (auto& bullet : bullets)
            bullet.update(dt);

        for (auto& p : powerUps)
            p.update(dt);

        for (auto& e : explosions)
            e.update(dt);

		checkCollisions(); //Çarpışmaları kontrol eder ve hasar uygulamalarını yapar
        removeDeadObjects();
        spawnObjects(dt);

        if (!player.isAlive() && !gameOver)
        {
            gameOver = true;

            finalScoreText.setString(
                "SKOR TABLOSU\n\n"
                "Toplam Skor: " + std::to_string(score) + "\n" +
                "Yok Edilen Dusman: " + std::to_string(destroyedEnemies) + "\n" +
                "ESC ile cikis yapabilirsin"
            );
        }

        infoText.setString("WASD: Hareket | Mouse: Nisan al | Sol Tik: Ates | " + player.getWeaponInfo());
        scoreText.setString("Skor: " + std::to_string(score) + " | Can: " + std::to_string(static_cast<int>(player.getHp())));
    }

    void playerShoot()
    {
        if (!player.canShoot()) return;

        const Weapon& weapon = player.getCurrentWeapon();

        //Burada hangi silah seçiliyse onun kendi shoot fonksiyonu çalışır.
        //Top seçiliyse CannonWeapon::shoot,
        //hızlı silah seçiliyse RapidWeapon::shoot,
        //pompalı seçiliyse ShotgunWeapon::shoot çalışır.
        weapon.shoot(bullets, player.getBarrelEnd(), player.getBarrelAngle(), true);

        player.resetShootTimer();
    }

    void checkCollisions()
    {
		for (auto& bullet : bullets) //Bütün mermiler için çarpışma kontrolü yaparız önce mermi hayattaysa devam ederiz
        {
			if (!bullet.isAlive()) continue; //Ölü mermilerle uğraşmayız

            if (bullet.isFromPlayer())
            {
                for (auto& enemy : enemies)
                {
					if (enemy.isAlive() && bullet.getBounds().intersects(enemy.getBounds())) //Mermi düşmana çarparsa hasar uygula
                    {// ve mermiyi yok et
                        enemy.takeDamage(bullet.getDamage());
                        bullet.destroy();

                        if (!enemy.isAlive()){
                            score += 10;
                            destroyedEnemies++;
                            explosions.push_back(Explosion(enemy.getPosition())); //Düşman öldüğü yerde patlama oluştur
                        }

                        break;
                    }
                }
            }
            else
            {
                if (player.isAlive() && bullet.getBounds().intersects(player.getBounds()))
                {
                    player.takeDamage(bullet.getDamage());
                    bullet.destroy();
                }
            }
        }

		// Oyuncu buluta değerse silah açılır veya can kazanır. Tüm bulutlar için kontrol yaparız
        for (auto& p : powerUps)
        {
            if (p.isAlive() && p.getBounds().intersects(player.getBounds()))
            {
                player.unlockNextWeapon();
				p.destroy(); //Bulut alındıktan sonra yok edilir
            }
        }
    }

	void removeDeadObjects() //Listelerden ölü mermileri, düşmanları ve bulutları temizler
    {
        bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
            [](Projectile& b) { return !b.isAlive(); }), bullets.end());

        enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
            [](EnemyTank& e) { return !e.isAlive(); }), enemies.end());

        powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
            [](PowerUp& p) { return !p.isAlive(); }), powerUps.end());

        explosions.erase(std::remove_if(explosions.begin(), explosions.end(),
            [](Explosion& e) { return !e.isAlive(); }), explosions.end());
    }

    void spawnObjects(float dt)
    {
        enemySpawnTimer += dt;
        powerUpSpawnTimer += dt;

        // Düşmanlar habire üremesin sayı azsa ve süre geçtiyse gelsin.
        if (enemies.size() < maxEnemies && enemySpawnTimer > 2.0f)
        {
            spawnEnemy();
            enemySpawnTimer = 0.f;
        }

        if (powerUps.size() < maxPowerUps && powerUpSpawnTimer > 5.0f)
        {
            spawnPowerUp();
            powerUpSpawnTimer = 0.f;
        }
    }

    void spawnEnemy()
    {
        int side = std::rand() % 4;
        sf::Vector2f pos;

        // Düşmanlar ortada spamlanmaz ekran kenarlarından gelir.
        if (side == 0) pos = { -30.f, static_cast<float>(60 + std::rand() % 600) };          // sol
        else if (side == 1) pos = { 1310.f, static_cast<float>(60 + std::rand() % 600) };    // sağ
        else if (side == 2) pos = { static_cast<float>(60 + std::rand() % 1160), -30.f };    // üst
        else pos = { static_cast<float>(60 + std::rand() % 1160), 750.f };                   // alt

        enemies.push_back(EnemyTank(pos));
    }

    void spawnPowerUp()
    {
        // Bulutlar oyun alanının içinde rastgele çıkar.
        float x = static_cast<float>(90 + std::rand() % 1100);
        float y = static_cast<float>(110 + std::rand() % 520);
        powerUps.push_back(PowerUp({ x, y }));
    }

    void drawBackground()
    {
        window.clear(sf::Color(55, 115, 70));

        // Basit zemin süsleri çizgiler ve taşlar.
        sf::RectangleShape road({ 1280.f, 80.f });
        road.setPosition(0.f, 320.f);
        road.setFillColor(sf::Color(85, 85, 85));
        window.draw(road);

        sf::RectangleShape road2({ 90.f, 720.f });
        road2.setPosition(590.f, 0.f);
        road2.setFillColor(sf::Color(80, 80, 80));
        window.draw(road2);

        for (int i = 0; i < 18; i++)
        {
            sf::CircleShape stone(5.f + (i % 3));
            stone.setFillColor(sf::Color(70, 95, 65));
            stone.setPosition(static_cast<float>((i * 73) % 1240), static_cast<float>((i * 131) % 700));
            window.draw(stone);
        }
    }

    void draw()
    {
        drawBackground();

        for (auto& p : powerUps)
            p.draw(window);

        for (auto& enemy : enemies)
            enemy.draw(window);

        for (auto& e : explosions)
            e.draw(window);

        player.draw(window);

        for (auto& bullet : bullets)
            bullet.draw(window);

        window.draw(infoText);
        window.draw(scoreText);

        if (gameOver)
        {
            sf::RectangleShape overlay({ 1280.f, 720.f });
            overlay.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(overlay);

            //Skor tablosu için yarı saydam panel
            sf::RectangleShape panel({ 430.f, 280.f });
            panel.setPosition(425.f, 245.f);
            panel.setFillColor(sf::Color(25, 25, 25, 220));
            panel.setOutlineColor(sf::Color::White);
            panel.setOutlineThickness(2.f);
            window.draw(panel);

            window.draw(gameOverText);
            window.draw(finalScoreText);
        }

        window.display();
    }
};

int main()
{
    Game game;
    game.run();
    return 0;
}
