#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <random>

using namespace geode::prelude;

// Глобальные состояния переключателей нашего меню
struct ChaosState {
    static inline bool breakEngine = false;     // Ломает физику и значения в движке
    static inline bool breakTextures = false;   // Ломает цвета, масштаб и вращение текстур
    static inline bool randomGravity = false;   // Хаотично меняет гравитацию
    static inline bool hyperSpeed = false;      // Ускоряет игровой таймскейл
};

// Генератор случайных чисел для эффектов "поломки"
float randomFloat(float min, float max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dis(min, max);
    return dis(gen);
}

// ==========================================
// 1. ВСПЛЫВАЮЩЕЕ ОКНО МЕНЮ (Popup)
// ==========================================
class ChaosMenuPopup : public geode::Popup<> {
protected:
    bool setup() override {
        this->setTitle("GD Chaos / Engine Breaker");

        auto winSize = m_mainLayer->getContentSize();

        // Создаем меню для кнопок-переключателей
        auto menu = CCMenu::create();
        menu->setPosition({winSize.width / 2, winSize.height / 2 - 10.f});
        m_mainLayer->addChild(menu);

        // Вспомогательная лямбда-функция для создания чекбоксов
        auto addToggle = [&](const char* labelText, bool* targetVar, float yOffset) {
            auto toggler = CCMenuItemToggler::createWithStandardSprites(
                this,
                menu_selector(ChaosMenuPopup::onToggleOption),
                0.8f
            );
            toggler->setUserData(targetVar);
            toggler->toggle(*targetVar);
            toggler->setPosition({-100.f, yOffset});

            auto label = CCLabelBMFont::create(labelText, "bigFont.fnt");
            label->setScale(0.45f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition({-75.f, yOffset});

            menu->addChild(toggler);
            menu->addChild(label);
        };

        // Добавляем кнопки с функциями
        addToggle("Break Engine (Physics & Values)", &ChaosState::breakEngine, 45.f);
        addToggle("Break Textures (Glitch Sprites)", &ChaosState::breakTextures, 10.f);
        addToggle("Chaos Gravity (Random Flip)", &ChaosState::randomGravity, -25.f);
        addToggle("Hyper Speed (TimeScale x2.5)", &ChaosState::hyperSpeed, -60.f);

        return true;
    }

    void onToggleOption(CCObject* sender) {
        auto toggler = static_cast<CCMenuItemToggler*>(sender);
        bool* targetVar = static_cast<bool*>(toggler->getUserData());
        if (targetVar) {
            // Инвертируем состояние после клика
            *targetVar = !toggler->isToggled();
        }
    }

public:
    static ChaosMenuPopup* create() {
        auto ret = new ChaosMenuPopup();
        if (ret && ret->initAnchored(320.f, 220.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// ==========================================
// 2. ПЛАВАЮЩАЯ КНОПКА ПОВЕРХ ЭКРАНА
// ==========================================
class FloatingButtonOverlay : public CCNode {
protected:
    bool init() override {
        if (!CCNode::init()) return false;

        // Делаем узел постоянным, чтобы кнопка не пропадала при смене сцен
        this->setID("chaos-floating-overlay"_spr);
        this->setZOrder(9999);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu);

        // Создаем круглую кнопку со спрайтом из игры
        auto btnSprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_demonIcon_001.png", 1.0f, CircleBaseColor::Pink, CircleBaseSize::Small
        );

        auto floatingBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(FloatingButtonOverlay::onOpenMenu)
        );

        // Размещаем в левом верхнем углу экрана
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        floatingBtn->setPosition({35.f, winSize.height - 35.f});

        menu->addChild(floatingBtn);
        return true;
    }

    void onOpenMenu(CCObject*) {
        ChaosMenuPopup::create()->show();
    }

public:
    static FloatingButtonOverlay* create() {
        auto ret = new FloatingButtonOverlay();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Добавляем плавающую кнопку при загрузке главного меню (и сохраняем между сценами)
class $modify(ChaosMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (scene && !scene->getChildByID("chaos-floating-overlay"_spr)) {
            // Используем SceneManager из Geode, чтобы кнопка висела поверх ВСЕХ экранов (включая уровни)
            SceneManager::get()->keepAcrossScenes(FloatingButtonOverlay::create());
        }
        return true;
    }
};

// ==========================================
// 3. ХУКИ ДЛЯ ПОЛОМКИ ДВИЖКА И ТЕКСТУР
// ==========================================

// Ломаем физику и скорость в самом уровне (PlayLayer)
class $modify(ChaosPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_player1) return;

        // 1. Поломка значений движка (искажаем координаты, скорость и размер игрока)
        if (ChaosState::breakEngine) {
            m_player1->m_yVelocity += randomFloat(-15.f, 15.f);
            m_player1->setScale(randomFloat(0.3f, 2.2f));
            m_player1->setRotation(m_player1->getRotation() + randomFloat(-45.f, 45.f));
        }

        // 2. Хаотичная гравитация
        if (ChaosState::randomGravity && randomFloat(0.f, 100.f) < 3.f) {
            m_player1->flipGravity(!m_player1->m_isUpsideDown, true);
        }

        // 3. Ускорение движка (TimeScale)
        if (ChaosState::hyperSpeed) {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(2.5f);
        } else {
            CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
        }
    }
};

// Ломаем текстуры (все CCSprite в движке Cocos2d)
class $modify(ChaosSprite, CCSprite) {
    void visit() {
        if (ChaosState::breakTextures) {
            // Искажаем цветовые каналы RGB и слегка сдвигаем пропорции отрисовки
            this->setColor({
                static_cast<GLubyte>(randomFloat(0, 255)),
                static_cast<GLubyte>(randomFloat(0, 255)),
                static_cast<GLubyte>(randomFloat(0, 255))
            });
            this->setSkewX(randomFloat(-25.f, 25.f));
            this->setSkewY(randomFloat(-25.f, 25.f));
        }
        CCSprite::visit();
    }
};
