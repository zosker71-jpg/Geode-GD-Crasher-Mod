#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCLabelBMFont.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJScoreCell.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/CommentCell.hpp>
#include <random>#include <string>
#include <vector>
using namespace geode::prelude;
// ==========================================// ГЛОБАЛЬНЫЕ НАСТРОЙКИ И СОСТОЯНИЯ МОДА// ==========================================struct ChaosState {
    // Вкладка 1: Физика и Игровой процесс
    static inline bool breakEngine = false;     // Ломает скорость, размер и вращение игрока
    static inline bool randomGravity = false;   // Хаотично меняет гравитацию
    static inline bool hyperSpeed = false;      // Ускоряет игровой таймскейл
    static inline bool chaoticJump = false;     // Случайные подпрыгивания

    // Вкладка 2: Визуал и Текстуры (Починено через draw!)
    static inline bool breakTextures = false;   // Ломает цвета и шейдеры/пропорции текстур при отрисовке
    static inline bool screenShake = false;     // Тряска и вращение всей камеры игры
    static inline bool rainbowBg = false;       // Кислотное мигание всех спрайтов

    // Вкладка 3: Аудио, Текст и Юзеры
    static inline bool breakMusic = false;      // Ломает питч (тональность) музыки и звуков
    static inline bool breakText = false;       // Перемешивает буквы во всех надписях игры
    static inline bool brokenUsers = false;     // Локально ломает ники всех игроков в списках и профилях

    // Вкладка 4: Дополнительно и Система
    static inline bool isRussian = true;        // Переключатель языка (RU / EN)
    static inline int currentTab = 0;           // Текущая активная вкладка (0..3)
};
// Генераторы случайных чиселfloat randomFloat(float min, float max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(min, max);
    return dis(gen);
}
int randomInt(int min, int max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(min, max);
    return dis(gen);
}
// Функция для генерации сломанного текста/никаstd::string glitchedString(const std::string& input) {
    if (input.empty()) return "ERR_NULL";
    const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789@#$%&*!?";
    std::string out = input;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] != ' ' && out[i] != '\n' && randomInt(0, 100) < 45) {
            out[i] = chars[randomInt(0, 41)];
        }
    }
    return out;
}
// ==========================================// 1. ВСПЛЫВАЮЩЕЕ ОКНО МЕНЮ С ВКЛАДКАМИ// ==========================================class ChaosMenuPopup : public geode::Popup {protected:
    CCNode* m_contentContainer = nullptr;
    CCMenu* m_tabsMenu = nullptr;

    bool init() {
        if (!Popup::init(380.f, 250.f)) return false;

        this->setTitle("GD Crasher! v2.0");

        auto winSize = m_mainLayer->getContentSize();

        // Верхняя панель вкладок
        m_tabsMenu = CCMenu::create();
        m_tabsMenu->setPosition({winSize.width / 2, winSize.height - 48.f});
        m_mainLayer->addChild(m_tabsMenu);

        // Контейнер для содержимого текущей вкладки
        m_contentContainer = CCNode::create();
        m_contentContainer->setPosition({0.f, 0.f});
        m_mainLayer->addChild(m_contentContainer);

        rebuildUI();
        return true;
    }

    void rebuildUI() {
        m_tabsMenu->removeAllChildren();
        m_contentContainer->removeAllChildren();

        bool ru = ChaosState::isRussian;
        this->setTitle("GD Crasher! v2.0");

        // Создаем 4 кнопки вкладок
        const char* tabNamesRU[4] = {"Физика", "Визуал", "Текст/Звук", "Дополн."};
        const char* tabNamesEN[4] = {"Physics", "Visuals", "Text/Audio", "Extra"};

        float startX = -126.f;
        for (int i = 0; i < 4; ++i) {
            auto spr = ButtonSprite::create(
                ru ? tabNamesRU[i] : tabNamesEN[i],
                75, true, "bigFont.fnt",
                (ChaosState::currentTab == i) ? "GJ_button_01.png" : "GJ_button_04.png",
                24.f, 0.45f
            );
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(ChaosMenuPopup::onSwitchTab));
            btn->setTag(i);
            btn->setPosition({startX + i * 84.f, 0.f});
            m_tabsMenu->addChild(btn);
        }

        auto winSize = m_mainLayer->getContentSize();
        auto pageMenu = CCMenu::create();
        pageMenu->setPosition({winSize.width / 2, winSize.height / 2 - 15.f});
        m_contentContainer->addChild(pageMenu);

        // Вспомогательная функция для добавления переключателя
        auto addToggle = [&](const char* textRU, const char* textEN, bool* targetVar, float yPos) {
            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(ChaosMenuPopup::onToggleOption), 0.75f
            );
            toggler->setUserData(targetVar);
            toggler->toggle(*targetVar);
            toggler->setPosition({-135.f, yPos});

            auto label = CCLabelBMFont::create(ru ? textRU : textEN, "bigFont.fnt");
            label->setScale(0.42f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({-112.f, yPos});

            pageMenu->addChild(toggler);
            pageMenu->addChild(label);
        };

        // Вспомогательная функция для добавления обычной кнопки действия
        auto addActionBtn = [&](const char* textRU, const char* textEN, const char* bg, SEL_MenuHandler callback, float xPos, float yPos) {
            auto spr = ButtonSprite::create(ru ? textRU : textEN, 130, true, "bigFont.fnt", bg, 28.f, 0.45f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, callback);
            btn->setPosition({xPos, yPos});
            pageMenu->addChild(btn);
        };

        // Заполняем контент в зависимости от выбранной вкладки
        if (ChaosState::currentTab == 0) {
            // ВКЛАДКА 1: ФИЗИКА
            addToggle("Сломать физику (Скорость/Размер)", "Break Engine (Physics & Size)", &ChaosState::breakEngine, 45.f);
            addToggle("Хаос гравитации (Авто-флип)", "Chaos Gravity (Auto Flip)", &ChaosState::randomGravity, 12.f);
            addToggle("Гипер-скорость (TimeScale x2.5)", "Hyper Speed (TimeScale x2.5)", &ChaosState::hyperSpeed, -21.f);
            addToggle("Бешеные прыжки (Рандом импульс)", "Chaotic Jumps (Random Impulse)", &ChaosState::chaoticJump, -54.f);
        }
        else if (ChaosState::currentTab == 1) {
            // ВКЛАДКА 2: ВИЗУАЛ И ТЕКСТУРЫ
            addToggle("Сломать текстуры (Искажение спрайтов)", "Break Textures (Glitch Sprites)", &ChaosState::breakTextures, 45.f);
            addToggle("Кислотный режим (Мигание цветов)", "Rainbow Glitch (Color Flash)", &ChaosState::rainbowBg, 12.f);
            addToggle("Тряска и вращение камеры", "Camera Shake & Spin", &ChaosState::screenShake, -21.f);
        }
        else if (ChaosState::currentTab == 2) {
            // ВКЛАДКА 3: ТЕКСТ, ЗВУК И ЮЗЕРЫ
            addToggle("Ломатель музыки (Питч и скорость)", "Music Breaker (Pitch & Speed)", &ChaosState::breakMusic, 45.f);
            addToggle("Ломатель текста (Глитч букв)", "Text Breaker (Glitch Fonts)", &ChaosState::breakText, 12.f);
            addToggle("Broken Users (Ломает ники локально)", "Broken Users (Local Name Glitch)", &ChaosState::brokenUsers, -21.f);
        }
        else if (ChaosState::currentTab == 3) {
            // ВКЛАДКА 4: ДОПОЛНИТЕЛЬНО (Язык, Авторы, Сброс, Краш)
            addActionBtn("Язык: Русский", "Language: English", "GJ_button_01.png", menu_selector(ChaosMenuPopup::onToggleLanguage), -75.f, 52.f);
            addActionBtn("Сбросить всё", "Reset All", "GJ_button_02.png", menu_selector(ChaosMenuPopup::onResetAll), 75.f, 52.f);
            addActionBtn("КРАШНУТЬ ИГРУ", "CRASH GAME", "GJ_button_06.png", menu_selector(ChaosMenuPopup::onCrashGame), 0.f, 15.f);

            // Текст с авторами и инструкцией по сбросу
            const char* infoRU =
                "Авторы: Manicati444 & Gemini AI\n"
                "Инструкция: Если эффекты зависли или меню скрыто\n"
                "(Disable Menu в настройках Geode), просто\n"
                "перезапустите Geometry Dash или включите мод в списке.";
            const char* infoEN =
                "Credits: Manicati444 & Gemini AI\n"
                "Guide: If effects get stuck or button is hidden\n"
                "(Disable Menu in Geode mod settings), simply\n"
                "restart Geometry Dash or re-enable in mod settings.";

            auto infoLabel = CCLabelBMFont::create(ru ? infoRU : infoEN, "chatFont.fnt");
            infoLabel->setScale(0.55f);
            infoLabel->setAlignment(kCCTextAlignmentCenter);
            infoLabel->setPosition({0.f, -42.f});
            pageMenu->addChild(infoLabel);
        }
    }

    void onSwitchTab(CCObject* sender) {
        ChaosState::currentTab = sender->getTag();
        rebuildUI();
    }

    void onToggleOption(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool* targetVar = static_cast<bool*>(toggler->getUserData());
        if (targetVar) {
            *targetVar = !toggler->isToggled();
        }
        // Если выключили гипер-скорость, сразу возвращаем нормальный TimeScale
        if (!ChaosState::hyperSpeed) {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
        }
        // Если выключили ломатель музыки, возвращаем нормальный питч
        if (!ChaosState::breakMusic) {
            if (auto engine = FMODAudioEngine::sharedEngine()) {
                if (engine->m_backgroundMusicChannel) {
                    engine->m_backgroundMusicChannel->setPitch(1.0f);
                }
            }
        }
    }

    void onToggleLanguage(CCObject*) {
        ChaosState::isRussian = !ChaosState::isRussian;
        rebuildUI();
    }

    void onResetAll(CCObject*) {
        ChaosState::breakEngine = false;
        ChaosState::randomGravity = false;
        ChaosState::hyperSpeed = false;
        ChaosState::chaoticJump = false;
        ChaosState::breakTextures = false;
        ChaosState::screenShake = false;
        ChaosState::rainbowBg = false;
        ChaosState::breakMusic = false;
        ChaosState::breakText = false;
        ChaosState::brokenUsers = false;

        CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
        if (auto engine = FMODAudioEngine::sharedEngine()) {
            if (engine->m_backgroundMusicChannel) {
                engine->m_backgroundMusicChannel->setPitch(1.0f);
            }
        }
        rebuildUI();

        FLAlertLayer::create(
            ChaosState::isRussian ? "Сброс выполнен" : "Reset Complete",
            ChaosState::isRussian ? "Все функции выключены. Для полного сброса текстур перезапустите уровень или игру." : "All toggles disabled. Restart level/game to restore glitched sprites.",
            "OK"
        )->show();
    }

    void onCrashGame(CCObject*) {
        // Намеренный вызов краша игры по нажатию кнопки
        int* crashPtr = nullptr;
        *crashPtr = 1337;
    }
public:
    static ChaosMenuPopup* create() {
        auto ret = new ChaosMenuPopup();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};
// ==========================================// 2. ПЕРЕТАСКИВАЕМАЯ ПЛАВАЮЩАЯ КНОПКА (Drag & Drop)// ==========================================class FloatingButtonOverlay : public CCLayer {protected:
    CCSprite* m_btnSprite = nullptr;
    bool m_isDragging = false;
    bool m_hasMoved = false;
    CCPoint m_touchStartPos;
    CCPoint m_btnStartPos;

    bool init() override {
        if (!CCLayer::init()) return false;

        this->setID("chaos-floating-overlay"_spr);
        this->setZOrder(9999);
        this->setTouchEnabled(true);
        this->setTouchMode(kCCTouchesOneByOne);

        m_btnSprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_demonIcon_001.png", 1.0f, CircleBaseColor::Pink, CircleBaseSize::Small
        );

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        m_btnSprite->setPosition({40.f, winSize.height - 40.f});
        this->addChild(m_btnSprite);

        // Проверяем настройку "Disable Menu" из mod.json при старте
        bool isDisabled = Mod::get()->getSettingValue<bool>("disable-menu");
        this->setVisible(!isDisabled);

        return true;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        // Если кнопка скрыта настройкой Disable Menu, не реагируем на нажатия
        if (!this->isVisible() || Mod::get()->getSettingValue<bool>("disable-menu")) {
            this->setVisible(false);
            return false;
        }

        CCPoint touchPos = this->convertTouchToNodeSpace(touch);
        CCRect btnBox = m_btnSprite->boundingBox();
        // Немного увеличиваем зону нажатия для удобства на телефоне
        btnBox.origin.x -= 10.f;
        btnBox.origin.y -= 10.f;
        btnBox.size.width += 20.f;
        btnBox.size.height += 20.f;

        if (btnBox.containsPoint(touchPos)) {
            m_isDragging = true;
            m_hasMoved = false;
            m_touchStartPos = touchPos;
            m_btnStartPos = m_btnSprite->getPosition();
            m_btnSprite->setScale(0.9f);
            return true;
        }
        return false;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent* event) override {
        if (!m_isDragging) return;

        CCPoint touchPos = this->convertTouchToNodeSpace(touch);
        CCPoint delta = touchPos - m_touchStartPos;

        // Если палец сдвинулся больше чем на 6 пикселей — считаем это перетаскиванием, а не кликом
        if (ccpLength(delta) > 6.f) {
            m_hasMoved = true;
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            float newX = std::clamp(m_btnStartPos.x + delta.x, 20.f, winSize.width - 20.f);
            float newY = std::clamp(m_btnStartPos.y + delta.y, 20.f, winSize.height - 20.f);
            m_btnSprite->setPosition({newX, newY});
        }
    }

    void ccTouchEnded(CCTouch* touch, CCEvent* event) override {
        if (!m_isDragging) return;
        m_isDragging = false;
        m_btnSprite->setScale(1.0f);

        // Если кнопку не тащили, а просто нажали — открываем меню
        if (!m_hasMoved) {
            ChaosMenuPopup::create()->show();
        }
    }
public:
    static FloatingButtonOverlay* create() {
        auto ret = new FloatingButtonOverlay();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};
// Регистрация перетаскиваемой кнопки поверх всех сценclass $modify(ChaosMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto existing = OverlayManager::get()->getChildByID("chaos-floating-overlay"_spr);
        if (!existing) {
            OverlayManager::get()->addChild(FloatingButtonOverlay::create());
        } else {
            // Обновляем видимость при возврате в меню (если поменяли Disable Menu в настройках Geode)
            bool isDisabled = Mod::get()->getSettingValue<bool>("disable-menu");
            existing->setVisible(!isDisabled);
        }
        return true;
    }
};
// Слушатель изменения настройки "Disable Menu" в реальном времени (с явным типом <bool> для Geode v6)$execute {
    listenForSettingChanges<bool>("disable-menu", [](bool value) {
        if (auto overlay = OverlayManager::get()->getChildByID("chaos-floating-overlay"_spr)) {
            overlay->setVisible(!value);
        }
    });
}
// ==========================================// 3. ХУКИ ДЛЯ ПОЛОМКИ ФИЗИКИ, ТЕКСТУР, ЗВУКА И ТЕКСТА// ==========================================
// 3.1. Физика, Гравитация, Прыжки, Камера и Музыка в уровнеclass $modify(ChaosPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_player1) return;

        // Поломка значений движка
        if (ChaosState::breakEngine) {
            m_player1->m_yVelocity += randomFloat(-15.f, 15.f);
            m_player1->setScale(randomFloat(0.4f, 2.0f));
            m_player1->setRotation(m_player1->getRotation() + randomFloat(-40.f, 40.f));
        }

        // Починенный Хаос Гравитации (работает через flipGravity и инверсию скорости)
        if (ChaosState::randomGravity && randomInt(0, 100) < 4) {
            bool newGrav = !m_player1->m_isUpsideDown;
            m_player1->flipGravity(newGrav, true);
            m_player1->m_yVelocity = newGrav ? 350.f : -350.f;
        }

        // Бешеные прыжки
        if (ChaosState::chaoticJump && randomInt(0, 100) < 5) {
            m_player1->m_yVelocity = randomFloat(250.f, 550.f) * (m_player1->m_isUpsideDown ? -1.f : 1.f);
        }

        // Гипер-скорость
        if (ChaosState::hyperSpeed) {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(2.5f);
        }

        // Тряска и вращение камеры
        if (ChaosState::screenShake && m_objectLayer) {
            m_objectLayer->setRotation(randomFloat(-8.f, 8.f));
            m_objectLayer->setPosition({randomFloat(-12.f, 12.f), randomFloat(-12.f, 12.f)});
        }

        // Ломатель музыки (меняем питч FMOD канала в реальном времени)
        if (ChaosState::breakMusic) {
            auto engine = FMODAudioEngine::sharedEngine();
            if (engine && engine->m_backgroundMusicChannel) {
                engine->m_backgroundMusicChannel->setPitch(randomFloat(0.4f, 2.2f));
            }
        }
    }
};
// 3.2. Починенный Ломатель Текстур (перехватываем draw() каждого CCSprite)class $modify(ChaosSprite, CCSprite) {
    void draw() {
        if (ChaosState::breakTextures) {
            // Искажаем матрицу отрисовки, координаты вершин и смещение текстуры
            this->setSkewX(randomFloat(-30.f, 30.f));
            this->setSkewY(randomFloat(-30.f, 30.f));
            this->setScaleX(this->getScaleX() * randomFloat(0.7f, 1.3f));
        }
        if (ChaosState::rainbowBg) {
            this->setColor({
                static_cast<GLubyte>(randomInt(0, 255)),
                static_cast<GLubyte>(randomInt(0, 255)),
                static_cast<GLubyte>(randomInt(0, 255))
            });
        }
        CCSprite::draw();
    }
};
// 3.3. Ломатель текста (CCLabelBMFont)class $modify(ChaosLabel, CCLabelBMFont) {
    void setString(const char* newString) {
        if (ChaosState::breakText && newString != nullptr) {
            std::string glitched = glitchedString(newString);
            CCLabelBMFont::setString(glitched.c_str());
            return;
        }
        CCLabelBMFont::setString(newString);
    }
};
// 3.4. Broken Users (Локально ломает ники игроков в рейтингах, комментариях и профилях)class $modify(ChaosScoreCell, GJScoreCell) {
    void loadFromScore(GJUserScore* score) {
        if (ChaosState::brokenUsers && score) {
            score->m_userName = glitchedString(score->m_userName);
        }
        GJScoreCell::loadFromScore(score);
    }
};
class $modify(ChaosProfilePage, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        if (ChaosState::brokenUsers && score) {
            score->m_userName = glitchedString(score->m_userName);
        }
        ProfilePage::loadPageFromUserInfo(score);
    }
};


